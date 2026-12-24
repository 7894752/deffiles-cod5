#ifndef MATERIAL_IMAGE_MIPMAP_H
#define MATERIAL_IMAGE_MIPMAP_H
#include "image_types.h"

float Vec3Normalize( float v[3] );

/*
=============
Image_Wrap
=============
*/
template<typename T>
static inline T Image_Wrap( T coord, T size )
{
	return (coord + size) % size;
}

/*
=============
Image_FilterMipPixel
=============
*/
template<class Pixel, int CHANNEL_COUNT, bool CLAMP_U, bool CLAMP_V, bool GAMMA>
static float Image_FilterMipPixel( const Pixel *inImage, int outX, int outY,
	int inWidth, int inHeight, int channel )
{
	const double filter[4][4] =
	{
		{ 0.6 * 0.6, -0.6 * 3.3, -0.6 * 3.3, 0.6 * 0.6 },
		{ -0.6 * 3.3, 3.3 * 3.3, 3.3 * 3.3, -0.6 * 3.3 },
		{ -0.6 * 3.3, 3.3 * 3.3, 3.3 * 3.3, -0.6 * 3.3 },
		{ 0.6 * 0.6, -0.6 * 3.3, -0.6 * 3.3, 0.6 * 0.6 }
	};
	double color = 0.0;
	double weight = 0.0;
	int i, j;
	for ( i = 0; i != 4; i++ )
	{
		for ( j = 0; j != 4; j++ )
		{
			int x = (2 * outX - 1) + j;
			int y = (2 * outY - 1) + i;
			int sourceX, sourceY;
			sourceX = CLAMP_U ? I_clamp( x, 0, inWidth - 1 ) : Image_Wrap( x, inWidth );
			sourceY = CLAMP_V ? I_clamp( y, 0, inHeight - 1 ) : Image_Wrap( y, inHeight );
			double sampleWeight = filter[i][j];
			double sample = inImage[(sourceY * inWidth + sourceX) * CHANNEL_COUNT + channel];
			if ( GAMMA )
				sample = Image_SrgbToLinear( sample );
			color += sample * sampleWeight;
			weight += sampleWeight;
		}
	}
	if ( GAMMA )
		return Image_LinearToSrgb( color / weight );
	return color / weight;
}

