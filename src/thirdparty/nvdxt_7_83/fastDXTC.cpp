/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of fastDXTC.obj (class nvFastDXT, nvFastDXT.h).  No public source: the statement structure and
 * the local names come from the /Od debug build of the same object (LIBS/lib/debug/nvDXTlib*d.lib).  The public
 * release helper order and both June encoder bodies are reproduced by this translation unit.
 */

#include <iostream>
#include <float.h>
#include <math.h>

#include <dds/nvdxt_options.h>
#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "nvFastDXT.h"


/* IEEE tricks of the encoder: a float's bits as an int (ordered like the value for non-negative floats), +-0 test */
#define FLOAT_AS_INT(f) (*(int *)&(f))
#define FLOAT_EQZ(f) ((*(unsigned int *)&(f) << 1) == 0)

/* w = u . v over r g b, as one expression */
#define DOT3(w, u, v) ((w) = (u).r * (v).r, (w) += (u).g * (v).g, (w) += (u).b * (v).b)


float __GL_UB_TO_FLOAT(unsigned char b)
{
    return b / 255.0f;
}

void nvFastDXT::RoundTwoComponents(float f0, float f1, unsigned short *i0, unsigned short *i1)
{
    float fTmp;

    /* round to nearest through the 1.5 * 2^23 bias */
    fTmp = f0 + 12582912.0f;
    *i0 = *(int *)&fTmp & 0xffff;
    fTmp = f1 + 12582912.0f;
    *i1 = *(int *)&fTmp & 0xffff;

    if (*i0 == *i1)
    {
        *i0 = (unsigned short)floorf(f0);
        *i1 = (unsigned short)ceilf(f1);
    }
}

static unsigned int ComputeBlockIndexLinearDXT(int width, int height, int img, int rowBlock, int colBlock)
{
    const int blocksWide = (width + 3) >> 2;
    const int blocksHigh = (height + 3) >> 2;
    unsigned int blockIndex = img;

    blockIndex *= blocksHigh;
    blockIndex += rowBlock;
    blockIndex *= blocksWide;
    blockIndex += colBlock;
    return blockIndex;
}

unsigned int ComputeBlockIndex(int width, int height, int img, int rowBlock, int colBlock)
{
    return ComputeBlockIndexLinearDXT(width, height, img, rowBlock, colBlock);
}

void nvFastDXT::FastEncodeDXT1AllPixelsSame(RGBBlock *block)
{
    int i;

    block->endPoint[0][0] = (int)(block->colors[0][0] * 31.0 + 0.5);
    block->endPoint[0][1] = (int)(block->colors[0][1] * 63.0 + 0.5);
    block->endPoint[0][2] = (int)(block->colors[0][2] * 31.0 + 0.5);
    block->endPoint[1][0] = block->endPoint[0][0];
    block->endPoint[1][1] = block->endPoint[0][1];
    block->endPoint[1][2] = block->endPoint[0][2];
    block->nColors = 4;
    for (i = 0; i < block->n; i++)
        block->index[i] = 0;
}

void nvFastDXT::ClipExtrema(RGBBlock *block, __GLcolor *lower, __GLcolor *upper)
{
    float w;
    float *lowerValues = (float *)lower;
    float *upperValues = (float *)upper;
    __GLcolor *modify;
    int i;

    for (i = 0; i < 3; i++)
    {
        if ((lowerValues[i] < 0.0f) ^ (upperValues[i] < 0.0f))
        {
            w = -lowerValues[i] / (upperValues[i] - lowerValues[i]);
            if (lowerValues[i] < 0.0f)
                modify = lower;
            else
            {
                w -= 1.0f;
                modify = upper;
            }
            modify->r += (upper->r - lower->r) * w;
            modify->g += (upper->g - lower->g) * w;
            modify->b += (upper->b - lower->b) * w;
        }

        if ((lowerValues[i] > block->weight[i]) ^ (upperValues[i] > block->weight[i]))
        {
            w = (block->weight[i] - lowerValues[i]) / (upperValues[i] - lowerValues[i]);
            if (lowerValues[i] > block->weight[i])
                modify = lower;
            else
            {
                w -= 1.0f;
                modify = upper;
            }
            modify->r += (upper->r - lower->r) * w;
            modify->g += (upper->g - lower->g) * w;
            modify->b += (upper->b - lower->b) * w;
        }
    }
}

