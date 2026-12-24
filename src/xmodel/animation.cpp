// Animation packing and file output.
/*
===========================================================================
Call of Duty: World at War converter tools.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/
// Animation export and frame reduction.
#include <math.h>
#include "../universal/assertive.h"
#include "../universal/q_shared.h"
#include "../universal/com_math.h"
#include "../xconverter/com_vector.h"
#include "../xconverter/xanim.h"
#include <float.h>
static inline void WriteByte( FILE *file, int value ) {
    unsigned char b = (unsigned char)value;
    assert( b == value );
    SafeWrite( file, &b, sizeof( b ) );
}

static inline void WriteUnsignedShort( FILE *file, int value ) {
    unsigned short s = (unsigned short)value;
    assert( s == value );
    SafeWrite( file, &s, sizeof( s ) );
}

void MatrixToQuat( float axis[3][3], float quat[4] ) {
	AxisToQuat( axis, quat );
	if ( quat[3] < 0 ) {
		quat[0] *= -1;
		quat[1] *= -1;
		quat[2] *= -1;
		quat[3] *= -1;
	}
}
/*
=============
Quaternion packing

Packs floating point quaternions for the animation file.
Animation keys are stored as four signed 16 bit values per quaternion.
The quaternion is first flipped so that w is not negative, then scaled
to a length of 32767 and rounded to the nearest integer. For the full
quaternion only x, y and z are range checked: w is rebuilt from the
other three components so the packed value stays on the unit sphere.
The two component variant is used for yaw only rotations where
just x and y are written. Both variants assert that every packed
value fits into a short before it is stored.
=============
*/
/*
=============
QuatToShort
=============
*/
static void QuatToShort( float *quat, short *iQuat ) {
	float q[4];
	float S;
	int iQ[4];
	int w, k;
	Vec4Copy( quat, q );
	if ( q[3] < 0 ) {
		q[0] = -q[0];
		q[1] = -q[1];
		q[2] = -q[2];
		q[3] = -q[3];
	}
	S = Vec4LengthSq( q );
	assert( S );
	S = 32767.0f / sqrt( S );

	for ( k = 0; k < 3; k++ ) {
		iQ[k] = (int)floor( S * q[k] + 0.5f );

		assert( iQ[k] == (short) iQ[k] );
		iQuat[k] = (short) iQ[k];
	}

	w = 32767 * 32767 - iQ[0] * iQ[0] - iQ[1] * iQ[1] - iQ[2] * iQ[2];
	if ( w > 0 ) iQ[3] = (int)floor( sqrt( (float)w ) + 0.5f );
	else iQ[3] = 0;

	assert( iQ[3] == (short) iQ[3] );
	iQuat[3] = (short) iQ[3];

}
/*
=============
QuatToShort2
=============
*/
static void QuatToShort2( float *quat, short *iQuat ) {
	float S;
	int iQ, i;
	S = quat[0] * quat[0] + quat[1] * quat[1];
	assert( S );
	S = 32767.0f / sqrt( S );

	for ( i = 0; i < 2; i++ ) {
		iQ = (int)floor( S * quat[i] + 0.5f );

		assert( iQ == (short) iQ );
		iQuat[i] = (short) iQ;
	}
}
#include <stdlib.h>
#include <sys/stat.h>
#include <math.h>
#include <malloc.h>
#include <limits.h>
#include <float.h>
#include "../convert_value.h"
#include "skelmodel.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../xconverter/model_byteorder.h"
#include "../xconverter/com_vector.h"

#define LittleFloatWrite LittleFloatWrite_Util

extern ThreadLocal<CollModel> collmodel;

/* Dead-code reconstruction (not original source): unreferenced; instantiates CollModel::Set before the writers. */
static void SetCollModel( CollModel *cm ) {
	collmodel.Set( cm );
}

/*
=============
SkelModel::WriteColor
=============
*/
inline void SkelModel::WriteColor( const unsigned char *color ) {
    unsigned char out[4];
    out[2] = color[0];
    out[1] = color[1];
    out[0] = color[2];
    out[3] = color[3];
    SafeWrite( file, out, sizeof( out ) );
}

/*
=============
MatrixToQuat
=============
*/

/*
=============
QuatToShort
=============
*/

/*
=============
SkelModel::WriteQuat
=============
*/
void SkelModel::WriteQuat( const short *q ) {
	short s[3];

	s[0] = q[0];
	s[1] = q[1];
	s[2] = q[2];
	if ( q[3] < 0 ) {
		s[0] = -s[0];
		s[1] = -s[1];
		s[2] = -s[2];
	}
	SafeWrite( file, s, sizeof( s ) );
}

/*
=============
SkelModel::WriteBlend
=============
*/
void SkelModel::WriteBlend( const Blend *blend, const vec3_t offset ) {
	short sBone;

	assert( blend->bone == (short) blend->bone );
	sBone = LittleShort( (short)blend->bone );
	SafeWrite( file, &sBone, 2 );
	WriteVec3( offset );
}

