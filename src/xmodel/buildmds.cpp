/*
===========================================================================
Call of Duty: World at War converter tools.

Read skeletal models and build render and collision surfaces.
===========================================================================
*/
#include "skelmodel.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <malloc.h>
#include <ctype.h>
#include "animationdata.h"
#include <windows.h>
#include <math.h>
#include <float.h>
#include "../xconverter/script.h"
#include "../universal/q_parse.h"
#include "../universal/q_shared.h"
#include "../convert_value.h"
#include "../universal/assertive.h"
#include "../common/q_round.h"
#include "../universal/com_math.h"
#include "../xconverter/model_byteorder.h"
#include "../xconverter/com_vector.h"
#include "tangent_math.h"
#include "tangentspace.h"
#include <time.h>
#include <vector>
#include <algorithm>

void MatrixToQuat( float axis[3][3], float quat[4] );
bool VertsMatch( const ModelVert *, const ModelVert *, int );
void TangentSpace_TriangleTangents( const float *, const float *, const float *, const float *, const float *, const float *, vec3_t, vec3_t );
void CollVec_ComputeTrianglePlanes( const float *, const float *, const float *, float *, float *, float * );
extern ThreadLocal<CollModel> collmodel;
ThreadLocal<ConvertValue> g_cv;
ThreadLocal<char[256]> materialDirectory;
ThreadLocal<char[256]> alternateMaterialDirectory;

SkelModel::SkelModel() : errorLogFile( 0 ), errorLogName( 0 ), hashNodes( 0 ) {
	Init();
}

SkelModel::~SkelModel() {
	Free();
	delete [] hashNodes;
}

void SkelModel::Init() {
    memset( &model, 0, sizeof( model ) );
    numControllers = 0;
    numStabilizers = 0;
}
static void FreeSurface( ModelSurface *surface ) {
    if ( surface->tris ) {
        delete [] surface->tris;
        surface->tris = 0;
    }
    if ( surface->verts ) {
        delete [] surface->verts;
        surface->verts = 0;
    }
}

void Animation::Free() {
	int i;
	ModelSurface *surface;

	for ( i = 0; i < model.numframes; i++ ) {
		delete [] model.frames[i].bones;
	}
	delete [] model.nodeFrames;
	delete [] model.vertRemap;
	delete [] model.verts;
	delete [] model.vertsSaved;
	delete [] model.faces;
	delete [] model.frames;
	delete [] model.bones;
	delete [] model.fileToModel;
	surface = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surface++ ) {
		FreeSurface( surface );
	}
	delete [] model.surfaces;
	delete [] model.objectNames;
	delete [] model.materialNames;
	delete [] model.animToModel;
	memset( &model, 0, sizeof( AnimationData ) );
}

void SkelModel::Free() {
	int i;
	ModelSurface *surface;

	for ( i = 0; i < model.numframes; i++ ) {
		delete[] model.poses[i].bones;
	}
	delete[] model.nodeFrames;
	delete[] model.vertRemap;
	delete[] model.verts;
	delete[] model.vertsSaved;
	delete[] model.faces;
	delete[] model.poses;
	delete[] model.bones;
	delete[] model.boneRemap;
	surface = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surface++ ) {
		FreeSurface( surface );
	}
	delete[] model.surfaces;
	delete[] model.objects;
	delete[] model.materials;
	delete[] model.animToModel;
	memset( &model, 0, sizeof( model ) );
}

void SkelModel::LoadBoneControllers( const char *text ) {
    const char *token;
    numControllers = 0;
    const char *cursor = text;
    token = Com_Parse( &cursor );
    while ( cursor ) {
        if ( numControllers >= MAX_BONE_CONTROLLERS ) {
            Error( "maximum bone controllers exceeded" );
        }
        strcpy( controllerNames[numControllers], token );
        _strlwr( controllerNames[numControllers] );
        token = Com_Parse( &cursor );
        if ( !cursor ) {
            Error( "no bone controller name specified for %s", controllerNames[numControllers] );
        }
        strcpy( controllerTargets[numControllers], token );
        _strlwr( controllerTargets[numControllers] );
        numControllers++;
        token = Com_Parse( &cursor );
    }
}

void SkelModel::LoadBoneStabilizers( const char *text ) {
    const char *token;
    numStabilizers = 0;
    const char *cursor = text;
    token = Com_Parse( &cursor );
    while ( cursor ) {
        if ( numStabilizers >= MAX_BONE_STABILIZERS ) {
            Error( "maximum bone stabilizers exceeded" );
        }
        strcpy( stabilizerNames[numStabilizers], token );
        _strlwr( stabilizerNames[numStabilizers] );
        token = Com_Parse( &cursor );
        if ( !cursor ) {
            Error( "no bone stabilizer name specified for %s", stabilizerNames[numStabilizers] );
        }
        strcpy( stabilizerTargets[numStabilizers], token );
        _strlwr( stabilizerTargets[numStabilizers] );
        numStabilizers++;
        token = Com_Parse( &cursor );
    }
}

void SkelModel::LoadObjects( Script *script ) {
	script->MatchToken( "NUMOBJECTS", true );
	int count = script->GetInteger( false );
	model.objects = new char[count][64];
	memset( model.objects, 0, count * sizeof( *model.objects ) );
	model.numObjects = 0;
	for ( int i = 0; i < count; i++ ) {
		script->MatchToken( "OBJECT", true );
		char *object = model.objects[model.numObjects];
		script->GetInteger( false );
		memset( object, 0, sizeof( model.objects[0] ) );
		strncpy( object, script->GetToken( false ), sizeof( model.objects[0] ) - 1 );
		model.numObjects++;
	}
}

void SkelModel::LogMessage( const char *message ) {
    if ( errorLogName ) {
        if ( !errorLogFile ) {
            errorLogFile = fopen( errorLogName, "wt" );
            if ( !errorLogFile ) {
                char path[1024];
                _snprintf( path, sizeof( path ), "%sexport_errors", (*g_cv).GetSourceRootDirectory() );
                path[sizeof( path ) - 1] = 0;
                CreateDirectory( path, NULL );
                strncat( path, "/models", sizeof( path ) );
                path[sizeof( path ) - 1] = 0;
                CreateDirectory( path, NULL );
                errorLogFile = fopen( errorLogName, "wt" );
                if ( !errorLogFile ) {
                    printf( "ERROR: Failed to open '%s'\n", errorLogName );
                    return;
                }
            }
            (*g_cv).AddDebugFile( errorLogName );
            assert( errorLogFile );
        }
        fprintf( errorLogFile, "%s", message );
    }
}

void SkelModel::CloseErrorLog() {
    if ( errorLogFile ) fclose( errorLogFile );
}

bool SkelModel::ReadMaterialHeader( MaterialHeader *header, FILE *file ) {
    return fread( header, sizeof( *header ), 1, file ) == 1;
}

static void InsertLanguageDirectory( const char *path, char *out, int fullDirSize ) {
	const char *main;
	int posIndex;

	main = strstr( path, "/raw/" );
	if ( !main ) {
		I_strncpyz( out, path, fullDirSize );
		return;
	}
	main += 5;
	posIndex = main - path;
	assert( posIndex + 1 <= fullDirSize );
	I_strncpyz( out, path, posIndex + 1 );
	I_strncpyz( out + posIndex, "english", fullDirSize - posIndex );
	posIndex += 7;
	I_strncpyz( out + posIndex, main - 1, fullDirSize - posIndex );
}

FILE *OpenMaterialFile( const char *directory, const char *name, char *path ) {
    char localized[256];
    sprintf( path, "%s%s", directory, name );
    FILE *file = fopen( path, "rb" );
    if ( !file ) {
        I_strncpyz( localized, path, sizeof( localized ) );
        InsertLanguageDirectory( localized, path, sizeof( localized ) );
        file = fopen( path, "rb" );
    }
    return file;
}

bool SkelModel::LoadMaterialHeader( const char *name, MaterialHeader *header ) {
    char path[256];
    FILE *file = OpenMaterialFile( materialDirectory, name, path );
    if ( !file ) {
        file = OpenMaterialFile( alternateMaterialDirectory, name, path );
        if ( !file ) {
            Error( "Can't find material [%s] in directory '%s' or '%s'", name, (char *)materialDirectory, (char *)alternateMaterialDirectory );
            return false;
        }
    }
    if ( !ReadMaterialHeader( header, file ) ) {
        fclose( file );
        printf( "*** WARNING: Error reading material [%s] ***\n", name );
        return false;
    }
    fclose( file );
    (*g_cv).AddSourceFile( path );
    return true;
}

void SkelModel::ReadMaterials( Script *script, SkinOverride *overrides, int numOverrides ) {
	int count, size, i;
	MaterialName *material;

	script->MatchToken( "NUMMATERIALS", true );
	count = script->GetInteger( false );
	size = ( numOverrides + count * 2 ) * sizeof( MaterialName );
	model.materials = new MaterialName[numOverrides + count * 2];
	memset( model.materials, 0, size );
	model.numMaterials = 0;
	for ( i = 0; i < count; i++ ) {
		script->MatchToken( "MATERIAL", true );
		material = &model.materials[model.numMaterials++];
		script->GetInteger( false );
		memset( material->name, 0, sizeof( material->name ) );
		strncpy( material->name, script->GetToken( false ), sizeof( material->name ) - 1 );
		_strlwr( material->name );
		material->selectedName = material->name;
        if ( overrides && numOverrides ) {
            for ( int j = 0; j < numOverrides; j++ ) {
                if ( !strcmp( overrides[j].material, material->name ) ) {
                    material->selectedName = overrides[j].skin;
                    break;
                }
            }
        }
        LoadMaterialHeader( material->selectedName, &material->properties );
        if ( material->properties.isFoliage ) {
            hasFoliage = true;
        }
        if ( radialNormals ) {
            material->radialNormals = (material->properties.toolFlags & 8) != 0;
        }
		script->GetToken( false );
		script->GetToken( false );
		script->MatchToken( "COLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "TRANSPARENCY", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "AMBIENTCOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "INCANDESCENCE", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "COEFFS", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "GLOW", true );
		script->GetFloat( false );
		script->GetInteger( false );
		script->MatchToken( "REFRACTIVE", true );
		script->GetInteger( false );
		script->GetFloat( false );
		script->MatchToken( "SPECULARCOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "REFLECTIVECOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "REFLECTIVE", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "BLINN", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "PHONG", true );
		script->GetFloat( false );
	}
}

static MaterialName *FindImage( MaterialName *skins, const char *name, int count ) {
	int i = 0;
	if ( count > 0 ) {
		MaterialName *skin = skins;
		do {
			if ( !_stricmp( name, skin->name ) ) {
				return skin;
			}
			i++;
			skin++;
		} while ( i < count );
	}
	return 0;
}

MaterialName *SkelModel::FindImage( const char *name ) {
	return ::FindImage( model.materials, name, model.numMaterials );
}

void SkelModel::SetBoneWriteOffset( ModelBone *bone, int force ) {
    bone->writeOffset = writeOffsets;
    if ( !force ) {
        for ( int parent = bone->parent; parent >= 0; parent = model.bones[parent].parent ) {
            if ( !strcmp( model.bones[parent].name, "j_gun" ) ) bone->writeOffset = 1;
        }
    }
}

void Animation::LoadBones( Script &script ) {
	int i, j, k;
	int parent, number;
	Bone *bone;
	char name[MODEL_NAME_LEN];
	script.MatchToken( "NUMBONES", true );
	model.numFileBones = script.GetInteger( false );
	model.numbones = numStabilizers + numControllers + model.numFileBones;
	if ( model.numbones > MAX_BONES ) {
		script.Error( "Too many bones in model.  Numbones (including bone controllers & bone stabilizers) cannot exceed %d.", MAX_BONES );
	}
	model.bones = new Bone[model.numbones];
	model.fileToModel = new int[model.numFileBones];
	for ( i = 0; i < model.numFileBones; i++ ) {
		model.fileToModel[i] = i;
	}
	memset( controllerUsed, 0, sizeof( controllerUsed ) );
	memset( stabilizerUsed, 0, sizeof( stabilizerUsed ) );
	bone = model.bones;
	for ( i = 0; i < model.numFileBones; i++, bone++ ) {
		script.MatchToken( "BONE", true );
		number = script.GetInteger( false );
		if ( number != i ) {
			script.Error( "Bone number %i out of sync", number );
		}
		parent = script.GetInteger( false );
		if ( parent < -1 || parent >= model.numFileBones ) {
			script.Error( "Parent bone out of range for bone %i", number );
		}
		if ( parent != -1 ) {
			parent = model.fileToModel[parent];
		}
		strncpy( name, script.GetString( false ), MODEL_NAME_LEN - 1 );
		_strlwr( name );
		for ( j = 0; j < numStabilizers; j++ ) {
			if ( !_stricmp( name, stabilizerBone[j] ) ) {
				if ( parent == -1 ) {
					script.Error( "Bone stabilizers not allowed on root bone %s", stabilizerBone[j] );
				}
				bone->fileIndex = model.fileToModel[i];
				bone->set = false;
				bone->parent = parent;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, stabilizerName[j], MODEL_NAME_LEN - 1 );
				bone->stabilizer = 1;
				stabilizerUsed[j] = 1;
				SetBoneWriteOffset( bone, useBones );
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				parent = bone->fileIndex;
				bone++;
				for ( k = j + 1; k < numStabilizers; k++ ) {
					if ( !_stricmp( bone->name, stabilizerBone[k] ) ) {
						script.Error( "More than one bone stabilizers on %s", stabilizerBone[k] );
					}
				}
				break;
			}
		}
		bone->fileIndex = model.fileToModel[i];
		bone->set = false;
		bone->parent = parent;
		bone->stabilizer = 0;
		memset( bone->name, 0, MODEL_NAME_LEN );
		strncpy( bone->name, name, MODEL_NAME_LEN - 1 );
		SetBoneWriteOffset( bone, useBones );
		for ( j = 0; j < numControllers; j++ ) {
			if ( !_stricmp( bone->name, controllerBone[j] ) ) {
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				bone++;
				bone->fileIndex = model.fileToModel[i];
				bone->set = false;
				bone->parent = bone->fileIndex - 1;
				
				assert( (bone->parent >= 0) && (bone->parent < model.numbones) );

				bone->stabilizer = 0;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, controllerName[j], MODEL_NAME_LEN - 1 );
				_strlwr( bone->name );
				SetBoneWriteOffset( bone, useBones );
				controllerUsed[j] = 1;
				for ( k = j + 1; k < numControllers; k++ ) {
					if ( !_stricmp( bone->name, controllerBone[k] ) ) {
						script.Error( "More than one bone controller on %s", controllerBone[k] );
					}
				}
				break;
			}
		}
	}

	// Every requested helper must name an exported bone.
	for ( i = 0; i < numControllers; i++ ) {
		if ( !controllerUsed[i] ) {
			Error( "bone '%s' for bone controller '%s' not found", controllerBone[i], controllerName[i] );
		}
	}

	for ( i = 0; i < numStabilizers; i++ ) {
		if ( !stabilizerUsed[i] ) {
			Error( "bone '%s' for bone stabilizer '%s' not found", stabilizerBone[i], stabilizerName[i] );
		}
	}

	// Controllers and stabilizers also participate in name lookup.
	// Reject collisions after all of them have been inserted.
	bone = model.bones;
	for ( i = 0; i < model.numbones; i++, bone++ ) {
		for ( j = i + 1; j < model.numbones; j++ ) {
			if ( !_stricmp( bone->name, model.bones[j].name ) ) {
				Error( "duplicate bone '%s'", bone->name );
			}
		}
	}
}

