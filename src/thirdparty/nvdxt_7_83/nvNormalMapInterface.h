/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: the normal map conversion interface of the library (members defined in NormalMapGenFloat.obj
 * and NormalMapGen.obj of the public 7.83 library). The June callers pass byte flags for both final choices.
 * The accessor bodies follow the CodeView-bearing 7.83 objects.
 */

#ifndef NVNORMALMAPINTERFACE_H
#define NVNORMALMAPINTERFACE_H

#include <dds/tPixel.h>
#include <dds/ddsTypes.h>
#include <dds/ConvertColor.h>


class nvNormalMapInterface
{
public:

	fpPixel & GetColor_Safe( nvMatrix<fpPixel> & image, size_t y, size_t x )
	{
		y = ulMax<size_t>( 0, y );
		x = ulMax<size_t>( 0, x );

		x = ulMin<size_t>( image.width() - 1, x );
		y = ulMin<size_t>( image.height() - 1, y );

		return image( y, x );
	}

	fpPixel & GetColor( nvMatrix<fpPixel> & image, size_t y, size_t x )
	{
		return image( y, x );
	}

	float GetHeightFromAverageColor( nvMatrix<fpPixel> & image, size_t y, size_t x )
	{
		fpPixel & color = GetColor_Safe( image, y, x );

		float h = (float)( ( color.r + color.g + color.b ) / 3.0f );

		return h;
	}

	void ConvertToNormalMap( NormalMapFilters kerneltype, HeightConversionMethods colorcnv, AlphaResult alpha,
							 float heightScale, int minz, bool wrap, bool bInvertX, bool bInvertY,
							 bool addHeightMap, bool swapRGB, nvMatrix<fpPixel> & image );

	void ConvertColorToAlphaHeight( HeightConversionMethods method, nvMatrix<fpPixel> & image );

	void ConvertNormalMapToHeight( float scale, float bias, int width, int height, bool bInvertX, bool bInvertY,
                                   nvMatrix<fpPixel> & image );

    void BuildDepthMap( nvMatrix<fpPixel> & buf, float * depth, float * line, int px, int py, int dx, int dy,
						int sizex, int sizey, int axis, int invert, float factor );
};


#endif
