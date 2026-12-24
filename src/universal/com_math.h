/*
===========================================================================
Call of Duty: World at War converter tools.

Vector, matrix and quaternion operations.
===========================================================================
*/

#ifndef COM_MATH_H
#define COM_MATH_H

inline float I_sqrt( float x ) { return sqrt( x ); }
inline float I_fsel( float test, float a, float b ) { return test >= 0 ? a : b; }
inline float I_fmin( float a, float b ) { return I_fsel( b - a, a, b ); }
inline float I_fmax( float a, float b ) { return I_fsel( a - b, a, b ); }

__declspec(selectany) extern const float vec2_origin[2] = { 0.0f, 0.0f };
__declspec(selectany) extern const float vec3_origin[3] = { 0.0f, 0.0f, 0.0f };
__declspec(selectany) extern const float vec4_origin[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

float Vec3Distance( const float v1[3], const float v2[3] );
float Vec3Normalize( float v[3] );
float Vec2Normalize( float v[2] );
int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount );
inline void MatrixTransformVector( const float in1[3], const float in2[3][3], float out[3] ) {
    assert( in1 != out );
    out[0] = in1[0] * in2[0][0] + in1[1] * in2[1][0] + in1[2] * in2[2][0];
    out[1] = in1[0] * in2[0][1] + in1[1] * in2[1][1] + in1[2] * in2[2][1];
    out[2] = in1[0] * in2[0][2] + in1[1] * in2[1][2] + in1[2] * in2[2][2];
}
void AddPointToBounds( const float v[3], float mins[3], float maxs[3] );
void ClearBounds( float mins[3], float maxs[3] );
void Vec3Cross( const float v1[3], const float v2[3], float cross[3] );
int PlaneFromPoints( float plane[4], const float a[3], const float b[3], const float c[3] );

void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] );
void MatrixTranspose( const float in[3][3], float out[3][3] );

extern const float identityMatrix44[4][4];

const float Vec4Normalize( float v[4] );
void PerpendicularVector( const float src[3], float dst[3] );
void MatrixTransformVector43( const float in1[3], const float in2[4][3], float out[3] );
void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] );
inline void QuatMultiply( const float *in1, const float *in2, float *out ) {
    assert( in1 != out );
    assert( in2 != out );
	out[0] = in1[0] * in2[3] + in1[3] * in2[0] + in1[2] * in2[1] - in1[1] * in2[2];
	out[1] = in1[1] * in2[3] - in1[2] * in2[0] + in1[3] * in2[1] + in1[0] * in2[2];
	out[2] = in1[2] * in2[3] + in1[1] * in2[0] - in1[0] * in2[1] + in1[3] * in2[2];
	out[3] = in1[3] * in2[3] - in1[0] * in2[0] - in1[1] * in2[1] - in1[2] * in2[2];
}
float QuatEigenTrace( float q[4] );
float AngleEigenTrace( float degrees );
float QuatRatioEigenTrace( float a[4], float b[4] );
void AxisToQuat( const float axis[3][3], float out[4] );


void AngleVectors( const float angles[3], float forward[3], float right[3], float up[3] );

void AnglesToAxis( const float angles[3], float axis[3][3] );
void AnglesToQuat( const float angles[3], float quat[4] );

#endif
