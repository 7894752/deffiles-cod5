/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of NVI_NormalMapMaker32F.obj (see NVI_NormalMapMaker32F.h): derivative kernels for height
 * maps held in the alpha channel and the normal map passes over a Convolver32F.
 */

#include "NVI_NormalMapMaker32F.h"
#include <dds/nvdxt_options.h>


NormalMapMaker32F::NormalMapMaker32F()
{
	m_pConvolver = NULL;
}


NormalMapMaker32F::~NormalMapMaker32F()
{
	SAFE_DELETE( m_pConvolver );
}


void	NormalMapMaker32F::MakeKernels_4x( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 2;

	ConvolutionKernelElement	du_elem[] = {
		{ -1, 0, -1.0f / 2.0f },
		{  1, 0,  1.0f / 2.0f } };

	ConvolutionKernelElement	dv_elem[] = {
		{  0,  1,  1.0f / 2.0f },
		{  0, -1, -1.0f / 2.0f } };

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}


void	NormalMapMaker32F::MakeKernels_3x3Sobel( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 6;

	ConvolutionKernelElement	du_elem[] = {
		{ -1,  1, -1.0f },
		{  1,  1,  1.0f },
		{ -1,  0, -2.0f },
		{  1,  0,  2.0f },
		{ -1, -1, -1.0f },
		{  1, -1,  1.0f } };

	ConvolutionKernelElement	dv_elem[] = {
		{ -1,  1,  1.0f },
		{  0,  1,  2.0f },
		{  1,  1,  1.0f },
		{ -1, -1, -1.0f },
		{  0, -1, -2.0f },
		{  1, -1, -1.0f } };

	NormalizeKernels( du_elem, numele, dv_elem, numele );

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}



void	NormalMapMaker32F::NormalizeKernels( ConvolutionKernelElement * pDuDx, int num_dudx,
											ConvolutionKernelElement * pDuDy, int num_dudy )
{
	// make the sum of the absolute weights of each kernel 1.0
	int n;
	float sum_dudy = 0.0f;
	float sum_dudx = 0.0f;

	if( num_dudx == num_dudy )
	{
		for( n = 0; n < num_dudx; n++ )
		{
			sum_dudx += fabs( pDuDx[n].weight );
			sum_dudy += fabs( pDuDy[n].weight );
		}

		for( n = 0; n < num_dudx; n++ )
		{
			pDuDx[n].weight /= sum_dudx;
			pDuDy[n].weight /= sum_dudy;
		}
	}
	else
	{
		for( n = 0; n < num_dudx; n++ )
			sum_dudx += fabs( pDuDx[n].weight );

		for( n = 0; n < num_dudx; n++ )
			pDuDx[n].weight /= sum_dudx;

		for( n = 0; n < num_dudy; n++ )
			sum_dudy += fabs( pDuDy[n].weight );

		for( n = 0; n < num_dudy; n++ )
			pDuDy[n].weight /= sum_dudy;
	}
}


void	NormalMapMaker32F::MakeKernels_3x3( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 6;

	ConvolutionKernelElement	du_elem[] = {
		{ -1,  1, -1.0f / 6.0f },
		{  1,  1,  1.0f / 6.0f },
		{ -1,  0, -1.0f / 6.0f },
		{  1,  0,  1.0f / 6.0f },
		{ -1, -1, -1.0f / 6.0f },
		{  1, -1,  1.0f / 6.0f } };

	ConvolutionKernelElement	dv_elem[] = {
		{ -1,  1,  1.0f / 6.0f },
		{  0,  1,  1.0f / 6.0f },
		{  1,  1,  1.0f / 6.0f },
		{ -1, -1, -1.0f / 6.0f },
		{  0, -1, -1.0f / 6.0f },
		{  1, -1, -1.0f / 6.0f } };

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}


