/* Image channels and composite construction. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "parser/assertive.h"
#include "exceptions.h"
#include "../convert_value.h"
#include "utils.h"
#include "image.h"


int GetTargetPlatform();
unsigned int Com_BlockChecksum32_Legacy( const void *buffer, int length );

/*
=============
Image_AddSourceImage
=============
*/
static void Image_AddSourceImage( const SourceImage *sourceImage, ImageInput *imageInput )
{
	int sourceIndex;

	assert( sourceImage );
	assert( imageInput );

	for ( sourceIndex = 0; sourceIndex < imageInput->sourceImageCount; sourceIndex++ )
	{
		if ( !strcmp( imageInput->sourceImages[sourceIndex].relativePath, sourceImage->relativePath ) )
			return;
	}

	sanityCheck( imageInput->sourceImageCount < ARRAY_COUNT( imageInput->sourceImages ) );
	imageInput->sourceImages[imageInput->sourceImageCount] = *sourceImage;
	imageInput->sourceImageCount++;
}

/*
=============
Image_AddSourceImages
=============
*/
static void Image_AddSourceImages( const ImageInput *sourceInput, ImageInput *imageInput )
{
	for ( int sourceIndex = 0; sourceIndex < sourceInput->sourceImageCount; sourceIndex++ )
		Image_AddSourceImage( &sourceInput->sourceImages[sourceIndex], imageInput );
}

/*
=============
Image_AppendNamePart
=============
*/
static int Image_AppendNamePart( char *dest, int length, int destSize, const char *part )
{
	const char *extension;
	int partLength;

	extension = FindExtension( (char *)part );
	if ( *extension )
	{
		extension--;
		assert( *extension == '.' );
	}
	partLength = extension - part;
	if ( length + partLength >= destSize )
		throw Exception( va( "composite name '%s...' longer than %i letters", dest, destSize - 1 ) );
	memcpy( dest + length, part, partLength );
	dest[length + partLength] = 0;
	return length + partLength;
}

/*
=============
Image_ShortenName
=============
*/
static void Image_ShortenName( char *name, int length )
{
	int maxLength;

	assert( name );
	assert( length > 0 );

	maxLength = 38;
	if ( length > maxLength )
	{
		char *hashStart = name + maxLength - 9;
		unsigned int checksum = Com_BlockChecksum32_Legacy( hashStart, name + length - hashStart );
		*hashStart = '~';
		sprintf( hashStart + 1, "%08x", checksum );
	}
}

/*
=============
Image_GetRemapHashName
=============
*/
static const char *Image_GetRemapHashName( const unsigned char *remap )
{
	static char remapName[3];

	int checksum = Com_BlockChecksum32_Legacy( remap, 256 );
	sprintf( remapName, "%02i", checksum % 100 );
	return remapName;
}

/*
=============
Image_GetRemapName
=============
*/
static const char *Image_GetRemapName( const unsigned char *remap )
{
	for ( int i = 0; i < 256; i++ )
	{
		if ( remap[i] != i )
			return Image_GetRemapHashName( remap );
	}
	return "";
}

/*
=============
Image_BuildCompositeName
=============
*/
static void Image_BuildCompositeName( const ImageComposite *composite, char *finalName, int finalNameSize )
{
	const char *remapName;
	int length;
	int chanIndex;
	const char *lastName;
	const char *name;
	const char *channelName;

	assert( composite );
	assert( finalName );

	finalName[0] = '~';
	finalName[1] = 0;
	length = 1;
	lastName = NULL;
	channelName = "";
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		name = Com_GetFilenameSubString( composite->channels[chanIndex].image->name );
		if ( name != lastName )
		{
			if ( chanIndex )
			{
				length = Image_AppendNamePart( finalName, length, finalNameSize, "&" );
			}
			length = Image_AppendNamePart( finalName, length, finalNameSize, name );
			length = Image_AppendNamePart( finalName, length, finalNameSize, "-" );
			lastName = name;
		}

		if ( composite->channels[chanIndex].chanIndex < 0 )
			channelName = "l";
		else if ( composite->channels[chanIndex].chanIndex == 2 )
			channelName = "r";
		else if ( composite->channels[chanIndex].chanIndex == 1 )
			channelName = "g";
		else if ( composite->channels[chanIndex].chanIndex == 0 )
			channelName = "b";
		else if ( composite->channels[chanIndex].chanIndex == 3 )
			channelName = "a";
		else
			sanityCheckFail( "unhandled case" );
		length = Image_AppendNamePart( finalName, length, finalNameSize, channelName );

		remapName = Image_GetRemapName( composite->channels[chanIndex].remap );
		if ( remapName[0] )
			length = Image_AppendNamePart( finalName, length, finalNameSize, remapName );
	}
	Image_ShortenName( finalName, length );
}

