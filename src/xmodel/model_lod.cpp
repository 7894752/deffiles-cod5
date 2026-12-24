/*
===========================================================================
Call of Duty: World at War converter tools.

LOD classification and collision preset helpers shared by the converter family.
Dead-code reconstruction (not original source): the linker discards these
functions; the unit keeps the object the original link layout reflects,
including which of two identical functions the linker keeps.
===========================================================================
*/
#include <string.h>

const char *ModelLod_PresetName( int presetIndex ) {
	if ( presetIndex == 0 ) return "default";
	if ( presetIndex == 1 ) return "low";
	if ( presetIndex == 2 ) return "medium";
	if ( presetIndex == 3 ) return "high";
	if ( presetIndex == 4 ) return "lowest";
	return "none";
}

void ModelLod_ResetState( void ) {
}
