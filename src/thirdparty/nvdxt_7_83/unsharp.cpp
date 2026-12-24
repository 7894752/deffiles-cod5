/* NVIDIA texture utilities, integer unsharp mask reconstructed from the public debug and release objects. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <dds/nvdxt_options.h>
#include <dds/ConvertColor.h>
#include "nvSharpen.h"

static inline int ROUND( double x )
{
    return (int)( x + 0.5 );
}

void nvSharpen::unsharp_init( float _radius, float _amount, int _threshold )
{
	nvColorConvert cnv;
	unsharp_radius = _radius;
	unsharp_amount = _amount;
	unsharp_threshold = _threshold;
	unsharp_init32F( unsharp_radius, unsharp_amount, cnv.UnsignedToFloat( unsharp_threshold ) );
}


static void blur_line( double *ctable, double *cmatrix, int cmatrix_length, unsigned char *cur_col, unsigned char *dest_col, int y, long bytes )
{
double scale;
  double sum;
  int i=0, j=0;
  int row;
  int cmatrix_middle = cmatrix_length/2;

  double *cmatrix_p;
  unsigned char  *cur_col_p;
  unsigned char  *cur_col_p1;
  unsigned char  *dest_col_p;
  double *ctable_p;

  if (cmatrix_length > y)
    {
      for (row = 0; row < y ; row++)
	{
	  scale=0;
	  
	  for (j = 0; j < y ; j++)
	    {
	      
	      if ((j + cmatrix_length/2 - row >= 0) &&
		  (j + cmatrix_length/2 - row < cmatrix_length))
		scale += cmatrix[j + cmatrix_length/2 - row];
	    }
	  for (i = 0; i<bytes; i++)
	    {
	      sum = 0;
	      for (j = 0; j < y; j++)
		{
		  if ((j >= row - cmatrix_length/2) &&
		      (j <= row + cmatrix_length/2))
		    sum += cur_col[j*bytes + i] * cmatrix[j];
		}
	      dest_col[row*bytes + i] = (unsigned char) ROUND (sum / scale);
	    }
	}
    }
  else
    {
      
      for (row = 0; row < cmatrix_middle; row++)
	{
	  
	  scale=0;
	  for (j = cmatrix_middle - row; j<cmatrix_length; j++)
	    scale += cmatrix[j];
	  for (i = 0; i<bytes; i++)
	    {
	      sum = 0;
	      for (j = cmatrix_middle - row; j<cmatrix_length; j++)
		{
		  sum += cur_col[(row + j-cmatrix_middle)*bytes + i] * cmatrix[j];
		}
	      dest_col[row*bytes + i] = (unsigned char) ROUND (sum / scale);
	    }
	}
      
      dest_col_p = dest_col + row*bytes;
      for (; row < y-cmatrix_middle; row++)
	{
	  cur_col_p = (row - cmatrix_middle) * bytes + cur_col;
	  for (i = 0; i<bytes; i++)
	    {
	      sum = 0;
	      cmatrix_p = cmatrix;
	      cur_col_p1 = cur_col_p;
	      ctable_p = ctable;
	      for (j = cmatrix_length; j>0; j--)
		{
		  sum += *(ctable_p + *cur_col_p1);
		  cur_col_p1 += bytes;
		  ctable_p += 256;
		}
	      cur_col_p++;
	      *(dest_col_p++) = ROUND (sum);
	    }
	}

      for (; row < y; row++)
	{
	  
	  scale=0;
	  for (j = 0; j< y-row + cmatrix_middle; j++)
	    scale += cmatrix[j];
	  for (i = 0; i<bytes; i++)
	    {
	      sum = 0;
	      for (j = 0; j<y-row + cmatrix_middle; j++)
		{
		  sum += cur_col[(row + j-cmatrix_middle)*bytes + i] * cmatrix[j];
		}
	      dest_col[row*bytes + i] = (unsigned char) ROUND (sum / scale);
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
			*( lookup_table_p++ ) = *cmatrix_p * (double)j;
		}
		cmatrix_p++;
	}

	return lookup_table;
}


void pixel_rgn_get_col( RGBAImage *im, unsigned char *col, int x, int y, int height )
{
    unsigned char *ptr = (unsigned char *)&im[y * im->width() + x];
    for ( int i = 0; i < height; ++i )
    {
        unsigned char *pixel = ptr;
        for ( int j = 0; j < 4; ++j )
            *col++ = *pixel++;
        ptr += im->width() * 4;
    }
}

void pixel_rgn_get_row( RGBAImage *im, unsigned char *row, int x, int y, int width )
{
    unsigned char *ptr = (unsigned char *)&im[y * im->width() + x];
    for ( int i = 0; i < width; ++i )
    {
        unsigned char *pixel = ptr;
        for ( int j = 0; j < 4; ++j )
            *row++ = *pixel++;
        ptr += 4;
    }
}

void pixel_rgn_set_col( RGBAImage *im, unsigned char *col, int x, int y, int height )
{
    unsigned char *ptr = (unsigned char *)&im[y * im->width() + x];
    for ( int i = 0; i < height; ++i )
    {
        unsigned char *pixel = ptr;
        for ( int j = 0; j < 4; ++j )
            *pixel++ = *col++;
        ptr += im->width() * 4;
    }
}

void pixel_rgn_set_row( RGBAImage *im, unsigned char *row, int x, int y, int width )
{
    unsigned char *ptr = (unsigned char *)&im[y * im->width() + x];
    for ( int i = 0; i < width; ++i )
    {
        unsigned char *pixel = ptr;
        for ( int j = 0; j < 4; ++j )
            *pixel++ = *row++;
        ptr += 4;
    }
}

void nvSharpen::unsharp_region( RGBAImage &srcPR, RGBAImage &destPR, int width, int height, int bytes, int x1, int x2, int y1, int y2 )
{
	unsigned char * cur_col;
	unsigned char * dest_col;
	unsigned char * cur_row;
	unsigned char * dest_row;
	int x;
	int y;
	double * cmatrix = NULL;
	int cmatrix_length;
	double * ctable;

	int row, col;  /* these are counters for loops */

	/* these are used for the merging step */
	int diff;
	int value;
	int u, v;

	/* find height and width of subregion to act on */
	x = x2 - x1;
	y = y2 - y1;

	/* generate convolution matrix and make sure it's smaller than each dimension */
	cmatrix_length = gen_convolve_matrix( unsharp_radius, &cmatrix );
	/* generate lookup table */
	ctable = gen_lookup_table( cmatrix, cmatrix_length );

	/*  allocate row buffers  */
	cur_row  = new unsigned char[ x * bytes ];
	dest_row = new unsigned char[ x * bytes ];

	x = x2 - x1;
	y = y2 - y1;
	/* blank out a region of the destination memory area, I think */
	for( row = 0; row < y; row++ )
	{
		pixel_rgn_get_row( &destPR, dest_row, x1, y1 + row, ( x2 - x1 ) );
		memset( dest_row, 0, x * bytes );
		pixel_rgn_set_row( &destPR, dest_row, x1, y1 + row, ( x2 - x1 ) );
	}

	/* blur the rows */
	for( row = 0; row < y; row++ )
	{
		pixel_rgn_get_row( &srcPR, cur_row, x1, y1 + row, x );
		pixel_rgn_get_row( &destPR, dest_row, x1, y1 + row, x );
		blur_line( ctable, cmatrix, cmatrix_length, cur_row, dest_row, x, bytes );
		pixel_rgn_set_row( &destPR, dest_row, x1, y1 + row, x );
	}

	/* allocate column buffers */
	cur_col  = new unsigned char[ y * bytes ];
	dest_col = new unsigned char[ y * bytes ];

	/* blur the cols */
	for( col = 0; col < x; col++ )
	{
		pixel_rgn_get_col( &destPR, cur_col, x1 + col, y1, y );
		pixel_rgn_get_col( &destPR, dest_col, x1 + col, y1, y );
		blur_line( ctable, cmatrix, cmatrix_length, cur_col, dest_col, y, bytes );
		pixel_rgn_set_col( &destPR, dest_col, x1 + col, y1, y );
	}

	/* merge the source and destination (which currently contains
	   the blurred version) images */
	for( row = 0; row < y; row++ )
	{
		value = 0;
		/* get source row */
		pixel_rgn_get_row( &srcPR, cur_row, x1, y1 + row, x );
		/* get dest row */
		pixel_rgn_get_row( &destPR, dest_row, x1, y1 + row, x );
		/* combine the two */
		for( u = 0; u < x; u++ )
		{
			for( v = 0; v < bytes; v++ )
			{
				diff = cur_row[u * bytes + v] - dest_row[u * bytes + v];
				/* do tresholding */
				if( abs( 2 * diff ) < unsharp_threshold )
					diff = 0;

				value = (int)( cur_row[u * bytes + v] + unsharp_amount * diff );
				dest_row[u * bytes + v] = (unsigned char)value;
			}
		}
		pixel_rgn_set_row( &destPR, dest_row, x1, y1 + row, x );
	}

	/* free the memory we took */
	delete [] cur_row;
	cur_row = 0;
	delete [] dest_row;
	dest_row = 0;
	delete [] cur_col;
	cur_col = 0;
	delete [] dest_col;
	dest_col = 0;
	delete [] cmatrix;
	cmatrix = 0;
	delete [] ctable;
	ctable = 0;
}
