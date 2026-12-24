/*
===========================================================================
Call of Duty: World at War converter tools.

Vector, matrix and quaternion operations.
===========================================================================
*/
#include <float.h>
#include <math.h>
#include "../universal/assertive.h"
#include "../universal/q_shared.h"
#include "../universal/com_math.h"
#include "../xconverter/com_vector.h"

#define M_PI 3.14159265358979323846f
#define DEG2RAD(a) ((a) * (M_PI / 180.0f))

/*
=============
Vec2Normalize
=============
*/
float Vec2Normalize( float v[2] ) {
    float length, ilength;
    length = I_sqrt( Vec2LengthSq( v ) );
    ilength = 1.0f / I_fsel( -length, 1.0f, length );
    v[0] *= ilength;
    v[1] *= ilength;
    return length;
}

/*
=============
MatrixMultiply
=============
*/
void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] ) {
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
}

void MatrixVecMultiply( const float mulMat[3][3], const vec3_t mulVec, vec3_t solution )
{
	solution[0] = mulMat[0][0] * mulVec[0] + mulMat[0][1] * mulVec[1] + mulMat[0][2] * mulVec[2];
	solution[1] = mulMat[1][0] * mulVec[0] + mulMat[1][1] * mulVec[1] + mulMat[1][2] * mulVec[2];
	solution[2] = mulMat[2][0] * mulVec[0] + mulMat[2][1] * mulVec[1] + mulMat[2][2] * mulVec[2];
}

/*
=============
MatrixMultiply43
=============
*/
void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] )
{
	assert( in1 != out );
	assert( in2 != out );
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
	out[3][0] = in1[3][0] * in2[0][0] + in1[3][1] * in2[1][0] + in1[3][2] * in2[2][0] + in2[3][0];
	out[3][1] = in1[3][0] * in2[0][1] + in1[3][1] * in2[1][1] + in1[3][2] * in2[2][1] + in2[3][1];
	out[3][2] = in1[3][0] * in2[0][2] + in1[3][1] * in2[1][2] + in1[3][2] * in2[2][2] + in2[3][2];
}

/*
=============
MatrixTranspose
=============
*/
void MatrixTranspose( const float in[3][3], float out[3][3] ) {
	assert( in != out );
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
}

/*
=============
MatrixTransformVector43
=============
*/
void MatrixTransformVector43( const float in1[3], const float in2[4][3], float out[3] ) {
	assert( in1 != out );
	out[0] = in1[0] * in2[0][0] + in1[1] * in2[1][0] + in1[2] * in2[2][0] + in2[3][0];
	out[1] = in1[0] * in2[0][1] + in1[1] * in2[1][1] + in1[2] * in2[2][1] + in2[3][1];
	out[2] = in1[0] * in2[0][2] + in1[1] * in2[1][2] + in1[2] * in2[2][2] + in2[3][2];
}

/*
=============
QuatInverse
=============
*/
void QuatInverse( const vec4_t in, vec4_t out ) {
	out[0] = -in[0];
	out[1] = -in[1];
	out[2] = -in[2];
	out[3] = in[3];
}

void QuatSlerp( const vec4_t from, const vec4_t to, float frac, vec4_t result )
{
	static const float MYLERPDOTLIMIT = 0.95f;
	float dot;
	bool dotWasNeg;
	float scaleFrom;
	float scaleTo;

	dot = Vec4Dot( from, to );
	if ( dot < 0.0f )
	{
		dotWasNeg = true;
		dot *= -1.0f;
	}
	else
	{
		dotWasNeg = false;
	}
	if ( dot > MYLERPDOTLIMIT )
	{
		scaleFrom = 1.0f - frac;
		scaleTo = frac;
	}
	else
	{
		float sinTheta;
		float theta;

		theta = acosf( dot );
		sinTheta = sinf( theta );
		scaleFrom = sinf( 1.0f - frac * theta ) / sinTheta;
		scaleTo = sinf( frac * theta ) / sinTheta;
	}
	if ( dotWasNeg )
	{
		result[0] = scaleFrom * from[0] + (scaleTo * to[0] * -1.0f);
		result[1] = scaleFrom * from[1] + (scaleTo * to[1] * -1.0f);
		result[2] = scaleFrom * from[2] + (scaleTo * to[2] * -1.0f);
		result[3] = scaleFrom * from[3] + (scaleTo * to[3] * -1.0f);
	}
	else
	{
		result[0] = scaleFrom * from[0] + scaleTo * to[0];
		result[1] = scaleFrom * from[1] + scaleTo * to[1];
		result[2] = scaleFrom * from[2] + scaleTo * to[2];
		result[3] = scaleFrom * from[3] + scaleTo * to[3];
	}
}

/*
=============
QuatEigenTrace
=============
*/
float QuatEigenTrace( float q[4] ) {
	float xx, yy, zz, lengthSquared;

	xx = q[0] * q[0];
	yy = q[1] * q[1];
	zz = q[2] * q[2];
	lengthSquared = xx + yy + zz + q[3] * q[3];
	if ( lengthSquared != 0.0f ) {
		lengthSquared = 1.0f / lengthSquared;
		xx *= lengthSquared;
		yy *= lengthSquared;
		zz *= lengthSquared;
		return xx + yy + zz;
	}
	return 0.0f;
}

/*
=============
AngleEigenTrace
=============
*/
float AngleEigenTrace( float angle ) {
    float radians = DEG2RAD( angle );
    float sine = sin( (double)radians );
    return sine * sine;
}

/*
=============
QuatRatioEigenTrace
=============
*/
float QuatRatioEigenTrace( float a[4], float b[4] ) {
    float conj[4], delta[4];
    QuatInverse( b, conj );
    QuatMultiply( a, conj, delta );
    return QuatEigenTrace( delta );
}

/*
=============
AxisToQuat
=============
*/
void AxisToQuat( const float mat[3][3], float out[4] ) {
    float test[4][4];
    float testSizeSq, scale;
    float *bestQuat;
    int best;

    test[0][0] = mat[1][2] - mat[2][1];
    test[0][1] = mat[2][0] - mat[0][2];
    test[0][2] = mat[0][1] - mat[1][0];
    test[0][3] = mat[0][0] + mat[1][1] + mat[2][2] + 1.0f;
    testSizeSq = Vec4LengthSq( test[0] );
    if ( testSizeSq >= 1.0f ) {
        best = 0;
    } else {
        test[1][0] = mat[2][0] + mat[0][2];
        test[1][1] = mat[2][1] + mat[1][2];
        test[1][2] = mat[2][2] - mat[1][1] - mat[0][0] + 1.0f;
        test[1][3] = test[0][2];
        testSizeSq = Vec4LengthSq( test[1] );
        if ( testSizeSq >= 1.0f ) {
            best = 1;
        } else {
            test[2][0] = mat[0][0] - mat[1][1] - mat[2][2] + 1.0f;
            test[2][1] = mat[1][0] + mat[0][1];
            test[2][2] = test[1][0];
            test[2][3] = test[0][0];
            testSizeSq = Vec4LengthSq( test[2] );
            if ( testSizeSq >= 1.0f ) {
                best = 2;
            } else {
                test[3][0] = test[2][1];
                test[3][1] = mat[1][1] - mat[0][0] - mat[2][2] + 1.0f;
                test[3][2] = test[1][1];
                test[3][3] = test[0][1];
                testSizeSq = Vec4LengthSq( test[3] );
                assertWithFloat( testSizeSq >= 1.0f, testSizeSq );
                best = 3;
            }
        }
    }
    assert( testSizeSq );
    scale = 1.0f / I_sqrt( testSizeSq );
    bestQuat = test[best];
    Vec4Scale( bestQuat, scale, out );
}

/*
=============
Vec4Normalize
=============
*/
const float Vec4Normalize( float v[4] ) {
	float length, ilength;

	length = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
	length = I_sqrt( length );
	if ( length != 0.0f ) {
		ilength = 1.0f / length;
		v[0] *= ilength;
		v[1] *= ilength;
		v[2] *= ilength;
		v[3] *= ilength;
	}
	return length;
}

/*
Dead-code reconstruction (not original source).
Ordinary shared math context retains the standard normal table and scalar
vector, matrix and angle operations used by the converter source family.
*/
#include <stdlib.h>
typedef vec_t vec2_t[2];
typedef unsigned char byte;
typedef int qboolean;
typedef struct cplane_s {
    vec3_t normal;
    float dist;
    byte type;
    byte signbits;
    byte pad[2];
} cplane_t;
#define NUMVERTEXNORMALS 162
#define IS_NAN(x) ((*(int *)&(x) & 0x7f800000) == 0x7f800000)

/*
===========================================================================
Call of Duty: World at War converter tools.

===========================================================================
*/

/* xanim public interface (src/xanim/xanim_public.h): the DObj animation matrix and its inline helpers. */

#ifndef XANIM_PUBLIC_H
#define XANIM_PUBLIC_H

typedef struct DObjAnimMat_s {
	float quat[4];
	float trans[3];
	float transWeight;
} DObjAnimMat;

#define assertVec3NotNaN( v ) assert( !IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]) )

__inline void LocalConvertQuatToMat( const DObjAnimMat *mat, vec3_t axis[3] ) {
	vec3_t scaledQuat;
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;

	Vec3Scale( mat->quat, mat->transWeight, scaledQuat );
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];
	axis[0][0] = 1.0f - ( yy + zz );
	axis[0][1] = xy + zw;
	axis[0][2] = xz - yw;
	axis[1][0] = xy - zw;
	axis[1][1] = 1.0f - ( xx + zz );
	axis[1][2] = yz + xw;
	axis[2][0] = xz + yw;
	axis[2][1] = yz - xw;
	axis[2][2] = 1.0f - ( xx + yy );
	assertVec3NotNaN( axis[0] );
	assertVec3NotNaN( axis[1] );
	assertVec3NotNaN( axis[2] );
}

/*
=============
LocalMatrixTransformVectorQuatTrans
=============
*/
__inline void LocalMatrixTransformVectorQuatTrans( const vec3_t in, const DObjAnimMat *mat, vec3_t out ) {
	vec3_t axis[3];

	LocalConvertQuatToMat( mat, axis );
	out[0] = in[0] * axis[0][0] + in[1] * axis[1][0] + in[2] * axis[2][0] + mat->trans[0];
	out[1] = in[0] * axis[0][1] + in[1] * axis[1][1] + in[2] * axis[2][1] + mat->trans[1];
	out[2] = in[0] * axis[0][2] + in[1] * axis[1][2] + in[2] * axis[2][2] + mat->trans[2];
}

#endif

typedef struct {
	vec3_t origin;
	vec3_t axis[3];
} orientation_t;

extern const orientation_t orIdentity;

const orientation_t orIdentity = {
    { 0.0f, 0.0f, 0.0f },
    { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } }
};

const float identityMatrix44[4][4] =
{
	{ 1, 0, 0, 0 },
	{ 0, 1, 0, 0 },
	{ 0, 0, 1, 0 },
	{ 0, 0, 0, 1 }
};

