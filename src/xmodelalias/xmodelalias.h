/*
===========================================================================
Call of Duty: World at War converter tools.

Model alias converter includes and limits.
===========================================================================
*/

#ifndef XMODELALIAS_H
#define XMODELALIAS_H

#include <windows.h>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

#include "../convert_value.h"
#include "../shared/buildnumber.h"

// The .gdf defines model1 through model50.
#define MAX_XMODELALIAS 50

char *va( const char *format, ... );

#endif
