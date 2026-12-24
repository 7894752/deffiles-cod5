/*
===========================================================================
Material properties converter.
===========================================================================
*/

#ifndef MATERIAL_PROPERTIES_H
#define MATERIAL_PROPERTIES_H

#include <string>
#include "../convert_value.h"

#define ARRAY_COUNT( array ) (sizeof( array ) / sizeof( (array)[0] ))

#include "../material_common/material_properties.h"

#include "../material_common/exceptions.h"

const char *Image_GetNameWithoutDirPrefix( ConvertValue *cv );
void Image_GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize );
unsigned int Com_BlockChecksumKey32( const void *buffer, unsigned int length, unsigned int crc );
char *va( const char *format, ... );
void I_strncpyz( char *dest, const char *src, int destsize );

#endif