vec3_t bytedirs[NUMVERTEXNORMALS] =
{
	{  -0.525731f,   0.000000f,   0.850651f }, {  -0.442863f,   0.238856f,   0.864188f },
	{  -0.295242f,   0.000000f,   0.955423f }, {  -0.309017f,   0.500000f,   0.809017f },
	{  -0.162460f,   0.262866f,   0.951056f }, {   0.000000f,   0.000000f,   1.000000f },
	{   0.000000f,   0.850651f,   0.525731f }, {  -0.147621f,   0.716567f,   0.681718f },
	{   0.147621f,   0.716567f,   0.681718f }, {   0.000000f,   0.525731f,   0.850651f },
	{   0.309017f,   0.500000f,   0.809017f }, {   0.525731f,   0.000000f,   0.850651f },
	{   0.295242f,   0.000000f,   0.955423f }, {   0.442863f,   0.238856f,   0.864188f },
	{   0.162460f,   0.262866f,   0.951056f }, {  -0.681718f,   0.147621f,   0.716567f },
	{  -0.809017f,   0.309017f,   0.500000f }, {  -0.587785f,   0.425325f,   0.688191f },
	{  -0.850651f,   0.525731f,   0.000000f }, {  -0.864188f,   0.442863f,   0.238856f },
	{  -0.716567f,   0.681718f,   0.147621f }, {  -0.688191f,   0.587785f,   0.425325f },
	{  -0.500000f,   0.809017f,   0.309017f }, {  -0.238856f,   0.864188f,   0.442863f },
	{  -0.425325f,   0.688191f,   0.587785f }, {  -0.716567f,   0.681718f,  -0.147621f },
	{  -0.500000f,   0.809017f,  -0.309017f }, {  -0.525731f,   0.850651f,   0.000000f },
	{   0.000000f,   0.850651f,  -0.525731f }, {  -0.238856f,   0.864188f,  -0.442863f },
	{   0.000000f,   0.955423f,  -0.295242f }, {  -0.262866f,   0.951056f,  -0.162460f },
	{   0.000000f,   1.000000f,   0.000000f }, {   0.000000f,   0.955423f,   0.295242f },
	{  -0.262866f,   0.951056f,   0.162460f }, {   0.238856f,   0.864188f,   0.442863f },
	{   0.262866f,   0.951056f,   0.162460f }, {   0.500000f,   0.809017f,   0.309017f },
	{   0.238856f,   0.864188f,  -0.442863f }, {   0.262866f,   0.951056f,  -0.162460f },
	{   0.500000f,   0.809017f,  -0.309017f }, {   0.850651f,   0.525731f,   0.000000f },
	{   0.716567f,   0.681718f,   0.147621f }, {   0.716567f,   0.681718f,  -0.147621f },
	{   0.525731f,   0.850651f,   0.000000f }, {   0.425325f,   0.688191f,   0.587785f },
	{   0.864188f,   0.442863f,   0.238856f }, {   0.688191f,   0.587785f,   0.425325f },
	{   0.809017f,   0.309017f,   0.500000f }, {   0.681718f,   0.147621f,   0.716567f },
	{   0.587785f,   0.425325f,   0.688191f }, {   0.955423f,   0.295242f,   0.000000f },
	{   1.000000f,   0.000000f,   0.000000f }, {   0.951056f,   0.162460f,   0.262866f },
	{   0.850651f,  -0.525731f,   0.000000f }, {   0.955423f,  -0.295242f,   0.000000f },
	{   0.864188f,  -0.442863f,   0.238856f }, {   0.951056f,  -0.162460f,   0.262866f },
	{   0.809017f,  -0.309017f,   0.500000f }, {   0.681718f,  -0.147621f,   0.716567f },
	{   0.850651f,   0.000000f,   0.525731f }, {   0.864188f,   0.442863f,  -0.238856f },
	{   0.809017f,   0.309017f,  -0.500000f }, {   0.951056f,   0.162460f,  -0.262866f },
	{   0.525731f,   0.000000f,  -0.850651f }, {   0.681718f,   0.147621f,  -0.716567f },
	{   0.681718f,  -0.147621f,  -0.716567f }, {   0.850651f,   0.000000f,  -0.525731f },
	{   0.809017f,  -0.309017f,  -0.500000f }, {   0.864188f,  -0.442863f,  -0.238856f },
	{   0.951056f,  -0.162460f,  -0.262866f }, {   0.147621f,   0.716567f,  -0.681718f },
	{   0.309017f,   0.500000f,  -0.809017f }, {   0.425325f,   0.688191f,  -0.587785f },
	{   0.442863f,   0.238856f,  -0.864188f }, {   0.587785f,   0.425325f,  -0.688191f },
	{   0.688191f,   0.587785f,  -0.425325f }, {  -0.147621f,   0.716567f,  -0.681718f },
	{  -0.309017f,   0.500000f,  -0.809017f }, {   0.000000f,   0.525731f,  -0.850651f },
	{  -0.525731f,   0.000000f,  -0.850651f }, {  -0.442863f,   0.238856f,  -0.864188f },
	{  -0.295242f,   0.000000f,  -0.955423f }, {  -0.162460f,   0.262866f,  -0.951056f },
	{   0.000000f,   0.000000f,  -1.000000f }, {   0.295242f,   0.000000f,  -0.955423f },
	{   0.162460f,   0.262866f,  -0.951056f }, {  -0.442863f,  -0.238856f,  -0.864188f },
	{  -0.309017f,  -0.500000f,  -0.809017f }, {  -0.162460f,  -0.262866f,  -0.951056f },
	{   0.000000f,  -0.850651f,  -0.525731f }, {  -0.147621f,  -0.716567f,  -0.681718f },
	{   0.147621f,  -0.716567f,  -0.681718f }, {   0.000000f,  -0.525731f,  -0.850651f },
	{   0.309017f,  -0.500000f,  -0.809017f }, {   0.442863f,  -0.238856f,  -0.864188f },
	{   0.162460f,  -0.262866f,  -0.951056f }, {   0.238856f,  -0.864188f,  -0.442863f },
	{   0.500000f,  -0.809017f,  -0.309017f }, {   0.425325f,  -0.688191f,  -0.587785f },
	{   0.716567f,  -0.681718f,  -0.147621f }, {   0.688191f,  -0.587785f,  -0.425325f },
	{   0.587785f,  -0.425325f,  -0.688191f }, {   0.000000f,  -0.955423f,  -0.295242f },
	{   0.000000f,  -1.000000f,   0.000000f }, {   0.262866f,  -0.951056f,  -0.162460f },
	{   0.000000f,  -0.850651f,   0.525731f }, {   0.000000f,  -0.955423f,   0.295242f },
	{   0.238856f,  -0.864188f,   0.442863f }, {   0.262866f,  -0.951056f,   0.162460f },
	{   0.500000f,  -0.809017f,   0.309017f }, {   0.716567f,  -0.681718f,   0.147621f },
	{   0.525731f,  -0.850651f,   0.000000f }, {  -0.238856f,  -0.864188f,  -0.442863f },
	{  -0.500000f,  -0.809017f,  -0.309017f }, {  -0.262866f,  -0.951056f,  -0.162460f },
	{  -0.850651f,  -0.525731f,   0.000000f }, {  -0.716567f,  -0.681718f,  -0.147621f },
	{  -0.716567f,  -0.681718f,   0.147621f }, {  -0.525731f,  -0.850651f,   0.000000f },
	{  -0.500000f,  -0.809017f,   0.309017f }, {  -0.238856f,  -0.864188f,   0.442863f },
	{  -0.262866f,  -0.951056f,   0.162460f }, {  -0.864188f,  -0.442863f,   0.238856f },
	{  -0.809017f,  -0.309017f,   0.500000f }, {  -0.688191f,  -0.587785f,   0.425325f },
	{  -0.681718f,  -0.147621f,   0.716567f }, {  -0.442863f,  -0.238856f,   0.864188f },
	{  -0.587785f,  -0.425325f,   0.688191f }, {  -0.309017f,  -0.500000f,   0.809017f },
	{  -0.147621f,  -0.716567f,   0.681718f }, {  -0.425325f,  -0.688191f,   0.587785f },
	{  -0.162460f,  -0.262866f,   0.951056f }, {   0.442863f,  -0.238856f,   0.864188f },
	{   0.162460f,  -0.262866f,   0.951056f }, {   0.309017f,  -0.500000f,   0.809017f },
	{   0.147621f,  -0.716567f,   0.681718f }, {   0.000000f,  -0.525731f,   0.850651f },
	{   0.425325f,  -0.688191f,   0.587785f }, {   0.587785f,  -0.425325f,   0.688191f },
	{   0.688191f,  -0.587785f,   0.425325f }, {  -0.955423f,   0.295242f,   0.000000f },
	{  -0.951056f,   0.162460f,   0.262866f }, {  -1.000000f,   0.000000f,   0.000000f },
	{  -0.850651f,   0.000000f,   0.525731f }, {  -0.955423f,  -0.295242f,   0.000000f },
	{  -0.951056f,  -0.162460f,   0.262866f }, {  -0.864188f,   0.442863f,  -0.238856f },
	{  -0.951056f,   0.162460f,  -0.262866f }, {  -0.809017f,   0.309017f,  -0.500000f },
	{  -0.864188f,  -0.442863f,  -0.238856f }, {  -0.951056f,  -0.162460f,  -0.262866f },
	{  -0.809017f,  -0.309017f,  -0.500000f }, {  -0.681718f,   0.147621f,  -0.716567f },
	{  -0.681718f,  -0.147621f,  -0.716567f }, {  -0.850651f,   0.000000f,  -0.525731f },
	{  -0.688191f,   0.587785f,  -0.425325f }, {  -0.587785f,   0.425325f,  -0.688191f },
	{  -0.425325f,   0.688191f,  -0.587785f }, {  -0.425325f,  -0.688191f,  -0.587785f },
	{  -0.587785f,  -0.425325f,  -0.688191f }, {  -0.688191f,  -0.587785f,  -0.425325f }
};

int com_randSeed = 0x89ABCDEF;

