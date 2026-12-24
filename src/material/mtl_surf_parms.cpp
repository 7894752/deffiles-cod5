/*
===========================================================================
Material surface parameter tables.
===========================================================================
*/

#include "../material_common/parser/assertive.h"
#include <string.h>
#include "../material_common/material_properties.h"
#include "../material_common/exceptions.h"
#include "../convert_value.h"
#include "../material_common/utils.h"
#include "../material_common/info_parm.h"

static const infoParm_t surfaceTypeParms[] =
{
	{ "asphalt", 0, 0x1600000, 0x0, 0x0 },
	{ "bark", 0, 0x100000, 0x0, 0x0 },
	{ "brick", 0, 0x200000, 0x0, 0x0 },
	{ "carpet", 0, 0x300000, 0x0, 0x0 },
	{ "cloth", 0, 0x400000, 0x0, 0x0 },
	{ "concrete", 0, 0x500000, 0x0, 0x0 },
	{ "dirt", 0, 0x600000, 0x0, 0x0 },
	{ "flesh", 0, 0x700000, 0x0, 0x0 },
	{ "foliage", 1, 0x800000, 0x2, 0x0 },
	{ "glass", 1, 0x900000, 0x10, 0x0 },
	{ "grass", 0, 0xA00000, 0x0, 0x0 },
	{ "gravel", 0, 0xB00000, 0x0, 0x0 },
	{ "ice", 0, 0xC00000, 0x0, 0x0 },
	{ "metal", 0, 0xD00000, 0x0, 0x0 },
	{ "mud", 0, 0xE00000, 0x0, 0x0 },
	{ "paper", 0, 0xF00000, 0x0, 0x0 },
	{ "plaster", 0, 0x1000000, 0x0, 0x0 },
	{ "rock", 0, 0x1100000, 0x0, 0x0 },
	{ "sand", 0, 0x1200000, 0x0, 0x0 },
	{ "snow", 0, 0x1300000, 0x0, 0x0 },
	{ "water", 1, 0x1400000, 0x20, 0x0 },
	{ "wood", 0, 0x1500000, 0x0, 0x0 },
	{ "ceramic", 0, 0x1700000, 0x0, 0x0 },
	{ "plastic", 0, 0x1800000, 0x0, 0x0 },
	{ "rubber", 0, 0x1900000, 0x0, 0x0 },
	{ "cushion", 0, 0x1A00000, 0x0, 0x0 },
	{ "fruit", 0, 0x1B00000, 0x0, 0x0 },
	{ "paintedmetal", 0, 0x1C00000, 0x0, 0x0 },
	{ "tallgrass", 0, 0x1E00000, 0x0, 0x0 },
};

static const infoParm_t infoParms[] =
{
	{ "missileClip", 1, 0x0, 0x80, 0x0 },
	{ "bulletClip", 1, 0x0, 0x2000, 0x0 },
	{ "playerClip", 1, 0x0, 0x10000, 0x0 },
	{ "aiClip", 1, 0x0, 0x20000, 0x0 },
	{ "vehicleClip", 1, 0x0, 0x200, 0x0 },
	{ "itemClip", 1, 0x0, 0x400, 0x0 },
	{ "canShootClip", 0, 0x0, 0x40, 0x0 },
	{ "aiSightClip", 1, 0x0, 0x1000, 0x0 },
	{ "noFallDamage", 0, 0x1, 0x0, 0x0 },
	{ "noSteps", 0, 0x2000, 0x0, 0x0 },
	{ "noImpact", 0, 0x10, 0x0, 0x0 },
	{ "hdrPortal", 0, 0x40, 0x0, 0x0 },
	{ "noMarks", 0, 0x20, 0x0, 0x0 },
	{ "noPenetrate", 0, 0x100, 0x0, 0x0 },
	{ "noDrop", 1, 0x0, 0x80000000, 0x0 },
	{ "slick", 0, 0x2, 0x0, 0x0 },
	{ "ladder", 0, 0x8, 0x0, 0x0 },
	{ "mantleOn", 0, 0x2000000, 0x1000000, 0x0 },
	{ "mantleOver", 0, 0x4000000, 0x1000000, 0x0 },
	{ "mount", 0, 0x8000000, 0x1000000, 0x0 },
	{ "noLightmap", 0, 0x0, 0x0, 0x0 },
	{ "noDynamicLight", 0, 0x20000, 0x0, 0x0 },
	{ "noCastShadow", 0, 0x40000, 0x0, 0x0 },
	{ "onlyCastShadow", 0, 0x80000, 0x0, 0x0 },
	{ "noDraw", 0, 0x80, 0x0, 0x0 },
	{ "drawToggle", 0, 0x0, 0x0, 0x2 },
	{ "portal", 1, 0x80000000, 0x0, 0x0 },
	{ "lightPortal", 0, 0x0, 0x0, 0x2000 },
	{ "origin", 1, 0x0, 0x0, 0x4 },
	{ "sky", 1, 0x4, 0x800, 0x0 },
	{ "radialNormals", 0, 0x0, 0x0, 0x8 },
	{ "physicsGeom", 0, 0x0, 0x0, 0x400 },
	{ "nonColliding", 1, 0x0, 0x4, 0x0 },
	{ "nonSolid", 1, 0x4000, 0x0, 0x0 },
	{ "transparent", 0, 0x0, 0x20000000, 0x0 },
	{ "detail", 0, 0x0, 0x8000000, 0x0 },
	{ "structural", 0, 0x0, 0x10000000, 0x0 },
};