void	NormalMapMaker32F::MakeKernels_5x5( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 20;

	ConvolutionKernelElement	du_elem[] = {
		{ -2,  2, -0.0625f },
		{ -1,  2, -0.1f },
		{  1,  2,  0.1f },
		{  2,  2,  0.0625f },
		{ -2,  1, -0.1f },
		{ -1,  1, -0.35714287f },
		{  1,  1,  0.35714287f },
		{  2,  1,  0.1f },
		{ -2,  0, -0.125f },
		{ -1,  0, -0.5f },
		{  1,  0,  0.5f },
		{  2,  0,  0.125f },
		{ -2, -1, -0.1f },
		{ -1, -1, -0.35714287f },
		{  1, -1,  0.35714287f },
		{  2, -1,  0.1f },
		{ -2, -2, -0.0625f },
		{ -1, -2, -0.1f },
		{  1, -2,  0.1f },
		{  2, -2,  0.0625f } };

	ConvolutionKernelElement	dv_elem[] = {
		{ -2,  2,  0.0625f },
		{ -1,  2,  0.1f },
		{  0,  2,  0.25f },
		{  1,  2,  0.1f },
		{  2,  2,  0.0625f },
		{ -2,  1,  0.1f },
		{ -1,  1,  0.35714287f },
		{  0,  1,  0.5f },
		{  1,  1,  0.35714287f },
		{  2,  1,  0.1f },
		{ -2, -1, -0.1f },
		{ -1, -1, -0.35714287f },
		{  0, -1, -0.5f },
		{  1, -1, -0.35714287f },
		{  2, -1, -0.1f },
		{ -2, -2, -0.0625f },
		{ -1, -2, -0.1f },
		{  0, -2, -0.25f },
		{  1, -2, -0.1f },
		{  2, -2, -0.0625f } };

	NormalizeKernels( du_elem, numele, dv_elem, numele );

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}


void	NormalMapMaker32F::MakeKernelElems( const float * pInWeightArray, int size_x, int size_y,
											ConvolutionKernelElement * pOutArray )
{
	// fills pOutArray with the elements of a size_x by size_y weight array, offsets relative to its center
	int i, j, n;

	for( j = 0; j < size_y; j++ )
	{
		for( i = 0; i < size_x; i++ )
		{
			n = j * size_x + i;

			pOutArray[ n ].x_offset = i - size_x / 2;
			pOutArray[ n ].y_offset = size_y / 2 - j;
			pOutArray[ n ].weight   = pInWeightArray[ n ];
		}
	}
}


void	NormalMapMaker32F::RotateArrayCCW( float * pInArray, int size_x, int size_y, float * pOutArray )
{
	// rotates the size_x by size_y array 90 degrees counter-clockwise; the arrays may be the same
	float * pSrc;
	int i, j;

	if( pInArray == pOutArray )
	{
		pSrc = new float[ size_x * size_y ];

		for( i = 0; i < size_x * size_y; i++ )
			pSrc[i] = pInArray[i];
	}
	else
	{
		pSrc = pInArray;
	}

	for( j = 0; j < size_y; j++ )
	{
		for( i = 0; i < size_x; i++ )
		{
			pOutArray[ ( size_x - i - 1 ) * size_y + j ] = pSrc[ j * size_x + i ];
		}
	}

	if( pInArray == pOutArray )
	{
		SAFE_ARRAY_DELETE( pSrc );
	}
}


void	NormalMapMaker32F::MakeKernels_7x7( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 49;

	float du_weights[] = {
		-1.0f, -2.0f, -3.0f, 0.0f, 3.0f, 2.0f, 1.0f,
		-2.0f, -3.0f, -4.0f, 0.0f, 4.0f, 3.0f, 2.0f,
		-3.0f, -4.0f, -5.0f, 0.0f, 5.0f, 4.0f, 3.0f,
		-4.0f, -5.0f, -6.0f, 0.0f, 6.0f, 5.0f, 4.0f,
		-3.0f, -4.0f, -5.0f, 0.0f, 5.0f, 4.0f, 3.0f,
		-2.0f, -3.0f, -4.0f, 0.0f, 4.0f, 3.0f, 2.0f,
		-1.0f, -2.0f, -3.0f, 0.0f, 3.0f, 2.0f, 1.0f };

	float dv_weights[ 49 ];

	ConvolutionKernelElement	du_elem[ 49 ];
	ConvolutionKernelElement	dv_elem[ 49 ];

	MakeKernelElems( du_weights, 7, 7, du_elem );

	RotateArrayCCW( du_weights, 7, 7, dv_weights );

	MakeKernelElems( dv_weights, 7, 7, dv_elem );

	NormalizeKernels( du_elem, numele, dv_elem, numele );

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}


