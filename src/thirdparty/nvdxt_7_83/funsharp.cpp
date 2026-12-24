/* $Id$
 *
 * unsharp.c 0.10 -- This is a plug-in for the GIMP 1.0
 *  http://www.stdout.org/~winston/gimp/unsharp.html
 *  (now out of date) 
 *
 * Copyright (C) 1999 Winston Chang
 *                    <winstonc@cs.wisc.edu>
 *                    <winston@stdout.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

/* Floating-point unsharp mask for NVIDIA DDS image matrices. */

#include <math.h>
#include <string.h>

#include "nvSharpen.h"

#include <dds/ConvertColor.h>


static void blur_line( double * ctable, double * cmatrix, int cmatrix_length, fpPixel * cur_col, fpPixel * dest_col,
					   int y );
static int gen_convolve_matrix( double radius, double ** cmatrix_p );
static double * gen_lookup_table( double * cmatrix, int cmatrix_length );


void nvSharpen::unsharp_init32F( float radius, float amount, float threshold )
{
	unsharp_radius = radius;
	unsharp_amount = amount;
	unsharp_threshold = threshold;
}


/* this function is written as if it is blurring a column at a time,
   even though it can operate on rows, too.  There is no difference
   in the processing of the lines, at least to the blur_line function. */
static void blur_line( double * ctable, double * cmatrix, int cmatrix_length, fpPixel * cur_col, fpPixel * dest_col,
					   int y )
{
	double scale;
	double sum;
	int i = 0, j = 0;
	int row;
	int cmatrix_middle = cmatrix_length / 2;

	double * cmatrix_p;
	fpPixel * cur_col_p;
	fpPixel * cur_col_p1;
	fpPixel * dest_col_p;
	double * ctable_p;

	/* this first block is the same as the non-optimized version --
	 * it is only used for very small pictures, so speed isn't a
	 * big concern.
	 */
	if( cmatrix_length > y )
	{
		for( row = 0; row < y; row++ )
		{
			scale = 0;
			/* find the scale factor */
			for( j = 0; j < y; j++ )
			{
				/* if the index is in bounds, add it to the scale counter */
				if( ( j + cmatrix_length / 2 - row >= 0 ) &&
					( j + cmatrix_length / 2 - row < cmatrix_length ) )
					scale += cmatrix[ j + cmatrix_length / 2 - row ];
			}
			for( i = 0; i < 4; i++ )
			{
				sum = 0;
				for( j = 0; j < y; j++ )
				{
					if( ( j >= row - cmatrix_length / 2 ) &&
						( j <= row + cmatrix_length / 2 ) )
						sum += cur_col[j].p[i] * cmatrix[j];
				}
				dest_col[row].p[i] = (float)( sum / scale );
			}
		}
	}
	else
	{
		/* for the edge condition, we only use available info and scale to one */
		for( row = 0; row < cmatrix_middle; row++ )
		{
			/* find scale factor */
			scale = 0;
			for( j = cmatrix_middle - row; j < cmatrix_length; j++ )
				scale += cmatrix[j];
			for( i = 0; i < 4; i++ )
			{
				sum = 0;
				for( j = cmatrix_middle - row; j < cmatrix_length; j++ )
				{
					sum += cur_col[ row + j - cmatrix_middle ].p[i] * cmatrix[j];
				}
				dest_col[row].p[i] = (float)( sum / scale );
			}
		}
		/* go through each pixel in each col */
		dest_col_p = dest_col + row;
		for( ; row < y - cmatrix_middle; row++ )
		{
			cur_col_p = ( row - cmatrix_middle ) + cur_col;
			for( i = 0; i < 4; i++ )
			{
				sum = 0;
				cmatrix_p = cmatrix;
				cur_col_p1 = cur_col_p;
				ctable_p = ctable;
				for( j = cmatrix_length; j > 0; j-- )
				{
					float channel = cur_col_p1->p[i];
					sum += *( ctable_p + nvColorConvert::FloatToUnsigned( channel ) );
					cur_col_p1++;
					ctable_p += 256;
				}
				cur_col_p++;
				dest_col_p->p[i] = sum;
			}
			dest_col_p++;
		}

		/* for the edge condition , we only use available info, and scale to one */
		for( ; row < y; row++ )
		{
			/* find scale factor */
			scale = 0;
			for( j = 0; j < y - row + cmatrix_middle; j++ )
				scale += cmatrix[j];
			for( i = 0; i < 4; i++ )
			{
				sum = 0;
				for( j = 0; j < y - row + cmatrix_middle; j++ )
				{
					sum += cur_col[ row + j - cmatrix_middle ].p[i] * cmatrix[j];
				}
				dest_col[row].p[i] = (float)( sum / scale );
			}
		}
	}
}

