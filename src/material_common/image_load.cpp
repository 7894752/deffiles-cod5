/* Image loading and conversion. */
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <float.h>

#include "image_assertive.h"
#include "exceptions.h"
#include "utils.h"
#include "../common/round.h"
float I_fclamp( float val, float min, float max );
#include "image.h"
#include "image_limits.h"
#include "filebuffer.h"
#include "../convert_value.h"
#include "r_cubemap_utils.h"
#include "../shared/threadlocal.h"

#define XMD_H		// windows.h already defines INT16/INT32
#ifdef FAR
#undef FAR
#endif
extern "C" {
#include "../thirdparty/jpeg-6b/jpeglib.h"
}


#define M_PI					3.14159265358979323846f

#include "image_load.h"

#define TGA_ORIGIN_TOP			0x20
#define TGA_RLE_PACKET			0x80
#define HEMISPHERE_MAP_SIZE		32


static CriticalSection imgLoadCriticalSection;
static ThreadLocal<ImageLoadGlobals> imgLoadGlob;
static const double s_srgbGamma = 2.2;

/*
=============
Image_AddSourceImageFile
=============
*/
static void Image_AddSourceImageFile( ConvertValue *import, ImageInput *imageInput, const char *srcImagePath )
{
	SourceImage *sourceImage;
	WIN32_FIND_DATA findData;
	HANDLE findHandle;

	assert( imageInput );
	assert( srcImagePath );
	assert( imageInput->sourceImageCount < ARRAY_COUNT( imageInput->sourceImages ) );

	sourceImage = &imageInput->sourceImages[imageInput->sourceImageCount];
	memset( sourceImage, 0, sizeof( *sourceImage ) );
	imageInput->sourceImageCount++;

	strcpy( sourceImage->relativePath, srcImagePath );
	_strlwr( sourceImage->relativePath );

	findHandle = FindFirstFile( Image_GetSourcePath( import, srcImagePath ), &findData );
	if ( findHandle != INVALID_HANDLE_VALUE )
	{
		FindClose( findHandle );
		sourceImage->lastWriteTime = findData.ftLastWriteTime;
	}
}

/*
=============
Image_InitInput
=============
*/
static void Image_InitInput( ImageInput *input )
{
	memset( input, 0, sizeof( *input ) );
	input->version = IMAGE_INPUT_VERSION;
}

/*
=============
Image_Alloc
=============
*/
GfxImage *Image_Alloc( const char *name, int mapType, D3DFORMAT format, int width, int height, unsigned imageDefFlags, int imageFlags )
{
	ImageLoadGlobals *glob;
	GfxImage *image;

	glob = imgLoadGlob.Get();
	if ( strlen( name ) >= MAX_IMAGE_NAME )
		throw Exception( va( "\"%s\" is longer than %i", name, MAX_IMAGE_NAME - 1 ) );
	if ( glob->loadedImageCount == MAX_LOADED_IMAGES )
		throw Exception( va( "more than %i images used (possibly including converter internal images)", MAX_LOADED_IMAGES ) );

	image = new GfxImage;
	if ( !image )
		throw Exception( va( "Out of memory; image allocation failed" ) );
	glob->loadedImages[glob->loadedImageCount++] = image;

	strcpy( image->name, name );
	image->format = format;
	image->mapType = mapType;
	image->iwiFormat = 0;
	image->isConstantColor = false;
	image->flags = imageDefFlags;
	assertMsg( image->flags == imageDefFlags, "%i, %i", image->flags, imageDefFlags );
	image->isCachedData = false;
	image->width = width;
	image->height = height;
	image->depth = 1;
	if ( format == D3DFMT_A8 || format == D3DFMT_L8 )
		image->channelCount = 1;
	else if ( format == D3DFMT_A8L8 )
		image->channelCount = 2;
	else if ( format == D3DFMT_P8 )
		image->channelCount = 1;
	else
		image->channelCount = format == D3DFMT_X8R8G8B8 ? 3 : 4;
	memset( image->pixels, 0, sizeof( image->pixels ) );
	image->mipmapCount = 0;
	image->compositeChannelCount = 0;
	image->input.sourceImageCount = 0;
	image->input.version = IMAGE_INPUT_VERSION;
	return image;
}

/*
=============
Image_Free
=============
*/
void Image_Free( GfxImage *image )
{
	int faceCount;
	int faceIndex;

	assert( imgLoadGlob->loadedImageCount > 0 );
	imgLoadGlob->loadedImageCount--;
	assert( imgLoadGlob->loadedImages[imgLoadGlob->loadedImageCount] == image );

	faceCount = Image_GetFaceCount( image );
	while ( image->mipmapCount )
	{
		image->mipmapCount--;
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
			delete[] image->pixels[faceIndex][image->mipmapCount];
	}
	delete image;
}

/*
=============
Image_CreateThreadGlobals
=============
*/
void Image_CreateThreadGlobals()
{
	imgLoadGlob.Create();
}

/*
=============
Image_DestroyThreadGlobals
=============
*/
void Image_DestroyThreadGlobals()
{
	imgLoadGlob.Destroy();
}

/*
=============
Image_EndConversion
=============
*/
void Image_EndConversion()
{
	while ( imgLoadGlob->loadedImageCount )
		Image_Free( imgLoadGlob->loadedImages[imgLoadGlob->loadedImageCount - 1] );
}

/*
=============
Image_SourceFileChanged
=============
*/
static bool Image_SourceFileChanged( ConvertValue *import, const SourceImage *source )
{
	WIN32_FIND_DATA findData;
	HANDLE findHandle;

	assert( source );

	if ( strchr( source->relativePath, '#' ) )
		return true;

	findHandle = FindFirstFile( Image_GetSourcePath( import, source->relativePath ), &findData );
	if ( findHandle == INVALID_HANDLE_VALUE )
		return true;
	FindClose( findHandle );

	if ( CompareFileTime( &findData.ftLastWriteTime, &source->lastWriteTime ) > 0 )
		return true;
	return false;
}

/*
=============
Image_IsSourceFileChanged
=============
*/
static bool Image_IsSourceFileChanged( ConvertValue *import, const SourceImage *source )
{
	int fileIndex;

	for ( fileIndex = 0; fileIndex < imgLoadGlob->knownFileCount; fileIndex++ )
	{
		if ( !_stricmp( source->relativePath, imgLoadGlob->knownFiles[fileIndex] ) )
			return imgLoadGlob->knownFileChanged[fileIndex];
	}

	if ( fileIndex == ARRAY_COUNT( imgLoadGlob->knownFiles ) )
		throw Exception( va( "more than %i files referenced by material", fileIndex ) );

	sanityCheck( fileIndex == imgLoadGlob->knownFileCount );
	imgLoadGlob->knownFileCount++;
	strcpy( imgLoadGlob->knownFiles[fileIndex], source->relativePath );
	imgLoadGlob->knownFileChanged[fileIndex] = Image_SourceFileChanged( import, source );
	return imgLoadGlob->knownFileChanged[fileIndex];
}