/*
=============
Image_FillChannel
=============
*/
static void Image_FillChannel( unsigned char *dest, int destStride, int destChannel, int pixelCount, unsigned char value )
{
	dest += destChannel;
	for ( int pixelIndex = pixelCount; pixelIndex; pixelIndex-- )
	{
		*dest = value;
		dest += destStride;
	}
}

/*
=============
Image_CopyChannel
=============
*/
static void Image_CopyChannel( unsigned char *dest, int destChannel, int destStride, const unsigned char *src, int srcStride, int srcChannel, int pixelCount, const unsigned char *remap )
{
	unsigned char gray;

	dest += destChannel;
	if ( srcChannel < 0 )
	{
		assert( srcStride >= 3 );
		for ( ; pixelCount; --pixelCount )
		{
			gray = ( src[0] + src[1] + src[2] + 1 ) / 3;
			*dest = remap[gray];
			dest += destStride;
			src += srcStride;
		}
	}
	else
	{
		src += srcChannel;
		for ( ; pixelCount; --pixelCount )
		{
			*dest = remap[*src];
			dest += destStride;
			src += srcStride;
		}
	}
}

/*
=============
Image_CheckCompositeSources
=============
*/
static void Image_CheckCompositeSources( const ImageComposite *composite )
{
	const GfxImage *refImage;
	const GfxImage *image;
	int chanIndex;

	refImage = composite->channels[composite->referenceChannel].image;
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		if ( chanIndex == composite->referenceChannel )
			continue;
		image = composite->channels[chanIndex].image;
		if ( image->format != D3DFMT_A8R8G8B8 )
			throw Exception( va( "compositing image: source image '%s' is not a compositable image type", image->name ) );
		if ( image->mapType != refImage->mapType )
			throw Exception( va( "compositing image: source images '%s' and '%s' are not the same type (2D, cubemap, etc)", composite->channels[0].image->name, image->name ) );
		if ( image->isConstantColor )
			continue;
		if ( image->width != refImage->width || image->height != refImage->height || image->depth != refImage->depth )
			throw Exception( va( "compositing image: source images '%s' and '%s' are not the same size", composite->channels[0].image->name, image->name ) );
		if ( image->mipmapCount != refImage->mipmapCount )
			throw Exception( va( "compositing image: source images '%s' and '%s' do not have the same mipmap count", composite->channels[0].image->name, image->name ) );
		if ( image->flags != refImage->flags )
			throw Exception( va( "compositing image: source images '%s' and '%s' do not have the same settings", composite->channels[0].image->name, image->name ) );
	}
}

/*
=============
Image_ChannelToPixelOffset
=============
*/
static int Image_ChannelToPixelOffset( int chanIndex, int channelCount )
{
	if ( channelCount < 3 || chanIndex == 3 )
		return chanIndex;

	if ( chanIndex == 0 )
		return 2;
	if ( chanIndex == 1 )
		return 1;

	sanityCheck( chanIndex == 2 );
	return 0;
}

