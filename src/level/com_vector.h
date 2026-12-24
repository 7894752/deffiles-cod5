/*
===========================================================================
Call of Duty: World at War converter tools.
===========================================================================
*/
#ifndef COM_VECTOR_H
#define COM_VECTOR_H

/*
=============
Vec2Dot
=============
*/
inline float Vec2Dot( const float a[2], const float b[2] )
{
	return a[0] * b[0] + a[1] * b[1];
}

/*
=============
Vec2Negate
=============
*/
inline void Vec2Negate( const float from[2], float to[2] )
{
	to[0] = -from[0];
	to[1] = -from[1];
}

/*
=============
Vec2Sub
=============
*/
inline void Vec2Sub( const float a[2], const float b[2], float diff[2] )
{
	diff[0] = a[0] - b[0];
	diff[1] = a[1] - b[1];
}

/*
=============
Vec3Sub
=============
*/
inline void Vec3Sub( const float a[3], const float b[3], float diff[3] )
{
    diff[0] = a[0] - b[0];
    diff[1] = a[1] - b[1];
    diff[2] = a[2] - b[2];
}

/*
=============
Vec3Dot
=============
*/
inline float Vec3Dot( const float a[3], const float b[3] )
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

#endif
