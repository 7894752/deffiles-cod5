/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of fsharpen.obj: the floating point (fpPixel) versions of the library's sharpen filters - the
 * 1x1 / 3x3 / 5x5 convolution filters over a rolling set of line buffers (function statics, as in the 8 bit sharpen.obj),
 * the fpPixel port of Donald Graft's xsharpen rank-order sharpener (luma kept in the alpha channel while it runs) and
 * the filter dispatcher nvSharpen::FilterImage32F.  Rewritten statement by statement from the /Od twin of this object
 * in the public 7.83 debug library (nvDXTlibMTd.lib, CodeView local names and block scopes) and verified against the
 * 7.83 release object.  Original quirks are kept: the 5x5 filter frees only three of its five line buffers, rotates
 * PPLine from the old PrevLine and reads the next line at y + 1; xsharpen's luma weights g twice and its lower left
 * neighbour is x + 1.
 */

#include <string.h>

#include <dds/nvdxt_options.h>

#include "nvSharpen.h"
#include "nvFilters.h"


static void Filter1x1( nvMatrix<fpPixel> & image, sFilter1x1 * Filter )
{
	float C;

	if ( Filter == 0 || image.size() == 0 )
		return;

	if ( Filter->Div == 0 )
		Filter->Div = 1;

	if ( Filter->Filter == 1 && Filter->Div == 1 && Filter->Bias == 0 )
		return;

	for ( unsigned int i = 0; i < image.height(); i++ )
	{
		for ( unsigned int j = 0; j < image.width(); j++ )
		{
			fpPixel & Pos = image( i, j );

			for ( int j = 0; j < 4; j++ )
			{
				float v = Pos.p[j];

				C = ( v * Filter->Filter ) / Filter->Div + Filter->Bias;
				Pos.p[j] = C;
			}
		}
	}
}


void fpPixelCopy( fpPixel * dst, fpPixel * src, int count )
{
	for ( int i = 0; i < count; i++ )
		*dst++ = *src++;
}