void SkelModel::LoadBones( Script *script ) {
	int i, j, k;
	int parent, number;
	ModelBone *bone;
	char name[MODEL_NAME_LEN];
	ModelData &model = this->model;

	script->MatchToken( "NUMBONES", true );
	model.numRootBones = script->GetInteger( false );
	model.numbones = numStabilizers + numControllers + model.numRootBones;
	if ( model.numbones > MAX_BONES ) {
		script->Error( "Too many bones in model.  Numbones (including bone controllers & bone stabilizers) cannot exceed %d.", MAX_BONES );
	}
	model.bones = new ModelBone[model.numbones];
	model.boneRemap = new int[model.numRootBones];
	for ( i = 0; i < model.numRootBones; i++ ) {
		model.boneRemap[i] = i;
	}
	memset( controllerUsed, 0, sizeof( controllerUsed ) );
	memset( stabilizerUsed, 0, sizeof( stabilizerUsed ) );

	bone = model.bones;
	for ( i = 0; i < model.numRootBones; i++, bone++ ) {
		script->MatchToken( "BONE", true );
		number = script->GetInteger( false );
		if ( number != i ) {
			script->Error( "Bone number %i out of sync", number );
		}
		parent = script->GetInteger( false );
		if ( parent < -1 || parent >= model.numRootBones ) {
			script->Error( "Parent bone out of range for bone %i", number );
		}
		if ( parent != -1 ) {
			parent = model.boneRemap[parent];
		}
		strncpy( name, script->GetString( false ), MODEL_NAME_LEN - 1 );
		_strlwr( name );

		for ( j = 0; j < numStabilizers; j++ ) {
			if ( !_stricmp( name, stabilizerNames[j] ) ) {
				if ( parent == -1 ) {
					script->Error( "Bone stabilizers not allowed on root bone %s", stabilizerNames[j] );
				}
				bone->fileIndex = model.boneRemap[i];
				bone->set = false;
				bone->parent = parent;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, stabilizerTargets[j], MODEL_NAME_LEN - 1 );
				bone->stabilizer = 1;
				stabilizerUsed[j] = 1;
                SetBoneWriteOffset( bone, writeOffsets );
				for ( k = i; k < model.numRootBones; k++ ) {
					model.boneRemap[k]++;
				}
				parent = bone->fileIndex;
				bone++;
				for ( k = j + 1; k < numStabilizers; k++ ) {
					if ( !_stricmp( bone->name, stabilizerNames[k] ) ) {
						script->Error( "More than one bone stabilizers on %s", stabilizerNames[k] );
					}
				}
				break;
			}
		}

		bone->fileIndex = model.boneRemap[i];
		bone->set = false;
		bone->parent = parent;
		bone->stabilizer = 0;
		memset( bone->name, 0, MODEL_NAME_LEN );
		strncpy( bone->name, name, MODEL_NAME_LEN - 1 );
        SetBoneWriteOffset( bone, writeOffsets );

		for ( j = 0; j < numControllers; j++ ) {
			if ( !_stricmp( bone->name, controllerNames[j] ) ) {
				for ( k = i; k < model.numRootBones; k++ ) {
					model.boneRemap[k]++;
				}
				bone++;
				bone->fileIndex = model.boneRemap[i];
				bone->set = false;
				bone->parent = bone->fileIndex - 1;
				assert( (bone->parent >= 0) && (bone->parent < model.numbones) );
				bone->stabilizer = 0;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, controllerTargets[j], MODEL_NAME_LEN - 1 );
				_strlwr( bone->name );
                SetBoneWriteOffset( bone, writeOffsets );
				controllerUsed[j] = 1;
				for ( k = j + 1; k < numControllers; k++ ) {
					if ( !_stricmp( bone->name, controllerNames[k] ) ) {
						script->Error( "More than one bone controller on %s", controllerNames[k] );
					}
				}
				break;
			}
		}
	}

	for ( i = 0; i < numControllers; i++ ) {
		if ( !controllerUsed[i] ) {
			Error( "bone '%s' for bone controller '%s' not found", controllerNames[i], controllerTargets[i] );
		}
	}
	for ( i = 0; i < numStabilizers; i++ ) {
		if ( !stabilizerUsed[i] ) {
			Error( "bone '%s' for bone stabilizer '%s' not found", stabilizerNames[i], stabilizerTargets[i] );
		}
	}
	bone = model.bones;
	for ( i = 0; i < model.numbones; i++, bone++ ) {
		for ( j = i + 1; j < model.numbones; j++ ) {
			if ( !_stricmp( bone->name, model.bones[j].name ) ) {
				Error( "duplicate bone '%s'", bone->name );
			}
		}
	}
}

bool VertsMatch( const ModelVert *a, const ModelVert *b, int tolerant ) {
	const Blend *blendA, *blendB;
	float tolerance;
	int i, j;

	if ( a->numbones != b->numbones ) {
		return false;
	}
	if ( !tolerant ) tolerance = 0;
    else tolerance = min( a->minEdgeLength, b->minEdgeLength );
	if ( Vec3DistanceSq( a->pos, b->pos ) > tolerance * tolerance * 0.01f * 0.01f ) {
		return false;
	}
	blendA = a->blend;
	for ( i = 0; i < a->numbones; i++, blendA++ ) {
		blendB = b->blend;
		for ( j = 0; j < b->numbones; j++, blendB++ ) {
			if ( blendA->bone == blendB->bone ) {
				if ( fabs( blendA->weight - blendB->weight ) < 0.01f ) {
					break;
				}
				return false;
			}
		}
		if ( j == b->numbones ) {
			return false;
		}
	}
	return true;
}

int SkelModel::FindVertex( const ModelVert *vert ) {
	int i;

	for ( i = 0; i < model.numverts; i++ ) {
		ModelVert *other = &model.verts[i];

		if ( VertsMatch( vert, other, vert->merged || other->merged ) ) {
			return i;
		}
	}
	return model.numverts;
}

void SkelModel::LogTriangle( ModelFace *face, const char *message ) {
	assert( face );
	assert( model.objects );
	assert( model.materials );
	const char *objectName = model.objects[face->object];
	const char *materialName = model.materials[face->material].name;
	const ModelVert *v[3];
	v[0] = &model.verts[face->corners[0].index];
	v[1] = &model.verts[face->corners[1].index];
	v[2] = &model.verts[face->corners[2].index];

	LogMessage( va( "\nError:Triangle:%s\n", message ) );
	LogMessage( va( "Object:%s\n", objectName ) );
	LogMessage( va( "Material:%s\n", materialName ) );
	LogMessage( va( "Vert1:%f,%f,%f\n", v[0]->pos[0], v[0]->pos[1], v[0]->pos[2] ) );
	LogMessage( va( "Vert2:%f,%f,%f\n", v[1]->pos[0], v[1]->pos[1], v[1]->pos[2] ) );
	LogMessage( va( "Vert3:%f,%f,%f\n", v[2]->pos[0], v[2]->pos[1], v[2]->pos[2] ) );
	LogMessage( va( "ErrorEnd:Triangle:%s\n", message ) );
}

void SkelModel::LogVertex( ModelVert *vert, const char *message ) {
	assert( vert );
	LogMessage( va( "\nError:Vertex:%s\n", message ) );
	LogMessage( va( "Offset:%f,%f,%f\n", vert->pos[0], vert->pos[1], vert->pos[2] ) );
	LogMessage( va( "ErrorEnd:Vertex:%s\n", message ) );
}

void SkelModel::ReadFaces( Script *script ) {
	ModelFace *face;
	FaceCorner *facevert;
	int i, j;

	script->MatchToken( "NUMFACES", true );
	model.numfaces = script->GetInteger( false );
	model.faces = new ModelFace[model.numfaces];
	face = model.faces;
	for ( i = 0; i < model.numfaces; i++ ) {
		script->MatchToken( "TRI", true );
		face->object = script->GetInteger( false );
		face->material = script->GetInteger( false );
		if ( face->material == -1 ) {
			script->Error( "Face with no material - xmodel needs to be re-exported" );
		}
		face->unused = script->GetInteger( false );
		face->bUsed = false;
		script->GetInteger( false );
		facevert = face->corners;
		for ( j = 0; j < 3; j++, facevert++ ) {
			int index;

			script->MatchToken( "VERT", true );
			index = script->GetInteger( false );
			if ( index < 0 || index >= model.numSourceVerts ) {
				script->Error( "Vertex index out of range" );
			}
			facevert->index = index;
			script->MatchToken( "NORMAL", true );
			facevert->normal[0] = script->GetFloat( false );
			facevert->normal[1] = script->GetFloat( false );
			facevert->normal[2] = script->GetFloat( false );
			if ( Vec3Normalize( facevert->normal ) == 0.0f ) {
				script->Error( "Vertex normal is 0" );
			}
            assert( fabs( Vec3LengthSq( facevert->normal ) - 1 ) < EQUAL_EPSILON );
			script->MatchToken( "COLOR", true );
			facevert->color[0] = script->GetFloat( false );
			facevert->color[1] = script->GetFloat( false );
			facevert->color[2] = script->GetFloat( false );
			facevert->color[3] = script->GetFloat( false );
			const vec4_t unsetColor = { -1.0f, -1.0f, -1.0f, -1.0f };
			if ( Vec4Compare( facevert->color, unsetColor ) ) {
				Vec4Set( facevert->color, 1.0f, 1.0f, 1.0f, 1.0f );
			}
			script->MatchToken( "UV", true );
			int numUVs = script->GetInteger( false );
			facevert->st[0] = script->GetFloat( false );
			facevert->st[1] = script->GetFloat( false );
			for ( int uvIndex = 1; uvIndex < numUVs; uvIndex++ ) {
				script->GetFloat( false );
				script->GetFloat( false );
			}
		}
		face++;
	}
}

void SkelModel::CalculateFaceTangents() {
	ModelFace *face;
	int i, j;
	float plane[4];
	const float *p[3];
	const float *st[3];

	for ( i = 0; i < model.numfaces; i++ ) {
		face = &model.faces[i];
		for ( j = 0; j < 3; ++j ) {
			p[j] = model.verts[face->corners[j].index].pos;
			st[j] = face->corners[j].st;
		}
		TangentSpace_TriangleTangents( p[0], p[1], p[2], st[0], st[1], st[2], face->tangent, face->binormal );

        const vec3_t zero = { 0, 0, 0 };
        if ( VectorCompare( face->tangent, zero ) || VectorCompare( face->binormal, zero ) ) {
            if ( Vec2LengthSq( face->corners[0].st ) ||
                 Vec2LengthSq( face->corners[1].st ) ||
                 Vec2LengthSq( face->corners[2].st ) ) {
                LogTriangle( face, "Texture stretching" );
            }
            if ( !PlaneFromPoints( plane, p[0], p[1], p[2] ) ) {
                LogTriangle( face, "Degenerate triangle" );
                for ( j = i + 1; j < model.numfaces; j++ ) model.faces[j - 1] = model.faces[j];
                model.numfaces--;
                i--;
                continue;
            }
            PerpendicularVector( plane, face->tangent );
            Vec3Cross( plane, face->tangent, face->binormal );
        }
        assert( fabs( Vec3LengthSq( face->tangent ) - 1 ) < EQUAL_EPSILON );
        assert( fabs( Vec3LengthSq( face->binormal ) - 1 ) < EQUAL_EPSILON );
    }
}

void SkelModel::ReadModel( Script *script ) {
	int version;

	script->MatchToken( "MODEL", true );
	script->MatchToken( "VERSION", true );
	version = script->GetInteger( false );
	if ( version != 6 ) {
		script->Error( "Expecting version %d but found version %d.\n", 6, version );
	}
	LoadBones( script );
	if ( model.numbones <= 0 ) {
		Error( "model has no bones" );
	}
	ReadBasePose( script );
	ReadVerts( script );
	ReadFaces( script );
}

