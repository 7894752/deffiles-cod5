/*
===========================================================================
Weapon converter.

Writes weapon definitions and registers their model, animation and effect
dependencies.
===========================================================================
*/

#include "../shared/stdafx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../convert_value.h"
#include "../shared/buildnumber.h"

struct WeaponAssetField {
	const char *name;
	unsigned directory;
};

static WeaponAssetField assetFields[] = {
	{ "gunModel", 2 },
	{ "gunModel2", 2 },
	{ "gunModel3", 2 },
	{ "gunModel4", 2 },
	{ "gunModel5", 2 },
	{ "gunModel6", 2 },
	{ "gunModel7", 2 },
	{ "gunModel8", 2 },
	{ "gunModel9", 2 },
	{ "gunModel10", 2 },
	{ "gunModel11", 2 },
	{ "gunModel12", 2 },
	{ "gunModel13", 2 },
	{ "gunModel14", 2 },
	{ "gunModel15", 2 },
	{ "gunModel16", 2 },
	{ "handModel", 2 },
	{ "worldModel", 2 },
	{ "worldModel2", 2 },
	{ "worldModel3", 2 },
	{ "worldModel4", 2 },
	{ "worldModel5", 2 },
	{ "worldModel6", 2 },
	{ "worldModel7", 2 },
	{ "worldModel8", 2 },
	{ "worldModel9", 2 },
	{ "worldModel10", 2 },
	{ "worldModel11", 2 },
	{ "worldModel12", 2 },
	{ "worldModel13", 2 },
	{ "worldModel14", 2 },
	{ "worldModel15", 2 },
	{ "worldModel16", 2 },
	{ "rocketModel", 2 },
	{ "knifeModel", 2 },
	{ "worldKnifeModel", 2 },
	{ "viewFlashEffect", 3 },
	{ "worldFlashEffect", 3 },
	{ "idleAnim", 4 },
	{ "emptyIdleAnim", 4 },
	{ "fireAnim", 4 },
	{ "holdFireAnim", 4 },
	{ "lastShotAnim", 4 },
	{ "rechamberAnim", 4 },
	{ "meleeAnim", 4 },
	{ "meleeChargeAnim", 4 },
	{ "reloadAnim", 4 },
	{ "reloadEmptyAnim", 4 },
	{ "reloadStartAnim", 4 },
	{ "reloadEndAnim", 4 },
	{ "raiseAnim", 4 },
	{ "dropAnim", 4 },
	{ "altRaiseAnim", 4 },
	{ "altDropAnim", 4 },
	{ "quickRaiseAnim", 4 },
	{ "quickDropAnim", 4 },
	{ "sprintInAnim", 4 },
	{ "sprintLoopAnim", 4 },
	{ "sprintOutAnim", 4 },
	{ "adsFireAnim", 4 },
	{ "adsLastShotAnim", 4 },
	{ "adsRechamberAnim", 4 },
	{ "adsUpAnim", 4 },
	{ "adsDownAnim", 4 },
};

static const char *effectFields[] = {
	"viewFlashEffect",
	"worldFlashEffect",
	"viewShellEjectEffect",
	"worldShellEjectEffect",
	"viewLastShotEjectEffect",
	"worldLastShotEjectEffect",
	"projExplosionEffect",
	"projDudEffect",
	"projTrailEffect",
	"projIgnitionEffect",
	"tagFx_preparationEffect",
	"tagFlash_preparationEffect",
};

/*
=============
DllMain
=============
*/
BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, LPVOID reserved ) {
	return TRUE;
}

/*
=============
NormalizeEffectName
=============
*/
static char *NormalizeEffectName( char *name ) {
	char *extension = 0;
	char *p;

	for ( p = name; *p; p++ ) {
		if ( *p == '\\' ) {
			*p = '/';
			extension = 0;
		} else if ( *p == '.' ) {
			extension = p;
		} else if ( isupper( *p ) ) {
			*p += 'a' - 'A';
		}
	}
	if ( *name == '/' ) {
		name++;
	}
	if ( !strncmp( name, "fx/", 3 ) ) {
		name += 3;
	}
	if ( extension ) {
		*extension = 0;
	}
	return name;
}

/*
=============
IsEffectField
=============
*/
static bool IsEffectField( const char *key ) {
	for ( unsigned i = 0; i != sizeof( effectFields ) / sizeof( effectFields[0] ); i++ ) {
		if ( !strcmp( key, effectFields[i] ) ) {
			return true;
		}
	}
	return false;
}

