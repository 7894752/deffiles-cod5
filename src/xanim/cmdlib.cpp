/*
===========================================================================
Call of Duty: World at War converter tools.

File output and error callbacks.
===========================================================================
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <direct.h>
#include "../universal/q_shared.h"
#include "../shared/vc8/assertive.h"

static char full[1024];
static void (*errorHandler)( const char *format, va_list args );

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

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime malloc in its original link order. */
extern "C" void *SafeMalloc( int size ) {
    void *ptr = malloc( size );
    if ( !ptr ) {
        Error( "SafeMalloc failed" );
    }
    return ptr;
}

/* Dead-code reconstruction (not original source): unreferenced; places the inline I_strlen copy at the start of cmdlib. */
extern "C" int Cmdlib_Strlen( const char *s ) {
    return I_strlen( s );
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

/*
=============
SafeOpenRead
=============
*/
extern "C" FILE *SafeOpenRead( const char *filename ) {
    FILE *file;
    file = fopen( filename, "rb" );
    if ( !file ) {
        Error( "Error opening %s: %s", filename, strerror( errno ) );
    }
    return file;
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the cmdlib file name and format strings in their original order. */
extern "C" void SafeRead( FILE *file, void *buffer, int count ) {
    assertWithInt( count > 0, count );
    fread( buffer, 1, count, file );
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

/*
=============
ExtractFilePath
=============
*/
extern "C" void ExtractFilePath( const char *path, char *dest ) {
    const char *src;
    src = path + strlen( path ) - 1;
    while ( src != path && *(src - 1) != '\\' && *(src - 1) != '/' ) {
        src--;
    }
    memcpy( dest, path, src - path );
    dest[src - path] = 0;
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

/*
Dead-code reconstruction (not original source).
Path expansion utilities use a persistent working-directory buffer.
*/
extern "C" void Q_vsprintf( char *out, const char *fmt, ... ) {
    va_list args;
    va_start( args, fmt );
    vsprintf( out, fmt, args );
    va_end( args );
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the "%s%s" format string at its original position. */
extern "C" void ExpandPath( char *out, const char *baseDir, const char *relPath ) {
    sprintf( out, "%s%s", baseDir, relPath );
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime mkdir and its CreateDirectoryA import linked. */
extern "C" void Q_mkdir( const char *path ) {
    _mkdir( path );
}

extern "C" size_t __cdecl _heapused( size_t *, size_t * );

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime bsearch and _heapused linked. */
extern "C" void *Cmdlib_FindEntry( const void *key, const void *base, size_t num, size_t size, int (__cdecl *cmp)( const void *, const void * ) ) {
    if ( _heapused( 0, 0 ) == 0 ) {
        return 0;
    }
    return bsearch( key, base, num, size, cmp );
}

extern "C" unsigned long __stdcall timeGetTime( void );

/* Dead-code reconstruction (not original source): unreferenced; keeps the winmm timeGetTime import. */
extern "C" double I_FloatTime( void ) {
    return timeGetTime() * 0.001;
}

extern "C" char *ExpandArg (const char *path);
extern "C" void Q_getwd (char *out);

extern "C" char *ExpandArg (const char *path)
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

extern "C" void Q_getwd (char *out)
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