int Vec3IsNormalized( const vec3_t v );
int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount );
void ClearBounds( float *mins, float *maxs );
void AddPointToBounds( const float *v, float *mins, float *maxs );
int PlaneFromPoints( float *plane, const float *v0, const float *v1, const float *v2 );
void PerpendicularVector( const float *src, float *dst );
__inline int I_sel( int test, int a, int b );
__inline int I_max( int a, int b );
__inline float I_fclamp( float val, float min, float max );
__inline float I_fabs( float x );
__inline float SQR( float x );
__inline void Vec2Sub( const vec2_t a, const vec2_t b, vec2_t diff );
__inline void Vec2Add( const vec2_t a, const vec2_t b, vec2_t sum );
__inline void Vec2Scale( const vec2_t v, float scale, vec2_t result );
__inline float Vec2Length( const vec2_t v );
__inline void Vec3Inverse( vec3_t v );
__inline int Vec2CompareCustomEpsilon( const vec2_t v0, const vec2_t v1, float epsilon );
float random( void );
float crandom( void );
void GaussianRandom( float *f0, float *f1 );
void UniformPointsInCircle( int pointCount, void *points, int stride );
void UniformPointsOnHemisphere( int pointCount, void *points, int stride );
void UniformPointsOnSphere( int pointCount, void *points, int stride );
float LinearTrack( float tgt, float cur, float rate, float deltaTime );
float DiffTrack( float tgt, float cur, float rate, float deltaTime );
float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction );
int Q_log2( int val );
float Q_acos( float c );
signed char ClampChar( int i );
signed short ClampShort( int i );
byte DirToByte( vec3_t dir );
void ByteToDir( int b, vec3_t dir );
float Vec3DistanceSqToSegment( const vec3_t point, const vec3_t start, const vec3_t dir, float length );
float Vec2Distance( const vec3_t p1, const vec3_t p2 );
float Vec2DistanceSq( const vec3_t p1, const vec3_t p2 );
int Vec3MajorAxis( const vec3_t dir );
void Vec3ProjectionCoords( const vec3_t dir, int *xCoord, int *yCoord );
float Vec3NormalizeTo( const vec3_t v, vec3_t out );
float Vec2NormalizeTo( const vec2_t v, vec2_t out );
void Vec3UnpackNormalized( unsigned int packed, vec3_t v );
float Vec3Max( const vec3_t v );
void Vec3Rotate( const vec3_t in, const float matrix[3][3], vec3_t out );
void Vec3RotateTranspose( const vec3_t in, const float matrix[3][3], vec3_t out );
void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up );
float vectoyaw( const vec3_t vec );
float vectosignedyaw( const vec3_t vec );
float vectopitch( const vec3_t vec );
float vectosignedpitch( const vec3_t vec );
void vectoangles( const vec3_t value, vec3_t angles );
void vectosignedangles( const vec3_t value, vec3_t angles );
void GetPerpendicularViewVector( const vec3_t a, const vec3_t origin,
						 const vec3_t b, vec3_t normal );
void ProjectPointOntoVector( const vec3_t point, const vec3_t vStart, const vec3_t vEnd, vec3_t vProj );
float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end );
float PointToBoxDistSq( const vec3_t point, const vec3_t mins, const vec3_t maxs );
void MatrixIdentity33( float out[3][3] );
void MatrixIdentity44( float out[4][4] );
void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale );
void MatrixMultiplyEquals( const float left[3][3], float inout[3][3] );
void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] );
void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] );
void MatrixTranspose44( const float in[4][4], float out[4][4] );
void MatrixInverse( const float in[3][3], float out[3][3] );
void MatrixInverseOrthogonal43( const float in[4][3], float out[4][3] );
void MatrixInverse44( const float *mat, float *dst );
void MatrixTransformVector44( const vec4_t vec, const float mat[4][4], vec4_t out );
void MatrixTransposeTransformVector( const vec3_t in1, const float in2[3][3], vec3_t out );
void MatrixTransposeTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out );
void MatrixTransformVector43Equals( vec3_t v, const float matrix[4][3] );
void QuatToAxis( const vec4_t quat, vec3_t axis[3] );
float RotationToYaw( const vec2_t rot );
void InfinitePerspectiveMatrix( float mtx[4][4], float tanHalfFovX, float tanHalfFovY, float zNear );
void OrthographicMatrix( float mtx[4][4], float width, float height, float depth );
void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] );
unsigned ColorBytes3( float r, float g, float b );
unsigned ColorBytes4( float r, float g, float b, float a );
float NormalizeColor( const vec3_t in, vec3_t out );
float AngleMod( float a );
float LerpAngle( float from, float to, float frac );
float AngleSubtract( float a1, float a2 );
void AnglesSubtract( const vec3_t v1, const vec3_t v2, vec3_t v3 );
float AngleNormalize360( float angle );
float AngleNormalize180( float angle );
float AngleNormalize360Accurate( float angle );
float AngleNormalize180Accurate( float angle );
float AngleDelta( float angle1, float angle2 );
float RadiusFromBounds( const vec3_t mins, const vec3_t maxs );
float RadiusFromBounds2D( const vec2_t mins, const vec2_t maxs );
void ExtendBounds( vec3_t mins, vec3_t maxs, const vec3_t offset );
void ExpandBoundsToWidth( vec3_t mins, vec3_t maxs );
void ShrinkBoundsToHeight( vec3_t mins, vec3_t maxs );
void ClearBounds2D( vec2_t mins, vec2_t maxs );
void AddPointToBounds2D( const vec2_t v, vec2_t mins, vec2_t maxs );
int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs );
int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs );
int BoundsOverlap( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1 );
int BoundsOverlap2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1 );
int BoundsOverlapEpsilon( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1, float epsilon );
int BoundsOverlapEpsilon2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1, float epsilon );
void ExpandBounds( const vec3_t mins, const vec3_t maxs, vec3_t outMins, vec3_t outMaxs );
void ExpandBounds2D( const vec2_t mins, const vec2_t maxs, vec2_t outMins, vec2_t outMaxs );
void GetRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] );
void ExpandRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] );
void AxisClear( vec3_t axis[3] );
void AxisCopy( vec3_t in[3], vec3_t out[3] );
void AxisTranspose( const vec3_t in[3], vec3_t out[3] );
void AxisTransformVector( const vec3_t axis[3], float x, float y, float z, vec3_t out );
int IntersectPlanes( const float *plane[3], vec3_t xyz );
int WindingContainsCoplanarPoint( const vec3_t *points, int pointCount, const vec3_t normal, const vec3_t pt );
void ProjectPointOnPlane( const vec3_t p, const vec3_t normal, vec3_t dst );
void SetPlaneSignbits( cplane_t *out );
int IsPosInsideArc( const vec3_t pos, float posRadius, const vec3_t arcOrigin, float arcRadius, float arcAngle0, float arcAngle1, float arcHalfHeight );
int BoxDistSqrdExceeds( const vec3_t absmin, const vec3_t absmax, const vec3_t org, float fogOpaqueDistSqrd );
vec_t Q_rint (vec_t in);
vec_t ColorNormalize( const vec3_t in, vec3_t out );
void Rand_Init( int seed );
float flrand( float lo, float hi );
int irand( int lo, int hi );
void MatrixTransformVectorQuatTrans( const vec3_t in, const DObjAnimMat *mat, vec3_t out );
float FudgeFloat( float value, int fudge, int bits );
float LinearTrackAngle( float tgt, float cur, float rate, float deltaTime );
float DiffTrackAngle( float tgt, float cur, float rate, float deltaTime );
float PitchForYawOnNormal( const float fYaw, const vec3_t normal );

int Vec3IsNormalized( const vec3_t v ) {
	float d = Vec3LengthSq( v ) - 1.0f;
	return fabs( d ) < 0.002f;
}

int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount ) {
	int i;

	for ( i = 0; i < coordCount; i++ ) {
		if ( ( v0[i] - v1[i] ) * ( v0[i] - v1[i] ) > epsilon * epsilon ) {
			return 0;
		}
	}
	return 1;
}

void ClearBounds( float *mins, float *maxs ) {
	mins[0] = 131072.0f;
	mins[1] = 131072.0f;
	mins[2] = 131072.0f;
	maxs[0] = -131072.0f;
	maxs[1] = -131072.0f;
	maxs[2] = -131072.0f;
}

bool IsClearedBounds( const vec3_t mins, const vec3_t maxs )
{
	if ( mins[0] != 131072.0f || mins[1] != 131072.0f || mins[2] != 131072.0f )
		return false;
	if ( maxs[0] != -131072.0f || maxs[1] != -131072.0f || maxs[2] != -131072.0f )
		return false;
	return true;
}

void AddPointToBounds( const float *v, float *mins, float *maxs ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		if ( v[i] < mins[i] ) {
			mins[i] = v[i];
		}
		if ( v[i] > maxs[i] ) {
			maxs[i] = v[i];
		}
	}
}

int PlaneFromPoints( float *plane, const float *v0, const float *v1, const float *v2 ) {
    vec3_t v1_v0, v2_v0;
    float lengthSq, length;

    Vec3Sub( v1, v0, v1_v0 );
    Vec3Sub( v2, v0, v2_v0 );
    Vec3Cross( v2_v0, v1_v0, plane );
    lengthSq = Vec3LengthSq( plane );
    if ( lengthSq < 2.0f ) {
        if ( lengthSq == 0.0f ) {
            return 0;
        }
        if ( lengthSq <= Vec3LengthSq( v1_v0 ) * Vec3LengthSq( v2_v0 ) * (0.001f * 0.001f) ) {
            Vec3Sub( v2, v1, v1_v0 );
            Vec3Sub( v0, v1, v2_v0 );
            Vec3Cross( v2_v0, v1_v0, plane );
            if ( lengthSq <= Vec3LengthSq( v1_v0 ) * Vec3LengthSq( v2_v0 ) * (0.001f * 0.001f) ) {
                return 0;
            }
        }
    }
    length = I_sqrt( lengthSq );
    plane[0] /= length;
    plane[1] /= length;
    plane[2] /= length;
    plane[3] = Vec3Dot( v0, plane );
    return 1;
}

void PerpendicularVector( const float *src, float *dst ) {
	float sqr[3];
	float scale;
	int pos;
	int i;

    assertMsg( Vec3IsNormalized( src ), va( "(%g %g %g) len %g", src[0], src[1], src[2], Vec3Length( src ) ) );
	sqr[0] = src[0] * src[0];
	sqr[1] = src[1] * src[1];
	sqr[2] = src[2] * src[2];
	if ( sqr[1] < sqr[0] ) {
		pos = 1;
	} else {
		pos = 0;
	}
	if ( sqr[2] < sqr[pos] ) {
		pos = 2;
	}
	scale = -src[pos];
	for ( i = 0; i < 3; i++ ) {
		dst[i] = scale * src[i];
	}
	dst[pos] += 1.0f;
	Vec3Normalize( dst );
}

__inline int I_sel( int test, int a, int b ) {
	return test >= 0 ? a : b;
}

__inline int I_max( int a, int b ) {
	return I_sel( a - b, a, b );
}

__inline float I_fclamp( float val, float min, float max ) {
	return I_fsel( min - val, min, I_fmin( max, val ) );
}

__inline float I_fabs( float x ) {
	return fabs( x );
}

__inline float SQR( float x ) {
	return x * x;
}

__inline void Vec2Sub( const vec2_t a, const vec2_t b, vec2_t diff ) {
	diff[0] = a[0] - b[0];
	diff[1] = a[1] - b[1];
}

__inline void Vec2Add( const vec2_t a, const vec2_t b, vec2_t sum ) {
	sum[0] = a[0] + b[0];
	sum[1] = a[1] + b[1];
}

__inline void Vec2Scale( const vec2_t v, float scale, vec2_t result ) {
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
}

__inline float Vec2Length( const vec2_t v ) {
	return sqrt( v[0] * v[0] + v[1] * v[1] );
}

__inline void Vec3Inverse( vec3_t v ) {
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
}

__inline int Vec2CompareCustomEpsilon( const vec2_t v0, const vec2_t v1, float epsilon ) {
	return VecNCompareCustomEpsilon( v0, v1, epsilon, 2 );
}

float random( void )
{
	return (float)rand() / ( RAND_MAX + 1.0f );
}

float crandom( void )
{
	return 2.0f * random() - 1.0f;
}