void nvFastDXT::QuantizeExtrema(RGBBlock *block, __GLcolor *fcolor0, __GLcolor *fcolor1)
{
    unsigned short color0, color1;

    fcolor0->r *= 1.0 / block->weight[0];
    fcolor0->g *= 1.0 / block->weight[1];
    fcolor0->b *= 1.0 / block->weight[2];
    fcolor1->r *= 1.0 / block->weight[0];
    fcolor1->g *= 1.0 / block->weight[1];
    fcolor1->b *= 1.0 / block->weight[2];

    PackTwoColors(fcolor0, fcolor1, &color0, &color1);
    if ((color0 > color1) ^ true)
    {
        int colorSwap = color0;

        color0 = color1;
        color1 = colorSwap;
    }
    UnpackRGB565Color(color0, fcolor0);
    UnpackRGB565Color(color1, fcolor1);

    block->endPoint[0][0] = (int)(fcolor0->r * 31.0f + 0.5);
    block->endPoint[0][1] = (int)(fcolor0->g * 63.0f + 0.5);
    block->endPoint[0][2] = (int)(fcolor0->b * 31.0f + 0.5);
    block->endPoint[1][0] = (int)(fcolor1->r * 31.0f + 0.5);
    block->endPoint[1][1] = (int)(fcolor1->g * 63.0f + 0.5);
    block->endPoint[1][2] = (int)(fcolor1->b * 31.0f + 0.5);

    fcolor0->r *= block->weight[0];
    fcolor0->g *= block->weight[1];
    fcolor0->b *= block->weight[2];
    fcolor1->r *= block->weight[0];
    fcolor1->g *= block->weight[1];
    fcolor1->b *= block->weight[2];
}

