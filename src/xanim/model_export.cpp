/*
===========================================================================
Call of Duty: World at War converter tools.

Model export token validation and diagnostic helpers shared by the converter
family.
Dead-code reconstruction (not original source): the linker discards these
functions; the unit keeps the object the original link layout reflects.
===========================================================================
*/
#include <string.h>

extern "C" void Error( const char *format, ... );

int ModelExport_ClassifyKeyword( const char *token ) {
	if ( !_stricmp( token, "EXPORT_VERSION" ) ) return 1;
	if ( !_stricmp( token, "NUMVERTS" ) ) return 2;
	if ( !_stricmp( token, "VERT" ) ) return 3;
	if ( !_stricmp( token, "OFFSET" ) ) return 4;
	if ( !_stricmp( token, "BONES" ) ) return 5;
	if ( !_stricmp( token, "BONE" ) ) return 6;
	if ( !_stricmp( token, "NUMFACES" ) ) return 7;
	if ( !_stricmp( token, "TRI" ) ) return 8;
	if ( !_stricmp( token, "NORMAL" ) ) return 9;
	if ( !_stricmp( token, "COLOR" ) ) return 10;
	if ( !_stricmp( token, "UV" ) ) return 11;
	if ( !_stricmp( token, "NUMOBJECTS" ) ) return 12;
	if ( !_stricmp( token, "OBJECT" ) ) return 13;
	if ( !_stricmp( token, "NUMMATERIALS" ) ) return 14;
	if ( !_stricmp( token, "MATERIAL" ) ) return 15;
	if ( !_stricmp( token, "COLORMAP" ) ) return 16;
	if ( !_stricmp( token, "NORMALMAP" ) ) return 17;
	if ( !_stricmp( token, "SPECULARMAP" ) ) return 18;
	if ( !_stricmp( token, "COSINEPOWERMAP" ) ) return 19;
	if ( !_stricmp( token, "TRANSPARENCY" ) ) return 20;
	if ( !_stricmp( token, "AMBIENTCOLOR" ) ) return 21;
	if ( !_stricmp( token, "INCANDESCENCE" ) ) return 22;
	if ( !_stricmp( token, "COEFFS" ) ) return 23;
	if ( !_stricmp( token, "GLOW" ) ) return 24;
	if ( !_stricmp( token, "REFRACTIVE" ) ) return 25;
	if ( !_stricmp( token, "SPECULARCOLOR" ) ) return 26;
	if ( !_stricmp( token, "REFLECTIVECOLOR" ) ) return 27;
	if ( !_stricmp( token, "REFLECTIVE" ) ) return 28;
	if ( !_stricmp( token, "BLINN" ) ) return 29;
	if ( !_stricmp( token, "PHONG" ) ) return 30;
	if ( !_stricmp( token, "LAMBERT" ) ) return 31;
	if ( !_stricmp( token, "NUMBONES" ) ) return 32;
	if ( !_stricmp( token, "SCALE" ) ) return 33;
	if ( !_stricmp( token, "X" ) ) return 34;
	if ( !_stricmp( token, "Y" ) ) return 35;
	if ( !_stricmp( token, "Z" ) ) return 36;
	if ( !_stricmp( token, "FRAMERATE" ) ) return 37;
	if ( !_stricmp( token, "NUMFRAMES" ) ) return 38;
	if ( !_stricmp( token, "FRAME" ) ) return 39;
	if ( !_stricmp( token, "NUMPARTS" ) ) return 40;
	if ( !_stricmp( token, "PART" ) ) return 41;
	if ( !_stricmp( token, "NOTETRACKS" ) ) return 42;
	if ( !_stricmp( token, "NUMTRACKS" ) ) return 43;
	if ( !_stricmp( token, "NOTETRACK" ) ) return 44;
	if ( !_stricmp( token, "NUMKEYS" ) ) return 45;
	if ( !_stricmp( token, "MODEL" ) ) return 46;
	if ( !_stricmp( token, "ANIMATION" ) ) return 47;
	if ( !_stricmp( token, "VERSION" ) ) return 48;
	return 0;
}

void ModelExport_ReportValidation( int code, const char *name, int value ) {
	if ( code == 1 ) Error( "Invalid export version %d for model '%s'", value, name );
	if ( code == 2 ) Error( "Bone count %d exceeds maximum for '%s'", value, name );
	if ( code == 3 ) Error( "Vertex count %d exceeds surface limit in '%s'", value, name );
	if ( code == 4 ) Error( "Triangle count %d exceeds surface limit in '%s'", value, name );
	if ( code == 5 ) Error( "Material index %d out of range in '%s'", value, name );
	if ( code == 6 ) Error( "Object index %d out of range in '%s'", value, name );
	if ( code == 7 ) Error( "Negative bone parent %d in '%s'", value, name );
	if ( code == 8 ) Error( "Missing root bone in hierarchy for '%s'", name );
	if ( code == 9 ) Error( "Cyclic bone parent reference at index %d in '%s'", value, name );
	if ( code == 10 ) Error( "Degenerate triangle encountered in surface '%s'", name );
	if ( code == 11 ) Error( "Zero-length vertex normal in surface '%s'", name );
	if ( code == 12 ) Error( "Invalid texture coordinate channel %d in '%s'", value, name );
	if ( code == 13 ) Error( "Vertex blend weight count %d exceeds limit in '%s'", value, name );
	if ( code == 14 ) Error( "Unnormalized skin blend weights on vertex %d in '%s'", value, name );
	if ( code == 15 ) Error( "Missing base pose matrix for bone %d in '%s'", value, name );
	if ( code == 16 ) Error( "Duplicate surface name '%s' in LOD %d", name, value );
	if ( code == 17 ) Error( "Empty collision mesh in '%s'", name );
	if ( code == 18 ) Error( "Collision brush count %d exceeds limit in '%s'", value, name );
	if ( code == 19 ) Error( "Rigid bone assignment mismatch on '%s' (%d)", name, value );
	if ( code == 20 ) Error( "Invalid LOD distance %d for '%s'", value, name );
	if ( code == 21 ) Error( "Skin override file '%s' missing material entry %d", name, value );
}
