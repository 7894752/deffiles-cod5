/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of NormalMapGenFloat.obj (..\NormalMapFilter\NormalMapGenFloat.cpp in the 7.83 debug library):
 * the floating point normal map conversion of nvNormalMapInterface - colour to height (alpha) conversion, the normal map
 * driver over NormalMapMaker32F and the depth line / depth map integration helpers.  Rewritten statement by statement
 * from the /Od twin of this object in the public 7.83 debug library (nvDXTlibMTd.lib, CodeView local names and block
 * scopes) and verified against the 7.83 release object.
 */

#include <math.h>
#include <stdio.h>
#include <iostream>


#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "NVI_Image32F.h"
#include "NVI_NormalMapMaker32F.h"
#include <dds/nvdxt_options.h>
#include "nvNormalMapInterface.h"


void nvNormalMapInterface::ConvertColorToAlphaHeight( HeightConversionMethods method, nvMatrix<fpPixel> & image )
{
	if ( image.size() == 0 )
		return;

	int width = image.width();
	int height = image.height();

	nvMatrix<fpPixel> pUpdateArray( width, height );

	for ( int y = 0; y < height; y++ )
	{
		for ( int x = 0; x < width; x++ )
		{
			pUpdateArray( y, x ).r = 0;
			pUpdateArray( y, x ).g = 0;
			pUpdateArray( y, x ).b = 0;
			pUpdateArray( y, x ).a = 0;
		}
	}

	float a = 0;
	int hxw = height * width;

	switch ( method )
	{
	case kBiasedRGB:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				float color = GetHeightFromAverageColor( image, y, x );
				a += color;
			}
		}

		a /= hxw;

		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				float na = GetHeightFromAverageColor( image, y, x );
				na = fabs( na - a );
				pUpdateArray( y, x ).a = na;
			}
		}
		break;

	case kAverageRGB:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				float color = GetHeightFromAverageColor( image, y, x );
				fpPixel & p = pUpdateArray( y, x );
				p.a = color;
			}
		}
		break;

	case kRed:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				fpPixel & color = GetColor( image, y, x );
				pUpdateArray( y, x ).a = color.r;
			}
		}
		break;

	case kGreen:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				fpPixel color = GetColor( image, y, x );
				pUpdateArray( y, x ).a = color.g;
			}
		}
		break;

	case kBlue:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				fpPixel color = GetColor( image, y, x );
				pUpdateArray( y, x ).a = color.b;
			}
		}
		break;

	case kMaxRGB:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				fpPixel & c = GetColor( image, y, x );
				fpPixel & p = pUpdateArray( y, x );
				p.a = ulMax( ulMax( c.r, c.g ), c.b );
			}
		}
		break;

	case kColorSpace:
		for ( int y = 0; y < height; y++ )
		{
			for ( int x = 0; x < width; x++ )
			{
				fpPixel & f = GetColor( image, y, x );
				fpPixel & p = pUpdateArray( y, x );
				p.a = ( 1.0 - f.r ) * ( 1.0 - f.g ) * ( 1.0 - f.b );
				p.a = 1.0 - p.a;
			}
		}
		break;

	default:
		MessageBox( NULL, "Unknown color conversion", NULL, MB_OK );
		break;
	}

	image = pUpdateArray;
}


