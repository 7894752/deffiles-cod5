/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef CONVERTER_TANGENTSPACE_H
#define CONVERTER_TANGENTSPACE_H

#include "tangent_math.h"

// Strided vertex streams: positions, normals and texture coordinates in, tangents and binormals out.
struct TangentSpaceSources {
	float		*xyz, *normal, *st;
	float		*tangent, *binormal;
	int			xyzStride, normalStride, stStride;
	int			tangentStride, binormalStride;
};

void CalculateTangentSpace( const TangentSpaceSources *sources, int vertCount, const unsigned short *indices, int indexCount );


#endif
