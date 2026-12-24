/*
===========================================================================
Call of Duty: World at War converter tools.

Inline vector arithmetic.
===========================================================================
*/

#ifndef COM_VECTOR_H
#define COM_VECTOR_H

#include <math.h>

typedef float vec_t;
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];

/*
=============
Vec2Copy
=============
*/
inline void Vec2Copy( const vec_t from[2], vec_t to[2] ) {
	to[0] = from[0];
	to[1] = from[1];
}

/*
=============
Vec2Set
=============
*/
inline void Vec2Set( vec_t v[2], float x, float y ) {
	v[0] = x;
	v[1] = y;
}

/*
=============
Vec2Clear
=============
*/
inline void Vec2Clear( vec_t v[2] ) {
	v[0] = 0;
	v[1] = 0;
}

/*
=============
Vec2Dot
=============
*/
inline vec_t Vec2Dot( const vec_t a[2], const vec_t b[2] ) {
	return a[0] * b[0] + a[1] * b[1];
}

/*
=============
Vec2LengthSq
=============
*/
inline vec_t Vec2LengthSq( const vec_t v[2] ) {
	return v[0] * v[0] + v[1] * v[1];
}

/*
=============
Vec3Clear
=============
*/
inline void Vec3Clear( vec3_t v ) {
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
}

/*
=============
Vec3Set
=============
*/
inline void Vec3Set( vec3_t v, float x, float y, float z ) {
	v[0] = x;
	v[1] = y;
	v[2] = z;
}

/*
=============
Vec3Copy
=============
*/
inline void Vec3Copy( const vec3_t from, vec3_t to ) {
	to[0] = from[0];
	to[1] = from[1];
	to[2] = from[2];
}

/*
=============
Vec3Negate
=============
*/
inline void Vec3Negate( const vec3_t from, vec3_t to ) {
	to[0] = -from[0];
	to[1] = -from[1];
	to[2] = -from[2];
}

/*
=============
Vec3Add
=============
*/
inline void Vec3Add( const vec3_t a, const vec3_t b, vec3_t sum ) {
	sum[0] = a[0] + b[0];
	sum[1] = a[1] + b[1];
	sum[2] = a[2] + b[2];
}

/*
=============
Vec3Sub
=============
*/
inline void Vec3Sub( const vec3_t a, const vec3_t b, vec3_t diff ) {
	diff[0] = a[0] - b[0];
	diff[1] = a[1] - b[1];
	diff[2] = a[2] - b[2];
}

/*
=============
Vec3Avg
=============
*/
inline void Vec3Avg( const vec3_t a, const vec3_t b, vec3_t sum ) {
	sum[0] = ( a[0] + b[0] ) * 0.5f;
	sum[1] = ( a[1] + b[1] ) * 0.5f;
	sum[2] = ( a[2] + b[2] ) * 0.5f;
}

/*
=============
Vec3Mul
=============
*/
inline void Vec3Mul( const vec3_t a, const vec3_t b, vec3_t product ) {
	product[0] = a[0] * b[0];
	product[1] = a[1] * b[1];
	product[2] = a[2] * b[2];
}

/*
=============
Vec3Scale
=============
*/
inline void Vec3Scale( const vec3_t v, float scale, vec3_t result ) {
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
	result[2] = v[2] * scale;
}

/*
=============
Vec3Mad
=============
*/
inline void Vec3Mad( const vec3_t start, float scale, const vec3_t dir, vec3_t result ) {
	result[0] = start[0] + scale * dir[0];
	result[1] = start[1] + scale * dir[1];
	result[2] = start[2] + scale * dir[2];
}

/*
=============
Vec3Lerp
=============
*/
inline void Vec3Lerp( const vec3_t start, const vec3_t end, float fraction, vec3_t endpos ) {
	endpos[0] = start[0] + ( end[0] - start[0] ) * fraction;
	endpos[1] = start[1] + ( end[1] - start[1] ) * fraction;
	endpos[2] = start[2] + ( end[2] - start[2] ) * fraction;
}

/*
=============
Vec3Dot
=============
*/
inline vec_t Vec3Dot( const vec3_t a, const vec3_t b ) {
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/*
=============
Vec3Compare
=============
*/
inline bool Vec3Compare( const vec3_t v1, const vec3_t v2 ) {
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2];
}

// Compare all three coordinates with an absolute tolerance of 0.001.

/*
=============
Vec3CompareEpsilon
=============
*/
inline const int Vec3CompareEpsilon( const vec3_t v0, const vec3_t v1 ) {
	return VecNCompareCustomEpsilon( v0, v1, 0.001f, 3 );
}

/*
=============
Vec3LengthSq
=============
*/
inline vec_t Vec3LengthSq( const vec3_t v ) {
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}

/*
=============
Vec3Length
=============
*/
inline vec_t Vec3Length( const vec3_t v ) {
	return (vec_t)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] );
}

/*
=============
Vec4Set
=============
*/
inline void Vec4Set( vec4_t v, float x, float y, float z, float w ) {
	v[0] = x;
	v[1] = y;
	v[2] = z;
	v[3] = w;
}

/*
=============
Vec4Copy
=============
*/
inline void Vec4Copy( const vec4_t from, vec4_t to ) {
	to[0] = from[0];
	to[1] = from[1];
	to[2] = from[2];
	to[3] = from[3];
}

/*
=============
Vec4Clear
=============
*/
inline void Vec4Clear( vec4_t v ) {
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
	v[3] = 0;
}

/*
=============
Vec4Scale
=============
*/
inline void Vec4Scale( const vec4_t v, float scale, vec4_t result ) {
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
	result[2] = v[2] * scale;
	result[3] = v[3] * scale;
}

/*
=============
Vec4Dot
=============
*/
inline vec_t Vec4Dot( const vec4_t a, const vec4_t b ) {
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

/*
=============
Vec4LengthSq
=============
*/
inline vec_t Vec4LengthSq( const vec4_t v ) {
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
}

/*
=============
Vec4Compare
=============
*/
inline bool Vec4Compare( const vec4_t a, const vec4_t b ) {
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

#if defined( XMODEL_EXPORTS )
#define VectorCompare(a,b) Vec3Compare(a,b)

inline float Vec3Distance( const float *p1, const float *p2 ) {
	vec3_t delta;

	Vec3Sub( p2, p1, delta );
	return Vec3Length( delta );
}
#endif

/*
=============
Vec3DistanceSq
=============
*/
inline vec_t Vec3DistanceSq( const vec3_t p1, const vec3_t p2 ) {
	vec3_t delta;

	Vec3Sub( p2, p1, delta );
	return Vec3LengthSq( delta );
}

/* Shared inline vector primitive; its assertions name universal/com_vector.h. */
inline void Vec3Cross( const vec3_t v0, const vec3_t v1, vec3_t cross ) {
    assert( v0 != cross );
    assert( v1 != cross );
    cross[0] = v0[1] * v1[2] - v0[2] * v1[1];
    cross[1] = v0[2] * v1[0] - v0[0] * v1[2];
    cross[2] = v0[0] * v1[1] - v0[1] * v1[0];
}

inline float Vec3Normalize( vec3_t v ) {
    float length = I_sqrt( Vec3LengthSq( v ) );
    float ilength = 1.0f / I_fsel( -length, 1.0f, length );
    Vec3Scale( v, ilength, v );
    return length;
}

#endif