/*
=============
SkelModel::CopyFile
=============
*/
void SkelModel::CopyFile( const char *srcFilename, const char *destFilename ) {
	FILE *src, *dest;
	long size;
	char *buffer;
	LPVOID message;

	src = fopen( srcFilename, "rb" );
	if ( !src ) {
		FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), (LPTSTR)&message, 0, NULL );
		fclose( file );
		Error( "could not open source file '%s', reason: '%s'", srcFilename, message );
		return;
	}
	fseek( src, 0, SEEK_END );
	size = ftell( src );
	fseek( src, 0, SEEK_SET );
	buffer = (char *)malloc( size );
	if ( fread( buffer, 1, size, src ) != size ) {
		fclose( file );
		Error( "Short read in SkelModel::CopyFile" );
		return;
	}
	fclose( src );

	dest = fopen( destFilename, "wb" );
	if ( !dest ) {
		FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), (LPTSTR)&message, 0, NULL );
		free( buffer );
		fclose( file );
		Error( "could not open destination file '%s', reason: '%s'", destFilename, message );
		return;
	}
	if ( fwrite( buffer, 1, size, dest ) != size ) {
		fclose( file );
		Error( "Short write in SkelModel::CopyFile" );
		return;
	}
	fclose( dest );
	free( buffer );
}

/*
=============
SkelModel::ImageLanguage

Resolve the optional language component between the first and last dot.
=============
*/
const char *SkelModel::ImageLanguage( const char *filename, int *language ) {
	const char *languages[] = {
		"english", "french", "german", "italian", "spanish", "british", "russian", "polish",
		"korean", "taiwanese", "japanese", "chinese", "thai", "leet"
	};
	const char *first, *last;
	int i, length;

	*language = 0;
	last = strrchr( filename, '.' );
	first = strchr( filename, '.' );
	if ( !last || !first ) {
		return 0;
	}
	if ( last == first ) {
		return languages[0];
	}
	filename = first + 1;
	length = last - filename;
	if ( length < 1 ) {
		return languages[0];
	}
	for ( i = 0; i < 14; i++ ) {
		if ( strlen( languages[i] ) == length && !_strnicmp( languages[i], filename, length ) ) {
			*language = i;
			return languages[i];
		}
	}
	return 0;
}

/*
=============
SkelModel::StripImageLanguage
=============
*/
char *SkelModel::StripImageLanguage( const char *filename ) {
	static char stripped[MAX_SKIN_LEN];
	const char *first, *last;

	last = strrchr( filename, '.' );
	first = strchr( filename, '.' );
	if ( !last || !first || last == first ) {
		strcpy( stripped, filename );
		return stripped;
	}
	strncpy( stripped, filename, first - filename );
	stripped[first - filename] = 0;
	strcat( stripped, last );
	return stripped;
}

/*
=============
SkelModel::QuantizeBlendWeights

Splits the weight of a vertex into a main byte weight and 16 bit minor weights that sum to 0x10000.
=============
*/
void SkelModel::QuantizeBlendWeights( float mainWeight, const float *minorWeights, int minorWeightCount, unsigned char *mainWeightByte, unsigned short *minorWeightShorts ) {
	int adjustedMinorWeights[MAX_VERT_BLENDS];
	int intWeight, totalWeight, remainder, minorWeightIndex, quotient;
	unsigned char byteWeight;

	assert( mainWeight >= 0 );
	assert( mainWeight <= 1.0f );
	assert( minorWeightCount > 0 );

	intWeight = (int)( mainWeight * 256.0f );
	assertWithInt( intWeight <= 0xFF && intWeight >= 0, intWeight );
	byteWeight = (unsigned char)intWeight;
	totalWeight = intWeight << 8;
	assertWithInt( totalWeight <= 0xFFFF && totalWeight >= 0, totalWeight );

	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		adjustedMinorWeights[minorWeightIndex] = (int)( minorWeights[minorWeightIndex] * 65536.0f );
		assertWithInt( adjustedMinorWeights[minorWeightIndex] <= 0xFFFF && adjustedMinorWeights[minorWeightIndex] >= 0, adjustedMinorWeights[minorWeightIndex] );
		totalWeight += adjustedMinorWeights[minorWeightIndex];
	}

	remainder = 0x10000 - totalWeight;
	while ( remainder > 0xFF ) {
		if ( byteWeight == 0xFF ) {
			break;
		}
		remainder -= 0x100;
		byteWeight++;
	}
	while ( remainder < -0xFF ) {
		if ( byteWeight == 0 ) {
			break;
		}
		remainder += 0x100;
		byteWeight--;
	}
	assertWithInt( abs( remainder ) <= 0xFF && abs( remainder ) >= 0, remainder );

	quotient = 0;
	if ( remainder > 0 ) {
		if ( remainder >= minorWeightCount ) {
			quotient = remainder / minorWeightCount;
			remainder -= quotient * minorWeightCount;
		}
		for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
			adjustedMinorWeights[minorWeightIndex] += quotient;
			if ( remainder ) {
				adjustedMinorWeights[minorWeightIndex]++;
				remainder--;
			}
		}
	} else if ( remainder < 0 ) {
		if ( -remainder >= minorWeightCount ) {
			quotient = remainder / minorWeightCount;
			remainder += quotient * minorWeightCount;
		}
		for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
			adjustedMinorWeights[minorWeightIndex] -= quotient;
			if ( remainder < 0 ) {
				adjustedMinorWeights[minorWeightIndex]--;
				remainder++;
			}
		}
	}

	totalWeight = byteWeight * 256;
	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		totalWeight += adjustedMinorWeights[minorWeightIndex];
	}
	assert( totalWeight == 0x10000 );

	*mainWeightByte = byteWeight;
	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		minorWeightShorts[minorWeightIndex] = (unsigned short)adjustedMinorWeights[minorWeightIndex];
	}
}

// Write the index list, vertex attributes and bone blends for one surface.
/*
=============
SkelModel::WriteSurface
=============
*/
int TriangleBone( const ModelVert *verts, int v0, int v1, int v2 );
unsigned int Com_BlockChecksumKey32( const void *buffer, unsigned int length, unsigned int crc );

