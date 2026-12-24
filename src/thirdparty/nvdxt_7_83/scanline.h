/* scanline.h: definitions for generic scanline data type and routines */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction.  Base text: Paul Heckbert's zoom zoom/scanline.h; NVIDIA accumulates in floating point
 * (Pixel4 rows are float, rgba accumulators fpPixel), keeps the filter weights as doubles and combines scanline types
 * in a byte each (TYPECOMB).  The routines are members of class Zoom (zoom.h).
 */

#ifndef SCANLINE_HDR
#define SCANLINE_HDR

#include "pic.h"

/* scanline type is composed of #bytes per channel and #channels */

/* alternatives for number of bytes per channel */
#define PIXEL_BYTESMASK 3
#define PIXEL1 0
#define PIXEL2 1
#define PIXEL4 2

/* alternatives for number of channels per pixel */
#define PIXEL_CHANMASK 4
#define PIXEL_MONO 0
#define PIXEL_RGB  4

typedef Pixel1_rgba Scanline_rgb1;
typedef Pixel2_rgba Scanline_rgb2;
typedef fpPixel Scanline_rgb4;

typedef struct {		/* GENERIC SCANLINE */
    int type;			/* scanline type: #bytes ored with #channels */
    int len;			/* length of row array */
    int y;			/* y coordinate of this scanline (if we care) */
    union {			/* one of the following is valid dep. on type */
	Pixel1     *row1;
	Pixel2     *row2;
	float      *row4;
	Scanline_rgb1 *row1_rgb;
	Scanline_rgb2 *row2_rgb;
	Scanline_rgb4 *row4_rgb;
    } u;
} Scanline;

typedef struct {		/* SAMPLED FILTER WEIGHT TABLE */
    int i0, i1;			/* range of samples is [i0..i1-1] */
    double *weight;		/* weight[i] goes with pixel at i0+i */
} Weighttab;

#define CHANBITS 8		/* # bits per image channel */
#define CHANWHITE 255		/* pixel value of white */

#endif
