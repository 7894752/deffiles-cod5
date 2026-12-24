/* Image conversion output. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <string>

#include <dxtlib/dxtlib.h>
#pragma comment(lib, "nvDXTlibMT.lib")
#include "image_assertive.h"
#include "utils.h"
#include "exceptions.h"
#include "../common/round.h"
#include "image.h"
#include "image_limits.h"
#include "../convert_value.h"

// which bytes of a source pixel make up each written pixel, indexed [source channels - 1][written channels - 1]
static const BitmapChannelMap s_bitmapChannelMaps[4][4] =
{
	{ { 1, 1, { 0 } }, { 0 }, { 0 }, { 0 } },
	{ { 2, 1, { 0 } }, { 2, 2, { 0, 1 } }, { 0 }, { 0 } },
	{ { 3, 1, { 1 } }, { 0 }, { 3, 3, { 0, 1, 2 } }, { 0 } },
	{ { 4, 1, { 1 } }, { 4, 2, { 1, 3 } }, { 4, 3, { 0, 1, 2 } }, { 4, 4, { 0, 1, 2, 3 } } },
};

#include "image_format_mapping.h"

void Image_ConvertX8R8G8B8ToA8R8G8B8( const GfxImage *src, GfxImage *dst );
void Image_ConvertA8L8ToA8R8G8B8( const GfxImage *src, GfxImage *dst );
void Image_ConvertL8ToA8R8G8B8( const GfxImage *src, GfxImage *dst );
void Image_ConvertA8R8G8B8ToX8R8G8B8( const GfxImage *src, GfxImage *dst );
void Image_ConvertA8R8G8B8ToA8L8( const GfxImage *src, GfxImage *dst );
void Image_ConvertA8R8G8B8ToL8( const GfxImage *src, GfxImage *dst );
void Image_ConvertA8R8G8B8ToA8( const GfxImage *src, GfxImage *dst );

/*
=============
Image_ConvertPixelX8R8G8B8ToA8R8G8B8
=============
*/
const unsigned char *Image_ConvertPixelX8R8G8B8ToA8R8G8B8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[0];
	out[1] = in[1];
	out[2] = in[2];
	out[3] = 0xff;
	return in + 3;
}

/*
=============
Image_ConvertPixelA8L8ToA8R8G8B8
=============
*/
const unsigned char *Image_ConvertPixelA8L8ToA8R8G8B8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[0];
	out[1] = in[0];
	out[2] = in[0];
	out[3] = in[1];
	return in + 2;
}

/*
=============
Image_ConvertPixelL8ToA8R8G8B8
=============
*/
const unsigned char *Image_ConvertPixelL8ToA8R8G8B8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[0];
	out[1] = in[0];
	out[2] = in[0];
	out[3] = 0xff;
	return in + 1;
}

/*
=============
Image_ConvertPixelA8R8G8B8ToX8R8G8B8
=============
*/
unsigned char *Image_ConvertPixelA8R8G8B8ToX8R8G8B8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[0];
	out[1] = in[1];
	out[2] = in[2];
	return out + 3;
}

/*
=============
Image_ConvertPixelA8R8G8B8ToA8L8
=============
*/
unsigned char *Image_ConvertPixelA8R8G8B8ToA8L8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[1];
	out[1] = in[3];
	return out + 2;
}

/*
=============
Image_ConvertPixelA8R8G8B8ToL8
=============
*/
unsigned char *Image_ConvertPixelA8R8G8B8ToL8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[1];
	return out + 1;
}

/*
=============
Image_ConvertPixelA8R8G8B8ToA8
=============
*/
unsigned char *Image_ConvertPixelA8R8G8B8ToA8( const unsigned char *in, unsigned char *out )
{
	out[0] = in[3];
	return out + 1;
}

/*
=============
Image_ConvertFormat
=============
*/
static GfxImage *Image_ConvertFormat( GfxImage *src, D3DFORMAT format )
{
	GfxImage *dst;

	dst = Image_Alloc( src->name, src->mapType, format, src->width, src->height, src->flags, 0 );
	dst->mipmapCount = src->mipmapCount;
	dst->iwiFormat = src->iwiFormat;
	dst->input = src->input;

	if ( format == D3DFMT_A8R8G8B8 )
	{
		switch ( src->format )
		{
		case D3DFMT_X8R8G8B8:
			Image_ConvertX8R8G8B8ToA8R8G8B8( src, dst );
			break;
		case D3DFMT_L8:
			Image_ConvertL8ToA8R8G8B8( src, dst );
			break;
		case D3DFMT_A8L8:
			Image_ConvertA8L8ToA8R8G8B8( src, dst );
			break;
		default:
			sanityCheckFail( "unhandled case" );
			break;
		}
	}
	else if ( format == D3DFMT_X8R8G8B8 )
	{
		// everything else is converted from A8R8G8B8
		Image_ConvertA8R8G8B8ToX8R8G8B8( src, dst );
	}
	else if ( format == D3DFMT_A8L8 )
	{
		Image_ConvertA8R8G8B8ToA8L8( src, dst );
	}
	else if ( format == D3DFMT_L8 )
	{
		// luminance is taken from the green channel
		Image_ConvertA8R8G8B8ToL8( src, dst );
	}
	else if ( format == D3DFMT_A8 )
	{
		// alpha-only images are stored as luminance
		Image_ConvertA8R8G8B8ToA8( src, dst );
		dst->format = D3DFMT_L8;
	}
	else
	{
		// no conversion to this format
		sanityCheckFail( "unhandled source format" );
	}
	return dst;
}

