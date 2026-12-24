/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of dxtlib.obj: the library entry points (nvDXTcompress* / nvDXTdecompress), the power of two
 * helpers and RescaleImage32F, NVIDIA's port of the main() of Paul Heckbert's zoom 1.3 (zoom_main.c) onto the CFloat
 * picture and class Zoom.  Rewritten statement by statement from the /Od twin of this object in the public 7.83 debug
 * library (nvDXTlibMTd.lib, CodeView local names and block scopes) and verified against the 7.83 release object.
 * The June driver omits the later kDXT5_NM and k3Dc formats.
 */

#include <stdio.h>
#include <math.h>
#include <iostream>

#include <dxtlib/dxtlib.h>
#include <dds/ConvertColor.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvProfile.h"
#include "nvDXTCompression.h"
#include "zfloat.h"
#include "zoom.h"
#include "filt.h"


char * profile_name = NULL;

static int ValidDimensions[] =
{
	1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144, 524288,
	1048576, 2097152, 4194304, 8388608, 16777216, 33554432, 67108864, 134217728, 268435456, 536870912, 1073741824,
	0x80000000,
};


int find_closest_power2( int n )
{
	if ( IsPower2( n ) )
		return n;

	for ( int i = 0; i < sizeof( ValidDimensions ) / sizeof( ValidDimensions[0] ); i++ )
	{
		if ( n > ValidDimensions[i] && n < ValidDimensions[i + 1] )
		{
			int n1 = n - ValidDimensions[i];
			int n2 = ValidDimensions[i + 1] - n;

			if ( n2 <= n1 )
				return ValidDimensions[i + 1];
			else
				return ValidDimensions[i];
		}
	}

	return -1;
}


int find_biggest_power2( int n )
{
	if ( IsPower2( n ) )
		return n;

	for ( int i = 0; i < sizeof( ValidDimensions ) / sizeof( ValidDimensions[0] ); i++ )
	{
		if ( n > ValidDimensions[i] && n < ValidDimensions[i + 1] )
			return ValidDimensions[i + 1];
	}

	return -1;
}


int find_smallest_power2( int n )
{
	if ( IsPower2( n ) )
		return n;

	for ( int i = 0; i < sizeof( ValidDimensions ) / sizeof( ValidDimensions[0] ); i++ )
	{
		if ( n > ValidDimensions[i] && n < ValidDimensions[i + 1] )
			return ValidDimensions[i];
	}

	return -1;
}


int NearestPower2( int w, int h, int & wp2, int & hp2 )
{
	wp2 = w;
	hp2 = h;

	if ( IsPower2( w ) && IsPower2( h ) )
	{
		wp2 = w;
		hp2 = h;
		return 0;
	}

	if ( !IsPower2( w ) )
		wp2 = find_closest_power2( w );

	if ( !IsPower2( h ) )
		hp2 = find_closest_power2( h );

	return 1;
}


int BiggestPower2( int w, int h, int & wp2, int & hp2 )
{
	wp2 = w;
	hp2 = h;

	if ( IsPower2( w ) && IsPower2( h ) )
	{
		wp2 = w;
		hp2 = h;
		return 0;
	}

	if ( !IsPower2( w ) )
		wp2 = find_biggest_power2( w );

	if ( !IsPower2( h ) )
		hp2 = find_biggest_power2( h );

	return 1;
}


int SmallestPower2( int w, int h, int & wp2, int & hp2 )
{
	wp2 = w;
	hp2 = h;

	if ( IsPower2( w ) && IsPower2( h ) )
	{
		wp2 = w;
		hp2 = h;
		return 0;
	}

	if ( !IsPower2( w ) )
		wp2 = find_smallest_power2( w );

	if ( !IsPower2( h ) )
		hp2 = find_smallest_power2( h );

	return 1;
}


int NextSmallestPower2( int w, int h, int & wp2, int & hp2 )
{
	if ( !IsPower2( w ) )
		wp2 = find_smallest_power2( w );
	else
		wp2 = find_smallest_power2( w - 1 );

	if ( !IsPower2( h ) )
		hp2 = find_smallest_power2( h );
	else
		hp2 = find_smallest_power2( h - 1 );

	return 1;
}


