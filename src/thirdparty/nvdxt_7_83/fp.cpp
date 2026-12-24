/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of fp.obj (..\dds\Common\fp.cpp in the 7.83 debug library): the floating point image members of
 * nvDXTCompression - reading a face out of a strip, the DXT encode wrappers over DXTCencode32F, output scale / bias,
 * clamping to the format range and the cube face combiner.  Rewritten statement by statement from the /Od twin of this
 * object in the public 7.83 debug library (nvDXTlibMTd.lib, CodeView local names and block scopes) and verified against
 * the 7.83 release object.  Options offsets follow the June 2005 CompressionOptions
 * headers: light / material link the June code.
 */

#include <assert.h>
#include <string.h>
#include <iostream>

#include <dds/nvdxt_options.h>
#include <dds/ConvertColor.h>
#include <ddraw.h>
#include <d3d9types.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "dds.h"
#include "ulVec3.h"
#include <dxtlib/dxtlib.h>
#include "zfloat.h"
#include "zoom.h"
#include "filt.h"


void nvDXTCompression::readFPImage( nvMatrix<fpPixel> & dstImage, nvMatrix<fpPixel> & srcImage, DWORD offset )
{
	int x, y;

	for ( y = 0; y < dstImage.height(); y++ )
	{
		for ( x = 0; x < dstImage.width(); x++ )
		{
			fpPixel & src = srcImage( y, x + offset );
			fpPixel & dst = dstImage( y, x );

			dst.r = src.r;
			dst.g = src.g;
			dst.b = src.b;
			dst.a = src.a;

			if ( options->bAlphaBorder )
			{
				if ( x == 0 || y == 0 || x == dstImage.width() - 1 || y == dstImage.height() - 1 )
					dst.a = 0;
			}

			if ( options->bBorder )
			{
				if ( x == 0 || y == 0 || x == dstImage.width() - 1 || y == dstImage.height() - 1 )
				{
					dst.r = nvColorConvert::UnsignedToFloat( options->borderColor.r );
					dst.g = nvColorConvert::UnsignedToFloat( options->borderColor.g );
					dst.b = nvColorConvert::UnsignedToFloat( options->borderColor.b );
				}
			}

			if ( options->bBinaryAlpha )
			{
				if ( dst.a <= nvColorConvert::UnsignedToFloat( options->alphaThreshold ) )
					dst.a = 0;
				else
					dst.a = 1;
			}
		}
	}
}


unsigned char * nvDXTCompression::EncodeDXT1( nvMatrix<fpPixel> & imIn, DWORD & dwSize )
{
	DDS_HEADER descIn;
	DDS_HEADER descOut;
	unsigned char * pMem;

	memset( &descIn, 0, sizeof( descIn ) );
	descIn.dwSize = sizeof( descIn );
	descIn.dwWidth = imIn.width();
	descIn.dwHeight = imIn.height();
	descIn.lpSurface = &imIn;
	descIn.lPitch = imIn.width() * sizeof( fpPixel );
	descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
	descIn.ddpfPixelFormat.dwFlags = DDS_RGB;
	descIn.ddpfPixelFormat.dwRGBBitCount = 32;
	descIn.ddpfPixelFormat.dwRBitMask = 0x00ff0000;
	descIn.ddpfPixelFormat.dwGBitMask = 0x0000ff00;
	descIn.ddpfPixelFormat.dwBBitMask = 0x000000ff;

	memset( &descOut, 0, sizeof( descOut ) );
	descOut.dwSize = sizeof( descOut );

	dwSize = DXTCgetEncodeSize( &descIn, kDXT1 );
	pMem = new unsigned char[dwSize];

	DXTCencode32F( &descIn, &descOut, pMem, kDXT1, dwSize );

	return pMem;
}


unsigned char * nvDXTCompression::EncodeDXT1a( nvMatrix<fpPixel> & imIn, DWORD & dwSize )
{
	DDS_HEADER descIn;
	DDS_HEADER descOut;
	unsigned char * pMem;

	memset( &descIn, 0, sizeof( descIn ) );
	descIn.dwSize = sizeof( descIn );
	descIn.dwWidth = imIn.width();
	descIn.dwHeight = imIn.height();
	descIn.lpSurface = &imIn;
	descIn.lPitch = imIn.width() * sizeof( fpPixel );
	descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
	descIn.ddpfPixelFormat.dwFlags = DDS_RGBA;
	descIn.ddpfPixelFormat.dwRGBBitCount = 32;
	descIn.ddpfPixelFormat.dwRBitMask = 0x00ff0000;
	descIn.ddpfPixelFormat.dwGBitMask = 0x0000ff00;
	descIn.ddpfPixelFormat.dwBBitMask = 0x000000ff;
	descIn.ddpfPixelFormat.dwRGBAlphaBitMask = 0xff000000;

	memset( &descOut, 0, sizeof( descOut ) );
	descOut.dwSize = sizeof( descOut );

	dwSize = DXTCgetEncodeSize( &descIn, kDXT1a );
	pMem = new unsigned char[dwSize];
	assert( pMem );

	DXTCencode32F( &descIn, &descOut, pMem, kDXT1a, dwSize );

	return pMem;
}


unsigned char * nvDXTCompression::EncodeDXT3( nvMatrix<fpPixel> & imIn, DWORD & dwSize )
{
	DDS_HEADER descIn;
	DDS_HEADER descOut;
	unsigned char * pMem;

	memset( &descIn, 0, sizeof( descIn ) );
	descIn.dwSize = sizeof( descIn );
	descIn.dwWidth = imIn.width();
	descIn.dwHeight = imIn.height();
	descIn.lpSurface = &imIn;
	descIn.lPitch = imIn.width() * sizeof( fpPixel );
	descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
	descIn.ddpfPixelFormat.dwFlags = DDS_RGBA;
	descIn.ddpfPixelFormat.dwRGBBitCount = 32;
	descIn.ddpfPixelFormat.dwRBitMask = 0x00ff0000;
	descIn.ddpfPixelFormat.dwGBitMask = 0x0000ff00;
	descIn.ddpfPixelFormat.dwBBitMask = 0x000000ff;
	descIn.ddpfPixelFormat.dwRGBAlphaBitMask = 0xff000000;

	memset( &descOut, 0, sizeof( descOut ) );
	descOut.dwSize = sizeof( descOut );

	dwSize = DXTCgetEncodeSize( &descIn, kDXT3 );
	pMem = new unsigned char[dwSize];
	assert( pMem );

	DXTCencode32F( &descIn, &descOut, pMem, kDXT3, dwSize );

	return pMem;
}


