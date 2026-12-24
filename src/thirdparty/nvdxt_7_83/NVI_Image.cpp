/*********************************************************************NVMH2****
Path:  D:\Dev\devrel\Nv_sdk_4\CommonSrc\nvImageLib
File:  NVI_Image.cpp

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:
General image data classes

class NVI_ImageRGBA
class NVI_ImageBorderedRGBA


******************************************************************************/

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of NVI_Image.obj.  Base text: NVIDIA's NVI_Image.cpp of the SDK 4 nvImageLib
 * (NVIDIA SDK 4 source), in the 7.8x rgba_t form (see NVI_Image.h).
 */

#include "NVI_Image.h"

#include <limits.h>			// for UINT_MAX

/////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////

NVI_ImageRGBA::NVI_ImageRGBA()
{
	m_pArray = NULL;
	m_nSizeX = 0;
	m_nSizeY = 0;
}


NVI_ImageRGBA::~NVI_ImageRGBA()
{
	Free();
}

/////////////////////////////////////////////////////////////////


HRESULT NVI_ImageRGBA::Free()
{
	m_pArray = NULL;
	m_nSizeX = 0;
	m_nSizeY = 0;

	return( S_OK );
}

HRESULT NVI_ImageRGBA::Initialize( int width, int height )
{
	NVI_ImageRGBA::Free();

	m_nSizeX	= width;
	m_nSizeY	= height;

	m_pArray	= new rgba_t[ width * height ];

	return( S_OK );
}


UINT	NVI_ImageRGBA::GetNumPixels()
{
	return( GetHeight() * GetWidth() );
}

UINT	NVI_ImageRGBA::GetBytesPerPixel()
{
	return( sizeof( rgba_t ) );
}


UINT	NVI_ImageRGBA::GetImageNumBytes()
{
	return( m_nSizeX * m_nSizeY * GetBytesPerPixel() );
}


bool	NVI_ImageRGBA::IsDataValid()
{
	bool res;
	res =			( m_pArray != NULL	);
	res = res &&	( m_nSizeX > 0		);
	res = res &&	( m_nSizeY > 0		);

	return( res );
}

void	NVI_ImageRGBA::FlipTopToBottom()
{
	UINT width = GetWidth();

	rgba_t * swap = new rgba_t[ width ];

	DWORD row;
	UINT height = GetHeight();
	rgba_t * end_row;
	rgba_t * start_row;
	rgba_t * pArray = m_pArray;

	for( row = 0; row < GetHeight() / 2; row ++ )
	{
		end_row =   & (pArray[ width*( height - row - 1) ]);
		start_row = & (pArray[ width * row ]);

		// copy row toward end of image into temporary swap buffer
		memcpy( swap, end_row, sizeof( rgba_t ) * width );

		// copy row at beginning to row at end
		memcpy( end_row, start_row, sizeof( rgba_t ) * width );

		// copy old bytes from row at end (in swap) to row at beginning
		memcpy( start_row, swap, sizeof( rgba_t ) * width );
	}

	SAFE_ARRAY_DELETE( swap );
}