static void Filter3x3( nvMatrix<fpPixel> & image, sFilter3x3 * Filter )
{
	static fpPixel * PrevLine = 0;
	static fpPixel * NextLine = 0;
	static fpPixel * CurrentLine = 0;
	static fpPixel * Pos[3][3];
	static int LastRowBytes = 0;
	int width = image.width();
	int height = image.height();
	float C;
	static fpPixel * TempLine;
	static fpPixel * Dest;
	int x, y;
	fpPixel * pNextLineSrc;

	if ( Filter == 0 || image.size() == 0 )
		return;

	if ( Filter->Div == 0 )
		Filter->Div = 1;

	if ( Filter->Filter[0][0] == 0 && Filter->Filter[0][1] == 0 && Filter->Filter[0][2] == 0 &&
		 Filter->Filter[1][0] == 0 && Filter->Filter[1][2] == 0 &&
		 Filter->Filter[2][0] == 0 && Filter->Filter[2][1] == 0 && Filter->Filter[2][2] == 0 )
	{
		sFilter1x1 FilterSmpl;

		FilterSmpl.Filter = Filter->Filter[1][1];
		FilterSmpl.Div = Filter->Div;
		FilterSmpl.Bias = Filter->Bias;
		Filter1x1( image, &FilterSmpl );
		return;
	}

	if ( width > LastRowBytes )
	{
		if ( PrevLine )
		{
			delete PrevLine;
			PrevLine = 0;
			delete CurrentLine;
			CurrentLine = 0;
			delete NextLine;
			NextLine = 0;
		}

		LastRowBytes = width;
		PrevLine = new fpPixel[width];
		memset( PrevLine, 0, width * sizeof( fpPixel ) );
		CurrentLine = new fpPixel[width];
		memset( CurrentLine, 0, width * sizeof( fpPixel ) );
		NextLine = new fpPixel[width];
		memset( NextLine, 0, width * sizeof( fpPixel ) );
	}

	fpPixelCopy( CurrentLine, image.pixels( 0 ), width );

	if ( image.height() == 1 )
		pNextLineSrc = image.pixels( 0 );
	else
		pNextLineSrc = image.pixels( width );

	fpPixelCopy( NextLine, pNextLineSrc, width );

	for ( y = 1; y < height - 1; y++ )
	{
		TempLine = PrevLine;
		PrevLine = CurrentLine;
		CurrentLine = NextLine;
		NextLine = TempLine;

		fpPixelCopy( NextLine, &image[( y + 1 ) * width], width );

		Pos[0][0] = PrevLine;
		Pos[0][1] = PrevLine + 1;
		Pos[0][2] = PrevLine + 2;
		Pos[1][0] = CurrentLine;
		Pos[1][1] = CurrentLine + 1;
		Pos[1][2] = CurrentLine + 2;
		Pos[2][0] = NextLine;
		Pos[2][1] = NextLine + 1;
		Pos[2][2] = NextLine + 2;

		Dest = &image[y * width + 1];

		for ( x = 1; x < width - 1; x++ )
		{
			for ( int j = 0; j < 4; j++ )
			{
				float p[3][3];

				for ( int m = 0; m < 3; m++ )
					for ( int n = 0; n < 3; n++ )
						p[m][n] = Pos[m][n]->p[j];

				C = ( p[0][0] * Filter->Filter[0][0] + p[0][1] * Filter->Filter[0][1] + p[0][2] * Filter->Filter[0][2] +
					  p[1][0] * Filter->Filter[1][0] + p[1][1] * Filter->Filter[1][1] + p[1][2] * Filter->Filter[1][2] +
					  p[2][0] * Filter->Filter[2][0] + p[2][1] * Filter->Filter[2][1] + p[2][2] * Filter->Filter[2][2] ) /
					Filter->Div + Filter->Bias;

				Dest->p[j] = C;
			}

			Dest++;

			for ( int m = 0; m < 3; m++ )
				for ( int n = 0; n < 3; n++ )
					Pos[m][n]++;
		}
	}
}