unsigned char * nvDXTCompression::EncodeDXT5( nvMatrix<fpPixel> & imIn, DWORD & dwSize )
{
	DDS_HEADER descIn;
	DDS_HEADER descOut;
	unsigned char * pMem;

	memset( &descIn, 0, sizeof( descIn ) );
	descIn.dwSize = sizeof( descIn );
	descIn.dwWidth = imIn.width();
	descIn.dwHeight = imIn.height();
	descIn.lpSurface = &imIn;
	descIn.lPitch = imIn.width() * sizeof( fpPixel );
	descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
	descIn.ddpfPixelFormat.dwFlags = DDS_RGBA;
	descIn.ddpfPixelFormat.dwRGBBitCount = 32;
	descIn.ddpfPixelFormat.dwRBitMask = 0x00ff0000;
	descIn.ddpfPixelFormat.dwGBitMask = 0x0000ff00;
	descIn.ddpfPixelFormat.dwBBitMask = 0x000000ff;
	descIn.ddpfPixelFormat.dwRGBAlphaBitMask = 0xff000000;

	memset( &descOut, 0, sizeof( descOut ) );
	descOut.dwSize = sizeof( descOut );

	dwSize = DXTCgetEncodeSize( &descIn, kDXT5 );
	pMem = new unsigned char[dwSize];
	assert( pMem );

	DXTCencode32F( &descIn, &descOut, pMem, kDXT5, dwSize );

	return pMem;
}


int GetDXTRegistry( const char *name, DWORD defaultValue );