void GaussianRandom( float *f0, float *f1 )
{
	float x, y;
	float w;

	assert( f0 );
	assert( f1 );
	do
	{
		x = crandom();
		y = crandom();
		w = x * x + y * y;
	}
	while ( w > 1.0f );
	w = I_sqrt( -2.0f * log( w ) / w );
	*f0 = x * w;
	*f1 = y * w;
}

void UniformPointsInCircle( int pointCount, void *points, int stride )
{
	float deltaDeviate;
	float radiusDeviate;
	float radius;
	float c, s, oldS;
	float *point;
	int pointIndex;

	assert( points );
	assert( stride >= sizeof( vec2_t ) );
	deltaDeviate = 1.0f / pointCount;
	c = 1.0f;
	s = 0.0f;
	radiusDeviate = deltaDeviate * 0.5f;
	point = (float *)points;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		radius = I_sqrt( radiusDeviate );
		oldS = s;
		point[0] = radius * c;
		point[1] = radius * s;
		point = (float *)((byte *)point + stride);
		radiusDeviate += deltaDeviate;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

void UniformPointsOnHemisphere( int pointCount, void *points, int stride )
{
	float deltaDeviate;
	float zDeviate;
	float radius;
	float c, s, oldS;
	float *point;
	int pointIndex;

	assert( points );
	assert( stride >= sizeof( vec3_t ) );
	deltaDeviate = 1.0f / pointCount;
	c = 1.0f;
	s = 0.0f;
	zDeviate = deltaDeviate * 0.5f;
	point = (float *)points;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		radius = I_sqrt( 1.0f - zDeviate * zDeviate );
		oldS = s;
		point[2] = zDeviate;
		point[0] = radius * c;
		point[1] = radius * s;
		point = (float *)((byte *)point + stride);
		zDeviate += deltaDeviate;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

void UniformPointsOnSphere( int pointCount, void *points, int stride )
{
	float deltaDeviate;
	float zDeviate;
	float z;
	float radius;
	float c, s, oldS;
	float *point;
	int pointIndex;

	assert( points );
	assert( stride >= sizeof( vec3_t ) );
	deltaDeviate = 1.0f / pointCount;
	c = 1.0f;
	s = 0.0f;
	zDeviate = deltaDeviate * 0.5f;
	point = (float *)points;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		z = 2.0f * zDeviate - 1.0f;
		radius = I_sqrt( 1.0f - z * z );
		oldS = s;
		point[2] = z;
		point[0] = radius * c;
		point[1] = radius * s;
		point = (float *)((byte *)point + stride);
		zDeviate += deltaDeviate;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

float LinearTrack( float tgt, float cur, float rate, float deltaTime )
{
	float err;
	float step;

	err = tgt - cur;
	if ( err > 0 )
		step = rate * deltaTime;
	else
		step = -rate * deltaTime;
	if ( I_fabs( err ) > 0.001f )
	{
		if ( I_fabs( err ) < I_fabs( step ) )
			return tgt;
		return cur + step;
	}
	return tgt;
}

float DiffTrack( float tgt, float cur, float rate, float deltaTime )
{
	float err;
	float step;

	err = tgt - cur;
	step = err * rate * deltaTime;
	if ( I_fabs( err ) > 0.001f )
	{
		if ( I_fabs( err ) < I_fabs( step ) )
			return tgt;
		return cur + step;
	}
	return tgt;
}

float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction )
{
	int knotIndex;
	float adjustedFrac;
	float result;

	result = -1.0f;
	assert( knots );
	assertWithInt( knotCount >= 2, knotCount );
	assertWithFloat( fraction >= 0.0f && fraction <= 1.0f, fraction );

	for ( knotIndex = 1; knotIndex < knotCount; ++knotIndex )
	{
		if ( fraction <= knots[knotIndex][0] )
		{
			adjustedFrac = (fraction - knots[knotIndex - 1][0]) / (knots[knotIndex][0] - knots[knotIndex - 1][0]);

			assertWithFloat( adjustedFrac >= 0.0f && adjustedFrac <= 1.0f, adjustedFrac );
			assertWithFloat( knots[knotIndex - 1][1] >= 0.0f && knots[knotIndex - 1][1] <= 1.0f, knots[knotIndex - 1][1] );
			assertWithFloat( knots[knotIndex][1] >= 0.0f && knots[knotIndex][1] <= 1.0f, knots[knotIndex][1] );

			result = knots[knotIndex - 1][1] + adjustedFrac * (knots[knotIndex][1] - knots[knotIndex - 1][1]);
			break;
		}
	}

	assertWithFloat( result >= 0.0f && result <= 1.0f, result );
	return result;
}

int Q_log2( int val ) {
	int answer;

	answer = 0;
	while ( ( val >>= 1 ) != 0 ) {
		answer++;
	}
	return answer;
}

float Q_acos( float c ) {
	float angle;

	angle = acos( c );
	if ( angle > M_PI ) {
		return M_PI;
	}
	if ( angle < -M_PI ) {
		return M_PI;
	}
	return angle;
}

signed char ClampChar( int i ) {
	if ( i < -128 ) {
		return -128;
	}
	if ( i > 127 ) {
		return 127;
	}
	return i;
}

signed short ClampShort( int i ) {
	if ( i < -32768 ) {
		return -32768;
	}
	if ( i > 32767 ) {
		return 32767;
	}
	return i;
}

byte DirToByte( vec3_t dir ) {
	byte i, best;
	float d, bestd;

	if ( !dir ) {
		return 0;
	}

	bestd = 0;
	best = 0;
	for ( i = 0 ; i < NUMVERTEXNORMALS ; i++ ) {
		d = Vec3Dot( dir, bytedirs[i] );
		if ( d > bestd ) {
			bestd = d;
			best = i;
		}
	}

	return best;
}

void ByteToDir( int b, vec3_t dir ) {
	if ( b < 0 || b >= NUMVERTEXNORMALS ) {
		{
		const vec3_t zero = { 0, 0, 0 };
		Vec3Copy( zero, dir );
	}
		return;
	}
	Vec3Copy( bytedirs[b], dir );
}

float Vec3DistanceSqToSegment( const vec3_t point, const vec3_t start, const vec3_t dir, float length )
{
	vec3_t delta;
	vec3_t closest;
	float dot;
	float distSq;

	Vec3Sub( point, start, delta );
	dot = Vec3Dot( delta, dir );
	dot = I_fclamp( dot, 0.0f, length );
	Vec3Mad( start, dot, dir, closest );
	distSq = Vec3DistanceSq( point, closest );
	return distSq;
}

float Vec2Distance( const vec3_t p1, const vec3_t p2 ) {
	float delta[2];

	Vec2Sub( p2, p1, delta );
	return Vec2Length( delta );
}

float Vec2DistanceSq( const vec3_t p1, const vec3_t p2 ) {
	float delta[2];

	delta[0] = p2[0] - p1[0];
	delta[1] = p2[1] - p1[1];
	return delta[1] * delta[1] + delta[0] * delta[0];
}

int Vec3MajorAxis( const vec3_t dir )
{
	vec3_t sq;
	int axis;

	assert( dir );
	Vec3Mul( dir, dir, sq );

	// compare squared components so the sign of each component does not matter
	if ( sq[1] > sq[0] )
		axis = 1;
	else
		axis = 0;
	if ( sq[2] > sq[axis] )
		axis = 2;
	return axis;
}

void Vec3ProjectionCoords( const vec3_t dir, int *xCoord, int *yCoord )
{
	vec3_t sq;

	Vec3Mul( dir, dir, sq );

	// drop the axis with the largest squared component
	if ( sq[2] >= sq[0] && sq[2] >= sq[1] )
	{
		if ( dir[2] > 0.0f )
		{
			*xCoord = 0;
			*yCoord = 1;
		}
		else
		{
			*xCoord = 1;
			*yCoord = 0;
		}
	}
	else if ( sq[1] >= sq[0] && sq[1] >= sq[2] )
	{
		if ( dir[1] > 0.0f )
		{
			*xCoord = 2;
			*yCoord = 0;
		}
		else
		{
			*xCoord = 0;
			*yCoord = 2;
		}
	}
	else
	{
		if ( dir[0] > 0.0f )
		{
			*xCoord = 1;
			*yCoord = 2;
		}
		else
		{
			*xCoord = 2;
			*yCoord = 1;
		}
	}
}

float Vec3NormalizeTo( const vec3_t v, vec3_t out ) {
	float length, ilength;

	length = Vec3Dot( v, v );
	length = sqrt( length );
	if ( length != 0.0f ) {
		ilength = 1.0f / length;
		Vec3Scale( v, ilength, out );
	} else {
		Vec3Clear( out );
	}
	return length;
}

float Vec2NormalizeTo( const vec2_t v, vec2_t out )
{
	float length;
	float ilength;

	length = I_sqrt( v[0] * v[0] + v[1] * v[1] );
	if ( length != 0.0f )
	{
		ilength = 1.0f / length;
		out[0] = v[0] * ilength;
		out[1] = v[1] * ilength;
	}
	else
	{
		Vec2Clear( out );
	}
	return length;
}

void Vec3UnpackNormalized( unsigned int packed, vec3_t v )
{
	v[0] = (float)((int)(packed << 22) >> 22) * (1.0f / 511.0f);
	v[1] = (float)((int)(packed << 12) >> 22) * (1.0f / 511.0f);
	v[2] = (float)((int)(packed << 2) >> 22) * (1.0f / 511.0f);
}

float Vec3Max( const vec3_t v ) {
	float m;

	m = ( v[0] >= v[1] ) ? v[0] : v[1];
	return ( m >= v[2] ) ? m : v[2];
}

void Vec3Rotate( const vec3_t in, const float matrix[3][3], vec3_t out )
{
	assert( in != out );
	out[0] = in[0] * matrix[0][0] + in[1] * matrix[0][1] + in[2] * matrix[0][2];
	out[1] = in[0] * matrix[1][0] + in[1] * matrix[1][1] + in[2] * matrix[1][2];
	out[2] = in[0] * matrix[2][0] + in[1] * matrix[2][1] + in[2] * matrix[2][2];
}

void Vec3RotateTranspose( const vec3_t in, const float matrix[3][3], vec3_t out )
{
	assert( in != out );
	out[0] = in[0] * matrix[0][0] + in[1] * matrix[1][0] + in[2] * matrix[2][0];
	out[1] = in[0] * matrix[0][1] + in[1] * matrix[1][1] + in[2] * matrix[2][1];
	out[2] = in[0] * matrix[0][2] + in[1] * matrix[1][2] + in[2] * matrix[2][2];
}

void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up ) {
	float d;

	right[1] = -forward[0];
	right[2] = forward[1];
	right[0] = forward[2];
	d = Vec3Dot( right, forward );
	Vec3Mad( right, -d, forward, right );
	Vec3Normalize( right );
	Vec3Cross( right, forward, up );
}

float vectoyaw( const vec3_t vec ) {
	float yaw;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		yaw = 0.0f;
	} else {
		yaw = atan2( vec[1], vec[0] ) * 180.0f / M_PI;
		if ( yaw < 0.0f ) {
			yaw += 360.0f;
		}
	}
	return yaw;
}