static void Filter5x5( nvMatrix<fpPixel> & image, sFilter5x5 * Filter )
{
	static fpPixel * PrevLine = 0;
	static fpPixel * NextLine = 0;
	static fpPixel * CurrentLine = 0;
	static fpPixel * Pos[5][5];
	static int LastRowBytes = 0;
	int width = image.width();
	int height = image.height();
	float C;
	static fpPixel * PPLine = 0;
	static fpPixel * TempLine;
	static fpPixel * Dest;
	int x, y;
	fpPixel * pNextLineSrc;
	static fpPixel * NNLine = 0;

	if ( Filter == 0 || image.size() == 0 )
		return;

	if ( Filter->Div == 0 )
		Filter->Div = 1;

	if ( Filter->Filter[0][0] == 0 && Filter->Filter[0][1] == 0 && Filter->Filter[0][2] == 0 && Filter->Filter[0][3] == 0 &&
		 Filter->Filter[0][4] == 0 &&
		 Filter->Filter[1][0] == 0 && Filter->Filter[1][4] == 0 &&
		 Filter->Filter[2][0] == 0 && Filter->Filter[2][4] == 0 &&
		 Filter->Filter[3][0] == 0 && Filter->Filter[3][4] == 0 &&
		 Filter->Filter[4][0] == 0 && Filter->Filter[4][1] == 0 && Filter->Filter[4][2] == 0 && Filter->Filter[4][3] == 0 &&
		 Filter->Filter[4][4] == 0 )
	{
		sFilter3x3 Filter3;

		Filter3.Filter[0][0] = Filter->Filter[1][1];
		Filter3.Filter[0][1] = Filter->Filter[1][2];
		Filter3.Filter[0][2] = Filter->Filter[1][3];
		Filter3.Filter[1][0] = Filter->Filter[2][1];
		Filter3.Filter[1][1] = Filter->Filter[2][2];
		Filter3.Filter[1][2] = Filter->Filter[2][3];
		Filter3.Filter[2][0] = Filter->Filter[3][1];
		Filter3.Filter[2][1] = Filter->Filter[3][2];
		Filter3.Filter[2][2] = Filter->Filter[3][3];
		Filter3.Div = Filter->Div;
		Filter3.Bias = Filter->Bias;
		Filter3x3( image, &Filter3 );
		return;
	}

	if ( width > LastRowBytes )
	{
		if ( PrevLine )
		{
			delete PrevLine;
			PrevLine = 0;
			delete CurrentLine;
			CurrentLine = 0;
			delete NextLine;
			NextLine = 0;
		}

		LastRowBytes = width;
		PPLine = new fpPixel[width];
		memset( PPLine, 0, width * sizeof( fpPixel ) );
		PrevLine = new fpPixel[width];
		memset( PrevLine, 0, width * sizeof( fpPixel ) );
		CurrentLine = new fpPixel[width];
		memset( CurrentLine, 0, width * sizeof( fpPixel ) );
		NextLine = new fpPixel[width];
		memset( NextLine, 0, width * sizeof( fpPixel ) );
		NNLine = new fpPixel[width];
		memset( NNLine, 0, width * sizeof( fpPixel ) );
	}

	fpPixelCopy( CurrentLine, image.pixels( 0 ), width );

	if ( image.height() == 1 )
		pNextLineSrc = image.pixels( 0 );
	else
		pNextLineSrc = image.pixels( width );

	fpPixelCopy( NNLine, pNextLineSrc, width );

	for ( y = 2; y < height - 2; y++ )
	{
		TempLine = PrevLine;
		PPLine = PrevLine;
		PrevLine = CurrentLine;
		CurrentLine = NextLine;
		NextLine = NNLine;
		NNLine = TempLine;

		fpPixelCopy( NNLine, &image[( y + 1 ) * width], width );

		Pos[0][0] = PPLine;
		Pos[0][1] = PPLine + 1;
		Pos[0][2] = PPLine + 2;
		Pos[0][3] = PPLine + 3;
		Pos[0][4] = PPLine + 4;
		Pos[1][0] = PrevLine;
		Pos[1][1] = PrevLine + 1;
		Pos[1][2] = PrevLine + 2;
		Pos[1][3] = PrevLine + 3;
		Pos[1][4] = PrevLine + 4;
		Pos[2][0] = CurrentLine;
		Pos[2][1] = CurrentLine + 1;
		Pos[2][2] = CurrentLine + 2;
		Pos[2][3] = CurrentLine + 3;
		Pos[2][4] = CurrentLine + 4;
		Pos[3][0] = NextLine;
		Pos[3][1] = NextLine + 1;
		Pos[3][2] = NextLine + 2;
		Pos[3][3] = NextLine + 3;
		Pos[3][4] = NextLine + 4;
		Pos[4][0] = NNLine;
		Pos[4][1] = NNLine + 1;
		Pos[4][2] = NNLine + 2;
		Pos[4][3] = NNLine + 3;
		Pos[4][4] = NNLine + 4;

		Dest = &image[y * width + 1];

		for ( x = 2; x < width - 2; x++ )
		{
			for ( int j = 0; j < 4; j++ )
			{
				float p[5][5];

				for ( int m = 0; m < 5; m++ )
					for ( int n = 0; n < 5; n++ )
						p[m][n] = Pos[m][n]->p[j];

				C = ( p[0][0] * Filter->Filter[0][0] + p[0][1] * Filter->Filter[0][1] + p[0][2] * Filter->Filter[0][2] +
					  p[0][3] * Filter->Filter[0][3] + p[0][4] * Filter->Filter[0][4] +
					  p[1][0] * Filter->Filter[1][0] + p[1][1] * Filter->Filter[1][1] + p[1][2] * Filter->Filter[1][2] +
					  p[1][3] * Filter->Filter[1][3] + p[1][4] * Filter->Filter[1][4] +
					  p[2][0] * Filter->Filter[2][0] + p[2][1] * Filter->Filter[2][1] + p[2][2] * Filter->Filter[2][2] +
					  p[2][3] * Filter->Filter[2][3] + p[2][4] * Filter->Filter[2][4] +
					  p[3][0] * Filter->Filter[3][0] + p[3][1] * Filter->Filter[3][1] + p[3][2] * Filter->Filter[3][2] +
					  p[3][3] * Filter->Filter[3][3] + p[3][4] * Filter->Filter[3][4] +
					  p[4][0] * Filter->Filter[4][0] + p[4][1] * Filter->Filter[4][1] + p[4][2] * Filter->Filter[4][2] +
					  p[4][3] * Filter->Filter[4][3] + p[4][4] * Filter->Filter[4][4] ) / Filter->Div + Filter->Bias;

				Dest->p[j] = C;
			}

			Dest++;

			for ( int m = 0; m < 5; m++ )
				for ( int n = 0; n < 5; n++ )
					Pos[m][n]++;
		}
	}
}


