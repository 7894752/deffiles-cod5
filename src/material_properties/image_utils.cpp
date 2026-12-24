/*
===========================================================================
Image conversion helpers.
===========================================================================
*/

/*
Dead-code reconstruction (not original source).
The material-properties converter retains the sampler lookup tables although
it does not call the sampler helpers. The material converter contains the
corresponding four-entry and six-entry lookup bodies, string literals, table
values and exception paths. The shared helpers preserve those operations.
*/

#include <string.h>
#include "material_properties.h"
#include "image_types.h"
#include "../shared/gfx_state_tables.h"


static int s_targetDirectoryIndex;

static const EnumName s_clampNames[] = {
    { "no tile", 0xE0 },
    { "tile vertical", 0x20 },
    { "tile horizontal", 0x40 },
    { "tile both", 0 }
};
static const EnumName s_filterNames[] = {
    { "nomip nearest", 0x01 },
    { "nomip bilinear", 0x02 },
    { "mip (1x bilinear)", 0x0A },
    { "mip (1x trilinear)", 0x12 },
    { "mip standard (2x bilinear)", 0x0B },
    { "mip more expensive (2x trilinear)", 0x13 },
    { "mip expensive (4x bilinear)", 0x0C },
    { "mip most expensive (4x trilinear)", 0x14 }
};

/*
=============
Image_AddSamplerState
=============
*/
template <int count>
static bool Image_AddSamplerState( const EnumName (&names)[count], const char *name, unsigned char *samplerState ) {
    for ( int i = 0; i != count; i++ ) {
        if ( !strcmp( name, names[i].name ) ) {
            *samplerState |= names[i].value;
            return true;
        }
    }
    return false;
}

/*
=============
Image_SamplerStateFromStrings
=============
*/
unsigned char Image_SamplerStateFromStrings( const char *clamp, const char *filter ) {
    unsigned char samplerState;

    samplerState = 0;
    if ( !Image_AddSamplerState( s_clampNames, clamp, &samplerState ) ) {
        throw Exception( va( "unknown tile mode '%s'", clamp ) );
    }
    if ( !Image_AddSamplerState( s_filterNames, filter, &samplerState ) ) {
        throw Exception( va( "unknown filter mode '%s'", filter ) );
    }
    return samplerState;
}

/*
=============
Image_FormatFromString
=============
*/
int Image_FormatFromString( const char *name ) {
	static const EnumName s_formatNames[] = {
		{ "<auto compression>", IMG_FORMAT_INVALID },
		{ "DXT1", IMG_FORMAT_DXT1 },
		{ "DXT3", IMG_FORMAT_DXT3 },
		{ "DXT5", IMG_FORMAT_DXT5 },
		{ "Uncompressed", IMG_FORMAT_BITMAP_RGBA },
		{ "Alpha Only", IMG_FORMAT_BITMAP_ALPHA }
	};

	return StringToEnum( name, s_formatNames, ARRAY_COUNT( s_formatNames ), "unknown format '%s'" );
}

/*
=============
Image_SetTargetDirectoryIndex
=============
*/
void Image_SetTargetDirectoryIndex( int index ) {
	s_targetDirectoryIndex = index;
}

/*
=============
Image_GetTargetDirectoryIndex
=============
*/
int Image_GetTargetDirectoryIndex() {
	return s_targetDirectoryIndex;
}

/*
=============
Image_GetNameWithoutDirPrefix
=============
*/
const char *Image_GetNameWithoutDirPrefix( ConvertValue *cv ) {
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
Image_GetTargetDirectory
=============
*/
void Image_GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize ) {
	const char *targetDir;
	char name[1024];
	char *end;
	const char *pos;
	int posIndex;

	targetDir = cv->GetTargetDirectory( targetIndex );
	I_strncpyz( name, cv->GetName(), sizeof( name ) );
	if ( name[0] != '[' ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	end = strchr( name, ']' );
	if ( !end ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	*end = 0;
	pos = strstr( targetDir, "/raw/" );
	if ( !pos ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	pos += 5;
	posIndex = pos - targetDir;
	I_strncpyz( fullDir, targetDir, posIndex + 1 );
	I_strncpyz( fullDir + posIndex, name + 1, fullDirSize - posIndex );
	posIndex += strlen( name + 1 );
	I_strncpyz( fullDir + posIndex, pos - 1, fullDirSize - posIndex );
}

/*
Dead-code reconstruction (not original source).
Provides a default compression choice for callers of the shared image helpers.
Unused by this converter.
*/
const char *Image_DefaultFormatName( bool hasAlpha ) {
    return hasAlpha ? "DXT5" : "DXT1";
}
