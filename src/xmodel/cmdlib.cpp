/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <windows.h>
#include <mmsystem.h>
#include <vector>
#include "../universal/q_shared.h"
#include "../shared/vc8/assertive.h"

static char full[1024];
static void (*errorHandler)( const char *format, va_list args );

/*
Dead-code reconstruction (not original source).
The shared file and path routines follow the published Quake III cmdlib
and the Call of Duty 2 converter source. The error callback's storage
follows an additional path buffer. None of these routines is called by
this converter.
*/
#include <sys/types.h>
#include <sys/stat.h>
#include <direct.h>
#include <io.h>
#include <ctype.h>
typedef enum { qfalse, qtrue } qboolean;
#define MEM_BLOCKSIZE 4096
#define PATHSEPERATOR '/'

extern "C" {
char *ExpandArg (const char *path);
void Q_getwd (char *out);
int Q_filelength( FILE *f );
FILE *SafeOpenRead (const char *filename);
qboolean	FileExists (const char *filename);
int LoadFile( const char *filename, void **bufferptr );
int    LoadFileBlock( const char *filename, void **bufferptr );
int    TryLoadFile (const char *filename, void **bufferptr);
void    SaveFile (const char *filename, const void *buffer, int count);
void DefaultExtension (char *path, const char *extension);
void DefaultPath (char *path, const char *basepath);
void    StripFilename (char *path);
void ExtractFilePath (const char *path, char *dest);
void ExtractFileBase (const char *path, char *dest);
void ExtractFileExtension (const char *path, char *dest);
int ParseHex (const char *hex);
}

/* Dead-code reconstruction (not original source): unreferenced; places the inline I_strlen copy at the start of cmdlib. */
int Cmdlib_Strlen( const char *s ) {
    return I_strlen( s );
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the winmm timeGetTime import. */
extern "C" double I_FloatTime( void ) {
    return timeGetTime() / 1000.0;
}

/*
=============
Error
=============
*/
extern "C" void Error( const char *format, ... ) {
    va_list args;
    va_start( args, format );
    if ( errorHandler ) {
        errorHandler( format, args );
    }
    va_end( args );
}

/*
=============
SetErrorHandler
=============
*/
extern "C" void SetErrorHandler( void (*handler)( const char *format, va_list args ) ) {
    errorHandler = handler;
}

int Q_filelength( FILE *f ) {
	int pos;
	int end;

	pos = ftell( f );
	fseek( f, 0, SEEK_END );
	end = ftell( f );
	fseek( f, pos, SEEK_SET );
	return end;
}

/*
=============
SafeOpenWrite
=============
*/
extern "C" FILE *SafeOpenWrite( const char *filename ) {
    FILE *file;
    file = fopen( filename, "wb" );
    if ( !file ) {
        Error( "Error opening %s: %s", filename, strerror( errno ) );
    }
    return file;
}

FILE *SafeOpenRead (const char *filename)
{
	FILE	*f;

	f = fopen(filename, "rb");

	if (!f)
		Error ("Error opening %s: %s",filename,strerror(errno));

	return f;
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the cmdlib file name and format strings in their original order. */
extern "C" void SafeRead( FILE *f, void *buffer, int count ) {
	assertWithInt( count > 0, count );
	if ( fread( buffer, 1, count, f ) != (size_t)count ) {
		Error( "File read failure" );
	}
}

/*
=============
SafeWrite
=============
*/
extern "C" void SafeWrite( FILE *file, const void *buffer, int count ) {
    int written;
    assertWithInt( count >= 0, count );
    written = fwrite( buffer, 1, count, file );
    if ( written != count ) {
        Error( "File write failure - wrote %i of %i bytes", written, count );
    }
}

qboolean	FileExists (const char *filename)
{
	FILE	*f;

	f = fopen (filename, "r");
	if (!f)
		return qfalse;
	fclose (f);
	return qtrue;
}

int LoadFile( const char *filename, void **bufferptr ) {
	FILE *f;
	int length;
	void *buffer;

	*bufferptr = NULL;
	f = fopen( filename, "rb" );
	if ( !f ) {
		return -1;
	}
	length = Q_filelength( f );
	buffer = malloc( length + 1 );
	( (char *)buffer )[length] = 0;
	SafeRead( f, buffer, length );
	fclose( f );
	*bufferptr = buffer;
	return length;
}

int    LoadFileBlock( const char *filename, void **bufferptr )
{
	FILE	*f;
	int    length, nBlock, nAllocSize;
	void    *buffer;

	f = SafeOpenRead (filename);
	length = Q_filelength (f);
  nAllocSize = length;
  nBlock = nAllocSize % MEM_BLOCKSIZE;
  if ( nBlock > 0) {
    nAllocSize += MEM_BLOCKSIZE - nBlock;
  }
	buffer = malloc (nAllocSize+1);
  memset(buffer, 0, nAllocSize+1);
	SafeRead (f, buffer, length);
	fclose (f);

	*bufferptr = buffer;
	return length;
}

int    TryLoadFile (const char *filename, void **bufferptr)
{
	FILE	*f;
	int    length;
	void    *buffer;

	*bufferptr = NULL;

	f = fopen (filename, "rb");
	if (!f)
		return -1;
	length = Q_filelength (f);
	buffer = malloc (length+1);
	((char *)buffer)[length] = 0;
	SafeRead (f, buffer, length);
	fclose (f);

	*bufferptr = buffer;
	return length;
}

void    SaveFile (const char *filename, const void *buffer, int count)
{
	FILE	*f;

	f = SafeOpenWrite (filename);
	SafeWrite (f, buffer, count);
	fclose (f);
}

void DefaultExtension (char *path, const char *extension)
{
	char    *src;
//
// if path doesnt have a .EXT, append extension
// (extension should include the .)
//
	src = path + strlen(path) - 1;

	while (*src != '/' && *src != '\\' && src != path)
	{
		if (*src == '.')
			return;                 // it has an extension
		src--;
	}

	strcat (path, extension);
}

void DefaultPath (char *path, const char *basepath)
{
	char    temp[128];

	if (path[0] == PATHSEPERATOR)
		return;                   // absolute path location
	strcpy (temp,path);
	strcpy (path,basepath);
	strcat (path,temp);
}

void    StripFilename (char *path)
{
	int             length;

	length = strlen(path)-1;
	while (length > 0 && path[length] != PATHSEPERATOR)
		length--;
	path[length] = 0;
}

/*
=============
StripExtension
=============
*/
extern "C" void    StripExtension (char *path)
{
	int             length;

	length = strlen(path)-1;
	while (length > 0 && path[length] != '.')
	{
		length--;
		if (path[length] == '/' || path[length] == '\\')
			return;		// no extension
	}
	if (length)
		path[length] = 0;
}

void ExtractFilePath (const char *path, char *dest)
{
	const char    *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != '\\' && *(src-1) != '/')
		src--;

	memcpy (dest, path, src-path);
	dest[src-path] = 0;
}

void ExtractFileBase (const char *path, char *dest)
{
	const char    *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != PATHSEPERATOR)
		src--;

	while (*src && *src != '.')
	{
		*dest++ = *src++;
	}
	*dest = 0;
}

