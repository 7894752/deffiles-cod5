/*
===========================================================================
Call of Duty: World at War converter tools.
===========================================================================
*/
#ifndef COM_MATH_H
#define COM_MATH_H

#include "q_shared.h"
#include "com_vector.h"

float Vec2Normalize( float v[2] );
void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );

/*
=============
FloatAsInt
=============
*/
inline int FloatAsInt( const float *f )
{
	return *(const int *)f;
}

/*
=============
IntAsFloat
=============
*/
inline float IntAsFloat( int i )
{
	return *(float *)&i;
}

#endif