void SkelModel::ReadVerts( Script *script ) {
	int i, j;
	ModelVert *vert;
	Blend *blend;

	script->MatchToken( "NUMVERTS", true );
	model.numSourceVerts = script->GetInteger( false );
	model.verts = new ModelVert[model.numSourceVerts];
	model.vertsSaved = new ModelVert[model.numSourceVerts];
	memset( model.verts, 0, model.numSourceVerts * sizeof( ModelVert ) );
	model.vertRemap = new int[model.numSourceVerts];
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		vert = &model.verts[i];
		script->MatchToken( "VERT", true );
		if ( script->GetInteger( false ) != i ) {
			script->Error( "Vertex number out of sync" );
		}
		script->MatchToken( "OFFSET", true );
		script->GetVector( vert->pos, false );
		script->MatchToken( "BONES", true );
		vert->numbones = script->GetInteger( false );
		if ( vert->numbones >= MAX_VERT_BLENDS ) {
			Error( "Exceeded %d bones on vertex %d\n", MAX_VERT_BLENDS, i );
		}
		for ( blend = vert->blend, j = 0; j < vert->numbones; j++, blend++ ) {
			script->MatchToken( "BONE", true );
			blend->bone = script->GetInteger( false );
			if ( blend->bone < 0 || blend->bone >= model.numRootBones ) {
				script->Error( "Vertex %d has bad bone\n", j, blend->bone );
			}
			blend->bone = model.boneRemap[blend->bone];
			blend->weight = script->GetFloat( false );
			if ( blend->weight < 0 ) {
				script->Error( "Vertex %d has negative weight %.2f\n", j, blend->weight );
			}
		}
		NormalizeBlends( vert, i );
	}
}

void Animation::LoadBasePose( Script &script ) {
	int i;
	BoneFrame *originBone = 0;
	model.numframes = 1;
	model.frames = new Frame[1];
	model.frames[0].bones = new BoneFrame[model.numbones];
	for ( i = 0; i < model.numbones; i++ ) {
		model.frames[0].bones[i].set = 0;
	}
	for ( i = 0; i < model.numFileBones; i++ ) {
		script.MatchToken( "BONE", true );
		if ( script.GetInteger( false ) != i ) {
			script.Error( "Bone number out of sync" );
		}
		BoneFrame *bone = &model.frames[0].bones[model.fileToModel[i]];
		bone->set = 1;
		script.MatchToken( "OFFSET", true );
		script.GetVector( bone->offset, false );
		script.MatchToken( "SCALE", true );
		script.GetVector( bone->scale, false );
		script.MatchToken( "X", true );
		script.GetVector( bone->axis[0], false );
		script.MatchToken( "Y", true );
		script.GetVector( bone->axis[1], false );
		script.MatchToken( "Z", true );
		script.GetVector( bone->axis[2], false );
	}
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !_stricmp( model.bones[i].name, "tag_origin" ) ) {
				originBone = &model.frames[0].bones[i];
				break;
			}
		}
		if ( !originBone ) {
			script.Error( "Model does not have a tag_origin bone" );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		BoneFrame *bone = &model.frames[0].bones[i];
		if ( !bone->set ) {
			
				assert( i != model.numbones - 1 );
			if ( model.bones[i].stabilizer ) {
				BoneFrame *parent = &model.frames[0].bones[model.bones[i].parent];
				VectorCopy( parent->offset, bone->offset );
				VectorCopy( parent->scale, bone->scale );
				AxisCopy( originBone->axis, bone->axis );
			} else {
				BoneFrame *next = &model.frames[0].bones[i + 1];
				VectorCopy( next->offset, bone->offset );
				VectorCopy( next->scale, bone->scale );
				AxisCopy( next->axis, bone->axis );
			}
		}
	}
}

void SkelModel::ReadBasePose( Script *script ) {
	BonePose *pose;
	BonePose *tagPose = 0;
	int i;

	model.numframes = 1;
	model.poses = new BonePoses[1];
	model.poses[0].bones = new BonePose[model.numbones];
	for ( i = 0; i < model.numbones; i++ ) {
		model.poses[0].bones[i].set = 0;
	}
	for ( i = 0; i < model.numRootBones; i++ ) {
		script->MatchToken( "BONE", true );
		if ( script->GetInteger( false ) != i ) {
			script->Error( "Bone number out of sync" );
		}
		pose = &model.poses[0].bones[model.boneRemap[i]];
		pose->set = 1;
		script->MatchToken( "OFFSET", true );
		script->GetVector( pose->offset, false );
		script->MatchToken( "SCALE", true );
		script->GetVector( pose->scale, false );
		script->MatchToken( "X", true );
		script->GetVector( pose->axis[0], false );
		script->MatchToken( "Y", true );
		script->GetVector( pose->axis[1], false );
		script->MatchToken( "Z", true );
		script->GetVector( pose->axis[2], false );
	}
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !_stricmp( model.bones[i].name, "tag_origin" ) ) {
				tagPose = &model.poses[0].bones[i];
				break;
			}
		}
		if ( !tagPose ) {
			script->Error( "Model does not have a tag_origin bone" );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		pose = &model.poses[0].bones[i];
		if ( pose->set ) {
			continue;
		}
		assert( i != model.numbones - 1 );
		if ( model.bones[i].stabilizer ) {
			BonePose *parentPose = &model.poses[0].bones[model.bones[i].parent];

			VectorCopy( parentPose->offset, pose->offset );
			VectorCopy( parentPose->scale, pose->scale );
			AxisCopy( tagPose->axis, pose->axis );
		} else {
			BonePose *nextPose = &model.poses[0].bones[i + 1];

			VectorCopy( nextPose->offset, pose->offset );
			VectorCopy( nextPose->scale, pose->scale );
			AxisCopy( nextPose->axis, pose->axis );
		}
	}
}

bool SkelModel::VertsEqual( int a, int b ) {
	float tolerance;
	int i;

	if ( a == b ) {
		return true;
	}
	if ( model.verts[a].numbones != model.verts[b].numbones ) {
		return false;
	}
	if ( model.verts[a].numbones == 1 ) {
		tolerance = 0.2f * 0.2f;
	} else {
		tolerance = 0.001f * 0.001f;
	}
	if ( Vec3DistanceSq( model.verts[a].pos, model.verts[b].pos ) > tolerance ) {
		return false;
	}
	for ( i = 0; i < model.verts[a].numbones; i++ ) {
		if ( model.verts[a].blend[i].bone != model.verts[b].blend[i].bone || model.verts[a].blend[i].weight != model.verts[b].blend[i].weight ) {
			return false;
		}
	}
	return true;
}

int SkelModel::AddSurfaceVert( ModelSurface *surf, FaceCorner *corner, int object, int material, const float *tangent, const float *binormal ) {
	SurfVert *vert, *newVerts;
	vec3_t normal;
	float tolerance, normalTolerance;
	int vertIndex, bone;
	int i;
	float st[2];
	float delta[2];
	unsigned char color[4];

	vertIndex = corner->index;
	st[0] = corner->st[0];
	st[1] = corner->st[1];
	if ( model.materials[material].radialNormals ) {
		Vec3Sub( model.verts[vertIndex].pos, radialOrigin, normal );
		Vec3Sub( normal, model.poses[0].bones[0].offset, normal );
        if ( Vec3Normalize( normal ) == 0.0f ) {
            throw "Using radial normals, but vertex was at radialOrigin. Suggest you move the radialOrigin, or move the vertex at the origin, or (only if appropriate) disable radial normals in model or on material.";
        }
	} else {
		normal[0] = corner->normal[0];
		normal[1] = corner->normal[1];
		normal[2] = corner->normal[2];
	}
	if ( model.verts[vertIndex].numbones == 1 ) {
		bone = model.verts[vertIndex].blend[0].bone;
	} else {
		bone = -1;
	}
	color[0] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[0] ) ) * 255.0f );
	color[1] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[1] ) ) * 255.0f );
	color[2] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[2] ) ) * 255.0f );
	color[3] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[3] ) ) * 255.0f );
	if ( model.verts[vertIndex].merged ) {
		tolerance = 0.01f;
		normalTolerance = 0.01f;
	} else {
		tolerance = 1e-5f;
		normalTolerance = 1.0f / 255;
	}
	vert = surf->verts;
	assert( surf->numverts <= surf->maxnumverts );
	if ( surf->numverts == surf->maxnumverts ) {
		surf->maxnumverts = surf->maxnumverts ? surf->maxnumverts * 2 : 1024;
		newVerts = new SurfVert[surf->maxnumverts];
		if ( vert ) {
			memcpy( newVerts, vert, surf->numverts * sizeof( SurfVert ) );
			delete[] vert;
		}
		surf->verts = newVerts;
		vert = newVerts;
	}
	for ( i = 0; i < surf->numverts; i++, vert++ ) {
		delta[0] = fabs( vert->st[0] - st[0] );
		delta[1] = fabs( vert->st[1] - st[1] );

		if ( !VertsEqual( vert->index, vertIndex ) ) {
			continue;
		}
		if ( delta[0] > tolerance || delta[1] > tolerance ) {
			continue;
		}
		if ( Vec3Distance( vert->normal, normal ) > normalTolerance ) {
			continue;
		}
		if ( *(int *)vert->color != *(int *)color ) {
			continue;
		}
		if ( Vec3Dot( vert->tangent, tangent ) < 0 ) {
			continue;
		}
		if ( Vec3Dot( vert->binormal, binormal ) < 0 ) {
			continue;
		}
		if ( vert->bone != bone ) {
			vert->bone = -1;
		}
		return i;
	}
	vert->index = vertIndex;
	vert->bone = bone;
	Vec3Copy( model.verts[vertIndex].pos, vert->pos );
	Vec2Copy( st, vert->st );
	memcpy( vert->color, color, sizeof( vert->color ) );
	Vec3Copy( normal, vert->normal );
    assert( fabs( Vec3LengthSq( vert->normal ) - 1 ) < EQUAL_EPSILON );
	Vec3Copy( tangent, vert->tangent );
	Vec3Copy( binormal, vert->binormal );
	vert->deformingOnly = 1;
	surf->numverts++;
	return i;
}

int SkelModel::AddSurfaceTri( ModelSurface *surf, FaceCorner *corners, int object, int material, const float *tangent, const float *binormal ) {
	int numtris, numverts;
	int *index;
	int i;
	FaceCorner *corner;
	SurfTri *newTris;

	if ( IsDegenerateTriangle( corners[0].index, corners[1].index, corners[2].index ) ) {
		return -1;
	}
	assert( surf->numtris <= surf->maxnumtris );
	if ( surf->numtris == surf->maxnumtris ) {
		surf->maxnumtris = surf->maxnumtris ? surf->maxnumtris * 2 : 64;
		newTris = new SurfTri[surf->maxnumtris];
		if ( surf->tris ) {
			memcpy( newTris, surf->tris, surf->numtris * sizeof( SurfTri ) );
			delete[] surf->tris;
		}
		surf->tris = newTris;
	}
	numtris = surf->numtris;
	numverts = surf->numverts;
	index = surf->tris[numtris].index;
	for ( corner = corners, i = 0; i < 3; i++, corner++ ) {
		index[i] = AddSurfaceVert( surf, corner, object, material, tangent, binormal );
	}
	if ( index[0] == index[1] || index[0] == index[2] || index[1] == index[2] ) {
		surf->numverts = numverts;
		return -1;
	}
	surf->numtris++;
	return numtris;
}

int ModelSurface::ResolveVertexBones() {
	int changed = 0;
	int i;

	for ( i = 0; i < numtris; i++ ) {
		if ( verts[tris[i].index[0]].bone != verts[tris[i].index[1]].bone || verts[tris[i].index[0]].bone != verts[tris[i].index[2]].bone ) {
			verts[tris[i].index[0]].bone = -1;
			verts[tris[i].index[1]].bone = -1;
			verts[tris[i].index[2]].bone = -1;
			changed = 1;
		}
	}
	return changed;
}

ModelSurface *SkelModel::AddSurface( int material, int bone ) {
	ModelSurface *surfaces;
	ModelSurface *surf;
	int i;

	if ( model.numsurfaces == model.maxsurfaces ) {
		model.maxsurfaces *= 2;
		surfaces = new ModelSurface[model.maxsurfaces];
		for ( i = 0; i < model.numsurfaces; i++ ) {
			surfaces[i] = model.surfaces[i];
		}
		delete[] model.surfaces;
		model.surfaces = surfaces;
	}
	surf = &model.surfaces[model.numsurfaces];
	memset( surf, 0, sizeof( *surf ) );
	surf->material = material;
	surf->boneIndex = bone;
	model.numsurfaces++;
	return surf;
}

void SkelModel::BuildSurface( int object, int mtlId ) {
	ModelSurface surf;
	ModelSurface *current;
	ModelFace *face;
	int i, j, firstSurface, bone;

	assert( mtlId >= 0 );
	firstSurface = model.numsurfaces;
	current = 0;
	memset( &surf, 0, sizeof( surf ) );
	for ( i = 0, face = model.faces; i < model.numfaces; i++, face++ ) {
		if ( face->object == object && face->material == mtlId ) {
			assert( !face->bUsed );
			face->bUsed = true;
			face->loadIndex = AddSurfaceTri( &surf, face->corners, face->object, mtlId, face->tangent, face->binormal );
			if ( face->loadIndex < 0 ) {
				LogTriangle( face, "Degenerate triangle" );
				face->material = -1;
			}
		}
	}
	while ( surf.ResolveVertexBones() ) {
	}
	for ( i = 0, face = model.faces; i < model.numfaces; i++, face++ ) {
		if ( face->object == object && face->material == mtlId ) {
			assert( face->loadIndex >= 0 );
			bone = surf.verts[surf.tris[face->loadIndex].index[0]].bone;
			for ( j = firstSurface; j < model.numsurfaces; j++ ) {
				current = &model.surfaces[j];
				if ( current->boneIndex == bone ) {
					break;
				}
			}
			if ( j == model.numsurfaces ) {
				current = AddSurface( mtlId, bone );
			}
			face->loadIndex = AddSurfaceTri( current, face->corners, face->object, mtlId, face->tangent, face->binormal );
			if ( face->loadIndex >= 0 ) {
				model.unusedFaces--;
			} else {
				LogTriangle( face, "Degenerate triangle" );
				face->material = -1;
			}
		}
	}
	FreeSurface( &surf );
	for ( i = firstSurface; i < model.numsurfaces; i++ ) {
		if ( current->numverts >= MODELSURF_MAX_VERTICES ) {
			Error( "Object [%s] with material [%s] has %i > %i vertices on %i triangles.\nBug it (MODELSURF_MAX_VERTICES may be too small.)\n", model.objects[object], model.materials[mtlId].name, current->numverts, MODELSURF_MAX_VERTICES, current->numtris );
		}
	}
}