/*
=============
WriteConfigString
=============
*/
int WriteConfigString( FILE *f, int index, ConvertValue *cv ) {
	char buffer[1024];
	char sourcePath[1024];
	const char *key;
	const char *text;
	ConvertValue *value;
	int i, length;
	unsigned asset;

	value = cv->GetValue( "configstringFileType" );
	if ( !value ) {
		printf( "To use the weapon converter, you must specify a configstringFileType key for the file type identifier.\n" );
		return 0;
	}

	strcpy( buffer, value->GetString() );
	fprintf( f, buffer );

	for ( key = cv->GetNextKey( 0 ); key; key = cv->GetNextKey( key ) ) {
		if ( !strcmp( key, "configstringFileType" ) || !strcmp( key, "targetFolder" ) ) {
			continue;
		}

		fprintf( f, "\\%s", key );
		value = cv->GetValue( key );
		if ( !value->IsPrimType() ) {
			printf( "Non-PrimType key import found. Not valid in a configstring format file.\n" );
			return 0;
		}

		strcpy( buffer, value->GetString() );
		length = strlen( buffer );
		for ( i = 0; i < length; i++ ) {
			if ( buffer[i] == '\\' ) {
				buffer[i] = '/';
			} else if ( buffer[i] == '"' ) {
				buffer[i] = '\'';
			} else if ( buffer[i] == ';' ) {
				buffer[i] = ':';
			}
		}

		text = buffer;
		if ( buffer[0] ) {
			if ( !strcmp( key, "aiVsAiAccuracyGraph" ) ) {
				sprintf( sourcePath, "%sraw\\accuracy\\aivsai\\%s", cv->GetSourceRootDirectory(), buffer );
				cv->AddSourceFile( sourcePath );
			} else if ( !strcmp( key, "aiVsPlayerAccuracyGraph" ) ) {
				sprintf( sourcePath, "%sraw\\accuracy\\aivsplayer\\%s", cv->GetSourceRootDirectory(), buffer );
				cv->AddSourceFile( sourcePath );
			} else if ( IsEffectField( key ) ) {
				sprintf( sourcePath, "%sraw\\%s", cv->GetSourceRootDirectory(), buffer );
				cv->AddSourceFile( sourcePath );
				text = NormalizeEffectName( buffer );
			} else {
				for ( asset = 0; asset < sizeof( assetFields ) / sizeof( assetFields[0] ); asset++ ) {
					if ( !strcmp( key, assetFields[asset].name ) ) {
						cv->AddSourceAsset( cv->GetRelativeTargetDirectory( assetFields[asset].directory ), buffer, "" );
						break;
					}
				}
			}
		}
		fprintf( f, "\\%s", text );
	}
	return 1;
}

static char filename[1024];

/*
=============
Convert
=============
*/
int Convert( ConvertValue *cv ) {
	char folder[1024];
	ConvertValue *value;
	int index;
	FILE *f;

	index = 0;
	CheckConvertValueVersion( cv );
	if ( !cv->CheckBuildVersion( getBuildVersion() ) ) {
		printf( "\nERROR: " );
		printf( "version number for dll does not match converter" );
		fflush( stdout );
		return 1;
	}
	value = cv->GetValue( "targetFolder" );
	if ( value ) {
		strcpy( folder, value->GetString() );
		index = folder[0] - '1';
		if ( index < 0 || index > 9 ) {
			printf( "WARNING: targetFolder '%s' out of range. First character should be a number to specify the folder\n", folder );
			fflush( stdout );
			return 1;
		}
		if ( !cv->GetTargetDirectory( index ) ) {
			printf( "WARNING: targetFolder '%s' out of range.\n", folder );
			fflush( stdout );
			return 1;
		}
	}
	sprintf( filename, "%s%s", cv->GetTargetDirectory( index ), cv->GetName() );
	cv->AddTargetFile( filename );
	f = fopen( filename, "wb" );
	if ( !f ) {
		printf( "Cannot open '%s'\n", filename );
		fflush( stdout );
		return 1;
	}
	if ( !WriteConfigString( f, index, cv ) ) {
		fclose( f );
		fflush( stdout );
		return 1;
	}
	fclose( f );
	fflush( stdout );
	return 0;
}