void nvDXTCompression::WriteFPFormat( void *& pI, DWORD textureFormat, fpImage & imIn, int miplevel,
	DWORD & size, unsigned char autoGeneratePalette, rgba_t *color_palette, int paletteSize, nvCodeData & cmp_data,
	MIPcallback mipMapRoutine, FileWriteCallback fileWriteRoutine )
{
	int i, x, y;
	pI = 0;
	switch ( textureFormat )
	{
	case kDXT1a:
		pI = EncodeDXT1a( imIn, size );
		break;
	case kDXT3:
		pI = EncodeDXT3( imIn, size );
		break;
	case kDXT5:
		pI = EncodeDXT5( imIn, size );
		break;
	case kDXT1:
		pI = EncodeDXT1( imIn, size );
		break;
	case k8c:
	case k8a:
	case k4c:
	case k4a:
		{
			int alpha_bits = 8;
			int dither_bits = 4;
			bool bIncludeAlphaInPalette;
			if ( textureFormat == k8a || textureFormat == k4a )
				bIncludeAlphaInPalette = true;
			else
				bIncludeAlphaInPalette = false;
			if ( miplevel == 0 && autoGeneratePalette == false )
			{
				pI = ConvertToIndexed32F( imIn, cmp_data, alpha_bits, dither_bits, options->bDitherMip0 != 0,
					bIncludeAlphaInPalette, paletteSize );
			}
			else
			{
				if ( miplevel == 0 && autoGeneratePalette == true )
				{
					cmp_data.nCodes = paletteSize;
					if ( bIncludeAlphaInPalette )
						cmp_data.nComponents = 4;
					else
						cmp_data.nComponents = 3;
					cmp_data.vectorWidth = 1;
					cmp_data.vectorHeight = 1;
					cmp_data.codes.clear();
					if ( cmp_data.nComponents == 3 )
					{
						for ( int i = 0; i < paletteSize; i++ )
						{
							rgba_t & e = color_palette[i];
							cmp_data.codes.push_back( e.r );
							cmp_data.codes.push_back( e.g );
							cmp_data.codes.push_back( e.b );
						}
					}
					else
					{
						for ( int i = 0; i < paletteSize; i++ )
						{
							rgba_t & e = color_palette[i];
							cmp_data.codes.push_back( e.r );
							cmp_data.codes.push_back( e.g );
							cmp_data.codes.push_back( e.b );
							cmp_data.codes.push_back( e.a );
						}
					}
				}
				pI = ConvertToIndexedMIP32F( imIn, cmp_data, alpha_bits, dither_bits, options->bDitherColor != 0,
					bIncludeAlphaInPalette, paletteSize );
			}
			size = imIn.width() * imIn.height();
			if ( paletteSize == 16 )
			{
				size = imIn.width() * imIn.height() / 2;
				if ( size == 0 )
					size = 1;
			}
			if ( miplevel == 0 )
			{
				if ( autoGeneratePalette == false )
				{
					if ( cmp_data.nComponents == 3 )
					{
						for ( int i = 0; i < cmp_data.nCodes; i++ )
						{
							color_palette[i].r = cmp_data.codes[i * 3];
							color_palette[i].g = cmp_data.codes[i * 3 + 1];
							color_palette[i].b = cmp_data.codes[i * 3 + 2];
							color_palette[i].a = 255;
						}
					}
					else
					{
						for ( int i = 0; i < cmp_data.nCodes; i++ )
						{
							color_palette[i].r = cmp_data.codes[i * 4];
							color_palette[i].g = cmp_data.codes[i * 4 + 1];
							color_palette[i].b = cmp_data.codes[i * 4 + 2];
							color_palette[i].a = cmp_data.codes[i * 4 + 3];
						}
					}
				}
				if ( mipMapRoutine )
					mipMapRoutine( color_palette, 0, paletteSize * sizeof(rgba_t), 4, paletteSize, options->user_data );
				else if ( fileWriteRoutine )
					writeRGBimage( color_palette, paletteSize * sizeof(rgba_t), fileWriteRoutine );
			}
		}
		break;
	case k4444:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			unsigned short *dest = (unsigned short *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					DWORD r, g, b, a;
					a = nvColorConvert::FloatToUnsigned( src.a, 4 );
					r = nvColorConvert::FloatToUnsigned( src.r, 4 );
					g = nvColorConvert::FloatToUnsigned( src.g, 4 );
					b = nvColorConvert::FloatToUnsigned( src.b, 4 );
					*dest++ = (unsigned short)( ( a << 12 ) | ( r << 8 ) | ( g << 4 ) | b );
				}
			}
		}
		break;
	case k1555:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			unsigned short *dest = (unsigned short *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					DWORD r, g, b, a;
					float at = nvColorConvert::UnsignedToFloat( options->alphaThreshold );
					if ( src.a <= at )
						a = 0;
					else
						a = 1;
					r = nvColorConvert::FloatToUnsigned( src.r, 5 );
					g = nvColorConvert::FloatToUnsigned( src.g, 5 );
					b = nvColorConvert::FloatToUnsigned( src.b, 5 );
					*dest++ = (unsigned short)( ( a << 15 ) | ( r << 10 ) | ( g << 5 ) | b );
				}
			}
		}
		break;
	case k555:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			unsigned short *dest = (unsigned short *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					DWORD r, g, b, a;
					r = nvColorConvert::FloatToUnsigned( src.r, 5 );
					g = nvColorConvert::FloatToUnsigned( src.g, 5 );
					b = nvColorConvert::FloatToUnsigned( src.b, 5 );
					*dest++ = (unsigned short)( ( r << 10 ) | ( g << 5 ) | b );
				}
			}
		}
		break;
	case kV8U8:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			char *dest = (char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToSigned( src.r );
					*dest++ = nvColorConvert::FloatToSigned( src.g );
				}
			}
		}
		break;
	case kCxV8U8:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToSigned( src.r );
					*dest++ = nvColorConvert::FloatToSigned( src.g );
				}
			}
		}
		break;
	case k565:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[imIn.width() * imIn.height() * 2];
			unsigned short *dest = (unsigned short *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					DWORD r, g, b, a;
					r = nvColorConvert::FloatToUnsigned( src.r, 5 );
					g = nvColorConvert::FloatToUnsigned( src.g, 6 );
					b = nvColorConvert::FloatToUnsigned( src.b, 5 );
					*dest++ = (unsigned short)( ( r << 11 ) | ( g << 5 ) | b );
				}
			}
		}
		break;
	case k8888:
		size = imIn.width() * imIn.height() * 4;
		pI = new unsigned char[imIn.width() * imIn.height() * 4];
		{
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					if ( options->bRGBE )
					{
						rgba_t rgbe;
						nvColorConvert::FloatToRGBE( rgbe, src );
						*dest++ = rgbe.b;
						*dest++ = rgbe.g;
						*dest++ = rgbe.r;
						*dest++ = rgbe.a;
					}
					else
					{
						*dest++ = nvColorConvert::FloatToUnsigned( src.b );
						*dest++ = nvColorConvert::FloatToUnsigned( src.g );
						*dest++ = nvColorConvert::FloatToUnsigned( src.r );
						*dest++ = nvColorConvert::FloatToUnsigned( src.a );
					}
				}
			}
		}
		break;
	case kQ8W8V8U8:
		size = imIn.width() * imIn.height() * 4;
		pI = new unsigned char[imIn.width() * imIn.height() * 4];
		{
			char *dest = (char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToSigned( src.r );
					*dest++ = nvColorConvert::FloatToSigned( src.g );
					*dest++ = nvColorConvert::FloatToSigned( src.b );
					*dest++ = nvColorConvert::FloatToSigned( src.a );
				}
			}
		}
		break;
	case k888:
		size = imIn.width() * imIn.height() * 3;
		pI = new unsigned char[imIn.width() * imIn.height() * 3];
		{
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToUnsigned( src.b );
					*dest++ = nvColorConvert::FloatToUnsigned( src.g );
					*dest++ = nvColorConvert::FloatToUnsigned( src.r );
				}
			}
		}
		break;
	case kA8:
		{
			size = imIn.width() * imIn.height();
			pI = new unsigned char[imIn.width() * imIn.height()];
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					if ( options->normalMap.heightConversionMethod == kAverageRGB )
						*dest++ = nvColorConvert::FloatToUnsigned( (src.r + src.g + src.b) / 3.0 );
					else
						*dest++ = nvColorConvert::FloatToUnsigned( src.a );
				}
			}
		}
		break;
	case kA8L8:
		{
			size = imIn.width() * imIn.height() * 2;
			pI = new unsigned char[size];
			int bCalcLuminance = GetDXTRegistry( "g_b_calc_luminance", 1 );
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					if ( bCalcLuminance )
					{
						double r = src.r;
						double g = src.g;
						double b = src.b;
						double L = r * 0.299 + g * 0.587 + g * 0.114;
						*dest++ = nvColorConvert::FloatToUnsigned( L );
					}
					else
						*dest++ = nvColorConvert::FloatToUnsigned( src.r );
					*dest++ = nvColorConvert::FloatToUnsigned( src.a );
				}
			}
		}
		break;
	case kL8:
		{
			size = imIn.width() * imIn.height();
			pI = new unsigned char[size];
			unsigned char *dest = (unsigned char *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					double r = src.r;
					double g = src.g;
					double b = src.b;
					double L;
					L = r * 0.299 + g * 0.587 + g * 0.114;
					*dest++ = nvColorConvert::FloatToUnsigned( L, 255 );
				}
			}
		}
		break;
	case kR32F:
		size = imIn.width() * imIn.height() * 4;
		pI = new unsigned char[size];
		{
			float *dest = (float *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = src.r;
				}
			}
		}
		break;
	case kA32B32G32R32F:
		size = imIn.width() * imIn.height() * 16;
		pI = new unsigned char[size];
		{
			float *dest = (float *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = src.r;
					*dest++ = src.g;
					*dest++ = src.b;
					*dest++ = src.a;
				}
			}
		}
		break;
	case kA16B16G16R16F:
		size = imIn.width() * imIn.height() * 8;
		pI = new unsigned char[imIn.width() * imIn.height() * 8];
		{
			unsigned short *dest = (unsigned short *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToHalf( src.r );
					*dest++ = nvColorConvert::FloatToHalf( src.g );
					*dest++ = nvColorConvert::FloatToHalf( src.b );
					*dest++ = nvColorConvert::FloatToHalf( src.a );
				}
			}
		}
		break;
	case kR16F:
		size = imIn.width() * imIn.height() * 4;
		pI = new unsigned char[size];
		{
			float *dest = (float *)pI;
			for ( int i = 0; i < imIn.height(); i++ )
			{
				for ( int j = 0; j < imIn.width(); j++ )
				{
					fpPixel & src = imIn( i, j );
					*dest++ = nvColorConvert::FloatToHalf( src.r );
				}
			}
		}
		break;
	}
}


void nvDXTCompression::ScaleAndBias( fpImage & srcImage )
{
	if ( options->outputScale.r != 1.0 || options->outputScale.g != 1.0 ||
		 options->outputScale.b != 1.0 || options->outputScale.a != 1.0 )
		srcImage.Scale( options->outputScale );

	if ( options->outputBias.r != 0.0 || options->outputBias.g != 0.0 ||
		 options->outputBias.b != 0.0 || options->outputBias.a != 0.0 )
		srcImage.Bias( options->outputBias );
}


void nvDXTCompression::ClampToFormat( nvMatrix<fpPixel> & srcImage )
{
	switch ( options->textureFormat )
	{
	case kDXT1:
	case kDXT1a:
	case kDXT3:
	case kDXT5:
	case k4444:
	case k1555:
	case k565:
	case k8888:
	case k888:
	case k555:
	case k8c:
	case kA8:
	case k4c:
	case kA8L8:
	case kL8:
	case k8a:
	case k4a:
		{
			fpPixel lo( 0, 0, 0, 0 );
			fpPixel hi( 1, 1, 1, 1 );

			if ( options->bOutputWrap )
				srcImage.Wrap( lo, hi );

			srcImage.Clamp( lo, hi );
		}
		break;

	case kV8U8:
	case kCxV8U8:
	case kQ8W8V8U8:
		{
			fpPixel lo( -1, -1, -1, -1 );
			fpPixel hi( 1, 1, 1, 1 );

			if ( options->bOutputWrap )
				srcImage.Wrap( lo, hi );

			srcImage.Clamp( lo, hi );
		}
		break;
	}
}


