/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_Vqexp.obj: vector quantiser expansion (the "vqexp" program of the VQ package as an
 * nvDXTCompression member): rebuilds an image from a code book and a block index map.  The program's globals stayed
 * file statics (block_width, block_height, pixel_depth, codebook_length, serial, codef, fpout in the 7.83 .bss).
 */

#include <string.h>

#include "NV_Common.h"
#include "nvVQ.h"
#include <dds/nvdxt_options.h>


static nvCodeData *codef;
static unsigned char *fpout;
static long block_width;
static long codebook_length;
static long pixel_depth;
static long block_height;
static long serial;


unsigned char *vqexp_rd_codes(nvCodeData *stream)
{
    unsigned char *codebook, *cb;
    long vector_size, k, val, i;
    int n, bv;

    serial = stream->type;
    block_height = stream->vectorWidth;
    block_width = stream->vectorHeight;
    pixel_depth = stream->nComponents;
    codebook_length = stream->nCodes;

    vector_size = block_height * block_width * pixel_depth;
    codebook = new unsigned char[codebook_length * vector_size];
    cb = codebook;

    bv = 0;
    n = stream->codes.size();
    i = codebook_length;
    while (i--)
    {
        k = vector_size;
        while (k--)
        {
            val = stream->codes[bv++];
            *cb++ = (unsigned char)val;
        }
    }

    return codebook;
}


int nvDXTCompression::vqexp(nvCodeData *cb_data, nvVQData *vq_data, unsigned char *raw_data)
{
    unsigned char *codebook;
    unsigned char **image;
    unsigned char *pv, *pi;
    int *svq;
    int b;
    long serno, xsize, ysize, n_cols, code_width, code_size;
    long i, j, l, x, y;

    codef = cb_data;
    fpout = raw_data;

    codebook = vqexp_rd_codes(codef);

    serno = vq_data->serial;
    xsize = vq_data->width;
    ysize = vq_data->height;

    n_cols = xsize * block_width;
    code_width = block_width * pixel_depth;
    code_size = code_width * block_height;

    image = new unsigned char *[block_height];
    for (i = 0; i < block_height; i++)
        image[i] = new unsigned char[n_cols * pixel_depth];

    svq = new int[xsize];

    b = 0;
    for (y = 0; y < ysize; y++)
    {
        memcpy(svq, &vq_data->codes[b], xsize * sizeof(int));
        b += xsize;

        for (x = 0, l = 0; x < xsize; x++, l += code_width)
        {
            pv = codebook + svq[x] * code_size;
            for (i = 0; i < block_height; i++)
            {
                pi = image[i] + l;
                for (j = 0; j < block_width * pixel_depth; j++)
                    *pi++ = *pv++;
            }
        }

        for (i = 0; i < block_height; i++)
        {
            memcpy(raw_data, image[i], pixel_depth * n_cols);
            raw_data += pixel_depth * n_cols;
        }
    }

    for (i = 0; i < block_height; i++)
    {
        delete [] image[i];
        image[i] = NULL;
    }
    delete [] image;
    image = NULL;
    delete [] svq;
    svq = NULL;
    delete [] codebook;
    codebook = NULL;

    return 0;
}
