/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of rgbe.obj: the nvColorConvert channel conversions declared in dds/ConvertColor.h (7.83
 * header) and Greg Ward's RGBE packing (rgbe.c: float2rgbe / rgbe2float) as nvColorConvert members, in the 7.83
 * object's function order.  The nvmax / Max3 helper templates are not in the public 7.83 headers (their out-of-line
 * copies are in the 7.83 object), so they are defined here.
 */

#include <iostream>
#include <math.h>

#include "NV_Common.h"
#include "PICA2PSErrorMap.h"
#include <dds/nvdxt_options.h>
#include <dds/tPixel.h>

/* standard conversion from rgbe to float pixels */
/* note: Ward uses ldexp(col+0.5,exp-(128+8)).  However we wanted pixels */
/*       in the range [0,1] to map back into the range [0,1].            */
void nvColorConvert::RGBEToFloat(fpPixel &fp, const rgba_t &rgbe)
{
    float f;
    unsigned char exponent = rgbe.a;
    unsigned char red = rgbe.r;
    unsigned char green = rgbe.g;
    unsigned char blue = rgbe.b;

    if (exponent == 0) {
	fp.r = 0;
	fp.g = 0;
	fp.b = 0;
    }
    else {   /*nonzero pixel*/
	f = ldexp(1.0 / 255.0, exponent - 128);
	fp.r = red * f;
	fp.g = green * f;
	fp.b = blue * f;
    }
}

void nvColorConvert::RGBEToFloat(float &r, float &g, float &b, const rgba_t &rgbe)
{
    float f;
    unsigned char exponent = rgbe.a;
    unsigned char red = rgbe.r;
    unsigned char green = rgbe.g;
    unsigned char blue = rgbe.b;

    if (exponent == 0) {
	r = 0;
	g = 0;
	b = 0;
    }
    else {   /*nonzero pixel*/
	f = ldexp(1.0 / 255.0, exponent - 128);
	r = red * f;
	g = green * f;
	b = blue * f;
    }
}

template < class _Type >
inline _Type nvmax(_Type a, _Type b)
{
    return a > b ? a : b;
}

template < class _Type >
inline _Type Max3(_Type a, _Type b, _Type c)
{
    return nvmax(nvmax(a, b), c);
}

/* standard conversion from float pixels to rgbe pixels */
void nvColorConvert::FloatToRGBE(rgba_t & rgbe, const fpPixel & fp)
{
    float v;
    int e;

    v = Max3(fp.r, fp.g, fp.b);

    if (v < 1e-32) {
	rgbe.r = 0;
	rgbe.g = 0;
	rgbe.b = 0;
	rgbe.a = 0;
    }
    else {
	v = frexp(v, &e) / v * 255.0f;
	e = Clamp(e, -128, 127);
	rgbe.a = e + 128;
	int r = fp.r * v + 0.5;
	int g = fp.g * v + 0.5;
	int b = fp.b * v + 0.5;
	rgbe.r = Clamp(r, 0, 255);
	rgbe.g = Clamp(g, 0, 255);
	rgbe.b = Clamp(b, 0, 255);
    }
}

void nvColorConvert::FloatToRGBE(rgba_t & rgbe, const float &r, const float & g, const float & b)
{
    float v;
    int e;

    v = Max3(r, g, b);

    if (v < 1e-32) {
	rgbe.r = 0;
	rgbe.g = 0;
	rgbe.b = 0;
	rgbe.a = 0;
    }
    else {
	v = frexp(v, &e) / v * 255.0f;
	e = Clamp(e, -128, 127);
	rgbe.a = e + 128;
	int ir = r * v + 0.5;
	int ig = g * v + 0.5;
	int ib = b * v + 0.5;
	rgbe.r = Clamp(ir, 0, 255);
	rgbe.g = Clamp(ig, 0, 255);
	rgbe.b = Clamp(ib, 0, 255);
    }
}

void nvColorConvert::FloatToRGBE(rgba_t * rgbe, const float &r, const float & g, const float & b)
{
    float v;
    int e;

    v = Max3(r, g, b);

    if (v < 1e-32) {
	rgbe->r = 0;
	rgbe->g = 0;
	rgbe->b = 0;
	rgbe->a = 0;
    }
    else {
	v = frexp(v, &e) / v * 255.0f;
	e = Clamp(e, -128, 127);
	rgbe->a = e + 128;
	int ir = r * v + 0.5;
	int ig = g * v + 0.5;
	int ib = b * v + 0.5;
	rgbe->r = Clamp(ir, 0, 255);
	rgbe->g = Clamp(ig, 0, 255);
	rgbe->b = Clamp(ib, 0, 255);
    }
}

unsigned char nvColorConvert::FloatToRGBE_DXT3Alpha(const fpPixel & fp)
{
    float v;
    int e;

    v = Max3(fp.r, fp.g, fp.b);

    if (v < 1e-32)
	return 0;

    frexp(v, &e);
    e = Clamp(e, -8, 7);
    return e + 8;
}

