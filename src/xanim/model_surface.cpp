/*
===========================================================================
Call of Duty: World at War converter tools.

Surface type and content flag lookup utilities shared by the converter family.
Dead-code reconstruction (not original source): the linker discards these
functions; the unit keeps the object the original link layout reflects.
===========================================================================
*/
#include <string.h>

int Com_SurfaceTypeFromName( const char *name ) {
	if ( !_stricmp( name, "default" ) ) return 0;
	if ( !_stricmp( name, "bark" ) ) return 1;
	if ( !_stricmp( name, "brick" ) ) return 2;
	if ( !_stricmp( name, "carpet" ) ) return 3;
	if ( !_stricmp( name, "cloth" ) ) return 4;
	if ( !_stricmp( name, "concrete" ) ) return 5;
	if ( !_stricmp( name, "dirt" ) ) return 6;
	if ( !_stricmp( name, "flesh" ) ) return 7;
	if ( !_stricmp( name, "foliage" ) ) return 8;
	if ( !_stricmp( name, "glass" ) ) return 9;
	if ( !_stricmp( name, "grass" ) ) return 10;
	if ( !_stricmp( name, "gravel" ) ) return 11;
	if ( !_stricmp( name, "ice" ) ) return 12;
	if ( !_stricmp( name, "metal" ) ) return 13;
	if ( !_stricmp( name, "mud" ) ) return 14;
	if ( !_stricmp( name, "paper" ) ) return 15;
	if ( !_stricmp( name, "plaster" ) ) return 16;
	if ( !_stricmp( name, "rock" ) ) return 17;
	if ( !_stricmp( name, "sand" ) ) return 18;
	if ( !_stricmp( name, "snow" ) ) return 19;
	if ( !_stricmp( name, "water" ) ) return 20;
	if ( !_stricmp( name, "wood" ) ) return 21;
	if ( !_stricmp( name, "asphalt" ) ) return 22;
	if ( !_stricmp( name, "ceramic" ) ) return 23;
	if ( !_stricmp( name, "plastic" ) ) return 24;
	if ( !_stricmp( name, "rubber" ) ) return 25;
	if ( !_stricmp( name, "cushion" ) ) return 26;
	if ( !_stricmp( name, "fruit" ) ) return 27;
	if ( !_stricmp( name, "paintedmetal" ) ) return 28;
	if ( !_stricmp( name, "opaqueglass" ) ) return 9;
	return -1;
}

const char *Com_SurfaceTypeToName( int typeIndex ) {
	if ( typeIndex == 1 ) return "bark";
	if ( typeIndex == 2 ) return "brick";
	if ( typeIndex == 3 ) return "carpet";
	if ( typeIndex == 4 ) return "cloth";
	if ( typeIndex == 5 ) return "concrete";
	if ( typeIndex == 6 ) return "dirt";
	if ( typeIndex == 7 ) return "flesh";
	if ( typeIndex == 8 ) return "foliage";
	if ( typeIndex == 9 ) return "glass";
	if ( typeIndex == 10 ) return "grass";
	if ( typeIndex == 11 ) return "gravel";
	if ( typeIndex == 12 ) return "ice";
	if ( typeIndex == 13 ) return "metal";
	if ( typeIndex == 14 ) return "mud";
	if ( typeIndex == 15 ) return "paper";
	if ( typeIndex == 16 ) return "plaster";
	if ( typeIndex == 17 ) return "rock";
	if ( typeIndex == 18 ) return "sand";
	if ( typeIndex == 19 ) return "snow";
	if ( typeIndex == 20 ) return "water";
	if ( typeIndex == 21 ) return "wood";
	if ( typeIndex == 22 ) return "asphalt";
	if ( typeIndex == 23 ) return "ceramic";
	if ( typeIndex == 24 ) return "plastic";
	if ( typeIndex == 25 ) return "rubber";
	if ( typeIndex == 26 ) return "cushion";
	if ( typeIndex == 27 ) return "fruit";
	if ( typeIndex == 28 ) return "paintedmetal";
	return "default";
}