/*
=============
Image_ValidateCachedImage
=============
*/
static void Image_ValidateCachedImage( ConvertValue *import, CachedImage *cachedImage )
{
	int chanIndex;
	int cacheIndex;
	GfxImage *channelImage;
	int sourceIndex;
	GfxImage *image = &cachedImage->image;

	assert( cachedImage );
	assert( cachedImage->loaded == NULL );
	assert( !cachedImage->isValidated );

	cachedImage->isValidated = true;

	if ( cachedImage->image.compositeChannelCount )
	{
		for ( chanIndex = 0; chanIndex < cachedImage->image.compositeChannelCount; chanIndex++ )
		{
			channelImage = cachedImage->image.channels[chanIndex].image;
			cacheIndex = (CachedImage *)channelImage - imgLoadGlob->cachedImages;

			assertIndex( cacheIndex, imgLoadGlob->cachedImageCount );
			if ( !imgLoadGlob->cachedImages[cacheIndex].isValidated )
				Image_ValidateCachedImage( import, &imgLoadGlob.Get()->cachedImages[cacheIndex] );
			if ( !imgLoadGlob->cachedImages[cacheIndex].loaded )
				return;
		}
	}
	else
	{
		if ( !import && cachedImage->image.input.sourceImageCount )
			return;

		for ( sourceIndex = 0; sourceIndex < cachedImage->image.input.sourceImageCount; sourceIndex++ )
		{
			const SourceImage *source = &cachedImage->image.input.sourceImages[sourceIndex];
			const char *sourcePath = Image_GetSourcePath( import, source->relativePath );
			if ( Image_IsSourceFileChanged( import, source ) )
				return;
			assertWithString( !strchr( source->relativePath, '#' ), source->relativePath );
			import->AddSourceFile( sourcePath );
		}
	}

	cachedImage->loaded = Image_Alloc( image->name, image->mapType, image->format, image->width, image->height, image->flags, 0 );

	assert( cachedImage->loaded );
	memcpy( cachedImage->loaded, &cachedImage->image, sizeof( GfxImage ) );
	cachedImage->loaded->isCachedData = true;

	sanityCheckWithString( cachedImage->loaded->pixels[0][0] == 0, image->name );
}

/*
=============
Image_FindLoaded
=============
*/
static GfxImage *Image_FindLoaded( const char *name, int mapType )
{
	int imageIndex;
	GfxImage *image;

	for ( imageIndex = 0; imageIndex < imgLoadGlob->loadedImageCount; imageIndex++ )
	{
		image = imgLoadGlob.Get()->loadedImages[imageIndex];
		if ( !_stricmp( name, image->name ) )
		{
			if ( image->mapType != mapType )
				throw Exception( va( "ERROR: image '%s' cannot be used in a cube map and in a normal texture", name ) );
			return image;
		}
	}

	return NULL;
}

/*
=============
Image_FindCached
=============
*/
static GfxImage *Image_FindCached( ConvertValue *import, const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags )
{
	int cacheIndex;
	CachedImage *cachedImage;

	for ( cacheIndex = 0; cacheIndex < imgLoadGlob->cachedImageCount; cacheIndex++ )
	{
		cachedImage = &imgLoadGlob->cachedImages[cacheIndex];
		if ( !_stricmp( name, cachedImage->image.name ) )
		{
			if ( cachedImage->image.mapType != mapType || (imageDefFlagsValid && (cachedImage->image.flags ^ imageDefFlags)) )
				return NULL;
			if ( !cachedImage->isValidated )
				Image_ValidateCachedImage( import, cachedImage );
			return cachedImage->loaded;
		}
	}

	return NULL;
}

/*
=============
Image_FindExisting
=============
*/
GfxImage *Image_FindExisting( ConvertValue *import, const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags, int imageFlags )
{
	static CriticalSection criticalSection;
	CriticalSectionLock lock( &criticalSection );
	GfxImage *image = Image_FindLoaded( name, mapType );
	if ( !image )
		image = Image_FindCached( import, name, mapType, imageDefFlagsValid, imageDefFlags );
	return image;
}

/*
=============
Image_GetTotalSize
=============
*/
// Dead-code reconstruction (not original source)
int Image_GetTotalSize( D3DFORMAT format, int width, int height, int mipmapCount )
{
	int size;

	size = 0;
	for ( ; mipmapCount; mipmapCount-- )
	{
		size += Image_GetMipSize( format, width, height );
		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
	return size;
}

/*
=============
Image_GetMipSize
=============
*/
int Image_GetMipSize( D3DFORMAT format, int width, int height )
{
	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		return width * height * 4;
	case D3DFMT_X8R8G8B8:
		return width * height * 3;
	case D3DFMT_A8L8:
		return width * height * 2;
	case D3DFMT_A8:
	case D3DFMT_P8:
	case D3DFMT_L8:
		return width * height;
	case D3DFMT_DXT1:
		return ((width + 3) >> 2) * ((height + 3) >> 2) * 8;
	case D3DFMT_DXT3:
	case D3DFMT_DXT5:
		return ((width + 3) >> 2) * ((height + 3) >> 2) * 16;
	default:
		sanityCheckFail( "unhandled case" );
		return 0;
	}
}

/*
=============
I_clamp
=============
*/
static inline int I_clamp( int val, int min, int max )
{
	return val < min ? min : (val >= max ? max : val);
}

/*
=============
Image_SrgbToLinear
=============
*/
inline double Image_SrgbToLinear( double x ) { return pow( x, s_srgbGamma ); }

/*
=============
Image_LinearToSrgb
=============
*/
inline double Image_LinearToSrgb( double x ) { return pow( x, 1.0 / 2.2 ); }

/*
=============
Image_CopyPitch
=============
*/
static inline void Image_CopyPitch( void *dst, int dstPitch, const void *src, int srcPitch, int copyBytes, int rowCount )
{
	int y;
	for ( y = 0; y != rowCount; y++ )
	{
		memcpy( dst, src, copyBytes );
		src = (const unsigned char *)src + srcPitch;
		dst = (unsigned char *)dst + dstPitch;
	}
}

/*
=============
Image_LoadDds
=============
*/
static void Image_LoadDds( const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps )
{
	char *buffer;
	int len;
	const DDSURFACEDESC2 *ddsd;
	int dataSize;
	const unsigned char *data;

	assert( name );
	assert( pic );
	assert( width );
	assert( height );
	assert( format );
	assert( mipmaps );

	len = LoadRawFile( name, &buffer );
	if ( len <= (int)( sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ) ) )
		throw Exception( va( "image '%s' is bad or missing\n", name ) );
	data = (const unsigned char *)buffer;
	if ( *(DWORD *)data != MAKEFOURCC( 'D', 'D', 'S', ' ' ) )
		throw Exception( va( "image '%s' is not a DDS\n", name ) );

	ddsd = (const DDSURFACEDESC2 *)( data + sizeof( DWORD ) );
	if ( ddsd->ddpfPixelFormat.dwFlags & DDPF_RGB )
	{
		switch ( ddsd->ddpfPixelFormat.dwRGBBitCount )
		{
		case 24:
			*format = D3DFMT_X8R8G8B8;
			break;
		case 32:
			*format = D3DFMT_A8R8G8B8;
			break;
		case 16:
			*format = D3DFMT_A8L8;
			break;
		case 8:
			*format = D3DFMT_A8;
			break;
		default:
			throw Exception( va( "image '%s' is unknown format 2x %08x\n", name, ddsd->ddpfPixelFormat.dwFourCC ) );
		}
	}
	else
	{
		switch ( ddsd->ddpfPixelFormat.dwFourCC )
		{
		case MAKEFOURCC( 'D', 'X', 'T', '1' ):
			*format = D3DFMT_DXT1;
			break;
		case MAKEFOURCC( 'D', 'X', 'T', '3' ):
			*format = D3DFMT_DXT3;
			break;
		case MAKEFOURCC( 'D', 'X', 'T', '5' ):
			*format = D3DFMT_DXT5;
			break;
		default:
			throw Exception( va( "image '%s' is unknown format %08x\n", name, ddsd->ddpfPixelFormat.dwFourCC ) );
		}
	}

	if ( ddsd->dwSize != sizeof( DDSURFACEDESC2 ) )
		throw Exception( va( "image '%s' has bad size %i, it is probably corrupted.\n", name, ddsd->dwSize ) );

	*width = (unsigned short)ddsd->dwWidth;
	*height = (unsigned short)ddsd->dwHeight;
	*mipmaps = false;
	if ( ddsd->dwMipMapCount != 0 && ddsd->dwMipMapCount != 1 )
	{
		int mipSpan = 1 << ddsd->dwMipMapCount;
		if ( mipSpan != 2 * max( ddsd->dwWidth, ddsd->dwHeight ) )
			throw Exception( va( "image '%s' does not have the correct number of mipmaps", name ) );
		*mipmaps = true;
	}

	if ( ddsd->dwWidth > MAX_DDS_SIZE || ddsd->dwHeight > MAX_DDS_SIZE )
		throw Exception( va( "image '%s' is greater than %i on one or more axes", name, MAX_DDS_SIZE ) );

	dataSize = len - ( sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ) );
	*pic = new unsigned char[dataSize];
	if ( !*pic )
		throw Exception( va( "Couldn't allocate %i bytes to load image %s", dataSize, name ) );
	memcpy( *pic, data + sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ), dataSize );

	delete[] buffer;
}