void ExtractFileExtension (const char *path, char *dest)
{
	const char    *src;

	src = path + strlen(path) - 1;

//
// back up until a . or the start
//
	while (src != path && *(src-1) != '.')
		src--;
	if (src == path)
	{
		*dest = 0;	// no extension
		return;
	}

	strcpy (dest,src);
}

int ParseHex (const char *hex)
{
	const char    *str;
	int    num;

	num = 0;
	str = hex;

	while (*str)
	{
		num <<= 4;
		if (*str >= '0' && *str <= '9')
			num += *str-'0';
		else if (*str >= 'a' && *str <= 'f')
			num += 10 + *str-'a';
		else if (*str >= 'A' && *str <= 'F')
			num += 10 + *str-'A';
		else
			Error ("Bad hex number: %s",hex);
		str++;
	}

	return num;
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime vprintf in its original link order. */
extern "C" void qprintf( const char *format, ... ) {
    va_list args;
    va_start( args, format );
    vprintf( format, args );
    va_end( args );
}

/*
=============
Com_Printf
=============
*/
void Com_Printf( int channel, const char *format, ... ) {
    va_list args;
    va_start( args, format );
    vprintf( format, args );
    va_end( args );
    fflush( stdout );
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime vsprintf in its original link order. */
extern "C" int Q_vsprintf( char *dest, const char *format, va_list args ) {
    return vsprintf( dest, format, args );
}

/*
=============
Com_Error
=============
*/
void Com_Error( errorParm_t code, const char *format, ... ) {
    va_list args;
    va_start( args, format );
    vprintf( format, args );
    va_end( args );
    Error( format );
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime getcwd linked. */
void Q_getwd (char *out)
{
	int i = 0;

#ifdef WIN32
   _getcwd (out, 256);
   strcat (out, "\\");
#else
   getwd (out);
   strcat (out, "/");
#endif

   while ( out[i] != 0 )
   {
	   if ( out[i] == '\\' )
		   out[i] = '/';
	   i++;
   }
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the cmdlib path helper linked. */
char *ExpandArg (const char *path)
{
	if (path[0] != '/' && path[0] != '\\' && path[1] != ':')
	{
		Q_getwd (full);
		strcat (full, path);
	}
	else
		strcpy (full, path);
	return full;
}