static void SurfVertToCorner( const SurfVert *vert, FaceCorner *corner ) {
	corner->index = vert->index;
	Vec2Copy( vert->st, corner->st );
	VectorCopy( vert->normal, corner->normal );
	corner->color[0] = vert->color[0] * ( 1.0f / 255 );
	corner->color[1] = vert->color[1] * ( 1.0f / 255 );
	corner->color[2] = vert->color[2] * ( 1.0f / 255 );
	corner->color[3] = vert->color[3] * ( 1.0f / 255 );
	corner->next = 0;
	corner->prev = 0;
}

void SkelModel::BuildSurfaces( bool pieces ) {
	int i, j, numtris, firstSurface;
	ModelSurface *surf;

	model.maxsurfaces = model.numObjects * model.numMaterials;
	model.surfaces = new ModelSurface[model.maxsurfaces];
	memset( model.surfaces, 0, model.maxsurfaces * sizeof( ModelSurface ) );
	model.unusedFaces = model.numfaces;
	model.numsurfaces = 0;
	for ( i = 0; i < model.numMaterials; i++ ) {
		firstSurface = model.numsurfaces;
		for ( j = 0; j < model.numObjects; j++ ) {
			BuildSurface( j, i );
		}
		SortAndMergeSurfaces( firstSurface, pieces );
	}
	numtris = 0;
	for ( i = 0; i < model.numsurfaces; i++ ) {
		numtris += model.surfaces[i].numtris;
	}
	assertMsg( model.numfaces == numtris + model.unusedFaces, va( "%i != %i + %i", model.numfaces, numtris, model.unusedFaces ) );
	delete[] model.faces;
	model.faces = 0;
	if ( (model.numsurfaces > 32 && !pieces) || model.numsurfaces > 48 ) {
        int maxSurfaces = pieces ? 48 : 32;
		printf( "model %s has %i > %i surfaces\n", model.name, model.numsurfaces, maxSurfaces );
		for ( i = 0; i < model.numsurfaces; i++ ) {
			surf = &model.surfaces[i];
			printf( "  %s(%d) surface with material %s and %i triangles\n", surf->boneIndex < 0 ? "skinned" : "rigid", surf->boneIndex, model.materials[surf->material].name, surf->numtris );
		}
		Error( "model %s has %i > %i surfaces\n", model.name, model.numsurfaces, maxSurfaces );
	}
}

bool SkelModel::MergeSurfaces( ModelSurface *surf0, ModelSurface *surf1, bool pieces ) {
	FaceCorner corners[3];
	vec3_t tangent, binormal;
	int i;

	assert( surf0 );
	assert( surf1 );
	assert( surf0 != surf1 );
	if ( surf0->material != surf1->material ) {
		return false;
	}
	if ( surf0->state != surf1->state ) {
		return false;
	}
	if ( ( surf0->numtris + surf1->numtris ) * 3 > 32704 ) {
		return false;
	}
	if ( surf0->numverts + surf1->numverts > 5450 ) {
		return false;
	}
    if ( pieces && surf0->boneIndex != surf1->boneIndex ) return false;
	if ( surf0->boneIndex != surf1->boneIndex ) {
		if ( surf0->numtris > 100 && surf1->numtris > 100 ) {
			return false;
		}
		if ( surf0->boneIndex >= 0 && surf0->numtris > 100 ) {
			return false;
		}
		if ( surf1->boneIndex >= 0 && surf1->numtris > 100 ) {
			return false;
		}
		surf0->boneIndex = -1;
		surf1->boneIndex = -1;
	}
	for ( i = 0; i < surf1->numtris; i++ ) {
		SurfVert *v0 = &surf1->verts[surf1->tris[i].index[0]];
		SurfVert *v1 = &surf1->verts[surf1->tris[i].index[1]];
		SurfVert *v2 = &surf1->verts[surf1->tris[i].index[2]];
		SurfVertToCorner( v0, &corners[0] );
		SurfVertToCorner( v1, &corners[1] );
		SurfVertToCorner( v2, &corners[2] );
		TangentSpace_TriangleTangents( v0->pos, v1->pos, v2->pos, v0->st, v1->st, v2->st, tangent, binormal );
		if ( AddSurfaceTri( surf0, corners, 0, surf0->material, tangent, binormal ) < 0 ) {
			model.unusedFaces++;
		}
	}
	FreeSurface( surf1 );
	return true;
}

static int CompareSurfaces( const void *a, const void *b ) {
	return ( (const ModelSurface *)a )->numtris - ( (const ModelSurface *)b )->numtris;
}

static int CompareSurfacesByBone( const void *a, const void *b ) {
    return ((const ModelSurface *)a)->boneIndex - ((const ModelSurface *)b)->boneIndex;
}

void SkelModel::SortAndMergeSurfaces( int first, bool pieces ) {
	int i, j;

	if ( model.numsurfaces - first >= 2 ) {
        if ( pieces ) {
            qsort( &model.surfaces[first], model.numsurfaces - first, sizeof( ModelSurface ), CompareSurfacesByBone );
        } else {
            qsort( &model.surfaces[first], model.numsurfaces - first, sizeof( ModelSurface ), CompareSurfaces );
        }
		for ( i = first; i < model.numsurfaces; i++ ) {
			for ( j = i + 1; j < model.numsurfaces; ) {
				if ( MergeSurfaces( &model.surfaces[i], &model.surfaces[j], pieces ) ) {
					model.numsurfaces--;
					model.surfaces[j] = model.surfaces[model.numsurfaces];
				} else {
					j++;
				}
			}
		}
	}
}

void SkelModel::CalculateBounds( ModelInfo *info, int boneIndex ) {
	vec3_t mins, maxs, size, delta, local;
	float inverse[3][3];
	BonePose *pose;
	float radius, length;
	int i;

	if ( model.numverts == 3 ) {
		Vec3Clear( info->mins );
		Vec3Clear( info->maxs );
		return;
	}
	if ( boneIndex == -1 ) pose = model.poses[0].bones;
	else pose = &model.poses[0].bones[boneIndex];
	mins[0] = FLT_MAX;
	mins[1] = FLT_MAX;
	mins[2] = FLT_MAX;
	maxs[0] = -FLT_MAX;
	maxs[1] = -FLT_MAX;
	maxs[2] = -FLT_MAX;
	radius = 0;
	for ( i = 0; i < model.numverts; i++ ) {
        if ( boneIndex != -1 ) {
            assert( model.verts[i].numbones == 1 );
            if ( model.verts[i].blend[0].bone != boneIndex ) continue;
        }
		Vec3Sub( model.verts[i].pos, pose->offset, delta );
		MatrixTranspose( pose->axis, inverse );
		MatrixTransformVector( delta, inverse, local );
		AddPointToBounds( local, mins, maxs );
		length = Vec3Length( local );
		if ( radius < length ) {
			radius = length;
		}
	}
	Vec3Sub( maxs, mins, size );
	if ( radius > 32 ) {
		if ( Vec3Length( size ) * 1.732f < radius ) {
			printf( "actual mins/maxs (%g %g %g) (%g %g %g)\n", mins[0], mins[1], mins[2], maxs[0], maxs[1], maxs[2] );
			printf( "actual size (%g %g %g) radius %g\n", size[0], size[1], size[2], Vec3Length( size ) * 0.5f );
			printf( "rotation invariant radius %g\n", radius );
			Error( "auto-generated rotation invariant bounds far exceed physical bounds; model should be exported closer to the root bone\n" );
		}
	}
	Vec3Set( info->mins, -radius, -radius, -radius );
	Vec3Set( info->maxs, radius, radius, radius );
}

// Triangle indices of one surface, passed to CalculateTangentSpace.
void SkelModel::CalculateSurfaceTangents() {
	static ThreadLocal<unsigned short[0x80000]> triIndexBuffer;
	unsigned short *triIndices;
	TangentSpaceSources sources;
	ModelSurface *surf;
	SurfVert *vert;
	int surfIndex, vertIndex, k, numIndices;
	vec3_t zero;

	Vec3Clear( zero );
	triIndices = triIndexBuffer.Get();
	sources.xyzStride = sizeof( SurfVert );
	sources.normalStride = sizeof( SurfVert );
	sources.stStride = sizeof( SurfVert );
	sources.tangentStride = sizeof( SurfVert );
	sources.binormalStride = sizeof( SurfVert );
	for ( surfIndex = 0; surfIndex < model.numsurfaces; surfIndex++ ) {
		surf = &model.surfaces[surfIndex];
		vert = surf->verts;
		sources.xyz = vert->pos;
		sources.normal = vert->normal;
		sources.st = vert->st;
		sources.tangent = vert->tangent;
		sources.binormal = vert->binormal;
		for ( k = 0; k < surf->numtris; k++ ) {
			triIndices[k * 3] = (unsigned short)surf->tris[k].index[0];
			triIndices[k * 3 + 1] = (unsigned short)surf->tris[k].index[1];
			triIndices[k * 3 + 2] = (unsigned short)surf->tris[k].index[2];
		}
		numIndices = surf->numtris * 3;
		CalculateTangentSpace( &sources, surf->numverts, triIndices, numIndices );
		for ( vertIndex = 0; vertIndex < surf->numverts; vertIndex++ ) {
			vert = &surf->verts[vertIndex];
			if ( VectorCompare( vert->tangent, zero ) || VectorCompare( vert->binormal, zero ) ) {
				LogVertex( &model.verts[vert->index], "Invalid tangent space" );
				PerpendicularVector( vert->normal, vert->tangent );
				Vec3Cross( vert->normal, vert->tangent, vert->binormal );
			}
			assert( fabs( Vec3LengthSq( vert->normal ) - 1 ) < EQUAL_EPSILON * 2 );
			assert( fabs( Vec3LengthSq( vert->tangent ) - 1 ) < EQUAL_EPSILON * 2 );
			assert( fabs( Vec3LengthSq( vert->binormal ) - 1 ) < EQUAL_EPSILON * 2 );
			assert( fabs( Vec3Dot( vert->normal, vert->tangent ) ) < EQUAL_EPSILON * 2 );
			assert( fabs( Vec3Dot( vert->tangent, vert->binormal ) ) < EQUAL_EPSILON * 2 );
			assert( fabs( Vec3Dot( vert->binormal, vert->normal ) ) < EQUAL_EPSILON * 2 );
		}
	}
	triIndexBuffer.Destroy();
}

int TriangleBone( const ModelVert *verts, int v0, int v1, int v2 ) {
    const ModelVert *vert0 = &verts[v0];
    const ModelVert *vert1 = &verts[v1];
    const ModelVert *vert2 = &verts[v2];
    if ( vert0->numbones > 1 || vert1->numbones > 1 || vert2->numbones > 1 ) return -1;
    int bones[3];
    bones[0] = vert0->blend[0].bone;
    bones[1] = vert1->blend[0].bone;
    bones[2] = vert2->blend[0].bone;
    if ( bones[0] != bones[1] || bones[0] != bones[2] ) return -1;
    return bones[0];
}

bool SkelModel::IsDegenerateTriangle( int i0, int i1, int i2 ) {
	float cosAngle;
	vec3_t e[3];
	const ModelVert *v[3];

	cosAngle = cos( 0.1f * (3.14159265358979323846f / 180.0f) );
	if ( i0 == i1 || i0 == i2 || i1 == i2 ) {
		return true;
	}
	v[0] = &model.verts[i0];
	v[1] = &model.verts[i1];
	v[2] = &model.verts[i2];
	Vec3Sub( v[1]->pos, v[0]->pos, e[0] );
	if ( Vec3Normalize( e[0] ) < 0.001f ) {
		return true;
	}
	Vec3Sub( v[2]->pos, v[1]->pos, e[1] );
	if ( Vec3Normalize( e[1] ) < 0.001f ) {
		return true;
	}
	Vec3Sub( v[0]->pos, v[2]->pos, e[2] );
	if ( Vec3Normalize( e[2] ) < 0.001f ) {
		return true;
	}
	if ( Vec3Dot( e[0], e[1] ) <= -cosAngle ) {
		return true;
	}
	if ( Vec3Dot( e[1], e[2] ) <= -cosAngle ) {
		return true;
	}
	if ( Vec3Dot( e[2], e[0] ) <= -cosAngle ) {
		return true;
	}
	return false;
}

