/*
===========================================================================
Material properties converter.
===========================================================================
*/

#include <stdio.h>
#include <string.h>
#include "material_properties.h"
#include "../shared/buildnumber.h"

static char filename[1024];

/*
=============
Convert
=============
*/
int Convert( ConvertValue *cv ) {
    CheckConvertValueVersion( cv );
    try {
        if ( !cv->CheckBuildVersion( getBuildVersion() ) ) {
            throw Exception( "version number for dll does not match converter" );
        }

        const char *materialName = Image_GetNameWithoutDirPrefix( cv );
        Image_GetTargetDirectory( cv, 2, filename, sizeof( filename ) - strlen( materialName ) );
        strcat( filename, materialName );
        cv->AddTargetFile( filename );
        FILE *fp = fopen( filename, "wb" );
        if ( !fp ) {
            printf( "Cannot open '%s'\n", filename );
            fflush( stdout );
            return 1;
        }

        MaterialProperties material;
        Material_SetInfoParms( &material, cv );
        unsigned int crc = 0;
        const char *key = 0;
        for ( ;; ) {
            key = cv->GetNextKey( key );
            if ( !key ) {
                fwrite( &material, sizeof( material ), 1, fp );
                fwrite( &crc, sizeof( crc ), 1, fp );
                fclose( fp );
                return 0;
            }
            if ( !strncmp( key, "locale_", 7 ) || !strcmp( key, "usage" ) || !strcmp( key, "surfaceType" ) ) {
                continue;
            }
            const char *value = cv->GetValue( key )->GetString();
            crc = Com_BlockChecksumKey32( key, strlen( key ), crc );
            crc = Com_BlockChecksumKey32( value, strlen( value ), crc );
        }

    }
    catch ( const char *message ) {
        if ( *message ) {
            printf( "\nERROR: " );
            printf( "%s\n\n", message );
        }
    }
    catch ( ParseErrorException & ) {
    }
    catch ( Exception &e ) {
        printf( "\nERROR: " );
        printf( "%s\n\n", e.m_msg );
    }
    catch ( ... ) {
        printf( "\nERROR: " );
        printf( "Unhandled exception\n\n" );
    }
    return 1;
}
