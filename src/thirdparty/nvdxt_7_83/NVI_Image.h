/*********************************************************************NVMH2****
Path:  C:\Dev\devrel\Nv_sdk_4\CommonSrc\nvImageLib
File:  NVI_Image.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:


******************************************************************************/

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction.  Base text: NVIDIA's NVI_Image.h of the SDK 4 nvImageLib
 * source.  The nvDXT 7.8x copy keeps one pixel type per class: NVI_ImageRGBA holds rgba_t pixels
 * (NVI_Image32F.h the fpPixel twin), drops the pixel format member and the second Initialize overload (vtable =
 * Initialize( width, height ), Free), and its Free no longer deletes the pixel array.  Class, member and parameter names
 * from the 7.83 library objects' symbols; layouts measured from their code.
 */

#ifndef  __NVIMAGELIB_NVI_IMAGE_H
#define  __NVIMAGELIB_NVI_IMAGE_H

#include <windows.h>
#include <assert.h>

#include <dds/tPixel.h>

#include "NV_Common.h"


class NVI_ImageRGBA
{
public:

	rgba_t			*	m_pArray;

	// Ints so that underflow does not wrap!
	int					m_nSizeX;
	int					m_nSizeY;

public:

	NVI_ImageRGBA();
	~NVI_ImageRGBA();

	//////////////////////////////////////

	virtual HRESULT Initialize( int width, int height );

	virtual HRESULT Free();

	UINT	GetBytesPerPixel();
	UINT	GetImageNumBytes();

	UINT	GetWidth()  { return( m_nSizeX ); };
	UINT	GetHeight() { return( m_nSizeY ); };
	UINT	GetNumPixels();

	rgba_t	* GetImageDataPointer() { return( m_pArray ); };

	bool	IsDataValid();

	//////////////////////////////////////

	void	FlipTopToBottom();

	void	AverageRGBToAlpha();		// write each pixels' avg r,g,b to alpha

	void	ABGR8_To_ARGB8();

	//////////////////////////////////////

private:

	void GetPixel_ARGB8( rgba_t & outPix, UINT i, UINT j );
	void SetPixel_ARGB8( UINT i, UINT j, const rgba_t & pix );

	void GetPixel_ARGB8( rgba_t & outPix, UINT index );
	void SetPixel_ARGB8( UINT index, const rgba_t & pix );

	friend class NVI_GraphicsFile;
	friend class NVI_ImageBorderedRGBA;
};


/////////////////////////////////////////////////////////////////
//  Inline functions
//  Should not do any new or delete here


inline
void NVI_ImageRGBA::GetPixel_ARGB8( rgba_t & outPix, UINT i, UINT j )
{
	outPix = m_pArray[ i * m_nSizeX + j ];
}


inline
void NVI_ImageRGBA::SetPixel_ARGB8( UINT i, UINT j, const rgba_t & pix )
{
	m_pArray[ i * m_nSizeX + j ] = pix;
}

///////////////

inline
void NVI_ImageRGBA::GetPixel_ARGB8( rgba_t & outPix, UINT index )
{
	outPix = m_pArray[ index ];
}


inline
void NVI_ImageRGBA::SetPixel_ARGB8( UINT index, const rgba_t & pix )
{
	m_pArray[ index ] = pix;
}

/////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////

class NVI_ImageBorderedRGBA : public NVI_ImageRGBA
{
private:
	int		m_nBorderXLow;		// ** Negative or zero **
								// This is the offset from source images' 0,0
								//   that marks the left border.
								//	 Border width on the left = -m_nBorderXLow;
								//   x = 0 that pixels can be addressed
	int		m_nBorderXHigh;		// Size of border to 'right' of image.  >= 0
	int		m_nBorderYLow;		// Same thing for Y borders
	int		m_nBorderYHigh;

	NVI_ImageRGBA	**	m_hSrcImage;	// Image from which this was created

	bool	m_bWrap;				// Wrap or clamp the border pixels

	void	CopyDataFromSource();

public:
	NVI_ImageBorderedRGBA();
	~NVI_ImageBorderedRGBA();

	HRESULT		Initialize( NVI_ImageRGBA ** hSrcImage, const RECT * border, bool wrap );
	HRESULT		Free();

	// i,j relative to src image, so i,j = 0 fetches from
	//   (i-m_nBorderXLow, j-m_nBorderYLow ) in the m_pArray
	void		GetPixel( rgba_t * pDest, int i, int j );

};


/////////////////////////////////////////////////////////////////
//  Inline functions
//  Should not do any new or delete here


// i,j relative to src image, so i,j = 0 fetches from
//   (i-m_nBorderXLow, j-m_nBorderYLow ) in the m_pArray

inline  void	NVI_ImageBorderedRGBA::GetPixel( rgba_t * outColor, int i, int j )
{
	*outColor = m_pArray[ (j - m_nBorderYLow) * m_nSizeX + (i - m_nBorderXLow ) ];
}

/////////////////////////////////////////////////////////////////


#endif			// __NVIMAGELIB_NVI_IMAGE_H