void SkelModel::AddCollisionTriangle( CollSurface *collSurf, int v0, int v1, int v2 ) {
	ModelVert *loadVerts[3];
	BonePose *bonePose;
	float axis[3][3];
	float points[3][3];
	float delta[3];
	CollTri *tri;
	CollTri *newTris;
	bool validPlane;
	int vertIndex;

	loadVerts[0] = &model.verts[v0];
	loadVerts[1] = &model.verts[v1];
	loadVerts[2] = &model.verts[v2];
	bonePose = model.poses[0].bones;
	MatrixTranspose( bonePose->axis, axis );
	for ( vertIndex = 0; vertIndex < 3; vertIndex++ ) {
		assert( loadVerts[vertIndex]->blend[0].bone == collSurf->boneIndex );
		Vec3Sub( loadVerts[vertIndex]->pos, bonePose->offset, delta );
		MatrixTransformVector( delta, axis, points[vertIndex] );
		if ( collSurf->mins[0] > points[vertIndex][0] ) {
			collSurf->mins[0] = points[vertIndex][0];
		}
		if ( collSurf->maxs[0] < points[vertIndex][0] ) {
			collSurf->maxs[0] = points[vertIndex][0];
		}
		if ( collSurf->mins[1] > points[vertIndex][1] ) {
			collSurf->mins[1] = points[vertIndex][1];
		}
		if ( collSurf->maxs[1] < points[vertIndex][1] ) {
			collSurf->maxs[1] = points[vertIndex][1];
		}
		if ( collSurf->mins[2] > points[vertIndex][2] ) {
			collSurf->mins[2] = points[vertIndex][2];
		}
		if ( collSurf->maxs[2] < points[vertIndex][2] ) {
			collSurf->maxs[2] = points[vertIndex][2];
		}
	}
	if ( collSurf->numTris == collSurf->maxTris ) {
		collSurf->maxTris *= 2;
		newTris = new CollTri[collSurf->maxTris];
		memcpy( newTris, collSurf->tris, collSurf->numTris * sizeof( CollTri ) );
		delete[] collSurf->tris;
		collSurf->tris = newTris;
	}
	tri = &collSurf->tris[collSurf->numTris++];
	validPlane = PlaneFromPoints( tri->plane, points[0], points[1], points[2] ) != 0;
	assert( validPlane );
	CollVec_ComputeTrianglePlanes( points[0], points[1], points[2], tri->plane, tri->svec, tri->tvec );
}

int SkelModel::FindCollSurface( CollModel *cm, int surfaceIndex, int bone ) {
	CollSurface *surf, *newSurfs;
	int i, index;

	for ( i = 0; i < cm->numCollSurfs; i++ ) {
		surf = &cm->collSurfs[i];
		if ( surf->surfIndex == surfaceIndex && surf->boneIndex == bone ) {
			return i;
		}
	}
	if ( cm->numCollSurfs == cm->maxCollSurfs ) {
		cm->maxCollSurfs *= 2;
		newSurfs = new CollSurface[cm->maxCollSurfs];
		memcpy( newSurfs, cm->collSurfs, cm->numCollSurfs * sizeof( CollSurface ) );
		delete[] cm->collSurfs;
		cm->collSurfs = newSurfs;
	}
	index = cm->numCollSurfs++;
	surf = &cm->collSurfs[index];
	surf->numTris = 0;
	surf->maxTris = 64;
	surf->tris = new CollTri[surf->maxTris];
	Vec3Set( surf->mins, FLT_MAX, FLT_MAX, FLT_MAX );
	Vec3Set( surf->maxs, -FLT_MAX, -FLT_MAX, -FLT_MAX );
	surf->surfIndex = surfaceIndex;
	surf->boneIndex = bone;
	return index;
}

void SkelModel::BuildCollisionModel( CollModel *cm ) {
    ModelSurface *surf;
    int i, k, v0, v1, v2, bone, index;
    cm->numCollSurfs = 0;
    cm->maxCollSurfs = 64;
    cm->collSurfs = new CollSurface[cm->maxCollSurfs];
    for ( i = 0; i < model.numsurfaces; i++ ) {
        surf = &model.surfaces[i];
        for ( k = 0; k < surf->numtris; k++ ) {
            v0 = surf->verts[surf->tris[k].index[0]].index;
            v1 = surf->verts[surf->tris[k].index[1]].index;
            v2 = surf->verts[surf->tris[k].index[2]].index;
            bone = TriangleBone( model.verts, v0, v1, v2 );
            if ( bone < 0 ) Error( "Can not have deforming triangles on collision LOD\n" );
            if ( IsDegenerateTriangle( v0, v1, v2 ) ) Error( "Degenerate tri on collision LOD\n" );
            index = FindCollSurface( cm, i, bone );
            AddCollisionTriangle( &cm->collSurfs[index], v0, v1, v2 );
        }
    }
}

void SkelModel::CheckSurfaceTexCoords() {
	ModelSurface *surf = model.surfaces;
	for ( int s = 0; s < model.numsurfaces; s++, surf++ ) {
		surf->state = 0;
		if ( !surf->numverts ) continue;
		for ( int i = 1; i < surf->numverts; i++ ) {
			for ( int j = 0; j < i; j++ ) {
				if ( Vec3CompareEpsilon( model.verts[surf->verts[i].index].pos, model.verts[surf->verts[j].index].pos ) ) {
					float delta[2];
					delta[0] = fabs( surf->verts[i].st[0] - surf->verts[j].st[0] );
					delta[1] = fabs( surf->verts[i].st[1] - surf->verts[j].st[1] );
					if ( delta[0] < 0.01f ) {
						if ( fabs( delta[1] - 1.0f ) < 0.01f ) {
							surf->state = 2;
							goto nextSurface;
						}
					} else if ( delta[1] < 0.01f ) {
						if ( fabs( delta[0] - 1.0f ) < 0.01f ) {
							surf->state = 2;
							goto nextSurface;
						}
					}
				}
			}
		}
		float mins[2], maxs[2];
		mins[0] = maxs[0] = surf->verts[0].st[0];
		mins[1] = maxs[1] = surf->verts[0].st[1];
		for ( int i = 1; i < surf->numverts; i++ ) {
			if ( mins[0] > surf->verts[i].st[0] ) mins[0] = surf->verts[i].st[0];
			else if ( maxs[0] < surf->verts[i].st[0] ) maxs[0] = surf->verts[i].st[0];
			if ( mins[1] > surf->verts[i].st[1] ) mins[1] = surf->verts[i].st[1];
			else if ( maxs[1] < surf->verts[i].st[1] ) maxs[1] = surf->verts[i].st[1];
		}
		int minInt[2], maxInt[2];
		minInt[0] = FloorToInt( mins[0] );
		minInt[1] = FloorToInt( mins[1] );
		maxInt[0] = CeilToInt( maxs[0] );
		maxInt[1] = CeilToInt( maxs[1] );
		if ( maxInt[0] <= minInt[0] + 1 && maxInt[1] <= minInt[1] + 1 ) {
			if ( minInt[0] || minInt[1] ) {
				for ( int i = 0; i < surf->numverts; i++ ) {
					surf->verts[i].st[0] = surf->verts[i].st[0] - minInt[0];
					surf->verts[i].st[1] = surf->verts[i].st[1] - minInt[1];
				}
			}
			continue;
		}
		int offset[2];
		offset[0] = FloorToInt( (mins[0] + maxs[0]) * 0.5f );
		offset[1] = FloorToInt( (mins[1] + maxs[1]) * 0.5f );
		if ( offset[0] || offset[1] ) {
			for ( int i = 0; i < surf->numverts; i++ ) {
				surf->verts[i].st[0] = surf->verts[i].st[0] - offset[0];
				surf->verts[i].st[1] = surf->verts[i].st[1] - offset[1];
			}
			mins[0] = mins[0] - offset[0];
			maxs[0] = maxs[0] - offset[0];
			mins[1] = mins[1] - offset[1];
			maxs[1] = maxs[1] - offset[1];
		}
		if ( mins[0] >= -0.003f && maxs[0] <= 1.003f && mins[1] >= -0.003f && maxs[1] <= 1.003f ) {
			for ( int i = 0; i < surf->numverts; i++ ) {
				if ( surf->verts[i].st[0] < 0 ) surf->verts[i].st[0] = 0;
				else if ( surf->verts[i].st[0] > 1 ) surf->verts[i].st[0] = 1;
				if ( surf->verts[i].st[1] < 0 ) surf->verts[i].st[1] = 0;
				else if ( surf->verts[i].st[1] > 1 ) surf->verts[i].st[1] = 1;
			}
		} else if ( mins[0] >= -0.05f && maxs[0] <= 1.05f && mins[1] >= -0.05f && maxs[1] <= 1.05f ) {
			printf( "*** WARNING: surface %s appears to be accidentally tiling, it probably has vertices too close to the edge\n", model.materials[surf->material].name );
			surf->state = 1;
		} else {
			surf->state = 2;
		}
	nextSurface: ;
	}
}

void SkelModel::CheckVertexRoots() {
	ModelVert *vert = model.verts;
	for ( int i = 0; i < model.numverts; i++, vert++ ) {
		assert( vert->numbones > 0 );
		Blend *blend = vert->blend;
		int root = blend->bone;
		while ( model.bones[root].parent >= 0 )
			root = model.bones[root].parent;
		blend++;
		for ( int j = 1; j < vert->numbones; j++, blend++ ) {
			int bone = blend->bone;
			while ( model.bones[bone].parent >= 0 )
				bone = model.bones[bone].parent;
			if ( root != bone )
				Error( "vertex %d attached to 2 different roots\n", i );
		}
	}
}

void SkelModel::NormalizeBlends( ModelVert *vert, int vertNum ) {
	ModelVert in;
	float totalweight, maxweight;
	int i, j, k;

	if ( vert->numbones == 0 ) {
		Error( "No valid weights on vertex %d\n", vertNum );
	}
	in = *vert;
	totalweight = 0;
	for ( i = 0; i < in.numbones; i++ ) {
		totalweight += in.blend[i].weight;
	}
	assert( totalweight );
	if ( totalweight != 1 ) {
		for ( i = 0; i < in.numbones; i++ ) {
			in.blend[i].weight *= 1 / totalweight;
		}
	}
	vert->numbones = 0;
	totalweight = 0;
	for ( i = 0; i < in.numbones; i++ ) {
		for ( k = i + 1; k < in.numbones; k++ ) {
			if ( in.blend[i].bone == in.blend[k].bone ) {
				in.blend[i].weight += in.blend[k].weight;
				in.numbones--;
				in.blend[k] = in.blend[in.numbones];
			}
		}
	}
	for ( ;; ) {
		maxweight = 0;
		j = -1;
		for ( k = 0; k < in.numbones; k++ ) {
			if ( in.blend[k].bone != -1 && in.blend[k].weight > maxweight ) {
				j = k;
				maxweight = in.blend[k].weight;
			}
		}
		if ( maxweight == 0 ) {
			break;
		}
		assert( j != -1 );
		if ( maxweight < 0.01f ) {
			LogVertex( vert, "Weight too small" );
			in.blend[j].bone = -1;
			continue;
		}
		vert->blend[vert->numbones].bone = in.blend[j].bone;
		vert->blend[vert->numbones].weight = maxweight;
		in.blend[j].bone = -1;
		totalweight += maxweight;
		vert->numbones++;
		if ( vert->numbones >= 4 ) {
			for ( k = 0; k < in.numbones; k++ ) {
				if ( in.blend[k].bone != -1 ) {
					LogVertex( vert, "Max bones exceeded" );
				}
			}
			break;
		}
	}
	assert( totalweight > 0 );
	assert( vert->numbones > 0 );
	if ( totalweight != 1 ) {
		for ( i = 0; i < vert->numbones; i++ ) {
			vert->blend[i].weight /= totalweight;
		}
	}
}

bool SkelModel::MakeRigid() {
    int rootCount = 0;
    for ( int boneIndex = 0; boneIndex < model.numbones; boneIndex++ ) {
        if ( model.bones[boneIndex].parent < 0 ) rootCount++;
    }
    if ( rootCount > 1 ) {
        assert( model.numbones > 0 );
        model.numbones = 1;
        model.bones[0].name[0] = 0;
        for ( int vertIndex = 0; vertIndex < model.numverts; vertIndex++ ) {
            ModelVert *vert = &model.verts[vertIndex];
            assert( vert->numbones > 0 );
            vert->numbones = 1;
            vert->blend[0].weight = 1.0f;
            vert->blend[0].bone = 0;
        }
        return true;
    }
    bool changed = false;
    for ( int vertIndex = 0; vertIndex < model.numverts; vertIndex++ ) {
        ModelVert *vert = &model.verts[vertIndex];
        assert( vert->numbones > 0 );
        if ( vert->numbones != 1 ) {
            changed = true;
            vert->numbones = 1;
            vert->blend[0].weight = 1.0f;
        }
    }
    bool passChanged;
    do {
        passChanged = false;
        ModelFace *face = model.faces;
        for ( int faceIndex = 0; faceIndex < model.numfaces; faceIndex++, face++ ) {
            Blend &blend = model.verts[face->corners[0].index].blend[0];
            if ( model.verts[face->corners[1].index].blend[0].bone != blend.bone ||
                 model.verts[face->corners[2].index].blend[0].bone != blend.bone ) {
                passChanged = true;
                changed = true;
                blend.bone = 0;
                model.verts[face->corners[1].index].blend[0].bone = 0;
                model.verts[face->corners[2].index].blend[0].bone = 0;
            }
        }
    } while ( passChanged );
    return changed;
}

void SkelModel::ClassifyBones( int lod ) {
	for ( int i = 0; i < model.numbones; i++ ) {
		ModelBone *bone = &model.bones[i];
		int j;
		for ( j = 0; j < numPartClassifications[lod]; j++ ) {
			if ( !_stricmp( bone->name, partClassifications[lod][j].name ) )
				break;
		}
		if ( j != numPartClassifications[lod] )
			bone->classification = partClassifications[lod][j].classification;
		else if ( bone->parent != -1 )
			bone->classification = model.bones[bone->parent].classification;
		else
			bone->classification = 0;
	}
}