float vectosignedyaw( const vec3_t vec )
{
	float yaw;

	if ( vec[1] == 0.0f && vec[0] == 0.0f )
		yaw = 0.0f;
	else
		yaw = atan2( vec[1], vec[0] ) * 180.0f / M_PI;

	assert( yaw >= -180 );
	assert( yaw <= 180 );
	return yaw;
}

float vectopitch( const vec3_t vec ) {
	float forward, pitch;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		if ( vec[2] > 0.0f ) {
			pitch = 270.0f;
		} else {
			pitch = 90.0f;
		}
	} else {
		forward = sqrt( vec[0] * vec[0] + vec[1] * vec[1] );
		pitch = atan2( vec[2], forward ) * -180.0f / M_PI;
		if ( pitch < 0.0f ) {
			pitch += 360.0f;
		}
	}
	return pitch;
}

float vectosignedpitch( const vec3_t vec ) {
	float forward, pitch;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		if ( vec[2] > 0.0f ) {
			pitch = -90.0f;
		} else {
			pitch = 90.0f;
		}
	} else {
		forward = sqrt( vec[0] * vec[0] + vec[1] * vec[1] );
		pitch = atan2( vec[2], forward ) * -180.0f / M_PI;
	}
	return pitch;
}

void vectoangles( const vec3_t value, vec3_t angles ) {
	float forward, yaw, pitch;

	if ( value[1] == 0.0f && value[0] == 0.0f ) {
		yaw = 0.0f;
		pitch = ( value[2] > 0.0f ) ? 270.0f : 90.0f;
	} else {
		yaw = atan2( value[1], value[0] ) * 180.0f / M_PI;
		if ( yaw < 0.0f ) {
			yaw += 360.0f;
		}
		forward = sqrt( value[0] * value[0] + value[1] * value[1] );
		pitch = atan2( value[2], forward ) * -180.0f / M_PI;
		if ( pitch < 0.0f ) {
			pitch += 360.0f;
		}
	}
	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0.0f;
}

void vectosignedangles( const vec3_t value, vec3_t angles ) {
	float forward, yaw, pitch;

	if ( value[1] == 0.0f && value[0] == 0.0f ) {
		yaw = 0.0f;
		pitch = ( value[2] > 0.0f ) ? -90.0f : 90.0f;
	} else {
		yaw = atan2( value[1], value[0] ) * 180.0f / M_PI;
		forward = sqrt( value[0] * value[0] + value[1] * value[1] );
		pitch = atan2( value[2], forward ) * -180.0f / M_PI;
	}
	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0.0f;
}

void GetPerpendicularViewVector( const vec3_t a, const vec3_t origin,
						 const vec3_t b, vec3_t normal ) {
	vec3_t v1, v2;

	Vec3Sub( a, origin, v1 );
	Vec3Normalize( v1 );
	Vec3Sub( a, b, v2 );
	Vec3Normalize( v2 );
	Vec3Cross( v1, v2, normal );
	Vec3Normalize( normal );
}

void ProjectPointOntoVector( const vec3_t point, const vec3_t vStart, const vec3_t vEnd, vec3_t vProj )
{
	vec3_t pVec, vec;
	float dot;
	float lengthSq;

	Vec3Sub( vEnd, vStart, vec );
	Vec3Sub( point, vStart, pVec );
	dot = Vec3Dot( pVec, vec );
	lengthSq = Vec3LengthSq( vec );
	if ( lengthSq == 0.0f )
	{
		Vec3Copy( vStart, vProj );
	}
	else
	{
		Vec3Mad( vStart, dot / lengthSq, vec, vProj );
	}
}

float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end )
{
	vec3_t dir, pVec, proj;
	float dot;
	float segDot;

	Vec3Sub( end, start, dir );
	Vec3Sub( point, start, pVec );
	dot = Vec3Dot( pVec, dir );
	segDot = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
	assert( segDot );
	segDot = -(dot / segDot);
	proj[0] = pVec[0] + dir[0] * segDot;
	proj[1] = pVec[1] + dir[1] * segDot;
	proj[2] = pVec[2] + dir[2] * segDot;
	return Vec3LengthSq( proj );
}

float PointToBoxDistSq( const vec3_t point, const vec3_t mins, const vec3_t maxs )
{
	float distSq;
	float delta;
	int axis;

	distSq = 0.0f;
	for ( axis = 0; axis < 3; axis++ )
	{
		delta = mins[axis] - point[axis];
		if ( delta > 0.0f )
		{
			distSq += delta * delta;
			continue;
		}
		delta = point[axis] - maxs[axis];
		if ( delta > 0.0f )
			distSq += delta * delta;
	}
	return distSq;
}

void ClosestApproachOfTwoLines( const vec3_t p1, const vec3_t dir1, const vec3_t p2, const vec3_t dir2, float *s, float *t )
{
	vec3_t diff;
	float dir1LenSq;
	float dir2LenSq;
	float negDirDot;
	float dir1Dot;
	float diffSq;
	float det;
	float tolerance;
	float negDir2DiffDot;
	float invDet;

	Vec3Sub( p1, p2, diff );
	dir1LenSq = Vec3LengthSq( dir1 );
	dir2LenSq = Vec3LengthSq( dir2 );
	negDirDot = -Vec3Dot( dir1, dir2 );
	dir1Dot = Vec3Dot( dir1, diff );
	diffSq = Vec3Dot( diff, diff );
	det = dir1LenSq * dir2LenSq - negDirDot * negDirDot;
	tolerance = 0.0001f;
	if ( det * det > (float)(I_fabs( dir1LenSq * negDirDot ) * tolerance) )
	{
		negDir2DiffDot = -Vec3Dot( dir2, diff );
		invDet = 1.0f / det;
		*s = (negDirDot * negDir2DiffDot - dir2LenSq * dir1Dot) * invDet;
		*t = (negDirDot * dir1Dot - dir1LenSq * negDir2DiffDot) * invDet;
	}
	else
	{
		assert( dir1LenSq > 0.00001f );
		*s = -dir1Dot / dir1LenSq;
		*t = 0.0f;
	}
}

void MatrixIdentity33( float out[3][3] )
{
	assert( out );
	memset( out, 0, sizeof( float[3][3] ) );
	out[0][0] = 1.0f;
	out[1][1] = 1.0f;
	out[2][2] = 1.0f;
}

void MatrixIdentity44( float out[4][4] )
{
	assert( out );
	memcpy( out, identityMatrix44, sizeof( identityMatrix44 ) );
}

void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale )
{
	out[0][0] = scale * axis[0][0];
	out[0][1] = scale * axis[0][1];
	out[0][2] = scale * axis[0][2];
	out[0][3] = 0.0f;
	out[1][0] = scale * axis[1][0];
	out[1][1] = scale * axis[1][1];
	out[1][2] = scale * axis[1][2];
	out[1][3] = 0.0f;
	out[2][0] = scale * axis[2][0];
	out[2][1] = scale * axis[2][1];
	out[2][2] = scale * axis[2][2];
	out[2][3] = 0.0f;
	out[3][0] = origin[0];
	out[3][1] = origin[1];
	out[3][2] = origin[2];
	out[3][3] = 1.0f;
}

void MatrixMultiplyEquals( const float left[3][3], float inout[3][3] ) {
	vec3_t rows[2];

	rows[0][0] = left[0][0] * inout[0][0] + left[0][1] * inout[1][0] +
		left[0][2] * inout[2][0];
	rows[0][1] = left[0][0] * inout[0][1] + left[0][1] * inout[1][1] +
		left[0][2] * inout[2][1];
	rows[0][2] = left[0][0] * inout[0][2] + left[0][1] * inout[1][2] +
		left[0][2] * inout[2][2];
	rows[1][0] = left[1][0] * inout[0][0] + left[1][1] * inout[1][0] +
		left[1][2] * inout[2][0];
	rows[1][1] = left[1][0] * inout[0][1] + left[1][1] * inout[1][1] +
		left[1][2] * inout[2][1];
	rows[1][2] = left[1][0] * inout[0][2] + left[1][1] * inout[1][2] +
		left[1][2] * inout[2][2];
	inout[2][0] = left[2][0] * inout[0][0] + left[2][1] * inout[1][0] +
		left[2][2] * inout[2][0];
	inout[2][1] = left[2][0] * inout[0][1] + left[2][1] * inout[1][1] +
		left[2][2] * inout[2][1];
	inout[2][2] = left[2][0] * inout[0][2] + left[2][1] * inout[1][2] +
		left[2][2] * inout[2][2];
	Vec3Copy( rows[0], inout[0] );
	Vec3Copy( rows[1], inout[1] );
}

void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] )
{
	assert( in1 != out );
	assert( in2 != out );
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[0][3] = in1[0][0] * in2[0][3] + in1[0][1] * in2[1][3] + in1[0][2] * in2[2][3] + in1[0][3];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[1][3] = in1[1][0] * in2[0][3] + in1[1][1] * in2[1][3] + in1[1][2] * in2[2][3] + in1[1][3];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
	out[2][3] = in1[2][0] * in2[0][3] + in1[2][1] * in2[1][3] + in1[2][2] * in2[2][3] + in1[2][3];
}

void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] )
{
	assert( in1 != out );
	assert( in2 != out );
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0] + in1[0][3] * in2[3][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1] + in1[0][3] * in2[3][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2] + in1[0][3] * in2[3][2];
	out[0][3] = in1[0][0] * in2[0][3] + in1[0][1] * in2[1][3] + in1[0][2] * in2[2][3] + in1[0][3] * in2[3][3];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0] + in1[1][3] * in2[3][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1] + in1[1][3] * in2[3][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2] + in1[1][3] * in2[3][2];
	out[1][3] = in1[1][0] * in2[0][3] + in1[1][1] * in2[1][3] + in1[1][2] * in2[2][3] + in1[1][3] * in2[3][3];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0] + in1[2][3] * in2[3][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1] + in1[2][3] * in2[3][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2] + in1[2][3] * in2[3][2];
	out[2][3] = in1[2][0] * in2[0][3] + in1[2][1] * in2[1][3] + in1[2][2] * in2[2][3] + in1[2][3] * in2[3][3];
	out[3][0] = in1[3][0] * in2[0][0] + in1[3][1] * in2[1][0] + in1[3][2] * in2[2][0] + in1[3][3] * in2[3][0];
	out[3][1] = in1[3][0] * in2[0][1] + in1[3][1] * in2[1][1] + in1[3][2] * in2[2][1] + in1[3][3] * in2[3][1];
	out[3][2] = in1[3][0] * in2[0][2] + in1[3][1] * in2[1][2] + in1[3][2] * in2[2][2] + in1[3][3] * in2[3][2];
	out[3][3] = in1[3][0] * in2[0][3] + in1[3][1] * in2[1][3] + in1[3][2] * in2[2][3] + in1[3][3] * in2[3][3];
}