void SetCustomFilter( float filter[5][5], float div, float bias );

long nvDXTCompression::writeFile32F( fpImage & srcImage, MIPcallback mipMapRoutine, FileWriteCallback fileWriteRoutine )
{
	assert( options );
	if ( options->textureType == kTextureTypeVolume )
		return writeFileVolume32F( srcImage, mipMapRoutine, fileWriteRoutine );

	fpImage imIn;
	int width = srcImage.width();
	int height = srcImage.height();
	bool bUseMipMaps = false;
	switch ( options->mipMapGeneration )
	{
	case kGenerateMipMaps:
		bUseMipMaps = true;
		break;
	case kNoMipMaps:
		bUseMipMaps = false;
		break;
	case kUseExistingMipMaps:
		width = NextMip( width );
		bUseMipMaps = true;
		break;
	}

	int depth = 0;
	int nfaces = 1;
	if ( options->textureType == kTextureTypeCube )
	{
		nfaces = 6;
		width /= 6;
	}
	else if ( options->textureType == kTextureTypeVolume )
	{
		nfaces = width / height;
		depth = nfaces;
		width = height;
	}

	DXTSetWeight();
	DWORD offset = 0;
	switch ( options->textureFormat )
	{
	case kDXT1:
	case kDXT1a:
	case kDXT3:
	case kDXT5:
		if ( !IsMultiple4( width ) || !IsMultiple4( height ) )
			return -1;
		break;
	}
	imIn.resize( width, height );
	int paletteSize = 0;
	DWORD size;
	bool bIsCompressed;
	D3DFORMAT fmt;
	switch ( options->textureFormat )
	{
	case kDXT1a:
		fmt = D3DFMT_DXT1;
		bIsCompressed = true;
		break;
	case kDXT3:
		fmt = D3DFMT_DXT3;
		bIsCompressed = true;
		break;
	case kDXT5:
		fmt = D3DFMT_DXT5;
		bIsCompressed = true;
		break;
	case kDXT1:
		fmt = D3DFMT_DXT1;
		bIsCompressed = true;
		break;
	case k4444:
		fmt = D3DFMT_X4R4G4B4;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case k1555:
		fmt = D3DFMT_A1R5G5B5;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case k565:
		fmt = D3DFMT_R5G6B5;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case k555:
		fmt = D3DFMT_X1R5G5B5;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case kV8U8:
		fmt = D3DFMT_V8U8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case kCxV8U8:
		fmt = D3DFMT_CxV8U8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case k8888:
		fmt = D3DFMT_A8R8G8B8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 4;
		break;
	case kQ8W8V8U8:
		fmt = D3DFMT_Q8W8V8U8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 4;
		break;
	case k888:
		fmt = D3DFMT_R8G8B8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 3;
		break;
	case k8c:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height();
		paletteSize = 256;
		break;
	case k8a:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height();
		paletteSize = 256;
		break;
	case k4c:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() / 2;
		paletteSize = 16;
		break;
	case k4a:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() / 2;
		paletteSize = 16;
		break;
	case kA8:
		fmt = D3DFMT_A8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height();
		break;
	case kA8L8:
		fmt = D3DFMT_A8L8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	case kL8:
		fmt = D3DFMT_L8;
		bIsCompressed = false;
		size = imIn.width() * imIn.height();
		break;
	case kR32F:
		fmt = D3DFMT_R32F;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 4;
		break;
	case kA32B32G32R32F:
		fmt = D3DFMT_A32B32G32R32F;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 16;
		break;
	case kA16B16G16R16F:
		fmt = D3DFMT_A16B16G16R16F;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 8;
		break;
	case kR16F:
		fmt = D3DFMT_R16F;
		bIsCompressed = false;
		size = imIn.width() * imIn.height() * 2;
		break;
	}

	if ( fileWriteRoutine )
	{
		if ( bIsCompressed )
		{
			size = DXTCgetEncodeSize( width, height, options->textureFormat );
			writeDXTCbegin( width, height, depth, size, options->textureFormat, fileWriteRoutine );
		}
		else
			writeRGBbegin( width, height, depth, size, options->textureFormat, fmt, fileWriteRoutine );
	}

	SetCustomFilter( options->custom_filter_data.filter, options->custom_filter_data.div, options->custom_filter_data.bias );
	sharpen.unsharp_init( options->unsharp_data.radius, options->unsharp_data.amount, options->unsharp_data.threshold );
	sharpen.xsharpen_init( options->xsharp_data.strength, options->xsharp_data.threshold );

	float gamma;
	if ( options->bEnableFilterGamma )
		gamma = options->filterGamma;
	else
		gamma = 0;
	int start_width = width;
	int start_height = height;
	nvCodeData cmp_data;
	cmp_data.codes.clear();
	cmp_data.nCodes = 0;

	for ( int f = 0; f < nfaces; f++ )
	{
		width = start_width;
		height = start_height;
		imIn.resize( width, height );
		if ( options->mipMapGeneration == kUseExistingMipMaps )
			offset = f * width * 2;
		else
			offset = f * width;
		readFPImage( imIn, srcImage, offset );
		if ( options->normalMap.bEnableNormalMapConversion )
			ConvertToNormalMap( options->normalMap.filterKernel, options->normalMap.heightConversionMethod,
				options->normalMap.alphaResult, options->normalMap.scale, options->normalMap.minz, options->normalMap.bWrap,
				options->normalMap.bInvertX, options->normalMap.bInvertY, options->normalMap.bAddHeightMap,
				options->normalMap.bNormalMapSwapRGB, imIn );
		ScaleAndBias( imIn );

		Window_box a, b;
		Mapping m;
		int xyflag, yxflag, mono, nocoerce, nchan, square, intscale, keepzeros;
		CFloat apicF, bpicF;
		bool bUseMapping = false;
		fpImage fpsave_original;
		Zoom zoom;
		Filt *xfilt, *yfilt, xf, yf;

		zoom.premultiplied = options->bAlphaModulate;
		if ( bUseMipMaps )
		{
			bRescaling = true;
			a.x0 = b.x0 = PIC_UNDEFINED;
			a.x1 = b.x1 = PIC_UNDEFINED;
			m.sx = 0.;
			square = 0;
			intscale = 0;
			mono = 0;
			xyflag = 0;
			yxflag = 0;
			nocoerce = 0;
			keepzeros = 0;
			bpicF.set_nchan( 4 );
			xfilt = filt_find( options->mipFilterType );
			yfilt = filt_find( options->mipFilterType );
			xf = *xfilt; xfilt = &xf;
			yf = *yfilt; yfilt = &yf;
			if ( options->bOverrideFilterWidth )
			{
				if ( options->filterWidth >= 0 )
				{
					xfilt->supp = options->filterWidth;
					yfilt->supp = options->filterWidth;
				}
				if ( options->filterBlur >= 0 )
				{
					xfilt->blur = options->filterBlur;
					yfilt->blur = options->filterBlur;
				}
			}
			zoom.SetOutSize( PIXEL4 );
			fpsave_original = imIn;
			apicF.SetImageData( fpsave_original, gamma );
			if ( xyflag ) zoom.zoom_xy = 1;
			if ( yxflag ) zoom.zoom_xy = 0;
			zoom.zoom_coerce = !nocoerce;
			zoom.zoom_trimzeros = !keepzeros;
			nchan = apicF.get_nchan();
			if ( nchan == PIC_UNDEFINED )
			{
				nchan = mono ? 1 : 3;
				apicF.set_nchan( nchan );
			}
			bpicF.set_nchan( nchan );
			if ( a.x0 == PIC_UNDEFINED ) pic_get_window( &apicF, (Window *)&a );
			if ( a.x1 == PIC_UNDEFINED ) zoom.window_box_set_max( &a );
			bRescaling = false;
		}
		bool end = false;
		int miplevel = 0;
		float beta = options->fadeAmount / 100.0f;
		float alpha = 1.0f - beta;
		float accum_alpha = alpha;
		while ( !end )
		{
			SharpenFilterTypes ft = options->sharpenFilterType;
			if ( options->sharpenFilterType != kSharpenFilterNone )
			{
				int nPasses = options->sharpening_passes_per_mip_level[miplevel];
				for ( int i = 0; i < nPasses; i++ )
					sharpen.FilterImage32F( imIn, options->sharpenFilterType );
			}
			bool doDither = false;
			if ( miplevel == 0 )
			{
				if ( options->bDitherMip0 )
					doDither = true;
			}
			else if ( options->bDitherColor )
				doDither = true;

			if ( options->bNormalizeTexels || ( options->normalMap.bEnableNormalMapConversion &&
				 options->normalMap.filterKernel != kFilterDuDv ) )
			{
				for ( int y = 0; y < imIn.height(); y++ )
				{
					for ( int x = 0; x < imIn.width(); x++ )
					{
						fpPixel & src = imIn( y, x );
						if ( src.r != 0 || src.g != 0 || src.b != 0 )
						{
							Vec3f n( src.r, src.g, src.b );
							n.normalize();
							src.r = n.x;
							src.g = n.y;
							src.b = n.z;
						}
						else
						{
							src.r = 0;
							src.g = 0;
							src.b = 1;
						}
					}
				}
			}
			void *pI;
			ClampToFormat( imIn );
			WriteFPFormat( pI, options->textureFormat, imIn, miplevel, size, options->autoGeneratePalette,
				options->color_palette, paletteSize, cmp_data, mipMapRoutine, fileWriteRoutine );
			if ( mipMapRoutine )
				mipMapRoutine( pI, miplevel, size, imIn.width(), imIn.height(), options->user_data );
			else if ( fileWriteRoutine )
			{
				if ( bIsCompressed )
					writeDXTCimage( pI, size, fileWriteRoutine );
				else
					writeRGBimage( pI, size, fileWriteRoutine );
			}
			delete [] pI;
			pI = 0;
			++miplevel;
			if ( options->bUserSpecifiedFadingAmounts == true )
				accum_alpha = options->userFadingAmounts[miplevel];
			beta = 1.0f - accum_alpha;

			if ( bUseMipMaps && ( width > 1 || height > 1 ) )
			{
				if ( options->mipMapGeneration == kUseExistingMipMaps )
				{
					offset += width;
					width = NextMip( width );
					height = NextMip( height );
					imIn.resize( width, height );
					readFPImage( imIn, srcImage, offset );
				}
				else
				{
					b.x0 = 0;
					b.y0 = 0;
					b.nx = NextMip( imIn.width() );
					b.ny = NextMip( imIn.height() );
					zoom.window_box_set_max( &b );
					bpicF.CreateImage( b.nx, b.ny );
					if ( !bUseMapping )
						zoom.zoom_opt( &apicF, &a, &bpicF, &b, xfilt, yfilt, square, intscale );
					else
						zoom.zoom_continuous( &apicF, &a, &bpicF, &b, &m, xfilt, yfilt );
					imIn = bpicF.Lock( gamma );
					bpicF.UnLock();
					bpicF.FreeImage();
					width = NextMip( width );
					height = NextMip( height );
				}
				if ( options->bAlphaBorder )
				{
					int x, y;
					for ( y = 0; y < imIn.height(); y++ )
					{
						x = 0;
						imIn( y, x ).a = 0;
						x = imIn.width() - 1;
						imIn( y, x ).a = 0;
					}
					for ( x = 0; x < imIn.width(); x++ )
					{
						y = 0;
						imIn( y, x ).a = 0;
						y = imIn.height() - 1;
						imIn( y, x ).a = 0;
					}
				}
				if ( options->bAlphaBorderLeft )
				{
					int x, y;
					for ( y = 0; y < imIn.height(); y++ )
					{
						x = 0;
						imIn( y, x ).a = 0;
					}
				}
				if ( options->bAlphaBorderRight )
				{
					int x, y;
					for ( y = 0; y < imIn.height(); y++ )
					{
						x = 0;
						imIn( y, x ).a = 0;
						x = imIn.width() - 1;
						imIn( y, x ).a = 0;
					}
					for ( x = 0; x < imIn.width(); x++ )
					{
						y = 0;
						imIn( y, x ).a = 0;
						y = imIn.height() - 1;
						imIn( y, x ).a = 0;
					}
				}
				if ( options->bAlphaBorderTop )
				{
					int x, y;
					for ( x = 0; x < imIn.width(); x++ )
					{
						y = 0;
						imIn( y, x ).a = 0;
					}
				}
				if ( options->bAlphaBorderBottom )
				{
					int x, y;
					for ( x = 0; x < imIn.width(); x++ )
					{
						y = imIn.height() - 1;
						imIn( y, x ).a = 0;
					}
				}
				if ( options->bBorder )
				{
					for ( int c = 0; c <= 2; c++ )
					{
						int x, y;
						float fbc = options->borderColor.rgba[c] / 255.0;
						for ( y = 0; y < imIn.height(); y++ )
						{
							x = 0;
							imIn( y, x ).p[c] = fbc;
							x = imIn.width() - 1;
							imIn( y, x ).p[c] = fbc;
						}
						for ( x = 0; x < imIn.width(); x++ )
						{
							y = 0;
							imIn( y, x ).p[c] = fbc;
							y = imIn.height() - 1;
							imIn( y, x ).p[c] = fbc;
						}
					}
				}
				if ( miplevel >= options->fadeToDelay )
				{
					if ( options->bFadeColor )
					{
						if ( options->bNormalizeTexels )
						{
							for ( int y = 0; y < imIn.height(); y++ )
							{
								for ( int x = 0; x < imIn.width(); x++ )
								{
									fpPixel & src = imIn( y, x );
									if ( src.r != 0 || src.g != 0 || src.b != 0 )
									{
										Vec3f n( src.r, src.g, src.b );
										n.normalize();
										src.r = n.x;
										src.g = n.y;
										src.b = n.z;
									}
								}
							}
						}
						else if ( options->textureFormat == kV8U8 )
						{
							for ( int y = 0; y < imIn.height(); y++ )
							{
								for ( int x = 0; x < imIn.width(); x++ )
								{
									fpPixel & src = imIn( y, x );
									float nX = src.r, nY = src.g, nZ = 1.0f;
									nX *= accum_alpha;
									nY *= accum_alpha;
									src.r = nX;
									src.g = nY;
								}
							}
						}
						else
						{
							for ( int y = 0; y < imIn.height(); y++ )
							{
								for ( int x = 0; x < imIn.width(); x++ )
								{
									fpPixel & src = imIn( y, x );
									src.b = accum_alpha * src.b + options->fadeToColor.b / 255.0 * beta;
									src.g = accum_alpha * src.g + options->fadeToColor.g / 255.0 * beta;
									src.r = accum_alpha * src.r + options->fadeToColor.r / 255.0 * beta;
								}
							}
						}
					}
					if ( options->bFadeAlpha )
					{
						for ( int y = 0; y < imIn.height(); y++ )
						{
							for ( int x = 0; x < imIn.width(); x++ )
							{
								fpPixel & src = imIn( y, x );
								src.a = accum_alpha * src.a + options->fadeToColor.a / 255.0 * beta;
							}
						}
					}
					accum_alpha *= alpha;
				}
				if ( options->bBinaryAlpha )
				{
					for ( int y = 0; y < imIn.height(); y++ )
					{
						for ( int x = 0; x < imIn.width(); x++ )
						{
							fpPixel & src = imIn( y, x );
							if ( src.a <= options->alphaThreshold / 255.0 )
								src.a = 0;
							else
								src.a = 1;
						}
					}
				}
			}
			else
				end = true;
			if ( options->specifiedMipMaps > 0 && miplevel >= options->specifiedMipMaps )
				end = true;
		}
	}
	return 1;
}


