/*********************************************************************NVMH2****
Path:  D:\Dev\devrel\Nv_sdk_4\CommonSrc\nvImageLib
File:  NVI_Image32F.cpp

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:
General image data classes

class NVI_Image32F
class NVI_ImageBordered32F


******************************************************************************/

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of NVI_Image32F.obj: the fpPixel twin of NVI_Image.cpp (base text NVIDIA's NVI_Image.cpp of the
 * SDK 4 nvImageLib); the byte memcpy calls became fpPixelCopy over the nvMatrix<fpPixel> pixel store.
 */

#include <dds/nvdxt_options.h>
#include "NVI_Image32F.h"

#include <limits.h>			// for UINT_MAX

/////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////

NVI_Image32F::NVI_Image32F()
{
	m_pArray = NULL;
	m_nSizeX = 0;
	m_nSizeY = 0;
}


NVI_Image32F::~NVI_Image32F()
{
	Free();
}

/////////////////////////////////////////////////////////////////


HRESULT NVI_Image32F::Free()
{
	m_pArray = NULL;
	m_nSizeX = 0;
	m_nSizeY = 0;

	return( S_OK );
}

HRESULT NVI_Image32F::Initialize( int width, int height )
{
	NVI_Image32F::Free();

	m_nSizeX	= width;
	m_nSizeY	= height;

	m_pArray	= new nvMatrix<fpPixel>( width, height );

	return( S_OK );
}


UINT	NVI_Image32F::GetNumPixels()
{
	return( GetHeight() * GetWidth() );
}

UINT	NVI_Image32F::GetBytesPerPixel()
{
	return( sizeof( fpPixel ) );
}


UINT	NVI_Image32F::GetImageNumBytes()
{
	return( m_nSizeX * m_nSizeY * GetBytesPerPixel() );
}


bool	NVI_Image32F::IsDataValid()
{
	bool res;
	res =			( m_pArray != NULL	);
	res = res &&	( m_nSizeX > 0		);
	res = res &&	( m_nSizeY > 0		);

	return( res );
}

void	NVI_Image32F::FlipTopToBottom()
{
	UINT bpp = GetBytesPerPixel();

	UINT width = GetWidth();

	BYTE * swap = new BYTE[ width * bpp ];

	DWORD row;
	UINT height = GetHeight();
	fpPixel * end_row;
	fpPixel * start_row;
	nvMatrix<fpPixel> & pArray = *m_pArray;

	for( row = 0; row < GetHeight() / 2; row ++ )
	{
		end_row =   & (pArray[ bpp*width*( height - row - 1) ]);
		start_row = & (pArray[ bpp * width * row ]);

		// copy row toward end of image into temporary swap buffer
		memcpy( swap, end_row, bpp * width );

		// copy row at beginning to row at end
		memcpy( end_row, start_row, bpp * width );

		// copy old bytes from row at end (in swap) to row at beginning
		memcpy( start_row, swap, bpp * width );
	}

	SAFE_ARRAY_DELETE( swap );
}

void	NVI_Image32F::AverageRGBToAlpha()
{
	// write each pixels' avg r,g,b to alpha

	int i, j;
	fpPixel pix;
	float r,g,b;

	for ( j = 0; j < m_nSizeY; j++  )
	{
		for ( i = 0; i < m_nSizeX; i++  )
		{
			GetPixel_ARGB8( pix, i, j );

			r = pix.r;
			g = pix.g;
			b = pix.b;

			r = ( r + g + b ) / 3.0f;

			pix.a = r + 0.5;

			SetPixel_ARGB8( i, j, pix );
		}
	}
}

void	NVI_Image32F::ABGR8_To_ARGB8()
{
	// swaps RGB for all pixels

	UINT  hxw = GetNumPixels();
	UINT  i;
	fpPixel col;
	DWORD r, b;

	for( i=0; i < hxw; i++ )
	{
		GetPixel_ARGB8( col, i );

		r = col.r;
		b = col.b;
		col.b = r;
		col.r = b;

		SetPixel_ARGB8( i, col );
	}
}


/////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////


NVI_ImageBordered32F::NVI_ImageBordered32F()
: NVI_Image32F()
{
	m_hSrcImage = 0;
	m_nBorderXHigh = 0;
	m_nBorderYHigh = 0;
	m_nBorderXLow = 0;
	m_nBorderYLow = 0;
	m_bWrap = 0;

	m_pArray = NULL;

}

NVI_ImageBordered32F::~NVI_ImageBordered32F()
{
	Free();
}


HRESULT NVI_ImageBordered32F::Free()
{
	NVI_Image32F::Free();

	m_hSrcImage = 0;
	m_nBorderXHigh = 0;
	m_nBorderYHigh = 0;
	m_nBorderXLow = 0;
	m_nBorderYLow = 0;
	m_bWrap = 0;

	return( S_OK );
}