/*
=============
Image_GetBitmapChannelMap
=============
*/
const BitmapChannelMap *Image_GetBitmapChannelMap( D3DFORMAT format, int channelCount )
{
	int srcChannelCount;

	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		srcChannelCount = 4;
		break;
	case D3DFMT_X8R8G8B8:
		srcChannelCount = 3;
		break;
	case D3DFMT_A8L8:
		srcChannelCount = 2;
		break;
	case D3DFMT_P8:
	case D3DFMT_L8:
		srcChannelCount = 1;
		break;
	default:
		sanityCheckFail( "unhandled case" );
		return NULL;
	}
	return &s_bitmapChannelMaps[srcChannelCount - 1][channelCount - 1];
}

/*
=============
ReadDTXnFile
=============
*/
void ReadDTXnFile( DWORD count, void *buffer, void *userData )
{
}

/*
=============
WriteDTXnFile
=============
*/
void WriteDTXnFile( DWORD count, void *buffer, void *userData )
{
}

/*
=============
Image_DxtMipCallback
=============
*/
static HRESULT Image_DxtMipCallback( void *data, int miplevel, DWORD size, int width, int height, void *user_data )
{
	unsigned char **dest;

	dest = (unsigned char **)user_data;
	assertWithInt( !*dest, *dest );
	*dest = new unsigned char[size];
	if ( !*dest )
		throw Exception( va( "Out of memory; can't allocate %i bytes for DXTC mipmap", size ) );
	memcpy( *dest, data, size );
	return 0;
}

/*
=============
Image_DxnMipCallback
=============
*/
// The second DXT5 pass supplies the other alpha block of each DXN block.
static HRESULT Image_DxnMipCallback( void *data, int miplevel, DWORD size, int width, int height, void *user_data )
{
	assertWithInt( (size % 16) == 0, size );
	unsigned char *dest = *(unsigned char **)user_data + 8;
	const unsigned char *src = (const unsigned char *)data;
	for ( DWORD offset = 0; offset != size; offset += 16 )
	{
		memcpy( dest, src, 8 );
		dest += 16;
		src += 16;
	}
	return 0;
}

/*
=============
Image_SwapChannels
=============
*/
static void Image_SwapChannels( unsigned char *pixels, unsigned int pixelCount, int channel0, int channel1 )
{
	for ( ; pixelCount; --pixelCount )
	{
		unsigned char temp = pixels[channel0];
		pixels[channel0] = pixels[channel1];
		pixels[channel1] = temp;
		pixels += 4;
	}
}

/*
=============
Image_IsDxtError
=============
*/
bool Image_IsDxtError( HRESULT result )
{
	return result != S_OK;
}

/*
=============
Image_CheckDxtResult
=============
*/
void Image_CheckDxtResult( HRESULT result )
{
	if ( result != S_OK )
	{
		if ( result == -3 )
			throw Exception( "DXT compression not supported on non-power-of-2 textures" );
		throw Exception( va( "nVidia texture compressor returned error code %i", result ) );
	}
}

// the DXT compressor needs at least 4x4 texels: repeat the small mip level to fill one block

/*
=============
Image_TileSmallMip
=============
*/
void Image_TileSmallMip( unsigned char *dest, int destWidth, int destHeight, const unsigned char *src, int srcWidth, int srcHeight, int bytesPerPixel )
{
	int y;
	int x;
	const unsigned char *srcRow;

	for ( y = 0; y != destHeight; y++ )
	{
		srcRow = src + (y % srcHeight) * srcWidth * bytesPerPixel;
		for ( x = destWidth; x > srcWidth; x -= srcWidth )
		{
			memcpy( dest, srcRow, srcWidth * bytesPerPixel );
			dest += srcWidth * bytesPerPixel;
		}
		memcpy( dest, srcRow, x * bytesPerPixel );
		dest += x * bytesPerPixel;
	}
}

/*
=============
Image_ConvertForIwiFormat
=============
*/
static GfxImage *Image_ConvertForIwiFormat( int iwiFormat, GfxImage *img, const char *name )
{
	int mapIndex;

	for ( mapIndex = 0; s_mappings[mapIndex].iwiFormat; mapIndex++ )
	{
		if ( s_mappings[mapIndex].srcFormat == img->format && s_mappings[mapIndex].iwiFormat == iwiFormat )
		{
			if ( s_mappings[mapIndex].error )
				throw Exception( va( "%s: %s", name, s_mappings[mapIndex].error ) );
			if ( s_mappings[mapIndex].dstFormat == img->format )
				return img;
			return Image_ConvertFormat( img, s_mappings[mapIndex].dstFormat );
		}
	}
	throw Exception( va( "CODE BUG: 's_mappings' is missing entry %i, %i", iwiFormat, img->format ) );
}