void nvFastDXT::FastEncodeDXT1_3(RGBBlock *block)
{
    __GLcolor fcolor0, fcolor1, mean, axis;
    __GLcolor normalizedPixels[MAX_PIXEL_PER_BLOCK];
    float t[3][3];
    float eigenvalue, axis2, wMin, wMax, w, bias, fTmp;
    int i, j;

    block->nColors = 3;

    int mapRGB3[4] = { 0, 2, 1, 3 };
    bool allPixelsSame = true;

    for (i = 1; i < block->n; i++)
    {
        if (block->colors[i][0] != block->colors[i - 1][0] || block->colors[i][1] != block->colors[i - 1][1] ||
            block->colors[i][2] != block->colors[i - 1][2])
        {
            allPixelsSame = false;
            break;
        }
    }

    if (allPixelsSame)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }

    for (i = 0; i < block->n; i++)
    {
        normalizedPixels[i].r = block->colors[i][0] * block->weight[0];
        normalizedPixels[i].g = block->colors[i][1] * block->weight[1];
        normalizedPixels[i].b = block->colors[i][2] * block->weight[2];
    }

    allPixelsSame = true;
    for (i = 1; i < block->n; i++)
    {
        float dr = fabs(normalizedPixels[i].r - normalizedPixels[i - 1].r);
        float dg = fabs(normalizedPixels[i].g - normalizedPixels[i - 1].g);
        float db = fabs(normalizedPixels[i].b - normalizedPixels[i - 1].b);

        if (dr > 1.0 / 256 || dg > 1.0 / 256 || db > 1.0 / 256)
        {
            allPixelsSame = false;
            break;
        }
    }

    if (allPixelsSame)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }

    mean.r = 0.0f;
    mean.g = 0.0f;
    mean.b = 0.0f;
    for (i = 0; i < block->n; i++)
    {
        mean.r += normalizedPixels[i].r;
        mean.g += normalizedPixels[i].g;
        mean.b += normalizedPixels[i].b;
    }
    fTmp = 1.0f / block->n;
    mean.r *= fTmp;
    mean.g *= fTmp;
    mean.b *= fTmp;

    for (i = 0; i < block->n; i++)
    {
        normalizedPixels[i].r -= mean.r;
        normalizedPixels[i].g -= mean.g;
        normalizedPixels[i].b -= mean.b;
    }

    t[0][0] = 0.0f;
    t[0][1] = 0.0f;
    t[1][1] = 0.0f;
    t[0][2] = 0.0f;
    t[1][2] = 0.0f;
    t[2][2] = 0.0f;
    for (i = 0; i < block->n; i++)
    {
        t[0][0] += normalizedPixels[i].r * normalizedPixels[i].r;
        t[0][1] += normalizedPixels[i].r * normalizedPixels[i].g;
        t[1][1] += normalizedPixels[i].g * normalizedPixels[i].g;
        t[0][2] += normalizedPixels[i].r * normalizedPixels[i].b;
        t[1][2] += normalizedPixels[i].g * normalizedPixels[i].b;
        t[2][2] += normalizedPixels[i].b * normalizedPixels[i].b;
    }

    for (i = 0; i < 9; i++)
    {
        float tt[3][3];
        float scale;

        Square3x3SymmetricMatrix(t, tt);
        Square3x3SymmetricMatrix(tt, t);

        scale = t[0][0] + t[1][1] + t[2][2];
        if (FLOAT_EQZ(scale))
        {
            FastEncodeDXT1AllPixelsSame(block);
            return;
        }
        scale = 1.0 / sqrt(scale);
        scale = 3.0f * scale * scale;
        t[0][0] *= scale;
        t[0][1] *= scale;
        t[1][1] *= scale;
        t[0][2] *= scale;
        t[1][2] *= scale;
        t[2][2] *= scale;
    }

    t[1][0] = t[0][1];
    t[2][0] = t[0][2];
    t[2][1] = t[1][2];

    eigenvalue = 0.0f;
    for (i = 0; i < 3; i++)
    {
        if (FLOAT_AS_INT(eigenvalue) < FLOAT_AS_INT(t[i][i]))
        {
            eigenvalue = t[i][i];
            j = i;
        }
    }

    if (fabs(eigenvalue) < FLT_EPSILON)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }

    eigenvalue = 1.0 / sqrt(eigenvalue);
    axis.r = eigenvalue * t[0][j];
    axis.g = eigenvalue * t[1][j];
    axis.b = eigenvalue * t[2][j];
    axis2 = axis.r * axis.r + axis.g * axis.g + axis.b * axis.b;
    if (axis2 == 0.0f)
    {
        return FastEncodeDXT1AllPixelsSame(block);
    }
    axis2 = 1.0f / axis2;

    wMin = FLT_MAX;
    wMax = -FLT_MAX;
    for (i = 0; i < block->n; i++)
    {
        w = DOT3(w, axis, normalizedPixels[i]) * axis2 + 128.0f;
        if (FLOAT_AS_INT(wMin) > FLOAT_AS_INT(w))
            FLOAT_AS_INT(wMin) = FLOAT_AS_INT(w);
        if (FLOAT_AS_INT(wMax) < FLOAT_AS_INT(w))
            FLOAT_AS_INT(wMax) = FLOAT_AS_INT(w);
    }
    wMin -= 128.0f;
    wMax -= 128.0f;

    fcolor0.r = wMin * axis.r + mean.r;
    fcolor0.g = wMin * axis.g + mean.g;
    fcolor0.b = wMin * axis.b + mean.b;
    fcolor1.r = wMax * axis.r + mean.r;
    fcolor1.g = wMax * axis.g + mean.g;
    fcolor1.b = wMax * axis.b + mean.b;

    ClipExtrema(block, &fcolor0, &fcolor1);
    QuantizeExtrema(block, &fcolor0, &fcolor1);

    axis.r = fcolor1.r - fcolor0.r;
    axis.g = fcolor1.g - fcolor0.g;
    axis.b = fcolor1.b - fcolor0.b;
    axis2 = axis.r * axis.r + axis.g * axis.g + axis.b * axis.b;
    if (axis2 == 0.0f && block->n == block->n)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }
    axis2 = 1.0f / axis2;

    bias = (mean.r - fcolor0.r) * axis.r;
    bias += (mean.g - fcolor0.g) * axis.g;
    bias += (mean.b - fcolor0.b) * axis.b;

    for (i = 0; i < block->n; i++)
    {
        w = (w = DOT3(w, axis, normalizedPixels[i]) + bias) * axis2;
        if (FLOAT_AS_INT(w) < 0)
            FLOAT_AS_INT(w) = 0;
        if (FLOAT_AS_INT(w) > 0x3f800000)
            FLOAT_AS_INT(w) = 0x3f800000;
        fTmp = w * 2 + 12582912.0f;
        block->index[i] = mapRGB3[*(int *)&fTmp & 0xffff];
    }
}

