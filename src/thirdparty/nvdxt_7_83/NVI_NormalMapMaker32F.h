/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of the nvImageLib normal map maker for fpPixel images (NVI_NormalMapMaker32F.obj; the rgba_t
 * twin is NormalMapMakerRGBA).  No NVIDIA source of this class is public: class, member and parameter types from the
 * 7.83 objects' symbols, the member layout (vptr, m_pConvolver) and the kernels from their code; member and parameter
 * names are descriptive guesses in the nvImageLib style.
 */

#ifndef __NVIMAGELIB_NORMALMAPMAKER32F_H
#define __NVIMAGELIB_NORMALMAPMAKER32F_H

#include "NV_Error.h"
#include <dds/ConvertColor.h>
#include "ulVec3.h"
#include "NVI_Convolution.h"


class NormalMapMaker32F
{
public:

	Convolver32F	*	m_pConvolver;

	NormalMapMaker32F();
	virtual ~NormalMapMaker32F();

	HRESULT	InitializeConvolver( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy,
								NVI_Image32F ** hSrcImage, bool wrap );

	HRESULT	CheckOutputPointerAndSize( NVI_Image32F ** hDest );

	void	CalcNormalMap_AlphaToDuDv( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_AddHeightAlpha( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_AlphaToU16V16( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_AlphaToR12G12B8( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_AlphaToQ8W8V8U8( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_Alpha( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_Alpha2( NVI_Image32F ** hDest, float scale_x, float scale_y );
	void	CalcNormalMap_AlphaF( NVI_Image32F ** hDest, float scale_x, float scale_y );

	void	MakeKernels_4x( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );
	void	MakeKernels_3x3( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );
	void	MakeKernels_3x3Sobel( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );
	void	MakeKernels_5x5( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );
	void	MakeKernels_7x7( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );
	void	MakeKernels_9x9( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy );

	void	MakeKernelElems( const float * pInWeightArray, int size_x, int size_y,
							ConvolutionKernelElement * pOutArray );
	void	RotateArrayCCW( float * pInArray, int size_x, int size_y, float * pOutArray );
	void	NormalizeKernels( ConvolutionKernelElement * pDuDx, int num_dudx,
							ConvolutionKernelElement * pDuDy, int num_dudy );
};


#endif
