/*********************************************************************NVMH2****
Path:  C:\Dev\devrel\Nv_sdk_4\CommonSrc\nvImageLib
File:  NVI_Convolution.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:


******************************************************************************/

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction.  Base text: NVIDIA's NVI_Convolution.h of the SDK 4 nvImageLib
 * source; the 7.8x copy has one convolver per image class (ConvolverRGBA over NVI_ImageBorderedRGBA,
 * Convolver32F over NVI_ImageBordered32F; the RGBA one adds Convolve_Alpha_AtF).  Names from the 7.83 library objects'
 * symbols; layouts measured from their code.
 */

#ifndef __NVIMAGELIB_CONVOLUTION_H
#define __NVIMAGELIB_CONVOLUTION_H


#include "NV_Error.h"
#include "NVI_Image.h"
#include "NVI_Image32F.h"

#include <dds/ConvertColor.h>


struct ConvolutionKernelElement
{
	int	x_offset;		// Coordinates of sample point
	int y_offset;		//   relative to center

	float	weight;		// Weight to multiply sample point by
};


/////////////////////////////////////////////////////
//  Kernel with arbitrary sample placement -
//  Doesn't have to be square or evenly distributed

class ConvolutionKernel
{
public:
	ConvolutionKernelElement * m_pElements;
	int		m_nNumElements;

	ConvolutionKernel();
	~ConvolutionKernel();

	HRESULT 	Initialize( int num_elements );
	HRESULT		Free();

	void	SetElements( int num_elements, ConvolutionKernelElement * pElements );

			//  Find extent (rectangle) over which the kernel samples
			//  Values are the offset from the (0,0) element
	void	GetKernelExtents( int * xlow, int * xhigh, int * ylow, int * yhigh );

	ConvolutionKernel & operator = ( const ConvolutionKernel & src );
};


///////////////////////////////////////////////////////
//  A class to drive convolutions.
//  Currently only supports A8R8G8B8 inputs

class ConvolverRGBA
{
private:

	NVI_ImageRGBA		 ** m_hSrcImage;
	NVI_ImageBorderedRGBA 	m_BorderedImage;

	ConvolutionKernel * m_pKernels;
	int					m_nNumKernels;
	int					m_nReserved;		// not referenced by the 7.83 code; sizeof( Convolver ) = 0x38

public:
	ConvolverRGBA();
	~ConvolverRGBA();

	NVI_ImageRGBA * GetSrcImage() { return( *m_hSrcImage ); };

	HRESULT Initialize( NVI_ImageRGBA ** pSrcImage, const ConvolutionKernel * pKernels,
						int num_kernels, bool wrap );
	HRESULT Free();

			// Coords in source image
			// num_results must equal num_kernels set on Initialize();
	void	Convolve_Alpha_At	( int i, int j, float * results, int num_results );
	void	Convolve_Alpha_AtF	( int i, int j, float * results, int num_results );
};


class Convolver32F
{
private:

	NVI_Image32F		 ** m_hSrcImage;
	NVI_ImageBordered32F 	m_BorderedImage;

	ConvolutionKernel * m_pKernels;
	int					m_nNumKernels;
	int					m_nReserved;		// not referenced by the 7.83 code; sizeof( Convolver ) = 0x38

public:
	Convolver32F();
	~Convolver32F();

	NVI_Image32F * GetSrcImage() { return( *m_hSrcImage ); };

	HRESULT Initialize( NVI_Image32F ** pSrcImage, const ConvolutionKernel * pKernels,
						int num_kernels, bool wrap );
	HRESULT Free();

			// Coords in source image
			// num_results must equal num_kernels set on Initialize();
	void	Convolve_Alpha_At	( int i, int j, float * results, int num_results );
	void	Convolve_Alpha_AtF	( int i, int j, float * results, int num_results );
};

#endif			// __NVIMAGELIB_CONVOLUTION_H