void	NormalMapMaker32F::MakeKernels_9x9( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy )
{
	int numele = 81;

	float du_weights[] = {
		-1.0f, -2.0f, -3.0f, -4.0f, 0.0f, 4.0f, 3.0f, 2.0f, 1.0f,
		-2.0f, -3.0f, -4.0f, -5.0f, 0.0f, 5.0f, 4.0f, 3.0f, 2.0f,
		-3.0f, -4.0f, -5.0f, -6.0f, 0.0f, 6.0f, 5.0f, 4.0f, 3.0f,
		-4.0f, -5.0f, -6.0f, -7.0f, 0.0f, 7.0f, 6.0f, 5.0f, 4.0f,
		-5.0f, -6.0f, -7.0f, -8.0f, 0.0f, 8.0f, 7.0f, 6.0f, 5.0f,
		-4.0f, -5.0f, -6.0f, -7.0f, 0.0f, 7.0f, 6.0f, 5.0f, 4.0f,
		-3.0f, -4.0f, -5.0f, -6.0f, 0.0f, 6.0f, 5.0f, 4.0f, 3.0f,
		-2.0f, -3.0f, -4.0f, -5.0f, 0.0f, 5.0f, 4.0f, 3.0f, 2.0f,
		-1.0f, -2.0f, -3.0f, -4.0f, 0.0f, 4.0f, 3.0f, 2.0f, 1.0f };

	float dv_weights[ 81 ];

	ConvolutionKernelElement	du_elem[ 81 ];
	ConvolutionKernelElement	dv_elem[ 81 ];

	MakeKernelElems( du_weights, 9, 9, du_elem );

	RotateArrayCCW( du_weights, 9, 9, dv_weights );

	MakeKernelElems( dv_weights, 9, 9, dv_elem );

	NormalizeKernels( du_elem, numele, dv_elem, numele );

	if( pDuDx != NULL )
		pDuDx->SetElements( numele, du_elem );

	if( pDuDy != NULL )
		pDuDy->SetElements( numele, dv_elem );
}


HRESULT	NormalMapMaker32F::InitializeConvolver( ConvolutionKernel * pDuDx, ConvolutionKernel * pDuDy,
												NVI_Image32F ** hSrcImage, bool wrap )
{
	SAFE_DELETE( m_pConvolver );

	FAIL_IF_NULL( hSrcImage );
	FAIL_IF_NULL( *hSrcImage );

	ConvolutionKernel	kernels[2];

	kernels[0] = *pDuDx;
	kernels[1] = *pDuDy;

	m_pConvolver = new Convolver32F;

	if( m_pConvolver != NULL )
		return( m_pConvolver->Initialize( hSrcImage, kernels, 2, wrap ) );

	return( E_FAIL );
}


HRESULT	NormalMapMaker32F::CheckOutputPointerAndSize( NVI_Image32F ** hDest )
{
	if( m_pConvolver == NULL )
	{
		FDebug( "NormalMapMaker32F::CheckOutputPointerAndSize: m_pConvolver == NULL\n" );
		assert( false );
		return( E_FAIL );
	}
	FAIL_IF_NULL( hDest );
	FAIL_IF_NULL( *hDest );

	NVI_Image32F * pSrc = m_pConvolver->GetSrcImage();
	FAIL_IF_NULL( pSrc );

	int width = pSrc->GetWidth();
	int height = pSrc->GetHeight();

	if( width == (*hDest)->GetWidth() && height == (*hDest)->GetHeight() )
		return( S_OK );

	return( (*hDest)->Initialize( width, height ) );
}




