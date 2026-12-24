/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: the convolution filter kernels of the library's sharpen filters.  The kernel tables
 * (FilterNegative5x5 ...) are defined in sharpen.obj of the 7.83 library and used by sharpen.obj (8 bit) and
 * fsharpen.obj (fpPixel).  The structure tags and table names come from the 7.83 symbols; the member names are not in
 * any public file (descriptive guesses), their offsets are measured from the code (SetCustomFilter / GetFilter5x5 write
 * the kernel at +4, the divisor at +0x68 and the bias at +0x6C of an sFilter5x5; the leading pointer has a string relocation in each table).
 */

#ifndef NVFILTERS_H
#define NVFILTERS_H


struct sFilter1x1
{
	const char * Name;
	float	Filter;
	float	Div;
	float	Bias;
};

struct sFilter3x3
{
	const char * Name;
	float	Filter[3][3];
	float	Div;
	float	Bias;
};

struct sFilter5x5
{
	const char * Name;
	float	Filter[5][5];
	float	Div;
	float	Bias;
};


struct sFilter1C
{
	const char * Name;
	float Filter[4][4];
	float Div[4];
	float Bias[4];
};

extern sFilter5x5 FilterNegative5x5;
extern sFilter5x5 FilterLighter5x5;
extern sFilter5x5 FilterDarker5x5;
extern sFilter5x5 FilterContrastMore5x5;
extern sFilter5x5 FilterContrastLess5x5;
extern sFilter5x5 FilterSmoothen5x5;
extern sFilter5x5 FilterSharpen5x5;
extern sFilter5x5 FilterSharpenMedium5x5;
extern sFilter5x5 FilterSharpenStrong5x5;
extern sFilter5x5 FilterFindEdges5x5;
extern sFilter5x5 FilterContour5x5;
extern sFilter5x5 FilterEdgeDetect5x5;
extern sFilter5x5 FilterEdgeDetectSoft5x5;
extern sFilter5x5 FilterEmboss5x5;
extern sFilter5x5 FilterMeanRemoval5x5;
extern sFilter5x5 FilterCustom5x5;


#endif