void nvDXTCompression::ProcessAndWriteImage32F( fpImage & imIn, DWORD textureFormat, MIPcallback mipMapRoutine,
	FileWriteCallback fileWriteRoutine, bool bIsCompressed, DWORD size, int miplevel, float alpha,
	float beta, float accum_alpha )
{
	if ( options->bAlphaBorder )
	{
		int x, y;
		for ( y = 0; y < imIn.height(); y++ )
		{
			x = 0;
			imIn( y, x ).a = 0;
			x = imIn.width() - 1;
			imIn( y, x ).a = 0;
		}
		for ( x = 0; x < imIn.width(); x++ )
		{
			y = 0;
			imIn( y, x ).a = 0;
			y = imIn.height() - 1;
			imIn( y, x ).a = 0;
		}
	}
	if ( options->bBorder )
	{
		for ( int c = 0; c <= 2; c++ )
		{
			int x, y;
			float fbc = options->borderColor.rgba[c] / 255.0;
			for ( y = 0; y < imIn.height(); y++ )
			{
				x = 0;
				imIn( y, x ).p[c] = fbc;
				x = imIn.width() - 1;
				imIn( y, x ).p[c] = fbc;
			}
			for ( x = 0; x < imIn.width(); x++ )
			{
				y = 0;
				imIn( y, x ).p[c] = fbc;
				y = imIn.height() - 1;
				imIn( y, x ).p[c] = fbc;
			}
		}
	}
	if ( miplevel >= options->fadeToDelay )
	{
		if ( options->bFadeColor )
		{
			if ( options->bNormalizeTexels )
			{
				for ( int y = 0; y < imIn.height(); y++ )
				{
					for ( int x = 0; x < imIn.width(); x++ )
					{
						fpPixel & src = imIn( y, x );
						if ( src.r != 0 || src.g != 0 || src.b != 0 )
						{
							Vec3f n( src.r, src.g, src.b );
							n.x *= accum_alpha;
							n.y *= accum_alpha;
							n.z *= beta;
							n.normalize();
							src.r = n.x;
							src.g = n.y;
							src.b = n.z;
						}
					}
				}
			}
			else if ( options->textureFormat == kV8U8 )
			{
				for ( int y = 0; y < imIn.height(); y++ )
				{
					for ( int x = 0; x < imIn.width(); x++ )
					{
						fpPixel & src = imIn( y, x );
						float nX = src.r, nY = src.g, nZ = 1.0f;
						nX *= accum_alpha;
						nY *= accum_alpha;
						src.r = nX;
						src.g = nY;
					}
				}
			}
			else
			{
				for ( int y = 0; y < imIn.height(); y++ )
				{
					for ( int x = 0; x < imIn.width(); x++ )
					{
						fpPixel & src = imIn( y, x );
						src.r = accum_alpha * src.r + options->fadeToColor.r / 255.0 * beta;
						src.g = accum_alpha * src.g + options->fadeToColor.g / 255.0 * beta;
						src.b = accum_alpha * src.b + options->fadeToColor.b / 255.0 * beta;
					}
				}
			}
		}
		if ( options->bFadeAlpha )
		{
			for ( int y = 0; y < imIn.height(); y++ )
			{
				for ( int x = 0; x < imIn.width(); x++ )
				{
					fpPixel & src = imIn( y, x );
					src.a = accum_alpha * src.a + options->fadeToColor.a / 255.0 * beta;
				}
			}
		}
	}
	if ( options->bBinaryAlpha )
	{
		for ( int y = 0; y < imIn.height(); y++ )
		{
			for ( int x = 0; x < imIn.width(); x++ )
			{
				fpPixel & src = imIn( y, x );
				if ( src.a <= options->alphaThreshold / 255.0 )
					src.a = 0;
				else
					src.a = 1;
			}
		}
	}
	SharpenFilterTypes ft = options->sharpenFilterType;
	if ( options->sharpenFilterType != kSharpenFilterNone )
	{
		int nPasses = options->sharpening_passes_per_mip_level[miplevel];
		for ( int i = 0; i < nPasses; i++ )
			sharpen.FilterImage32F( imIn, options->sharpenFilterType );
	}
	bool doDither = false;
	if ( miplevel == 0 )
	{
		if ( options->bDitherMip0 )
			doDither = true;
	}
	else if ( options->bDitherColor )
		doDither = true;
	if ( doDither )
		ditherImage( imIn );

	if ( options->bNormalizeTexels || ( options->normalMap.bEnableNormalMapConversion &&
		 options->normalMap.filterKernel != kFilterDuDv ) )
	{
		for ( int y = 0; y < imIn.height(); y++ )
		{
			for ( int x = 0; x < imIn.width(); x++ )
			{
				fpPixel & src = imIn( y, x );
				if ( src.r != 0 || src.g != 0 || src.b != 0 )
				{
					Vec3f n( src.r, src.g, src.b );
					n.normalize();
					src.r = n.x;
					src.g = n.y;
					src.b = n.z;
				}
				else
				{
					src.r = 0;
					src.g = 0;
					src.b = 1;
				}
			}
		}
	}
	void *pI = 0;
	ClampToFormat( imIn );
	nvCodeData dummy;
	WriteFPFormat( pI, textureFormat, imIn, miplevel, size, 0, 0, 0, dummy, 0, fileWriteRoutine );
	if ( mipMapRoutine )
		mipMapRoutine( pI, miplevel, size, imIn.width(), imIn.height(), options->user_data );
	else if ( fileWriteRoutine )
	{
		if ( bIsCompressed )
			writeDXTCimage( pI, size, fileWriteRoutine );
		else
			writeRGBimage( pI, size, fileWriteRoutine );
	}
	delete [] pI;
}