void MatrixTranspose44( const float in[4][4], float out[4][4] )
{
	assert( in != out );
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[0][3] = in[3][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[1][3] = in[3][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
	out[2][3] = in[3][2];
	out[3][0] = in[0][3];
	out[3][1] = in[1][3];
	out[3][2] = in[2][3];
	out[3][3] = in[3][3];
}

void MatrixInverse( const float in[3][3], float out[3][3] )
{
	float det;
	float invDet;

	assert( in != out );
	det = in[0][0] * (in[1][1] * in[2][2] - in[1][2] * in[2][1])
		- in[1][0] * (in[0][1] * in[2][2] - in[0][2] * in[2][1])
		+ in[2][0] * (in[0][1] * in[1][2] - in[0][2] * in[1][1]);
	assert( det );
	invDet = 1.0f / det;
	out[0][0] = (in[1][1] * in[2][2] - in[1][2] * in[2][1]) * invDet;
	out[0][1] = -(in[0][1] * in[2][2] - in[0][2] * in[2][1]) * invDet;
	out[0][2] = (in[0][1] * in[1][2] - in[0][2] * in[1][1]) * invDet;
	out[1][0] = -(in[1][0] * in[2][2] - in[1][2] * in[2][0]) * invDet;
	out[1][1] = (in[0][0] * in[2][2] - in[0][2] * in[2][0]) * invDet;
	out[1][2] = -(in[0][0] * in[1][2] - in[0][2] * in[1][0]) * invDet;
	out[2][0] = (in[1][0] * in[2][1] - in[1][1] * in[2][0]) * invDet;
	out[2][1] = -(in[0][0] * in[2][1] - in[0][1] * in[2][0]) * invDet;
	out[2][2] = (in[0][0] * in[1][1] - in[0][1] * in[1][0]) * invDet;
}

void MatrixInverseOrthogonal43( const float in[4][3], float out[4][3] )
{
	vec3_t origin;

	MatrixTranspose( in, out );
	{
		const vec3_t zero = { 0, 0, 0 };
		Vec3Sub( zero, in[3], origin );
	}
	MatrixTransformVector( origin, out, out[3] );
}

void MatrixInverse44( const float *mat, float *dst )
{
	float tmp[12];
	float src[16];
	float det;
	int i;

	assert( mat != dst );

	// transpose matrix
	for ( i = 0; i < 4; i++ )
	{
		src[i] = mat[i * 4];
		src[i + 4] = mat[i * 4 + 1];
		src[i + 8] = mat[i * 4 + 2];
		src[i + 12] = mat[i * 4 + 3];
	}
	// calculate pairs for first 8 elements (cofactors)
	tmp[0] = src[10] * src[15];
	tmp[1] = src[11] * src[14];
	tmp[2] = src[9] * src[15];
	tmp[3] = src[11] * src[13];
	tmp[4] = src[9] * src[14];
	tmp[5] = src[10] * src[13];
	tmp[6] = src[8] * src[15];
	tmp[7] = src[11] * src[12];
	tmp[8] = src[8] * src[14];
	tmp[9] = src[10] * src[12];
	tmp[10] = src[8] * src[13];
	tmp[11] = src[9] * src[12];
	// calculate first 8 elements (cofactors)
	dst[0] = tmp[0] * src[5] + tmp[3] * src[6] + tmp[4] * src[7];
	dst[0] -= tmp[1] * src[5] + tmp[2] * src[6] + tmp[5] * src[7];
	dst[1] = tmp[1] * src[4] + tmp[6] * src[6] + tmp[9] * src[7];
	dst[1] -= tmp[0] * src[4] + tmp[7] * src[6] + tmp[8] * src[7];
	dst[2] = tmp[2] * src[4] + tmp[7] * src[5] + tmp[10] * src[7];
	dst[2] -= tmp[3] * src[4] + tmp[6] * src[5] + tmp[11] * src[7];
	dst[3] = tmp[5] * src[4] + tmp[8] * src[5] + tmp[11] * src[6];
	dst[3] -= tmp[4] * src[4] + tmp[9] * src[5] + tmp[10] * src[6];
	dst[4] = tmp[1] * src[1] + tmp[2] * src[2] + tmp[5] * src[3];
	dst[4] -= tmp[0] * src[1] + tmp[3] * src[2] + tmp[4] * src[3];
	dst[5] = tmp[0] * src[0] + tmp[7] * src[2] + tmp[8] * src[3];
	dst[5] -= tmp[1] * src[0] + tmp[6] * src[2] + tmp[9] * src[3];
	dst[6] = tmp[3] * src[0] + tmp[6] * src[1] + tmp[11] * src[3];
	dst[6] -= tmp[2] * src[0] + tmp[7] * src[1] + tmp[10] * src[3];
	dst[7] = tmp[4] * src[0] + tmp[9] * src[1] + tmp[10] * src[2];
	dst[7] -= tmp[5] * src[0] + tmp[8] * src[1] + tmp[11] * src[2];
	// calculate pairs for second 8 elements (cofactors)
	tmp[0] = src[2] * src[7];
	tmp[1] = src[3] * src[6];
	tmp[2] = src[1] * src[7];
	tmp[3] = src[3] * src[5];
	tmp[4] = src[1] * src[6];
	tmp[5] = src[2] * src[5];
	tmp[6] = src[0] * src[7];
	tmp[7] = src[3] * src[4];
	tmp[8] = src[0] * src[6];
	tmp[9] = src[2] * src[4];
	tmp[10] = src[0] * src[5];
	tmp[11] = src[1] * src[4];
	// calculate second 8 elements (cofactors)
	dst[8] = tmp[0] * src[13] + tmp[3] * src[14] + tmp[4] * src[15];
	dst[8] -= tmp[1] * src[13] + tmp[2] * src[14] + tmp[5] * src[15];
	dst[9] = tmp[1] * src[12] + tmp[6] * src[14] + tmp[9] * src[15];
	dst[9] -= tmp[0] * src[12] + tmp[7] * src[14] + tmp[8] * src[15];
	dst[10] = tmp[2] * src[12] + tmp[7] * src[13] + tmp[10] * src[15];
	dst[10] -= tmp[3] * src[12] + tmp[6] * src[13] + tmp[11] * src[15];
	dst[11] = tmp[5] * src[12] + tmp[8] * src[13] + tmp[11] * src[14];
	dst[11] -= tmp[4] * src[12] + tmp[9] * src[13] + tmp[10] * src[14];
	dst[12] = tmp[2] * src[10] + tmp[5] * src[11] + tmp[1] * src[9];
	dst[12] -= tmp[4] * src[11] + tmp[0] * src[9] + tmp[3] * src[10];
	dst[13] = tmp[8] * src[11] + tmp[0] * src[8] + tmp[7] * src[10];
	dst[13] -= tmp[6] * src[10] + tmp[9] * src[11] + tmp[1] * src[8];
	dst[14] = tmp[6] * src[9] + tmp[11] * src[11] + tmp[3] * src[8];
	dst[14] -= tmp[10] * src[11] + tmp[2] * src[8] + tmp[7] * src[9];
	dst[15] = tmp[10] * src[10] + tmp[4] * src[8] + tmp[9] * src[9];
	dst[15] -= tmp[8] * src[9] + tmp[11] * src[10] + tmp[5] * src[8];

	// calculate determinant
	det = src[0] * dst[0] + src[1] * dst[1] + src[2] * dst[2] + src[3] * dst[3];
	assert( det );

	// calculate matrix inverse
	det = 1.0f / det;
	for ( i = 0; i < 16; i++ )
		dst[i] *= det;
}

void MatrixTransformVector44( const vec4_t vec, const float mat[4][4], vec4_t out )
{
	assert( vec != out );
	out[0] = vec[0] * mat[0][0] + vec[1] * mat[1][0] + vec[2] * mat[2][0] + vec[3] * mat[3][0];
	out[1] = vec[0] * mat[0][1] + vec[1] * mat[1][1] + vec[2] * mat[2][1] + vec[3] * mat[3][1];
	out[2] = vec[0] * mat[0][2] + vec[1] * mat[1][2] + vec[2] * mat[2][2] + vec[3] * mat[3][2];
	out[3] = vec[0] * mat[0][3] + vec[1] * mat[1][3] + vec[2] * mat[2][3] + vec[3] * mat[3][3];
}

void MatrixTransposeTransformVector( const vec3_t in1, const float in2[3][3], vec3_t out )
{
	assert( in1 != out );
	out[0] = in1[0] * in2[0][0] + in1[1] * in2[0][1] + in1[2] * in2[0][2];
	out[1] = in1[0] * in2[1][0] + in1[1] * in2[1][1] + in1[2] * in2[1][2];
	out[2] = in1[0] * in2[2][0] + in1[1] * in2[2][1] + in1[2] * in2[2][2];
}

void MatrixTransposeTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out )
{
	vec3_t temp;

	assert( in1 != out );
	Vec3Sub( in1, in2[3], temp );
	out[0] = temp[0] * in2[0][0] + temp[1] * in2[0][1] + temp[2] * in2[0][2];
	out[1] = temp[0] * in2[1][0] + temp[1] * in2[1][1] + temp[2] * in2[1][2];
	out[2] = temp[0] * in2[2][0] + temp[1] * in2[2][1] + temp[2] * in2[2][2];
}

void MatrixTransformVector43Equals( vec3_t v, const float matrix[4][3] ) {
	vec2_t transformed;

	transformed[0] = v[0] * matrix[0][0] + v[1] * matrix[1][0] +
		v[2] * matrix[2][0] + matrix[3][0];
	transformed[1] = v[0] * matrix[0][1] + v[1] * matrix[1][1] +
		v[2] * matrix[2][1] + matrix[3][1];
	v[2] = v[0] * matrix[0][2] + v[1] * matrix[1][2] +
		v[2] * matrix[2][2] + matrix[3][2];
	v[0] = transformed[0];
	v[1] = transformed[1];
}

void QuatToAxis( const vec4_t quat, vec3_t axis[3] )
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	float ww;
	float magSqr;
	float scale;
	float scaledX, scaledY;

	xx = quat[0] * quat[0];
	yy = quat[1] * quat[1];
	zz = quat[2] * quat[2];
	ww = quat[3] * quat[3];
	magSqr = ww + zz + yy + xx;
	assert( magSqr > 0.0f );
	scale = 2.0f / magSqr;
	xx *= scale;
	yy *= scale;
	zz *= scale;
	scaledX = scale * quat[0];
	xy = scaledX * quat[1];
	xz = scaledX * quat[2];
	xw = scaledX * quat[3];
	scaledY = scale * quat[1];
	yz = scaledY * quat[2];
	yw = scaledY * quat[3];
	zw = quat[2] * quat[3] * scale;

	axis[0][0] = 1.0f - (yy + zz);
	axis[0][1] = xy + zw;
	axis[0][2] = xz - yw;
	axis[1][0] = xy - zw;
	axis[1][1] = 1.0f - (xx + zz);
	axis[1][2] = yz + xw;
	axis[2][0] = xz + yw;
	axis[2][1] = yz - xw;
	axis[2][2] = 1.0f - (xx + yy);
}

float RotationToYaw( const vec2_t rot )
{
	float xx;
	float r;
	float zz;
	float y;

	xx = rot[0] * rot[0];
	r = rot[1] * rot[1] + xx;
	assert( r );
	zz = 2.0f / r;
	y = rot[1] * rot[0] * zz;
	return atan2( y, 1.0f - zz * xx ) * (180.0f / M_PI);
}