static ThreadLocal<ModelSurface> sortSurface;
static ThreadLocal<const ModelVert> sortModelVerts;

static int CompareRigidSurfaceVertices( const void *a, const void *b ) {
    int index0 = *(const unsigned short *)a;
    int index1 = *(const unsigned short *)b;
    int vertIndex0 = (*sortSurface).verts[index0].index;
    int vertIndex1 = (*sortSurface).verts[index1].index;
    int deformingOnly0 = (*sortSurface).verts[index0].deformingOnly;
    int difference = deformingOnly0 - (*sortSurface).verts[index1].deformingOnly;
    if ( difference ) return difference;
    if ( !deformingOnly0 ) {
        difference = sortModelVerts[vertIndex0].blend[0].bone - sortModelVerts[vertIndex1].blend[0].bone;
        if ( difference ) return difference;
    }
    return index0 - index1;
}

static int CompareDeformingSurfaceVertices( const void *a, const void *b ) {
    int index0 = *(const unsigned short *)a;
    int index1 = *(const unsigned short *)b;
    int vertIndex0 = (*sortSurface).verts[index0].index;
    int vertIndex1 = (*sortSurface).verts[index1].index;
    int difference = sortModelVerts[vertIndex0].numbones - sortModelVerts[vertIndex1].numbones;
    if ( difference ) return difference;
    return index0 - index1;
}

static int CompareSurfaceTriangles( const void *a, const void *b ) {
    const SurfTri *tri0 = (const SurfTri *)a;
    const SurfTri *tri1 = (const SurfTri *)b;
    int boneIndex0 = tri0->boneIndex;
    int boneIndex1 = tri1->boneIndex;
    int deforming0 = boneIndex0 < 0;
    int deforming1 = boneIndex1 < 0;
    int difference = deforming0 - deforming1;
    if ( difference ) return difference;
    if ( !deforming0 ) {
        difference = boneIndex0 - boneIndex1;
        if ( difference ) return difference;
    }
    return tri0->originalIndex - tri1->originalIndex;
}

static void OptimizeSurfaceGroup( int totalTris, int numtris, SurfTri *tris,
    int numverts, SurfVert *verts, int firstTri, int firstVert ) {
    SurfVert *groupVerts = &verts[firstVert];
    SurfTri *groupTris = &tris[firstTri];
    unsigned short *indices = new unsigned short[numtris * 3];
    int i;
    for ( i = 0; i < numtris; i++ ) {
        unsigned short *currentIndices = &indices[i * 3];
        currentIndices[0] = groupTris[i].index[0] - firstVert;
        currentIndices[1] = groupTris[i].index[1] - firstVert;
        currentIndices[2] = groupTris[i].index[2] - firstVert;
        assert( currentIndices[0] != currentIndices[1] && currentIndices[0] != currentIndices[2] && currentIndices[1] != currentIndices[2] );
    }
    unsigned long *faceRemap = new unsigned long[numtris];
    D3DXOptimizeFaces( indices, numtris, numverts, FALSE, faceRemap );
    unsigned short *sortedIndices = new unsigned short[numtris * 3];
    int *boneIndices = new int[numtris];
    for ( i = 0; i < numtris; i++ ) {
        sortedIndices[i * 3] = indices[faceRemap[i] * 3];
        sortedIndices[i * 3 + 1] = indices[faceRemap[i] * 3 + 1];
        sortedIndices[i * 3 + 2] = indices[faceRemap[i] * 3 + 2];
        boneIndices[i] = groupTris[faceRemap[i]].boneIndex;
    }
    delete[] faceRemap;
    delete[] indices;
    for ( i = 0; i < numtris; i++ ) {
        groupTris[i].index[0] = sortedIndices[i * 3] + firstVert;
        groupTris[i].index[1] = sortedIndices[i * 3 + 1] + firstVert;
        groupTris[i].index[2] = sortedIndices[i * 3 + 2] + firstVert;
        groupTris[i].boneIndex = boneIndices[i];
    }
    unsigned long *vertexRemap = new unsigned long[numverts];
    D3DXOptimizeVertices( sortedIndices, numtris, numverts, FALSE, vertexRemap );
    int *old2new = new int[numverts];
    for ( i = 0; i < numverts; i++ ) old2new[vertexRemap[i]] = i + firstVert;
    for ( i = 0; i < totalTris; i++ ) {
        if ( tris[i].index[0] >= firstVert && tris[i].index[0] < firstVert + numverts ) {
            tris[i].index[0] = old2new[tris[i].index[0] - firstVert];
        }
        if ( tris[i].index[1] >= firstVert && tris[i].index[1] < firstVert + numverts ) {
            tris[i].index[1] = old2new[tris[i].index[1] - firstVert];
        }
        if ( tris[i].index[2] >= firstVert && tris[i].index[2] < firstVert + numverts ) {
            tris[i].index[2] = old2new[tris[i].index[2] - firstVert];
        }
    }
    delete[] old2new;
    delete[] boneIndices;
    delete[] sortedIndices;
    SurfVert *sortedVerts = new SurfVert[numverts];
    for ( i = 0; i < numverts; i++ ) sortedVerts[i] = groupVerts[vertexRemap[i]];
    delete[] vertexRemap;
    memcpy( groupVerts, sortedVerts, numverts * sizeof( SurfVert ) );
    delete[] sortedVerts;
}