void nvNormalMapInterface::ConvertToNormalMap( NormalMapFilters kerneltype, HeightConversionMethods colorcnv,
											   AlphaResult alpha, float heightScale, int minz, bool wrap,
											   bool bInvertX, bool bInvertY, bool addHeightMap,
											   bool swapRGB, nvMatrix<fpPixel> & image )
{
	int w = image.width();
	int h = image.height();
	float scaleX, scaleY;
	HRESULT hr;
	NVI_Image32F * pSrc;
	NormalMapMaker32F * pMaker;

	if ( colorcnv < kAlphaChannel || colorcnv > kNormalMapToHeightMap )
	{
		char buff[1000];

		sprintf( buff, "Unknown conversion %d", colorcnv );
		MessageBox( NULL, buff, NULL, MB_OK );
		return;
	}

	if ( bInvertX )
		scaleX = -heightScale;
	else
		scaleX = heightScale;

	if ( bInvertY )
		scaleY = -heightScale;
	else
		scaleY = heightScale;

	nvMatrix<float> alpha_save;

	if ( alpha == kAlphaNone )
	{
		alpha_save.resize( w, h );

		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
				alpha_save( i, j ) = image( i, j ).a;
		}
	}

	if ( colorcnv == kNormalize )
	{
		Vec3 n;

		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
				image( i, j ).normalize();
		}
		return;
	}

	if ( colorcnv == kNormalMapToHeightMap )
	{
		ConvertNormalMapToHeight( heightScale, 0, w, h, bInvertX, bInvertY, image );
		return;
	}

	if ( colorcnv != kAlphaChannel )
		ConvertColorToAlphaHeight( colorcnv, image );

	pMaker = new NormalMapMaker32F;

	assert( pMaker != NULL );

	if ( pMaker == NULL )
	{
		MessageBox( NULL, "Couldn't initialize NormalMapMaker!", NULL, MB_OK );
		return;
	}

	ConvolutionKernel kDu, kDv;

	switch ( kerneltype )
	{
	case kFilter9x9:
		pMaker->MakeKernels_9x9( &kDu, &kDv );
		break;
	case kFilter7x7:
		pMaker->MakeKernels_7x7( &kDu, &kDv );
		break;
	case kFilter5x5:
		pMaker->MakeKernels_5x5( &kDu, &kDv );
		break;
	case kFilter4x:
		pMaker->MakeKernels_4x( &kDu, &kDv );
		break;
	case kFilterDuDv:
		pMaker->MakeKernels_3x3Sobel( &kDu, &kDv );
		break;
	case kFilter3x3:
		pMaker->MakeKernels_3x3( &kDu, &kDv );
		break;
	default:
		pMaker->MakeKernels_3x3( &kDu, &kDv );
		break;
	}

	pSrc = new NVI_Image32F;

	if ( pSrc == NULL )
	{
		MessageBox( NULL, "Couldn't initialize image bin!", NULL, MB_OK );
		assert( false );
		return;
	}

	pSrc->m_nSizeX = w;
	pSrc->m_nSizeY = h;
	pSrc->m_pArray = &image;

	hr = pMaker->InitializeConvolver( &kDu, &kDv, &pSrc, wrap );

	assert( hr == 0 );

	if ( kerneltype == kFilterDuDv )
		pMaker->CalcNormalMap_AlphaToDuDv( &pSrc, scaleX, scaleY );
	else if ( addHeightMap )
		pMaker->CalcNormalMap_AddHeightAlpha( &pSrc, scaleX, scaleY );
	else
		pMaker->CalcNormalMap_Alpha( &pSrc, scaleX, scaleY );

	SAFE_DELETE( pMaker );
	SAFE_DELETE( pSrc );

	switch ( alpha )
	{
	case kAlphaClear:
		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
				image( i, j ).a = 0;
		}
		break;

	case kAlphaWhite:
		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
				image( i, j ).a = 1;
		}
		break;

	case kAlphaNone:
		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
				image( i, j ).a = alpha_save( i, j );
		}
		break;
	}

	if ( swapRGB )
	{
		for ( int i = 0; i < h; i++ )
		{
			for ( int j = 0; j < w; j++ )
			{
				fpPixel & fp = image( i, j );
				float r = fp.r;
				float b = fp.b;
				fp.b = r;
				fp.r = b;
			}
		}
	}
}


void BuildDepthLine( nvMatrix<fpPixel> & buf, float * line, int px, int py, int dx, int dy, int sizex, int sizey,
					 int axis, int invert, float factor )
{
	int		x;
	int		i, j;
	float	d, f, pf;
	float	n, nz;

	if ( axis == 0 )
		axis = 1;
	else
		axis = 0;

	j = py * sizex + px;
	i = j;

	d = 0;
	line[0] = d;

	j += dx;
	i += dx;

	pf = 0;

	for ( x = 1; x < sizex; x++ )
	{
		n = buf[i].p[axis];
		nz = buf[i].z;
		n = n / sqrtf( n * n + nz * nz );

		if ( invert )
			n = -n;

		if ( n > -0.01f && n < 0.01f )
			n = 0;

		if ( n > -0.99f && n < 0.99f )
		{
			f = asin( n );
			f = tan( f );
			f *= factor;
			d += ( f + pf ) * 0.5f;
			pf = f;
		}

		line[x] = d;

		j += dx;
		i += dx;
	}
}


