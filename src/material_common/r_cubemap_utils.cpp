/* Cubemap face orientation and filtering. */
#include <math.h>
#include "r_cubemap_utils.h"
#ifdef LIGHT_EXPORTS
#include "../universal/assertive.h"
#else
#include "parser/assertive.h"
#endif
#include "../universal/com_math.h"
#include "math/com_vector.h"
#include "../shared/utils.h"

#include "image_limits.h"
#include "math/angle_units.h"

static vec3_t cubeMapDirs[6][CUBE_MAP_HIGH_MIP_SIZE][CUBE_MAP_HIGH_MIP_SIZE];

/*
=============
R_FillCubemapFace
=============
*/
// Dead-code reconstruction (not original source)
void R_FillCubemapFace( unsigned int *pixels, int size, unsigned int color )
{
	int i;

	for ( i = 0; i < size * size; i++ )
		pixels[i] = color;
}

/*
=============
R_SwapCubemapFaces
=============
*/
// Dead-code reconstruction (not original source)
void R_SwapCubemapFaces( unsigned int *pixels0, unsigned int *pixels1, int size )
{
	int i;
	unsigned int temp;

	for ( i = 0; i < size * size; i++ )
	{
		temp = pixels0[i];
		pixels0[i] = pixels1[i];
		pixels1[i] = temp;
	}
}

/*
=============
R_TransposeCubemapFace
=============
*/
static void R_TransposeCubemapFace( unsigned int *pixels, int size )
{
	int i, j;
	unsigned int temp;

	for ( i = 1; i < size; i++ )
	{
		for ( j = 0; j < i; j++ )
		{
			temp = pixels[j * size + i];
			pixels[j * size + i] = pixels[i * size + j];
			pixels[i * size + j] = temp;
		}
	}
}

/*
=============
R_FlipCubemapFaceHorizontal
=============
*/
static void R_FlipCubemapFaceHorizontal( unsigned int *pixels, int size )
{
	int row;
	int i;
	unsigned int temp;

	for ( row = 0; row < size; row++ )
	{
		unsigned int *line = pixels + row * size;
		unsigned int *right = line + size - 1;
		int halfWidth = size / 2;
		for ( i = 0; i < halfWidth; i++ )
		{
			temp = line[i];
			line[i] = right[-i];
			right[-i] = temp;
		}
	}
}

/*
=============
R_FlipCubemapFaceVertical
=============
*/
void R_FlipCubemapFaceVertical( unsigned int *pixels, int size )
{
	int column;
	int i;
	unsigned int temp;

	int lastRow = ( size - 1 ) * size;
	for ( column = 0; column < size; column++ )
	{
		unsigned int *line = &pixels[column];
		for ( i = 0; i < size / 2; i++ )
		{
			temp = line[i * size];
			line[i * size] = line[lastRow - i * size];
			line[lastRow - i * size] = temp;
		}
	}
}

/*
=============
R_OppositeCubemapFace
=============
*/
// Dead-code reconstruction (not original source)
int R_OppositeCubemapFace( int face )
{
	return face ^ 1;
}

/*
=============
R_OrientCubemapFaces
=============
*/
void R_OrientCubemapFaces( unsigned int *pixels[6], int size )
{
	R_TransposeCubemapFace( pixels[0], size );
	R_TransposeCubemapFace( pixels[1], size );
	R_FlipCubemapFaceHorizontal( pixels[1], size );
	R_FlipCubemapFaceVertical( pixels[1], size );
	R_FlipCubemapFaceVertical( pixels[2], size );
	R_FlipCubemapFaceHorizontal( pixels[3], size );
	R_TransposeCubemapFace( pixels[4], size );
	R_TransposeCubemapFace( pixels[5], size );
}

/*
=============
Image_RemapCubeMapDir
=============
*/
static void Image_RemapCubeMapDir( vec3_t dir, int size )
{
	float scale = size - 1;
	dir[0] = 2.0 * (dir[0] / scale) - 1.0;
	dir[1] = 2.0 * (dir[1] / scale) - 1.0;
	dir[2] = 2.0 * (dir[2] / scale) - 1.0;
}

/*
=============
Image_CubeMapDir
=============
*/
static void Image_CubeMapDir( int face, vec3_t dir )
{
	switch ( face )
	{
	case 0: Vec3Set( dir, 1, 0, 0 ); break;
	case 1: Vec3Set( dir, -1, 0, 0 ); break;
	case 2: Vec3Set( dir, 0, 1, 0 ); break;
	case 3: Vec3Set( dir, 0, -1, 0 ); break;
	case 4: Vec3Set( dir, 0, 0, 1 ); break;
	case 5: Vec3Set( dir, 0, 0, -1 ); break;
	default:
		assertFail( va( "Image_CubeMapDir: unknown face %d", face ) );
		break;
	}
}

