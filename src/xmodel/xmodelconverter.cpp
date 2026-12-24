/*
===========================================================================
Call of Duty: World at War converter tools.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

#include "../convert_value.h"
#include "skelmodel.h"
#include <windows.h>
#include "../universal/assertive.h"
#include "../shared/buildnumber.h"

#include <math.h>
#include "../universal/com_math.h"
#include "../universal/q_shared.h"
#include "../universal/q_parse.h"
#include <float.h>
#include <stdarg.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <algorithm>

enum {
    MODELTYPE_RIGID,
    MODELTYPE_ANIMATED,
    MODELTYPE_MULTIPLAYER_BODY,
    MODELTYPE_VIEWHANDS,
    MODELTYPE_COUNT = 5
};


extern "C" void Error( const char *fmt, ... );

// Hit location names stored with model bones.
static const char *hitLocationNames[] = {
	"none", "helmet", "head", "neck", "torso_upper", "torso_lower",
	"right_arm_upper", "left_arm_upper", "right_arm_lower", "left_arm_lower",
	"right_hand", "left_hand", "right_leg_upper", "left_leg_upper",
	"right_leg_lower", "left_leg_lower", "right_foot", "left_foot", "gun"
};

static bool classificationsLoaded[2];
PartClassification partClassifications[2][MAX_CLASSIFICATION] = {0};
int numPartClassifications[2] = {0};
/* Dead-code reconstruction (not original source): unreferenced critical section; only its constructor and destructor remain linked. */
CriticalSection collmodelCriticalSection;
ThreadLocal<CollModel> collmodel;

/*
=============
DllMain
=============
*/
extern "C" int __stdcall DllMain( void *instance, unsigned long reason, void *reserved ) {
	return 1;
}

/*
=============
ExtractFileBase
=============
*/
static void ExtractFileBase( const char *path, char *dest ) {
	const char *src;
	const char *p;

	src = path;
	for ( p = path; *p; p++ ) {
		if ( *p == '/' || *p == '\\' ) {
			src = p + 1;
		}
	}
	strcpy( dest, src );
}

extern "C" void StripExtension( char *path );

#include "../xconverter/files.h"

/*
=============
GetHitLocation
=============
*/
static int GetHitLocation( const char *name ) {
	for ( unsigned int i = 0; i < sizeof( hitLocationNames ) / sizeof( hitLocationNames[0] ); i++ ) {
		if ( !_stricmp( name, hitLocationNames[i] ) ) return i;
	}
	throw va( "unknown hit location '%s'", name );
}

/*
=============
LoadPartClassifications
=============
*/
static void LoadPartClassifications( ConvertValue *cv, int lod, const char *file ) {
	static CriticalSection criticalSection;
	CriticalSectionLock lock( &criticalSection );
	char filename[1024];
	char *buffer;
    const char *text, *token;
	sprintf( filename, "%s%s", cv->GetSourceDirectory(), file );
	cv->AddSourceFile( filename );
	if ( !classificationsLoaded[lod] ) {
		classificationsLoaded[lod] = true;
		if ( FS_ReadFile( filename, (void **)&buffer ) < 0 ) throw va( "could not find '%s'", filename );
		Com_BeginParseSession( filename );
		Com_SetCSV( 1 );
		text = buffer;
		while ( 1 ) {
			if ( numPartClassifications[lod] >= MAX_CLASSIFICATION ) throw "MAX_CLASSIFICATION exceeded";
			token = Com_Parse( &text );
			if ( !text ) break;
			strcpy( partClassifications[lod][numPartClassifications[lod]].name, token );
			token = Com_Parse( &text );
			if ( !text ) {
				Com_EndParseSession();
				free( buffer );
				throw va( "error in reading '%s'", filename );
			}
			partClassifications[lod][numPartClassifications[lod]].classification = GetHitLocation( token );
			numPartClassifications[lod]++;
		}
		Com_EndParseSession();
		free( buffer );
	}
}