/*
=============
Image_CreateComposite
=============
*/
GfxImage *Image_CreateComposite( ConvertValue *cv, ImageComposite *composite )
{
	char name[MAX_IMAGE_NAME];
	GfxImage *refImage;
	GfxImage *newImage;
	int chanIndex;
	int mapType;
	short width;
	short height;
	int mipmapCount;
	D3DFORMAT format;
	const ImageInput *input;

	assert( composite );
	assert( composite->channelCount >= 1 && composite->channelCount <= 4 );

	// the first channel that is not a constant color decides the size and type of the composite
	composite->referenceChannel = 0;
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		if ( !composite->channels[chanIndex].image->isConstantColor )
		{
			composite->referenceChannel = chanIndex;
			break;
		}
	}

	refImage = composite->channels[composite->referenceChannel].image;
	mapType = refImage->mapType;
	width = refImage->width;
	height = refImage->height;
	mipmapCount = refImage->mipmapCount;
	if ( refImage->format != D3DFMT_A8R8G8B8 )
	{
		throw Exception( va( "compositing image: source image '%s' is not a compositable image type", refImage->name ) );
	}

	Image_BuildCompositeName( composite, name, sizeof( name ) );
	newImage = Image_FindExisting( cv, name, refImage->mapType, true, refImage->flags, 0 );
	if ( newImage )
	{
		return newImage;
	}

	Image_CheckCompositeSources( composite );

	if ( composite->channelCount == 1 )
	{
		format = D3DFMT_L8;
	}
	else if ( composite->channelCount == 2 )
	{
		format = D3DFMT_A8L8;
	}
	else if ( composite->channelCount == 3 )
	{
		format = D3DFMT_X8R8G8B8;
	}
	else if ( composite->channelCount == 4 )
	{
		format = D3DFMT_A8R8G8B8;
	}
	else
	{
		sanityCheckFail( "unhandled case" );
		format = D3DFMT_A8R8G8B8;
	}
	newImage = Image_Alloc( name, mapType, format, width, height, composite->channels[0].image->flags, 0 );
	sanityCheck( newImage->pixels[0][0] == NULL );
	newImage->channelCount = composite->channelCount;
	newImage->mipmapCount = mipmapCount;
	memcpy( &newImage->compositeChannelCount, composite, sizeof( *composite ) );
	newImage->flags = composite->channels[composite->referenceChannel].image->flags;

	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		input = &composite->channels[chanIndex].image->input;
		Image_AddSourceImages( input, &newImage->input );
	}
	return newImage;
}

/*
=============
Image_BuildComposite
=============
*/
void Image_BuildComposite( ConvertValue *cv, GfxImage *image )
{
	int chanIndex;

	if ( image->pixels[0][0] )
		return;

	for ( chanIndex = 0; chanIndex < image->channelCount; chanIndex++ )
	{
		if ( !image->channels[chanIndex].image->pixels[0][0] )
			Image_LoadPixels( cv, image->channels[chanIndex].image );
	}

	GfxImage *refImage = image->channels[image->referenceChannel].image;
	short width = refImage->width;
	short height = refImage->height;
	short depth = refImage->depth;
	int mipmapCount = refImage->mipmapCount;
	assert( depth == 1 );

	int faceCount = Image_GetFaceCount( image );
	for ( int mipLevel = 0; mipLevel < mipmapCount; mipLevel++ )
	{
		int mipSize = Image_GetMipSize( image->format, width, height );
		for ( int faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			unsigned char *pixels = new unsigned char[mipSize];
			image->pixels[faceIndex][mipLevel] = pixels;
			if ( !pixels )
				throw Exception( va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize ) );

			int pixelCount = width * height;
			for ( chanIndex = 0; chanIndex < image->channelCount; chanIndex++ )
			{
				GfxImage *chanImage = image->channels[chanIndex].image;
				int pixelOffset = Image_ChannelToPixelOffset( chanIndex, image->channelCount );
				int srcChannel = image->channels[chanIndex].chanIndex;
				const unsigned char *remap = image->channels[chanIndex].remap;
				if ( chanImage->isConstantColor )
				{
					const unsigned char *src = chanImage->pixels[faceIndex][0];
					unsigned char value;
					if ( srcChannel < 0 )
						value = ( src[0] + src[1] + src[2] + 1 ) / 3;
					else
						value = src[srcChannel];
					value = remap[value];
					Image_FillChannel( pixels, image->channelCount, pixelOffset, pixelCount, value );
				}
				else
				{
					Image_CopyChannel( pixels, pixelOffset, image->channelCount, chanImage->pixels[faceIndex][mipLevel], chanImage->channelCount, srcChannel, pixelCount, remap );
					Image_AddSourceImages( &chanImage->input, &image->input );
				}
			}
		}

		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}