/*
=============
Image_CompressDxt
=============
*/
GfxImage *Image_CompressDxt( GfxImage *srcImg, int format, bool oneBitAlpha )
{
	CompressionOptions options;
	D3DFORMAT dxtFormat;

	int mipLevel;
	int face;

	options.SetDefaultOptions();
	options.mipMapGeneration = kNoMipMaps;
	options.bDitherColor = false;

	if ( format == IMG_FORMAT_DXT1 )
	{
		options.textureFormat = oneBitAlpha ? kDXT1a : kDXT1;
		dxtFormat = D3DFMT_DXT1;
	}
	else if ( format == IMG_FORMAT_DXT3 )
	{
		options.textureFormat = kDXT3;
		dxtFormat = D3DFMT_DXT3;
	}
	else if ( format == IMG_FORMAT_DXT5 )
	{
		options.textureFormat = kDXT5;
		dxtFormat = D3DFMT_DXT5;
	}
	else if ( format == IMG_FORMAT_DXN )
	{
		sanityCheckFail( "DXN Unsupported on PC." );
		return srcImg;
	}
	else
	{
		// not a DXT format
		sanityCheckFail( "unhandled case" );
		return srcImg;
	}

	GfxImage *dstImg = Image_Alloc( srcImg->name, srcImg->mapType, dxtFormat, srcImg->width, srcImg->height, srcImg->flags, 0 );
	options.user_data = dstImg;
	dstImg->flags = srcImg->flags;
	dstImg->mipmapCount = 0;
	int width = srcImg->width;
	int height = srcImg->height;
	const int faceCount = Image_GetFaceCount( srcImg );
	const int channelCount = srcImg->channelCount;

	sanityCheck( channelCount == 4 );

	for ( mipLevel = 0; mipLevel < srcImg->mipmapCount; mipLevel++ )
	{
		for ( face = 0; face < faceCount; face++ )
		{
			int inWidth;
			int inHeight;
			unsigned char *inData;
			bool inDataIsTemporarilyAllocated;

			options.user_data = &dstImg->pixels[face][mipLevel];

			// the compressor works on blocks of 4x4 texels
			if ( width >= 4 && height >= 4 )
			{
				inWidth = width;
				inHeight = height;
				inData = srcImg->pixels[face][mipLevel];
				inDataIsTemporarilyAllocated = false;
			}
			else
			{
				inWidth = max( 4, width );
				inHeight = max( 4, height );
				inData = (unsigned char *)malloc( inHeight * inWidth * channelCount );
				inDataIsTemporarilyAllocated = true;
				Image_TileSmallMip( inData, inWidth, inHeight, srcImg->pixels[face][mipLevel], width, height, channelCount );
			}

			sanityCheck( inData );
			sanityCheckWithInt( inWidth >= 4, inWidth );
			sanityCheckWithInt( inHeight >= 4, inHeight );

			HRESULT result;
			result = nvDXTcompressBGRA(
				inData,						// pointer to data (24 or 32 bit)
				inWidth,					// width in texels
				inHeight,					// height in texels
				inWidth * channelCount,		// byte pitch
				&options,
				channelCount,				// 3 or 4
				Image_DxtMipCallback,		// receives each compressed mip level
				NULL,
				NULL );

			sanityCheck( inData );
			sanityCheck( inDataIsTemporarilyAllocated == (inData != srcImg->pixels[face][mipLevel]) );

			if ( inDataIsTemporarilyAllocated )
				free( inData );

			Image_CheckDxtResult( result );
		}
		dstImg->mipmapCount++;
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}

	return dstImg;
}

/*
=============
Image_WriteImageData
=============
*/
static void Image_WriteImageData( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, GfxImage *img )
{
	switch ( header->format )
	{
	case IMG_FORMAT_BITMAP_RGBA:
		Image_WriteBitmap( fp, fpHighMip, header, img, Image_GetBitmapChannelMap( img->format, 4 ) );
		break;

	case IMG_FORMAT_BITMAP_RGB:
		Image_WriteBitmap( fp, fpHighMip, header, img, Image_GetBitmapChannelMap( img->format, 3 ) );
		break;

	case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
		Image_WriteBitmap( fp, fpHighMip, header, img, Image_GetBitmapChannelMap( img->format, 2 ) );
		break;

	case IMG_FORMAT_BITMAP_LUMINANCE:
		Image_WriteBitmap( fp, fpHighMip, header, img, Image_GetBitmapChannelMap( img->format, 1 ) );
		break;

	case IMG_FORMAT_BITMAP_ALPHA:
		Image_WriteBitmap( fp, fpHighMip, header, img, Image_GetBitmapChannelMap( img->format, 1 ) );
		break;

	case IMG_FORMAT_WAVELET_RGBA:
	case IMG_FORMAT_WAVELET_RGB:
	case IMG_FORMAT_WAVELET_LUMINANCE_ALPHA:
	case IMG_FORMAT_WAVELET_LUMINANCE:
	case IMG_FORMAT_WAVELET_ALPHA:
		sanityCheckFail( "wavelets shouldn't go through here" );
		break;

	case IMG_FORMAT_DXT1:
		Image_WriteDxt( fp, fpHighMip, header, 8, img );
		break;

	case IMG_FORMAT_DXT3:
	case IMG_FORMAT_DXT5:
		Image_WriteDxt( fp, fpHighMip, header, 16, img );
		break;

	default:
		sanityCheckFail( "unhandled case" );
		break;
	}
}

/*
=============
Image_CheckColorChannels
=============
*/
static void Image_CheckColorChannels( const GfxImage *img, int stride, bool *isWhite, bool *isGray )
{
	int faceCount;
	int mipLevel;
	int faceIndex;
	int width;
	int height;
	int pixelCount;
	const unsigned char *pixel;

	*isWhite = true;
	*isGray = true;
	faceCount = Image_GetFaceCount( img );
	for ( mipLevel = 0; mipLevel < img->mipmapCount; mipLevel++ )
	{
		width = max( 1, img->width >> mipLevel );
		height = max( 1, img->height >> mipLevel );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			pixel = img->pixels[faceIndex][mipLevel];
			for ( pixelCount = width * height; pixelCount; pixelCount-- )
			{
				if ( pixel[0] != pixel[1] || pixel[0] != pixel[2] )
				{
					*isWhite = false;
					*isGray = false;
					return;
				}
				if ( pixel[0] != 0xff )
					*isWhite = false;
				pixel += stride;
			}
		}
	}
}