void RescaleImage32F( nvMatrix<fpPixel> & inputImage, nvMatrix<fpPixel> & outputImage, float gamma,
					  MipFilterTypes filter )
{
	Zoom zoom;

	zoom.SetOutSize( PIXEL4 );

	int xyflag, yxflag, mono, nocoerce, nchan, square, intscale, keepzeros;
	double xsupp = -1., ysupp = -1.;
	double xblur = -1., yblur = -1.;
	Window_box a;		/* src window */
	Window_box b;		/* dst window */
	Mapping m;
	Filt *xfilt, *yfilt, xf, yf;

	a.x0 = b.x0 = PIC_UNDEFINED;
	a.x1 = b.x1 = PIC_UNDEFINED;

	bool bUseMapping = false;

	m.sx = 0.;
	square = 0;
	intscale = 0;
	mono = 0;
	xyflag = 0;
	yxflag = 0;
	nocoerce = 0;
	keepzeros = 0;

	CFloat apic;
	CFloat bpic;

	bpic.set_nchan( 4 );

	xfilt = filt_find( filter );
	yfilt = filt_find( filter );

	apic.SetImageData( inputImage, gamma );

	if ( xyflag ) zoom.zoom_xy = 1;
	if ( yxflag ) zoom.zoom_xy = 0;
	zoom.zoom_coerce = !nocoerce;
	zoom.zoom_trimzeros = !keepzeros;

	/* how many channels are src and dst?  maybe src knows... */
	nchan = apic.get_nchan();
	if ( nchan == PIC_UNDEFINED )
	{
		nchan = mono ? 1 : 3;
		apic.set_nchan( nchan );
	}
	bpic.set_nchan( nchan );

	/*
	 * set source and dest subwindows a and b of apic and bpic
	 * note: pic_get_window doesn't set nx, ny fields of Window_box struct
	 */
	if ( a.x0 == PIC_UNDEFINED ) pic_get_window( &apic, (Window *)&a );
	if ( a.x1 == PIC_UNDEFINED ) zoom.window_box_set_max( &a );

	/* copy the filters before modifying them */
	xf = *xfilt; xfilt = &xf;
	yf = *yfilt; yfilt = &yf;
	if ( xsupp >= 0. ) xfilt->supp = xsupp;
	if ( xsupp >= 0. && ysupp < 0. ) ysupp = xsupp;
	if ( ysupp >= 0. ) yfilt->supp = ysupp;
	if ( xblur >= 0. ) xfilt->blur = xblur;
	if ( xblur >= 0. && yblur < 0. ) yblur = xblur;
	if ( yblur >= 0. ) yfilt->blur = yblur;

	b.x0 = 0;
	b.y0 = 0;
	b.nx = outputImage.width();
	b.ny = outputImage.height();
	zoom.window_box_set_max( &b );

	bpic.CreateImage( b.nx, b.ny );

	if ( !bUseMapping )
		zoom.zoom_opt( &apic, &a, &bpic, &b, xfilt, yfilt, square, intscale );
	else
		zoom.zoom_continuous( &apic, &a, &bpic, &b, &m, xfilt, yfilt );

	outputImage = bpic.Lock( gamma );
	bpic.UnLock();
	bpic.FreeImage();
}


HRESULT SetProfileName( char * name )
{
	FILE * fp;

	profile_name = name;

	fp = fopen( name, "r" );
	if ( fp == 0 )
		return -1;

	fclose( fp );
	return 0;
}


fpPixel FromRGBE( int r, int g, int b, int a )
{
	fpPixel fp;

	fp.a = 1.0f;

	if ( a == 0 )
	{
		fp.r = 0;
		fp.g = 0;
		fp.b = 0;
	}
	else
	{
		float Scale = ldexp( 1.0 / 255.0, a - 128 );

		fp.b = r * Scale;
		fp.g = g * Scale;
		fp.r = b * Scale;
	}

	return fp;
}