void nvFastDXT::FastEncodeDXT1_4(RGBBlock *block)
{
    __GLcolor fcolor0, fcolor1, mean, axis;
    __GLcolor normalizedPixels[MAX_PIXEL_PER_BLOCK];
    float t[3][3];
    float eigenvalue, axis2, wMin, wMax, w, bias, fTmp;
    int i, j;

    block->nColors = 4;

    int mapRGB4[4] = { 0, 2, 3, 1 };
    bool allPixelsSame = true;

    for (i = 1; i < block->n; i++)
    {
        if (block->colors[i][0] != block->colors[i - 1][0] || block->colors[i][1] != block->colors[i - 1][1] ||
            block->colors[i][2] != block->colors[i - 1][2])
        {
            allPixelsSame = false;
            break;
        }
    }

    if (allPixelsSame)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }

    for (i = 0; i < block->n; i++)
    {
        normalizedPixels[i].r = block->colors[i][0] * block->weight[0];
        normalizedPixels[i].g = block->colors[i][1] * block->weight[1];
        normalizedPixels[i].b = block->colors[i][2] * block->weight[2];
    }

    mean.r = 0.0f;
    mean.g = 0.0f;
    mean.b = 0.0f;
    for (i = 0; i < block->n; i++)
    {
        mean.r += normalizedPixels[i].r;
        mean.g += normalizedPixels[i].g;
        mean.b += normalizedPixels[i].b;
    }
    fTmp = 1.0f / block->n;
    mean.r *= fTmp;
    mean.g *= fTmp;
    mean.b *= fTmp;

    for (i = 0; i < block->n; i++)
    {
        normalizedPixels[i].r -= mean.r;
        normalizedPixels[i].g -= mean.g;
        normalizedPixels[i].b -= mean.b;
    }

    t[0][0] = 0.0f;
    t[0][1] = 0.0f;
    t[1][1] = 0.0f;
    t[0][2] = 0.0f;
    t[1][2] = 0.0f;
    t[2][2] = 0.0f;
    for (i = 0; i < block->n; i++)
    {
        t[0][0] += normalizedPixels[i].r * normalizedPixels[i].r;
        t[0][1] += normalizedPixels[i].r * normalizedPixels[i].g;
        t[1][1] += normalizedPixels[i].g * normalizedPixels[i].g;
        t[0][2] += normalizedPixels[i].r * normalizedPixels[i].b;
        t[1][2] += normalizedPixels[i].g * normalizedPixels[i].b;
        t[2][2] += normalizedPixels[i].b * normalizedPixels[i].b;
    }

    for (i = 0; i < 9; i++)
    {
        float tt[3][3];
        float scale;

        Square3x3SymmetricMatrix(t, tt);
        Square3x3SymmetricMatrix(tt, t);

        scale = t[0][0] + t[1][1] + t[2][2];
        if (FLOAT_EQZ(scale))
        {
            FastEncodeDXT1AllPixelsSame(block);
            return;
        }
        scale = 1.0 / sqrt(scale);
        scale = 3.0f * scale * scale;
        t[0][0] *= scale;
        t[0][1] *= scale;
        t[1][1] *= scale;
        t[0][2] *= scale;
        t[1][2] *= scale;
        t[2][2] *= scale;
    }

    t[1][0] = t[0][1];
    t[2][0] = t[0][2];
    t[2][1] = t[1][2];

    eigenvalue = 0.0f;
    for (i = 0; i < 3; i++)
    {
        if (FLOAT_AS_INT(eigenvalue) < FLOAT_AS_INT(t[i][i]))
        {
            eigenvalue = t[i][i];
            j = i;
        }
    }

    if (fabs(eigenvalue) < FLT_EPSILON)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }

    eigenvalue = 1.0 / sqrt(eigenvalue);
    axis.r = eigenvalue * t[0][j];
    axis.g = eigenvalue * t[1][j];
    axis.b = eigenvalue * t[2][j];
    axis2 = axis.r * axis.r + axis.g * axis.g + axis.b * axis.b;
    if (axis2 == 0.0f)
    {
        return FastEncodeDXT1AllPixelsSame(block);
    }
    axis2 = 1.0f / axis2;

    wMin = FLT_MAX;
    wMax = -FLT_MAX;
    for (i = 0; i < block->n; i++)
    {
        w = DOT3(w, axis, normalizedPixels[i]) * axis2 + 128.0f;
        if (FLOAT_AS_INT(wMin) > FLOAT_AS_INT(w))
            FLOAT_AS_INT(wMin) = FLOAT_AS_INT(w);
        if (FLOAT_AS_INT(wMax) < FLOAT_AS_INT(w))
            FLOAT_AS_INT(wMax) = FLOAT_AS_INT(w);
    }
    wMin -= 128.0f;
    wMax -= 128.0f;

    fcolor0.r = wMin * axis.r + mean.r;
    fcolor0.g = wMin * axis.g + mean.g;
    fcolor0.b = wMin * axis.b + mean.b;
    fcolor1.r = wMax * axis.r + mean.r;
    fcolor1.g = wMax * axis.g + mean.g;
    fcolor1.b = wMax * axis.b + mean.b;

    ClipExtrema(block, &fcolor0, &fcolor1);
    QuantizeExtrema(block, &fcolor0, &fcolor1);

    axis.r = fcolor1.r - fcolor0.r;
    axis.g = fcolor1.g - fcolor0.g;
    axis.b = fcolor1.b - fcolor0.b;
    axis2 = axis.r * axis.r + axis.g * axis.g + axis.b * axis.b;
    if (axis2 == 0.0f)
    {
        FastEncodeDXT1AllPixelsSame(block);
        return;
    }
    axis2 = 1.0f / axis2;

    bias = (mean.r - fcolor0.r) * axis.r;
    bias += (mean.g - fcolor0.g) * axis.g;
    bias += (mean.b - fcolor0.b) * axis.b;

    for (i = 0; i < block->n; i++)
    {
        w = (w = DOT3(w, axis, normalizedPixels[i]) + bias) * axis2;
        if (FLOAT_AS_INT(w) < 0)
            FLOAT_AS_INT(w) = 0;
        if (FLOAT_AS_INT(w) > 0x3f800000)
            FLOAT_AS_INT(w) = 0x3f800000;
        fTmp = w * 3.0f + 12582912.0f;
        block->index[i] = mapRGB4[*(int *)&fTmp & 0xffff];
    }
}

