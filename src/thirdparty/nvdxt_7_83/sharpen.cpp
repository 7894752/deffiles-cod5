/* NVIDIA texture utilities. The kernel names, values and index tables follow the public sharpen.obj
   data records. Both converter images retain the entire initialized block in this order.
   The discarded integer filters follow the 7.83 CodeView and release objects (see WORK_PLAN.md). */
#include <dds/nvdxt_options.h>
#include <dds/ConvertColor.h>
#include "nvSharpen.h"
#include "nvFilters.h"

sFilter1x1 FilterId1x1 =
{
	"No __1x1 filter",
	1,
	1, 0,
};

sFilter1x1 FilterNegative1x1 =
{
	"__Negative",
	-1,
	1, 255,
};

sFilter1x1 FilterLighter1x1 =
{
	"Lighter",
	1,
	1, 32,
};

sFilter1x1 FilterDarker1x1 =
{
	"Darker",
	1,
	1, -32,
};

sFilter1x1 FilterContrastMore1x1 =
{
	"Contrast __More",
	2,
	1, -128,
};

sFilter1x1 FilterContrastLess1x1 =
{
	"Contrast Less",
	1,
	2, 64,
};

sFilter1x1 FilterHistStretch1x1 =
{
	"Histogram S__tretch",
	1,
	1, 0,
};

sFilter1x1 FilterCustom1x1 =
{
	"__Custom Filter",
	1,
	1, 0,
};

sFilter3x3 FilterId3x3 =
{
	"No __3x3 filter",
	{
		{ 0, 0, 0 },
		{ 0, 1, 0 },
		{ 0, 0, 0 },
	},
	1, 0,
};

sFilter3x3 FilterSmoothen3x3 =
{
	"Smoothen",
	{
		{ 1, 1, 1 },
		{ 1, 5, 1 },
		{ 1, 1, 1 },
	},
	13, 0,
};

sFilter3x3 FilterSharpen3x3 =
{
	"__Sharpen",
	{
		{ -1, -1, -1 },
		{ -1, 16, -1 },
		{ -1, -1, -1 },
	},
	8, 0,
};

sFilter3x3 FilterSharpenStrong3x3 =
{
	"Sharpen Strong",
	{
		{ -1, -1, -1 },
		{ -1, 9, -1 },
		{ -1, -1, -1 },
	},
	1, 0,
};

sFilter3x3 FilterFindEdges3x3 =
{
	"__Find Edges",
	{
		{ -1, -1, -1 },
		{ -1, 8, -1 },
		{ -1, -1, -1 },
	},
	1, 0,
};

sFilter3x3 FilterContour3x3 =
{
	"Countour",
	{
		{ -1, -1, -1 },
		{ -1, 8, -1 },
		{ -1, -1, -1 },
	},
	1, 255,
};

sFilter3x3 FilterEdgeDetect3x3 =
{
	"Edge Detect",
	{
		{ 1, 1, 1 },
		{ 1, -7, 1 },
		{ 1, 1, 1 },
	},
	1, 0,
};

sFilter3x3 FilterEdgeDetectSoft3x3 =
{
	"Edge Detect Soft",
	{
		{ 1, 1, 1 },
		{ 1, -2, 1 },
		{ 1, 1, 1 },
	},
	6, 0,
};

sFilter3x3 FilterEmboss3x3 =
{
	"Emboss",
	{
		{ 1, 1, -1 },
		{ 1, 1, -1 },
		{ 1, -1, -1 },
	},
	1, 0,
};

