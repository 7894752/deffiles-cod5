/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of palette.obj (nvDXTCompression palette conversion: ConvertToIndexedMIP / MIP32F /
 * ConvertToIndexedWithAlpha).  No public source: the statement structure and the local names come from the /Od twin of
 * this object in the public 7.83 debug library; the June build differs from 7.83 like wu.obj: the palette size is a
 * parameter (the June options have no paletteSize) and the object sees <new> (operator new[] / delete[] in the inline
 * nvImage helpers).
 */

#include <iostream>
#include <string.h>

#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "nvVQ.h"
#include "wu.h"

#include <dds/ConvertColor.h>
#include <dds/nvdxt_options.h>


unsigned char *nvDXTCompression::ConvertToIndexedWithAlpha(RGBAImage &image, nvCodeData &cmp_data, bool bDither,
                                                           int paletteSize)
{
    int width = image.width();
    int height = image.height();

    if (bDither)
        DiffuseError4(image, 8, 4, 4, 4);

    nvCodeData cb_data;
    nvVQData vq_data;
    nvCodeData cb8_data;

    vq_data.codes.clear();
    cb_data.codes.clear();
    cb8_data.codes.clear();
    cmp_data.codes.clear();

    int planes = 4;
    unsigned char *raw_data = (unsigned char *)image.pixels();

    vqinit(raw_data, &cb_data, height, width, planes, 4, 4, 4096);
    vq(&cb_data, raw_data, &vq_data, width, height);
    vqinit(raw_data, &cmp_data, height, width, planes, 1, 1, paletteSize);
    vqcmap(&cmp_data, &cb_data, &cb8_data);

    unsigned char *raw8_data = new unsigned char[width * height];
    vqexp(&cb8_data, &vq_data, raw8_data);

    if (paletteSize == 16)
    {
        int size = width * height / 2;
        if (size == 0)
            size = 1;

        unsigned char *raw4_data = new unsigned char[size];
        memset(raw4_data, 0xff, width * height / 2);

        int k = 0;
        for (int i = 0; i < height; i++)
        {
            for (int j = 0; j < width; j += 2)
            {
                unsigned char n0, n1;

                n0 = raw8_data[i * width + j];
                if (j + 1 < width)
                    n1 = raw8_data[i * width + j + 1];
                else
                    n1 = 0;
                raw4_data[k] = (n1 << 4) | n0;
                k++;
            }
        }

        delete [] raw8_data;
        raw8_data = 0;
        return raw4_data;
    }

    return raw8_data;
}


unsigned char *nvDXTCompression::ConvertToIndexedMIP(RGBAImage &image, nvCodeData &cmp_data, int alpha_bits,
                                                     int dither_bits, bool dither, bool includeAlpha, int paletteSize)
{
    unsigned char *raw8_data;
    int width = image.width();
    int height = image.height();
    unsigned char *process_image = (unsigned char *)image.pixels();
    unsigned char *temp_alloc = 0;
    int planes = 4;

    if (dither)
    {
        if (includeAlpha)
            DiffuseError4(image, alpha_bits, dither_bits, dither_bits, dither_bits);
        else
            DiffuseError3(image, dither_bits, dither_bits, dither_bits);
    }

    if (!includeAlpha)
    {
        planes = 3;
        process_image = new unsigned char[width * height * 3];
        temp_alloc = process_image;

        unsigned char *dst = process_image;
        rgba_t *src = image.pixels();
        for (int i = 0; i < height; i++)
        {
            for (int j = 0; j < width; j++)
            {
                *dst = src->r;
                dst++;
                *dst = src->g;
                dst++;
                *dst = src->b;
                dst++;
                src++;
            }
        }
    }

    nvCodeData cb_data;
    nvVQData vq_data;
    nvCodeData cb8_data;

    vq_data.codes.clear();
    cb_data.codes.clear();
    cb8_data.codes.clear();

    vqinit(process_image, &cb_data, height, width, planes, 1, 1, 0x1000000);
    vq(&cb_data, process_image, &vq_data, width, height);
    if (cmp_data.nCodes == 0)
        vqinit(process_image, &cmp_data, height, width, planes, 1, 1, paletteSize);
    vqcmap(&cmp_data, &cb_data, &cb8_data);

    raw8_data = new unsigned char[width * height];
    vqexp(&cb8_data, &vq_data, raw8_data);

    if (temp_alloc)
        delete [] temp_alloc;

    if (paletteSize == 16)
    {
        int size = width * height / 2;
        if (size == 0)
            size = 1;

        unsigned char *raw4_data = new unsigned char[size];
        memset(raw4_data, 0xff, width * height / 2);

        int k = 0;
        for (int i = 0; i < height; i++)
        {
            for (int j = 0; j < width; j += 2)
            {
                unsigned char n0, n1;

                n0 = raw8_data[i * width + j];
                if (j + 1 < width)
                    n1 = raw8_data[i * width + j + 1];
                else
                    n1 = 0;
                raw4_data[k] = (n1 << 4) | n0;
                k++;
            }
        }

        delete [] raw8_data;
        raw8_data = 0;
        return raw4_data;
    }

    return raw8_data;
}


unsigned char *nvDXTCompression::ConvertToIndexedMIP32F(fpImage &image, nvCodeData &cmp_data, int alpha_bits,
                                                        int dither_bits, bool dither, bool ignoreAlpha, int paletteSize)
{
    nvColorConvert cnv;
    unsigned char *retData;
    RGBAImage rgbaImage;
    rgba_t *dst;

    rgbaImage.resize(image.width(), image.height());
    dst = rgbaImage.pixels();
    for (int i = 0; i < image.height(); i++)
    {
        for (int j = 0; j < image.width(); j++)
        {
            fpPixel &src = image(i, j);

            cnv.FloatToRGBA(src, *dst);
            dst++;
        }
    }

    retData = ConvertToIndexedMIP(rgbaImage, cmp_data, alpha_bits, dither_bits, dither, ignoreAlpha, paletteSize);
    return retData;
}