/*
=============
Image_CheckOpaqueAlpha
=============
*/
static void Image_CheckOpaqueAlpha( const GfxImage *img, int offset, int stride, bool *opaque )
{
	int faceCount;
	int mipLevel;
	int faceIndex;
	int width;
	int height;
	int pixelCount;
	const unsigned char *pixel;

	*opaque = true;
	faceCount = Image_GetFaceCount( img );
	for ( mipLevel = 0; mipLevel < img->mipmapCount; mipLevel++ )
	{
		width = max( 1, img->width >> mipLevel );
		height = max( 1, img->height >> mipLevel );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			pixel = img->pixels[faceIndex][mipLevel] + offset;
			for ( pixelCount = width * height; pixelCount; pixelCount-- )
			{
				if ( *pixel != 0xff )
				{
					*opaque = false;
					return;
				}
				pixel += stride;
			}
		}
	}
}

/*
=============
Image_CompareBytes
=============
*/
static int Image_CompareBytes( const void *a, const void *b )
{
	return *(const unsigned char *)a - *(const unsigned char *)b;
}

/*
=============
Image_GetDxt3AlphaError
=============
*/
static int Image_GetDxt3AlphaError( const unsigned char *values, int valueCount )
{
	int maxError = 0;
	for ( int valueIndex = 0; valueIndex < valueCount; valueIndex++ )
	{
		int error = values[valueIndex] % 17;
		if ( error > 17 - error )
			error = 17 - error;
		if ( maxError < error )
			maxError = error;
	}
	return maxError;
}

/*
=============
Image_GetAlphaPaletteError
=============
*/
static int Image_GetAlphaPaletteError( const unsigned char *palette, const unsigned char *values, int valueCount )
{
	int maxError;
	int valueIndex;
	int paletteIndex;
	int error;

	maxError = 0;
	for ( valueIndex = 0; valueIndex < valueCount; valueIndex++ )
	{
		for ( paletteIndex = 0; palette[paletteIndex] < values[valueIndex]; paletteIndex++ )
			;
		if ( palette[paletteIndex] == values[valueCount] )
			continue;
		error = palette[paletteIndex] - values[valueIndex];
		if ( paletteIndex > 0 && error > values[valueIndex] - palette[paletteIndex - 1] )
			error = values[valueIndex] - palette[paletteIndex - 1];
		if ( maxError < error )
			maxError = error;
	}
	return maxError;
}

/*
=============
Image_GetDxt5AlphaError
=============
*/
static int Image_GetDxt5AlphaError( const unsigned char *values, int valueCount )
{
	int first;
	int last;
	int low;
	int high;
	int index;
	unsigned char palette[8];
	int errors[2];

	for ( first = 0; !values[first]; first++ )
	{
		if ( first == valueCount - 1 )
			return 0;
	}
	for ( last = valueCount - 1; values[last] == 0xff; last-- )
	{
		if ( last == first )
			return 0;
	}
	sanityCheck( first <= last );

	low = values[first];
	high = values[last];
	if ( high - low < 6 || last - first < 2 )
		return 0;

	palette[0] = 0;
	for ( index = 0; index < 6; index++ )
		palette[index + 1] = RoundToInt( ( low * ( 5 - index ) + high * index ) * 0.2f );
	palette[7] = 0xff;
	errors[0] = Image_GetAlphaPaletteError( palette, values, valueCount );
	if ( !errors[0] )
		return 0;

	for ( index = 0; index < 8; index++ )
		palette[index] = RoundToInt( ( values[0] * ( 7 - index ) + values[valueCount - 1] * index ) * ( 1.0f / 7.0f ) );
	errors[1] = Image_GetAlphaPaletteError( palette, values, valueCount );
	return min( errors[0], errors[1] );
}

/*
=============
Image_GetDxtAlphaChoice
=============
*/
static int Image_GetDxtAlphaChoice( unsigned char *values, int valueCount )
{
	int dxt3Error;
	int dxt5Error;
	qsort( values, valueCount, 1, Image_CompareBytes );
	if ( values[0] == values[valueCount - 1] )
		return ( values[0] % 17 ) != 0;
	dxt3Error = Image_GetDxt3AlphaError( values, valueCount );
	dxt5Error = Image_GetDxt5AlphaError( values, valueCount );
	if ( dxt3Error < dxt5Error )
		return 1;
	else if ( dxt3Error > dxt5Error )
		return 2;
	else
		return 0;
}

/*
=============
Image_PickDxt3OrDxt5
=============
*/
static int Image_PickDxt3OrDxt5( const GfxImage *img, int alphaOffset, int pixelStride )
{
	int blockCount[3];
	int faceCount;
	int faceIndex;
	int blockWidth;
	int blockHeight;
	int x;
	int y;
	int blockX;
	int blockY;
	const unsigned char *pixels;
	unsigned char values[16];
	int valueCount;
	int choice;

	memset( blockCount, 0, sizeof( blockCount ) );
	faceCount = Image_GetFaceCount( img );
	blockWidth = min( 4, img->width );
	blockHeight = min( 4, img->height );
	for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
	{
		pixels = img->pixels[faceIndex][0] + alphaOffset;
		for ( y = 0; y < img->height; y += 4 )
		{
			for ( x = 0; x < img->width; x += 4 )
			{
				valueCount = 0;
				for ( blockY = 0; blockY < blockHeight; blockY++ )
				{
					for ( blockX = 0; blockX < blockWidth; blockX++ )
						values[valueCount++] = pixels[( ( y + blockY ) * img->width + x + blockX ) * pixelStride];
				}
				choice = Image_GetDxtAlphaChoice( values, valueCount );
				blockCount[choice]++;
			}
		}
	}
	return blockCount[1] < blockCount[2] ? IMG_FORMAT_DXT5 : IMG_FORMAT_DXT3;
}