HRESULT NVI_ImageBordered32F::Initialize( NVI_Image32F ** hSrcImage, const RECT * pBorder, bool wrap )
{
	Free();

	m_hSrcImage = hSrcImage;

	m_nBorderXLow	= pBorder->left;
	m_nBorderXHigh	= pBorder->right;
	m_nBorderYLow	= pBorder->bottom;
	m_nBorderYHigh	= pBorder->top;

	// m_nBorderXLow <= 0
	m_nSizeX = (*hSrcImage)->m_nSizeX - m_nBorderXLow + m_nBorderXHigh;
	m_nSizeY = (*hSrcImage)->m_nSizeY - m_nBorderYLow + m_nBorderYHigh;

	NVI_Image32F::Initialize( m_nSizeX, m_nSizeY );

	//  Now copy the source bits & pad out the edges
	m_bWrap = wrap;

	CopyDataFromSource();

	return( S_OK );
}


void fpPixelCopy( nvMatrix<fpPixel> & dst, int dstIndex, nvMatrix<fpPixel> & src, int srcIndex, int count )
{
	for( int i = 0; i < count; i++ )
		dst[ dstIndex + i ] = src[ srcIndex + i ];
}


void	NVI_ImageBordered32F::CopyDataFromSource()
{
	int sx, sy;		// size of image array

	sx = (*m_hSrcImage)->m_nSizeX;
	sy = (*m_hSrcImage)->m_nSizeY;

	nvMatrix<fpPixel> * pSrcArray = (*m_hSrcImage)->m_pArray;

	nvMatrix<fpPixel> * pPadArray = m_pArray;

	int i,j;

	// Duplicate values into the padded region, taking wrapping into account

	if( m_nBorderXLow < sx && m_nBorderYLow < sy && m_nBorderXHigh < sx && m_nBorderYHigh < sy )
	{

	// First, copy source image within the borders

	for( j=0; j < sy; j++ )
	{
		// j is in coords of the source image
		// low bounds are negative or zero
	    fpPixelCopy( *pPadArray, (j-m_nBorderYLow) * m_nSizeX - m_nBorderXLow,
				*pSrcArray, j*sx, sx );
	}

	if( m_bWrap )
	{
		// copy rows opposite
		// copy out values in x first

		for( j = 0; j < m_nSizeY; j++ )
		{
			// j is in coords of the dest padded array

			// Copy right side image pixels into left edge border padded area
			// Use (- low bound) as the low will be <= 0
			fpPixelCopy( *pPadArray, j*m_nSizeX,
					*pPadArray, (j*m_nSizeX) + sx, -m_nBorderXLow );

			// Copy left side image pixels into right edge border padded area
			fpPixelCopy( *pPadArray, j*m_nSizeX - m_nBorderXLow + sx,
					*pPadArray, j*m_nSizeX - m_nBorderXLow, m_nBorderXHigh );
		}

		for( j = 0; j < m_nBorderYHigh; j++ )
		{
			// Copy low source image pixels into upper edge border padded area
			// krn_v_lowbound is negative or zero

			fpPixelCopy( *pPadArray, (j + sy - m_nBorderYLow ) * m_nSizeX,
					*pPadArray, (j - m_nBorderYLow)       * m_nSizeX, m_nSizeX );
		}

		for( j = 0; j < -m_nBorderYLow; j++ )
		{
			// Copy high source image pixels into lower border padded area
			// krn_v_lowbound is negative or zero
			// This completes the image tiling into the larger padded texture

			fpPixelCopy( *pPadArray,  j * m_nSizeX,
					*pPadArray, (j + sy-1) * m_nSizeX, m_nSizeX );
		}
	}
	else
	{
		// If not wrap

		// Duplicate border outward as though image texture were clamped at edges

		for( j = 0; j < m_nBorderYHigh; j++ )
		{
			// Copy highest source image pixel row into upper edge border padded area
			// krn_v_lowbound is negative or zero

			fpPixelCopy( *pPadArray, (j + sy - m_nBorderYLow ) * m_nSizeX,
					*pPadArray, (sy - 1 - m_nBorderYLow ) * m_nSizeX, m_nSizeX );
		}

		for( j = 0; j < -m_nBorderYLow; j++ )
		{
			// Copy lowest source image pixels into lower border padded area
			// krn_v_lowbound is negative or zero
			// This completes the image tiling into the larger padded texture

			fpPixelCopy( *pPadArray,  j * m_nSizeX,
					*pPadArray, (- m_nBorderYLow) * m_nSizeX, m_nSizeX );
		}

		// Now copy out border pixels to left and right

		for( j = 0; j < m_nSizeY; j++ )
		{
			// j is in coords of the dest padded array

			// Copy right side image pixel to fill the right side padded row
			for( i = sx - m_nBorderXLow; i < m_nSizeX; i++ )
			{
				fpPixelCopy( *pPadArray, j*m_nSizeX + i,
						*pPadArray, j*m_nSizeX + i - 1, 1 );
			}

			// Copy left side src image pixel into left edge padded area

			for( i = -m_nBorderXLow - 1; i >= 0; i-- )
			{
				fpPixelCopy( *pPadArray, j*m_nSizeX + i,
						*pPadArray, j*m_nSizeX + i + 1, 1 );
			}
		}
	}

	}
}