void SkelModel::UpdateEdgeLengths( ModelVert *v1, ModelVert *v2 ) {
	float length = Vec3Distance( v1->pos, v2->pos );
	if ( length > v1->maxEdgeLength )
		v1->maxEdgeLength = length;
	if ( length > v2->maxEdgeLength )
		v2->maxEdgeLength = length;
	if ( length < v1->minEdgeLength )
		v1->minEdgeLength = length;
	if ( length < v2->minEdgeLength )
		v2->minEdgeLength = length;
}

void SkelModel::CalculateEdgeLengths() {
	int i;
	for ( int vertIndex = 0; vertIndex < model.numSourceVerts; vertIndex++ ) {
		model.verts[vertIndex].maxEdgeLength = 0;
		model.verts[vertIndex].minEdgeLength = FLT_MAX;
	}
	ModelFace *face = model.faces;
	for ( i = 0; i < model.numfaces; i++, face++ ) {
		UpdateEdgeLengths( &model.verts[face->corners[0].index], &model.verts[face->corners[1].index] );
		UpdateEdgeLengths( &model.verts[face->corners[0].index], &model.verts[face->corners[2].index] );
		UpdateEdgeLengths( &model.verts[face->corners[1].index], &model.verts[face->corners[2].index] );
	}
}

void SkelModel::MarkSplitVertex( int faceIndex, int cornerIndex ) {
	ModelFace *face;
	ModelVert *vert;
	VertexHashNode *node;
	float lo[3];
	int x0, y0, z0, x1, y1, z1, x, y, z;
	int object;

	face = &model.faces[faceIndex];
	vert = &model.verts[model.faces[faceIndex].corners[cornerIndex].index];
	if ( vert->merged ) {
		return;
	}
	object = face->object;

	Vec3Mad( vert->pos, -0.5f, cellSize, lo );
	GetGridCell( lo, &x0, &y0, &z0 );
	assertWithInt( x0 >= 0 && x0 < 64 - 1, x0 );
	assertWithInt( y0 >= 0 && y0 < 64 - 1, y0 );
	assertWithInt( z0 >= 0 && z0 < 64 - 1, z0 );
	for ( x = x0, x1 = x0 + 1; x <= x1; x++ ) {
		for ( y = y0, y1 = y0 + 1; y <= y1; y++ ) {
			for ( z = z0, z1 = z0 + 1; z <= z1; z++ ) {
				for ( node = grid[x][y][z]; node; node = node->next ) {
					if ( node->face->object == object ) {
						continue;
					}
					const float tangentDot = Vec3Dot( node->face->tangent, face->tangent );
					if ( tangentDot < 0 ) {
						continue;
					}
					const float binormalDot = Vec3Dot( node->face->binormal, face->binormal );
					if ( binormalDot < 0 ) {
						continue;
					}
					if ( VertsMatch( node->vert, vert, 1 ) ) {
						vert->merged = true;
						node->vert->merged = true;
						return;
					}
				}
			}
		}
	}
}

void SkelModel::LinkFaceVertex( int faceIndex, int vertexIndex ) {
	FaceCorner *vert = &model.faces[faceIndex].corners[vertexIndex];
	if ( !model.verts[vert->index].merged )
		return;
	for ( int i = faceIndex + 1; i < model.numfaces; i++ ) {
		FaceCorner *other = model.faces[i].corners;
		for ( int j = 0; j < 3; j++, other++ ) {
			if ( other->index == vert->index ) {
				FaceCorner *link = other;
				do {
					if ( link == vert )
						return;
					link = link->next;
				} while ( link != other );
				FaceCorner *next = vert->next;
				FaceCorner *prev = other->prev;
				vert->next = other;
				other->prev = vert;
				prev->next = next;
				next->prev = prev;
				return;
			}
		}
	}
}

void SkelModel::MergeDuplicateVerts() {
	int i;

	model.numverts = 0;
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		model.vertRemap[i] = FindVertex( &model.verts[i] );
		if ( model.vertRemap[i] != model.numverts ) {
			if ( model.verts[i].merged ) {
				model.verts[model.vertRemap[i]].merged = true;
			}
		} else {
			assert( model.numverts <= i );
			memcpy( &model.verts[model.numverts], &model.verts[i], sizeof( ModelVert ) );
			model.numverts++;
		}
	}
}

static bool NormalsAgree( FaceCorner *head ) {
	FaceCorner *a, *b;

	a = head;
	do {
		for ( b = a->next; b != head; b = b->next ) {
			if ( Vec3Dot( a->normal, b->normal ) <= 0 ) {
				return false;
			}
		}
		a = a->next;
	} while ( a != head );
	return true;
}

void SkelModel::SmoothNormals() {
	int i, j, k;
	bool changed;
	int count;
	int v0, v1, v2;
	ModelFace *face, *other;
	FaceCorner *corner;

	for ( i = 0; i < model.numfaces; i++ ) {
		for ( k = 0; k < 3; k++ ) {
			MarkSplitVertex( i, k );
		}
	}
	memcpy( model.vertsSaved, model.verts, model.numSourceVerts * sizeof( ModelVert ) );
	changed = false;
	MergeDuplicateVerts();
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		for ( k = 0; k < 3; k++ ) {
			v0 = model.vertRemap[face->corners[k].index];
			v1 = model.vertRemap[face->corners[( k + 1 ) % 3].index];
			v2 = model.vertRemap[face->corners[( k + 2 ) % 3].index];
			if ( !model.verts[v0].merged && !model.verts[v1].merged ) {
				continue;
			}
			count = 0;
			for ( other = model.faces, j = 0; j < model.numfaces; j++, other++ ) {
				for ( int m = 0; m < 3; m++ ) {
					int w = model.vertRemap[other->corners[m].index];
					if ( ( v0 == w && v1 == model.vertRemap[other->corners[( m + 1 ) % 3].index] )
						|| ( v1 == w && v0 == model.vertRemap[other->corners[( m + 1 ) % 3].index] ) ) {
						count++;
						if ( i != j && v2 == model.vertRemap[other->corners[( m + 2 ) % 3].index] ) {
							model.verts[v0].merged = false;
							model.verts[v1].merged = false;
							changed = true;
							model.verts[v2].merged = false;
						}
					}
				}
			}
			if ( count > 2 ) {
				model.verts[v0].merged = false;
				changed = true;
				model.verts[v1].merged = false;
			}
		}
	}
	if ( changed ) {
		for ( i = 0; i < model.numSourceVerts; i++ ) {
			model.vertsSaved[i].merged = model.verts[model.vertRemap[i]].merged;
		}
		memcpy( model.verts, model.vertsSaved, model.numSourceVerts * sizeof( ModelVert ) );
		MergeDuplicateVerts();
	}
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		corner = face->corners;
		for ( k = 0; k < 3; k++, corner++ ) {
			corner->index = model.vertRemap[corner->index];
			corner->next = corner;
			corner->prev = corner;
		}
	}
	for ( i = 0; i < model.numfaces; i++ ) {
		for ( k = 0; k < 3; k++ ) {
			LinkFaceVertex( i, k );
		}
	}
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		for ( k = 0; k < 3; k++ ) {
			corner = &face->corners[k];
			if ( corner->next == corner ) {
				continue;
			}
			if ( NormalsAgree( corner ) ) {
				vec3_t sum;
				FaceCorner *facevertiter = corner;
				sum[0] = 0;
				sum[1] = 0;
				sum[2] = 0;
				do {
					sum[0] += facevertiter->normal[0];
					sum[1] += facevertiter->normal[1];
					sum[2] += facevertiter->normal[2];
					facevertiter = facevertiter->next;
				} while ( facevertiter != corner );
				Vec3Normalize( sum );
				facevertiter = corner;
				do {
					FaceCorner *next = facevertiter->next;
					facevertiter->next = facevertiter;
					Vec3Copy( sum, facevertiter->normal );
                    assert( fabs( Vec3LengthSq( facevertiter->normal ) - 1 ) < EQUAL_EPSILON );
					facevertiter = next;
				} while ( facevertiter != corner );
			} else {
				FaceCorner *facevertiter = corner;
				do {
					FaceCorner *next = facevertiter->next;
					facevertiter->next = facevertiter;
					facevertiter = next;
				} while ( facevertiter != corner );
			}
		}
	}
}

void SkelModel::CalculateBoneBounds() {
	int b, vertIndex;
	vec3_t mins, maxs;
	vec3_t delta, local;
	float inverse[3][3];
	BonePose *pose;
	ModelBone *bone;
	ModelVert *vert;

	for ( b = 0; b < model.numbones; b++ ) {
		mins[0] = 0;
		mins[1] = 0;
		mins[2] = 0;
		maxs[0] = 0;
		maxs[1] = 0;
		maxs[2] = 0;
		for ( vertIndex = 0; vertIndex < model.numverts; vertIndex++ ) {
			assert( model.verts[vertIndex].numbones > 0 );
			Blend *blend = model.verts[vertIndex].blend;
			if ( blend->bone == b ) {
				vert = &model.verts[vertIndex];
				pose = &model.poses->bones[blend->bone];
				Vec3Sub( vert->pos, pose->offset, delta );
				MatrixTranspose( pose->axis, inverse );
				MatrixTransformVector( delta, inverse, local );
				if ( local[0] < mins[0] ) {
					mins[0] = local[0];
				}
				if ( local[0] > maxs[0] ) {
					maxs[0] = local[0];
				}
				if ( local[1] < mins[1] ) {
					mins[1] = local[1];
				}
				if ( local[1] > maxs[1] ) {
					maxs[1] = local[1];
				}
				if ( local[2] < mins[2] ) {
					mins[2] = local[2];
				}
				if ( local[2] > maxs[2] ) {
					maxs[2] = local[2];
				}
			}
		}
		bone = &model.bones[b];
		Vec3Copy( mins, bone->mins );
		Vec3Copy( maxs, bone->maxs );
	}
}

void SkelModel::CopyBoneBounds( SkelModel *source ) {
	int i, j;
	ModelBone *bone, *sourceBone;

	for ( j = 0; j < model.numbones; j++ ) {
		bone = &model.bones[j];
		bone->mins[0] = 0;
		bone->mins[1] = 0;
		bone->mins[2] = 0;
		bone->maxs[0] = 0;
		bone->maxs[1] = 0;
		bone->maxs[2] = 0;
	}
	for ( i = 0; i < source->model.numbones; i++ ) {
		sourceBone = &source->model.bones[i];
		const char *name = sourceBone->name;
		for ( j = 0; j < model.numbones; j++ ) {
			bone = &model.bones[j];
			if ( !strcmp( name, bone->name ) ) {
				VectorCopy( sourceBone->mins, bone->mins );
				VectorCopy( sourceBone->maxs, bone->maxs );
				break;
			}
		}
	}
}

void SkelModel::GetGridCell( const vec3_t pos, int *x, int *y, int *z ) {
    *x = (int)((pos[0] - gridMins[0]) * gridScale[0]);
    *y = (int)((pos[1] - gridMins[1]) * gridScale[1]);
    *z = (int)((pos[2] - gridMins[2]) * gridScale[2]);
}

void SkelModel::BuildVertexHash() {
	vec3_t mins, maxs;
	float maxEdge, edge;
	int i, j, n, x, y, z;
	ModelFace *face;
	ModelVert *vert;

	ClearBounds( mins, maxs );
	maxEdge = 0;
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		AddPointToBounds( model.verts[i].pos, mins, maxs );
		edge = model.verts[i].maxEdgeLength * 0.01f;
		if ( maxEdge < edge ) {
			maxEdge = edge;
		}
	}
	maxEdge *= 1.00001f;
	for ( i = 0; i < 3; i++ ) {
		if ( maxs[i] - mins[i] <= maxEdge * 62.998f ) {
			cellSize[i] = maxEdge;
		} else {
			cellSize[i] = ( maxs[i] - mins[i] ) * ( 1.0f / 62.998f );
		}
		gridMins[i] = mins[i] - cellSize[i] * 0.501f;
		gridScale[i] = 1.0f / cellSize[i];
	}
	hashNodes = new VertexHashNode[model.numfaces * 3];
	memset( hashNodes, 0, model.numfaces * 3 * sizeof( VertexHashNode ) );
	memset( grid, 0, sizeof( grid ) );
	n = 0;
	for ( i = 0; i < model.numfaces; i++ ) {
		face = &model.faces[i];
		for ( j = 0; j < 3; j++ ) {
			vert = &model.verts[face->corners[j].index];
			GetGridCell( vert->pos, &x, &y, &z );
			hashNodes[n].face = face;
			hashNodes[n].vert = vert;
			hashNodes[n].next = grid[x][y][z];
			grid[x][y][z] = &hashNodes[n];
			n++;
		}
	}
}

/*
=============
IntersectTriangle

Moller-Trumbore ray/triangle test; true when the ray from orig along dir hits the triangle.
=============
*/
bool IntersectTriangle( const vec3_t orig, const vec3_t dir, const vec3_t vert0, const vec3_t vert1, const vec3_t vert2 ) {
	vec3_t edge1, edge2, tvec, pvec, qvec;
	float det, invDet, u, v, t;

	Vec3Sub( vert1, vert0, edge1 );
	Vec3Sub( vert2, vert0, edge2 );
	Vec3Cross( dir, edge2, pvec );
	det = Vec3Dot( edge1, pvec );
	if ( fabs( det ) < 0.0001f ) {
		return false;
	}
	invDet = 1.0f / det;
	Vec3Sub( orig, vert0, tvec );
	u = Vec3Dot( tvec, pvec ) * invDet;
	if ( u < 0.0f || u > 1.0f ) {
		return false;
	}
	Vec3Cross( tvec, edge1, qvec );
	v = Vec3Dot( dir, qvec ) * invDet;
	if ( v < 0.0f || u + v > 1.0f ) {
		return false;
	}
	t = Vec3Dot( edge2, qvec ) * invDet;
	if ( t < 0.0f ) {
		return false;
	}
	return true;
}