void SkelModel::WriteRigidSurface( ModelSurface *surf, bool collisionLod, int boneIndex ) {
    ModelSurface oldSurf = *surf;
    int *oldBoneIndices = new int[model.numverts];
    int *old2newVerts = new int[oldSurf.numverts];
    surf->tris = new SurfTri[oldSurf.numtris];
    surf->verts = new SurfVert[oldSurf.numverts];
    surf->maxnumtris = oldSurf.numtris;
    surf->maxnumverts = oldSurf.numverts;
    surf->numverts = 0;
    surf->numtris = 0;
    surf->boneIndex = 0;
    int oldNumbones = model.numbones;
    model.numbones = 1;
    BonePose oldRootPose = model.poses->bones[0];
    assert( boneIndex > 0 && boneIndex < oldNumbones );
    model.poses->bones[0] = model.poses->bones[boneIndex];
    for ( int i = 0; i < model.numverts; i++ ) {
        oldBoneIndices[i] = model.verts[i].blend[0].bone;
        model.verts[i].blend[0].bone = 0;
    }
    for ( int vertIndex = 0; vertIndex < oldSurf.numverts; vertIndex++ ) {
        assert( oldSurf.verts[vertIndex].bone != -1 );
        if ( oldSurf.verts[vertIndex].bone == boneIndex ) {
            int newVertIndex = surf->numverts;
            old2newVerts[vertIndex] = newVertIndex;
            surf->verts[newVertIndex] = oldSurf.verts[vertIndex];
            surf->verts[newVertIndex].bone = 0;
            surf->numverts++;
        } else {
            old2newVerts[vertIndex] = -1;
        }
    }
    for ( int triIndex = 0; triIndex < oldSurf.numtris; triIndex++ ) {
        const SurfTri &oldTri = oldSurf.tris[triIndex];
        if ( old2newVerts[oldTri.index[0]] == -1 ) continue;
        assert( old2newVerts[oldTri.index[1]] != -1 );
        assert( old2newVerts[oldTri.index[2]] != -1 );
        surf->tris[surf->numtris].index[0] = old2newVerts[oldTri.index[0]];
        surf->tris[surf->numtris].index[1] = old2newVerts[oldTri.index[1]];
        surf->tris[surf->numtris].index[2] = old2newVerts[oldTri.index[2]];
        surf->numtris++;
    }
    WriteSurface( surf, collisionLod );
    for ( int i = 0; i < model.numverts; i++ ) {
        model.verts[i].blend[0].bone = oldBoneIndices[i];
    }
    delete[] oldBoneIndices;
    delete[] surf->tris;
    delete[] surf->verts;
    delete[] old2newVerts;
    model.numbones = oldNumbones;
    model.poses->bones[0] = oldRootPose;
    *surf = oldSurf;
}

static void CheckSurfaceHasTriangles( const ModelSurface *surf, FILE *file, const char *imageName ) {
    if ( !surf->numtris ) {
        fclose( file );
        Error( "surface '%s' has no tris\n", imageName );
    }
}

/*
=============
CountSurfaceTriangles

Dead-code reconstruction (not original source): unreferenced triangle and
vertex counters retained next to the other surface triangle helpers.
=============
*/
int CountSurfaceTriangles( ModelSurface *surf, int boneIndex ) {
    int numtris;
    if ( boneIndex == -1 ) return surf->numtris;
    numtris = 0;
    for ( int i = 0; i < surf->numtris; i++ ) {
        const SurfTri &tri = surf->tris[i];
        assert( surf->verts[tri.index[0]].bone == surf->verts[tri.index[1]].bone && surf->verts[tri.index[1]].bone == surf->verts[tri.index[2]].bone );
        if ( surf->verts[tri.index[0]].bone == boneIndex ) numtris++;
    }
    return numtris;
}

int CountModelTriangles( ModelData *model, int boneIndex ) {
    assert( model );
    int numtris = 0;
    ModelSurface *surf = model->surfaces;
    for ( int i = 0; i < model->numsurfaces; i++, surf++ ) {
        numtris += CountSurfaceTriangles( surf, boneIndex );
    }
    if ( boneIndex == -1 ) {
        assertMsg( model->numfaces == numtris + model->unusedFaces, va( "%i != %i + %i", model->numfaces, numtris, model->unusedFaces ) );
    }
    return numtris;
}

int CountSurfaceVertices( ModelSurface *surf, int boneIndex ) {
    int numverts;
    if ( boneIndex == -1 ) return surf->numverts;
    numverts = 0;
    for ( int i = 0; i < surf->numtris; i++ ) {
        if ( surf->verts[i].bone == boneIndex ) numverts++;
    }
    return numverts;
}

int CountModelVertices( ModelData *model, int boneIndex ) {
    assert( model );
    int numverts = 0;
    ModelSurface *surf = model->surfaces;
    for ( int i = 0; i < model->numsurfaces; i++, surf++ ) {
        numverts += CountSurfaceVertices( surf, boneIndex );
    }
    return numverts;
}

static bool ClassifySurfaceTriangles( ModelSurface *surf, const ModelVert *modelVerts, FILE *file, bool collisionLod ) {
    bool hasDeforming = false;
    for ( int i = 0; i < surf->numtris; i++ ) {
        int index0 = surf->verts[surf->tris[i].index[0]].index;
        int index1 = surf->verts[surf->tris[i].index[1]].index;
        int index2 = surf->verts[surf->tris[i].index[2]].index;
        int boneIndex = TriangleBone( modelVerts, index0, index1, index2 );
        surf->tris[i].boneIndex = boneIndex;
        if ( boneIndex < 0 ) {
            hasDeforming = true;
        } else {
            surf->verts[surf->tris[i].index[0]].deformingOnly = 0;
            surf->verts[surf->tris[i].index[1]].deformingOnly = 0;
            surf->verts[surf->tris[i].index[2]].deformingOnly = 0;
        }
    }
    if ( hasDeforming && collisionLod ) {
        fclose( file );
        Error( "Can not have deforming triangles on collision LOD\n" );
    }
    return hasDeforming;
}

