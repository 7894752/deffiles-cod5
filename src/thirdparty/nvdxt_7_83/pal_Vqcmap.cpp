/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_Vqcmap.obj: colour map quantisation (the "vqcmap" program of the VQ package as an
 * nvDXTCompression member): every colour of an input colour map is replaced by the index of the nearest entry of a
 * code book, found with the k-d tree of pal_Kd.obj.  The program's globals stayed file statics (fpin, cmapf,
 * block_width, codebook_length, serno, kd, pixel_depth, block_height, cbout in the 7.83 .bss); both helpers are static.
 */

#include <string.h>

#include "NV_Common.h"
#include "nvVQ.h"
#include "nvKDTree.h"
#include <dds/nvdxt_options.h>


static nvCodeData *fpin;
static nvCodeData *cmapf;
static long block_width;
static long codebook_length;
static long serno;
static nvKDTree kd;
static long pixel_depth;
static long block_height;
static nvCodeData *cbout;


static nvCodeBook vqcmap_rd_codes(nvCodeData *stream)
{
    nvCodeBook cb;
    long i, j, val;
    int b;

    serno = stream->type;
    block_height = stream->vectorWidth;
    block_width = stream->vectorHeight;
    pixel_depth = stream->nComponents;
    codebook_length = stream->nCodes;
    kd.k = block_height * block_width * pixel_depth;

    cb.n = codebook_length;
    cb.codes = new nvCode[cb.n];
    b = 0;
    for (i = 0; i < cb.n; i++)
    {
        cb.codes[i].index = i;
        cb.codes[i].v = new unsigned char[kd.k];
        for (j = 0; j < kd.k; j++)
        {
            val = stream->codes[b++];
            cb.codes[i].v[j] = (unsigned char)val;
        }
    }

    return cb;
}


static int vqcmap_rw_codes(nvCodeData *stream, nvKDTreeNode *tree)
{
    unsigned char *vector;
    long sn, bh, bw, pd, sz, vs, j, k, val;
    int bv;

    if (block_height != 1 || block_width != 1 || codebook_length > 256)
        return -1;

    sn = stream->type;
    bh = stream->vectorWidth;
    bw = stream->vectorHeight;
    pd = stream->nComponents;
    sz = stream->nCodes;

    cbout->type = sn;
    cbout->vectorWidth = bh;
    cbout->vectorHeight = bw;
    cbout->nComponents = 1;
    cbout->nCodes = sz;

    if (pixel_depth != pd)
        return -1;

    vs = bh * bw * pd;
    vector = new unsigned char[vs];
    kd.hi = new unsigned char[pd];
    kd.lo = new unsigned char[pd];

    bv = 0;
    while (sz--)
    {
        for (j = vs; j != 0; j -= pd)
        {
            int p;

            for (k = 0; k < pd; k++)
            {
                val = stream->codes[bv++];
                vector[k] = (unsigned char)val;
            }
            p = kd.match(vector, tree)->index;
            cbout->codes.push_back(p);
        }
    }

    delete [] vector;
    vector = NULL;
    delete [] kd.hi;
    kd.hi = NULL;
    delete [] kd.lo;
    kd.lo = NULL;

    return 0;
}


int nvDXTCompression::vqcmap(nvCodeData *cmp_data, nvCodeData *cb_data, nvCodeData *cb8_data)
{
    nvCodeBook codebook;
    nvKDTreeNode *tree;
    int ret;

    cmapf = cmp_data;
    fpin = cb_data;
    cbout = cb8_data;

    codebook = vqcmap_rd_codes(cmapf);
    tree = kd.build_tree(codebook);
    ret = vqcmap_rw_codes(fpin, tree);

    for (int i = 0; i < codebook.n; i++)
    {
        delete [] codebook.codes[i].v;
        codebook.codes[i].v = NULL;
    }
    delete [] codebook.codes;
    codebook.codes = NULL;

    kd.freenode(tree);
    return ret;
}