/*
=============
Image_LoadTga
=============
*/
static void Image_LoadTga( const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format )
{
	int columns, rows, numPixels;
	unsigned char *pixbuf;
	int row, column;
	unsigned char *buf_p;
	char *buffer;
	TargaHeader targa_header;
	unsigned char *targa_rgba;
	int rowStep;
	unsigned char red, green, blue, alphabyte, packetHeader, j;
	int packetSize;

	LoadRawFile( name, &buffer );
	if ( !buffer )
		return;

	buf_p = (unsigned char *)buffer;

	targa_header.id_length = *buf_p++;
	targa_header.colormap_type = *buf_p++;
	targa_header.image_type = *buf_p++;

	targa_header.colormap_index = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.colormap_length = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.colormap_size = *buf_p++;
	targa_header.x_origin = *(unsigned short *)buf_p;
	buf_p += 4;
	targa_header.width = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.height = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.pixel_size = *buf_p++;
	targa_header.attributes = *buf_p++;

	if ( targa_header.image_type != 2 && targa_header.image_type != 10 && targa_header.image_type != 3 )
		throw Exception( va( "'%s': Only type 2 (RGB), 3 (gray), and 10 (RGB) TGA images supported\n", name ) );

	if ( targa_header.colormap_type != 0 )
		throw Exception( va( "'%s': colormaps not supported\n", name ) );

	if ( ( targa_header.pixel_size != 32 && targa_header.pixel_size != 24 ) && targa_header.image_type != 3 )
		throw Exception( va( "'%s': Only 24 or 32 bit images supported (no colormaps)\n", name ) );

	rows = targa_header.height;
	columns = targa_header.width;
	numPixels = columns * rows;

	*width = targa_header.width;
	*height = targa_header.height;
	*format = D3DFMT_A8R8G8B8;

	if ( targa_header.attributes & TGA_ORIGIN_TOP )
		rowStep = 0;
	else
		rowStep = -columns * 8;

	targa_rgba = new unsigned char[numPixels * 4];
	if ( !targa_rgba )
		throw Exception( va( "Out of memory; can't allocate %i bytes to load %s", numPixels * 4, name ) );
	*pic = targa_rgba;

	pixbuf = targa_rgba;
	if ( rowStep < 0 )
		pixbuf += ( rows - 1 ) * columns * 4;

	buf_p += targa_header.id_length;	// skip TARGA image comment

	alphabyte = 0xff;

	if ( targa_header.image_type == 2 || targa_header.image_type == 3 )
	{
		// Uncompressed RGB or gray scale image
		for ( row = 0; row < rows; row++ )
		{
			for ( column = 0; column < columns; column++ )
			{
				blue = *buf_p++;
				if ( targa_header.pixel_size == 8 )
				{
					green = blue;
					red = blue;
				}
				else
				{
					green = *buf_p++;
					red = *buf_p++;
					if ( targa_header.pixel_size == 32 )
						alphabyte = *buf_p++;
				}
				pixbuf[0] = blue;
				pixbuf[1] = green;
				pixbuf[2] = red;
				pixbuf[3] = alphabyte;
				pixbuf += 4;
			}
			pixbuf += rowStep;
		}
	}
	else
	{
		// Runlength encoded RGB images
		assert( targa_header.image_type == 10 );

		for ( row = 0; row < rows; )
		{
			for ( column = 0; column < columns; )
			{
				packetHeader = *buf_p++;
				packetSize = 1 + ( packetHeader & 0x7f );
				if ( packetHeader & TGA_RLE_PACKET )
				{
					// run-length packet
					blue = *buf_p++;
					green = *buf_p++;
					red = *buf_p++;
					if ( targa_header.pixel_size == 32 )
						alphabyte = *buf_p++;

					for ( j = 0; j < packetSize; j++ )
					{
						pixbuf[0] = blue;
						pixbuf[1] = green;
						pixbuf[2] = red;
						pixbuf[3] = alphabyte;
						pixbuf += 4;
						column++;
						if ( column == columns )
						{
							// run spans across rows
							column = 0;
							row++;
							if ( row == rows )
							{
								delete[] buffer;
								return;
							}
							pixbuf += rowStep;
						}
					}
				}
				else
				{
					// non run-length packet
					for ( j = 0; j < packetSize; j++ )
					{
						blue = *buf_p++;
						green = *buf_p++;
						red = *buf_p++;
						if ( targa_header.pixel_size == 32 )
							alphabyte = *buf_p++;
						pixbuf[0] = blue;
						pixbuf[1] = green;
						pixbuf[2] = red;
						pixbuf[3] = alphabyte;
						pixbuf += 4;
						column++;
						if ( column == columns )
						{
							// pixel packet run spans across rows
							column = 0;
							row++;
							if ( row == rows )
							{
								delete[] buffer;
								return;
							}
							pixbuf += rowStep;
						}
					}
				}
			}
		}
	}

	delete[] buffer;
}

/*
=============
Z_FreeJpeg
=============
*/
static void Z_FreeJpeg( void *ptr, unsigned int size )
{
	free( ptr );
}

/*
=============
ExitJpeg
=============
*/
static void ExitJpeg( void )
{
	throw Exception( va( "internal jpeg error" ) );
}

/*
=============
PrintfJpeg
=============
*/
static void PrintfJpeg( char *message )
{
	printf( "%s\n", message );
}

/*
=============
Image_LoadJpg
=============
*/
static void Image_LoadJpg( const char *filename, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format )
{
	struct jpeg_decompress_struct cinfo = { 0 };
	struct jpeg_error_mgr jerr;
	char *fbuffer;
	JSAMPROW row;
	unsigned char *out;
	int len;
	int rowStride;
	int i;

	len = LoadRawFile( filename, &fbuffer );
	if ( len < 0 )
		return;

	cinfo.err = jpeg_std_error( &jerr, ExitJpeg, PrintfJpeg );
	cinfo.alloc_hooks.alloc_func = malloc;
	cinfo.alloc_hooks.free_func = Z_FreeJpeg;
	jpeg_create_decompress( &cinfo );
	jpeg_memory_src( &cinfo, (unsigned char *)fbuffer, len );
	jpeg_read_header( &cinfo, TRUE );
	jpeg_start_decompress( &cinfo );

	if ( cinfo.output_width > MAX_JPEG_SIZE || cinfo.output_height > MAX_JPEG_SIZE )
	{
		jpeg_destroy_decompress( &cinfo );
		throw Exception( va( "jpeg image '%s' is larger than %i on at least one side\n", filename, MAX_JPEG_SIZE ) );
	}
	if ( cinfo.output_components != 3 )
	{
		jpeg_destroy_decompress( &cinfo );
		throw Exception( va( "jpeg image '%s' is not RGB\n", filename ) );
	}

	*width = cinfo.output_width;
	*height = cinfo.output_height;
	*format = D3DFMT_A8R8G8B8;
	out = new unsigned char[cinfo.output_height * cinfo.output_width * 4];
	if ( !out )
		throw Exception( va( "Out of memory; can't allocate %i bytes to load %s", cinfo.output_height * cinfo.output_width * 4, filename ) );
	*pic = out;

	rowStride = cinfo.output_width * 4;
	while ( cinfo.output_scanline < cinfo.output_height )
	{
		row = out;
		jpeg_read_scanlines( &cinfo, &row, 1 );
		// expand the RGB row to RGBA in place, from the end
		for ( i = cinfo.output_width - 1; i >= 0; i-- )
		{
			out[i * 4 + 3] = 0xff;
			out[i * 4 + 2] = out[i * cinfo.output_components + 2];
			out[i * 4 + 1] = out[i * cinfo.output_components + 1];
			out[i * 4 + 0] = out[i * cinfo.output_components + 0];
		}
		out += rowStride;
	}

	jpeg_finish_decompress( &cinfo );
	jpeg_destroy_decompress( &cinfo );
	delete[] fbuffer;
}

