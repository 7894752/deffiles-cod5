/*
===========================================================================
Image conversion structures and interfaces.
===========================================================================
*/
#ifndef IMAGE_H
#define IMAGE_H

#include <windows.h>
#include <stdio.h>
#include <d3d9types.h>
#include "image_types.h"

class ConvertValue;

#define MAX_IMAGE_NAME 260
#define MAX_IMAGE_FACES 6
#define MAX_IMAGE_MIPMAPS 15
#define MAX_SOURCE_IMAGES 64
#define IWI_VERSION 6

struct GfxImageFileHeader
{
	char tag[3];
	unsigned char version;
	unsigned char format;
	unsigned char flags;
	short dimensions[3];
	int fileSizeForPicmip[4];
};

// which source bytes of a pixel are written, in file order, for a bitmap format
struct BitmapChannelMap
{
	int bytesPerPixel;
	int channelCount;
	int channelOffset[4];
};

struct SourceImage
{
	char relativePath[MAX_PATH];
	FILETIME lastWriteTime;		// of the source file, for the convert cache
};

struct ImageInput
{
	int version;
	int sourceImageCount;
	SourceImage sourceImages[MAX_SOURCE_IMAGES];
};

struct GfxImage;

struct ImageChannel
{
	GfxImage *image;
	short chanIndex;
	unsigned char remap[256];
};

struct ImageComposite
{
	int channelCount;
	int referenceChannel;
	ImageChannel channels[4];
};

struct GfxImage
{
	char name[MAX_IMAGE_NAME];
	D3DFORMAT format;
	int mapType;				// MapType
	int iwiFormat;				// IMG_FORMAT_* of the .iwi written for this image
	bool isConstantColor;
	unsigned char flags;
	bool isCachedData;			// pixels come from the convert cache (Image_Save asserts !img->isCachedData)
	short width;
	short height;
	short depth;
	int channelCount;
	unsigned char *pixels[MAX_IMAGE_FACES][MAX_IMAGE_MIPMAPS];
	int mipmapCount;
	int compositeChannelCount;	// channels[] in use (0 = plain image)
	int referenceChannel;
	ImageChannel channels[4];
	ImageInput input;
};

// image_composite.cpp
void Image_BuildComposite( ConvertValue *cv, GfxImage *image );
GfxImage *Image_CreateComposite( ConvertValue *cv, ImageComposite *composite );

// image_load.cpp
GfxImage *Image_Alloc( const char *name, int mapType, D3DFORMAT format, int width, int height, unsigned imageDefFlags, int imageFlags );
int Image_GetMipSize( D3DFORMAT format, int width, int height );
int Image_GetFaceCount( const GfxImage *image );
void Image_Free( GfxImage *image );
void Image_LoadPixels( ConvertValue *cv, GfxImage *image );
void Image_CreateThreadGlobals();
void Image_DestroyThreadGlobals();
void Image_BeginConversion( ConvertValue *cv );
void Image_WriteCacheDependencies( ConvertValue *cv );
void Image_EndConversion();
GfxImage *Image_Load( ConvertValue *cv, const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags, int imageFlags, int textureAtlasRowCount, int textureAtlasColumnCount );
GfxImage *Image_LoadBuiltinImage( const char *name, int mapType );
void Image_MarkAnyChanged();
void Image_MakeRelativeSourcePaths( ImageInput *input, ConvertValue *import );
GfxImage *Image_FindExisting( ConvertValue *cv, const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags, int imageFlags );
const char *Image_GetSourcePath( ConvertValue *import, const char *name );

// image_save.cpp
void Image_Save( ConvertValue *cv, const char *name, int format, GfxImage *image, unsigned char semantic );
GfxImage *Image_CompressDxt( GfxImage *srcImg, int format, bool oneBitAlpha );
bool Image_IsDxtError( HRESULT result );
void Image_CheckDxtResult( HRESULT result );

// image_save_pc.cpp
bool Image_CanStream( const GfxImage *img );
void Image_WriteBitmap( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, const GfxImage *img, const BitmapChannelMap *channelMap );
void Image_WriteDxt( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, int blockSize, GfxImage *img );
bool Image_WriteWavelet( FILE *fp, FILE *fpHighMip, GfxImageFileHeader *header, GfxImage *img );

// image_wavelet.cpp
unsigned char *Image_CompressWavelet( GfxImage *img, int *bytesUsed );

// image_utils.cpp
unsigned char Image_SamplerStateFromStrings( const char *clamp, const char *filter );
int Image_FormatFromString( const char *name );
void Image_SetTargetDirectoryIndex( int index );
int Image_GetTargetDirectoryIndex();
const char *Image_GetNameWithoutDirPrefix( ConvertValue *cv );
void Image_GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize );

#endif