HRESULT nvDXTcompress32F( fpImage & srcImage, CompressionOptions * options, MIPcallback MIPMapRoutine,
                          FileWriteCallback fileWriteRoutine, RECT * rect )
{
	HRESULT hr;
	float gamma;
	if ( options->bEnableFilterGamma )
		gamma = options->filterGamma;
	else
		gamma = 0;

	if ( srcImage.width() <= 0 || srcImage.height() <= 0 )
		return DXTERR_INPUT_POINTER_ZERO;

	fpImage windowImage;
	fpImage * targetImage;
	if ( rect )
	{
		int srcWidth = srcImage.width();
		int srcHeight = srcImage.height();
		int w = rect->right - rect->left + 1;
		int h = rect->bottom - rect->top + 1;
		windowImage.resize( w, h );
		for ( int y = 0; y < h; y++ )
		{
			for ( int x = 0; x < w; x++ )
			{
				int ox = rect->left + x;
				int oy = rect->top + y;
				windowImage[y * w + x] = srcImage[oy * srcWidth + ox];
			}
		}
		targetImage = &windowImage;
	}
	else
		targetImage = &srcImage;

	int w = targetImage->width();
	int h = targetImage->height();
	if ( profile_name )
	{
		nvProfile profile;
		hr = profile.ReadParametersFromProfile( *options, profile_name );
		if ( hr != 0 )
			return hr;
	}

	fpImage rescaled_image;
	fpImage clamped_image;
	int w2, h2;
	int s = 1;
	if ( options->textureType == kTextureTypeCube )
		s = 6;

	switch ( options->rescaleImageType )
	{
	case kRescaleNearestPower2:
		if ( !IsPower2( w ) || !IsPower2( h ) )
		{
			NearestPower2( w / s, h, w2, h2 );
			w2 *= s;
			rescaled_image.resize( w2, h2 );
			RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
			w = w2;
			h = h2;
			targetImage = &rescaled_image;
		}
		break;
	case kRescaleBiggestPower2:
		if ( !IsPower2( w ) || !IsPower2( h ) )
		{
			BiggestPower2( w / s, h, w2, h2 );
			w2 *= s;
			rescaled_image.resize( w2, h2 );
			RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
			w = w2;
			h = h2;
			targetImage = &rescaled_image;
		}
		break;
	case kRescaleSmallestPower2:
		if ( !IsPower2( w ) || !IsPower2( h ) )
		{
			SmallestPower2( w / s, h, w2, h2 );
			w2 *= s;
			rescaled_image.resize( w2, h2 );
			RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
			w = w2;
			h = h2;
			targetImage = &rescaled_image;
		}
		break;
	case kRescaleNextSmallestPower2:
		NextSmallestPower2( w / s, h, w2, h2 );
		w2 *= s;
		rescaled_image.resize( w2, h2 );
		RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
		w = w2;
		h = h2;
		targetImage = &rescaled_image;
		break;
	case kRescalePreScale:
		w2 = (int)( options->scaleX );
		h2 = (int)( options->scaleY );
		w2 *= s;
		rescaled_image.resize( w2, h2 );
		RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
		w = w2;
		h = h2;
		targetImage = &rescaled_image;
		break;
	case kRescaleRelScale:
		w2 = (int)( w * options->scaleX );
		h2 = (int)( h * options->scaleY );
		w2 *= s;
		rescaled_image.resize( w2, h2 );
		RescaleImage32F( *targetImage, rescaled_image, gamma, options->rescaleImageFilter );
		w = w2;
		h = h2;
		targetImage = &rescaled_image;
		break;
	}

	if ( options->bClamp )
	{
		w2 = (int)options->clampX;
		h2 = (int)options->clampY;
		w2 *= s;
		if ( w > w2 || h > h2 )
		{
			if ( w > w2 )
				w = w2;
			if ( h > h2 )
				h = h2;
			clamped_image.resize( w, h );
			RescaleImage32F( *targetImage, clamped_image, gamma, options->rescaleImageFilter );
			targetImage = &clamped_image;
		}
	}
	else if ( options->bClampScale )
	{
		w2 = (int)options->clampScaleX;
		h2 = (int)options->clampScaleY;
		w2 *= s;
		if ( w > w2 || h > h2 )
		{
			float scale = 1.0f;
			if ( w > w2 )
				scale = (float)w2 / w;
			if ( h > h2 )
			{
				float yscale = (float)h2 / h;
				if ( yscale < scale )
					scale = yscale;
			}
			w = (int)( w * scale + 0.5 );
			h = (int)( h * scale + 0.5 );
			clamped_image.resize( w, h );
			RescaleImage32F( *targetImage, clamped_image, gamma, options->rescaleImageFilter );
			targetImage = &clamped_image;
		}
	}

	int face_width;
	switch ( options->textureFormat )
	{
	case kDXT1:
	case kDXT1a:
	case kDXT3:
	case kDXT5:
		face_width = targetImage->width();
		if ( options->textureType == kTextureTypeCube || options->textureType == kTextureTypeVolume )
		{
			if ( options->textureType == kTextureTypeCube )
				face_width /= 6;
			else if ( options->textureType == kTextureTypeVolume )
				face_width = h;
			if ( !IsPower2( face_width ) || !IsPower2( h ) )
				if ( options->rescaleImageType == kRescaleNone )
					return DXTERR_NON_POWER_2;
		}
		else if ( !IsMultiple4( face_width ) || !IsMultiple4( h ) )
		{
			if ( options->rescaleImageType == kRescaleNone )
				return DXTERR_NON_MUL4;
		}
		break;
	}

	if ( options->bSwapRGB )
	{
		for ( int i = 0; i < targetImage->height(); i++ )
		{
			for ( int j = 0; j < targetImage->width(); j++ )
			{
				fpPixel & fp = (*targetImage)( i, j );
				float b = fp.b;
				float r = fp.r;
				fp.b = r;
				fp.r = b;
			}
		}
	}

	nvDXTCompression dxt;
	dxt.Initialize( options );
	dxt.writeFile32F( *targetImage, MIPMapRoutine, fileWriteRoutine );
	return 0;
}