static void SortSurfaceVertices( const ModelVert *modelVerts, ModelSurface *surf ) {
    int i;
    for ( i = 0; i < surf->numtris; i++ ) surf->tris[i].originalIndex = i;
    unsigned short *new2old = new unsigned short[surf->numverts];
    for ( i = 0; i < surf->numverts; i++ ) new2old[i] = i;
    sortSurface.Set( surf );
    sortModelVerts.Set( modelVerts );
    qsort( new2old, surf->numverts, sizeof( *new2old ), CompareRigidSurfaceVertices );
    unsigned short *old2new = new unsigned short[surf->numverts];
    for ( i = 0; i < surf->numverts; i++ ) old2new[new2old[i]] = i;
    surf->maxnumverts = surf->numverts;
    SurfVert *verts = new SurfVert[surf->numverts];
    for ( i = 0; i < surf->numverts; i++ ) verts[i] = surf->verts[new2old[i]];
    delete[] new2old;
    for ( i = 0; i < surf->numtris; i++ ) {
        surf->tris[i].index[0] = old2new[surf->tris[i].index[0]];
        surf->tris[i].index[1] = old2new[surf->tris[i].index[1]];
        surf->tris[i].index[2] = old2new[surf->tris[i].index[2]];
    }
    delete[] old2new;
    delete[] surf->verts;
    surf->verts = verts;
}