void nvDXTCompression::CombineFaces32F( nvMatrix<fpPixel> & imIn0, nvMatrix<fpPixel> & imIn1, nvMatrix<fpPixel> & imOut )
{
	for ( int i = 0; i < imIn0.height(); i++ )
	{
		for ( int j = 0; j < imIn0.width(); j++ )
		{
			fpPixel & src0 = imIn0( i, j );
			fpPixel & src1 = imIn1( i, j );
			fpPixel & dst = imOut( i, j );

			dst.r = ( src0.r + src1.r ) / 2.0;
			dst.g = ( src0.g + src1.g ) / 2.0;
			dst.b = ( src0.b + src1.b ) / 2.0;
			dst.a = ( src0.a + src1.a ) / 2.0;
		}
	}
}


void nvDXTCompression::ScaleImage32F( fpImage & imIn )
{
	Window_box a, b;
	Mapping m;
	int xyflag, yxflag, mono, nocoerce, nchan, square, intscale, keepzeros;
	CFloat apicF, bpicF;
	bool bUseMapping = false;
	Zoom zoom;
	Filt *xfilt, *yfilt, xf, yf;
	float gamma;

	zoom.premultiplied = options->bAlphaModulate;
	int mwidth = NextMip( imIn.width() );
	int mheight = NextMip( imIn.height() );
	bRescaling = true;
	a.x0 = b.x0 = PIC_UNDEFINED;
	a.x1 = b.x1 = PIC_UNDEFINED;
	m.sx = 0.;
	square = 0;
	intscale = 0;
	mono = 0;
	xyflag = 0;
	yxflag = 0;
	nocoerce = 0;
	keepzeros = 0;
	bpicF.set_nchan( 4 );
	xfilt = filt_find( options->mipFilterType );
	yfilt = filt_find( options->mipFilterType );
	xf = *xfilt; xfilt = &xf;
	yf = *yfilt; yfilt = &yf;
	if ( options->bOverrideFilterWidth )
	{
		if ( options->filterWidth >= 0 )
		{
			xfilt->supp = options->filterWidth;
			yfilt->supp = options->filterWidth;
		}
		if ( options->filterBlur >= 0 )
		{
			xfilt->blur = options->filterBlur;
			yfilt->blur = options->filterBlur;
		}
	}
	if ( options->bEnableFilterGamma )
		gamma = options->filterGamma;
	else
		gamma = 0;
	apicF.SetImageData( imIn, gamma );
	if ( xyflag ) zoom.zoom_xy = 1;
	if ( yxflag ) zoom.zoom_xy = 0;
	zoom.zoom_coerce = !nocoerce;
	zoom.zoom_trimzeros = !keepzeros;
	nchan = apicF.get_nchan();
	if ( nchan == PIC_UNDEFINED )
	{
		nchan = mono ? 1 : 3;
		apicF.set_nchan( nchan );
	}
	bpicF.set_nchan( nchan );
	if ( a.x0 == PIC_UNDEFINED ) pic_get_window( &apicF, (Window *)&a );
	if ( a.x1 == PIC_UNDEFINED ) zoom.window_box_set_max( &a );
	bRescaling = false;
	b.x0 = 0;
	b.y0 = 0;
	b.nx = mwidth;
	b.ny = mheight;
	zoom.window_box_set_max( &b );
	bpicF.CreateImage( b.nx, b.ny );
	if ( !bUseMapping )
		zoom.zoom_opt( &apicF, &a, &bpicF, &b, xfilt, yfilt, square, intscale );
	else
		zoom.zoom_continuous( &apicF, &a, &bpicF, &b, &m, xfilt, yfilt );
	imIn = bpicF.Lock( gamma );
	bpicF.UnLock();
	bpicF.FreeImage();
}