/*
=============
Image_RemapLegacyNormalPixel
=============
*/
static void Image_RemapLegacyNormalPixel( unsigned char *pixel )
{
	unsigned char x = pixel[2];
	unsigned char y = pixel[1];
	pixel[2] = y;
	pixel[0] = y;
	pixel[3] = x;
}

/*
=============
Image_RemapNormalPixel
=============
*/
static void Image_RemapNormalPixel( unsigned char *pixel )
{
	unsigned char color, alpha;
	if ( pixel[0] == 255 && (pixel[2] == 127 || pixel[2] == 128) && (pixel[1] == 127 || pixel[1] == 128) )
	{
		color = alpha = 130;
	}
	else
	{
		float actualNormal[3];
		actualNormal[0] = pixel[2] * 2.0f - 255.0f;
		actualNormal[1] = pixel[1] * 2.0f - 255.0f;
		actualNormal[2] = pixel[0] * 2.0f - 255.0f;
		assertWithFloat( actualNormal[2] != 0.0f, actualNormal[2] );

		float projectedNormal[2];
		projectedNormal[0] = actualNormal[0] / actualNormal[2];
		projectedNormal[1] = actualNormal[1] / actualNormal[2];
		float clampedNormal[2];
		clampedNormal[0] = I_fclamp( (float)(projectedNormal[0] * 0.5), -1.0f, 1.0f );
		clampedNormal[1] = I_fclamp( (float)(projectedNormal[1] * 0.5), -1.0f, 1.0f );
		alpha = RoundToInt( clampedNormal[0] * 125.0f + 130.0f );
		color = RoundToInt( clampedNormal[1] * 125.0f + 130.0f );
	}
	pixel[0] = pixel[1] = pixel[2] = color;
	pixel[3] = alpha;
}

/*
=============
Image_RemapNormalMap
=============
*/
static void Image_RemapNormalMap( GfxImage *image )
{
	if ( image->format != D3DFMT_A8R8G8B8 )
		throw Exception( va( "Normal map image '%s' should be in an uncompressed color format.", image->name ) );

	void (*remapPixel)( unsigned char * );
	if ( image->flags & IMGDEF_LEGACY_NORMALS )
		remapPixel = Image_RemapLegacyNormalPixel;
	else
		remapPixel = Image_RemapNormalPixel;

	int faceCount = Image_GetFaceCount( image );
	for ( int faceIndex = 0; faceIndex < faceCount; faceIndex++ )
	{
		int width = image->width;
		int height = image->height;
		for ( int mipLevel = 0; mipLevel < image->mipmapCount; mipLevel++ )
		{
			unsigned char *pixels = image->pixels[faceIndex][mipLevel];
			int pixelCount = width * height;
			do
			{
				remapPixel( pixels );
				pixels += 4;
			} while ( --pixelCount );
			width = max( 1, width >> 1 );
			height = max( 1, height >> 1 );
		}
	}
}

/*
=============
Image_CheckIwiNameLength
=============
*/
static void Image_CheckIwiNameLength( const char *name )
{
	char fileName[MAX_PATH];
	int length;

	assert( name );

	strcpy( fileName, Com_GetFilenameSubString( name ) );
	if ( fileName[0] )
	{
		length = strlen( FindExtension( fileName ) ) + 1;
		if ( length )
			fileName[strlen( fileName ) - length] = 0;
	}
	length = strlen( fileName );
	if ( length > MAX_IWI_NAME - 4 )	// + ".iwi"
		throw Exception( va( "image name '%s' has file name '%s.iwi', which is longer than %i characters\n", name, fileName, MAX_IWI_NAME ) );
}

/*
=============
Image_LoadFromFile
=============
*/
static void Image_LoadFromFile( ConvertValue *import, const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps )
{
	const char *extension;
	const char *path;
	const char *mipIndex;
	char wildcard[MAX_PATH];
	int prefixLength;
	static CriticalSection criticalSection;

	assert( name );
	assert( pic );
	assert( width );
	assert( height );
	assert( format );
	assert( mipmaps );

	*pic = NULL;
	*width = 0;
	*height = 0;
	*format = D3DFMT_UNKNOWN;
	*mipmaps = true;

	if ( (int)strlen( name ) >= MAX_IMAGE_NAME )
		throw Exception( va( "image name '%s' is longer than %i characters\n", name, MAX_IMAGE_NAME - 1 ) );

	Image_CheckIwiNameLength( name );

	extension = FindExtension( (char *)name );
	if ( !*extension )
		throw Exception( va( "image name '%s' has no extension", name ) );

	path = Image_GetSourcePath( import, name );
	if ( !_stricmp( extension, "dds" ) )
	{
		Image_LoadDds( path, pic, width, height, format, mipmaps );
	}
	else if ( !_stricmp( extension, "tga" ) )
	{
		Image_LoadTga( path, pic, width, height, format );
	}
	else
	{
		if ( _stricmp( extension, "jpg" ) && _stricmp( extension, "jpeg" ) )
			throw Exception( va( "image name '%s' does not have a recognized extension (dds, tga, jpg, jpeg)\n", path ) );
		Image_LoadJpg( path, pic, width, height, format );
	}

	if ( ( *width & ( *width - 1 ) ) || ( *height & ( *height - 1 ) ) )
		*mipmaps = false;

	Image_AddSourceImageFile( import, &imgLoadGlob.Get()->imageInput, name );

	mipIndex = strrchr( path, '#' );
	if ( mipIndex )
	{
		prefixLength = mipIndex - path + 1;
		memcpy( wildcard, path, prefixLength );
		wildcard[prefixLength] = '*';
		wildcard[prefixLength + 1] = 0;
		import->AddSourceFile( wildcard );
	}
	else
	{
		import->AddSourceFile( path );
	}
}

#include "image_mipmap.h"