/*
=============
Image_CubeMapDir
=============
*/
static void Image_CubeMapDir( int face, int x, int y, int size, vec3_t dir )
{

	switch ( face )
	{
	case 0: Vec3Set( dir, size - 1, size - y - 1, size - x - 1 ); break;
	case 1: Vec3Set( dir, 0, size - y - 1, x ); break;
	case 2: Vec3Set( dir, x, size - 1, y ); break;
	case 3: Vec3Set( dir, x, 0, size - y - 1 ); break;
	case 4: Vec3Set( dir, x, size - y - 1, size - 1 ); break;
	case 5: Vec3Set( dir, size - x - 1, size - y - 1, 0 ); break;
	default:
		assertFail( va( "Image_CubeMapDir: unknown face %d", face ) );
		break;
	}
	Image_RemapCubeMapDir( dir, size );
	Vec3Normalize( dir );
}


/*
=============
Image_AddCubeMapSample
=============
*/
static void Image_AddCubeMapSample( int x, const vec3_t dir, int face, int y,
	unsigned char *sourcePixels[6][15], int sourceSize, float cosineLimit,
	vec4_t color, float *weight )
{
	float cosine;
	float sampleWeight;
	const unsigned char *pixel;
	vec4_t sampleColor;

	cosine = Vec3Dot( cubeMapDirs[face][y][x], dir );
	if ( !(cosine > cosineLimit) )
		return;
	sampleWeight = cosine - cosineLimit;
	pixel = &sourcePixels[face][0][(y * sourceSize + x) * 4];
	sampleColor[0] = pixel[0] / 255.0;
	sampleColor[1] = pixel[1] / 255.0;
	sampleColor[2] = pixel[2] / 255.0;
	sampleColor[3] = pixel[3] / 255.0;
	Vec4Mad( color, sampleWeight, sampleColor, color );
	*weight += sampleWeight;
}

/*
=============
Image_FilterCubeMapPixel
=============
*/
static void Image_FilterCubeMapPixel( unsigned char *outPixel, const vec3_t dir,
	unsigned char *sourcePixels[6][15], int sourceSize, float cosineLimit )
{
	float weight = 0;
	vec4_t color = { 0, 0, 0, 0 };
	int face, x, y, channel;

	for ( face = 0; face < 6; face++ )
	{
		for ( y = 0; y < sourceSize; y++ )
		{
			for ( x = 0; x < sourceSize; x++ )
				Image_AddCubeMapSample( x, dir, face, y, sourcePixels, sourceSize, cosineLimit, color, &weight );
		}
	}
	sanityCheck( weight > 0.0f );
	for ( channel = 0; channel < 4; channel++ )
	{
		color[channel] /= weight;
		if ( color[channel] > 1.0f )
			color[channel] = 1.0f;
		outPixel[channel] = (unsigned char)(color[channel] * 255.0f);
	}
}

/*
=============
Image_CubeMapMipCosine
=============
*/
static float Image_CubeMapMipCosine( int mipSize )
{
	switch ( mipSize )
	{
	case 32: return cosf( DEG2RAD( 5 ) );
	case 16: return cosf( DEG2RAD( 11 ) );
	case 8: return cosf( DEG2RAD( 22 ) );
	case 4: return cosf( DEG2RAD( 45 ) );
	case 2: return cosf( DEG2RAD( 90 ) );
	case 1: return cosf( DEG2RAD( 180 ) );
	default:
		assertFail( va( "ERROR: mipSize %d unexpected for cube map", mipSize ) );
		return cosf( DEG2RAD( 5 ) );
	}
}

enum CubeMapEdge
{
	CUBE_X0,
	CUBE_X1,
	CUBE_Y0,
	CUBE_Y1
};

/*
=============
Image_CubeMapEdgePixel
=============
*/
unsigned char *Image_CubeMapEdgePixel( unsigned char *pixels, int pos, int size, int edge )
{
	switch ( edge )
	{
	case CUBE_X0: return pixels + 4 * (pos * size);
	case CUBE_X1: return pixels + 4 * (pos * size + size - 1);
	case CUBE_Y0: return pixels + 4 * pos;
	case CUBE_Y1: return pixels + 4 * ((size - 1) * size + pos);
	default:
		assertFail( va( "Unhandled edge %d", edge ) );
		return 0;
	}
}