void SkelModel::WriteSurface( ModelSurface *surf, bool collisionLod ) {
    int *uniqueVerts;
    SurfVert *vert;
    Blend *blend;
    BonePose *pose;
    float mat[3][3];
    float weights[MAX_VERT_BLENDS];
    unsigned short minorWeights[MAX_VERT_BLENDS];
    vec3_t offset, local, check;
    vec3_t normal, binormal, tangent;
    unsigned char mainWeight;
    float weight;
    int numUniqueVerts, numblends, numverts;
    int i, j, k, vertIndex;

    CheckSurfaceHasTriangles( surf, file, model.materials[surf->material].name );
    bool deformed = ClassifySurfaceTriangles( surf, model.verts, file, collisionLod );
    SurfVert *verts = surf->verts;
    int vertSize = surf->numverts * sizeof( SurfVert );
    unsigned int checksum = Com_BlockChecksumKey32( verts, vertSize, 0 );
    WriteByte( file, surf->state );
    WriteUnsignedShort( file, (checksum >> 16) ^ (checksum & 0xFFFF) );
    WriteUnsignedShort( file, surf->numverts );
    WriteUnsignedShort( file, surf->numtris );
    OptimizeSurfaceGroup( surf->numtris, surf->numtris, surf->tris, surf->numverts, surf->verts, 0, 0 );
    SortSurfaceVertices( model.verts, surf );
    qsort( surf->tris, surf->numtris, sizeof( SurfTri ), CompareSurfaceTriangles );
    int firstTri = 0;
    int firstVert = 0;
    while ( firstTri < surf->numtris && !surf->verts[firstVert].deformingOnly ) {
        int boneIndex = model.verts[surf->verts[firstVert].index].blend[0].bone;
        numverts = 1;
        while ( firstVert + numverts != surf->numverts
            && !surf->verts[firstVert + numverts].deformingOnly
            && model.verts[surf->verts[firstVert + numverts].index].blend[0].bone == boneIndex ) {
            numverts++;
        }
        int numtris = 1;
        while ( firstTri + numtris != surf->numtris
            && surf->tris[firstTri + numtris].boneIndex >= 0
            && surf->tris[firstTri + numtris].index[0] < firstVert + numverts ) {
            numtris++;
        }
        OptimizeSurfaceGroup( surf->numtris, numtris, surf->tris, numverts, surf->verts, firstTri, firstVert );
        firstTri += numtris;
        firstVert += numverts;
        WriteUnsignedShort( file, numverts );
        WriteUnsignedShort( file, boneIndex );
    }
    WriteUnsignedShort( file, 0 );
    numverts = surf->numverts - firstVert;
    if ( numverts ) {
        unsigned short *new2old = new unsigned short[numverts];
        for ( i = 0; i < numverts; i++ ) new2old[i] = i + firstVert;
        qsort( new2old, numverts, sizeof( *new2old ), CompareDeformingSurfaceVertices );
        unsigned short *old2new = new unsigned short[numverts];
        for ( i = 0; i < numverts; i++ ) old2new[new2old[i] - firstVert] = i + firstVert;
        SurfVert *sortedVerts = new SurfVert[numverts];
        for ( i = 0; i < numverts; i++ ) sortedVerts[i] = surf->verts[new2old[i]];
        delete[] new2old;
        memcpy( &surf->verts[firstVert], sortedVerts, numverts * sizeof( SurfVert ) );
        delete[] sortedVerts;
        for ( i = 0; i < surf->numtris; i++ ) {
            if ( surf->tris[i].index[0] >= firstVert && surf->tris[i].index[0] < firstVert + numverts ) {
                surf->tris[i].index[0] = old2new[surf->tris[i].index[0] - firstVert];
            }
            if ( surf->tris[i].index[1] >= firstVert && surf->tris[i].index[1] < firstVert + numverts ) {
                surf->tris[i].index[1] = old2new[surf->tris[i].index[1] - firstVert];
            }
            if ( surf->tris[i].index[2] >= firstVert && surf->tris[i].index[2] < firstVert + numverts ) {
                surf->tris[i].index[2] = old2new[surf->tris[i].index[2] - firstVert];
            }
        }
        delete[] old2new;
    }

    numUniqueVerts = 0;
    uniqueVerts = new int[surf->numverts];
    for ( i = 0; i < surf->numverts; i++ ) {
        vertIndex = surf->verts[i].index;
        for ( j = 0; j < numUniqueVerts; j++ ) {
            if ( uniqueVerts[j] == vertIndex ) break;
        }
        if ( j == numUniqueVerts ) uniqueVerts[numUniqueVerts++] = vertIndex;
    }
    surf->numUniqueVerts = numUniqueVerts;
    if ( surf->boneIndex == -1 ) {
        numblends = 0;
        vert = surf->verts;
        for ( i = 0; i < surf->numverts; i++, vert++ ) {
            assert( model.verts[vert->index].numbones > 0 );
            numblends += model.verts[vert->index].numbones - 1;
        }
        WriteUnsignedShort( file, numblends );
    }
    for ( i = 0; i < surf->numverts; i++ ) {
        vert = &surf->verts[i];
        check[0] = Vec3Dot( vert->normal, vert->tangent );
        check[1] = Vec3Dot( vert->tangent, vert->binormal );
        check[2] = Vec3Dot( vert->binormal, vert->normal );
        assert( VecNCompareCustomEpsilon( check, vec3_origin, EQUAL_EPSILON * 2.0f, 3 ) );
        // Verify normal is unit length.
        float normalLengthSq = Vec3Dot( vert->normal, vert->normal );
        assert( normalLengthSq > 1.0f - EQUAL_EPSILON * 4.0f && normalLengthSq < 1.0f + EQUAL_EPSILON * 4.0f );
        blend = model.verts[vert->index].blend;
        pose = &model.poses->bones[0];
        MatrixTranspose( pose->axis, mat );
        Vec3Sub( model.verts[vert->index].pos, pose->offset, offset );
        MatrixTransformVector( offset, mat, local );
        MatrixTransformVector( vert->normal, mat, normal );
        MatrixTransformVector( vert->binormal, mat, binormal );
        MatrixTransformVector( vert->tangent, mat, tangent );
        SafeWrite( file, normal, sizeof( normal ) );
        WriteColor( vert->color );
        SafeWrite( file, vert->st, sizeof( vert->st ) );
        SafeWrite( file, binormal, sizeof( binormal ) );
        SafeWrite( file, tangent, sizeof( tangent ) );
        assert( surf->boneIndex == -1 || model.verts[vert->index].numbones == 1 );
        if ( surf->boneIndex == -1 ) {
            assert( model.verts[vert->index].numbones > 0 );
            WriteByte( file, model.verts[vert->index].numbones - 1 );
            assert( model.verts[vert->index].numbones != 1 || model.verts[vert->index].blend[0].weight == 1.0f );
            WriteUnsignedShort( file, blend->bone );
            SafeWrite( file, local, sizeof( local ) );
            weight = blend->weight;
            assert( model.verts[vert->index].numbones > 0 );
            if ( model.verts[vert->index].numbones != 1 ) {
                for ( k = 1; k < model.verts[vert->index].numbones; k++ ) {
                    weights[k - 1] = model.verts[vert->index].blend[k].weight;
                }
                QuantizeBlendWeights( weight, weights, model.verts[vert->index].numbones - 1, &mainWeight, minorWeights );
            }
            for ( k = 1; k < model.verts[vert->index].numbones; k++ ) {
                assert( deformed );
                WriteUnsignedShort( file, model.verts[vert->index].blend[k].bone );
                WriteUnsignedShort( file, minorWeights[k - 1] );
            }
        } else {
            SafeWrite( file, local, sizeof( local ) );
        }
    }
    for ( int triIndex = 0; triIndex < surf->numtris; triIndex++ ) {
        WriteUnsignedShort( file, surf->tris[triIndex].index[0] );
        WriteUnsignedShort( file, surf->tris[triIndex].index[1] );
        WriteUnsignedShort( file, surf->tris[triIndex].index[2] );
    }
    delete[] uniqueVerts;
    sortSurface.Remove();
    sortModelVerts.Remove();
}

// Write the hierarchy and local base pose, followed by the bone names and classifications.
void SkelModel::WritePartsForBone( const char *filename, int boneIndex ) {
    assert( model.numframes );
    assert( boneIndex >= 0 && boneIndex < model.numbones );
    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, XMODEL_VERSION );
    if ( model.bones[boneIndex].parent != 0 ) {
        throw "All bones must be attached to the root bone in pieces models.";
    }
    WriteUnsignedShort( file, 0 );
    WriteUnsignedShort( file, 1 );
    ModelBone *bone = &model.bones[boneIndex];
    SafeWrite( file, bone->name, strlen( bone->name ) + 1 );
    WriteByte( file, bone->classification );
    WriteByte( file, writeOffsets );
    fclose( file );
}