/*
=============
Image_LoadCustomMipMap
=============
*/
static unsigned char *Image_LoadCustomMipMap( ConvertValue *import, char *name, char *mipIndex, unsigned char *pic, int width, int height, D3DFORMAT format, unsigned imageDefFlags )
{
	char *end;
	int mipLevel;
	char suffix[MAX_PATH];
	unsigned char *mipPic;
	unsigned short mipWidth;
	unsigned short mipHeight;
	D3DFORMAT mipFormat;
	bool mipmaps;

	assert( import );
	assert( format == D3DFMT_A8R8G8B8 || format == D3DFMT_Q8W8V8U8 );

	for ( end = mipIndex + 1; isdigit( *end ); end++ )
		;
	strcpy( suffix, end );
	*end = 0;
	mipLevel = atoi( mipIndex + 1 ) + 1;
	sprintf( mipIndex + 1, "%i%s", mipLevel, suffix );

	try
	{
		Image_LoadFromFile( import, name, &mipPic, &mipWidth, &mipHeight, &mipFormat, &mipmaps );
	}
	catch ( const char * )
	{
		Image_MipMap<unsigned char, 4, 0, 255>( pic, width, height, imageDefFlags, 1, 1 );
		return pic;
	}
	catch ( Exception &ex )
	{
		throw ex;
	}

	if ( mipWidth != ( width + 1 ) >> 1 || mipHeight != ( height + 1 ) >> 1 )
		throw Exception( va( "custom mipmap image '%s' should be %i x %i instead of %i x %i\n", name, ( width + 1 ) >> 1, ( height + 1 ) >> 1, mipWidth, mipHeight ) );
	if ( mipFormat != format )
		throw Exception( va( "custom mipmap image '%s' cannot have a different format than the base image\n", name ) );

	memcpy( pic, mipPic, mipWidth * mipHeight * 4 );
	return pic;
}

/*
=============
Image_GenerateMipMap
=============
*/
static unsigned char *Image_GenerateMipMap( ConvertValue *import, char *name, D3DFORMAT format, unsigned char *pic, int width, int height, unsigned imageDefFlags, int atlasRows, int atlasColumns )
{
	char *mipIndex;

	assert( width > 1 || height > 1 );

	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		// "name#<n>" images can bring a hand made image for every mip level
		mipIndex = strchr( name, '#' );
		if ( mipIndex )
			return Image_LoadCustomMipMap( import, name, mipIndex, pic, width, height, D3DFMT_A8R8G8B8, imageDefFlags );
		Image_MipMap<unsigned char, 4, 0, 255>( pic, width, height, imageDefFlags, atlasRows, atlasColumns );
		return pic;

	case D3DFMT_Q8W8V8U8:
		// signed bump map components
		Image_MipMap<char, 4, -128, 127>( (char *)pic, width, height, imageDefFlags, atlasRows, atlasColumns );
		return pic;

	case D3DFMT_L8:
		Image_MipMap<unsigned char, 1, 0, 255>( pic, width, height, imageDefFlags, atlasRows, atlasColumns );
		return pic;

	case D3DFMT_DXT1:
	case D3DFMT_DXT3:
	case D3DFMT_DXT5:
		// compressed images carry their own mipmaps; step over this level
		return pic + Image_GetMipSize( format, width, height );

	default:
		sanityCheckFail( "unhandled case" );
		return pic;
	}
}

/*
=============
Image_CubeMipMap
=============
*/
static unsigned char *Image_CubeMipMap( ConvertValue *import, char *name, D3DFORMAT format,
	unsigned char *pic, int size, unsigned char *sourcePixels[6][15], int sourceSize, int face )
{
	char *mipIndex;
	assert( size > 1 );
	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		mipIndex = strchr( name, '#' );
		if ( mipIndex )
			return Image_LoadCustomMipMap( import, name, mipIndex, pic, size, size, D3DFMT_A8R8G8B8, 0 );
		Image_GenerateCubeMip( pic, size, sourcePixels, sourceSize, face );
		return pic;
	default:
		sanityCheckFail( va( "Image_CubeMipMap: unhandled format 0x%x", format ) );
		return pic;
	}
}

/*
=============
Image_SetPixels
=============
*/
static void Image_SetPixels( ConvertValue *import, GfxImage *image, unsigned char *pic, int face, D3DFORMAT format, bool mipmaps, unsigned imageDefFlags, int textureAtlasRowCount, int textureAtlasColumnCount )
{
	char name[MAX_IMAGE_NAME];
	int width;
	int height;
	int mipLevel;
	int mipSize;

	assert( image );
	assert( image->width > 0 );
	assert( image->height > 0 );
	assert( face >= 0 && face < ARRAY_COUNT( image->pixels ) );
	assert( textureAtlasRowCount >= 0 );
	assert( textureAtlasColumnCount >= 0 );

	strcpy( name, image->name );
	width = image->width;
	height = image->height;
	mipLevel = 0;
	for ( ;; )
	{
		mipSize = Image_GetMipSize( image->format, width, height );
		image->pixels[face][mipLevel] = new unsigned char[mipSize];
		if ( !image->pixels[face][mipLevel] )
			throw va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize );
		memcpy( image->pixels[face][mipLevel], pic, mipSize );
		mipLevel++;

		if ( !mipmaps )
			break;
		if ( width == 1 && height == 1 )
			break;
		pic = Image_GenerateMipMap( import, name, format, pic, width, height, imageDefFlags, textureAtlasRowCount, textureAtlasColumnCount );
		if ( !pic )
			break;

		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
	assert( mipLevel >= 1 && mipLevel < ARRAY_COUNT( image->pixels[face] ) );
	image->mipmapCount = mipLevel;
}

/*
=============
Image_Load2D
=============
*/
static GfxImage *Image_Load2D( ConvertValue *import, const char *name, unsigned imageDefFlags, int imageFlags, int textureAtlasRowCount, int textureAtlasColumnCount )
{
	unsigned char *pic;
	unsigned short width;
	unsigned short height;
	D3DFORMAT format;
	bool mipmaps;
	GfxImage *image;

	Image_LoadFromFile( import, name, &pic, &width, &height, &format, &mipmaps );
	if ( (imageDefFlags & IMGDEF_NOMIPMAPS) && (imageDefFlags & IMGDEF_NOPICMIP) )
		mipmaps = false;
	image = Image_Alloc( name, MAPTYPE_2D, format, width, height, imageDefFlags, imageFlags );
	assert( image );
	Image_SetPixels( import, image, pic, 0, format, mipmaps, imageDefFlags, textureAtlasRowCount, textureAtlasColumnCount );
	delete[] pic;
	return image;
}

/*
=============
Image_SetCubePixels
=============
*/
static void Image_SetCubePixels( ConvertValue *import, GfxImage *image,
	unsigned char *pics[6], D3DFORMAT format, bool mipmaps )
{
	static const int faces[6] = { 0, 1, 2, 3, 4, 5 };
	char name[MAX_IMAGE_NAME];
	int size, sourceSize, mipLevel, mipSize;
	int i, face, j;
	unsigned char *pic;

	assert( image->format == D3DFMT_A8R8G8B8 );
	assert( image->width > 0 );
	assert( image->height > 0 );
	assert( image->width == image->height );
	strcpy( name, image->name );
	size = image->width;
	mipSize = Image_GetMipSize( image->format, size, size );
	for ( i = 0; i < 6; i++ )
	{
		face = faces[i];
		assert( face >= 0 && face < ARRAY_COUNT( image->pixels ) );
		image->pixels[face][0] = new unsigned char[mipSize];
		if ( !image->pixels[face][0] )
			throw va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize );
		memcpy( image->pixels[face][0], pics[i], mipSize );
	}
	if ( !mipmaps )
	{
		image->mipmapCount = 1;
		return;
	}
	Image_InitCubeMapDirs();
	if ( image->width > CUBE_MAP_HIGH_MIP_SIZE )
		throw Exception( va( "We only support mip mapping cube maps that are %dx%d or smaller.  '%s' is %dx%d", image->name, CUBE_MAP_HIGH_MIP_SIZE, CUBE_MAP_HIGH_MIP_SIZE, image->width, image->width ) );
	for ( j = 0; j < 6; j++ )
	{
		face = faces[j];
		assert( face >= 0 && face < ARRAY_COUNT( image->pixels ) );
		sourceSize = image->width;
		size = image->width;
		pic = pics[j];
		mipLevel = 1;
		for ( ;; )
		{
			pic = Image_CubeMipMap( import, name, format, pic, size, image->pixels, sourceSize, face );
			if ( !pic )
				break;
			size = max( 1, size >> 1 );
			mipSize = Image_GetMipSize( image->format, size, size );
			image->pixels[face][mipLevel] = new unsigned char[mipSize];
			if ( !image->pixels[face][mipLevel] )
				throw va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize );
			memcpy( image->pixels[face][mipLevel], pic, mipSize );
			mipLevel++;
			if ( size == 1 )
				break;
		}
	}
	for ( i = 0; i < mipLevel; i++ )
		Image_StitchCubeMapMipmap( image->pixels, i, image->width >> i );
	assert( mipLevel >= 1 && mipLevel < ARRAY_COUNT( image->pixels[face] ) );
	image->mipmapCount = mipLevel;
}