/*
=============
LoadPartClassifications
=============
*/
void LoadPartClassifications( ConvertValue *cv ) {
	LoadPartClassifications( cv, 0, "source_data/partclassification.csv" );
	LoadPartClassifications( cv, 1, "source_data/partclassification_mp.csv" );
}

/*
=============
SkelModel::ConvertModelLod
=============
*/
void SkelModel::ConvertModelLod( ConvertValue *cv, ModelLods *lods, int lod, bool writeParts,
    const char *controllers, const char *stabilizers, BoneNames *bones, bool radialNormals,
    const float *radialOrigin, bool writeOffsets, int type, SurfaceNames *surfNames,
    SkinOverride *overrides, int overrideCount, const char *hitBox, bool allowHidingAllParts ) {
    char source[1024], sourceDir[1024], hitBoxFile[1024];
    char partsDir[1024], surfsDir[1024], baseName[1024], errorLog[1024];
    char *filename;
    unsigned int oldControlWord = _controlfp( _PC_53, _MCW_PC );
    hasPhysiquedSurface = false;
    exceedsTriVertRatio = false;
    maxTriVertRatio = 0;
    filename = lods->lods[lod].filename;
    assert( filename[0] );
    sprintf( source, "%smodel_export/%s", cv->GetSourceDirectory(), filename );
    strcpy( partsDir, cv->GetTargetDirectory( 1 ) );
    ExtractFileBase( filename, baseName );
    StripExtension( baseName );
    strcpy( filename, baseName );
    g_cv.Set( cv );
    sprintf( materialDirectory, "%s%smaterial_properties/", cv->GetSourceRootDirectory(), cv->GetTargetSharedRootDirectory() );
    sprintf( alternateMaterialDirectory, "%s%smaterial_properties/", cv->GetSourceRootDirectory(), cv->GetTargetPlatformRootDirectory() );
    sprintf( sourceDir, "%s%s", cv->GetSourceRootDirectory(), cv->GetTargetRootDirectory() );
    strcpy( surfsDir, cv->GetTargetDirectory( 2 ) );
    sprintf( errorLog, "%sexport_errors/models/%s.errlog", cv->GetSourceRootDirectory(), baseName );
    printf( "Converting xmodel '%s'...\n", source );
    cv->AddSourceFile( source );
    int classificationLod = type == MODELTYPE_MULTIPLAYER_BODY;
    if ( writeParts && hitBox[0] ) {
        sprintf( hitBoxFile, "%smodel_export/%s", cv->GetSourceDirectory(), hitBox );
        cv->AddSourceFile( hitBoxFile );
    } else {
        hitBoxFile[0] = 0;
    }
    BuildModel( cv, lods, lod, filename, source, writeParts, sourceDir, writeOffsets, errorLog,
        controllers, stabilizers, bones, radialNormals, radialOrigin, type, surfNames, overrides,
        overrideCount, hitBoxFile, classificationLod, surfsDir, partsDir, allowHidingAllParts );
    _controlfp( oldControlWord, _MCW_PC );
    g_cv.Remove();
}


/*
=============
ParseSkinOverrides
=============
*/
static int ParseSkinOverrides( const char *skinText, SkinOverride *overrides ) {
    int count = 0;
    const char *text = skinText;
    const char *token = Com_Parse( &text );
    while ( text ) {
        if ( count >= MAX_SKIN_OVERRIDE ) Error( "MAX_SKIN_OVERRIDE exceeded" );
        memset( overrides[count].material, 0, sizeof( overrides[count].material ) );
        strncpy( overrides[count].material, token, sizeof( overrides[count].material ) - 1 );
        overrides[count].used = false;
        token = Com_Parse( &text );
        if ( !text ) Error( "no skin override specified for %s", overrides[count].material );
        memset( overrides[count].skin, 0, sizeof( overrides[count].skin ) );
        strncpy( overrides[count].skin, token, sizeof( overrides[count].skin ) - 1 );
        count++;
        token = Com_Parse( &text );
    }
    return count;
}