/*
=============
SkelModel::WriteParts
=============
*/
void SkelModel::WriteParts( const char *filename ) {
    ModelBone *boneName;
    BonePose *parentPose, *pose;
    float parentAxis[4][3], localAxis[3][3];
    vec3_t pos, offset;
    float quat[4];
    short iQuat[4];
    short numRootBones;
    int parentIndex;
    int i, j;
    assert( model.numframes );
    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, XMODEL_VERSION );
    numRootBones = 0;
    for ( i = 0; i < model.numbones; i++ ) {
        if ( model.bones[i].parent != -1 ) break;
        numRootBones++;
    }
    WriteUnsignedShort( file, model.numbones - numRootBones );
    WriteUnsignedShort( file, numRootBones );
    for ( j = numRootBones; j < model.numbones; j++ ) {
        parentIndex = model.bones[j].parent;
        assert( parentIndex >= 0 && parentIndex < j );
        WriteByte( file, parentIndex );
        parentPose = &model.poses->bones[parentIndex];
        pose = &model.poses->bones[j];
        MatrixTranspose( parentPose->axis, parentAxis );
        pos[0] = parentPose->offset[0] * -1;
        pos[1] = parentPose->offset[1] * -1;
        pos[2] = parentPose->offset[2] * -1;
        MatrixTransformVector( pos, parentAxis, parentAxis[3] );
        MatrixMultiply( pose->axis, parentAxis, localAxis );
        MatrixTransformVector43( pose->offset, parentAxis, offset );
        SafeWrite( file, offset, sizeof( offset ) );
        MatrixToQuat( localAxis, quat );
        QuatToShort( quat, iQuat );
        WriteQuat( iQuat );
    }
    for ( i = 0; i < model.numbones; i++ ) {
        boneName = &model.bones[i];
        SafeWrite( file, boneName->name, strlen( boneName->name ) + 1 );
    }
    for ( i = 0; i < model.numbones; i++ ) {
        boneName = &model.bones[i];
        WriteByte( file, boneName->classification );
    }
    WriteByte( file, writeOffsets );
    fclose( file );
}

// Resolve material overrides and collect the skin names of the surfaces.
/*
=============
SkelModel::ApplySkinOverrides
=============
*/
static int FindCanonicalMaterial( int index, MaterialName *materials, int numMaterials ) {
    MaterialName *material = &materials[index];
    for ( int i = 0; i < numMaterials; i++ ) {
        if ( i != index && materials[i].properties.crc == material->properties.crc
            && _stricmp( materials[i].selectedName, material->selectedName ) < 0 ) {
            material = &materials[i];
            index = i;
        }
    }
    return index;
}

void SkelModel::ApplySkinOverrides( SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides ) {
    int *overrideTable;
    ModelSurface *surf;
    MaterialName *image;
    const char *skinName;
    int imageIndex;
    int i, o, index;
    overrideTable = (int *)alloca( model.numMaterials * sizeof( int ) );
    for ( i = 0; i < model.numMaterials; i++ ) overrideTable[i] = -1;
    for ( i = 0; i < numOverrides; i++ ) {
        image = FindImage( overrides[i].material );
        if ( !image ) continue;
        imageIndex = image - model.materials;
        o = overrideTable[imageIndex];
        if ( o >= 0 ) Error( "skinOverride '%s' cannot be applied due to conflict with previous override '%s'", overrides[i].skin, overrides[o].skin );
        overrideTable[imageIndex] = i;
    }
    assert( model.numsurfaces < MAX_SURFACES );
    surfNames->num = 0;
    surf = model.surfaces;
    for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
        skinName = model.materials[surf->material].name;
        if ( _stricmp( skinName, "blank.jpg" ) ) {
            if ( overrideTable[surf->material] >= 0 ) overrides[overrideTable[surf->material]].used = true;
            index = FindCanonicalMaterial( surf->material, model.materials, model.numMaterials );
            if ( overrideTable[index] >= 0 ) {
                overrides[overrideTable[index]].used = true;
                skinName = overrides[overrideTable[index]].skin;
            }
        }
        surfNames->names[i] = _strdup( skinName );
        assert( i == surfNames->num );
        surfNames->num++;
    }
}

// Write the surface geometry file.
/*
=============
SkelModel::WriteSurfaces
=============
*/

// Write the model file: LOD list, bounds, collision surfaces, skin names and bone bounds.
/*
=============
SkelModel::WriteXModel
=============
*/

static inline void WriteInt( FILE *file, int value ) {
    SafeWrite( file, &value, sizeof( value ) );
}

static inline void WriteFloat( FILE *file, float value ) {
    SafeWrite( file, &value, sizeof( value ) );
}

bool SurfaceHasBone( ModelData *model, ModelSurface *surf, int boneIndex ) {
    if ( boneIndex == -1 ) return true;
    for ( int i = 0; i < surf->numverts; i++ ) {
        if ( surf->verts[i].bone == boneIndex ) return true;
    }
    return false;
}

int CountModelSurfaces( ModelData *model, int boneIndex ) {
    assert( model );
    int numsurfaces = 0;
    ModelSurface *surf = model->surfaces;
    if ( boneIndex == -1 ) return model->numsurfaces;
    for ( int i = 0; i < model->numsurfaces; i++, surf++ ) {
        if ( SurfaceHasBone( model, surf, boneIndex ) ) {
            numsurfaces = 1;
            break;
        }
    }
    return numsurfaces;
}

void SkelModel::WritePieceNames( const char *filename, const char *modelName ) {
    FILE *file;
    char name[1024];
    float inverse[4][3];
    vec3_t pos, offset;
    BonePose *pose;
    int i;
    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, 1 );
    WriteUnsignedShort( file, model.numbones - 1 );
    for ( i = 1; i < model.numbones; i++ ) {
        sprintf( name, "%s~%s", modelName, model.bones[i].name );
        SafeWrite( file, name, strlen( name ) + 1 );
        pose = &model.poses->bones[0];
        MatrixTranspose( pose->axis, inverse );
        pos[0] = pose->offset[0] * -1;
        pos[1] = pose->offset[1] * -1;
        pos[2] = pose->offset[2] * -1;
        MatrixTransformVector( pos, inverse, offset );
        Vec3Add( model.poses->bones[i].offset, offset, offset );
        SafeWrite( file, offset, sizeof( offset ) );
    }
    fclose( file );
}