/*
=============
Image_PickDxtFormat
=============
*/
static GfxImage *Image_PickDxtFormat( GfxImage *img )
{
	int alphaOffset;
	int pixelStride;
	bool isOpaque;
	int format;

	switch ( img->format )
	{
	case D3DFMT_A8R8G8B8:
		alphaOffset = 3;
		pixelStride = 4;
		Image_CheckOpaqueAlpha( img, alphaOffset, pixelStride, &isOpaque );
		break;
	case D3DFMT_X8R8G8B8:
	case D3DFMT_L8:
		isOpaque = true;
		break;
	case D3DFMT_A8:
		alphaOffset = 0;
		pixelStride = 1;
		Image_CheckOpaqueAlpha( img, alphaOffset, pixelStride, &isOpaque );
		break;
	case D3DFMT_A8L8:
		alphaOffset = 1;
		pixelStride = 2;
		Image_CheckOpaqueAlpha( img, alphaOffset, pixelStride, &isOpaque );
		break;
	case D3DFMT_DXT1:
		img->iwiFormat = IMG_FORMAT_DXT1;
		return img;
	case D3DFMT_DXT3:
		img->iwiFormat = IMG_FORMAT_DXT3;
		return img;
	case D3DFMT_DXT5:
		img->iwiFormat = IMG_FORMAT_DXT5;
		return img;
	default:
		sanityCheckFail( "unhandled case" );
		img->iwiFormat = IMG_FORMAT_BITMAP_RGBA;
		return img;
	}

	if ( isOpaque )
		format = IMG_FORMAT_DXT1;
	else
		format = Image_PickDxt3OrDxt5( img, alphaOffset, pixelStride );
	img->iwiFormat = format;

	if ( img->format == format || img->format == D3DFMT_A8R8G8B8 )
		return img;
	return Image_ConvertFormat( img, D3DFMT_A8R8G8B8 );
}

/*
=============
Image_PickBitmapFormat
=============
*/
static GfxImage *Image_PickBitmapFormat( GfxImage *img )
{
	bool isOpaque;
	bool isWhite;
	bool isGray;
	int format;

	switch ( img->format )
	{
	case D3DFMT_A8R8G8B8:
		Image_CheckColorChannels( img, 4, &isWhite, &isGray );
		Image_CheckOpaqueAlpha( img, 3, 4, &isOpaque );
		break;
	case D3DFMT_X8R8G8B8:
		Image_CheckColorChannels( img, 3, &isWhite, &isGray );
		isOpaque = true;
		break;
	case D3DFMT_A8:
		Image_CheckOpaqueAlpha( img, 0, 1, &isOpaque );
		isWhite = true;
		break;
	case D3DFMT_L8:
		Image_CheckOpaqueAlpha( img, 0, 1, &isWhite );
		isGray = true;
		isOpaque = true;
		break;
	case D3DFMT_A8L8:
		Image_CheckOpaqueAlpha( img, 0, 2, &isWhite );
		Image_CheckOpaqueAlpha( img, 1, 2, &isOpaque );
		isGray = true;
		break;
	case D3DFMT_DXT1:
		img->iwiFormat = IMG_FORMAT_DXT1;
		return img;
	case D3DFMT_DXT3:
		img->iwiFormat = IMG_FORMAT_DXT3;
		return img;
	case D3DFMT_DXT5:
		img->iwiFormat = IMG_FORMAT_DXT5;
		return img;
	default:
		sanityCheckFail( "unhandled case" );
		img->iwiFormat = IMG_FORMAT_BITMAP_RGBA;
		return img;
	}

	// solid white compresses losslessly to DXT1
	if ( isWhite )
		format = isOpaque ? IMG_FORMAT_DXT1 : IMG_FORMAT_BITMAP_LUMINANCE_ALPHA;
	else if ( isGray )
		format = isOpaque ? IMG_FORMAT_BITMAP_LUMINANCE : IMG_FORMAT_BITMAP_LUMINANCE_ALPHA;
	else
		format = isOpaque ? IMG_FORMAT_BITMAP_RGB : IMG_FORMAT_BITMAP_RGBA;
	img->iwiFormat = format;

	switch ( format )
	{
	case IMG_FORMAT_DXT1:
	case IMG_FORMAT_DXT3:
		if ( img->format == D3DFMT_DXT1 || img->format == D3DFMT_A8R8G8B8 )
			return img;
		return Image_ConvertFormat( img, D3DFMT_A8R8G8B8 );

	case IMG_FORMAT_BITMAP_RGBA:
		return img;

	case IMG_FORMAT_BITMAP_RGB:
		if ( img->format == D3DFMT_X8R8G8B8 )
			return img;
		return Image_ConvertFormat( img, D3DFMT_X8R8G8B8 );

	case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
		if ( img->format == D3DFMT_A8L8 )
			return img;
		return Image_ConvertFormat( img, D3DFMT_A8L8 );

	case IMG_FORMAT_BITMAP_LUMINANCE:
		if ( img->format == D3DFMT_L8 )
			return img;
		return Image_ConvertFormat( img, D3DFMT_L8 );

	case IMG_FORMAT_BITMAP_ALPHA:
		if ( img->format == D3DFMT_L8 )
			return img;
		return Image_ConvertFormat( img, D3DFMT_A8 );

	default:
		sanityCheckFail( "unhandled case" );
		return img;
	}
}