/*
=============
Image_StitchCubeMapEdge
=============
*/
void Image_StitchCubeMapEdge( unsigned char *pixels0, unsigned char *pixels1,
	int size, int edge0, int edge1, int reverse )
{
	int i;
	for ( i = 0; i < size; i++ )
	{
		int j = reverse == 1 ? size - i - 1 : i;
		unsigned char *p0 = Image_CubeMapEdgePixel( pixels0, i, size, edge0 );
		unsigned char *p1 = Image_CubeMapEdgePixel( pixels1, j, size, edge1 );
		int channel;
		for ( channel = 0; channel < 4; channel++ )
		{
			p0[channel] = (p0[channel] + p1[channel]) / 2;
			p1[channel] = p0[channel];
		}
	}
}

/*
=============
Image_CubeMapCornerPixel
=============
*/
unsigned char *Image_CubeMapCornerPixel( unsigned char *pixels, int coordx, int coordy, int size )
{
	int x, y;
	assert( ( coordx == CUBE_X0 || coordx == CUBE_X1 ) && ( coordy == CUBE_Y0 || coordy == CUBE_Y1 ) );
	switch ( coordx )
	{
	case CUBE_X0: x = 0; break;
	case CUBE_X1: x = size - 1; break;
	default:
		assertFail( va( "Unhandled coordx %d", coordx ) );
		return 0;
	}
	switch ( coordy )
	{
	case CUBE_Y0: y = 0; break;
	case CUBE_Y1: y = size - 1; break;
	default:
		assertFail( va( "Unhandled coordy %d", coordy ) );
		return 0;
	}
	return pixels + 4 * (y * size + x);
}

/*
=============
Image_StitchCubeMapCorner
=============
*/
void Image_StitchCubeMapCorner( unsigned char *pixels0, unsigned char *pixels1,
	unsigned char *pixels2, int size, int coordx0, int coordy0, int coordx1, int coordy1,
	int coordx2, int coordy2 )
{
	unsigned char *p0 = Image_CubeMapCornerPixel( pixels0, coordx0, coordy0, size );
	unsigned char *p1 = Image_CubeMapCornerPixel( pixels1, coordx1, coordy1, size );
	unsigned char *p2 = Image_CubeMapCornerPixel( pixels2, coordx2, coordy2, size );
	int channel;
	for ( channel = 0; channel < 4; channel++ )
	{
		p0[channel] = (unsigned char)((p0[channel] + p1[channel] + p2[channel]) / 3.0f);
		p1[channel] = p0[channel];
		p2[channel] = p0[channel];
	}
}

/*
=============
Image_StitchCubeMapLastMip
=============
*/
void Image_StitchCubeMapLastMip( unsigned char *pixels[6][15], int mipLevel )
{
	for ( int channel = 0; channel < 4; channel++ )
	{
		float color = 0.0f;
		for ( int face = 0; face < 6; face++ )
			color += pixels[face][mipLevel][channel];
		color /= 6.0;
		for ( int face = 0; face < 6; face++ )
			pixels[face][mipLevel][channel] = (unsigned char)color;
	}
}