sFilter3x3 FilterCustom3x3 =
{
	"Custom 3x3 Filter",
	{
		{ 0, 0, 0 },
		{ 0, 1, 0 },
		{ 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterId5x5 =
{
	"No __5x5 filter",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterBlur5x5 =
{
	"Blur",
	{
		{ 1, 1, 1, 1, 1 },
		{ 1, 1, 1, 1, 1 },
		{ 1, 1, 1, 1, 1 },
		{ 1, 1, 1, 1, 1 },
		{ 1, 1, 1, 1, 1 },
	},
	25, 0,
};

sFilter5x5 FilterCustom5x5 =
{
	"Custom 5x5 filter",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterNegative5x5 =
{
	"Negative",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, -1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 255,
};

sFilter5x5 FilterLighter5x5 =
{
	"Lighter",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 32,
};

sFilter5x5 FilterDarker5x5 =
{
	"Darker",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, -32,
};

sFilter5x5 FilterContrastMore5x5 =
{
	"Contrast More",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 2, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, -128,
};

sFilter5x5 FilterContrastLess5x5 =
{
	"Contrast Less",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 1, 0, 0 },
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	2, 64,
};

sFilter5x5 FilterSmoothen5x5 =
{
	"Smoothen",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 1, 5, 1, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	13, 0,
};

sFilter5x5 FilterSharpen5x5 =
{
	"__Sharpen",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, -1, 16, -1, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	8, 0,
};

sFilter5x5 FilterSharpenMedium5x5 =
{
	"__Sharpen",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 0, -2, 0, 0 },
		{ 0, -2, 11, -2, 0 },
		{ 0, 0, -2, 0, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	3, 0,
};

sFilter5x5 FilterMeanRemoval5x5 =
{
	"__Sharpen",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, -1, 9, -1, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterSharpenStrong5x5 =
{
	"Sharpen Strong",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, -1, 9, -1, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterFindEdges5x5 =
{
	"__Find Edges",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, -1, 8, -1, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterContour5x5 =
{
	"Countour",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, -1, 8, -1, 0 },
		{ 0, -1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 255,
};

sFilter5x5 FilterEdgeDetect5x5 =
{
	"Edge Detect",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 1, -7, 1, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter5x5 FilterEdgeDetectSoft5x5 =
{
	"Edge Detect Soft",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 1, -2, 1, 0 },
		{ 0, 1, 1, 1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	6, 0,
};

sFilter5x5 FilterEmboss5x5 =
{
	"Emboss",
	{
		{ 0, 0, 0, 0, 0 },
		{ 0, 1, 1, -1, 0 },
		{ 0, 1, 1, -1, 0 },
		{ 0, 1, -1, -1, 0 },
		{ 0, 0, 0, 0, 0 },
	},
	1, 0,
};

sFilter1C FilterId1C =
{
	"No channel filter",
	{
		{ 1, 0, 0, 0 },
		{ 0, 1, 0, 0 },
		{ 0, 0, 1, 0 },
		{ 0, 0, 0, 1 },
	},
	{ 1, 1, 1, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1C FilterMonochrome =
{
	"Monochrome",
	{
		{ 77, 150, 29, 0 },
		{ 77, 150, 29, 0 },
		{ 77, 150, 29, 0 },
		{ 0, 0, 0, 1 },
	},
	{ 256, 256, 256, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1C FilterGBR2RGB =
{
	"GBR -> RGB",
	{
		{ 0, 1, 0, 0 },
		{ 0, 0, 1, 0 },
		{ 1, 0, 0, 0 },
		{ 0, 0, 0, 1 },
	},
	{ 1, 1, 1, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1C FilterBRG2RGB =
{
	"BRG -> RGB",
	{
		{ 0, 0, 1, 0 },
		{ 1, 0, 0, 0 },
		{ 0, 1, 0, 0 },
		{ 0, 0, 0, 1 },
	},
	{ 1, 1, 1, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1C FilterWhiteAlpha =
{
	"White Alpha",
	{
		{ 1, 0, 0, 256 },
		{ 0, 1, 0, 256 },
		{ 0, 0, 1, 256 },
		{ 0, 0, 0, 1 },
	},
	{ 1, 1, 1, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1C FilterCustom1C =
{
	"Custom Filter",
	{
		{ 1, 0, 0, 0 },
		{ 0, 1, 0, 0 },
		{ 0, 0, 1, 0 },
		{ 0, 0, 0, 1 },
	},
	{ 1, 1, 1, 1 },
	{ 0, 0, 0, 0 },
};

sFilter1x1 * Filters1x1[] =
{
	&FilterId1x1, &FilterNegative1x1, &FilterLighter1x1, &FilterDarker1x1,
	&FilterContrastMore1x1, &FilterContrastLess1x1, &FilterHistStretch1x1, &FilterCustom1x1,
};

sFilter3x3 * Filters3x3[] =
{
	&FilterId3x3, &FilterSmoothen3x3, &FilterSharpen3x3, &FilterSharpenStrong3x3,
	&FilterFindEdges3x3, &FilterContour3x3, &FilterEdgeDetect3x3, &FilterEdgeDetectSoft3x3,
	&FilterEmboss3x3, &FilterCustom3x3, 0,
};

sFilter5x5 * Filters5x5[] =
{
	&FilterId5x5, &FilterNegative5x5, &FilterLighter5x5, &FilterDarker5x5,
	&FilterContrastMore5x5, &FilterContrastLess5x5, &FilterSmoothen5x5, &FilterSharpen5x5,
	&FilterSharpenStrong5x5, &FilterFindEdges5x5, &FilterContour5x5, &FilterEdgeDetect5x5,
	&FilterEdgeDetectSoft5x5, &FilterEmboss5x5, &FilterBlur5x5, &FilterCustom5x5,
};

sFilter1C * Filters1C[] =
{
	&FilterId1C, &FilterMonochrome, &FilterGBR2RGB, &FilterBRG2RGB,
	&FilterWhiteAlpha, &FilterCustom1C,
};

void Filter1x1( unsigned char *Bits, int RowBytes, int PixDepth, int Width, int Height, sFilter1x1 *Filter )
{
	unsigned char *Pos = Bits;
	unsigned char *Limit = Bits + Height * RowBytes;
	float C;
	if ( !Filter || !Bits )
		return;
	if ( Filter->Div == 0 )
		Filter->Div = 1;
	if ( Filter->Filter == 1 && Filter->Div == 1 && Filter->Bias == 0 )
		return;
	while ( Pos < Limit )
	{
		C = ( *Pos * Filter->Filter ) / Filter->Div + Filter->Bias;
		*Pos++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
	}
}

void Filter1C( unsigned char *Bits, int RowBytes, int PixDepth, int Width, int Height, sFilter1C *Filter )
{
	unsigned char *Pos = Bits;
	unsigned char *Limit = Bits + Height * RowBytes;
	float R, G, B, A;
	if ( !Filter || !Bits || PixDepth < 24 )
		return;
	if ( Filter->Div[0] == 0 )
		Filter->Div[0] = 1;
	if ( Filter->Div[1] == 0 )
		Filter->Div[1] = 1;
	if ( Filter->Div[2] == 0 )
		Filter->Div[2] = 1;
	if ( Filter->Div[3] == 0 )
		Filter->Div[3] = 1;
	if ( Filter->Filter[1][0] == 0 && Filter->Filter[2][0] == 0 && Filter->Filter[3][0] == 0 &&
		 Filter->Filter[0][1] == 0 && Filter->Filter[2][1] == 0 && Filter->Filter[3][1] == 0 &&
		 Filter->Filter[0][2] == 0 && Filter->Filter[1][2] == 0 && Filter->Filter[3][2] == 0 &&
		 Filter->Filter[0][3] == 0 && Filter->Filter[1][3] == 0 && Filter->Filter[2][3] == 0 &&
		 Filter->Filter[0][0] * Filter->Div[1] == Filter->Filter[1][1] * Filter->Div[0] &&
		 Filter->Filter[1][1] * Filter->Div[2] == Filter->Filter[2][2] * Filter->Div[1] &&
		 Filter->Filter[2][2] * Filter->Div[3] == Filter->Filter[3][3] * Filter->Div[2] &&
		 Filter->Filter[3][3] * Filter->Div[0] == Filter->Filter[0][0] * Filter->Div[3] &&
		 Filter->Bias[0] == Filter->Bias[1] &&
		 Filter->Bias[1] == Filter->Bias[2] &&
		 Filter->Bias[2] == Filter->Bias[3] &&
		 Filter->Bias[3] == Filter->Bias[0] )
	{
		sFilter1x1 FilterSmpl;
		FilterSmpl.Filter = Filter->Filter[0][0];
		FilterSmpl.Div = Filter->Div[0];
		FilterSmpl.Bias = Filter->Bias[0];
		Filter1x1( Bits, RowBytes, PixDepth, Width, Height, &FilterSmpl );
		return;
	}
	if ( PixDepth == 32 )
	{
		while ( Pos < Limit )
		{
			R = ( Pos[0] * Filter->Filter[0][0] + Pos[1] * Filter->Filter[0][1] + Pos[2] * Filter->Filter[0][2] + Pos[3] * Filter->Filter[0][3] ) / Filter->Div[0] + Filter->Bias[0];
			G = ( Pos[0] * Filter->Filter[1][0] + Pos[1] * Filter->Filter[1][1] + Pos[2] * Filter->Filter[1][2] + Pos[3] * Filter->Filter[1][3] ) / Filter->Div[1] + Filter->Bias[1];
			B = ( Pos[0] * Filter->Filter[2][0] + Pos[1] * Filter->Filter[2][1] + Pos[2] * Filter->Filter[2][2] + Pos[3] * Filter->Filter[2][3] ) / Filter->Div[2] + Filter->Bias[2];
			A = ( Pos[0] * Filter->Filter[3][0] + Pos[1] * Filter->Filter[3][1] + Pos[2] * Filter->Filter[3][2] + Pos[3] * Filter->Filter[3][3] ) / Filter->Div[3] + Filter->Bias[3];
			Pos[0] = (unsigned char)( 0.0f > R ? 0.0f : R > 255.0f ? 255.0f : R );
			Pos[1] = (unsigned char)( 0.0f > G ? 0.0f : G > 255.0f ? 255.0f : G );
			Pos[2] = (unsigned char)( 0.0f > B ? 0.0f : B > 255.0f ? 255.0f : B );
			Pos[3] = (unsigned char)( 0.0f > A ? 0.0f : A > 255.0f ? 255.0f : A );
			Pos += 4;
		}
	}
	else
	{
		while ( Pos < Limit )
		{
			R = ( Pos[0] * Filter->Filter[0][0] + Pos[1] * Filter->Filter[0][1] + Pos[2] * Filter->Filter[0][2] ) / Filter->Div[0] + Filter->Bias[0];
			G = ( Pos[0] * Filter->Filter[1][0] + Pos[1] * Filter->Filter[1][1] + Pos[2] * Filter->Filter[1][2] ) / Filter->Div[1] + Filter->Bias[1];
			B = ( Pos[0] * Filter->Filter[2][0] + Pos[1] * Filter->Filter[2][1] + Pos[2] * Filter->Filter[2][2] ) / Filter->Div[2] + Filter->Bias[2];
			Pos[0] = (unsigned char)( 0.0f > R ? 0.0f : R > 255.0f ? 255.0f : R );
			Pos[1] = (unsigned char)( 0.0f > G ? 0.0f : G > 255.0f ? 255.0f : G );
			Pos[2] = (unsigned char)( 0.0f > B ? 0.0f : B > 255.0f ? 255.0f : B );
			Pos += 3;
		}
	}
}

#define FILTER_3X3_CHANNEL \
	( *Pos[0][0]++ * Filter->Filter[0][0] + *Pos[0][1]++ * Filter->Filter[0][1] + *Pos[0][2]++ * Filter->Filter[0][2] + \
	*Pos[1][0]++ * Filter->Filter[1][0] + *Pos[1][1]++ * Filter->Filter[1][1] + *Pos[1][2]++ * Filter->Filter[1][2] + \
	*Pos[2][0]++ * Filter->Filter[2][0] + *Pos[2][1]++ * Filter->Filter[2][1] + *Pos[2][2]++ * Filter->Filter[2][2] ) / Filter->Div + Filter->Bias

void Filter3x3( unsigned char *Bits, int RowBytes, int PixDepth, int Width, int Height, sFilter3x3 *Filter )
{
	static unsigned char *PrevLine = 0;
	static unsigned char *CurrentLine = 0;
	static unsigned char *NextLine = 0;
	static unsigned char *Pos[3][3];
	static int LastRowBytes = 0;
	static unsigned char *TempLine;
	static unsigned char *Dest;
	int BytesPerPixel = PixDepth / 8;
	float C;
	int x, y;
	if ( !Filter || !Bits )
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
		Filter1x1( Bits, RowBytes, PixDepth, Width, Height, &FilterSmpl );
		return;
	}

	if ( RowBytes > LastRowBytes )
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
		LastRowBytes = RowBytes;
		PrevLine = new unsigned char[RowBytes];
		memset( PrevLine, 0, RowBytes );
		CurrentLine = new unsigned char[RowBytes];
		memset( CurrentLine, 0, RowBytes );
		NextLine = new unsigned char[RowBytes];
		memset( NextLine, 0, RowBytes );
	}

	memcpy( CurrentLine, Bits, RowBytes );
	memcpy( NextLine, Bits + RowBytes, RowBytes );
	for ( y = 1; y < Height - 1; y++ )
	{
		TempLine = PrevLine;
		PrevLine = CurrentLine;
		CurrentLine = NextLine;
		NextLine = TempLine;
		memcpy( NextLine, Bits + ( y + 1 ) * RowBytes, RowBytes );
		Pos[0][0] = PrevLine;
		Pos[0][1] = PrevLine + BytesPerPixel;
		Pos[0][2] = PrevLine + 2 * BytesPerPixel;
		Pos[1][0] = CurrentLine;
		Pos[1][1] = CurrentLine + BytesPerPixel;
		Pos[1][2] = CurrentLine + 2 * BytesPerPixel;
		Pos[2][0] = NextLine;
		Pos[2][1] = NextLine + BytesPerPixel;
		Pos[2][2] = NextLine + 2 * BytesPerPixel;
		Dest = Bits + y * RowBytes + BytesPerPixel;
		for ( x = 1; x < Width - 1; x++ )
		{
			C = FILTER_3X3_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			if ( BytesPerPixel == 1 )
				continue;
			C = FILTER_3X3_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			C = FILTER_3X3_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			if ( BytesPerPixel == 3 )
				continue;
			C = FILTER_3X3_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
		}
	}
}

#undef FILTER_3X3_CHANNEL

void GetFilter5x5( sFilter5x5 *Filter, float values[25], float &div, float &bias )
{
	int p = 0;
	for ( int y = 0; y < 5; y++ )
		for ( int x = 0; x < 5; x++ )
			values[p++] = Filter->Filter[y][x];
	div = Filter->Div;
	bias = Filter->Bias;
}

#define FILTER_5X5_CHANNEL \
	( *Pos[0][0]++ * Filter->Filter[0][0] + *Pos[0][1]++ * Filter->Filter[0][1] + *Pos[0][2]++ * Filter->Filter[0][2] + *Pos[0][3]++ * Filter->Filter[0][3] + *Pos[0][4]++ * Filter->Filter[0][4] + \
	*Pos[1][0]++ * Filter->Filter[1][0] + *Pos[1][1]++ * Filter->Filter[1][1] + *Pos[1][2]++ * Filter->Filter[1][2] + *Pos[1][3]++ * Filter->Filter[1][3] + *Pos[1][4]++ * Filter->Filter[1][4] + \
	*Pos[2][0]++ * Filter->Filter[2][0] + *Pos[2][1]++ * Filter->Filter[2][1] + *Pos[2][2]++ * Filter->Filter[2][2] + *Pos[2][3]++ * Filter->Filter[2][3] + *Pos[2][4]++ * Filter->Filter[2][4] + \
	*Pos[3][0]++ * Filter->Filter[3][0] + *Pos[3][1]++ * Filter->Filter[3][1] + *Pos[3][2]++ * Filter->Filter[3][2] + *Pos[3][3]++ * Filter->Filter[3][3] + *Pos[3][4]++ * Filter->Filter[3][4] + \
	*Pos[4][0]++ * Filter->Filter[4][0] + *Pos[4][1]++ * Filter->Filter[4][1] + *Pos[4][2]++ * Filter->Filter[4][2] + *Pos[4][3]++ * Filter->Filter[4][3] + *Pos[4][4]++ * Filter->Filter[4][4] ) / Filter->Div + Filter->Bias

void Filter5x5( unsigned char *Bits, int RowBytes, int PixDepth, int Width, int Height, sFilter5x5 *Filter )
{
	static unsigned char *PPLine = 0;
	static unsigned char *PrevLine = 0;
	static unsigned char *CurrentLine = 0;
	static unsigned char *NextLine = 0;
	static unsigned char *NNLine = 0;
	static unsigned char *Pos[5][5];
	static int LastRowBytes = 0;
	static unsigned char *TempLine;
	static unsigned char *Dest;
	int BytesPerPixel = PixDepth / 8;
	float C;
	int x, y;
	if ( !Filter || !Bits )
		return;
	if ( Filter->Div == 0 )
		Filter->Div = 1;
	if ( Filter->Filter[0][0] == 0 && Filter->Filter[0][1] == 0 && Filter->Filter[0][2] == 0 && Filter->Filter[0][3] == 0 && Filter->Filter[0][4] == 0 &&
		 Filter->Filter[1][0] == 0 && Filter->Filter[1][4] == 0 &&
		 Filter->Filter[2][0] == 0 && Filter->Filter[2][4] == 0 &&
		 Filter->Filter[3][0] == 0 && Filter->Filter[3][4] == 0 &&
		 Filter->Filter[4][0] == 0 && Filter->Filter[4][1] == 0 && Filter->Filter[4][2] == 0 && Filter->Filter[4][3] == 0 && Filter->Filter[4][4] == 0 )
	{
		sFilter3x3 FilterSmpl;
		FilterSmpl.Filter[0][0] = Filter->Filter[1][1];
		FilterSmpl.Filter[0][1] = Filter->Filter[1][2];
		FilterSmpl.Filter[0][2] = Filter->Filter[1][3];
		FilterSmpl.Filter[1][0] = Filter->Filter[2][1];
		FilterSmpl.Filter[1][1] = Filter->Filter[2][2];
		FilterSmpl.Filter[1][2] = Filter->Filter[2][3];
		FilterSmpl.Filter[2][0] = Filter->Filter[3][1];
		FilterSmpl.Filter[2][1] = Filter->Filter[3][2];
		FilterSmpl.Filter[2][2] = Filter->Filter[3][3];
		FilterSmpl.Div = Filter->Div;
		FilterSmpl.Bias = Filter->Bias;
		Filter3x3( Bits, RowBytes, PixDepth, Width, Height, &FilterSmpl );
		return;
	}

	if ( RowBytes > LastRowBytes )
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
		LastRowBytes = RowBytes;
		PPLine = new unsigned char[RowBytes];
		memset( PPLine, 0, RowBytes );
		PrevLine = new unsigned char[RowBytes];
		memset( PrevLine, 0, RowBytes );
		CurrentLine = new unsigned char[RowBytes];
		memset( CurrentLine, 0, RowBytes );
		NextLine = new unsigned char[RowBytes];
		memset( NextLine, 0, RowBytes );
		NNLine = new unsigned char[RowBytes];
		memset( NNLine, 0, RowBytes );
	}

	memcpy( CurrentLine, Bits, RowBytes );
	memcpy( NNLine, Bits + RowBytes, RowBytes );
	for ( y = 2; y < Height - 2; y++ )
	{
		TempLine = PrevLine;
		PPLine = PrevLine;
		PrevLine = CurrentLine;
		CurrentLine = NextLine;
		NextLine = NNLine;
		NNLine = TempLine;
		memcpy( NNLine, Bits + ( y + 1 ) * RowBytes, RowBytes );
		Pos[0][0] = PPLine;
		Pos[0][1] = PPLine + BytesPerPixel;
		Pos[0][2] = PPLine + 2 * BytesPerPixel;
		Pos[0][3] = PPLine + 3 * BytesPerPixel;
		Pos[0][4] = PPLine + 4 * BytesPerPixel;
		Pos[1][0] = PrevLine;
		Pos[1][1] = PrevLine + BytesPerPixel;
		Pos[1][2] = PrevLine + 2 * BytesPerPixel;
		Pos[1][3] = PrevLine + 3 * BytesPerPixel;
		Pos[1][4] = PrevLine + 4 * BytesPerPixel;
		Pos[2][0] = CurrentLine;
		Pos[2][1] = CurrentLine + BytesPerPixel;
		Pos[2][2] = CurrentLine + 2 * BytesPerPixel;
		Pos[2][3] = CurrentLine + 3 * BytesPerPixel;
		Pos[2][4] = CurrentLine + 4 * BytesPerPixel;
		Pos[3][0] = NextLine;
		Pos[3][1] = NextLine + BytesPerPixel;
		Pos[3][2] = NextLine + 2 * BytesPerPixel;
		Pos[3][3] = NextLine + 3 * BytesPerPixel;
		Pos[3][4] = NextLine + 4 * BytesPerPixel;
		Pos[4][0] = NNLine;
		Pos[4][1] = NNLine + BytesPerPixel;
		Pos[4][2] = NNLine + 2 * BytesPerPixel;
		Pos[4][3] = NNLine + 3 * BytesPerPixel;
		Pos[4][4] = NNLine + 4 * BytesPerPixel;
		Dest = Bits + y * RowBytes + BytesPerPixel;
		for ( x = 2; x < Width - 2; x++ )
		{
			C = FILTER_5X5_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			if ( BytesPerPixel == 1 )
				continue;
			C = FILTER_5X5_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			C = FILTER_5X5_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
			if ( BytesPerPixel == 3 )
				continue;
			C = FILTER_5X5_CHANNEL;
			*Dest++ = (unsigned char)( 0.0f > C ? 0.0f : C > 255.0f ? 255.0f : C );
		}
	}
}

#undef FILTER_5X5_CHANNEL

void SetCustomFilter( float values[5][5], float dev, float bias )
{
	for ( int y = 0; y < 5; y++ )
	{
		for ( int x = 0; x < 5; x++ )
			FilterCustom5x5.Filter[y][x] = values[y][x];
	}
	FilterCustom5x5.Div = dev;
	FilterCustom5x5.Bias = bias;
}

void GetFilterConstants( SharpenFilterTypes filter_type, float values[25], float &div, float &bias )
{
	switch ( filter_type )
	{
	case kSharpenFilterNegative:
		GetFilter5x5( &FilterNegative5x5, values, div, bias );
		break;
	case kSharpenFilterLighter:
		GetFilter5x5( &FilterLighter5x5, values, div, bias );
		break;
	case kSharpenFilterDarker:
		GetFilter5x5( &FilterDarker5x5, values, div, bias );
		break;
	case kSharpenFilterContrastMore:
		GetFilter5x5( &FilterContrastMore5x5, values, div, bias );
		break;
	case kSharpenFilterContrastLess:
		GetFilter5x5( &FilterContrastLess5x5, values, div, bias );
		break;
	case kSharpenFilterSmoothen:
		GetFilter5x5( &FilterSmoothen5x5, values, div, bias );
		break;
	case kSharpenFilterSharpenSoft:
		GetFilter5x5( &FilterSharpen5x5, values, div, bias );
		break;
	case kSharpenFilterSharpenMedium:
		GetFilter5x5( &FilterSharpenMedium5x5, values, div, bias );
		break;
	case kSharpenFilterSharpenStrong:
		GetFilter5x5( &FilterSharpenStrong5x5, values, div, bias );
		break;
	case kSharpenFilterFindEdges:
		GetFilter5x5( &FilterFindEdges5x5, values, div, bias );
		break;
	case kSharpenFilterContour:
		GetFilter5x5( &FilterContour5x5, values, div, bias );
		break;
	case kSharpenFilterEdgeDetect:
		GetFilter5x5( &FilterEdgeDetect5x5, values, div, bias );
		break;
	case kSharpenFilterEdgeDetectSoft:
		GetFilter5x5( &FilterEdgeDetectSoft5x5, values, div, bias );
		break;
	case kSharpenFilterEmboss:
		GetFilter5x5( &FilterEmboss5x5, values, div, bias );
		break;
	case kSharpenFilterMeanRemoval:
		GetFilter5x5( &FilterMeanRemoval5x5, values, div, bias );
		break;
	}
}

void nvSharpen::FilterImage( RGBAImage & srcImage, SharpenFilterTypes filter_type )
{
	unsigned char *bits = (unsigned char *)srcImage.pixels( 0 );
	int width = srcImage.width();
	int height = srcImage.height();
	int bytes = 4;
	int pitch = srcImage.width() * 4;
	switch ( filter_type )
	{
	case kSharpenFilterNegative:
		Filter5x5( bits, pitch, bytes, width, height, &FilterNegative5x5 );
		break;
	case kSharpenFilterLighter:
		Filter5x5( bits, pitch, bytes, width, height, &FilterLighter5x5 );
		break;
	case kSharpenFilterDarker:
		Filter5x5( bits, pitch, bytes, width, height, &FilterDarker5x5 );
		break;
	case kSharpenFilterContrastMore:
		Filter5x5( bits, pitch, bytes, width, height, &FilterContrastMore5x5 );
		break;
	case kSharpenFilterContrastLess:
		Filter5x5( bits, pitch, bytes, width, height, &FilterContrastLess5x5 );
		break;
	case kSharpenFilterSmoothen:
		Filter5x5( bits, pitch, bytes, width, height, &FilterSmoothen5x5 );
		break;
	case kSharpenFilterSharpenSoft:
		Filter5x5( bits, pitch, bytes, width, height, &FilterSharpen5x5 );
		break;
	case kSharpenFilterSharpenMedium:
		Filter5x5( bits, pitch, bytes, width, height, &FilterSharpenMedium5x5 );
		break;
	case kSharpenFilterSharpenStrong:
		Filter5x5( bits, pitch, bytes, width, height, &FilterSharpenStrong5x5 );
		break;
	case kSharpenFilterFindEdges:
		Filter5x5( bits, pitch, bytes, width, height, &FilterFindEdges5x5 );
		break;
	case kSharpenFilterContour:
		Filter5x5( bits, pitch, bytes, width, height, &FilterContour5x5 );
		break;
	case kSharpenFilterEdgeDetect:
		Filter5x5( bits, pitch, bytes, width, height, &FilterEdgeDetect5x5 );
		break;
	case kSharpenFilterEdgeDetectSoft:
		Filter5x5( bits, pitch, bytes, width, height, &FilterEdgeDetectSoft5x5 );
		break;
	case kSharpenFilterEmboss:
		Filter5x5( bits, pitch, bytes, width, height, &FilterEmboss5x5 );
		break;
	case kSharpenFilterMeanRemoval:
		Filter5x5( bits, pitch, bytes, width, height, &FilterMeanRemoval5x5 );
		break;
	case kSharpenFilterUnSharp:
		{
			RGBAImage dstImage;
			dstImage.resize( srcImage.width(), srcImage.height() );

			unsharp_region( srcImage, dstImage, width, height, bytes, 0, width, 0, height );
			srcImage = dstImage;
		}
		break;
	case kSharpenFilterXSharpen:
		{
			unsigned long *dst = new unsigned long [width * height];
			xsharpen( (unsigned long *)bits, dst, pitch, width, height );
			memcpy( bits, dst, width * height * bytes );
			delete [] dst;
		}
		break;
	case kSharpenFilterCustom:
		Filter5x5( bits, pitch, bytes, width, height, &FilterCustom5x5 );
		break;
	}
}

void nvSharpen::xsharpen_init( int _xsharpen_strength, int _xsharpen_threshold )
{
	nvColorConvert cnv;
	xsharp_strength = _xsharpen_strength;
	xsharp_threshold = _xsharpen_threshold;
	xsharpen_init32F( cnv.UnsignedToFloat( xsharp_strength ), cnv.UnsignedToFloat( xsharp_threshold ) );
}

int nvSharpen::xsharpen( unsigned long *src_data, unsigned long *dst_data, int pitch, int width, int height )
{
    unsigned long *src, *dst;
    int x, y, r, g, b, R, G, B;
    int strengthInv = 255 - xsharp_strength;
    unsigned long p, min, max;
    int luma, lumac, lumamax, lumamin, mindiff, maxdiff;
    src = src_data;
    dst = dst_data;
    for ( x = 0; x < width; x++ )
        dst[x] = src[x];
    src = (unsigned long *)((unsigned char *)src_data + (height - 1) * pitch);
    dst = (unsigned long *)((unsigned char *)dst_data + (height - 1) * pitch);
    for ( x = 0; x < width; x++ )
        dst[x] = src[x];
    src = src_data;
    dst = dst_data;
    for ( y = 0; y < height; y++ ) {
        dst[0] = src[0];
        dst[width-1] = src[width-1];
        src = (unsigned long *)( (unsigned char *)src + pitch );
        dst = (unsigned long *)( (unsigned char *)dst + pitch );
    }
    src = src_data;
    for ( y = 0; y < height; y++ ) {
        for ( x = 0; x < width; x++ ) {
            r = (src[x] >> 16) & 255;
            g = (src[x] >> 8) & 255;
            b = src[x] & 255;
            luma = (55*r + 182*g + 19*b) >> 8;
            src[x] &= 0xffffff;
            src[x] |= luma << 24;
        }
        src = (unsigned long *)( (unsigned char *)src + pitch );
    }
    src = (unsigned long *)((unsigned char *)src_data + pitch);
    dst = (unsigned long *)((unsigned char *)dst_data + pitch);
    for ( y = 1; y < height - 1; y++ ) {
        for ( x = 1; x < width - 1; x++ ) {
            lumamax = -1;
            lumamin = 1000;
            p = ( (unsigned long *)( (unsigned char *)src - pitch ) )[x - 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( (unsigned long *)( (unsigned char *)src - pitch ) )[x];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( (unsigned long *)( (unsigned char *)src - pitch ) )[x + 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( src )[x - 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( src )[x];
            luma = p >> 24;
            lumac = luma;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( src )[x + 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( (unsigned long *)( (unsigned char *)src + pitch ) )[x - 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( (unsigned long *)( (unsigned char *)src + pitch ) )[x];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = ( (unsigned long *)( (unsigned char *)src + pitch ) )[x + 1];
            luma = p >> 24;
            if ( luma > lumamax ) { lumamax = luma; max = p; }
            if ( luma < lumamin ) { lumamin = luma; min = p; }
            p = 0xffffffff;
            if ( xsharp_strength ) {
                mindiff = lumac - lumamin;
                maxdiff = lumamax - lumac;
                if ( mindiff > maxdiff ) {
                    if ( maxdiff < xsharp_threshold ) p=max;
                } else if ( mindiff < xsharp_threshold ) p=min;
            }
            if ( p == 0xffffffff ) dst[x]=src[x];
            else {
                R=(src[x]>>16)&255; G=(src[x]>>8)&255; B=src[x]&255;
                r=(p>>16)&255; g=(p>>8)&255; b=p&255;
                r=(r*xsharp_strength + strengthInv*R)/255;
                g=(g*xsharp_strength + strengthInv*G)/255;
                b=(b*xsharp_strength + strengthInv*B)/255;
                dst[x]=(r<<16)|(g<<8)|b;
            }
        }
        src = (unsigned long *)( (unsigned char *)src + pitch );
        dst = (unsigned long *)( (unsigned char *)dst + pitch );
    }
    return 0;
}