/* generates a 1-D convolution matrix to be used for each pass of
 * a two-pass gaussian blur.  Returns the length of the matrix.
 */
static int gen_convolve_matrix( double radius, double ** cmatrix_p )
{
	int matrix_length;
	int matrix_midpoint;
	double * cmatrix;
	int i, j;
	double std_dev;
	double sum;

	/* we want to generate a matrix that goes out a certain radius
	 * from the center, so we have to go out ceil(rad-0.5) pixels,
	 * inlcuding the center pixel.  Of course, that's only in one direction,
	 * so we have to go the same amount in the other direction, but not count
	 * the center pixel again.  So we double the previous result and subtract
	 * one.
	 * The radius parameter that is passed to this function is used as
	 * the standard deviation, and the radius of effect is the
	 * standard deviation * 2.  It's a little confusing.
	 */
	radius = fabs( radius ) + 1.0;

	std_dev = radius;
	radius = std_dev * 2;

	/* go out 'radius' in each direction */
	matrix_length = 2 * ceil( radius - 0.5 ) + 1;
	if( matrix_length <= 0 ) matrix_length = 1;
	matrix_midpoint = matrix_length / 2 + 1;
	*cmatrix_p = new double[ matrix_length ];
	cmatrix = *cmatrix_p;

	/*  Now we fill the matrix by doing a numeric integration approximation
	 * from -2*std_dev to 2*std_dev, sampling 50 points per pixel.
	 * We do the bottom half, mirror it to the top half, then compute the
	 * center point.  Otherwise asymmetric quantization errors will occur.
	 *  The formula to integrate is e^-(x^2/2s^2).
	 */

	/* first we do the top (right) half of matrix */
	for( i = matrix_length / 2 + 1; i < matrix_length; i++ )
	{
		double base_x = i - floor( (float)( matrix_length / 2 ) ) - 0.5;
		sum = 0;
		for( j = 1; j <= 50; j++ )
		{
			if( base_x + 0.02 * j <= radius )
				sum += exp( -( base_x + 0.02 * j ) * ( base_x + 0.02 * j ) /
							( 2 * std_dev * std_dev ) );
		}
		cmatrix[i] = sum / 50;
	}

	/* mirror the thing to the bottom half */
	for( i = 0; i <= matrix_length / 2; i++ )
	{
		cmatrix[i] = cmatrix[ matrix_length - 1 - i ];
	}

	/* find center val -- calculate an odd number of quanta to make it symmetric,
	 * even if the center point is weighted slightly higher than others. */
	sum = 0;
	for( j = 0; j <= 50; j++ )
	{
		sum += exp( -( 0.5 + 0.02 * j ) * ( 0.5 + 0.02 * j ) /
					( 2 * std_dev * std_dev ) );
	}
	cmatrix[ matrix_length / 2 ] = sum / 51;

	/* normalize the distribution by scaling the total sum to one */
	sum = 0;
	for( i = 0; i < matrix_length; i++ ) sum += cmatrix[i];
	for( i = 0; i < matrix_length; i++ ) cmatrix[i] = cmatrix[i] / sum;

	return matrix_length;
}


/* ----------------------- gen_lookup_table ----------------------- */
/* generates a lookup table for every possible product of 0-255 and
   each value in the convolution matrix.  The returned array is
   indexed first by matrix position, then by input multiplicand (?)
   value.
*/
static double * gen_lookup_table( double * cmatrix, int cmatrix_length )
{
	int i, j;
	double * lookup_table   = new double[ cmatrix_length * 256 ];
	double * lookup_table_p = lookup_table;
	double * cmatrix_p      = cmatrix;

	for( i = 0; i < cmatrix_length; i++ )
	{
		for( j = 0; j < 256; j++ )
		{
			*( lookup_table_p++ ) = *cmatrix_p * (double)j / 255.0;
		}
		cmatrix_p++;
	}

	return lookup_table;
}


void pixel_rgn_get_col( nvMatrix<fpPixel> & image, fpPixel * buf, int x, int y, int height )
{
	for( int i = 0; i < height; i++ )
		*buf++ = image( y + i, x );
}