HRESULT nvDXTcompressVolumeBGRA( unsigned char * image_data, unsigned long image_width, unsigned long image_height,
								 unsigned long image_depth, DWORD byte_pitch, CompressionOptions * options, DWORD planes,
								 MIPcallback MIPMapRoutine, FileWriteCallback fileWriteRoutine, RECT * rect )
{
	if ( !IsPower2( image_depth ) )
		return DXTERR_NON_POWER_2;

	options->textureType = kTextureTypeVolume;

	return nvDXTcompressBGRA( image_data, image_width * image_depth, image_height, byte_pitch, options, planes,
							  MIPMapRoutine, fileWriteRoutine, rect );
}


HRESULT nvDXTcompressVolumeRGBA( unsigned char * image_data, unsigned long image_width, unsigned long image_height,
								 unsigned long image_depth, DWORD byte_pitch, CompressionOptions * options, DWORD planes,
								 MIPcallback MIPMapRoutine, FileWriteCallback fileWriteRoutine, RECT * rect )
{
	if ( !IsPower2( image_depth ) )
		return DXTERR_NON_POWER_2;

	options->textureType = kTextureTypeVolume;

	return nvDXTcompressRGBA( image_data, image_width * image_depth, image_height, byte_pitch, options, planes,
							  MIPMapRoutine, fileWriteRoutine, rect );
}


HRESULT nvDXTcompressRGBA( unsigned char * image_data, unsigned long image_width, unsigned long image_height,
						   DWORD byte_pitch, CompressionOptions * options, DWORD planes, MIPcallback MIPMapRoutine,
						   FileWriteCallback fileWriteRoutine, RECT * rect )
{
	nvColorConvert cnv;
	unsigned char * src_line;
	HRESULT hr;

	if ( options->bRGBE && planes == 3 )
		return DXTERR_INCORRECT_NUMBER_OF_PLANES;

	fpImage outImage;
	outImage.resize( image_width, image_height );

	if ( options->bRGBE )
	{
		unsigned char * src_line = image_data;
		int float_pitch;
		HRESULT hr;

		for ( int i = 0; i < image_height; i++ )
		{
			unsigned char * src = src_line;

			for ( int j = 0; j < image_width; j++ )
			{
				fpPixel & fp = outImage( i, j );
				rgba_t rgbe;

				rgbe.r = *src++;
				rgbe.g = *src++;
				rgbe.b = *src++;
				rgbe.a = *src++;

				float red, green, blue;
				nvColorConvert::RGBEToFloat( red, green, blue, rgbe );

				fp.r = red;
				fp.g = green;
				fp.b = blue;
				fp.a = 1.0f;
			}

			src_line += byte_pitch;
		}

		float_pitch = image_width;

		hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
		return hr;
	}

	src_line = image_data;

	for ( int i = 0; i < image_height; i++ )
	{
		unsigned char * src = src_line;

		for ( int j = 0; j < image_width; j++ )
		{
			fpPixel & fp = outImage( i, j );
			rgba_t c;

			c.r = *src++;
			c.g = *src++;
			c.b = *src++;
			if ( planes == 3 )
				c.a = 255;
			else
				c.a = *src++;

			nvColorConvert::RGBAToFloat( c, fp );
		}

		src_line += byte_pitch;
	}

	hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
	return hr;
}