void SkelModel::WriteSurfaces( const char *filename, bool collisionLod, int boneIndex ) {
    ModelSurface *surf;
    int numPhysiqued, numPhysiquedVerts, numPhysiquedUniqueVerts;
    int i;
    if ( !model.numsurfaces ) Error( "xmodel '%s' has no surfaces", filename );
    CountModelTriangles( &model, boneIndex );
    CountModelVertices( &model, boneIndex );
    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, XMODEL_VERSION );
    WriteUnsignedShort( file, CountModelSurfaces( &model, boneIndex ) );
    surf = model.surfaces;
    for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
        if ( !SurfaceHasBone( &model, surf, boneIndex ) ) continue;
        if ( surf->numtris * 3 > surf->numverts * TRI_VERT_RATIO ) {
            exceedsTriVertRatio = true;
            maxTriVertRatio = I_fmax( maxTriVertRatio, (float)( surf->numtris * 3 ) / surf->numverts );
        }
        if ( surf->boneIndex == -1 ) hasPhysiquedSurface = true;
        if ( boneIndex == -1 ) WriteSurface( surf, collisionLod );
        else WriteRigidSurface( surf, collisionLod, boneIndex );
    }
    assert( model.unusedFaces >= 0 );
    if ( model.unusedFaces ) printf( "*** %d degenerate tris discarded ***\n", model.unusedFaces );
    printf( "\nSurface summary:\n" );
    surf = model.surfaces;
    for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
        printf( "%s (%d tris, %d verts, %d unique verts%s)\n", model.materials[surf->material].name,
            surf->numtris, surf->numverts, surf->numUniqueVerts, surf->boneIndex == -1 ? ", physiqued" : "" );
    }
    surf = model.surfaces;
    for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
        if ( surf->boneIndex == -1 ) {
            numPhysiqued = 0;
            numPhysiquedVerts = 0;
            numPhysiquedUniqueVerts = 0;
            printf( "\nphysiqued verts:\n" );
            surf = model.surfaces;
            for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
                if ( surf->boneIndex == -1 ) {
                    numPhysiqued += surf->numtris;
                    numPhysiquedVerts += surf->numverts;
                    numPhysiquedUniqueVerts += surf->numUniqueVerts;
                }
            }
            printf( "%d tris, %d verts, %d unique verts\n", numPhysiqued, numPhysiquedVerts, numPhysiquedUniqueVerts );
            break;
        }
    }
    fclose( file );
}

void SkelModel::WriteXModel( const char *filename, ModelLods *lods, SurfaceNames *surfNames,
    SkinOverride *overrides, int numOverrides, SkelModel *collSkel ) {
    FILE *file;
    CollSurface *collSurf;
    CollTri *tri;
    ModelSurface *surf;
    ModelBone *bone;
    int i, j;

    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, XMODEL_VERSION );
    WriteByte( file, lods->flags );
    SafeWrite( file, lods->mins, sizeof( lods->mins ) );
    SafeWrite( file, lods->maxs, sizeof( lods->maxs ) );
    SafeWrite( file, lods->physicsPreset, strlen( lods->physicsPreset ) + 1 );
    SafeWrite( file, lods->physicsConstraints, strlen( lods->physicsConstraints ) + 1 );
    for ( i = 0; i < MAX_LODS; i++ ) {
        WriteFloat( file, lods->lods[i].distance );
        SafeWrite( file, lods->lods[i].filename, strlen( lods->lods[i].filename ) + 1 );
    }
    WriteInt( file, lods->collisionLod );
    if ( collSkel ) {
        WriteInt( file, collmodel->numCollSurfs );
        for ( i = 0; i < collmodel->numCollSurfs; i++ ) {
            collSurf = &collmodel->collSurfs[i];
            WriteInt( file, collSurf->numTris );
            for ( j = 0; j < collSurf->numTris; j++ ) {
                tri = &collSurf->tris[j];
                SafeWrite( file, tri->plane, sizeof( tri->plane ) );
                SafeWrite( file, tri->svec, sizeof( tri->svec ) );
                SafeWrite( file, tri->tvec, sizeof( tri->tvec ) );
            }
            SafeWrite( file, collSurf->mins, sizeof( collSurf->mins ) );
            SafeWrite( file, collSurf->maxs, sizeof( collSurf->maxs ) );
            WriteInt( file, collSurf->boneIndex );
            assert( collSurf->surfIndex >= 0 && collSurf->surfIndex < collSkel->model.numsurfaces );
            surf = &collSkel->model.surfaces[collSurf->surfIndex];
            WriteInt( file, collSkel->model.materials[surf->material].properties.contents );
            WriteInt( file, collSkel->model.materials[surf->material].properties.surfaceFlags );
        }
    } else {
        WriteInt( file, 0 );
    }
    for ( i = 0; i < MAX_LODS; i++ ) {
        if ( !lods->lods[i].filename[0] ) break;
        WriteUnsignedShort( file, surfNames[i].num );
        for ( j = 0; j < surfNames[i].num; j++ ) {
            SafeWrite( file, surfNames[i].names[j], strlen( surfNames[i].names[j] ) + 1 );
        }
    }
    for ( i = 0; i < model.numbones; i++ ) {
        bone = &model.bones[i];
        SafeWrite( file, bone->mins, sizeof( bone->mins ) );
        SafeWrite( file, bone->maxs, sizeof( bone->maxs ) );
    }
    fclose( file );
}