void pixel_rgn_get_row( nvMatrix<fpPixel> & image, fpPixel * buf, int x, int y, int width )
{
	for( int i = 0; i < width; i++ )
		*buf++ = image( y, x + i );
}


void pixel_rgn_set_col( nvMatrix<fpPixel> & image, fpPixel * buf, int x, int y, int height )
{
	for( int i = 0; i < height; i++ )
		image( y + i, x ) = *buf++;
}


void pixel_rgn_set_row( nvMatrix<fpPixel> & image, fpPixel * buf, int x, int y, int width )
{
	for( int i = 0; i < width; i++ )
		image( y, x + i ) = *buf++;
}


/* perform an unsharp mask on the region, given a source region, dest.
   region, and corner coordinates of a subregion to act upon.  Everything
   outside the subregion is unaffected.
  */
void nvSharpen::unsharp_region32F( nvMatrix<fpPixel> & srcPR, nvMatrix<fpPixel> & destPR, int x1, int x2, int y1, int y2 )
{
	fpPixel * cur_col;
	fpPixel * dest_col;
	fpPixel * cur_row;
	fpPixel * dest_row;
	int x;
	int y;
	double * cmatrix = NULL;
	int cmatrix_length;
	double * ctable;

	int row, col;  /* these are counters for loops */

	/* these are used for the merging step */
	float diff;
	int u, v;

	/* find height and width of subregion to act on */
	x = x2 - x1;
	y = y2 - y1;

	/* generate convolution matrix and make sure it's smaller than each dimension */
	cmatrix_length = gen_convolve_matrix( unsharp_radius, &cmatrix );
	/* generate lookup table */
	ctable = gen_lookup_table( cmatrix, cmatrix_length );

	/*  allocate row buffers  */
	cur_row  = new fpPixel[ x ];
	dest_row = new fpPixel[ x ];

	/* blank out a region of the destination memory area, I think */
	for( row = 0; row < y; row++ )
	{
		pixel_rgn_get_row( destPR, dest_row, x1, y1 + row, ( x2 - x1 ) );
		memset( dest_row, 0, x * sizeof( fpPixel ) );
		pixel_rgn_set_row( destPR, dest_row, x1, y1 + row, ( x2 - x1 ) );
	}

	/* blur the rows */
	for( row = 0; row < y; row++ )
	{
		pixel_rgn_get_row( srcPR, cur_row, x1, y1 + row, x );
		pixel_rgn_get_row( destPR, dest_row, x1, y1 + row, x );
		blur_line( ctable, cmatrix, cmatrix_length, cur_row, dest_row, x );
		pixel_rgn_set_row( destPR, dest_row, x1, y1 + row, x );
	}

	/* allocate column buffers */
	cur_col  = new fpPixel[ y ];
	dest_col = new fpPixel[ y ];

	/* blur the cols */
	for( col = 0; col < x; col++ )
	{
		pixel_rgn_get_col( destPR, cur_col, x1 + col, y1, y );
		pixel_rgn_get_col( destPR, dest_col, x1 + col, y1, y );
		blur_line( ctable, cmatrix, cmatrix_length, cur_col, dest_col, y );
		pixel_rgn_set_col( destPR, dest_col, x1 + col, y1, y );
	}

	/* merge the source and destination (which currently contains
	   the blurred version) images */
	for( row = 0; row < y; row++ )
	{
		/* get source row */
		pixel_rgn_get_row( srcPR, cur_row, x1, y1 + row, x );
		/* get dest row */
		pixel_rgn_get_row( destPR, dest_row, x1, y1 + row, x );
		/* combine the two */
		for( u = 0; u < x; u++ )
		{
			for( v = 0; v < 4; v++ )
			{
				diff = cur_row[u].p[v] - dest_row[u].p[v];
				/* do tresholding */
				if( fabs( 2.0 * diff ) < unsharp_threshold )
					diff = 0;

				dest_row[u].p[v] = cur_row[u].p[v] + unsharp_amount * diff;
			}
		}
		pixel_rgn_set_row( destPR, dest_row, x1, y1 + row, x );
	}

	/* free the memory we took */
	delete [] cur_row;
	delete [] dest_row;
	delete [] cur_col;
	delete [] dest_col;
	delete [] cmatrix;
	delete [] ctable;
}