void	NormalMapMaker32F::CalcNormalMap_AlphaToU16V16( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	v16u16_t * pDest = (v16u16_t *)(*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	float inv;
	v16u16_t val;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			float mag = (float)sqrt( du * du + dv * dv + 1.0f );

			nvColorConvert::FloatToU16V16( -du / mag, -dv / mag, val );

			pDest[ j * width + i ] = val;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_AlphaToR12G12B8( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	r12g12b8_t * pDest = (r12g12b8_t *)(*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	float inv;
	fpPixel pix;
	r12g12b8_t val;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			inv = 1.0f / sqrt( du * du + dv * dv + 1.0f );

			pix.r = -( du * inv );
			pix.g = -( dv * inv );
			pix.b = inv;
			pix.a = 0.0f;

			pix.normalize();

			nvColorConvert::FloatToR12G12B8( pix, val );

			pDest[ j * width + i ] = val;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_AlphaToQ8W8V8U8( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	q8w8v8u8_t * pDest = (q8w8v8u8_t *)(*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	rgba_t * pSrc = (rgba_t *)m_pConvolver->GetSrcImage()->GetImageDataPointer();
	if( pSrc == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	DWORD h;
	q8w8v8u8_t val;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			float mag = du * du + dv * dv + 1.0f;
			mag = sqrt( mag );

			h = pSrc[ j * width + i ].u >> 24;

			fpPixel pix( -du / mag, -dv / mag, 1.0f / mag, 1.0f );
			pix.normalize();

			pix.a = nvColorConvert::UnsignedToFloat( (int)h );

			nvColorConvert::FloatToQ8W8V8U8( pix, val );

			pDest[ j * width + i ] = val;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_AlphaToDuDv( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	nvMatrix<fpPixel> * pDest = (*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	double inv;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			inv = ulrsqrt( du * du + dv * dv + 1.0 );

			fpPixel & pix = (*pDest)[ j * width + i ];

			pix.r = -du * inv;
			pix.g = -dv * inv;
			pix.b = 0;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_AddHeightAlpha( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	nvMatrix<fpPixel> * pDest = (*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	float inv;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			inv = 1.0f / sqrt( du * du + dv * dv + 1.0f );

			fpPixel & pix = (*pDest)( j, i );

			Vec3 n( -( du * inv ), -( dv * inv ), inv );

			n.x += pix.r;
			n.y += pix.g;
			n.z += pix.b;

			n.normalize();

			pix.r = n.x;
			pix.g = n.y;
			pix.b = n.z;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_Alpha( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	nvMatrix<fpPixel> * pDest = (*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	double inv;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			inv = ulrsqrt( du * du + dv * dv + 1.0 );

			Vec3 n( -du * inv, -dv * inv, inv );
			n.normalize();

			fpPixel & pix = (*pDest)[ j * width + i ];

			pix.r = n.x;
			pix.g = n.y;
			pix.b = n.z;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_Alpha2( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	nvMatrix<fpPixel> * pDest = (*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	float inv;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_At( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			float mag = (float)sqrt( du * du + dv * dv + 1.0f );

			Vec3 n( -du / mag, -dv / mag, 1.0f / mag );
			n.normalize();

			fpPixel & pix = (*pDest)[ j * width + i ];

			pix.r = n.x;
			pix.g = n.y;
			pix.b = n.z;
		}
	}
}


void	NormalMapMaker32F::CalcNormalMap_AlphaF( NVI_Image32F ** hDest, float scale_x, float scale_y )
{
	HRESULT hr;

	hr = CheckOutputPointerAndSize( hDest );
	if( FAILED( hr ) )
		return;

	int width = (*hDest)->GetWidth();
	int height = (*hDest)->GetHeight();
	nvMatrix<fpPixel> * pDest = (*hDest)->GetImageDataPointer();

	if( pDest == NULL )
		return;
	if( m_pConvolver->GetSrcImage()->GetImageDataPointer() == NULL )
		return;

	int i, j;
	float results[2];
	float du, dv;
	float inv;

	for( j = 0; j < height; j++ )
	{
		for( i = 0; i < width; i++ )
		{
			m_pConvolver->Convolve_Alpha_AtF( i, j, results, 2 );

			du = results[0] * scale_x;
			dv = results[1] * scale_y;

			float mag = (float)sqrt( du * du + dv * dv + 1.0f );

			Vec3 n( -du / mag, -dv / mag, 1.0f / mag );
			n.normalize();

			fpPixel & pix = (*pDest)[ j * width + i ];

			pix.r = n.x;
			pix.g = n.y;
			pix.b = n.z;
		}
	}
}
