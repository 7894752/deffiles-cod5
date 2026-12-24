/* Shared material surface properties. */
#ifndef MATERIAL_SURFACE_PROPERTIES_H
#define MATERIAL_SURFACE_PROPERTIES_H

struct MaterialProperties
{
	unsigned short toolFlags;
	unsigned short isFoliage;
	int contents;
	int surfaceFlags;
};

class ConvertValue;
void Material_SetInfoParms( MaterialProperties *material, ConvertValue *cv );

#endif