/*
=============
FreeSurfaceNames
=============
*/
static void FreeSurfaceNames( SurfaceNames *lists ) {
	for ( int lod = 0; lod < MAX_LODS; lod++ ) {
		for ( int i = 0; i < lists[lod].num; i++ ) free( lists[lod].names[i] );
		lists[lod].num = 0;
	}
}

/*
=============
FreeCollModel
=============
*/
void FreeCollModel() {
	CollSurface *collSurf;
	int i;

	if ( !collmodel->collSurfs ) {
		collmodel.Destroy();
		return;
	}
	for ( i = 0; i < collmodel->numCollSurfs; i++ ) {
		collSurf = &collmodel->collSurfs[i];
		if ( collSurf->tris ) {
			delete[] collSurf->tris;
		}
	}
	delete[] collmodel->collSurfs;
	collmodel->collSurfs = 0;
	collmodel->numCollSurfs = 0;
	collmodel->maxCollSurfs = 0;
	collmodel.Destroy();
}

static const char *modelTypeNames[] = { "rigid", "animated", "multiplayer body", "viewhands", "pieces" };

void ErrorHandler( const char *format, va_list args ) {
    char message[1024];
    vsprintf( message, format, args );
    throw message;
}
extern "C" void SetErrorHandler( void (*handler)( const char *, va_list ) );

/*
=============
Convert
=============
*/
void LoadMultiplayerControllers( ConvertValue *cv, char *controllers, char *stabilizers ) {
    char filename[1024];
    char *buffer;
    const char *text;

			sprintf( filename, "%s%s", cv->GetSourceDirectory(), "source_data/multiplayercontrollers.csv" );
			cv->AddSourceFile( filename );
			if ( FS_ReadFile( filename, (void **)&buffer ) < 0 ) throw va( "could not find '%s'", filename );
			Com_BeginParseSession( filename );
			Com_SetCSV( 1 );
			text = buffer;
			while ( 1 ) {
				const char *token = Com_Parse( &text );
				if ( !text ) break;
				strcat( controllers, va( " \"%s\"", token ) );
				token = Com_Parse( &text );
				if ( !text ) { Com_EndParseSession(); free( buffer ); throw va( "error in reading '%s'", filename ); }
				strcat( controllers, va( " \"%s\"", token ) );
			}
			Com_EndParseSession(); free( buffer );
			sprintf( filename, "%s%s", cv->GetSourceDirectory(), "source_data/multiplayerstabilizers.csv" );
			cv->AddSourceFile( filename );
			if ( FS_ReadFile( filename, (void **)&buffer ) < 0 ) throw va( "could not find '%s'", filename );
			Com_BeginParseSession( filename ); Com_SetCSV( 1 ); text = buffer;
			while ( 1 ) {
				const char *token = Com_Parse( &text );
				if ( !text ) break;
				strcat( stabilizers, va( " \"%s\"", token ) );
				token = Com_Parse( &text );
				if ( !text ) { Com_EndParseSession(); free( buffer ); throw va( "error in reading '%s'", filename ); }
				strcat( stabilizers, va( " \"%s\"", token ) );
			}
			Com_EndParseSession(); free( buffer );
		
}

/*
=============
GetNameWithoutDirPrefix
=============
*/
static const char *GetNameWithoutDirPrefix( ConvertValue *cv ) {
	const char *name;
	const char *end;

	name = cv->GetName();
	if ( name[0] == '[' ) {
		end = strchr( name, ']' );
		if ( end )
			return end + 1;
	}
	return name;
}

/*
=============
GetTargetDirectory
=============
*/
static bool GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize ) {
	const char *targetDir;
	char name[1024];
	char *end;
	const char *pos;
	int posIndex;

	targetDir = cv->GetTargetDirectory( targetIndex );
	I_strncpyz( name, cv->GetName(), sizeof( name ) );
	if ( name[0] != '[' ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return false;
	}
	end = strchr( name, ']' );
	if ( !end ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return false;
	}
	*end = 0;
	pos = strstr( targetDir, "/main/" );
	if ( !pos ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return false;
	}
	pos += 6;
	posIndex = pos - targetDir;
	I_strncpyz( fullDir, targetDir, posIndex + 1 );
	I_strncpyz( fullDir + posIndex, name + 1, fullDirSize - posIndex );
	posIndex += strlen( name + 1 );
	I_strncpyz( fullDir + posIndex, pos - 1, fullDirSize - posIndex );
	return true;
}