void nvSharpen::FilterImage32F( nvMatrix<fpPixel> & srcImage, SharpenFilterTypes filter_type )
{
	switch ( filter_type )
	{
	case kSharpenFilterNegative:
		Filter5x5( srcImage, &FilterNegative5x5 );
		break;
	case kSharpenFilterLighter:
		Filter5x5( srcImage, &FilterLighter5x5 );
		break;
	case kSharpenFilterDarker:
		Filter5x5( srcImage, &FilterDarker5x5 );
		break;
	case kSharpenFilterContrastMore:
		Filter5x5( srcImage, &FilterContrastMore5x5 );
		break;
	case kSharpenFilterContrastLess:
		Filter5x5( srcImage, &FilterContrastLess5x5 );
		break;
	case kSharpenFilterSmoothen:
		Filter5x5( srcImage, &FilterSmoothen5x5 );
		break;
	case kSharpenFilterSharpenSoft:
		Filter5x5( srcImage, &FilterSharpen5x5 );
		break;
	case kSharpenFilterSharpenMedium:
		Filter5x5( srcImage, &FilterSharpenMedium5x5 );
		break;
	case kSharpenFilterSharpenStrong:
		Filter5x5( srcImage, &FilterSharpenStrong5x5 );
		break;
	case kSharpenFilterFindEdges:
		Filter5x5( srcImage, &FilterFindEdges5x5 );
		break;
	case kSharpenFilterContour:
		Filter5x5( srcImage, &FilterContour5x5 );
		break;
	case kSharpenFilterEdgeDetect:
		Filter5x5( srcImage, &FilterEdgeDetect5x5 );
		break;
	case kSharpenFilterEdgeDetectSoft:
		Filter5x5( srcImage, &FilterEdgeDetectSoft5x5 );
		break;
	case kSharpenFilterEmboss:
		Filter5x5( srcImage, &FilterEmboss5x5 );
		break;
	case kSharpenFilterMeanRemoval:
		Filter5x5( srcImage, &FilterMeanRemoval5x5 );
		break;
	case kSharpenFilterUnSharp:
		{
			nvMatrix<fpPixel> dstImage( srcImage.width(), srcImage.height() );

			unsharp_region32F( srcImage, dstImage, 0, srcImage.width(), 0, srcImage.height() );
			srcImage = dstImage;
		}
		break;
	case kSharpenFilterXSharpen:
		{
			nvMatrix<fpPixel> dstImage( srcImage.width(), srcImage.height() );

			xsharpen( srcImage, dstImage );
			srcImage = dstImage;
		}
		break;
	case kSharpenFilterCustom:
		Filter5x5( srcImage, &FilterCustom5x5 );
		break;
	}
}


