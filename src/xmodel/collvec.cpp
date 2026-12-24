/*
===========================================================================
Call of Duty: World at War converter tools.

===========================================================================
*/

// Texture vectors of a collision triangle (common/collvec.cpp).

#include <windows.h>
#include "../universal/assertive.h"
#include "../universal/q_shared.h"

/*
=============
CollVec_ComputePlane
=============
*/
static void CollVec_ComputePlane( const float *dirA, const float *dirB, const float *start, const float *opposite, const float *end, float *plane ) {
	double normal[3];
	double dist;
	double scale;
	double invScale;

	normal[0] = dirB[2] * dirA[1] - dirA[2] * dirB[1];
	normal[1] = dirA[2] * dirB[0] - dirA[0] * dirB[2];
	normal[2] = dirA[0] * dirB[1] - dirB[0] * dirA[1];
	dist = ( ( start[0] + end[0] ) * normal[0] + ( start[1] + end[1] ) * normal[1] + ( start[2] + end[2] ) * normal[2] ) * 0.5;
	scale = opposite[0] * normal[0] + opposite[1] * normal[1] + opposite[2] * normal[2] - dist;
	assertWithDouble( scale > 0, scale );
	invScale = 1.0 / scale;
	plane[0] = normal[0] * invScale;
	plane[1] = normal[1] * invScale;
	plane[2] = normal[2] * invScale;
	plane[3] = dist * invScale;
}

/*
=============
CollVec_ComputeTrianglePlanes
=============
*/
void CollVec_ComputeTrianglePlanes( const float *p0, const float *p1, const float *p2, float *normal, float *plane1, float *plane2 ) {
	float edge1[3], edge2[3];

	edge1[0] = p1[0] - p0[0];
	edge1[1] = p1[1] - p0[1];
	edge1[2] = p1[2] - p0[2];
	edge2[0] = p2[0] - p0[0];
	edge2[1] = p2[1] - p0[1];
	edge2[2] = p2[2] - p0[2];
	CollVec_ComputePlane( normal, edge2, p0, p1, p2, plane1 );
	CollVec_ComputePlane( edge1, normal, p0, p2, p1, plane2 );
}