/*
=============
Image_LoadCube
=============
*/
static GfxImage *Image_LoadCube( ConvertValue *import, const char *name, unsigned imageDefFlags, int imageFlags )
{
	const char *suffix[6] = { "rt", "lf", "bk", "ft", "up", "dn" };
	unsigned char *pics[6];
	char altname[MAX_PATH];
	size_t len;
	char *mipIndex;
	unsigned controlWord;
	int i;
	unsigned short faceWidth;
	unsigned short faceHeight;
	D3DFORMAT format;
	bool mipmaps;
	int width;
	int height;
	D3DFORMAT faceFormat;
	bool faceMipmaps;
	GfxImage *image;

	len = strlen( name );
	if ( len >= MAX_PATH )
		throw Exception( va( "Cube map name '%s' exceeds max path", name ) );

	strcpy( altname, name );
	len = FindExtension( altname ) - altname;
	sanityCheck( len >= 0 && len <= strlen( altname ) );
	mipIndex = strchr( altname, '#' );
	if ( mipIndex )
		len = mipIndex - altname - 3;
	else
		len -= 4;
	if ( !_strnicmp( &altname[len], "_ft", 3 ) )
	{
		len++;

		width = 0;
		height = 0;
		faceFormat = D3DFMT_UNKNOWN;
		faceMipmaps = false;
		for ( i = 0; i < 6; i++ )
		{
			assert( strlen( suffix[i] ) == 2 );
			altname[len + 0] = suffix[i][0];
			altname[len + 1] = suffix[i][1];
			Image_LoadFromFile( import, altname, &pics[i], &faceWidth, &faceHeight, &format, &mipmaps );
			if ( !pics[i] )
				throw Exception( va( "Cube map missing face image '%s'\n", altname ) );

			if ( i == 0 )
			{
				width = faceWidth;
				height = faceHeight;
				faceFormat = format;
				faceMipmaps = mipmaps;
				if ( width != height )
					throw Exception( va( "Cube map face images must be square ('%s')\n", altname ) );
			}
			else
			{
				if ( width != faceWidth || height != faceHeight )
					throw Exception( va( "Cube map face images are not all the same size ('%s')\n", altname ) );
				if ( faceFormat != format )
					throw Exception( va( "Cube map face images are not all the same format ('%s')\n", altname ) );
				if ( faceMipmaps != mipmaps )
					throw Exception( va( "Cube map face images do not all have / fail to have mipmaps ('%s')\n", altname ) );
			}
		}

		if ( width != CUBE_MAP_HIGH_MIP_SIZE )
			faceMipmaps = false;
		assert( width == height );
		R_OrientCubemapFaces( (unsigned int **)pics, width );

		image = Image_Alloc( name, MAPTYPE_CUBE, faceFormat, width, height, imageDefFlags, imageFlags );
		controlWord = _controlfp( _PC_53, _MCW_PC );
		Image_SetCubePixels( import, image, pics, image->format, faceMipmaps );
		_controlfp( controlWord, _MCW_PC );
		for ( i = 0; i < 6; i++ )
			delete[] pics[i];
		return image;
	}
	throw Exception( va( "Cube map image must be the front face ('_ft' suffix, such as 'sky_ft.tga')\nImage was '%s'\n", name ) );
}

/*
=============
Image_LoadNew
=============
*/
static GfxImage *Image_LoadNew( ConvertValue *import, const char *name, int mapType, unsigned imageDefFlags, int imageFlags, int textureAtlasRowCount, int textureAtlasColumnCount )
{
	GfxImage *image;

	imgLoadGlob->anyChanged = true;
	Image_InitInput( &imgLoadGlob->imageInput );

	if ( mapType == MAPTYPE_2D )
		image = Image_Load2D( import, name, imageDefFlags, imageFlags, textureAtlasRowCount, textureAtlasColumnCount );
	else if ( mapType == MAPTYPE_CUBE )
		image = Image_LoadCube( import, name, imageDefFlags, imageFlags );
	else
		throw Exception( "unhandled case" );

	sanityCheck( image );
	image->input = imgLoadGlob.Get()->imageInput;
	if ( imageDefFlags & IMGDEF_NORMALMAP )
		Image_RemapNormalMap( image );
	return image;
}

/*
=============
Image_Load
=============
*/
GfxImage *Image_Load( ConvertValue *cv, const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags, int imageFlags, int textureAtlasRowCount, int textureAtlasColumnCount )
{
	GfxImage *image;

	assert( name );

	image = Image_FindExisting( cv, name, mapType, imageDefFlagsValid, imageDefFlags, imageFlags );
	if ( !image )
	{
		if ( !imageDefFlagsValid )
			throw Exception( va( "Image_Load: Material didn't previously load or cache '%s', which is not a builtin and is being used as a refimage", name ) );
		image = Image_LoadNew( cv, name, mapType, imageDefFlags, imageFlags, textureAtlasRowCount, textureAtlasColumnCount );
		sanityCheck( image );
	}
	assert( !imageDefFlagsValid || (imageDefFlags & IMGDEF_NOPICMIP) == (image->flags & IMGDEF_NOPICMIP) );
	return image;
}

/*
=============
Image_CreateConstantColor
=============
*/
static GfxImage *Image_CreateConstantColor( const char *name, int mapType, unsigned char r, unsigned char g, unsigned char b, unsigned char a )
{
	unsigned char pic[4 * 4 * 4];
	GfxImage *image;
	int i;

	if ( mapType != MAPTYPE_2D )
		throw Exception( va( "'%s' must be used as a 2D texture", name ) );

	image = Image_Alloc( name, MAPTYPE_2D, D3DFMT_A8R8G8B8, 4, 4, IMGDEF_NOPICMIP, 0 );
	image->isConstantColor = true;
	assert( sizeof( pic ) == image->width * image->height * image->channelCount );
	for ( i = 0; i < sizeof( pic ); i += 4 )
	{
		pic[i + 0] = b;
		pic[i + 1] = g;
		pic[i + 2] = r;
		pic[i + 3] = a;
	}
	Image_SetPixels( NULL, image, pic, 0, D3DFMT_A8R8G8B8, false, 0, 1, 1 );
	return image;
}

/*
=============
Image_CreateWhite
=============
*/
static GfxImage *Image_CreateWhite( const char *name, int mapType )
{
	GfxImage *imgDef;

	imgDef = Image_CreateConstantColor( name, mapType, 255, 255, 255, 255 );
	assert( imgDef );
	return imgDef;
}

/*
=============
Image_CreateBlack
=============
*/
static GfxImage *Image_CreateBlack( const char *name, int mapType )
{
	GfxImage *imgDef;

	imgDef = Image_CreateConstantColor( name, mapType, 0, 0, 0, 255 );
	assert( imgDef );
	return imgDef;
}