void	NVI_ImageRGBA::AverageRGBToAlpha()
{
	// write each pixels' avg r,g,b to alpha

	int i, j;
	rgba_t pix;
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

void	NVI_ImageRGBA::ABGR8_To_ARGB8()
{
	// swaps RGB for all pixels

	UINT  hxw = GetNumPixels();
	UINT  i;
	rgba_t col;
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


NVI_ImageBorderedRGBA::NVI_ImageBorderedRGBA()
: NVI_ImageRGBA()
{
	m_hSrcImage = 0;
	m_nBorderXHigh = 0;
	m_nBorderYHigh = 0;
	m_nBorderXLow = 0;
	m_nBorderYLow = 0;
	m_bWrap = 0;

	m_pArray = NULL;

}

NVI_ImageBorderedRGBA::~NVI_ImageBorderedRGBA()
{
	Free();
}


HRESULT NVI_ImageBorderedRGBA::Free()
{
	NVI_ImageRGBA::Free();

	m_hSrcImage = 0;
	m_nBorderXHigh = 0;
	m_nBorderYHigh = 0;
	m_nBorderXLow = 0;
	m_nBorderYLow = 0;
	m_bWrap = 0;

	return( S_OK );
}


HRESULT NVI_ImageBorderedRGBA::Initialize( NVI_ImageRGBA ** hSrcImage, const RECT * pBorder, bool wrap )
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

	NVI_ImageRGBA::Initialize( m_nSizeX, m_nSizeY );

	//  Now copy the source bits & pad out the edges
	m_bWrap = wrap;

	CopyDataFromSource();

	return( S_OK );
}


void	NVI_ImageBorderedRGBA::CopyDataFromSource()
{
	int sx, sy;		// size of image array

	sx = (*m_hSrcImage)->m_nSizeX;
	sy = (*m_hSrcImage)->m_nSizeY;

	rgba_t * pSrcArray = (*m_hSrcImage)->m_pArray;

	rgba_t * pPadArray = m_pArray;

	int i,j;

	// Duplicate values into the padded region, taking wrapping into account

	if( m_nBorderXLow < sx && m_nBorderYLow < sy && m_nBorderXHigh < sx && m_nBorderYHigh < sy )
	{

	// First, copy source image within the borders

	for( j=0; j < sy; j++ )
	{
		// j is in coords of the source image
		// low bounds are negative or zero
	    memcpy( & pPadArray[ (j-m_nBorderYLow) * m_nSizeX - m_nBorderXLow ],
				& pSrcArray[ j*sx ], sizeof( rgba_t ) * sx );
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
			memcpy( & pPadArray[ j*m_nSizeX ],
					& pPadArray[ (j*m_nSizeX) + sx ], sizeof( rgba_t ) * (-m_nBorderXLow) );

			// Copy left side image pixels into right edge border padded area
			memcpy( & pPadArray[ j*m_nSizeX - m_nBorderXLow + sx ],
					& pPadArray[ j*m_nSizeX - m_nBorderXLow      ], sizeof( rgba_t ) * ( m_nBorderXHigh ) );
		}

		for( j = 0; j < m_nBorderYHigh; j++ )
		{
			// Copy low source image pixels into upper edge border padded area
			// krn_v_lowbound is negative or zero

			memcpy( &pPadArray[ (j + sy - m_nBorderYLow ) * m_nSizeX ],
					&pPadArray[ (j - m_nBorderYLow)       * m_nSizeX ], sizeof( rgba_t ) * m_nSizeX );
		}

		for( j = 0; j < -m_nBorderYLow; j++ )
		{
			// Copy high source image pixels into lower border padded area
			// krn_v_lowbound is negative or zero
			// This completes the image tiling into the larger padded texture

			memcpy( &pPadArray[  j * m_nSizeX ],
					&pPadArray[ (j + sy-1) * m_nSizeX ], sizeof( rgba_t ) * m_nSizeX );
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

			memcpy( &pPadArray[ (j + sy - m_nBorderYLow ) * m_nSizeX ],
					&pPadArray[ (sy - 1 - m_nBorderYLow ) * m_nSizeX ], sizeof( rgba_t ) * m_nSizeX );
		}

		for( j = 0; j < -m_nBorderYLow; j++ )
		{
			// Copy lowest source image pixels into lower border padded area
			// krn_v_lowbound is negative or zero
			// This completes the image tiling into the larger padded texture

			memcpy( &pPadArray[  j * m_nSizeX ],
					&pPadArray[ (- m_nBorderYLow) * m_nSizeX ], sizeof( rgba_t ) * m_nSizeX );
		}

		// Now copy out border pixels to left and right

		for( j = 0; j < m_nSizeY; j++ )
		{
			// j is in coords of the dest padded array

			// Copy right side image pixel to fill the right side padded row
			for( i = sx - m_nBorderXLow; i < m_nSizeX; i++ )
			{
				memcpy( & pPadArray[ j*m_nSizeX + i    ],
						& pPadArray[ j*m_nSizeX + i - 1], sizeof( rgba_t ) );
			}

			// Copy left side src image pixel into left edge padded area

			for( i = -m_nBorderXLow - 1; i >= 0; i-- )
			{
				memcpy( & pPadArray[ j*m_nSizeX + i    ],
						& pPadArray[ j*m_nSizeX + i + 1], sizeof( rgba_t ) );
			}
		}
	}

	}
}