void nvNormalMapInterface::BuildDepthMap( nvMatrix<fpPixel> & buf, float * depth, float * line, int px, int py,
										  int dx, int dy, int sizex, int sizey, int axis, int invert, float factor )
{
	int		x, y;
	int		i, j;
	float	d, f, pf;
	float	n, nz;

	for ( x = 0; x < sizex; x++ )
	{
		j = py * sizex + px + x * dx;
		i = j;

		d = line[x];
		depth[j] = d;

		j += dy;
		i += dy;

		pf = 0;

		for ( y = 1; y < sizey; y++ )
		{
			n = buf[i].p[axis];
			nz = buf[i].z;
			n = n / sqrtf( n * n + nz * nz );

			if ( invert )
				n = -n;

			if ( n > -0.01f && n < 0.01f )
				n = 0;

			if ( n > -0.99f && n < 0.99f )
			{
				f = asin( n );
				f = tan( f );
				f *= factor;
				d += ( f + pf ) * 0.5f;
				pf = f;
			}

			depth[j] += d;

			j += dy;
			i += dy;
		}
	}
}


void nvNormalMapInterface::ConvertNormalMapToHeight( float scale, float bias, int width, int height,
                                                     bool bInvertX, bool bInvertY, nvMatrix<fpPixel> & image )
{
	int invert = 0;
	if ( bInvertX )
		invert |= 1;
	if ( bInvertY )
		invert |= 2;

	const int directions = 15;
	float * depth[4] = { NULL, NULL, NULL, NULL };
	for ( int i = 0; i < 4; i++ )
		depth[i] = new float[width * height];

	float * line = new float[width > height ? width : height];

	for ( int i = 0; i < 4; i++ )
	{
		if ( directions & ( 1 << i ) )
			for ( int j = 0; j < width * height; j++ )
				depth[i][j] = 0;
	}

	BuildDepthLine( image, line, 0, 0, width, 1, height, width, 0, invert & 2, scale );
	BuildDepthMap( image, depth[0], line, 0, 0, width, 1, height, width, 0, invert & 1, scale );
	BuildDepthLine( image, line, width - 1, 0, width, -1, height, width, 0, invert & 2, scale );
	BuildDepthMap( image, depth[1], line, width - 1, 0, width, -1, height, width, 0, invert & 1, -scale );
	BuildDepthLine( image, line, 0, 0, 1, width, width, height, 1, invert & 1, scale );
	BuildDepthMap( image, depth[2], line, 0, 0, 1, width, width, height, 1, invert & 2, scale );
	BuildDepthLine( image, line, 0, height - 1, 1, -width, width, height, 1, invert & 1, scale );
	BuildDepthMap( image, depth[3], line, 0, height - 1, 1, -width, width, height, 1, invert & 2, -scale );

	float mind[4], maxd[4];
	for ( int i = 0; i < 4; i++ )
	{
		mind[i] = 1e38f;
		maxd[i] = 0;
	}

	for ( int i = 0; i < 4; i++ )
	{
		if ( directions & ( 1 << i ) )
		{
			int j = 0;
			for ( int y = 0; y < height; y++ )
			{
				for ( int x = 0; x < width; x++, j++ )
				{
					if ( depth[i][j] < mind[i] )
						mind[i] = depth[i][j];
					if ( depth[i][j] > maxd[i] )
						maxd[i] = depth[i][j];
				}
			}
		}
	}

	int j = 0;
	for ( int y = 0; y < height; y++ )
	{
		for ( int x = 0; x < width; x++ )
		{
			float d = 0;
			for ( int i = 0; i < 4; i++ )
			{
				if ( directions & ( 1 << i ) )
				{
					float range = maxd[i] - mind[i];
					if ( range > 0.01f )
						d += ( depth[i][j] - mind[i] ) / range;
				}
			}
			++j;
			d *= 0.25f;
			fpPixel * p = image.pixelsXY( x, y );
			p->r = d;
			p->g = d;
			p->b = d;
		}
	}

	delete [] depth[0];
	delete [] depth[1];
	delete [] depth[2];
	delete [] depth[3];
	delete [] line;
}