static const char *collisionLodNames[] = { "High", "Medium", "Low", "Lowest" };

extern "C" __declspec(dllexport) int Convert( ConvertValue *cv ) {
	SurfaceNames surfNames[MAX_LODS];
	BoneNames *highBones, *lowBones;
	SkelModel *models;
	int i;
	bool hasPhysiquedSurface, exceedsTriVertRatio;
	float maxTriVertRatio;
	ModelLods lods;

	CheckConvertValueVersion( cv );
	SetErrorHandler( ErrorHandler );
	maxTriVertRatio = 0;
	highBones = 0; lowBones = 0; models = 0;
	hasPhysiquedSurface = false; exceedsTriVertRatio = false;
	lods.lods[0].filename[0] = 0;
	try {
		if ( !cv->CheckBuildVersion( getBuildVersion() ) ) {
			throw va( "version number for dll does not match converter" );
		}
		memset( collmodel.Get(), 0, sizeof( CollModel ) );
		float radialOrigin[3];
		char controllers[2048], stabilizers[2048], skinText[4096];
		char filename[1024], physicsPreset[1024];
		char constraintsFilename[1024], physicsConstraints[1024];
		char targetDir[1024];
		SkinOverride overrides[MAX_SKIN_OVERRIDE];
		char hitBox[1024];
		lods.flags = 0;

		for ( i = 0; i < MAX_LODS; i++ ) surfNames[i].num = 0;
		LoadPartClassifications( cv );
		highBones = new BoneNames();
		lowBones = new BoneNames();
		{
			const char *lodKeys[MAX_LODS] = { "filename", "mediumLod", "lowLod", "lowestLod" };
			const char **lodKey = lodKeys;
			for ( unsigned int lodIndex = 0; lodIndex < MAX_LODS; lodIndex++ ) {
				strcpy( lods.lods[lodIndex].filename, cv->GetValue( lodKey[lodIndex] )->GetString() );
			}
		}
		const char *typeName = cv->GetValue( "type" )->GetString();
		int iModelType[MAX_LODS];
		for ( iModelType[0] = MODELTYPE_RIGID; iModelType[0] < MODELTYPE_COUNT; iModelType[0]++ ) {
			if ( !_stricmp( modelTypeNames[iModelType[0]], typeName ) ) break;
		}
		if ( iModelType[0] == MODELTYPE_COUNT ) throw "bad type";
		bool forceRigid = cv->GetValue( "forceMediumLodRigid" )->GetInteger() != 0;
		iModelType[1] = forceRigid ? MODELTYPE_RIGID : iModelType[0];
		forceRigid = cv->GetValue( "forceLowLodRigid" )->GetInteger() != 0;
		iModelType[2] = forceRigid ? MODELTYPE_RIGID : iModelType[1];
		forceRigid = cv->GetValue( "forceLowestLodRigid" )->GetInteger() != 0;
		iModelType[3] = forceRigid ? MODELTYPE_RIGID : iModelType[2];
		bool writeOffsets = iModelType[0] != MODELTYPE_VIEWHANDS;
		lods.lods[0].distance = cv->GetValue( "highLodDist" )->GetFloat();
		lods.lods[1].distance = cv->GetValue( "mediumLodDist" )->GetFloat();
		lods.lods[2].distance = cv->GetValue( "lowLodDist" )->GetFloat();
		lods.lods[3].distance = cv->GetValue( "lowestLodDist" )->GetFloat();
		lods.mins[0] = 1; lods.mins[1] = 1; lods.mins[2] = 1;
		lods.maxs[0] = -1; lods.maxs[1] = -1; lods.maxs[2] = -1;
		lods.collisionLod = -1;
		{
			char collisionLod[1024];
			strcpy( collisionLod, cv->GetValue( "collisionLOD" )->GetString() );
			if ( strcmp( collisionLod, "None" ) ) {
				for ( unsigned int lodIndex = 0; lodIndex < MAX_LODS; lodIndex++ ) {
					if ( !strcmp( collisionLodNames[lodIndex], collisionLod ) ) {
						lods.collisionLod = lodIndex;
						break;
					}
				}
			}
		}
		bool groundLit = cv->GetValue( "groundLit" )->GetInteger() != 0;
		if ( groundLit ) {
			lods.flags |= 1;
		}
		bool crossFadeLods = cv->GetValue( "crossFadeLods" )->GetInteger() != 0;
		if ( crossFadeLods ) {
			lods.flags |= 2;
		}
		int cosmetic;
		if ( cv->GetValue( "cosmetic" ) ) {
			cosmetic = cv->GetValue( "cosmetic" )->GetInteger();
		} else {
			cosmetic = 0;
		}
		if ( cosmetic < 0 || cosmetic >= 16 ) throw "cosmetic value out of range";
		lods.flags |= cosmetic << 4;
		bool allowHidingAllParts = cv->GetValue( "allowHidingAllParts" )->GetInteger() != 0;
		bool radialNormals = cv->GetValue( "noRadialNormals" )->GetInteger() == 0;
		if ( radialNormals ) {
			radialOrigin[0] = cv->GetValue( "radialOriginX" )->GetFloat();
			radialOrigin[1] = cv->GetValue( "radialOriginY" )->GetFloat();
			radialOrigin[2] = cv->GetValue( "radialOriginZ" )->GetFloat();
		}
		strcpy( controllers, cv->GetValue( "boneControllers" )->GetString() );
		strcpy( stabilizers, cv->GetValue( "boneStabilizers" )->GetString() );
		strcpy( skinText, cv->GetValue( "skinOverride" )->GetString() );
		if ( iModelType[0] == MODELTYPE_MULTIPLAYER_BODY ) LoadMultiplayerControllers( cv, controllers, stabilizers );

		if ( !lods.lods[0].filename[0] ) throw "no filename specified";
		for ( i = 0; i < MAX_LODS; i++ ) {
			if ( lods.lods[i].distance < 0 ) throw "negative LOD distance not allowed";
			if ( lods.lods[i].distance != 0 ) {
				if ( !lods.lods[i].filename[0] ) throw "LOD distance without a filename is not allowed";
			}
			if ( !lods.lods[i].filename[0] && lods.collisionLod >= i ) throw "collision LOD is not valid";
			if ( i > 0 && iModelType[0] == MODELTYPE_PIECES && lods.lods[i].filename[0] ) throw "LODs are not supported for pieces models.";
		}
		int overrideCount = ParseSkinOverrides( skinText, overrides );
		strcpy( hitBox, cv->GetValue( "hitBoxModel" )->GetString() );
		strcpy( physicsPreset, cv->GetValue( "physicsPreset" )->GetString() );
		if ( physicsPreset[0] ) {
			sprintf( filename, "%main/physic/%s", cv->GetSourceDirectory(), physicsPreset );
			cv->AddSourceFile( filename );
		}
		sprintf( lods.physicsPreset, "%s", physicsPreset );
		strcpy( physicsConstraints, cv->GetValue( "physicsConstraints" )->GetString() );
		if ( physicsConstraints[0] ) {
			sprintf( constraintsFilename, "%smain/physconstraints/%s", cv->GetSourceDirectory(), physicsConstraints );
			cv->AddSourceFile( constraintsFilename );
		}
		sprintf( lods.physicsConstraints, "%s", physicsConstraints );
		models = new SkelModel[MAX_LODS];
		for ( i = 0; i < MAX_LODS; i++ ) models[i].hasFoliage = false;
		models[0].ConvertModelLod( cv, &lods, 0, true, controllers, stabilizers, highBones, radialNormals,
			radialOrigin, writeOffsets, iModelType[0], &surfNames[0], overrides, overrideCount, hitBox, allowHidingAllParts );
		hasPhysiquedSurface |= models[0].hasPhysiquedSurface;
		exceedsTriVertRatio |= models[0].exceedsTriVertRatio;
		maxTriVertRatio = I_fmax( maxTriVertRatio, models[0].maxTriVertRatio );
		for ( i = 1; i < MAX_LODS; i++ ) {
			if ( !lods.lods[i].filename[0] ) continue;
			if ( !lods.lods[i-1].filename[0] ) throw va( "missing LOD above '%s'", lods.lods[i].filename );
			if ( ( lods.lods[i].distance != 0 && lods.lods[i].distance <= lods.lods[i-1].distance ) || lods.lods[i-1].distance == 0 )
				throw va( "LOD '%s' does not have greater distance than LOD '%s'", lods.lods[i].filename, lods.lods[i-1].filename );
			models[i].ConvertModelLod( cv, &lods, i, false, controllers, stabilizers, lowBones, radialNormals,
				radialOrigin, writeOffsets, iModelType[i], &surfNames[i], overrides, overrideCount, NULL, allowHidingAllParts );
			hasPhysiquedSurface |= models[i].hasPhysiquedSurface;
			exceedsTriVertRatio |= models[i].exceedsTriVertRatio;
			maxTriVertRatio = I_fmax( maxTriVertRatio, models[i].maxTriVertRatio );
			if ( lowBones->count > highBones->count ) throw va( "Lower lod '%s' has more parts than '%s'", lods.lods[i].filename, lods.lods[0].filename );
			for ( int j = 0; j < lowBones->count; j++ ) {
				if ( !hitBox[0] ) {
					AddPointToBounds( models[i].model.bones[j].mins, models[0].model.bones[j].mins, models[0].model.bones[j].maxs );
					AddPointToBounds( models[i].model.bones[j].maxs, models[0].model.bones[j].mins, models[0].model.bones[j].maxs );
				}
				if ( lowBones->parents[j] < 0 ) continue;
				if ( _stricmp( lowBones->names[j], highBones->names[j] ) ) throw va( "Part '%s' in lower lod '%s' does not have the same name as the part '%s' in higher lod '%s'", lowBones->names[j], lods.lods[i].filename, highBones->names[j], lods.lods[0].filename );
				if ( lowBones->parents[j] != highBones->parents[j] ) throw va( "Part '%s' (with parent '%s') in lower lod '%s' does not have the same parent as the matching part (with parent '%s') in higher lod '%s'", lods.lods[i].filename, lowBones->parents[j] != -1 ? lowBones->names[lowBones->parents[j]] : "<none>", lowBones->names[j], highBones->parents[j] != -1 ? highBones->names[highBones->parents[j]] : "<none>", lods.lods[0].filename );
			}
		}
		if ( !hasPhysiquedSurface && exceedsTriVertRatio ) Error( va( "Code Error - Model has one or more surfaces which exceed TRI_VERT_RATIO (%g).", maxTriVertRatio ) );
		for ( i = 0; i < overrideCount; i++ ) {
			if ( !overrides[i].used ) Error( "original skin '%s' specified by skinOverride not used", overrides[i].material );
		}
		if ( iModelType[0] != MODELTYPE_PIECES ) {
			char outputName[1024];
			GetTargetDirectory( cv, 0, targetDir, sizeof( targetDir ) );
			sprintf( outputName, "%s%s", targetDir, GetNameWithoutDirPrefix( cv ) );
			cv->AddTargetFile( outputName );
			models[0].WriteXModel( outputName, &lods, surfNames, overrides, overrideCount, &models[lods.collisionLod] );
		}
		delete[] models;
		delete highBones;
		delete lowBones;
		FreeCollModel();
		FreeSurfaceNames( surfNames );
		fflush( stdout );
		return 0;
	} catch ( char *message ) {
		printf( "\nERROR: " );
		printf( "%s\n", message );
		delete[] models;
		delete highBones;
		delete lowBones;
		FreeCollModel();
		FreeSurfaceNames( surfNames );
		fflush( stdout );
	}
	return 1;
}

