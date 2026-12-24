/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of the library's sharpening class (members defined in sharpen.obj, fsharpen.obj, unsharp.obj and
 * funsharp.obj of the 7.83 library).  Member function names and signatures from the 7.83 symbols; the data members and
 * their offsets from the init functions (unsharp_init / unsharp_init32F: +0 radius, +4 amount, +8 threshold;
 * xsharpen_init: +0x0C / +0x10 ints; xsharpen_init32F: +0x14 / +0x18 floats); data member names are guesses.
 */

#ifndef NVSHARPEN_H
#define NVSHARPEN_H

#include <dds/tPixel.h>
#include <dds/ddsTypes.h>


class nvSharpen
{
public:

	// unsharp mask (GIMP unsharp.c port)
	float	unsharp_radius;
	float	unsharp_amount;
	float	unsharp_threshold;

	// xsharpen (0 - 255)
	int		xsharp_strength;
	int		xsharp_threshold;
	float	xsharp_strength32F;
	float	xsharp_threshold32F;

	void	unsharp_init( float radius, float amount, int threshold );
	void	unsharp_init32F( float radius, float amount, float threshold );
	void	unsharp_region( RGBAImage &srcPR, RGBAImage &destPR, int width, int height, int bytes, int x1, int x2, int y1, int y2 );
	void	unsharp_region32F( nvMatrix<fpPixel> & src, nvMatrix<fpPixel> & dest, int x1, int x2, int y1, int y2 );

	int	xsharpen( unsigned long *src, unsigned long *dst, int pitch, int width, int height );
	void	xsharpen_init( int strength, int threshold );
	void	xsharpen_init32F( float strength, float threshold );
	int		xsharpen( nvMatrix<fpPixel> & src, nvMatrix<fpPixel> & dest );

	void	FilterImage( RGBAImage & image, SharpenFilterTypes type );
	void	FilterImage32F( nvMatrix<fpPixel> & image, SharpenFilterTypes type );
};


#endif