void nvColorConvert::FloatToRGBE(fpPixel & rgbe, const fpPixel & fp)
{
    float v;
    int e;

    v = Max3(fp.r, fp.g, fp.b);

    if (v < 1e-32) {
	rgbe.r = 0;
	rgbe.g = 0;
	rgbe.b = 0;
	rgbe.a = 0;
    }
    else {
	v = frexp(v, &e) / v;
	e = Clamp(e, -128, 127);
	rgbe.a = UnsignedToFloat(e + 128);
	rgbe.r = Clamp(fp.r * v, 0.0f, 1.0f);
	rgbe.g = Clamp(fp.g * v, 0.0f, 1.0f);
	rgbe.b = Clamp(fp.b * v, 0.0f, 1.0f);
    }
}

float nvColorConvert::FloatToRGBE_Alpha(const fpPixel & fp)
{
    float v;
    int e;

    v = Max3(fp.r, fp.g, fp.b);

    if (v < 1e-32)
	return 0;

    frexp(v, &e);
    e = Clamp(e, -128, 127);
    return UnsignedToFloat(e + 128);
}


float nvColorConvert::UnsignedToFloat(int channel)
{
    return channel * (1.0 / 255.0);
}

float nvColorConvert::UnsignedToFloat(int channel, int nBits)
{
    int maxValue = (1 << nBits) - 1;

    return (float)channel / maxValue;
}

unsigned long nvColorConvert::FloatToUnsigned(float channel)
{
    int value = channel * 255.0 + 0.5;

    if (value < 0)
	return 0;
    if (value > 255)
	return 255;
    return value;
}

float nvColorConvert::SignedToFloat(int channel)
{
    if (channel == -128)
	return -1.0f;
    return channel * (1.0 / 127.0);
}

float nvColorConvert::SignedToFloat(int channel, int nBits)
{
    int maxValue = (1 << (nBits - 1)) - 1;
    int minValue = -1 - maxValue;

    if (channel == minValue)
	return -1.0f;
    return channel * (1.0f / maxValue);
}

unsigned long nvColorConvert::FloatToUnsigned(float channel, int nBits)
{
    int maxValue = (1 << nBits) - 1;
    int value = maxValue * channel + 0.5;

    if (value > maxValue)
	return maxValue;
    if (value < 0)
	return 0;
    return value;
}

long nvColorConvert::FloatToSigned(float channel)
{
    return FloatToSigned(channel, 8);
}

long nvColorConvert::FloatToSigned(float channel, int nBits)
{
    int maxValue = (1 << (nBits - 1)) - 1;
    float value = maxValue * channel;
    int ivalue;

    if (value >= 0)
	ivalue = value + 0.5;
    else
	ivalue = value - 0.5;

    if (ivalue > maxValue)
	return maxValue;
    if (ivalue < -maxValue)
	return -maxValue;
    return ivalue;
}

// photoshop import export
float nvColorConvert::PSSignedToFloat(int pixel, int depth, int plane)
{
    float value;

    switch (depth)
    {
    case 8:
	value = pixel / 255.0;
	break;
    case 16:
	value = pixel / 32768.0;
	break;
    case 32:
	assert(0);
	break;
    }

    if (plane < 3)
	value = value * 2 - 1.0;

    return value;
}

float nvColorConvert::PSUnsignedToFloat(int pixel, int depth)
{
    float value;

    switch (depth)
    {
    case 8:
	value = pixel / 255.0;
	break;
    case 16:
	value = pixel / 32768.0;
	break;
    case 32:
	assert(0);
	break;
    }

    return value;
}

int nvColorConvert::FloatToUnsignedPS(float pixel, int depth)
{
    int value;

    switch (depth)
    {
    case 8:
	value = pixel * 255.0 + 0.5;
	if (value > 255)
	    value = 255;
	else if (value < 0)
	    value = 0;
	break;
    case 16:
	value = pixel * 32768.0 + 0.5;
	if (value > 32768)
	    value = 32768;
	else if (value < 0)
	    value = 0;
	break;
    case 32:
	assert(0);
	break;
    }

    return value;
}

int nvColorConvert::FloatToSignedPS(float pixel, int depth, int plane)
{
    int value;

    if (plane < 3)
	pixel = pixel * 0.5 + 0.5;

    switch (depth)
    {
    case 8:
	value = pixel * 255.0 + 0.5;
	if (value > 255)
	    value = 255;
	else if (value < 0)
	    value = 0;
	break;
    case 16:
	value = pixel * 32768.0 + 0.5;
	if (value > 32768)
	    value = 32768;
	else if (value < 0)
	    value = 0;
	break;
    case 32:
	assert(0);
	break;
    }

    return value;
}

