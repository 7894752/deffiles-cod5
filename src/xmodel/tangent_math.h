/* Vector dot product and vertex limit for surface tangent generation. */

#ifndef CONVERTER_TANGENT_MATH_H
#define CONVERTER_TANGENT_MATH_H

#define DotProduct( a, b )	( (a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2] )

#define MAX_TANGENT_SPACE_VERTS 0x10000

#endif