/*
=============
Image_ResampleNormalMip
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE, bool CLAMP_U, bool CLAMP_V>
static void Image_ResampleNormalMip( const Pixel *inImage, int inWidth, int inHeight,
	Pixel *outImage, int outWidth, int outHeight )
{
	int x, y, channel;
	for ( y = 0; y < outHeight; y++ )
	{
		for ( x = 0; x < outWidth; x++ )
		{
			float color[CHANNEL_COUNT];
			for ( channel = 0; channel != CHANNEL_COUNT; channel++ )
				color[channel] = Image_FilterMipPixel<Pixel, CHANNEL_COUNT, CLAMP_U, CLAMP_V, false>( inImage, x, y, inWidth, inHeight, channel );
			for ( channel = 0; channel != 3; channel++ )
				color[channel] = (color[channel] - MIN_VALUE) * 2.0f / 255.0f - 1.0f;
			Vec3Normalize( color );
			for ( channel = 0; channel != 3; channel++ )
				color[channel] = (color[channel] + 1.0f) * 0.5f * 255.0f + MIN_VALUE;
			for ( channel = 0; channel != CHANNEL_COUNT; channel++ )
			{
				int value = (int)(color[channel] + 0.5f);
				outImage[(y * outWidth + x) * CHANNEL_COUNT + channel] = I_clamp( value, MIN_VALUE, MAX_VALUE );
			}
		}
	}
}

/*
=============
Image_ResampleColorMip
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE, bool CLAMP_U, bool CLAMP_V>
static void Image_ResampleColorMip( const Pixel *inImage, int inWidth, int inHeight,
	Pixel *outImage, int outWidth, int outHeight )
{
	int x, y, channel;
	for ( y = 0; y < outHeight; y++ )
	{
		for ( x = 0; x < outWidth; x++ )
		{
			float color[CHANNEL_COUNT];
			for ( channel = 0; channel != CHANNEL_COUNT; channel++ )
			{
				if ( CHANNEL_COUNT == 4 && channel == 3 )
					color[channel] = Image_FilterMipPixel<Pixel, CHANNEL_COUNT, CLAMP_U, CLAMP_V, false>( inImage, x, y, inWidth, inHeight, channel );
				else
					color[channel] = Image_FilterMipPixel<Pixel, CHANNEL_COUNT, CLAMP_U, CLAMP_V, true>( inImage, x, y, inWidth, inHeight, channel );
			}
			for ( channel = 0; channel != CHANNEL_COUNT; channel++ )
			{
				int value = (int)(color[channel] + 0.5f);
				outImage[(y * outWidth + x) * CHANNEL_COUNT + channel] = I_clamp( value, MIN_VALUE, MAX_VALUE );
			}
		}
	}
}

/*
=============
Image_ResampleNormalMip
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE>
static inline void Image_ResampleNormalMip( const Pixel *inImage, int inWidth, int inHeight,
	Pixel *outImage, int outWidth, int outHeight, unsigned imageDefFlags )
{
	if ( imageDefFlags & IMGDEF_CLAMP_U )
	{
		if ( imageDefFlags & IMGDEF_CLAMP_V )
			Image_ResampleNormalMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, true, true>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
		else
			Image_ResampleNormalMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, true, false>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
	}
	else
	{
		if ( imageDefFlags & IMGDEF_CLAMP_V )
			Image_ResampleNormalMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, false, true>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
		else
			Image_ResampleNormalMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, false, false>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
	}
}

/*
=============
Image_ResampleColorMip
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE>
static inline void Image_ResampleColorMip( const Pixel *inImage, int inWidth, int inHeight,
	Pixel *outImage, int outWidth, int outHeight, unsigned imageDefFlags )
{
	if ( imageDefFlags & IMGDEF_CLAMP_U )
	{
		if ( imageDefFlags & IMGDEF_CLAMP_V )
			Image_ResampleColorMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, true, true>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
		else
			Image_ResampleColorMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, true, false>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
	}
	else
	{
		if ( imageDefFlags & IMGDEF_CLAMP_V )
			Image_ResampleColorMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, false, true>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
		else
			Image_ResampleColorMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE, false, false>( inImage, inWidth, inHeight, outImage, outWidth, outHeight );
	}
}

/*
=============
Image_MipMapLevel
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE>
static void Image_MipMapLevel( Pixel *inImage, int inWidth, int inHeight, unsigned imageDefFlags )
{
	bool normalMap = (imageDefFlags & IMGDEF_NORMALMAP) != 0;
	int outWidth, outHeight, outSize;
	Pixel *outImage;
	assert( inWidth > 1 || inHeight > 1 );
	outWidth = inWidth >> 1;
	outHeight = inHeight >> 1;
	if ( !outWidth )
		outWidth = 1;
	if ( !outHeight )
		outHeight = 1;
	outSize = outWidth * outHeight * CHANNEL_COUNT;
	outImage = (Pixel *)malloc( outSize );
	assert( outImage );
	if ( normalMap )
		Image_ResampleNormalMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE>( inImage, inWidth, inHeight, outImage, outWidth, outHeight, imageDefFlags );
	else
		Image_ResampleColorMip<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE>( inImage, inWidth, inHeight, outImage, outWidth, outHeight, imageDefFlags );
	memcpy( inImage, outImage, outSize );
	free( outImage );
}

/*
=============
Image_MipMap
=============
*/
template<class Pixel, int CHANNEL_COUNT, int MIN_VALUE, int MAX_VALUE>
static inline void Image_MipMap( Pixel *inImage, int inWidth, int inHeight, unsigned imageDefFlags,
	int atlasRows, int atlasColumns )
{
	int tileWidth, tileHeight;
	int outTileWidth, outTileHeight;
	int outWidth, outHeight;
	Pixel *tempSpace;
	int row, column;

	imageDefFlags |= IMGDEF_CLAMP_U | IMGDEF_CLAMP_V;
	assertWithInt( atlasColumns > 0, atlasColumns );
	assertWithInt( atlasRows > 0, atlasRows );
	if ( atlasColumns == 1 && atlasRows == 1 )
	{
		Image_MipMapLevel<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE>( inImage, inWidth, inHeight, imageDefFlags );
		return;
	}
	assert( atlasColumns > 1 || atlasRows > 1 );
	tileWidth = inWidth / atlasColumns;
	tileHeight = inHeight / atlasRows;
	outTileWidth = tileWidth >> 1;
	outTileHeight = tileHeight >> 1;
	if ( outTileWidth < 1 || outTileHeight < 1 )
	{
		Image_MipMapLevel<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE>( inImage, inWidth, inHeight, imageDefFlags );
		return;
	}
	outWidth = inWidth >> 1;
	outHeight = inHeight >> 1;
	assertWithInt( outWidth >= 1, outWidth );
	assertWithInt( outHeight >= 1, outHeight );
	tempSpace = (Pixel *)malloc( inWidth * inHeight * CHANNEL_COUNT );
	assert( tempSpace );
	{
		Pixel *tileImage = tempSpace;
		for ( row = 0; row != atlasRows; row++ )
		{
			for ( column = 0; column != atlasColumns; column++ )
			{
				Pixel *src = &inImage[(row * tileHeight * inWidth + column * tileWidth) * CHANNEL_COUNT];
				Pixel *dst = tileImage;
				Image_CopyPitch( dst, tileWidth * CHANNEL_COUNT, src, inWidth * CHANNEL_COUNT, tileWidth * CHANNEL_COUNT, tileHeight );
				Image_MipMapLevel<Pixel, CHANNEL_COUNT, MIN_VALUE, MAX_VALUE>( tileImage, tileWidth, tileHeight, imageDefFlags );
				tileImage += tileWidth * tileHeight * CHANNEL_COUNT;
			}
		}
	}
	{
		Pixel *tileImage = tempSpace;
		for ( row = 0; row != atlasRows; row++ )
		{
			for ( column = 0; column != atlasColumns; column++ )
			{
				Pixel *src = tileImage;
				Pixel *dst = &inImage[(row * outTileHeight * outWidth + column * outTileWidth) * CHANNEL_COUNT];
				Image_CopyPitch( dst, outWidth * CHANNEL_COUNT, src, outTileWidth * CHANNEL_COUNT, outTileWidth * CHANNEL_COUNT, outTileHeight );
				tileImage += tileWidth * tileHeight * CHANNEL_COUNT;
			}
		}
	}
	free( tempSpace );
}

#endif
