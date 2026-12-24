/* Image conversion output. */
#include <windows.h>
#include <stdio.h>

#include "image_assertive.h"
#include "exceptions.h"
#include "utils.h"
#include "image.h"
#include "filebuffer.h"

#include <dxtlib/dxtlib.h>

/*
=============
Image_CanStream
=============
*/
bool Image_CanStream( const GfxImage *img )
{
	return false;
}

/*
=============
Image_WriteIwiHeader
=============
*/
static void Image_WriteIwiHeader( FILE *fp, const GfxImageFileHeader *header )
{
	fwrite( header, sizeof( *header ), 1, fp );
}

/*
=============
Image_WriteBitmap
=============
*/
void Image_WriteBitmap( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, const GfxImage *img, const BitmapChannelMap *channelMap )
{
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int depth;
	int face;
	const unsigned char *pixels;
	int pixelIndex;
	int chanIndex;
	unsigned int picmipIndex;
	CriticalSectionLock lock( &fileCriticalSection );

	faceCount = Image_GetFaceCount( img );
	Image_WriteIwiHeader( fp, header );
	for ( mipLevel = img->mipmapCount - 1; mipLevel >= 0; mipLevel-- )
	{
		width = max( 1, img->width >> mipLevel );
		height = max( 1, img->height >> mipLevel );
		depth = max( 1, img->depth >> mipLevel );
		for ( face = 0; face < faceCount; face++ )
		{
			pixels = img->pixels[face][mipLevel];
			for ( pixelIndex = 0; pixelIndex < width * height * depth; pixelIndex++ )
			{
				for ( chanIndex = 0; chanIndex < channelMap->channelCount; chanIndex++ )
					fputc( pixels[channelMap->channelOffset[chanIndex]], fp );
				pixels += channelMap->bytesPerPixel;
			}
		}
		if ( mipLevel < ARRAY_COUNT( header->fileSizeForPicmip ) )
			header->fileSizeForPicmip[mipLevel] = ftell( fp );
	}
	for ( picmipIndex = img->mipmapCount; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
		header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[img->mipmapCount - 1];

	fseek( fp, 0, SEEK_SET );
	Image_WriteIwiHeader( fp, header );
}

/*
=============
Image_WriteDxt
=============
*/
void Image_WriteDxt( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, int blockSize, GfxImage *img )
{
	GfxImage *dxtImg;
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int mipSize;
	int face;
	unsigned int picmipIndex;

	if ( img->format == D3DFMT_A8R8G8B8 )
		dxtImg = Image_CompressDxt( img, header->format, false );
	else
		dxtImg = img;

	faceCount = Image_GetFaceCount( img );
	Image_WriteIwiHeader( fp, header );
	CriticalSectionLock lock( &fileCriticalSection );
	for ( mipLevel = dxtImg->mipmapCount - 1; mipLevel >= 0; mipLevel-- )
	{
		width = max( 1, dxtImg->width >> mipLevel );
		height = max( 1, dxtImg->height >> mipLevel );
		mipSize = ((height + 3) >> 2) * ((width + 3) >> 2) * blockSize;
		for ( face = 0; face < faceCount; face++ )
			fwrite( dxtImg->pixels[face][mipLevel], 1, mipSize, fp );
		if ( mipLevel < ARRAY_COUNT( header->fileSizeForPicmip ) )
			header->fileSizeForPicmip[mipLevel] = ftell( fp );
	}
	for ( picmipIndex = dxtImg->mipmapCount; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
		header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[dxtImg->mipmapCount - 1];

	fseek( fp, 0, SEEK_SET );
	Image_WriteIwiHeader( fp, header );
	fclose( fp );

	if ( dxtImg != img )
		Image_Free( dxtImg );
}

/*
=============
Image_WriteWavelet
=============
*/
bool Image_WriteWavelet( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, GfxImage *img )
{
	unsigned char *data;
	int bytesUsed[MAX_IMAGE_MIPMAPS + 1];
	int faceCount;
	int uncompressedSize;
	int compressedSize;
	unsigned int picmipIndex;
	bool written;

	if ( img->mipmapCount == 1 )
		return false;
	if ( header->format == IMG_FORMAT_DXT1 || header->format == IMG_FORMAT_DXT3 || header->format == IMG_FORMAT_DXT5 )
		return false;
	if ( (img->width & (img->width - 1)) || !IsPower2( img->height ) || (img->depth & (img->depth - 1)) )
		return false;

	data = Image_CompressWavelet( img, bytesUsed );
	compressedSize = bytesUsed[0];

	faceCount = Image_GetFaceCount( img );
	sanityCheck( faceCount >= 1 );
	uncompressedSize = img->width * img->channelCount * img->height * 4 / 3 * faceCount;
	written = uncompressedSize - compressedSize > 0x10000 && compressedSize < uncompressedSize * 0.9f;
	if ( written )
	{
		CriticalSectionLock lock( &fileCriticalSection );
		header->format += IMG_FORMAT_WAVELET_RGBA - IMG_FORMAT_BITMAP_RGBA;
		for ( picmipIndex = 0; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
			header->fileSizeForPicmip[picmipIndex] = bytesUsed[picmipIndex] + sizeof( *header );
		for ( picmipIndex = img->mipmapCount; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
			header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[img->mipmapCount - 1];

		fseek( fp, 0, SEEK_SET );
		Image_WriteIwiHeader( fp, header );
		fwrite( data, 1, bytesUsed[0], fp );
	}

	delete[] data;
	return written;
}