/*
=============
Image_GetBuiltinFormat
=============
*/
int Image_GetBuiltinFormat( const char *name )
{
	if ( !_stricmp( name, "$white" ) )
		return IMG_FORMAT_DXT1;
	if ( !_stricmp( name, "$black" ) )
		return IMG_FORMAT_DXT1;
	if ( !_stricmp( name, "$gray" ) )
		return IMG_FORMAT_DXT1;
	if ( !_stricmp( name, "$identityNormalMap" ) )
		return IMG_FORMAT_DXT5;
	if ( !_stricmp( name, "$hemisphericalHarmonics" ) )
		return IMG_FORMAT_BITMAP_RGBA;
	throw Exception( va( "'%s' is not a valid auto-generated texture name", name ) );
}

/*
=============
Image_GetInputSize
=============
*/
static size_t Image_GetInputSize( const GfxImage *img )
{
	return img->input.sourceImageCount * sizeof( SourceImage ) + offsetof( ImageInput, sourceImages );
}

/*
=============
Image_GetIwiPath
=============
*/
static const char *Image_GetIwiPath( ConvertValue *cv, const char *name )
{
	char fullDir[1024];
	Image_GetTargetDirectory( cv, Image_GetTargetDirectoryIndex(), fullDir, sizeof( fullDir ) );
	return va( "%s%s.iwi", fullDir, name );
}

/*
=============
Image_GetHighMipPath
=============
*/
static const char *Image_GetHighMipPath( ConvertValue *cv, const char *name )
{
	char fullDir[1024];
	Image_GetTargetDirectory( cv, Image_GetTargetDirectoryIndex(), fullDir, sizeof( fullDir ) );
	return va( "%shighmip\\%s.hi", fullDir, name );
}

/*
=============
Image_GetSaveCachePath
=============
*/
static const char *Image_GetSaveCachePath( ConvertValue *cv, const char *name )
{
	return va( "%sconvertcache\\%s%s%s", cv->GetSourceRootDirectory(), cv->GetTargetRootDirectory(), cv->GetRelativeTargetDirectory( Image_GetTargetDirectoryIndex() ), name );
}

/*
=============
Image_WriteSaveCache
=============
*/
static void Image_WriteSaveCache( ConvertValue *cv, const char *name, GfxImage *img )
{
	const char *filename;
	FILE *fp;
	bool failed;

	filename = Image_GetSaveCachePath( cv, name );
	fp = fopen( filename, "wb" );
	if ( !fp )
	{
		CreatePath( filename );
		fp = fopen( filename, "wb" );
		if ( !fp )
			return;
	}
	failed = false;
	if ( !fwrite( &img->iwiFormat, sizeof( img->iwiFormat ), 1, fp ) )
		failed = true;
	if ( !fwrite( &img->mipmapCount, sizeof( img->mipmapCount ), 1, fp ) )
		failed = true;
	if ( !fwrite( &img->flags, sizeof( img->flags ), 1, fp ) )
		failed = true;
	size_t inputSize = Image_GetInputSize( img );
	if ( !fwrite( &img->input, inputSize, 1, fp ) )
		failed = true;
	fclose( fp );
	if ( failed )
		DeleteFile( filename );
	Image_MarkAnyChanged();
}

/*
=============
Image_SaveCacheMatches
=============
*/
static bool Image_SaveCacheMatches( FILE *fp, const GfxImage *img, ConvertValue *cv )
{
	int iwiFormat;
	int mipmapCount;
	unsigned char imageDefFlags;
	ImageInput input;
	int sourceIndex;

	if ( !fp )
		return false;
	if ( !fread( &iwiFormat, sizeof( iwiFormat ), 1, fp ) )
		return false;
	if ( iwiFormat != img->iwiFormat )
		return false;
	if ( !fread( &mipmapCount, sizeof( mipmapCount ), 1, fp ) )
		return false;
	if ( mipmapCount != img->mipmapCount )
		return false;
	if ( !fread( &imageDefFlags, sizeof( imageDefFlags ), 1, fp ) )
		return false;
	if ( imageDefFlags != img->flags )
		return false;
	size_t inputSize = Image_GetInputSize( img );
	if ( !fread( &input, inputSize, 1, fp ) )
		return false;
	if ( input.version != img->input.version )
		return false;
	if ( input.sourceImageCount != img->input.sourceImageCount )
		return false;
	Image_MakeRelativeSourcePaths( &input, cv );
	for ( sourceIndex = 0; sourceIndex < input.sourceImageCount; sourceIndex++ )
	{
		if ( strcmp( img->input.sourceImages[sourceIndex].relativePath, input.sourceImages[sourceIndex].relativePath ) )
			return false;
		if ( CompareFileTime( &img->input.sourceImages[sourceIndex].lastWriteTime, &input.sourceImages[sourceIndex].lastWriteTime ) > 0 )
			return false;
	}
	return true;
}

