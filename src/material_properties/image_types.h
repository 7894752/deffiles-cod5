/*
===========================================================================
Image file formats and sampler flags.
===========================================================================
*/
#ifndef IMAGE_TYPES_H
#define IMAGE_TYPES_H

// .iwi pixel formats (the GfxImageFileHeader format byte)
enum {
	IMG_FORMAT_INVALID,
	IMG_FORMAT_BITMAP_RGBA,
	IMG_FORMAT_BITMAP_RGB,
	IMG_FORMAT_BITMAP_LUMINANCE_ALPHA,
	IMG_FORMAT_BITMAP_LUMINANCE,
	IMG_FORMAT_BITMAP_ALPHA,
	IMG_FORMAT_WAVELET_RGBA,
	IMG_FORMAT_WAVELET_RGB,
	IMG_FORMAT_WAVELET_LUMINANCE_ALPHA,
	IMG_FORMAT_WAVELET_LUMINANCE,
	IMG_FORMAT_WAVELET_ALPHA,
	IMG_FORMAT_DXT1,
	IMG_FORMAT_DXT3,
	IMG_FORMAT_DXT5,
	IMG_FORMAT_DXN,
	IMG_FORMAT_COUNT
};

// sampler state bits written next to an image name
#define SAMPLER_FILTER_NEAREST		0x01
#define SAMPLER_FILTER_LINEAR		0x02
#define SAMPLER_FILTER_ANISO		0x03
#define SAMPLER_MIPMAP_NEAREST		0x04
#define SAMPLER_MIPMAP_LINEAR		0x08
#define SAMPLER_CLAMP_U				0x10
#define SAMPLER_CLAMP_V				0x20


struct EnumName {
    const char *name;
    int value;
};

int StringToEnum( const char *string, const EnumName *names, int count, const char *errorFormat );

#endif