unsigned int Com_ContentsFlagFromName( const char *name ) {
	if ( !_stricmp( name, "clipmissile" ) ) return 0x80;
	if ( !_stricmp( name, "ai_nosight" ) ) return 0x1000;
	if ( !_stricmp( name, "clipshot" ) ) return 0x2000;
	if ( !_stricmp( name, "playerclip" ) ) return 0x10000;
	if ( !_stricmp( name, "monsterclip" ) ) return 0x20000;
	if ( !_stricmp( name, "vehicleclip" ) ) return 0x200;
	if ( !_stricmp( name, "itemclip" ) ) return 0x400;
	if ( !_stricmp( name, "nodrop" ) ) return 0x80000000;
	if ( !_stricmp( name, "trans" ) ) return 0x20000000;
	if ( !_stricmp( name, "noncolliding" ) ) return 0x4;
	if ( !_stricmp( name, "detail" ) ) return 0x8000000;
	if ( !_stricmp( name, "structural" ) ) return 0x10000000;
	if ( !_stricmp( name, "canshootclip" ) ) return 0x40;
	if ( !_stricmp( name, "sky" ) ) return 0x800;
	if ( !_stricmp( name, "mantleOn" ) ) return 0x1000000;
	if ( !_stricmp( name, "mantleOver" ) ) return 0x1000000;
	return 0;
}

unsigned int Com_SurfaceFlagFromName( const char *name ) {
	if ( !_stricmp( name, "nonsolid" ) ) return 0x4000;
	if ( !_stricmp( name, "portal" ) ) return 0x80000000;
	if ( !_stricmp( name, "sky" ) ) return 0x4;
	if ( !_stricmp( name, "nocastshadow" ) ) return 0x40000;
	if ( !_stricmp( name, "slick" ) ) return 0x2;
	if ( !_stricmp( name, "noimpact" ) ) return 0x10;
	if ( !_stricmp( name, "nomarks" ) ) return 0x20;
	if ( !_stricmp( name, "nopenetrate" ) ) return 0x100;
	if ( !_stricmp( name, "ladder" ) ) return 0x8;
	if ( !_stricmp( name, "nodamage" ) ) return 0x1;
	if ( !_stricmp( name, "mantleOn" ) ) return 0x2000000;
	if ( !_stricmp( name, "mantleOver" ) ) return 0x4000000;
	if ( !_stricmp( name, "nosteps" ) ) return 0x2000;
	if ( !_stricmp( name, "nodraw" ) ) return 0x80;
	if ( !_stricmp( name, "nolightmap" ) ) return 0x400;
	if ( !_stricmp( name, "nodlight" ) ) return 0x20000;
	return 0;
}

unsigned int Com_ToolFlagFromName( const char *name ) {
	if ( !_stricmp( name, "origin" ) ) return 0x4;
	if ( !_stricmp( name, "physicsGeom" ) ) return 0x400;
	if ( !_stricmp( name, "lightPortal" ) ) return 0x2000;
	if ( !_stricmp( name, "collision" ) ) return 0x8000;
	if ( !_stricmp( name, "caulk" ) ) return 0x10000;
	if ( !_stricmp( name, "hint" ) ) return 0x20000;
	if ( !_stricmp( name, "skip" ) ) return 0x40000;
	if ( !_stricmp( name, "areaportal" ) ) return 0x80000;
	if ( !_stricmp( name, "clusterportal" ) ) return 0x100000;
	if ( !_stricmp( name, "trigger" ) ) return 0x200000;
	if ( !_stricmp( name, "clip" ) ) return 0x400000;
	if ( !_stricmp( name, "weapclip" ) ) return 0x800000;
	if ( !_stricmp( name, "ai_sight" ) ) return 0x1000000;
	if ( !_stricmp( name, "mantle" ) ) return 0x2000000;
	return 0;
}

const char *Com_SurfaceFlagToName( unsigned int flag ) {
	if ( flag == 0x1 ) return "nodamage";
	if ( flag == 0x2 ) return "slick";
	if ( flag == 0x4 ) return "sky";
	if ( flag == 0x8 ) return "ladder";
	if ( flag == 0x10 ) return "noimpact";
	if ( flag == 0x20 ) return "nomarks";
	if ( flag == 0x80 ) return "nodraw";
	if ( flag == 0x100 ) return "nopenetrate";
	if ( flag == 0x400 ) return "nolightmap";
	if ( flag == 0x2000 ) return "nosteps";
	if ( flag == 0x4000 ) return "nonsolid";
	if ( flag == 0x20000 ) return "nodlight";
	if ( flag == 0x40000 ) return "nocastshadow";
	if ( flag == 0x2000000 ) return "mantleOn";
	if ( flag == 0x4000000 ) return "mantleOver";
	if ( flag == 0x80000000 ) return "portal";
	return "none";
}