void InfinitePerspectiveMatrix( float mtx[4][4], float tanHalfFovX, float tanHalfFovY, float zNear ) {
    assert( mtx );
    assert( zNear > 0 );
    memset( mtx, 0, sizeof( float[4][4] ) );
    mtx[0][0] = 1.0f / tanHalfFovX;
    mtx[1][1] = 1.0f / tanHalfFovY;
    mtx[2][3] = 1.0f;
    mtx[3][2] = zNear;
}

void OrthographicMatrix( float mtx[4][4], float width, float height, float depth )
{
	assert( mtx );
	assert( width != 0 );
	assert( height != 0 );
	assert( depth != 0 );
	memset( mtx, 0, sizeof( float[4][4] ) );
	mtx[0][0] = 2.0f / width;
	mtx[1][1] = 2.0f / height;
	mtx[2][2] = 0.5f / depth;
	mtx[3][2] = 0.5f;
	mtx[3][3] = 1.0f;
}

void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] )
{
	assert( mtx );
	assert( origin );
	assert( axis );
	mtx[0][0] = -axis[1][0];
	mtx[1][0] = -axis[1][1];
	mtx[2][0] = -axis[1][2];
	mtx[3][0] = -(origin[0] * mtx[0][0] + origin[1] * mtx[1][0] + origin[2] * mtx[2][0]);
	mtx[0][1] = axis[2][0];
	mtx[1][1] = axis[2][1];
	mtx[2][1] = axis[2][2];
	mtx[3][1] = -(origin[0] * mtx[0][1] + origin[1] * mtx[1][1] + origin[2] * mtx[2][1]);
	mtx[0][2] = axis[0][0];
	mtx[1][2] = axis[0][1];
	mtx[2][2] = axis[0][2];
	mtx[3][2] = -(origin[0] * mtx[0][2] + origin[1] * mtx[1][2] + origin[2] * mtx[2][2]);
	mtx[0][3] = 0.0f;
	mtx[1][3] = 0.0f;
	mtx[2][3] = 0.0f;
	mtx[3][3] = 1.0f;
}

unsigned ColorBytes3( float r, float g, float b ) {
	unsigned i;

	( (byte *)&i )[0] = r * 255;
	( (byte *)&i )[1] = g * 255;
	( (byte *)&i )[2] = b * 255;
	( (byte *)&i )[3] = 0xff;

	return i;
}

unsigned ColorBytes4( float r, float g, float b, float a ) {
	unsigned i;

	( (byte *)&i )[0] = r * 255;
	( (byte *)&i )[1] = g * 255;
	( (byte *)&i )[2] = b * 255;
	( (byte *)&i )[3] = a * 255;

	return i;
}

float NormalizeColor( const vec3_t in, vec3_t out ) {
	float max;

	max = in[0];
	if ( in[1] > max ) {
		max = in[1];
	}
	if ( in[2] > max ) {
		max = in[2];
	}
	if ( !max ) {
		Vec3Clear( out );
	} else {
		out[0] = in[0] / max;
		out[1] = in[1] / max;
		out[2] = in[2] / max;
	}
	return max;
}

float AngleMod( float a ) {
	return ( 360.0f / 65536 ) * ( (int)( a * ( 65536 / 360.0f ) ) & 65535 );
}

float LerpAngle( float from, float to, float frac ) {
	float a;

	a = to;
	if ( to - from > 180 ) {
		a -= 360;
	}
	if ( a - from < -180 ) {
		a += 360;
	}
	from = from + frac * ( a - from );
	return from;
}

float AngleSubtract( float a1, float a2 ) {
	float a;

	a = a1 - a2;
	while ( a > 180 ) {
		a -= 360;
	}
	while ( a < -180 ) {
		a += 360;
	}
	return a;
}

void AnglesSubtract( const vec3_t v1, const vec3_t v2, vec3_t v3 ) {
	v3[0] = AngleSubtract( v1[0], v2[0] );
	v3[1] = AngleSubtract( v1[1], v2[1] );
	v3[2] = AngleSubtract( v1[2], v2[2] );
}

float AngleNormalize360( float angle ) {
	return ( 360.0f / 65536 ) * ( (int)( angle * ( 65536 / 360.0f ) ) & 65535 );
}

float AngleNormalize180( float angle ) {
	float normalized;

	normalized = AngleNormalize360( angle );
	if ( normalized > 180.0f ) {
		normalized -= 360.0f;
	}
	return normalized;
}

float AngleNormalize360Accurate( float angle ) {
	if ( angle < 0.0f ) {
		do {
			angle += 360.0f;
		} while ( angle < 0.0f );
	} else {
		while ( angle >= 360.0f ) {
			angle -= 360.0f;
		}
	}
	return angle;
}

float AngleNormalize180Accurate( float angle ) {
	if ( angle <= -180.0f ) {
		do {
			angle += 360.0f;
		} while ( angle <= -180.0f );
	} else {
		while ( angle > 180.0f ) {
			angle -= 360.0f;
		}
	}
	return angle;
}

float AngleDelta( float angle1, float angle2 ) {
	return AngleNormalize180( angle1 - angle2 );
}

float RadiusFromBounds( const vec3_t mins, const vec3_t maxs ) {
	int i;
	vec3_t corner;
	float a, b;

	for ( i = 0; i < 3; i++ ) {
		a = fabs( mins[i] );
		b = fabs( maxs[i] );
		corner[i] = a > b ? a : b;
	}
	return sqrt( Vec3Dot( corner, corner ) );
}

float RadiusFromBounds2D( const vec2_t mins, const vec2_t maxs )
{
	int i;
	vec2_t corner;
	float a, b;

	for ( i = 0; i < 2; i++ )
	{
		a = fabs( mins[i] );
		b = fabs( maxs[i] );
		corner[i] = a > b ? a : b;
	}
	return sqrt( corner[0] * corner[0] + corner[1] * corner[1] );
}

void ExtendBounds( vec3_t mins, vec3_t maxs, const vec3_t offset )
{
	if ( offset[0] > 0.0f )
		maxs[0] += offset[0];
	else
		mins[0] += offset[0];
	if ( offset[1] > 0.0f )
		maxs[1] += offset[1];
	else
		mins[1] += offset[1];
	if ( offset[2] > 0.0f )
		maxs[2] += offset[2];
	else
		mins[2] += offset[2];
}

void ExpandBoundsToWidth( vec3_t mins, vec3_t maxs )
{
	vec3_t size;
	float width;
	float diff;

	assert( maxs[0] >= mins[0] );
	assert( maxs[1] >= mins[1] );
	assert( maxs[2] >= mins[2] );
	Vec3Sub( maxs, mins, size );
	width = I_fmax( size[0], size[1] );
	if ( width > size[2] )
	{
		diff = (width - size[2]) * 0.5f;
		mins[2] -= diff;
		maxs[2] += diff;
	}
}

void ShrinkBoundsToHeight( vec3_t mins, vec3_t maxs )
{
	vec3_t size;
	float diff;

	assert( maxs[0] >= mins[0] );
	assert( maxs[1] >= mins[1] );
	assert( maxs[2] >= mins[2] );
	Vec3Sub( maxs, mins, size );
	if ( size[0] > size[2] )
	{
		diff = (size[0] - size[2]) * 0.5f;
		mins[0] += diff;
		maxs[0] -= diff;
	}
	if ( size[1] > size[2] )
	{
		diff = (size[1] - size[2]) * 0.5f;
		mins[1] += diff;
		maxs[1] -= diff;
	}
}

void ClearBounds2D( vec2_t mins, vec2_t maxs )
{
	// start with inverted bounds so that the first added point
	// becomes both the minimum and the maximum
	Vec2Set( mins, 131072.0f, 131072.0f );
	Vec2Set( maxs, -131072.0f, -131072.0f );
}

void AddPointToBounds2D( const vec2_t v, vec2_t mins, vec2_t maxs )
{
	if ( v[0] < mins[0] )
		mins[0] = v[0];
	if ( v[0] > maxs[0] )
		maxs[0] = v[0];
	if ( v[1] < mins[1] )
		mins[1] = v[1];
	if ( v[1] > maxs[1] )
		maxs[1] = v[1];
}

int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs )
{
	assert( v );
	assert( mins );
	assert( maxs );
	if ( v[0] < mins[0] || v[0] > maxs[0] )
		return 0;
	if ( v[1] < mins[1] || v[1] > maxs[1] )
		return 0;
	if ( v[2] < mins[2] || v[2] > maxs[2] )
		return 0;
	return 1;
}

int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs )
{
	assert( v );
	assert( mins );
	assert( maxs );
	if ( v[0] < mins[0] || v[0] > maxs[0] )
		return 0;
	if ( v[1] < mins[1] || v[1] > maxs[1] )
		return 0;
	return 1;
}

int BoundsOverlap( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1 )
{
	if ( mins0[0] > maxs1[0] || mins1[0] > maxs0[0] )
		return 0;
	if ( mins0[1] > maxs1[1] || mins1[1] > maxs0[1] )
		return 0;
	if ( mins0[2] > maxs1[2] || mins1[2] > maxs0[2] )
		return 0;
	return 1;
}

int BoundsOverlap2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1 )
{
	if ( mins0[0] > maxs1[0] || mins1[0] > maxs0[0] )
		return 0;
	if ( mins0[1] > maxs1[1] || mins1[1] > maxs0[1] )
		return 0;
	return 1;
}

int BoundsOverlapEpsilon( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1, float epsilon )
{
	if ( mins0[0] > maxs1[0] + epsilon || mins1[0] > maxs0[0] + epsilon )
		return 0;
	if ( mins0[1] > maxs1[1] + epsilon || mins1[1] > maxs0[1] + epsilon )
		return 0;
	if ( mins0[2] > maxs1[2] + epsilon || mins1[2] > maxs0[2] + epsilon )
		return 0;
	return 1;
}

int BoundsOverlapEpsilon2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1, float epsilon )
{
	if ( mins0[0] > maxs1[0] + epsilon || mins1[0] > maxs0[0] + epsilon )
		return 0;
	if ( mins0[1] > maxs1[1] + epsilon || mins1[1] > maxs0[1] + epsilon )
		return 0;
	return 1;
}

void ExpandBounds( const vec3_t mins, const vec3_t maxs, vec3_t outMins, vec3_t outMaxs ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		if ( outMins[i] > mins[i] ) {
			outMins[i] = mins[i];
		}
		if ( outMaxs[i] < maxs[i] ) {
			outMaxs[i] = maxs[i];
		}
	}
}

void ExpandBounds2D( const vec2_t mins, const vec2_t maxs, vec2_t outMins, vec2_t outMaxs )
{
	if ( outMins[0] > mins[0] )
		outMins[0] = mins[0];
	if ( outMaxs[0] < maxs[0] )
		outMaxs[0] = maxs[0];
	if ( outMins[1] > mins[1] )
		outMins[1] = mins[1];
	if ( outMaxs[1] < maxs[1] )
		outMaxs[1] = maxs[1];
}

void GetRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] )
{
	int i, j;
	int sign;

	for ( i = 0; i < 3; i++ )
	{
		outBounds[0][i] = origin[i];
		outBounds[1][i] = origin[i];
		for ( j = 0; j < 3; j++ )
		{
			sign = *(int *)&axis[j][i] < 0;
			outBounds[0][i] += bounds[sign][j] * axis[j][i];
			outBounds[1][i] += bounds[1 - sign][j] * axis[j][i];
		}
	}
}

void ExpandRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] )
{
	vec3_t rotated[2];

	GetRotatedBounds( bounds, origin, axis, rotated );
	ExpandBounds( rotated[0], rotated[1], outBounds[0], outBounds[1] );
}

void AxisClear( vec3_t axis[3] ) {
	axis[0][0] = 1;
	axis[0][1] = 0;
	axis[0][2] = 0;
	axis[1][0] = 0;
	axis[1][1] = 1;
	axis[1][2] = 0;
	axis[2][0] = 0;
	axis[2][1] = 0;
	axis[2][2] = 1;
}

void AxisCopy( vec3_t in[3], vec3_t out[3] ) {
	Vec3Copy( in[0], out[0] );
	Vec3Copy( in[1], out[1] );
	Vec3Copy( in[2], out[2] );
}

void AxisTranspose( const vec3_t in[3], vec3_t out[3] )
{
	assert( in != out );
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
}

void AxisTransformVector( const vec3_t axis[3], float x, float y, float z, vec3_t out )
{
	out[0] = x * axis[0][0] + y * axis[1][0] + z * axis[2][0];
	out[1] = x * axis[0][1] + y * axis[1][1] + z * axis[2][1];
	out[2] = x * axis[0][2] + y * axis[1][2] + z * axis[2][2];
}

int IntersectPlanes( const float *plane[3], vec3_t xyz )
{
	double t0, t1, t2;
	double determinant;

	t0 = plane[0][0] * (plane[1][1] * plane[2][2] - plane[1][2] * plane[2][1]);
	t1 = plane[1][0] * (plane[2][1] * plane[0][2] - plane[2][2] * plane[0][1]);
	t2 = plane[2][0] * (plane[0][1] * plane[1][2] - plane[0][2] * plane[1][1]);
	determinant = t2 + t1 + t0;
	if ( fabs( determinant ) < 0.001f )
		return 0;
	determinant = 1.0 / determinant;
	t0 = plane[0][3] * (plane[1][1] * plane[2][2] - plane[1][2] * plane[2][1]);
	t1 = plane[1][3] * (plane[2][1] * plane[0][2] - plane[2][2] * plane[0][1]);
	t2 = plane[2][3] * (plane[0][1] * plane[1][2] - plane[0][2] * plane[1][1]);
	xyz[0] = (t2 + t1 + t0) * determinant;
	t0 = plane[0][3] * (plane[1][2] * plane[2][0] - plane[1][0] * plane[2][2]);
	t1 = plane[1][3] * (plane[2][2] * plane[0][0] - plane[2][0] * plane[0][2]);
	t2 = plane[2][3] * (plane[0][2] * plane[1][0] - plane[0][0] * plane[1][2]);
	xyz[1] = (t2 + t1 + t0) * determinant;
	t0 = plane[0][3] * (plane[1][0] * plane[2][1] - plane[1][1] * plane[2][0]);
	t1 = plane[1][3] * (plane[2][0] * plane[0][1] - plane[2][1] * plane[0][0]);
	t2 = plane[2][3] * (plane[0][0] * plane[1][1] - plane[0][1] * plane[1][0]);
	xyz[2] = (t2 + t1 + t0) * determinant;
	return 1;
}

int ProjectedWindingSegmentFractionToEdge( const vec3_t verts[], int vertCount, int x, int y, const vec3_t point, const vec3_t centroid, float *fracToEdge )
{
	int vertIndex;
	int vertIndexPrev;
	vec2_t edgeNormal;
	vec2_t pointDelta;
	vec2_t centroidDelta;
	float projectionDist;
	float centroidDist;
	float fraction;
	float minFrac;
	int outside;

	minFrac = FLT_MAX;
	outside = 0;
	vertIndexPrev = vertCount - 1;
	for ( vertIndex = 0; vertIndex < vertCount; vertIndexPrev = vertIndex++ )
	{
		edgeNormal[0] = verts[vertIndex][y] - verts[vertIndexPrev][y];
		edgeNormal[1] = verts[vertIndexPrev][x] - verts[vertIndex][x];
		pointDelta[0] = point[x] - verts[vertIndexPrev][x];
		pointDelta[1] = point[y] - verts[vertIndexPrev][y];
		projectionDist = Vec2Dot( pointDelta, edgeNormal );
		if ( projectionDist < 0.0f )
		{
			centroidDelta[0] = centroid[x] - verts[vertIndexPrev][x];
			centroidDelta[1] = centroid[y] - verts[vertIndexPrev][y];
			centroidDist = Vec2Dot( centroidDelta, edgeNormal );
			if ( centroidDist < 0.0f )
				continue;
			fraction = centroidDist / (centroidDist - projectionDist);
			minFrac = I_fmin( fraction, minFrac );
			outside = 1;
		}
	}
	*fracToEdge = minFrac;
	return outside;
}

int WindingContainsCoplanarPoint( const vec3_t *points, int pointCount, const vec3_t normal, const vec3_t pt )
{
	int xCoord, yCoord;
	int pointIndex;
	int prevIndex;
	vec2_t edge;
	vec2_t delta;
	float dot;

	Vec3ProjectionCoords( normal, &xCoord, &yCoord );
	prevIndex = pointCount - 1;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		edge[0] = points[pointIndex][yCoord] - points[prevIndex][yCoord];
		edge[1] = points[prevIndex][xCoord] - points[pointIndex][xCoord];
		delta[0] = pt[xCoord] - points[prevIndex][xCoord];
		delta[1] = pt[yCoord] - points[prevIndex][yCoord];
		dot = Vec2Dot( delta, edge );
		if ( dot < 0.0f )
			return 0;
		prevIndex = pointIndex;
	}
	return 1;
}

void ProjectPointOnPlane( const vec3_t p, const vec3_t normal, vec3_t dst )
{
	assertMsg( Vec3IsNormalized( normal ), va( "%g %g %g", normal[0], normal[1], normal[2] ) );
	Vec3Mad( p, -Vec3Dot( p, normal ), normal, dst );
}

void SetPlaneSignbits( cplane_t *out ) {
	byte bits;
	int j;

	bits = 0;
	for ( j = 0; j < 3; j++ ) {
		if ( out->normal[j] < 0 ) {
			bits |= 1 << j;
		}
	}
	out->signbits = bits;
}

int IsPosInsideArc( const vec3_t pos, float posRadius, const vec3_t arcOrigin, float arcRadius, float arcAngle0, float arcAngle1, float arcHalfHeight )
{
	vec3_t delta;
	float dist;
	float deltaRadius;
	float yaw;
	float angle;

	assert( pos );
	assert( arcOrigin );
	Vec3Sub( pos, arcOrigin, delta );
	dist = Vec2Normalize( delta );
	deltaRadius = dist - posRadius;
	if ( deltaRadius * deltaRadius > arcRadius * arcRadius )
		return 0;
	if ( pos[2] < arcOrigin[2] - arcHalfHeight || pos[2] > arcOrigin[2] + arcHalfHeight )
		return 0;
	yaw = vectoyaw( delta );
	angle = AngleNormalize360( yaw );
	if ( arcAngle0 < arcAngle1 )
		return angle < arcAngle1 && angle > arcAngle0;
	return angle < arcAngle1 || angle > arcAngle0;
}

int BoxDistSqrdExceeds( const vec3_t absmin, const vec3_t absmax, const vec3_t org, float fogOpaqueDistSqrd )
{
	vec3_t toBack;
	vec3_t toFront;
	float distSqrd;
	float backSqrd;
	float frontSqrd;
	float minSqrd;
	int i;

	distSqrd = 0.0f;
	Vec3Sub( absmin, org, toBack );
	Vec3Sub( absmax, org, toFront );
	for ( i = 0; i < 3; i++ )
	{
		if ( toFront[i] * toBack[i] <= 0.0f )
			continue;
		backSqrd = toBack[i] * toBack[i];
		frontSqrd = toFront[i] * toFront[i];
		minSqrd = frontSqrd < backSqrd ? frontSqrd : backSqrd;
		distSqrd += minSqrd;
	}
	return distSqrd > fogOpaqueDistSqrd;
}

vec_t Q_rint (vec_t in)
{
	return floor (in + 0.5f);
}

vec_t ColorNormalize( const vec3_t in, vec3_t out ) {
	float	max, scale;

	max = in[0];
	if (in[1] > max)
		max = in[1];
	if (in[2] > max)
		max = in[2];

	if (max == 0) {
		out[0] = out[1] = out[2] = 1.0;
		return 0;
	}

	scale = 1.0f / max;

	Vec3Scale(in, scale, out);

	return max;
}

void Rand_Init( int seed ) {
	com_randSeed = seed;
}

float flrand( float lo, float hi ) {
	float value;

	com_randSeed = 214013 * com_randSeed + 2531011;
	value = (unsigned)com_randSeed >> 17;
	value = ( hi - lo ) * value / 32768.0f + lo;
	return value;
}

int irand( int lo, int hi ) {
	com_randSeed = 214013 * com_randSeed + 2531011;
	return ( (int)( (unsigned)com_randSeed >> 17 ) * ( hi - lo ) >> 15 ) + lo;
}

void MatrixTransformVectorQuatTrans( const vec3_t in, const DObjAnimMat *mat, vec3_t out )
{
	LocalMatrixTransformVectorQuatTrans( in, mat, out );
}

float FudgeFloat( float value, int fudge, int bits )
{
	int mask;
	int low;

	mask = 1 << bits;
	low = *(int *)&value & (mask - 1);
	if ( low <= fudge )
		*(int *)&value -= low;
	else if ( mask - low <= fudge )
		*(int *)&value += mask - low;
	return value;
}

float LinearTrackAngle( float tgt, float cur, float rate, float deltaTime )
{
	float angle;

	while ( tgt - cur > 180.0f )
		tgt -= 360.0f;
	while ( tgt - cur < -180.0f )
		tgt += 360.0f;
	angle = LinearTrack( tgt, cur, rate, deltaTime );
	return AngleNormalize180( angle );
}

float DiffTrackAngle( float tgt, float cur, float rate, float deltaTime )
{
	float angle;

	while ( tgt - cur > 180.0f )
		tgt -= 360.0f;
	while ( tgt - cur < -180.0f )
		tgt += 360.0f;
	angle = DiffTrack( tgt, cur, rate, deltaTime );
	return AngleNormalize180( angle );
}

float PitchForYawOnNormal( const float fYaw, const vec3_t normal ) {
    float angle, s, c;
    assert( normal[0] || normal[1] || normal[2] );
    angle = fYaw * (M_PI / 180.0f);
    s = sin( angle );
    c = sin( angle );
    if ( normal[2] == 0.0f ) return 270.0f;
    return (float)atan( (normal[0] * c + normal[1] * s) / normal[2] ) * (180.0f / M_PI);
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime 64-bit shift helper linked. */
__int64 Com_Int64ShiftRight( __int64 value, int shift ) {
    return value >> shift;
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the runtime 64-bit multiply helper linked. */
__int64 Com_Int64Multiply( __int64 a, __int64 b ) {
    return a * b;
}