/*
=============
Image_IwiExists
=============
*/
static bool Image_IwiExists( ConvertValue *cv, const char *name )
{
	const char *filename;
	WIN32_FIND_DATA findData;
	HANDLE findHandle;

	filename = Image_GetIwiPath( cv, name );
	findHandle = FindFirstFile( filename, &findData );
	if ( findHandle == INVALID_HANDLE_VALUE )
		return false;
	FindClose( findHandle );
	return true;
}

/*
=============
Image_IsSaveCacheValid
=============
*/
static bool Image_IsSaveCacheValid( ConvertValue *cv, const char *name, const GfxImage *img )
{
	const char *filename;
	FILE *fp;

	if ( !Image_IwiExists( cv, name ) )
		return false;
	filename = Image_GetSaveCachePath( cv, name );
	fp = fopen( filename, "rb" );
	if ( Image_SaveCacheMatches( fp, img, cv ) )
	{
		fclose( fp );
		return true;
	}
	if ( fp )
		fclose( fp );
	return false;
}

/*
=============
Image_OpenImageFile
=============
*/
FILE *Image_OpenImageFile( ConvertValue *cv, const char *filename )
{
	FILE *fp;

	cv->AddTargetFile( filename );
	fp = fopen( filename, "wb" );
	if ( !fp )
		throw Exception( va( "couldn't open image file '%s' for writing", filename ) );
	return fp;
}

/*
=============
Image_CanUseDxt
=============
*/
static bool Image_CanUseDxt( const GfxImage *img, int format, unsigned char semantic )
{
	if ( !( img->width & ( img->width - 1 ) ) && !( img->height & ( img->height - 1 ) ) && !( img->depth & ( img->depth - 1 ) ) )
	{
		if ( format != IMG_FORMAT_INVALID )
			return false;
		if ( semantic == TS_FUNCTION )
			return false;
		if ( semantic == TS_NORMAL_MAP )
			return true;
		if ( img->mapType != MAPTYPE_CUBE || img->width > CUBE_MAP_HIGH_MIP_SIZE )
			return true;
	}
	return false;
}

/*
=============
Image_CanSelectBitmapFormat
=============
*/
static bool Image_CanSelectBitmapFormat( int format )
{
	if ( format == IMG_FORMAT_INVALID || format == IMG_FORMAT_BITMAP_RGBA )
		return true;
	return false;
}

/*
=============
Image_IsDxtFormat
=============
*/
static bool Image_IsDxtFormat( int format )
{
	if ( format == IMG_FORMAT_DXT1 || format == IMG_FORMAT_DXT3 || format == IMG_FORMAT_DXT5 )
		return true;
	return false;
}

/*
=============
Image_IsNonDxtFormat
=============
*/
static bool Image_IsNonDxtFormat( int format )
{
	return !Image_IsDxtFormat( format );
}

/*
=============
Image_IsSavedFormatCompatible
=============
*/
static bool Image_IsSavedFormatCompatible( const GfxImage *img, int format, unsigned char semantic )
{
	int iwiFormat;

	iwiFormat = img->iwiFormat;
	if ( !iwiFormat )
		return false;
	if ( iwiFormat == format )
		return true;
	if ( Image_CanUseDxt( img, format, semantic ) && Image_IsDxtFormat( iwiFormat ) )
		return true;
	if ( Image_CanSelectBitmapFormat( format ) && Image_IsNonDxtFormat( iwiFormat ) )
		return true;
	return false;
}

/*
=============
Image_IsSaved
=============
*/
static bool Image_IsSaved( const GfxImage *img )
{
	if ( !img->iwiFormat )
		return false;
	if ( img->isCachedData )
		return false;
	return true;
}

/*
=============
Image_IsCached
=============
*/
static bool Image_IsCached( const GfxImage *img )
{
	if ( img->isCachedData )
		return true;
	return false;
}