HRESULT nvDXTcompressBGRA( unsigned char * image_data, unsigned long image_width, unsigned long image_height,
						   DWORD byte_pitch, CompressionOptions * options, DWORD planes, MIPcallback MIPMapRoutine,
						   FileWriteCallback fileWriteRoutine, RECT * rect )
{
	nvColorConvert cnv;
	unsigned char * src_line;
	HRESULT hr;

	if ( options->bRGBE && planes == 3 )
		return DXTERR_INCORRECT_NUMBER_OF_PLANES;

	fpImage outImage;
	outImage.resize( image_width, image_height );

	if ( options->bRGBE )
	{
		unsigned char * src_line = image_data;
		int float_pitch;
		HRESULT hr;

		for ( int i = 0; i < image_height; i++ )
		{
			unsigned char * src = src_line;

			for ( int j = 0; j < image_width; j++ )
			{
				fpPixel & fp = outImage( i, j );
				rgba_t rgbe;

				rgbe.b = *src++;
				rgbe.g = *src++;
				rgbe.r = *src++;
				rgbe.a = *src++;

				float red, green, blue;
				nvColorConvert::RGBEToFloat( red, green, blue, rgbe );

				fp.r = red;
				fp.g = green;
				fp.b = blue;
				fp.a = 1.0f;
			}

			src_line += byte_pitch;
		}

		float_pitch = image_width;

		hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
		return hr;
	}

	src_line = image_data;

	for ( int i = 0; i < image_height; i++ )
	{
		unsigned char * src = src_line;

		for ( int j = 0; j < image_width; j++ )
		{
			fpPixel & fp = outImage( i, j );
			rgba_t c;

			c.b = *src++;
			c.g = *src++;
			c.r = *src++;
			if ( planes == 3 )
				c.a = 255;
			else
				c.a = *src++;

			nvColorConvert::RGBAToFloat( c, fp );
		}

		src_line += byte_pitch;
	}

	hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
	return hr;
}


HRESULT nvDXTcompress( RGBAImage & image, CompressionOptions * options, MIPcallback MIPMapRoutine,
					   FileWriteCallback fileWriteRoutine, RECT * rect )
{
	nvColorConvert cnv;
	rgba_t * src;
	HRESULT hr;

	if ( options->bRGBE )
		return DXTERR_INCORRECT_NUMBER_OF_PLANES;

	fpImage outImage;
	outImage.resize( image.width(), image.height() );

	if ( options->bRGBE )
	{
		rgba_t * src = image.pixels( 0 );
		HRESULT hr;

		for ( int i = 0; i < image.height(); i++ )
		{
			for ( int j = 0; j < image.width(); j++ )
			{
				fpPixel & fp = outImage( i, j );

				float red, green, blue;
				nvColorConvert::RGBEToFloat( red, green, blue, *src );

				fp.r = red;
				fp.g = green;
				fp.b = blue;
				fp.a = 1.0f;
			}
		}

		hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
		return hr;
	}

	src = image.pixels( 0 );

	for ( int i = 0; i < image.height(); i++ )
	{
		for ( int j = 0; j < image.width(); j++ )
		{
			fpPixel & fp = outImage( i, j );

			nvColorConvert::RGBAToFloat( *src, fp );
			src++;
		}
	}

	hr = nvDXTcompress32F( outImage, options, MIPMapRoutine, fileWriteRoutine, rect );
	return hr;
}


void nvDXTdecompress( imgdes & outputImage, int readMIPMapCount, FileReadCallback fileReadRoutine, void * userData )
{
	nvDXTCompression dxt;
	HRESULT hr;

	dxt.readDXTC( outputImage, fileReadRoutine, readMIPMapCount, userData );
}


void nvDXTdecompress( fpImage & outputImage, int readMIPMapCount, FileReadCallback fileReadRoutine, void * userData )
{
	nvDXTCompression dxt;
	HRESULT hr;

	dxt.readDXTC( outputImage, fileReadRoutine, readMIPMapCount, userData );
}

