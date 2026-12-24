/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_Vq.obj: vector quantiser encoding (the "vq" program of the VQ package as nvDXTCompression
 * members): every image block is replaced by the index of the nearest code vector, found with the k-d tree of pal_Kd.obj.
 * The program's globals stayed file statics (fpin, codef, block_width, serno, kd, pixel_depth, n_rows, block_height,
 * vqout, n_cols in the 7.83 .bss).
 */

#include <math.h>
#include <string.h>

#include "NV_Common.h"
#include "nvVQ.h"
#include "nvKDTree.h"
#include <dds/nvdxt_options.h>


static unsigned char *fpin;
static nvCodeData *codef;
static long block_width;
static long serno;
static nvKDTree kd;
static long pixel_depth;
static long n_rows;
static long block_height;
static nvVQData *vqout;
static long n_cols;


nvCodeBook nvDXTCompression::vq_rd_codes(nvCodeData *stream)
{
    nvCodeBook cb;
    long i, j, val;
    int bv;

    serno = stream->type;
    block_height = stream->vectorWidth;
    block_width = stream->vectorHeight;
    pixel_depth = stream->nComponents;
    cb.n = stream->nCodes;
    kd.k = block_height * block_width * pixel_depth;

    cb.codes = new nvCode[cb.n];
    bv = 0;
    for (i = 0; i < cb.n; i++)
    {
        cb.codes[i].index = i;
        cb.codes[i].v = new unsigned char[kd.k];
        for (j = 0; j < kd.k; j++)
        {
            val = stream->codes[bv++];
            cb.codes[i].v[j] = (unsigned char)val;
        }
    }

    return cb;
}


int nvDXTCompression::vq(nvCodeData *cb_data, unsigned char *raw_data, nvVQData *vq_data, long _n_cols, long _n_rows)
{
    nvCodeBook codebook;
    nvKDTreeNode *tree;
    unsigned char **image;
    unsigned char *v, *pv, *pi;
    long xsize, ysize, zsize, n_bytes, code_width;
    long i, j, k, l, x, y;
    int h;

    n_cols = _n_cols;
    n_rows = _n_rows;
    codef = cb_data;
    fpin = raw_data;
    vqout = vq_data;

    codebook = vq_rd_codes(codef);
    tree = kd.build_tree(codebook);

    xsize = n_cols / block_width;
    ysize = n_rows / block_height;
    zsize = (long)((log((double)codebook.n) / log(2.0f) + 8 - 1) / 8);
    n_bytes = pixel_depth * n_cols;
    code_width = pixel_depth * block_width;

    vqout->serial = serno;
    vqout->width = xsize;
    vqout->height = ysize;

    v = new unsigned char[kd.k];
    kd.hi = new unsigned char[kd.k];
    kd.lo = new unsigned char[kd.k];

    image = new unsigned char *[block_height];
    for (i = 0; i < block_height; i++)
        image[i] = new unsigned char[n_bytes];

    h = 0;
    for (y = 0; y < n_rows; y += block_height)
    {
        for (i = 0; i < block_height; i++)
        {
            if (h >= _n_rows)
                memset(image[i], 0, n_bytes);
            else
            {
                memcpy(image[i], fpin, n_bytes);
                fpin += n_bytes;
            }
            h++;
        }

        for (x = 0, l = 0; x < n_cols; x += block_width, l += code_width)
        {
            nvCode *code;
            int m;

            pv = v;
            for (i = 0; i < block_height; i++)
            {
                pi = image[i] + l;
                j = block_width;
                while (j--)
                {
                    k = pixel_depth;
                    while (k--)
                        *pv++ = *pi++;
                }
            }

            code = kd.match(v, tree);
            m = code->index;
            vqout->codes.push_back(m);
        }
    }

    kd.freenode(tree);

    for (i = 0; i < codebook.n; i++)
    {
        delete [] codebook.codes[i].v;
        codebook.codes[i].v = NULL;
    }
    delete [] codebook.codes;
    codebook.codes = NULL;
    delete [] v;
    v = NULL;
    delete [] kd.hi;
    kd.hi = NULL;
    delete [] kd.lo;
    kd.lo = NULL;

    for (i = 0; i < block_height; i++)
    {
        delete [] image[i];
        image[i] = NULL;
    }
    delete [] image;
    image = NULL;

    return 0;
}
