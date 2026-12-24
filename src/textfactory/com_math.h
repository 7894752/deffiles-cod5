/*
===========================================================================
Call of Duty: World at War converter tools.

Vector, matrix and quaternion operations.
===========================================================================
*/

#ifndef COM_MATH_H
#define COM_MATH_H

extern "C" {
extern const float vec3_origin[3];
extern const float vec4_origin[4];

float Vec3Distance( const float v1[3], const float v2[3] );
float Vec3DistanceSq( const float v1[3], const float v2[3] );
float Vec3Normalize( float v[3] );
float Vec2Normalize( float v[2] );
int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount );
void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] );
void MatrixTranspose( const float in[3][3], float out[3][3] );
void MatrixTransformVector( const float in1[3], const float in2[3][3], float out[3] );
void AddPointToBounds( const float v[3], float mins[3], float maxs[3] );
void ClearBounds( float mins[3], float maxs[3] );
void Vec3Cross( const float v1[3], const float v2[3], float cross[3] );
int PlaneFromPoints( float plane[4], const float a[3], const float b[3], const float c[3] );
}

extern const float identityMatrix44[4][4];

const float Vec4Normalize( float v[4] );
void PerpendicularVector( const float src[3], float dst[3] );
void MatrixTransformVector43( const float in1[3], const float in2[4][3], float out[3] );
void QuatMultiply( const float *a, const float *b, float *out );
float QuatEigenTrace( float q[4] );
float AngleEigenTrace( float degrees );
float QuatRatioEigenTrace( float a[4], float b[4] );
void AxisToQuat( float axis[3][3], float out[4] );

#endif