/*
=============
SkelModel::TraceRay
=============
*/
bool SkelModel::TraceRay( const vec3_t start, const vec3_t dir ) {
	ModelSurface *surf;
	SurfTri *tris;
	int surfIndex, triIndex, numtris;

	for ( surfIndex = 0; surfIndex < model.numsurfaces; surfIndex++ ) {
		surf = &model.surfaces[surfIndex];
		tris = surf->tris;
		numtris = surf->numtris;
		for ( triIndex = 0; triIndex < numtris; triIndex++ ) {
			if ( IntersectTriangle( start, dir, surf->verts[tris[triIndex].index[0]].pos, surf->verts[tris[triIndex].index[1]].pos, surf->verts[tris[triIndex].index[2]].pos ) ) {
				return true;
			}
		}
	}
	return false;
}

#define VISIBILITY_RAYS		100

/*
=============
SkelModel::CalculateVisibility

Fraction of random rays from just above the vertex that leave the model.
=============
*/
float SkelModel::CalculateVisibility( const vec3_t pos, const vec3_t normal ) {
	vec3_t start, dir;
	int misses, i;
	float visibility;

	Vec3Mad( pos, 2.0f, normal, start );
	misses = 0;
	for ( i = 0; i < VISIBILITY_RAYS; i++ ) {
		dir[0] = rand() / 32767.0f * 2.0f - 1.0f;
		dir[1] = rand() / 32767.0f * 2.0f - 1.0f;
		dir[2] = rand() / 32767.0f * 2.0f - 1.0f;
		if ( !TraceRay( start, dir ) ) {
			misses++;
		}
	}
	visibility = misses * 2.0f / VISIBILITY_RAYS;
	if ( visibility < 0.0f ) {
		visibility = 0.0f;
	} else if ( visibility > 1.0f ) {
		visibility = 1.0f;
	}
	return visibility;
}

// One welded position of a foliage surface: the surface vertices on it and the positions it shares a triangle with.
struct FoliageVertex {
	std::vector<FoliageVertex *> neighbors;
	std::vector<SurfVert *> verts;
	vec3_t pos;
	bool visited;

	FoliageVertex() {
		visited = false;
	}
};

#define FOLIAGE_BOUNDS_MIN	-500.0f
#define FOLIAGE_BOUNDS_MAX	500.0f

/*
=============
AddNeighbor
=============
*/
void AddNeighbor( std::vector<FoliageVertex *> &list, FoliageVertex *vert ) {
	std::vector<FoliageVertex *>::iterator end = list.end();
	if ( end == std::find( list.begin(), end, vert ) ) {
		list.push_back( vert );
	}
}

/*
=============
FindFoliageVertex

Returns the foliage vertex at the position of surfVert, adding a new one when there is none yet.
=============
*/
static FoliageVertex *FindFoliageVertex( int *numVerts, FoliageVertex *verts, SurfVert *surfVert ) {
	const float *pos;
	int i;

	pos = surfVert->pos;
	for ( i = 0; i < *numVerts; i++ ) {
		if ( Vec3DistanceSq( pos, verts[i].pos ) < 0.01 ) {
			verts[i].verts.push_back( surfVert );
			return &verts[i];
		}
	}
	i = ( *numVerts )++;
	Vec3Copy( pos, verts[i].pos );
	verts[i].verts.push_back( surfVert );
	return &verts[i];
}

/*
=============
SkelModel::GenerateFoliageRandoms

Foliage surfaces get per-vertex random values for the shaders: the alpha is the vertex visibility, and every
connected piece of the surface gets one random value and its position in the vertex color.
=============
*/
void SkelModel::GenerateFoliageRandoms() {
	SurfVert *surfVerts, *surfVert;
	SurfTri *tri;
	FoliageVertex *verts, *vert, *v0, *v1, *v2;
	unsigned int numtris, numverts, i;
	int numFoliageVerts, numNeighbors, surfIndex, j;
	unsigned int k, m;
	float visibility, scale, x, y;
	float random[4];
	vec3_t sum, center, mins, maxs;
	const float *pos;

	for ( surfIndex = 0; surfIndex < model.numsurfaces; surfIndex++ ) {
		if ( !model.materials[model.surfaces[surfIndex].material].properties.isFoliage ) {
			continue;
		}
		printf( "Dynamic Foliage Randoms generated: material %s\n", model.materials[model.surfaces[surfIndex].material].name );
		numverts = model.surfaces[surfIndex].numverts;
		numtris = model.surfaces[surfIndex].numtris;
		for ( i = 0; i < numverts; i++ ) {
			surfVert = &model.surfaces[surfIndex].verts[i];
			visibility = CalculateVisibility( surfVert->pos, surfVert->normal );
			surfVert->color[3] = (unsigned char)( visibility * 255.0f );
		}
		numFoliageVerts = 0;
		verts = new FoliageVertex[numtris * 3];
		surfVerts = model.surfaces[surfIndex].verts;
		for ( i = 0; i < numtris; i++ ) {
			tri = &model.surfaces[surfIndex].tris[i];
			v0 = FindFoliageVertex( &numFoliageVerts, verts, &surfVerts[tri->index[0]] );
			v1 = FindFoliageVertex( &numFoliageVerts, verts, &surfVerts[tri->index[1]] );
			v2 = FindFoliageVertex( &numFoliageVerts, verts, &surfVerts[tri->index[2]] );
			AddNeighbor( v0->neighbors, v1 );
			AddNeighbor( v0->neighbors, v2 );
			AddNeighbor( v1->neighbors, v0 );
			AddNeighbor( v1->neighbors, v2 );
			AddNeighbor( v2->neighbors, v0 );
			AddNeighbor( v2->neighbors, v1 );
		}
		srand( (unsigned int)time( NULL ) );
		std::vector<FoliageVertex *> open;
		std::vector<FoliageVertex *> group;
		for ( j = 0; j < numFoliageVerts; j++ ) {
			if ( verts[j].visited ) {
				continue;
			}
			open.push_back( &verts[j] );
			while ( open.size() ) {
				vert = open.back();
				open.pop_back();
				vert->visited = true;
				group.push_back( vert );
				numNeighbors = vert->neighbors.size();
				for ( int n = 0; n < numNeighbors; n++ ) {
					FoliageVertex *neighbor = vert->neighbors[n];
					if ( !neighbor->visited ) {
						AddNeighbor( open, neighbor );
					}
				}
			}
			random[0] = rand() / 32767.0f;
			random[1] = rand() / 32767.0f;
			random[2] = rand() / 32767.0f;
			random[3] = rand() / 32767.0f;
			mins[2] = FLT_MAX;
			maxs[2] = -FLT_MAX;
			sum[0] = 0.0f;
			sum[1] = 0.0f;
			for ( k = 0; k < group.size(); k++ ) {
				pos = group[k]->pos;
				if ( pos[2] < mins[2] ) {
					mins[2] = pos[2];
				}
				if ( pos[2] > maxs[2] ) {
					maxs[2] = pos[2];
				}
				sum[0] += pos[0];
				sum[1] += pos[1];
			}
			scale = 1.0f / group.size();
			center[0] = scale * sum[0];
			center[1] = scale * sum[1];
			x = ( center[0] - FOLIAGE_BOUNDS_MIN ) / ( FOLIAGE_BOUNDS_MAX - FOLIAGE_BOUNDS_MIN );
			y = ( center[1] - FOLIAGE_BOUNDS_MIN ) / ( FOLIAGE_BOUNDS_MAX - FOLIAGE_BOUNDS_MIN );
			for ( k = 0; k < group.size(); k++ ) {
				vert = group[k];
				for ( m = 0; m < vert->verts.size(); m++ ) {
					surfVert = vert->verts[m];
					surfVert->color[0] = (unsigned char)( random[3] * 255.0f );
					surfVert->color[1] = (unsigned char)( x * 255.0f );
					surfVert->color[2] = (unsigned char)( y * 255.0f );
				}
			}
			group.erase( group.begin(), group.end() );
		}
		delete[] verts;
	}
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the version-mismatch format string in its original order. */
void ReadModelVersionHeader( Script *script ) {
	script->MatchToken( "MODEL", true );
	script->MatchToken( "VERSION", true );
	int version = script->GetInteger( false );
	if ( version != 6 ) {
		script->Error( "Expecting version %d but found version %d.\n", 6, version );
	}
}

void Animation::LoadModel( const char *filename ) {
	Script script;
	script.LoadFile( filename );
	ReadModelVersionHeader( &script );
	LoadBones( script );
	LoadBasePose( script );
}

void SkelModel::ReadModelAndMaterials( Script *script, SkinOverride *overrides, int numOverrides ) {
    ReadModel( script );
    LoadObjects( script );
    ReadMaterials( script, overrides, numOverrides );
}

void SkelModel::LoadModel( const char *filename ) {
	Script script;

	script.LoadFile( filename );
	ReadModel( &script );
}

void SkelModel::LoadModelAndMaterials( const char *filename, SkinOverride *overrides, int numOverrides ) {
	Script script;

	script.LoadFile( filename );
	ReadModelAndMaterials( &script, overrides, numOverrides );
	CalculateFaceTangents();
}

void Animation::Init() {
		memset( &model, 0, sizeof( AnimationData ) );
		numControllers = 0;
		numStabilizers = 0;
	}

void Animation::LoadBoneStabilizers( const char *text ) {
    const char *token;
    numStabilizers = 0;
    const char *cursor = text;
    token = Com_Parse( &cursor );
    while ( cursor ) {
        if ( numStabilizers >= MAX_BONE_STABILIZERS ) {
            Error( "maximum bone stabilizers exceeded" );
        }
        strcpy( stabilizerBone[numStabilizers], token );
        _strlwr( stabilizerBone[numStabilizers] );
        token = Com_Parse( &cursor );
        if ( !cursor ) {
            Error( "no bone stabilizer name specified for %s", stabilizerBone[numStabilizers] );
        }
        strcpy( stabilizerName[numStabilizers], token );
        _strlwr( stabilizerName[numStabilizers] );
        numStabilizers++;
        token = Com_Parse( &cursor );
    }
}

void Animation::SetBoneWriteOffset( Bone *bone, int force ) {
    bone->writeOffset = useBones;
    if ( !force ) {
        for ( int parent = bone->parent; parent >= 0; parent = model.bones[parent].parent ) {
            if ( !strcmp( model.bones[parent].name, "j_gun" ) ) {
                bone->writeOffset = 1;
            }
        }
    }
}

void Animation::LoadParts( Script &script, const char *nodeName ) {
	int i, j, k, partNumber, bonenum;
	char *partName;
	Bone *bone;

	// Parts are listed independently of the model skeleton. A part which is
	// absent from the model can still be selected as the motion node.

	script.MatchToken( "NUMPARTS", true );
	model.numNodeParts = script.GetInteger( false );
	model.numParts = numStabilizers + model.numNodeParts;
	for ( i = 0; i < model.numbones; i++ ) {
		model.bones[i].used = false;
	}
	model.animToModel = new short[model.numParts];
	model.nodePart = -1;

	// Resolve the exported part names before adding stabilizer parts.

	for ( i = 0; i < model.numNodeParts; i++ ) {
		script.MatchToken( "PART", true );
		partNumber = script.GetInteger( false );
		if ( partNumber != i ) {
			script.Error( "Part number out of sync" );
		}
		model.animToModel[partNumber] = -1;
		partName = script.GetString( false );
		bone = model.bones;
		for ( j = 0; j < model.numbones; j++, bone++ ) {
			if ( !_stricmp( partName, bone->name ) ) {
				if ( bone->used ) {
					script.Error( "Duplicate part \"%s\" in animation export.", partName );
				}
				bone->used = true;
				model.animToModel[partNumber] = j;
				break;
			}
		}

		// The motion node must remain separate from the model hierarchy.
		if ( nodeName[0] ) {
			if ( !_stricmp( partName, nodeName ) ) {
				if ( j != model.numbones ) {
					script.Error( "Node part \"%s\" cannot be in the model.", nodeName );
				}
				if ( model.nodePart != -1 ) {
					script.Error( "Duplicate node part \"%s\" in animation export.", partName );
				}
				model.nodePart = partNumber;
			}
		}
	}

	// Stabilizers use their generated bone names, rather than exported parts.
	// They are appended to the part-to-bone map in stabilizer order.

	for ( k = 0; i < model.numParts && k < numStabilizers; i++, k++ ) {
		model.animToModel[i] = -1;
		partName = stabilizerName[k];
		bone = model.bones;
		for ( j = 0; j < model.numbones; j++, bone++ ) {
			if ( !_stricmp( partName, bone->name ) ) {
				if ( bone->used ) {
					script.Error( "Duplicate bone stabilizer part \"%s\" in animation export.", partName );
				}
				bone->used = true;
				model.animToModel[i] = j;
				break;
			}
		}
	}

	if ( nodeName[0] && model.nodePart == -1 ) {
		Error( "Node part \"%s\" not found.", nodeName );
	}

	// Reparent animated bones to their nearest animated ancestor before
	// compacting the table; intermediate unused bones will disappear.

	for ( i = 0; i < model.numbones; i++ ) {
		bone = &model.bones[i];
		while ( bone->parent != -1 && !model.bones[bone->parent].used ) {
			bone->parent = model.bones[bone->parent].parent;
		}
	}

	// Shift the remaining bones and repair both parent and part indices
	// whenever an unused bone is removed.

	for ( bonenum = 0; bonenum < model.numbones; bonenum++ ) {
		if ( !model.bones[bonenum].used ) {
			for ( j = bonenum + 1; j < model.numbones; j++ ) {

				bone = &model.bones[j];

				assert( bone->parent != bonenum );
				if ( bone->parent > bonenum ) {
					bone->parent--;
				}
				model.bones[j - 1] = *bone;
			}

			for ( i = 0; i < model.numParts; i++ ) {
				
				assert( model.animToModel[i] != bonenum );
				if ( model.animToModel[i] > bonenum ) {
					model.animToModel[i]--;
				}
			}
			model.numbones--;
		}
	}
}

void Animation::LoadFrames( Script &script ) {
	int i, j, number, framerate, numframes, boneIndex, nodeBone;
	BoneFrame *bone, *parentBone, dummy;
	vec3_t offset, scale, axis[3];

	nodeBone = -1;
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !_stricmp( model.bones[i].name, "tag_origin" ) ) {
				nodeBone = i;
				break;
			}
		}
		if ( nodeBone < 0 ) {
			script.Error( "Model does not have a tag_origin bone" );
		}
	}

	script.MatchToken( "FRAMERATE", true );
	framerate = script.GetInteger( false );
	if ( framerate <= 0 ) {
		script.Error( "Framerate must be positive (using %d).", framerate );
	}
	script.MatchToken( "NUMFRAMES", true );
	numframes = script.GetInteger( false );
	if ( numframes <= 0 ) {
		script.Error( "numframes must be positive" );
	}
	model.numframes = numframes;
	model.framerate = framerate;
	printf( "framerate: %d\n", framerate );

	if ( model.frames ) {
		delete [] model.frames;
	}
	model.frames = new Frame[numframes];
	model.nodeFrames = new BoneFrame[numframes];

	for ( i = 0; i < numframes; i++ ) {
		model.frames[i].bones = new BoneFrame[model.numbones];
		script.MatchToken( "FRAME", true );
		model.frames[i].number = script.GetInteger( false );
		for ( j = 0; j < model.numNodeParts; j++ ) {
			script.MatchToken( "PART", true );
			number = script.GetInteger( false );
			if ( number != j ) {
				script.Error( "Bone number out of sync" );
			}
			script.MatchToken( "OFFSET", true );
			script.GetVector( offset, false );
			script.MatchToken( "SCALE", true );
			script.GetVector( scale, false );
			script.MatchToken( "X", true );
			script.GetVector( axis[0], false );
			script.MatchToken( "Y", true );
			script.GetVector( axis[1], false );
			script.MatchToken( "Z", true );
			script.GetVector( axis[2], false );

			boneIndex = model.animToModel[j];
			if ( boneIndex >= 0 ) {
				bone = &model.frames[i].bones[boneIndex];
			} else if ( j == model.nodePart ) {
				bone = &model.nodeFrames[i];
			} else {
				bone = &dummy;
			}
			VectorCopy( offset, bone->offset );
			VectorCopy( scale, bone->scale );
			VectorCopy( axis[0], bone->axis[0] );
			VectorCopy( axis[1], bone->axis[1] );
			VectorCopy( axis[2], bone->axis[2] );
		}
		for ( ; j < model.numParts; j++ ) {
			bone = &model.frames[i].bones[model.animToModel[j]];
			boneIndex = model.bones[model.animToModel[j]].parent;
			if ( boneIndex < 0 ) {
				script.Error( "Animation does not have a tag_origin bone in it" );
			}
			parentBone = &model.frames[i].bones[boneIndex];
			VectorCopy( parentBone->offset, bone->offset );
			VectorCopy( parentBone->scale, bone->scale );
			parentBone = &model.frames[i].bones[nodeBone];
			VectorCopy( parentBone->axis[0], bone->axis[0] );
			VectorCopy( parentBone->axis[1], bone->axis[1] );
			VectorCopy( parentBone->axis[2], bone->axis[2] );
		}
	}
}

