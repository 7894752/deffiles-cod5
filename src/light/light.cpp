/*
===========================================================================
Light definition converter.
===========================================================================
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../shared/vc8/assertive.h"
#include "light.h"

static char s_outputPath[1024];
/* Dead-code reconstruction (not original source): unreferenced file-scope counter for converted light definitions. */
static int s_lightDefCount = 0;

/*
=============
GetValue
=============
*/
static inline ConvertValue *GetValue( ConvertValue *cv, const char *key )
{
	ConvertValue *value;

	value = cv->GetValue( key );
	if ( !value )
		throw va( "missing value for key '%s'", key );
	return value;
}

/*
=============
WriteImage
=============
*/
static void WriteImage( FILE *fp, ConvertValue *cv, const char *imageKey )
{
	const char *imageName;
	char name[64];
	char *extension;
	GfxImage *image;

	imageName = GetValue( cv, imageKey )->GetString();
	strcpy( name, Com_GetFilenameSubString( imageName ) );
	extension = FindExtension( name );
	if ( *extension )
	{
		assert( extension[-1] == '.' );
		extension[-1] = 0;
	}
	if ( *imageName )
	{
		image = Image_Load( cv, imageName, MAPTYPE_2D, true, IMGDEF_NOPICMIP, 0, 1, 1 );
		Image_Save( cv, name, IMG_FORMAT_BITMAP_RGBA, image, TS_FUNCTION );
	}

	fputc( SAMPLER_FILTER_LINEAR | SAMPLER_CLAMP_U | SAMPLER_CLAMP_V, fp );
	fputs( name, fp );
	fputc( 0, fp );
}

/*
=============
WriteLight
=============
*/
static inline void WriteLight( FILE *fp, ConvertValue *cv )
{
	WriteImage( fp, cv, "attenuationMap" );
}

/*
=============
Convert
=============
*/
int Convert( ConvertValue *cv )
{
	FILE *fp;

	CheckConvertValueVersion( cv );
	Image_SetTargetDirectoryIndex( 1 );
	fp = NULL;
	try
	{
		if ( !cv->CheckBuildVersion( getBuildVersion() ) )
			throw Exception( "version number for dll does not match converter" );
		sprintf( s_outputPath, "%s%s", cv->GetTargetDirectory( 0 ), cv->GetName() );
		cv->AddTargetFile( s_outputPath );
		Image_BeginConversion( cv );
		fp = fopen( s_outputPath, "wb" );
		if ( !fp )
		{
			printf( "Cannot open '%s'\n", s_outputPath );
			fflush( stdout );
			Image_EndConversion();
			return 1;
		}
		WriteLight( fp, cv );
		fclose( fp );
		fflush( stdout );
		Image_WriteCacheDependencies( cv );
		Image_EndConversion();
		return 0;
	}
	catch ( const char *message )
	{
		if ( *message )
		{
			printf( "\nERROR: " );
			printf( "%s\n\n", message );
		}
	}
	catch ( Exception &e )
	{
		printf( "\nERROR: " );
		printf( "%s\n\n", e.m_msg );
	}
	catch ( ... )
	{
		printf( "\nERROR: " );
		printf( "Unhandled exception\n\n" );
	}
	if ( fp )
		fclose( fp );
	fflush( stdout );
	Image_EndConversion();
	return 1;
}

/*
=============
WriteOptionalString
=============
*/
// Dead-code reconstruction (not original source)
void WriteOptionalString( FILE *fp, ConvertValue *cv, const char *key )
{
	ConvertValue *value;

	value = cv->GetValue( key );
	if ( value )
		fputs( value->GetString(), fp );
	fputc( 0, fp );
}
