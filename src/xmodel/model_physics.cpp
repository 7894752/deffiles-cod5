/*
===========================================================================
Call of Duty: World at War converter tools.

Physics preset and collision body metadata helpers shared by the converter
family.
Dead-code reconstruction (not original source): the linker discards these
functions; the unit keeps the object the original link layout reflects.
===========================================================================
*/
#include <string.h>

int ModelPhysics_PresetFromName( const char *name ) {
	if ( !_stricmp( name, "default" ) ) return 0;
	if ( !_stricmp( name, "metal_light" ) ) return 1;
	return -1;
}

const char *ModelPhysics_CategoryName( int presetIndex ) {
	if ( presetIndex == 1 ) return "metal_light";
	return "default";
}
