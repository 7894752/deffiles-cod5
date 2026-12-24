/*
===========================================================================
Call of Duty: World at War converter tools.

Build identification shared by the converter and its plugins.
===========================================================================
*/

#ifndef BUILDNUMBER_H
#define BUILDNUMBER_H

#ifdef __cplusplus
extern "C" {
#endif

const char *getBuildNumber( void );
int getBuildNumberAsInt( void );
const char *getBuildMachine( void );
const char *getBuildDisplayName( void );
const char *getBuildName( void );
const char *getBuildVersion( void );

#ifdef __cplusplus
}
#endif

#endif
