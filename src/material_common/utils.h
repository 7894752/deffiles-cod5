/*
===========================================================================
Converter file and string utilities.
===========================================================================
*/
#ifndef MATERIAL_UTILS_H
#define MATERIAL_UTILS_H

#include <stdio.h>
#include "../shared/format_limits.h"
#include "../shared/convert_types.h"

class ConvertValue;

void Com_Printf( int channel, const char *format, ... );
char *FindExtension( char *name );
const char *Com_GetFilenameSubString( const char *pathname );
void CreatePath( const char *path );
char *va( const char *format, ... );
void CopyNormalizedPath( const char *src, char *dest, int destSize );
int StringToEnum( const char *string, const EnumName *names, int count, const char *errorFormat );
void TouchTargetFile( ConvertValue *cv, const char *path );
int LoadRawFile( const char *filename, char **raw );
const char *FindPlatformSpecificFile( const char *platformName, const char *filename );

#endif