void nvSharpen::xsharpen_init32F( float _xsharpen_strength, float _xsharpen_threshold )
{
	xsharp_strength32F = _xsharpen_strength;
	xsharp_threshold32F = _xsharpen_threshold;
}


int nvSharpen::xsharpen( nvMatrix<fpPixel> & src_data, nvMatrix<fpPixel> & dst_data )
{
	int width = src_data.width();
	int height = src_data.height();
	fpPixel * src, * dst;
	int x, y;
	float r, g, b, R, G, B;
	float fstrengthInv = 1.0f - xsharp_strength32F;
	fpPixel p, min, max;
	float luma, lumac, lumamax, lumamin, mindiff, maxdiff;

	/* Copy first and last rows. */
	src = src_data.pixels( 0 );
	dst = dst_data.pixels( 0 );
	for ( x = 0; x < width; x++ )
		dst[x] = src[x];

	src = src_data.pixels( ( height - 1 ) * width );
	dst = dst_data.pixels( ( height - 1 ) * width );
	for ( x = 0; x < width; x++ )
		dst[x] = src[x];

	/* Copy first and last columns. */
	src = src_data.pixels( 0 );
	dst = dst_data.pixels( 0 );
	for ( y = 0; y < height; y++ )
	{
		dst[0] = src[0];
		dst[width - 1] = src[width - 1];
		src += width;
		dst += width;
	}

	/* Now calculate and store the pixel luminances for the remaining pixels. */
	src = src_data.pixels( 0 );
	for ( y = 0; y < height; y++ )
	{
		for ( x = 0; x < width; x++ )
		{
			r = src[x].r;
			g = src[x].g;
			b = src[x].b;
			float luma = r * 0.299f + g * 0.587f + g * 0.114f;
			src[x].a = luma;
		}
		src += width;
	}

	/* Finally run the 3x3 rank-order sharpening kernel over the pixels. */
	src = &src_data[width];
	dst = &dst_data[width];
	for ( y = 1; y < height - 1; y++ )
	{
		for ( x = 1; x < width - 1; x++ )
		{
			/* Find the brightest and dimmest pixels in the 3x3 window surrounding the current pixel. */
			lumamax = -1;
			lumamin = 1000;

			p = src[x - 1 - width];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x - width];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x + 1 - width];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x - 1];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x];
			luma = p.a;
			lumac = luma;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x + 1];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x + width + 1];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x + width];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			p = src[x + width + 1];
			luma = p.a;
			if ( luma > lumamax )
			{
				lumamax = luma;
				max = p;
			}
			if ( luma < lumamin )
			{
				lumamin = luma;
				min = p;
			}

			/* Determine whether the current pixel is closer to the brightest or the dimmest pixel.  Then compare the
			   current pixel to that closest pixel.  If the difference is within threshold, map the current pixel to
			   the closest pixel; otherwise pass it through. */
			p = fpPixel( 1, 1, 1, 1 );
			if ( xsharp_strength32F != 0 )
			{
				mindiff = lumac - lumamin;
				maxdiff = lumamax - lumac;
				if ( mindiff > maxdiff )
				{
					if ( maxdiff < xsharp_threshold32F )
						p = max;
				}
				else
				{
					if ( mindiff < xsharp_threshold32F )
						p = min;
				}
			}

			if ( p == fpPixel( 1, 1, 1, 1 ) )
			{
				dst[x] = src[x];
			}
			else
			{
				R = src[x].r;
				G = src[x].g;
				B = src[x].b;
				r = p.r;
				g = p.g;
				b = p.b;
				r = r * xsharp_strength32F + fstrengthInv * R;
				g = g * xsharp_strength32F + fstrengthInv * G;
				b = b * xsharp_strength32F + fstrengthInv * B;
				dst[x].r = r;
				dst[x].g = g;
				dst[x].b = b;
			}
		}
		src += width;
		dst += width;
	}

	return 0;
}