long nvDXTCompression::writeFileVolume32F( fpImage & srcImage, MIPcallback mipMapRoutine,
                                           FileWriteCallback fileWriteRoutine )
{
	int start_width = srcImage.width();
	int start_height = srcImage.height();
	bool bUseMipMaps = false;
	switch ( options->mipMapGeneration )
	{
	case kGenerateMipMaps:
		bUseMipMaps = true;
		break;
	case kNoMipMaps:
		bUseMipMaps = false;
		break;
	case kUseExistingMipMaps:
		start_width = NextMip( srcImage.width() );
		bUseMipMaps = true;
		break;
	}

	int nfaces = start_width / start_height;
	int depth = nfaces;
	if ( !IsPower2( depth ) )
		return -1;
	start_width = start_height;

	DXTSetWeight();
	DWORD offset = 0;
	DWORD size;
	bool bIsCompressed;
	D3DFORMAT fmt;
	switch ( options->textureFormat )
	{
	case kDXT1:
	case kDXT1a:
	case kDXT3:
	case kDXT5:
		if ( !IsPower2( start_width ) || !IsPower2( start_height ) )
			return -1;
		break;
	}
	switch ( options->textureFormat )
	{
	case kDXT1a:
		fmt = D3DFMT_DXT1;
		bIsCompressed = true;
		break;
	case kDXT3:
		fmt = D3DFMT_DXT3;
		bIsCompressed = true;
		break;
	case kDXT5:
		fmt = D3DFMT_DXT5;
		bIsCompressed = true;
		break;
	case kDXT1:
		fmt = D3DFMT_DXT1;
		bIsCompressed = true;
		break;
	case k4444:
		fmt = D3DFMT_X4R4G4B4;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case k1555:
		fmt = D3DFMT_A1R5G5B5;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case k565:
		fmt = D3DFMT_R5G6B5;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case k555:
		fmt = D3DFMT_X1R5G5B5;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case kV8U8:
		fmt = D3DFMT_V8U8;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case kCxV8U8:
		fmt = D3DFMT_CxV8U8;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case k8888:
		fmt = D3DFMT_A8R8G8B8;
		bIsCompressed = false;
		size = 4 * start_width * start_height;
		break;
	case kQ8W8V8U8:
		fmt = D3DFMT_Q8W8V8U8;
		bIsCompressed = false;
		size = 4 * start_width * start_height;
		break;
	case k888:
		fmt = D3DFMT_R8G8B8;
		bIsCompressed = false;
		size = 3 * start_width * start_height;
		break;
	case k8c:
	case k8a:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = start_width * start_height;
		break;
	case k4c:
	case k4a:
		fmt = D3DFMT_P8;
		bIsCompressed = false;
		size = start_width * start_height / 2;
		break;
	case kA8:
		fmt = D3DFMT_A8;
		bIsCompressed = false;
		size = start_width * start_height;
		break;
	case kA8L8:
		fmt = D3DFMT_A8L8;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	case kL8:
		fmt = D3DFMT_L8;
		bIsCompressed = false;
		size = start_width * start_height;
		break;
	case kR32F:
		fmt = D3DFMT_R32F;
		bIsCompressed = false;
		size = 4 * start_width * start_height;
		break;
	case kA32B32G32R32F:
		fmt = D3DFMT_A32B32G32R32F;
		bIsCompressed = false;
		size = 16 * start_width * start_height;
		break;
	case kA16B16G16R16F:
		fmt = D3DFMT_A16B16G16R16F;
		bIsCompressed = false;
		size = 8 * start_width * start_height;
		break;
	case kR16F:
		fmt = D3DFMT_R16F;
		bIsCompressed = false;
		size = 2 * start_width * start_height;
		break;
	}

	if ( fileWriteRoutine )
	{
		if ( bIsCompressed )
		{
			size = DXTCgetEncodeSize( start_width, start_height, options->textureFormat );
			writeDXTCbegin( start_width, start_height, depth, size, options->textureFormat, fileWriteRoutine );
		}
		else
			writeRGBbegin( start_width, start_height, depth, size, options->textureFormat, fmt, fileWriteRoutine );
	}

	SetCustomFilter( options->custom_filter_data.filter, options->custom_filter_data.div, options->custom_filter_data.bias );
	sharpen.unsharp_init( options->unsharp_data.radius, options->unsharp_data.amount, options->unsharp_data.threshold );
	sharpen.xsharpen_init( options->xsharp_data.strength, options->xsharp_data.threshold );

	int miplevel = 0;
	bool end = false;
	float beta = options->fadeAmount / 100.0f;
	float alpha = 1.0f - beta;
	float accum_alpha = alpha;
	int mwidth = start_width;
	int mheight = start_height;
	fpImage * imVolIn = new fpImage[nfaces];

	int f;
	for ( f = 0; f < nfaces; f++ )
	{
		imVolIn[f].resize( start_width, start_height );
		readFPImage( imVolIn[f], srcImage, f * start_width );
		if ( options->normalMap.bEnableNormalMapConversion )
			ConvertToNormalMap( options->normalMap.filterKernel, options->normalMap.heightConversionMethod,
				options->normalMap.alphaResult, options->normalMap.scale, options->normalMap.minz, options->normalMap.bWrap,
				options->normalMap.bInvertX, options->normalMap.bInvertY, options->normalMap.bAddHeightMap,
				options->normalMap.bNormalMapSwapRGB, imVolIn[f] );
		ScaleAndBias( imVolIn[f] );
	}
	for ( f = 0; f < nfaces; f++ )
		ProcessAndWriteImage32F( imVolIn[f], options->textureFormat, mipMapRoutine, fileWriteRoutine,
			bIsCompressed, size, miplevel, alpha, beta, accum_alpha );

	if ( bUseMipMaps )
	{
		++miplevel;
		if ( options->bUserSpecifiedFadingAmounts == true )
			accum_alpha = options->userFadingAmounts[miplevel];
		else
			accum_alpha *= alpha;
		beta = 1.0f - accum_alpha;

		int nf = depth;
		int of;
		if ( nfaces > 1 )
		{
			for ( ;; )
			{
				for ( f = 0; f < nf; f++ )
					ScaleImage32F( imVolIn[f] );
				mwidth = NextMip( mwidth );
				mheight = NextMip( mheight );
				of = 0;
				for ( int f = 0; f < nf; f += 2 )
				{
					CombineFaces32F( imVolIn[f], imVolIn[f + 1], imVolIn[of] );
					ProcessAndWriteImage32F( imVolIn[of], options->textureFormat, mipMapRoutine, fileWriteRoutine,
						bIsCompressed, size, miplevel, alpha, beta, accum_alpha );
					++of;
				}
				nf = of;
				++miplevel;
				if ( options->bUserSpecifiedFadingAmounts == true )
					accum_alpha = options->userFadingAmounts[miplevel];
				else
					accum_alpha *= alpha;
				beta = 1.0f - accum_alpha;
				if ( nf == 1 )
					break;
			}
		}
		for ( ;; )
		{
			mwidth = NextMip( mwidth );
			mheight = NextMip( mheight );
			for ( int f = 0; f < of; f++ )
			{
				ScaleImage32F( imVolIn[f] );
				ProcessAndWriteImage32F( imVolIn[f], options->textureFormat, mipMapRoutine, fileWriteRoutine,
					bIsCompressed, size, miplevel, alpha, beta, accum_alpha );
			}
			++miplevel;
			if ( options->bUserSpecifiedFadingAmounts == true )
				accum_alpha = options->userFadingAmounts[miplevel];
			else
				accum_alpha *= alpha;
			beta = 1.0f - accum_alpha;
			if ( !( bUseMipMaps && ( mwidth > 1 || mheight > 1 ) ) )
				break;
			if ( options->specifiedMipMaps > 0 && miplevel >= options->specifiedMipMaps )
				break;
		}
	}
	return 1;
}


void nvDXTCompression::ditherImage( nvMatrix<fpPixel> & srcImage )
{
}