/*
=============
Image_CreateGray
=============
*/
static GfxImage *Image_CreateGray( const char *name, int mapType )
{
	return Image_CreateConstantColor( name, mapType, 128, 128, 128, 128 );
}

/*
=============
Image_CreateIdentityNormalMap
=============
*/
static GfxImage *Image_CreateIdentityNormalMap( const char *name, int mapType )
{
	return Image_CreateConstantColor( name, mapType, 128, 128, 128, 128 );
}

/*
=============
Image_CreateHemisphericalHarmonics
=============
*/
static GfxImage *Image_CreateHemisphericalHarmonics( const char *name, int mapType )
{
	unsigned char pic[HEMISPHERE_MAP_SIZE * HEMISPHERE_MAP_SIZE * 4];
	unsigned char *pixel;
	GfxImage *image;
	int x, y;
	float dirX, dirY, dirZ;
	float lengthSq;
	float length;
	double harmonic;

	image = Image_Alloc( name, mapType, D3DFMT_A8R8G8B8, HEMISPHERE_MAP_SIZE, HEMISPHERE_MAP_SIZE, IMGDEF_NOPICMIP, 0 );
	assert( sizeof( pic ) == image->width * image->height * image->channelCount );
	pixel = pic;
	for ( y = 0; y < HEMISPHERE_MAP_SIZE; y++ )
	{
		for ( x = 0; x < HEMISPHERE_MAP_SIZE; x++ )
		{
			// texel center to [-1, 1]
			dirX = ( ( ( x + 0.5 ) / HEMISPHERE_MAP_SIZE ) * 2 ) - 1.0;
			dirY = ( ( ( y + 0.5 ) / HEMISPHERE_MAP_SIZE ) * 2 ) - 1.0;
			lengthSq = dirX * dirX + dirY * dirY;
			if ( lengthSq > 1.0f )
			{
				length = sqrt( (double)lengthSq );
				dirX /= length;
				dirY /= length;
				lengthSq = 1.0f;
			}
			dirZ = sqrt( 1.0f - lengthSq ) * 2 - 1.0f;
			harmonic = sqrt( 3.0 * ( 1.0f - dirZ * dirZ ) / ( 4.0 * M_PI * lengthSq ) );
			pixel[2] = RoundToInt( ( ( dirX * harmonic ) + 0.5 ) * 255.0 );
			pixel[1] = RoundToInt( ( ( dirY * harmonic ) + 0.5 ) * 255.0 );
			pixel[0] = RoundToInt( ( ( dirZ * sqrt( 3.0 / ( 4.0 * M_PI ) ) ) + 0.5 ) * 255.0 );
			pixel[3] = 21;
			pixel += 4;
		}
	}
	Image_SetPixels( NULL, image, pic, 0, D3DFMT_A8R8G8B8, false, 0, 1, 1 );
	return image;
}

/*
=============
Image_LoadBuiltin
=============
*/
static GfxImage *Image_LoadBuiltin( const char *name, int mapType )
{
	if ( !_stricmp( name, "$white" ) )
		return Image_CreateWhite( name, mapType );
	if ( !_stricmp( name, "$black" ) )
		return Image_CreateBlack( name, mapType );
	if ( !_stricmp( name, "$gray" ) )
		return Image_CreateGray( name, mapType );
	if ( !_stricmp( name, "$identityNormalMap" ) )
		return Image_CreateIdentityNormalMap( name, mapType );
	if ( !_stricmp( name, "$hemisphericalHarmonics" ) )
		return Image_CreateHemisphericalHarmonics( name, mapType );
	throw Exception( va( "unknown builtin image '%s'", name ) );
}

/*
=============
Image_LoadBuiltinImage
=============
*/
GfxImage *Image_LoadBuiltinImage( const char *name, int mapType )
{
	GfxImage *image;

	assert( name );
	assert( name[0] == '$' );

	image = Image_FindExisting( NULL, name, mapType, true, IMGDEF_NOPICMIP, 0 );
	if ( !image )
		image = Image_LoadBuiltin( name, mapType );
	return image;
}

/*
=============
Image_LoadPixels
=============
*/
void Image_LoadPixels( ConvertValue *cv, GfxImage *image )
{
	int chanIndex;
	GfxImage *chanImage;
	GfxImage *newImage;

	assert( image->pixels[0][0] == NULL );
	if ( image->compositeChannelCount )
	{
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			chanImage = image->channels[chanIndex].image;
			if ( !chanImage->pixels[0][0] )
			{
				Image_LoadPixels( cv, chanImage );
				sanityCheck( chanImage->pixels[0][0] );
			}
		}
		Image_BuildComposite( cv, image );
		return;
	}
	if ( image->name[0] == '$' )
		newImage = Image_LoadBuiltin( image->name, image->mapType );
	else
		newImage = Image_LoadNew( cv, image->name, image->mapType, image->flags, 0, 1, 1 );
	assert( newImage->width == image->width );
	assert( newImage->height == image->height );
	assert( newImage->depth == image->depth );

	memcpy( image->pixels, newImage->pixels, sizeof( image->pixels ) );
	memset( newImage->pixels, 0, sizeof( newImage->pixels ) );
	Image_Free( newImage );
}

/*
=============
Image_MarkAnyChanged
=============
*/
void Image_MarkAnyChanged()
{
	imgLoadGlob->anyChanged = true;
}

/*
=============
Image_GetFaceCount
=============
*/
int Image_GetFaceCount( const GfxImage *image )
{
	assert( image );

	switch ( image->mapType )
	{
	case MAPTYPE_2D:
		return 1;

	case MAPTYPE_CUBE:
		return 6;

	default:
		sanityCheckFail( "unhandled case" );
		return 0;
	}
}

/*
=============
Image_GetIndex
=============
*/
static short Image_GetIndex( const GfxImage *image )
{
	short imageIndex;

	for ( imageIndex = 0; imageIndex < imgLoadGlob->loadedImageCount; imageIndex++ )
	{
		if ( imgLoadGlob->loadedImages[imageIndex] == image )
			return imageIndex;
	}
	for ( imageIndex = 0; imageIndex < imgLoadGlob->loadedImageCount; imageIndex++ )
	{
		if ( !_stricmp( imgLoadGlob->loadedImages[imageIndex]->name, image->name ) )
			return imageIndex;
	}
	for ( imageIndex = 0; imageIndex < imgLoadGlob->loadedImageCount; imageIndex++ )
		printf( "image %2i: %p '%s'\n", imageIndex, imgLoadGlob->loadedImages[imageIndex], imgLoadGlob->loadedImages[imageIndex]->name );
	sanityCheckFail( va( "image %p '%s' is not among the %i loaded images", image, image->name, imgLoadGlob->loadedImageCount ) );
	return -1;
}

/*
=============
Image_GetSourcePath
=============
*/
const char *Image_GetSourcePath( ConvertValue *import, const char *name )
{
	assert( import );
	assert( name );

	if ( !_strnicmp( name, import->GetSourceRootDirectory(), strlen( import->GetSourceRootDirectory() ) ) )
		strcpy( imgLoadGlob->sourcePath, name );
	else
		sprintf( imgLoadGlob->sourcePath, "%s%s", import->GetSourceRootDirectory(), name );
	return imgLoadGlob->sourcePath;
}

/*
=============
Image_MakeRelativePath
=============
*/
static void Image_MakeRelativePath( char *path, ConvertValue *import )
{
	char rootDir[MAX_PATH];
	int rootLength;

	assert( path );
	assert( import );

	strcpy( rootDir, import->GetSourceRootDirectory() );
	_strlwr( rootDir );
	rootLength = strlen( rootDir );
	_strlwr( path );
	if ( !_strnicmp( path, rootDir, rootLength ) )
	{
		strcpy( rootDir, path );
		strcpy( path, rootDir + rootLength );
	}
}