/*
=============
Image_Save
=============
*/
void Image_Save( ConvertValue *cv, const char *name, int format, GfxImage *img, unsigned char semantic )
{
	char filename[MAX_PATH];
	GfxImage *saveImg;
	GfxImage *outImg;
	FILE *fp;
	FILE *fpHighMip;
	bool streamed;
	GfxImageFileHeader header;

	streamed = (img->flags & IMGDEF_STREAMING) && Image_CanStream( img );
	if ( Image_IsSaved( img ) )
	{
		if ( name[0] != '$' && !Image_IsSavedFormatCompatible( img, format, semantic ) )
			throw Exception( va( "%s was previously converted using a different format", img->name ) );
		return;
	}

	if ( Image_IsCached( img ) )
	{
		img->isCachedData = false;
		if ( Image_IsSavedFormatCompatible( img, format, semantic ) )
		{
			CopyNormalizedPath( name, filename, sizeof( filename ) );
			if ( Image_IsSaveCacheValid( cv, filename, img ) )
			{
				TouchTargetFile( cv, Image_GetIwiPath( cv, filename ) );
				if ( streamed )
					TouchTargetFile( cv, Image_GetHighMipPath( cv, filename ) );
				return;
			}
		}
		if ( !img->pixels[0][0] )
			Image_LoadPixels( cv, img );
		sanityCheck( img->pixels[0][0] );
	}
	sanityCheck( !img->isCachedData );

	if ( img->compositeChannelCount )
		Image_BuildComposite( cv, img );

	if ( name[0] == '$' )
	{
		format = Image_GetBuiltinFormat( name );
		saveImg = img;
		img->iwiFormat = format;
	}
	else if ( Image_CanUseDxt( img, format, semantic ) )
	{
		saveImg = Image_PickDxtFormat( img );
		format = saveImg->iwiFormat;
	}
	else if ( Image_CanSelectBitmapFormat( format ) )
	{
		saveImg = Image_PickBitmapFormat( img );
		format = saveImg->iwiFormat;
	}
	else
	{
		saveImg = img;
		img->iwiFormat = format;
	}

	CopyNormalizedPath( name, filename, sizeof( filename ) );
	if ( Image_IsSaveCacheValid( cv, filename, saveImg ) )
	{
		TouchTargetFile( cv, Image_GetIwiPath( cv, filename ) );
		if ( streamed )
			TouchTargetFile( cv, Image_GetHighMipPath( cv, filename ) );
		if ( saveImg != img )
			Image_Free( saveImg );
		return;
	}

	Image_WriteSaveCache( cv, filename, saveImg );
	fp = Image_OpenImageFile( cv, Image_GetIwiPath( cv, filename ) );
	if ( streamed )
		fpHighMip = Image_OpenImageFile( cv, Image_GetHighMipPath( cv, filename ) );
	else
		fpHighMip = NULL;
	try
	{
		header.tag[0] = 'I';
		header.tag[1] = 'W';
		header.tag[2] = 'i';
		header.version = IWI_VERSION;
		header.format = format;
		header.flags = 0;
		if ( saveImg->mapType == MAPTYPE_CUBE )
			header.flags = IMG_FLAG_CUBEMAP;
		if ( saveImg->mipmapCount == 1 )
			header.flags |= IMG_FLAG_NOMIPMAPS;
		if ( saveImg->flags & IMGDEF_NOPICMIP )
			header.flags |= IMG_FLAG_NOPICMIP;
		if ( saveImg->flags & IMGDEF_LEGACY_NORMALS )
			header.flags |= IMG_FLAG_LEGACY_NORMALS;
		if ( saveImg->flags & IMGDEF_CLAMP_U )
			header.flags |= IMG_FLAG_CLAMP_U;
		if ( saveImg->flags & IMGDEF_CLAMP_V )
			header.flags |= IMG_FLAG_CLAMP_V;
		if ( streamed )
			header.flags |= IMG_FLAG_STREAMING;
		header.dimensions[0] = saveImg->width;
		header.dimensions[1] = saveImg->height;
		header.dimensions[2] = saveImg->depth;
		outImg = Image_ConvertForIwiFormat( format, saveImg, filename );
		if ( !Image_WriteWavelet( fp, fpHighMip, &header, outImg ) )
			Image_WriteImageData( fp, fpHighMip, &header, outImg );
		if ( outImg != saveImg )
			Image_Free( outImg );
		if ( saveImg != img )
			Image_Free( saveImg );
		fclose( fp );
		if ( fpHighMip )
			fclose( fpHighMip );
	}
	catch ( Exception &ex )
	{
		fclose( fp );
		if ( fpHighMip )
			fclose( fpHighMip );
		throw ex;
	}
}

/*
=============
Image_ConvertX8R8G8B8ToA8R8G8B8
=============
*/
void Image_ConvertX8R8G8B8ToA8R8G8B8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( D3DFMT_A8R8G8B8, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				in = Image_ConvertPixelX8R8G8B8ToA8R8G8B8( in, out );
				out += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertA8L8ToA8R8G8B8
=============
*/
void Image_ConvertA8L8ToA8R8G8B8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( D3DFMT_A8R8G8B8, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				in = Image_ConvertPixelA8L8ToA8R8G8B8( in, out );
				out += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertL8ToA8R8G8B8
=============
*/
void Image_ConvertL8ToA8R8G8B8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( D3DFMT_A8R8G8B8, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				in = Image_ConvertPixelL8ToA8R8G8B8( in, out );
				out += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertA8R8G8B8ToX8R8G8B8
=============
*/
void Image_ConvertA8R8G8B8ToX8R8G8B8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( dst->format, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				out = Image_ConvertPixelA8R8G8B8ToX8R8G8B8( in, out );
				in += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertA8R8G8B8ToA8L8
=============
*/
void Image_ConvertA8R8G8B8ToA8L8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( dst->format, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				out = Image_ConvertPixelA8R8G8B8ToA8L8( in, out );
				in += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertA8R8G8B8ToL8
=============
*/
void Image_ConvertA8R8G8B8ToL8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( dst->format, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				out = Image_ConvertPixelA8R8G8B8ToL8( in, out );
				in += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

/*
=============
Image_ConvertA8R8G8B8ToA8
=============
*/
void Image_ConvertA8R8G8B8ToA8( const GfxImage *src, GfxImage *dst )
{
	int width;
	int height;
	int faceCount;
	int mipLevel;
	int faceIndex;
	int mipSize;
	int pixelCount;
	const unsigned char *in;
	unsigned char *out;

	width = src->width;
	height = src->height;
	faceCount = Image_GetFaceCount( src );
	for ( mipLevel = 0; mipLevel < src->mipmapCount; mipLevel++ )
	{
		mipSize = Image_GetMipSize( dst->format, width, height );
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			dst->pixels[faceIndex][mipLevel] = new unsigned char[mipSize];
			if ( !dst->pixels[faceIndex][mipLevel] )
				throw Exception( va( "Out of memory; can't allocate %i bytes for mipmap", mipSize ) );
			out = dst->pixels[faceIndex][mipLevel];
			in = src->pixels[faceIndex][mipLevel];
			for ( pixelCount = 0; pixelCount < width * height; pixelCount++ )
			{
				out = Image_ConvertPixelA8R8G8B8ToA8( in, out );
				in += 4;
			}
		}
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}