/*
=============
Material_ApplyInfoParm
=============
*/
static void Material_ApplyInfoParm( MaterialProperties *material, const infoParm_t *parm )
{
	material->toolFlags |= parm->toolFlags;
	material->surfaceFlags |= parm->surfaceFlags;
	material->contents |= parm->contents;
	if ( parm->clearSolid )
		material->contents &= ~1;
}

/*
=============
Material_SetSurfaceType
=============
*/
static void Material_SetSurfaceType( MaterialProperties *material, ConvertValue *cv )
{
	ConvertValue *value;
	const char *surfaceTypeName;
	int parmIndex;

	material->surfaceFlags = 0;
	material->contents = 1;
	material->toolFlags = 0;
	value = cv->GetValue( "surfaceType" );
	if ( !value )
		return;
	surfaceTypeName = value->GetString();
	sanityCheck( surfaceTypeName );
	if ( !strcmp( surfaceTypeName, "<error>" ) )
		throw Exception( va( "\"%s\\%s\" doesn't have surfacetype set in Asset Manager", cv->GetSourceDirectory(), cv->GetName() ) );
	if ( strcmp( surfaceTypeName, "<none>" ) )
	{
		for ( parmIndex = 0; parmIndex < ARRAY_COUNT( surfaceTypeParms ); parmIndex++ )
		{
			if ( !strcmp( surfaceTypeName, surfaceTypeParms[parmIndex].name ) )
			{
				Material_ApplyInfoParm( material, &surfaceTypeParms[parmIndex] );
				return;
			}
		}

		sanityCheckFail( va( "surfaceTypeName '%s' not in surfaceTypeParms array", surfaceTypeName ) );
	}
}

/*
=============
Material_SetMaterialType
=============
*/
void Material_SetMaterialType( MaterialProperties *material, ConvertValue *cv )
{
	ConvertValue *value;
	const char *materialTypeName;

	material->isFoliage = 0;
	value = cv->GetValue( "materialType" );
	materialTypeName = value->GetString();
	sanityCheck( materialTypeName );
	if ( !strcmp( materialTypeName, "dynamic foliage" ) )
		material->isFoliage = 1;
	if ( !strcmp( materialTypeName, "tree canopy" ) )
		material->isFoliage = 1;
}

/*
=============
Material_SetInfoParms
=============
*/
void Material_SetInfoParms( MaterialProperties *material, ConvertValue *cv )
{
	ConvertValue *value;
	int parmIndex;

	Material_SetSurfaceType( material, cv );
	for ( parmIndex = 0; parmIndex < ARRAY_COUNT( infoParms ); parmIndex++ )
	{
		value = cv->GetValue( infoParms[parmIndex].name );
		if ( value && value->GetInteger() )
			Material_ApplyInfoParm( material, &infoParms[parmIndex] );
	}
	Material_SetMaterialType( material, cv );
}

/*
=============
Material_IsValidSurfaceParm
=============
*/
bool Material_IsValidSurfaceParm( const char *name )
{
	int parmIndex;

	for ( parmIndex = 0; parmIndex < ARRAY_COUNT( surfaceTypeParms ); parmIndex++ )
	{
		if ( !strcmp( name, surfaceTypeParms[parmIndex].name ) )
			return true;
	}
	for ( parmIndex = 0; parmIndex < ARRAY_COUNT( infoParms ); parmIndex++ )
	{
		if ( !strcmp( name, infoParms[parmIndex].name ) )
			return true;
	}
	return false;
}