/*
=============
Image_MakeRelativeSourcePaths
=============
*/
void Image_MakeRelativeSourcePaths( ImageInput *input, ConvertValue *import )
{
	int sourceIndex;

	assert( input );
	assert( import );

	if ( input->sourceImageCount < 1 )
		return;

	for ( sourceIndex = 0; sourceIndex < input->sourceImageCount; sourceIndex++ )
		Image_MakeRelativePath( input->sourceImages[sourceIndex].relativePath, import );
}

/*
=============
Image_WriteCacheDependencies
=============
*/
void Image_WriteCacheDependencies( ConvertValue *cv )
{
	const char *filename;
	FILE *fp;
	FileBuffer fbuf;
	int imageIndex;
	GfxImage *image;
	int chanIndex;
	CriticalSectionLock lock( &fileCriticalSection );

	if ( !imgLoadGlob->anyChanged )
		return;

	filename = va( "%sconvertcache\\%s%s%s", cv->GetSourceRootDirectory(), cv->GetTargetRootDirectory(), cv->GetRelativeTargetDirectory( 0 ), Image_GetNameWithoutDirPrefix( cv ) );
	fp = fopen( filename, "wb" );
	if ( !fp )
	{
		CreatePath( filename );
		fp = fopen( filename, "wb" );
		if ( !fp )
			return;
	}

	FileBuffer_Init( &fbuf );
	fbuf.bigEndian = false;
	FileBuffer_WriteLong( &fbuf, IMAGE_CACHE_VERSION );
	FileBuffer_WriteLong( &fbuf, imgLoadGlob->loadedImageCount );
	for ( imageIndex = 0; imageIndex < imgLoadGlob->loadedImageCount; imageIndex++ )
	{
		image = imgLoadGlob.Get()->loadedImages[imageIndex];
		FileBuffer_AppendData( &fbuf, image->name, sizeof( image->name ) );
		FileBuffer_WriteLong( &fbuf, image->format );
		FileBuffer_WriteLong( &fbuf, image->mapType );
		FileBuffer_WriteLong( &fbuf, image->iwiFormat );
		FileBuffer_WriteByte( &fbuf, image->isConstantColor );
		FileBuffer_WriteByte( &fbuf, image->flags );
		FileBuffer_WriteShort( &fbuf, image->width );
		FileBuffer_WriteShort( &fbuf, image->height );
		FileBuffer_WriteShort( &fbuf, image->depth );
		FileBuffer_WriteLong( &fbuf, image->channelCount );
		FileBuffer_WriteLong( &fbuf, image->mipmapCount );
		FileBuffer_WriteLong( &fbuf, image->compositeChannelCount );
		FileBuffer_WriteLong( &fbuf, image->referenceChannel );
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			FileBuffer_WriteShort( &fbuf, Image_GetIndex( image->channels[chanIndex].image ) );
			FileBuffer_WriteShort( &fbuf, image->channels[chanIndex].chanIndex );
			FileBuffer_AppendData( &fbuf, image->channels[chanIndex].remap, sizeof( image->channels[chanIndex].remap ) );
		}
		FileBuffer_AppendData( &fbuf, &image->input, image->input.sourceImageCount * sizeof( SourceImage ) + offsetof( ImageInput, sourceImages ) );
	}

	FileBuffer_WriteToFile( &fbuf, filename, fp );
	fclose( fp );
	FileBuffer_Free( &fbuf );
}

/*
=============
Image_ReadCache
=============
*/
static bool Image_ReadCache( ConvertValue *cv, FILE *fp )
{
	int version;
	int cacheIndex;
	GfxImage *image;
	int chanIndex;
	short imageIndex;
	CriticalSectionLock lock( &fileCriticalSection );

	fread( &version, sizeof( version ), 1, fp );
	if ( version != IMAGE_CACHE_VERSION )
		return false;

	fread( &imgLoadGlob.Get()->cachedImageCount, sizeof( imgLoadGlob.Get()->cachedImageCount ), 1, fp );
	if ( imgLoadGlob->cachedImageCount <= 0 || imgLoadGlob->cachedImageCount > ARRAY_COUNT( imgLoadGlob->cachedImages ) )
		return false;

	for ( cacheIndex = 0; cacheIndex < imgLoadGlob->cachedImageCount; cacheIndex++ )
	{
		imgLoadGlob->cachedImages[cacheIndex].loaded = NULL;
		imgLoadGlob->cachedImages[cacheIndex].isValidated = false;

		image = &imgLoadGlob->cachedImages[cacheIndex].image;
		fread( image->name, 1, sizeof( image->name ), fp );
		Image_MakeRelativePath( image->name, cv );
		fread( &image->format, 1, sizeof( image->format ), fp );
		fread( &image->mapType, 1, sizeof( image->mapType ), fp );
		fread( &image->iwiFormat, 1, sizeof( image->iwiFormat ), fp );
		fread( &image->isConstantColor, 1, sizeof( image->isConstantColor ), fp );
		fread( &image->flags, 1, sizeof( image->flags ), fp );
		image->isCachedData = true;
		fread( &image->width, 1, sizeof( image->width ), fp );
		fread( &image->height, 1, sizeof( image->height ), fp );
		fread( &image->depth, 1, sizeof( image->depth ), fp );
		fread( &image->channelCount, 1, sizeof( image->channelCount ), fp );
		fread( &image->mipmapCount, 1, sizeof( image->mipmapCount ), fp );
		fread( &image->compositeChannelCount, 1, sizeof( image->compositeChannelCount ), fp );
		fread( &image->referenceChannel, 1, sizeof( image->referenceChannel ), fp );
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			fread( &imageIndex, 1, sizeof( imageIndex ), fp );
			image->channels[chanIndex].image = &imgLoadGlob->cachedImages[imageIndex].image;
			fread( &image->channels[chanIndex].chanIndex, 1, sizeof( image->channels[chanIndex].chanIndex ), fp );
			fread( image->channels[chanIndex].remap, 1, sizeof( image->channels[chanIndex].remap ), fp );
		}
		if ( fread( &image->input, offsetof( ImageInput, sourceImages ), 1, fp ) != 1 )
			return false;
		if ( image->input.version != IMAGE_INPUT_VERSION )
			return false;
		if ( fread( image->input.sourceImages, sizeof( SourceImage ), image->input.sourceImageCount, fp ) != image->input.sourceImageCount )
			return false;
		Image_MakeRelativeSourcePaths( &image->input, cv );
	}

	return true;
}

/*
=============
Image_BeginConversion
=============
*/
void Image_BeginConversion( ConvertValue *cv )
{
	const char *filename;
	FILE *fp;
	ImageLoadGlobals *imgGlob;
	CriticalSectionLock lock( &fileCriticalSection );

	imgGlob = imgLoadGlob.Get();
	memset( imgGlob, 0, sizeof( *imgGlob ) );
	sanityCheck( imgGlob->anyChanged == false );
	sanityCheck( imgGlob->knownFileCount == 0 );
	sanityCheck( imgGlob->cachedImageCount == 0 );

	filename = va( "%sconvertcache\\%s%s%s", cv->GetSourceRootDirectory(), cv->GetTargetRootDirectory(), cv->GetRelativeTargetDirectory( 0 ), Image_GetNameWithoutDirPrefix( cv ) );
	fp = fopen( filename, "rb" );
	if ( !fp )
		return;
	if ( !Image_ReadCache( cv, fp ) )
		imgGlob->cachedImageCount = 0;
	fclose( fp );
}
