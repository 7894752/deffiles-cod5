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


// Surface parameters shared by model and collision material processing.
#include <windows.h>
#include <string.h>
#include <stddef.h>
#include "../universal/assertive.h"
#include "surfaceflags.h"

int marker_surfaceflags;

#define SURF_TYPEINDEX( x ) (((x) >> 20) & 0x1f)
#define SURF_TYPECOUNT 31

infoParm_t infoParms[] = {
    { "bark", 0, 0x100000, 0x0, 0x0 },
    { "brick", 0, 0x200000, 0x0, 0x0 },
    { "carpet", 0, 0x300000, 0x0, 0x0 },
    { "cloth", 0, 0x400000, 0x0, 0x0 },
    { "concrete", 0, 0x500000, 0x0, 0x0 },
    { "dirt", 0, 0x600000, 0x0, 0x0 },
    { "flesh", 0, 0x700000, 0x0, 0x0 },
    { "foliage", 1, 0x800000, 0x2, 0x0 },
    { "glass", 1, 0x900000, 0x10, 0x0 },
    { "grass", 0, 0xa00000, 0x0, 0x0 },
    { "gravel", 0, 0xb00000, 0x0, 0x0 },
    { "ice", 0, 0xc00000, 0x0, 0x0 },
    { "metal", 0, 0xd00000, 0x0, 0x0 },
    { "mud", 0, 0xe00000, 0x0, 0x0 },
    { "paper", 0, 0xf00000, 0x0, 0x0 },
    { "plaster", 0, 0x1000000, 0x0, 0x0 },
    { "rock", 0, 0x1100000, 0x0, 0x0 },
    { "sand", 0, 0x1200000, 0x0, 0x0 },
    { "snow", 0, 0x1300000, 0x0, 0x0 },
    { "water", 1, 0x1400000, 0x20, 0x0 },
    { "wood", 0, 0x1500000, 0x0, 0x0 },
    { "asphalt", 0, 0x1600000, 0x0, 0x0 },
    { "ceramic", 0, 0x1700000, 0x0, 0x0 },
    { "plastic", 0, 0x1800000, 0x0, 0x0 },
    { "rubber", 0, 0x1900000, 0x0, 0x0 },
    { "cushion", 0, 0x1a00000, 0x0, 0x0 },
    { "fruit", 0, 0x1b00000, 0x0, 0x0 },
    { "paintedmetal", 0, 0x1c00000, 0x0, 0x0 },
    { "player", 0, 0x1d00000, 0x0, 0x0 },
    { "tallgrass", 0, 0x1e00000, 0x0, 0x0 },
    { "opaqueglass", 0, 0x900000, 0x0, 0x0 },
    { "clipmissile", 1, 0x0, 0x80, 0x0 },
    { "ai_nosight", 1, 0x0, 0x1000, 0x0 },
    { "clipshot", 1, 0x0, 0x2000, 0x0 },
    { "playerclip", 1, 0x0, 0x10000, 0x0 },
    { "monsterclip", 1, 0x0, 0x20000, 0x0 },
    { "vehicleclip", 1, 0x0, 0x200, 0x0 },
    { "itemclip", 1, 0x0, 0x400, 0x0 },
    { "nodrop", 1, 0x0, 0x80000000, 0x0 },
    { "nonsolid", 1, 0x4000, 0x0, 0x0 },
    { "trans", 0, 0x0, 0x20000000, 0x0 },
    { "noncolliding", 1, 0x0, 0x4, 0x0 },
    { "detail", 0, 0x0, 0x8000000, 0x0 },
    { "structural", 0, 0x0, 0x10000000, 0x0 },
    { "portal", 1, 0x80000000, 0x0, 0x0 },
    { "canshootclip", 0, 0x0, 0x40, 0x0 },
    { "origin", 1, 0x0, 0x0, 0x4 },
    { "sky", 0, 0x4, 0x800, 0x0 },
    { "nocastshadow", 0, 0x40000, 0x0, 0x0 },
    { "onlycastshadow", 0, 0x80000, 0x0, 0x0 },
    { "physicsGeom", 0, 0x0, 0x0, 0x400 },
    { "lightPortal", 0, 0x0, 0x0, 0x2000 },
    { "slick", 0, 0x2, 0x0, 0x0 },
    { "noimpact", 0, 0x10, 0x0, 0x0 },
    { "nomarks", 0, 0x20, 0x0, 0x0 },
    { "nopenetrate", 0, 0x100, 0x0, 0x0 },
    { "ladder", 0, 0x8, 0x0, 0x0 },
    { "nodamage", 0, 0x1, 0x0, 0x0 },
    { "mantleOn", 0, 0x2000000, 0x1000000, 0x0 },
    { "mantleOver", 0, 0x4000000, 0x1000000, 0x0 },
    { "mount", 0, 0x8000000, 0x1000000, 0x0 },
    { "nosteps", 0, 0x2000, 0x0, 0x0 },
    { "nodraw", 0, 0x80, 0x0, 0x0 },
    { "nolightmap", 0, 0x400, 0x0, 0x0 },
    { "nodlight", 0, 0x20000, 0x0, 0x0 },
    { NULL, 0, 0, 0, 0 }
};

int Com_SurfaceTypeFromName( const char *name ) {
	int i;

	if ( !_stricmp( name, "default" ) ) {
		return 0;
	}
	for ( i = 0; i < SURF_TYPECOUNT - 1; i++ ) {
		if ( !_stricmp( name, infoParms[i].name ) ) {
			return SURF_TYPEINDEX( infoParms[i].surfaceFlags );
		}
	}
	return -1;
}

const char *Com_SurfaceTypeToName( int iTypeIndex ) {
	if ( iTypeIndex <= 0 || iTypeIndex >= SURF_TYPECOUNT ) {
		return "default";
	}
	assert( SURF_TYPEINDEX( infoParms[iTypeIndex - 1].surfaceFlags ) == iTypeIndex );
	return infoParms[iTypeIndex - 1].name;
}

