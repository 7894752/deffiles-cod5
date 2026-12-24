/*
===========================================================================
Call of Duty: World at War converter tools.

Build identification shared by the converter and its plugins.
===========================================================================
*/

#include <stdio.h>
#include "buildnumber.h"

#define BUILD_VERSION_MAJOR		"1"
#define BUILD_VERSION_MINOR		"0"
#define BUILD_NUMBER			7
#define BUILD_MACHINE			"MKIMBERLING"
#define BUILD_TIME				"Wed Sep 05 11:19:48 2007"
#define BUILD_DISPLAY_NAME		"Call of Duty 5"
#define BUILD_NAME				"CoD5"

char buf[128];

/*
=============
getBuildNumber
=============
*/
const char *getBuildNumber( void ) {
	sprintf( buf, "%d %s %s", BUILD_NUMBER, BUILD_MACHINE, BUILD_TIME );
	return buf;
}

/*
=============
getBuildNumberAsInt
=============
*/
int getBuildNumberAsInt( void ) {
	return BUILD_NUMBER;
}

/*
=============
getBuildMachine
=============
*/
const char *getBuildMachine( void ) {
	return BUILD_MACHINE;
}

/*
=============
getBuildDisplayName
=============
*/
const char *getBuildDisplayName( void ) {
	return BUILD_DISPLAY_NAME;
}

/*
=============
getBuildName
=============
*/
const char *getBuildName( void ) {
	return BUILD_NAME;
}

/*
=============
getBuildVersion
=============
*/
const char *getBuildVersion( void ) {
	sprintf( buf, "%s.%s.%d %s %s", BUILD_VERSION_MAJOR, BUILD_VERSION_MINOR, BUILD_NUMBER, BUILD_MACHINE, BUILD_TIME );
	return buf;
}