/*
=============
Image_StitchCubeMapMipmap
=============
*/
void Image_StitchCubeMapMipmap( unsigned char *pixels[6][15], int mipLevel, int size )
{
	if ( size == 1 )
	{
		Image_StitchCubeMapLastMip( pixels, mipLevel );
		return;
	}
	Image_StitchCubeMapCorner( pixels[0][mipLevel], pixels[4][mipLevel], pixels[2][mipLevel], size, CUBE_X0, CUBE_Y0, CUBE_X1, CUBE_Y0, CUBE_X1, CUBE_Y1 );
	Image_StitchCubeMapCorner( pixels[0][mipLevel], pixels[4][mipLevel], pixels[3][mipLevel], size, CUBE_X0, CUBE_Y1, CUBE_X1, CUBE_Y1, CUBE_X1, CUBE_Y0 );
	Image_StitchCubeMapCorner( pixels[0][mipLevel], pixels[5][mipLevel], pixels[2][mipLevel], size, CUBE_X1, CUBE_Y0, CUBE_X0, CUBE_Y0, CUBE_X1, CUBE_Y0 );
	Image_StitchCubeMapCorner( pixels[0][mipLevel], pixels[5][mipLevel], pixels[3][mipLevel], size, CUBE_X1, CUBE_Y1, CUBE_X0, CUBE_Y1, CUBE_X1, CUBE_Y1 );
	Image_StitchCubeMapCorner( pixels[1][mipLevel], pixels[4][mipLevel], pixels[2][mipLevel], size, CUBE_X1, CUBE_Y0, CUBE_X0, CUBE_Y0, CUBE_X0, CUBE_Y1 );
	Image_StitchCubeMapCorner( pixels[1][mipLevel], pixels[4][mipLevel], pixels[3][mipLevel], size, CUBE_X1, CUBE_Y1, CUBE_X0, CUBE_Y1, CUBE_X0, CUBE_Y0 );
	Image_StitchCubeMapCorner( pixels[1][mipLevel], pixels[5][mipLevel], pixels[2][mipLevel], size, CUBE_X0, CUBE_Y0, CUBE_X1, CUBE_Y0, CUBE_X0, CUBE_Y0 );
	Image_StitchCubeMapCorner( pixels[1][mipLevel], pixels[5][mipLevel], pixels[3][mipLevel], size, CUBE_X0, CUBE_Y1, CUBE_X1, CUBE_Y1, CUBE_X0, CUBE_Y1 );
	Image_StitchCubeMapEdge( pixels[0][mipLevel], pixels[4][mipLevel], size, CUBE_X0, CUBE_X1, 0 );
	Image_StitchCubeMapEdge( pixels[0][mipLevel], pixels[5][mipLevel], size, CUBE_X1, CUBE_X0, 0 );
	Image_StitchCubeMapEdge( pixels[0][mipLevel], pixels[2][mipLevel], size, CUBE_Y0, CUBE_X1, 1 );
	Image_StitchCubeMapEdge( pixels[0][mipLevel], pixels[3][mipLevel], size, CUBE_Y1, CUBE_X1, 0 );
	Image_StitchCubeMapEdge( pixels[1][mipLevel], pixels[2][mipLevel], size, CUBE_Y0, CUBE_X0, 0 );
	Image_StitchCubeMapEdge( pixels[1][mipLevel], pixels[3][mipLevel], size, CUBE_Y1, CUBE_X0, 1 );
	Image_StitchCubeMapEdge( pixels[1][mipLevel], pixels[4][mipLevel], size, CUBE_X1, CUBE_X0, 0 );
	Image_StitchCubeMapEdge( pixels[1][mipLevel], pixels[5][mipLevel], size, CUBE_X0, CUBE_X1, 0 );
	Image_StitchCubeMapEdge( pixels[3][mipLevel], pixels[4][mipLevel], size, CUBE_Y0, CUBE_Y1, 0 );
	Image_StitchCubeMapEdge( pixels[3][mipLevel], pixels[5][mipLevel], size, CUBE_Y1, CUBE_Y1, 1 );
	Image_StitchCubeMapEdge( pixels[2][mipLevel], pixels[4][mipLevel], size, CUBE_Y1, CUBE_Y0, 0 );
	Image_StitchCubeMapEdge( pixels[2][mipLevel], pixels[5][mipLevel], size, CUBE_Y0, CUBE_Y0, 1 );
}


/*
=============
Image_InitCubeMapDirs
=============
*/
void Image_InitCubeMapDirs()
{
	static bool cubeMapDirsInitialized;
	int face, x, y;

	if ( cubeMapDirsInitialized )
		return;
	cubeMapDirsInitialized = true;
	for ( face = 0; face < 6; face++ )
	{
		for ( y = 0; y < CUBE_MAP_HIGH_MIP_SIZE; y++ )
		{
			for ( x = 0; x < CUBE_MAP_HIGH_MIP_SIZE; x++ )
				Image_CubeMapDir( face, x, y, CUBE_MAP_HIGH_MIP_SIZE, cubeMapDirs[face][y][x] );
		}
	}
}

/*
=============
Image_GenerateCubeMip
=============
*/
void Image_GenerateCubeMip( unsigned char *outPixels, int size,
	unsigned char *sourcePixels[6][15], int sourceSize, int face )
{
	int mipSize;
	float cosineLimit;
	vec3_t dir;
	int x, y;

	assert( size > 1 );
	assert( sourceSize == CUBE_MAP_HIGH_MIP_SIZE );
	mipSize = size >> 1;
	cosineLimit = Image_CubeMapMipCosine( mipSize );
	if ( mipSize == 1 )
	{
		Image_CubeMapDir( face, dir );
		Image_FilterCubeMapPixel( outPixels, dir, sourcePixels, sourceSize, cosineLimit );
		return;
	}
	for ( y = 0; y < mipSize; y++ )
	{
		for ( x = 0; x < mipSize; x++ )
		{
			Image_CubeMapDir( face, x, y, mipSize, dir );
			Image_FilterCubeMapPixel( &outPixels[(y * mipSize + x) * 4], dir, sourcePixels, sourceSize, cosineLimit );
		}
	}
}
