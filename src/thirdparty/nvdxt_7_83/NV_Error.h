/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of the SDK's NV_Error.h debug output helpers (the header is referenced by NV_Common.h but not in
 * any public copy we have).  FMsg is a static function with its own static buffer in every object that includes this
 * header (the 7.83 objects and light/material carry one copy per object: ?FMsg@@YAXPBDZZ storage class static, local
 * ?buffer@?1??FMsg@@...); the release FDebug is an empty function.  ASSERT_MSG reports through FMsg (the 7.83
 * ConvolutionKernel::GetKernelExtents messages); NV_Common.h keeps it when it is defined first.
 */

#ifndef	__NV_ERROR_H
#define	__NV_ERROR_H

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <assert.h>


static void FDebug( char * szFormat, ... )
{
}


static void FMsg( const char * szFormat, ... )
{
	static char buffer[2048];

	va_list args;
	va_start( args, szFormat );

	_vsnprintf( buffer, 2048, szFormat, args );

	va_end( args );

	buffer[2048-1] = '\0';

	OutputDebugString( buffer );
}


#ifndef ASSERT_MSG
#define ASSERT_MSG( var, msg )	\
{									\
	if( !(var) )					\
	{								\
		FMsg( msg );				\
	}								\
	assert(var);					\
}
#endif


#endif
