/* Tangent space generation for strided model vertex streams. */
#include <windows.h>
#include <math.h>
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../xconverter/com_vector.h"
#include "tangent_math.h"
#include "tangentspace.h"

static float *TangentSpace_Vertex( float *base, int stride, int index ) {
    return (float *)( (char *)base + stride * index );
}

static void TangentSpace_AddWeighted( const vec3_t dir, float weight, float *base, int stride, int index ) {
	float *v;

	v = TangentSpace_Vertex( base, stride, index );
	Vec3Mad( v, weight, dir, v );
}

void TangentSpace_TriangleTangents( const float *xyz0, const float *xyz1, const float *xyz2,
	const float *st0, const float *st1, const float *st2, vec3_t tangent, vec3_t binormal ) {
	float	ds1, dt1, ds2, dt2, edge1, edge2;
	int		k;
	ds1 = st1[0] - st0[0];
	ds2 = st2[0] - st0[0];
	dt1 = st1[1] - st0[1];
	dt2 = st2[1] - st0[1];
	if ( ds1 * dt2 < ds2 * dt1 ) {
		for ( k = 0; k < 3; k++ ) {
			edge1 = xyz1[k] - xyz0[k];
			edge2 = xyz2[k] - xyz0[k];
			tangent[k] = edge2 * dt1 - edge1 * dt2;
			binormal[k] = edge1 * ds2 - edge2 * ds1;
		}
	} else {
		for ( k = 0; k < 3; k++ ) {
			edge1 = xyz1[k] - xyz0[k];
			edge2 = xyz2[k] - xyz0[k];
			tangent[k] = edge1 * dt2 - edge2 * dt1;
			binormal[k] = edge2 * ds1 - edge1 * ds2;
		}
	}
	Vec3Normalize( tangent );
	Vec3Normalize( binormal );
}

static void TangentSpace_CalcTriangleTangents( const TangentSpaceSources *sources, int i0, int i1, int i2, vec3_t tangent,
	vec3_t binormal ) {
	TangentSpace_TriangleTangents( TangentSpace_Vertex( sources->xyz, sources->xyzStride, i0 ), TangentSpace_Vertex( sources->xyz, sources->xyzStride, i1 ),
		TangentSpace_Vertex( sources->xyz, sources->xyzStride, i2 ), TangentSpace_Vertex( sources->st, sources->stStride, i0 ),
		TangentSpace_Vertex( sources->st, sources->stStride, i1 ), TangentSpace_Vertex( sources->st, sources->stStride, i2 ),
		tangent, binormal );
}

static float TangentSpace_AngleBetween( const vec3_t a, const vec3_t b ) {
	float	cosine;
	cosine = DotProduct( a, b );
	if ( cosine <= -1.0f ) {
		return -3.14159265f;
	}
	if ( cosine >= 1.0f ) {
		return 3.14159265f;
	}
	return acos( cosine );
}

static void TangentSpace_CornerAngles( const TangentSpaceSources *sources, int i0, int i1, int i2, vec3_t angles ) {
	vec3_t	edge20, edge12, edge01;
	const float	*xyz0, *xyz1, *xyz2;
	xyz0 = TangentSpace_Vertex( sources->xyz, sources->xyzStride, i0 );
	xyz1 = TangentSpace_Vertex( sources->xyz, sources->xyzStride, i1 );
	xyz2 = TangentSpace_Vertex( sources->xyz, sources->xyzStride, i2 );
	Vec3Sub( xyz0, xyz1, edge01 );
	Vec3Sub( xyz1, xyz2, edge12 );
	Vec3Sub( xyz2, xyz0, edge20 );
	Vec3Normalize( edge01 );
	Vec3Normalize( edge12 );
	Vec3Normalize( edge20 );
	angles[0] = TangentSpace_AngleBetween( edge20, edge01 );
	angles[1] = TangentSpace_AngleBetween( edge01, edge12 );
	angles[2] = TangentSpace_AngleBetween( edge12, edge20 );
}

void CalculateTangentSpace( const TangentSpaceSources *sources, int vertCount, const unsigned short *indices,
	int indexCount ) {
	vec3_t	triTangent, triBinormal, faceAngles;
	float	span[MAX_TANGENT_SPACE_VERTS];
	float	*tangent, *binormal;
	const float	*normal;
	int		vertIndex;
	int		index;

	assert( sources );
	assert( indices );
	assert( vertCount <= MAX_TANGENT_SPACE_VERTS );

	for ( vertIndex = 0; vertIndex < vertCount; vertIndex++ ) {
		Vec3Clear( TangentSpace_Vertex( sources->tangent, sources->tangentStride, vertIndex ) );
		Vec3Clear( TangentSpace_Vertex( sources->binormal, sources->binormalStride, vertIndex ) );
	}
	memset( span, 0, vertCount * sizeof( span[0] ) );

	for ( index = 0; index < indexCount; index += 3 ) {
		int i0 = indices[index + 0];
		int i1 = indices[index + 1];
		int i2 = indices[index + 2];
		assert( i0 >= 0 && i0 < vertCount );
		assert( i1 >= 0 && i1 < vertCount );
		assert( i2 >= 0 && i2 < vertCount );

		TangentSpace_CalcTriangleTangents( sources, i0, i1, i2, triTangent, triBinormal );

		TangentSpace_CornerAngles( sources, i0, i1, i2, faceAngles );

		TangentSpace_AddWeighted( triTangent, faceAngles[0], sources->tangent, sources->tangentStride, i0 );
		TangentSpace_AddWeighted( triTangent, faceAngles[1], sources->tangent, sources->tangentStride, i1 );
		TangentSpace_AddWeighted( triTangent, faceAngles[2], sources->tangent, sources->tangentStride, i2 );
		TangentSpace_AddWeighted( triBinormal, faceAngles[0], sources->binormal, sources->binormalStride, i0 );
		TangentSpace_AddWeighted( triBinormal, faceAngles[1], sources->binormal, sources->binormalStride, i1 );
		TangentSpace_AddWeighted( triBinormal, faceAngles[2], sources->binormal, sources->binormalStride, i2 );

	}

	tangent = sources->tangent;
	binormal = sources->binormal;
	normal = sources->normal;
	for ( vertIndex = 0; vertIndex < vertCount; vertIndex++ ) {
		// make the tangent perpendicular to the normal
		Vec3Mad( tangent, -Vec3Dot( tangent, normal ), normal, tangent );
		if ( Vec3Normalize( tangent ) < 0.001f ) {
			Vec3Cross( binormal, normal, tangent );
			if ( Vec3Normalize( tangent ) < 0.001f ) {
				PerpendicularVector( normal, tangent );
			}
		}

		// the binormal completes the frame, keeping the side of the accumulated one
		Vec3Cross( normal, tangent, triBinormal );
		if ( Vec3Dot( triBinormal, binormal ) < 0.0 ) {
			Vec3Negate( triBinormal, binormal );
		} else {
			Vec3Copy( triBinormal, binormal );
		}
		tangent = (float *)( (char *)tangent + sources->tangentStride );
		binormal = (float *)( (char *)binormal + sources->binormalStride );
		normal = (const float *)( (const char *)normal + sources->normalStride );
	}
}