void Animation::AddNotetrack( const char *name, int frame ) {
	int i, j, k;
	NotetrackChannel *channel;

	for ( i = 0; i < numChannels; i++ ) {
		channel = &channels[i];
		if ( !strcmp( name, channel->name ) ) {
			goto found;
		}
	}
	if ( numChannels >= MAX_NOTETRACK_CHANNELS ) {
		Error( "MAX_NOTETRACK_CHANNELS exceeded" );
	}
	channel = &channels[numChannels];
	if ( strlen( name ) >= NOTETRACK_NAME_LEN ) {
		Error( "NOTETRACK_NAME_LEN exceeded" );
	}
	if ( !strcmp( name, "end" ) ) {
		Error( "'end' is not an allowed user specified notetrack" );
	}
	strcpy( channel->name, name );
	channel->numFrames = 0;
	numChannels++;

found:
	for ( j = 0; j < channel->numFrames; j++ ) {
		if ( frame <= channel->frames[j] ) {
			if ( frame == channel->frames[j] ) {
				return;
			}
			break;
		}
	}
	if ( channel->numFrames >= MAX_NOTETRACK_FRAMES ) {
		Error( "MAX_NOTETRACK_FRAMES exceeded" );
	}
	for ( k = channel->numFrames - 1; k >= j; k-- ) {
		channel->frames[k + 1] = channel->frames[k];
	}
	channel->frames[j] = frame;
	channel->numFrames++;
}

int Animation::FindFrame( int number ) {
		int i;

		for ( i = model.numframes - 1; i >= 0; i-- ) {
			if ( model.frames[i].number == number ) {
				break;
			}
		}
		return i;
	}

static char *TrimWhitespace( char *s ) {
	int len;

	while ( *s == ' ' || *s == '\t' || *s == '\r' || *s == '\n' ) {
		s++;
	}
	for ( len = strlen( s ) - 1; len >= 0 && ( s[len] == ' ' || s[len] == '\t' || s[len] == '\r' || s[len] == '\n' ); len-- ) {
		s[len] = 0;
	}
	return s;
}

/* Dead-code reconstruction (not original source): unreferenced; the shared xconverter notetrack loader, written so that it does not pull in the runtime locale code early. */
void Animation::LoadNotetracks( Script &script ) {
	numChannels = 0;
	script.MatchToken( "NOTETRACKS", true );
	for ( int i = 0; i < model.numNodeParts; i++ ) {
		script.MatchToken( "PART", true );
		if ( script.GetInteger( false ) != i ) {
			script.Error( "Bone number out of sync" );
		}
		script.MatchToken( "NUMTRACKS", true );
		int numTracks = script.GetInteger( false );
		for ( int j = 0; j < numTracks; j++ ) {
			script.MatchToken( "NOTETRACK", true );
			if ( script.GetInteger( false ) != j ) {
				script.Error( "Notetrack number out of sync" );
			}
			script.MatchToken( "NUMKEYS", true );
			int numKeys = script.GetInteger( false );
			for ( int k = 0; k < numKeys; k++ ) {
				script.MatchToken( "FRAME", true );
				int number = script.GetInteger( false );
				char *name = script.GetToken( false );
				int frame = FindFrame( number );
				if ( frame >= 0 ) {
					int len = strlen( name ) + 1;
					char *lowerName = (char *)_alloca( len );
					for ( int n = len - 1; n >= 0; n-- ) {
						char ch = name[n];
						if ( ch >= 'A' && ch <= 'Z' ) ch += 'a' - 'A';
						lowerName[n] = ch;
					}
					char *trimmed = TrimWhitespace( lowerName );
					AddNotetrack( trimmed, frame );
				}
			}
		}
	}
}

void Animation::CopyBasePose( const Animation &source ) {
	model.numframes = 1;
	model.numbones = source.model.numbones;
	model.frames = new Frame[1];
	model.frames[0].bones = new BoneFrame[model.numbones];
	for ( int i = 0; i < model.numbones; i++ ) {
		BoneFrame *dest = &model.frames[0].bones[i];
		const BoneFrame *src = &source.model.frames[0].bones[i];
		Vec3Copy( src->offset, dest->offset );
		Vec3Copy( src->scale, dest->scale );
		Vec3Copy( src->axis[0], dest->axis[0] );
		Vec3Copy( src->axis[1], dest->axis[1] );
		Vec3Copy( src->axis[2], dest->axis[2] );
	}
}

Animation::Animation() {
		skinDir = 0;
		surfsFile = 0;
		Init();
	}

Animation::~Animation() {
		Free();
	}

void Animation::LoadAnimation( const char *filename, const char *node ) {
	Script script;
	memset( model.name, 0, sizeof( model.name ) );
	strncpy( model.name, filename, sizeof( model.name ) - 1 );
	script.LoadFile( filename );
	script.MatchToken( "ANIMATION", true );
	script.MatchToken( "VERSION", true );
	int version = script.GetInteger( false );
	if ( version != 3 ) {
		script.Error( "Expecting version %d but found version %d.\n", 3, version );
	}
	LoadParts( script, node );
	LoadFrames( script );
	LoadNotetracks( script );
}

void SkelModel::BuildModel( ConvertValue *cv, ModelLods *lods, int lod, char *modelName, const char *source, bool writeParts,
    const char *sourceDir, bool writeOffsets, const char *errorLog, const char *controllers, const char *stabilizers,
    BoneNames *bones, bool radialNormals, const float *radialOrigin, int iModelType, SurfaceNames *surfNames,
    SkinOverride *overrides, int numOverrides, const char *hitBox, int classificationLod,
    const char *surfsDir, const char *partsDir, bool allowHidingAllParts ) {
    char partsFilename[1024];
    char surfsFilename[1024];
    char filename[1024];
    this->sourceDir = sourceDir;
    this->writeOffsets = writeOffsets;
    this->errorLogName = errorLog;
    LoadBoneControllers( controllers );
    LoadBoneStabilizers( stabilizers );
    this->radialNormals = radialNormals;
    VectorCopy( radialOrigin, this->radialOrigin );
    LoadModelAndMaterials( source, overrides, numOverrides );
    CalculateEdgeLengths();
    BuildVertexHash();
    SmoothNormals();
    if ( !iModelType && !MakeRigid() ) iModelType = 1;
    I_strncpyz( model.name, modelName, sizeof( model.name ) );
    strcat( modelName, va( "%i", iModelType ) );
    CheckVertexRoots();
    CalculateBoneBounds();
    BuildSurfaces( allowHidingAllParts );
    CalculateSurfaceTangents();
    CheckSurfaceTexCoords();
    if ( hasFoliage ) {
        GenerateFoliageRandoms();
    }
    if ( writeParts ) {
        ClassifyBones( classificationLod );
        if ( hitBox[0] ) {
            if ( iModelType == MODELTYPE_PIECES ) throw "Hit box models are not supported with pieces models.";
            SkelModel *hitModel = new SkelModel;
            hitModel->LoadBoneControllers( controllers );
            hitModel->LoadBoneStabilizers( stabilizers );
            hitModel->LoadModel( hitBox );
            hitModel->CalculateEdgeLengths();
            hitModel->BuildVertexHash();
            hitModel->SmoothNormals();
            hitModel->CheckVertexRoots();
            hitModel->CalculateBoneBounds();
            CopyBoneBounds( hitModel );
            delete hitModel;
        }
        if ( iModelType == MODELTYPE_PIECES ) {
            if ( model.bones[0].parent != -1 ) throw "The first bone must be a root bone in pieces models.";
            for ( int i = 1; i < model.numbones; i++ ) {
                sprintf( partsFilename, "%s%s~%s", partsDir, modelName, model.bones[i].name );
                cv->AddTargetFile( partsFilename );
                WritePartsForBone( partsFilename, i );
            }
        } else {
            sprintf( partsFilename, "%s%s", partsDir, modelName );
            cv->AddTargetFile( partsFilename );
            WriteParts( partsFilename );
        }
    }
    ApplySkinOverrides( surfNames, overrides, numOverrides );
    if ( iModelType == MODELTYPE_PIECES ) {
        if ( lods->collisionLod != -1 ) throw "Pieces models can't have a collision lod.";
        for ( int i = 1; i < model.numbones; i++ ) {
            sprintf( surfsFilename, "%s%s~%s", surfsDir, modelName, model.bones[i].name );
            _strlwr( surfsFilename );
            cv->AddTargetFile( surfsFilename );
            WriteSurfaces( surfsFilename, false, i );
        }
    } else {
        sprintf( surfsFilename, "%s%s", surfsDir, modelName );
        _strlwr( surfsFilename );
        cv->AddTargetFile( surfsFilename );
        WriteSurfaces( surfsFilename, lods->collisionLod == lod, -1 );
    }
    if ( iModelType == MODELTYPE_PIECES ) {
        char targetDir[1024];
        char pieceDir[1024];
        char baseLodName[1024];
        strcpy( targetDir, cv->GetTargetDirectory( 0 ) );
        strcpy( baseLodName, lods->lods[0].filename );
        for ( int i = 1; i < model.numbones; i++ ) {
            CalculateBounds( lods, i );
            sprintf( filename, "%s%s~%s", targetDir, cv->GetName(), model.bones[i].name );
            sprintf( lods->lods[0].filename, "%s~%s", baseLodName, model.bones[i].name );
            cv->AddTargetFile( filename );
            WriteXModel( filename, lods, surfNames, overrides, numOverrides, NULL );
        }
        strcpy( pieceDir, cv->GetTargetDirectory( 3 ) );
        sprintf( filename, "%s%s", pieceDir, cv->GetName() );
        cv->AddTargetFile( filename );
        WritePieceNames( filename, cv->GetName() );
    } else {
        if ( lods->mins[0] > lods->maxs[0] ) CalculateBounds( lods, -1 );
    }
    if ( lods->collisionLod == lod ) {
        FreeCollModel();
        BuildCollisionModel( collmodel.Get() );
    }
    assert( lod == 0 || iModelType != MODELTYPE_PIECES );
    for ( int i = 0; i < model.numbones; i++ ) {
        bones->parents[i] = model.bones[i].parent;
        strcpy( bones->names[i], model.bones[i].name );
    }
    bones->count = model.numbones;
    CloseErrorLog();
}