void nvFastDXT::FastEncodeDXT1ForceAlphaOne(RGBBlock *block, int nLevel)
{
    if (nLevel == 3)
        FastEncodeDXT1_3(block);
    else
        FastEncodeDXT1_4(block);
}

void nvFastDXT::FastEncodeDXT5(AlphaBlock *block)
{
    int mapAlpha3[8] = { 0, 2, 3, 4, 5, 6, 7, 1 };
    float alphaMin = FLT_MAX;
    float alphaMax = -FLT_MAX;
    float weight, fTmp;
    int i, a;

    for (i = 0; i < block->n; i++)
    {
        if (block->alpha[i] < alphaMin)
            alphaMin = block->alpha[i];
        if (block->alpha[i] > alphaMax)
            alphaMax = block->alpha[i];
    }

    fTmp = alphaMax * 255.0f + 12582912.0f;
    block->endPoint[0] = *(int *)&fTmp & 0xffff;
    fTmp = alphaMin * 255.0f + 12582912.0f;
    block->endPoint[1] = *(int *)&fTmp & 0xffff;

    if (block->endPoint[0] == block->endPoint[1])
    {
        for (i = block->n - 1; i >= 0; i--)
            block->index[i] = 0;
    }
    else
    {
        for (i = block->n - 1; i >= 0; i--)
        {
            a = (int)((weight = (block->alpha[i] - alphaMax) / (alphaMin - alphaMax)) * 7.0f + 0.5f);
            if (a < 0)
                a = 0;
            if (a > 7)
                a = 7;
            block->index[i] = mapAlpha3[a];
        }
    }
}

unsigned int nvFastDXT::computeBlockIndex(int width, int height, int depth, int img, int row, int col)
{
    const int blocksWide = (width + 3) >> 2;
    const int blocksHigh = (height + 3) >> 2;
    unsigned int blockIndex = ((col >> 2) + ((row >> 2) + (img >> 2) * blocksHigh) * blocksWide) * min(depth, 4);

    blockIndex += img & 3;
    return blockIndex;
}
