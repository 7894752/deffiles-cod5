/*
===========================================================================
Call of Duty: World at War converter tools.
Assertion support, release build.

Dead-code reconstruction (not original source). The converter DLLs are
built with the assertion handler compiled out (assertive.h): what remains
is its state, the desktop restore, a stack trace stub and the out-of-memory
report. No converter calls them and the linker discards the code, but this
module links first, so its Windows and CRT references (FixWindowsDesktop,
the cookie check, exit) decide the import and library member order, and
its state is the start of .bss.
xanim and xmodel use this copy of src/shared/vc8/assertive.cpp without
RestoreWindow: with it the linker folds identical functions differently.
===========================================================================
*/

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "../shared/vc8/assertive.h"
#include "../shared/vc8/q_shared.h"

int alwaysfails = 0;
static bool shouldQuitOnError = false;
int isHandlingAssert = 0;
int marker_assertive;

void FixWindowsDesktop()
{
	HWND hwndDesktop;
	HDC hdc;
	WORD ramp[3][256];
	WORD i;

	ChangeDisplaySettingsA( NULL, 0 );
	hwndDesktop = GetDesktopWindow();
	hdc = GetDC( hwndDesktop );
	for ( i = 0; i < 256; i++ )
	{
		ramp[0][i] = 257 * i;
		ramp[1][i] = 257 * i;
		ramp[2][i] = 257 * i;
	}
	SetDeviceGammaRamp( hdc, ramp );
	ReleaseDC( hwndDesktop, hdc );
}

/*
=============
DoStackTrace

Stack traces are only collected by debug builds.
=============
*/
int DoStackTrace( char *msg, int skipCount, int type )
{
	return 0;
}

void OutOfMemory( const char *file, int line )
{
	Com_Printf( CON_CHANNEL_SYSTEM, "Out of memory: filename '%s', line %d\n", file, line );
	exit( -1 );
}
