/*
===========================================================================
Call of Duty: World at War converter tools.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

// Asset-manager entry point and model-match tables.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../convert_value.h"
#include "../xconverter/xanim_model.h"

#include "../universal/q_parse.h"
#include "../universal/q_shared.h"
#include "../shared/buildnumber.h"

extern "C" int FS_ReadFile( const char *filename, void **buffer );

extern "C" void SetErrorHandler( void (*handler)( const char *format, va_list args ) );


#include "../xconverter/files.h"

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
LoadModelMatches
=============
*/
void LoadModelMatches( ConvertValue *cv ) {
	static bool modelMatchesLoaded;
	char filename[1024];
	char error[1024];
	void *buffer;
	sprintf( filename, "%s%s", cv->GetSourceDirectory(), "source_data/modelmatch.csv" );
	cv->AddSourceFile( filename );
	if ( !modelMatchesLoaded ) {
		modelMatchesLoaded = true;
		if ( FS_ReadFile( filename, &buffer ) < 0 ) {
			throw va( "could not find '%s'", filename );
		}
		Com_BeginParseSession( filename );
		Com_SetCSV( true );
		const char *text = (const char *)buffer;
		bool first = true;
		while ( 1 ) {
			const char *name = Com_ParseOnLine( &text );
			if ( !text ) break;
			if ( !name[0] ) {
				Com_SkipRestOfLine( &text );
				first = true;
				continue;
			}
			sprintf( filename, "%smodel_export/%s", cv->GetSourceDirectory(), name );
			try {
				LoadQuatBones( filename, first );
			} catch ( char *message ) {
				Com_EndParseSession();
				free( buffer );
				sprintf( error, "Error in '%s':\n%s", "source_data/modelmatch.csv", message );
				throw error;
			}
			first = false;
		}
		Com_EndParseSession();
		free( buffer );
	}
}

/*
=============
ErrorHandler
=============
*/
void ErrorHandler( const char *format, va_list args ) {
    char message[1024];
    vsprintf( message, format, args );
    throw message;
}

/*
=============
Convert
=============
*/
extern "C" __declspec(dllexport) int Convert( ConvertValue *cv ) {
	char type[1024];
	char filename[1024];
	char *buffer;
	const char *modelName = 0;
	static ThreadLocal<AnimationOptions> options;
	CheckConvertValueVersion( cv );
	SetErrorHandler( ErrorHandler );
	try {
		if ( !cv->CheckBuildVersion( getBuildVersion() ) ) {
			throw va( "version number for dll does not match converter" );
		}
		const char *animName = cv->GetValue( "filename" )->GetString();
		if ( !animName[0] ) Error( "filename was not specified" );
		sprintf( options->animFilename, "%sxanim_export/%s", cv->GetSourceDirectory(), animName );
		const char *notetrackName = cv->GetValue( "notetrackfile" )->GetString();
		if ( !notetrackName[0] ) {
			options->notetrackFilename[0] = 0;
		} else {
			sprintf( options->notetrackFilename, "%s%s", cv->GetSourceDirectory(), notetrackName );
		}
		printf( "Converting xanim '%s'...\n", options->animFilename );
		sprintf( options->outputFilename, "%s%s", cv->GetTargetDirectory( 0 ), cv->GetName() );
		options->looping = cv->GetValue( "looping" )->GetInteger() != 0;
		options->useBones = cv->GetValue( "useBones" )->GetInteger() != 0;
		strcpy( type, cv->GetValue( "type" )->GetString() );
		if ( !_stricmp( type, "absolute" ) ) options->type = 0;
		else if ( !_stricmp( type, "relative" ) ) options->type = 1;
		else if ( !_stricmp( type, "delta" ) ) options->type = 2;
		else if ( !_stricmp( type, "mp_torso" ) ) options->type = 3;
		else if ( !_stricmp( type, "mp_legs" ) ) options->type = 4;
		else if ( !_stricmp( type, "mp_fullbody" ) ) options->type = 5;
		else if ( !_stricmp( type, "additive" ) ) options->type = 6;
		else Error( "bad anim type '%s' for '%s'", type, cv->GetName() );
		strcpy( options->node, cv->GetValue( "node" )->GetString() );
		options->rotationThreshold = cv->GetValue( "angleError" )->GetFloat();
		if ( options->rotationThreshold < 0.05f ) options->rotationThreshold = 0.05f;
		options->translationThreshold = cv->GetValue( "translationError" )->GetFloat();
		if ( options->translationThreshold < 0.025f ) options->translationThreshold = 0.025f;
		strcpy( options->stabilizers, cv->GetValue( "boneStabilizers" )->GetString() );
		if ( options->type == 3 || options->type == 4 || options->type == 5 ) {
			if ( options->type == 3 || options->type == 5 ) {
				sprintf( filename, "%s%s", cv->GetSourceDirectory(), "source_data/multiplayerstabilizers.csv" );
				cv->AddSourceFile( filename );
				if ( FS_ReadFile( filename, (void **)&buffer ) < 0 ) {
					throw va( "could not find '%s'", filename );
				}
				Com_BeginParseSession( filename );
				Com_SetCSV( true );
				const char *text = buffer;
				while ( 1 ) {
					const char *bone = Com_Parse( &text );
					if ( !text ) break;
					strcat( options->stabilizers, va( " \"%s\"", bone ) );
					bone = Com_Parse( &text );
					if ( !text ) {
						Com_EndParseSession();
						free( buffer );
						throw va( "error in reading '%s'", filename );
					}
					strcat( options->stabilizers, va( " \"%s\"", bone ) );
				}
				Com_EndParseSession();
				free( buffer );
			}
			switch ( options->type ) {
			case 3: modelName = "anim_dependancies\\character_models\\mp\\torso.XMODEL_EXPORT"; options->type = 1; break;
			case 4: modelName = "anim_dependancies\\character_models\\mp\\legs.XMODEL_EXPORT"; options->type = 1; break;
			case 5: modelName = "anim_dependancies\\character_models\\mp\\fullbody.XMODEL_EXPORT"; options->type = 2; break;
			}
		}
		if ( !modelName ) {
			modelName = cv->GetValue( "model" )->GetString();
			if ( !modelName[0] ) Error( "model was not specified" );
		}
		sprintf( options->modelFilename, "%smodel_export/%s", cv->GetSourceDirectory(), modelName );
		cv->AddSourceFile( options->modelFilename );
		cv->AddSourceFile( options->animFilename );
		cv->AddTargetFile( options->outputFilename );
		if ( options->notetrackFilename[0] ) {
			cv->AddSourceFile( options->notetrackFilename );
		}
		LoadModelMatches( cv );
		g_cv.Set( cv );
		ConvertAnimation( options.Get() );
		fflush( stdout );
		return 0;
	} catch ( char *message ) {
		printf( "\nERROR: " );
		printf( "%s\n", message );
		fflush( stdout );
	}
	return 1;
}
