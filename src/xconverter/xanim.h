/*
===========================================================================
Call of Duty: World at War converter tools.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

// Animation export writer and vector utilities.

#ifndef XANIM_H
#define XANIM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <malloc.h>
#include <string>

#include "xanim_model.h"

#define MAX_NOTETRACK 255

#include <windows.h>
#include "../shared/vc8/assertive.h"

#include "../universal/com_math.h"
#include "../universal/q_shared.h"

extern "C" {
FILE *SafeOpenWrite( const char *filename );
void SafeWrite( FILE *f, const void *buffer, int count );
}

struct noteTrack_t {
	char name[NOTETRACK_NAME_LEN];
	int frameIndex;
};

#endif
