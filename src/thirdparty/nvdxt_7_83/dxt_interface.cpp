/* Reconstructed NVIDIA DDS block encoder and pixel readers. */

#include <iostream>
#include <assert.h>
#include <crtdbg.h>
#include <float.h>
#include <math.h>
#include <string.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include <dds/nvdxt_options.h>
#include "nvDXTCompression.h"
#include "dds_header.h"

#include <dds/ConvertColor.h>

#line 31
void DisplayErrorMessage()
{
    void *lpMsgBuf;
    FormatMessageA( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                    NULL, GetLastError(), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ),
                    (LPSTR)&lpMsgBuf, 0, NULL );
    MessageBoxA( NULL, (LPCSTR)lpMsgBuf, "Error", MB_OK | MB_ICONINFORMATION );
    LocalFree( lpMsgBuf );
}


void nvDXTCompression::DXTCsetAlphaReference(int alphaRef)
{
    options->alphaThreshold = alphaRef;
}

void nvDXTCompression::GetTexel(unsigned long *ptr, int width, int height, int x, int y, int &err, unsigned long &texel)
{
    err = 0;
    if (y < 0)
    {
        err = 1;
        return;
    }
    if (x < 0)
    {
        err = 1;
        return;
    }
    if (y >= height)
    {
        err = 1;
        return;
    }
    if (x >= width)
    {
        err = 1;
        return;
    }
    texel = ptr[y * width + x];
}

unsigned long nvDXTCompression::DXTCgetEncodeSize(unsigned long dwWidth, unsigned long dwHeight,
                                                  TextureFormats dwEncodeType)
{
    if (dwEncodeType == kDXT1 || dwEncodeType == kDXT1a)
        return ((dwWidth + 3) / 4) * ((dwHeight + 3) / 4) * 8;
    else
        return ((dwWidth + 3) / 4) * ((dwHeight + 3) / 4) * 16;
}

unsigned int nvDXTCompression::DXTCgetDecodeSize(DDS_HEADER *lpDesc)
{
    return lpDesc->dwHeight * lpDesc->dwWidth * 4;
}

void nvDXTCompression::decodeRGB(unsigned short *color, unsigned int *rgb)
{
    unsigned int c[2][3];
    for (int k = 0; k < 2; k++)
    {
        c[k][0] = ((color[k] >> 11) << 3) | (color[k] >> 13);
        c[k][1] = (((color[k] >> 5) & 63) << 2) | ((color[k] >> 9) & 3);
        c[k][2] = ((color[k] & 31) << 3) | ((color[k] >> 2) & 7);
        rgb[k] = 0xff000000 | (c[k][0] << 16) | (c[k][1] << 8) | c[k][2];
    }
    if (color[0] > color[1])
    {
        rgb[2] = rgb[3] = 0xff000000;
        for (int k = 0; k < 3; k++)
        {
            rgb[2] |= ((2 * c[0][k] + c[1][k] + 1) / 3) << (16 - 8 * k);
            rgb[3] |= ((2 * c[1][k] + c[0][k] + 1) / 3) << (16 - 8 * k);
        }
    }
    else
    {
        bTransparent = true;
        rgb[2] = 0xff000000;
        rgb[3] = 0;
        for (int k = 0; k < 3; k++)
            rgb[2] |= ((c[0][k] + c[1][k]) / 2) << (16 - 8 * k);
    }
    for (int i = 0; i < 4; i++)
    {
        int r = (rgb[i] >> 16) & 255;
        int b = rgb[i] & 255;
        rgb[i] &= 0xff00ff00;
        rgb[i] |= b << 16;
        rgb[i] |= r;
    }
}

void nvDXTCompression::decodeRGB(unsigned short *color, fpPixel *frgb)
{
    nvColorConvert cnv;
    unsigned int c[2][3];
    for (int k = 0; k < 2; k++)
    {
        c[k][0] = ((color[k] >> 11) << 3) | (color[k] >> 13);
        c[k][1] = (((color[k] >> 5) & 63) << 2) | ((color[k] >> 9) & 3);
        c[k][2] = ((color[k] & 31) << 3) | ((color[k] >> 2) & 7);
        frgb[k].r = cnv.UnsignedToFloat(c[k][0]);
        frgb[k].g = cnv.UnsignedToFloat(c[k][1]);
        frgb[k].b = cnv.UnsignedToFloat(c[k][2]);
        frgb[k].a = 1.0f;
    }
    if (color[0] > color[1])
    {
        frgb[2].r = 0.0f;
        frgb[2].g = 0.0f;
        frgb[2].b = 0.0f;
        frgb[2].a = 1.0f;
        frgb[3].r = 0.0f;
        frgb[3].g = 0.0f;
        frgb[3].b = 0.0f;
        frgb[3].a = 1.0f;
        frgb[2].r = (2.0 * frgb[0].r + frgb[1].r) / 3.0;
        frgb[2].g = (2.0 * frgb[0].g + frgb[1].g) / 3.0;
        frgb[2].b = (2.0 * frgb[0].b + frgb[1].b) / 3.0;
        frgb[3].r = (frgb[0].r + 2.0 * frgb[1].r) / 3.0;
        frgb[3].g = (frgb[0].g + 2.0 * frgb[1].g) / 3.0;
        frgb[3].b = (frgb[0].b + 2.0 * frgb[1].b) / 3.0;
    }
    else
    {
        bTransparent = true;
        frgb[2].r = 0.0f;
        frgb[2].g = 0.0f;
        frgb[2].b = 0.0f;
        frgb[2].a = 1.0f;
        frgb[3].r = 0.0f;
        frgb[3].g = 0.0f;
        frgb[3].b = 0.0f;
        frgb[3].a = 0.0f;
        frgb[2].r = (frgb[0].r + frgb[1].r) / 2.0;
        frgb[2].g = (frgb[0].g + frgb[1].g) / 2.0;
        frgb[2].b = (frgb[0].b + frgb[1].b) / 2.0;
    }
}

void nvDXTCompression::decodeAlpha(unsigned char *alpha, fpPixel *frgb)
{
    nvColorConvert cnv;
    unsigned int rgb[8];
    for (int k = 0; k < 2; k++)
        rgb[k] = alpha[k] ? ((alpha[k] << 24) | 0xffffff) : 0;
    if (alpha[0] > alpha[1])
    {
        for (int k = 0; k < 6; k++)
        {
            rgb[k + 2] = ((alpha[1] * (k + 1) + alpha[0] * (6 - k) + 3) / 7) << 24;
            if (rgb[k + 2])
                rgb[k + 2] |= 0xffffff;
        }
    }
    else
    {
        for (int k = 0; k < 4; k++)
        {
            rgb[k + 2] = ((alpha[1] * (k + 1) + alpha[0] * (4 - k) + 2) / 5) << 24;
            if (rgb[k + 2])
                rgb[k + 2] |= 0xffffff;
        }
        rgb[6] = 0;
        rgb[7] = 0xffffffff;
    }
    for (int k = 0; k < 8; k++)
    {
        int a = rgb[k] >> 24;
        frgb[k].a = cnv.UnsignedToFloat(a);
    }
}

void nvDXTCompression::decodeAlpha(unsigned char *alpha, unsigned int *rgb)
{
    for (int k = 0; k < 2; k++)
        rgb[k] = alpha[k] ? ((alpha[k] << 24) | 0xffffff) : 0;
    if (alpha[0] > alpha[1])
    {
        for (int k = 0; k < 6; k++)
        {
            rgb[k + 2] = ((alpha[1] * (k + 1) + alpha[0] * (6 - k) + 3) / 7) << 24;
            if (rgb[k + 2])
                rgb[k + 2] |= 0xffffff;
        }
    }
    else
    {
        for (int k = 0; k < 4; k++)
        {
            rgb[k + 2] = ((alpha[1] * (k + 1) + alpha[0] * (4 - k) + 2) / 5) << 24;
            if (rgb[k + 2])
                rgb[k + 2] |= 0xffffff;
        }
        rgb[6] = 0;
        rgb[7] = 0xffffffff;
    }
}


unsigned int nvDXTCompression::DXTCgetEncodeSize(DDS_HEADER *lpDesc, TextureFormats dwEncodeType)
{
    _ASSERTE(lpDesc != NULL);
    _ASSERTE(lpDesc->dwSize = sizeof (DDS_HEADER));

    _ASSERTE((lpDesc->dwFlags & (DDSD_WIDTH | DDSD_HEIGHT)) == (DDSD_WIDTH | DDSD_HEIGHT));

    return DXTCgetEncodeSize(lpDesc->dwWidth, lpDesc->dwHeight, dwEncodeType);
}


void nvDXTCompression::GetTexel(fpImage *ptr, int width, int height, int x, int y, int &err, fpPixel &texel)
{
    fpImage &buf = *ptr;

    err = 0;
    if (y < 0)
    {
        err = 1;
        return;
    }
    if (x < 0)
    {
        err = 1;
        return;
    }
    if (y >= height)
    {
        err = 1;
        return;
    }
    if (x >= width)
    {
        err = 1;
        return;
    }

    texel = buf(y, x);
    assert(_isnan(texel.r) == false);
    assert(_isnan(texel.g) == false);
    assert(_isnan(texel.b) == false);
    assert(_isnan(texel.a) == false);
}



void nvDXTCompression::AddTexel(fpImage &buf, int y, int x, fpPixel &texel, int &err)
{
    err = 0;
    if (y < 0)
    {
        err = 1;
        return;
    }
    if (x < 0)
    {
        err = 1;
        return;
    }
    if ((unsigned int)y >= buf.height())
    {
        err = 1;
        return;
    }
    if ((unsigned int)x >= buf.width())
    {
        err = 1;
        return;
    }
    fpPixel &p = buf(y, x);
    p.r += texel.r;
    p.g += texel.g;
    p.b += texel.b;
}

void nvDXTCompression::DXTCencode32F(DDS_HEADER *lpSrc, DDS_HEADER *lpDest, unsigned char *lpDestBufIn,
                                     TextureFormats dwEncodeType, int buffer_size)
{
    nvColorConvert cnv;
    int err;
    float alphaRefFloat;
    int rgbShift[3];
    unsigned char *lpDstBuf;
    unsigned long *rgbBitMask;
    int y;
    int bpp;

    _ASSERTE(lpSrc != NULL);
    _ASSERTE(lpSrc->dwSize = sizeof (DDS_HEADER));
    _ASSERTE(lpDest != NULL);
    _ASSERTE(lpDest->dwSize = sizeof (DDS_HEADER));

    _ASSERTE((lpSrc-> dwFlags & (DDSD_WIDTH | DDSD_HEIGHT | DDSD_LPSURFACE | DDSD_PITCH | DDSD_PIXELFORMAT)) == (DDSD_WIDTH | DDSD_HEIGHT | DDSD_LPSURFACE | DDSD_PITCH | DDSD_PIXELFORMAT));
    _ASSERTE(lpDestBufIn);
    _ASSERTE(lpSrc->ddpfPixelFormat.dwFlags & DDPF_RGB);

    lpDest->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_LINEARSIZE | DDSD_PIXELFORMAT | DDSD_LPSURFACE;
    lpDest->dwWidth = lpSrc->dwWidth;
    lpDest->dwHeight = lpSrc->dwHeight;
    lpDest->dwLinearSize = buffer_size;
    lpDest->lpSurface = lpDestBufIn;
    lpDest->ddpfPixelFormat.dwSize = sizeof (DDPIXELFORMAT);
    lpDest->ddpfPixelFormat.dwFlags = (lpSrc->ddpfPixelFormat.dwFlags & DDPF_ALPHAPIXELS) | DDPF_FOURCC;
    lpDest->ddpfPixelFormat.dwRGBBitCount = 0;
    lpDest->ddpfPixelFormat.dwFourCC = DXTC_FOURCC;

    bpp = (lpSrc->ddpfPixelFormat.dwRGBBitCount + 7) / 8;
    rgbBitMask = &lpSrc->ddpfPixelFormat.dwRBitMask;
    for (int k = 0; k < 3; k++)
        rgbShift[k] = getNrOfShifts(rgbBitMask[k]);

    alphaRefFloat = cnv.UnsignedToFloat(options->alphaThreshold);

    lpDstBuf = (unsigned char *)lpDest->lpSurface;
    for (y = 0; y < (int)lpSrc->dwHeight; y += 4)
    {
        for (int x = 0; x < (int)lpSrc->dwWidth; x += 4)
        {
            RGBBlock block;
            unsigned short endPt[2];
            int alphaIndex;
            unsigned int dwIndex;
            int index[MAX_PIXEL_PER_BLOCK];
            int colorIndex;
            int bSwapped;

            block.format = dwEncodeType;
            for (int i = 0; i < MAX_PIXEL_PER_BLOCK; i++)
                index[i] = -1;

            dwIndex = 0;
            for (int k = 0; k < 3; k++)
                block.weight[k] = options->weight[k];

            colorIndex = 0;
            alphaIndex = 0;
            block.n = 0;

            switch (dwEncodeType)
            {
            case kDXT1:
            case kDXT3:
            case kDXT5:
                int iy, ix;

                colorIndex = 0;
                for (iy = 0; iy < 4; iy++)
                {
                    for (ix = 0; ix < 4; ix++)
                    {
                        fpPixel curVal;

                        GetTexel((fpImage *)lpSrc->lpSurface, lpSrc->dwWidth, lpSrc->dwHeight, x + ix, y + iy, err,
                                 curVal);
                        if (options->bRGBE)
                        {
                            fpPixel rgbe;

                            cnv.FloatToRGBE(rgbe, curVal);
                            curVal = rgbe;
                        }

                        if (err == 0)
                        {
                            int i;
                            double *pChannel;

                            index[colorIndex++] = block.n;
                            pChannel = block.colors[block.n++];
                            if (options->bDXT5NormalMap)
                            {
                                *pChannel++ = curVal.g;
                                *pChannel++ = curVal.g;
                                *pChannel++ = curVal.g;
                            }
                            else
                            {
                                *pChannel++ = curVal.r;
                                *pChannel++ = curVal.g;
                                *pChannel++ = curVal.b;
                            }
                        }
                        else
                            index[colorIndex++] = -1;
                    }
                }
                break;

            case kDXT1a:
                colorIndex = 0;
                for (int iy = 0; iy < 4; iy++)
                {
                    for (ix = 0; ix < 4; ix++)
                    {
                        fpPixel curVal;

                        GetTexel((fpImage *)lpSrc->lpSurface, lpSrc->dwWidth, lpSrc->dwHeight, x + ix, y + iy, err,
                                 curVal);
                        if (err == 0)
                        {
                            int i;
                            double *pChannel;

                            if (curVal.a > alphaRefFloat)
                            {
                                index[colorIndex++] = block.n;
                                pChannel = block.colors[block.n++];
                                *pChannel++ = curVal.r;
                                *pChannel++ = curVal.g;
                                *pChannel++ = curVal.b;
                            }
                            else
                            {
                                block.bTransparent = true;
                                index[colorIndex++] = -1;
                            }
                        }
                        else
                            index[colorIndex++] = -1;
                    }
                }
                break;

            default:
                _ASSERTE(0);
                break;
            }

            switch (dwEncodeType)
            {
            case kDXT1:
            case kDXT1a:
                break;

            case kDXT3:
                for (int iy = 0; iy < 4; iy++)
                {
                    unsigned short val = 0;
                    int ix;

                    for (ix = 0; ix < 4; ix++)
                    {
                        fpPixel curVal;
                        int A;

                        GetTexel((fpImage *)lpSrc->lpSurface, lpSrc->dwWidth, lpSrc->dwHeight, x + ix, y + iy, err,
                                 curVal);
                        if (options->bRGBE)
                            A = cnv.FloatToRGBE_DXT3Alpha(curVal);
                        else
                        {
                            A = (int)(curVal.a * 15.0 + 0.5);
                            if (A > 15)
                                A = 15;
                            if (A < 0)
                                A = 0;
                        }

                        if (err == 0)
                            val = (val >> 4) | (A << 12);
                        else
                            val >>= 4;

                        *(unsigned short *)lpDstBuf = val;
                    }
                    lpDstBuf += 2;
                }
                break;

            case kDXT5:
                {
                    AlphaBlock a;
                    unsigned int val = 0;
                    int iy, ix, kk;

                    a.n = 0;
                    alphaIndex = 0;
                    for (iy = 0; iy < 4; iy++)
                    {
                        for (ix = 0; ix < 4; ix++)
                        {
                            fpPixel curVal;
                            float A;

                            GetTexel((fpImage *)lpSrc->lpSurface, lpSrc->dwWidth, lpSrc->dwHeight, x + ix, y + iy,
                                     err, curVal);
                            if (options->bRGBE)
                                A = cnv.FloatToRGBE_Alpha(curVal);
                            else
                                A = curVal.a;

                            if (err == 0)
                            {
                                index[alphaIndex++] = a.n;
                                if (options->bDXT5NormalMap)
                                    a.alpha[a.n++] = curVal.r;
                                else
                                    a.alpha[a.n++] = A;
                            }
                            else
                                index[alphaIndex++] = -1;
                        }
                    }

                    a.enforceZero = 0;
                    a.enforceOne = 0;
                    if (a.n == 0)
                    {
                        a.endPoint[0] = a.endPoint[1] = 0;
                        for (int k = 0; k < 16; k++)
                            _ASSERTE(index[k] == -1);
                    }
                    else
                    {
                        a.quality = options->quality;
                        CodeAlphaBlock(&a);
                    }

                    if (a.endPoint[0] == a.endPoint[1])
                    {
                        a.endPoint[1]++;
                        for (int k = 0; k < a.n; k++)
                            a.index[k] = 0;
                        a.level = 6;
                    }

                    if ((a.endPoint[0] > a.endPoint[1]) == (a.level == 6))
                    {
                        int sw = a.endPoint[0];
                        a.endPoint[0] = a.endPoint[1];
                        a.endPoint[1] = sw;
                        bSwapped = 1;
                    }
                    else
                        bSwapped = 0;

                    for (int k = 0; k < 2; k++)
                    {
                        if (a.endPoint[k] > 255)
                            a.endPoint[k] = 255;
                        if (a.endPoint[k] < 0)
                            a.endPoint[k] = 0;
                        *lpDstBuf = a.endPoint[k];
                        lpDstBuf++;
                    }

                    memset(lpDstBuf, 0, 6);
                    val = 0;
                    kk = 0;
                    for (iy = 0; iy < 4; iy++)
                    {
                        for (ix = 0; ix < 4; ix++)
                        {
                            val >>= 3;
                            if (index[kk] >= 0)
                            {
                                int curIndex = a.index[index[kk]];

                                _ASSERTE(curIndex >= 0 && curIndex <= 7);
                                if (bSwapped)
                                {
                                    if (a.level == 8)
                                        curIndex = (curIndex > 1) ? (9 - curIndex) : (curIndex == 0);
                                    else if (a.level == 6)
                                        curIndex = (curIndex > 5) ? curIndex : ((curIndex > 1) ? (7 - curIndex) : (curIndex == 0));
                                }
                                _ASSERTE(curIndex >= 0 && curIndex <= 7);
                                val |= (curIndex << 21);
                            }
                            kk++;
                        }

                        if (iy & 1)
                        {
                            *(unsigned int *)lpDstBuf |= val;
                            lpDstBuf += 3;
                            val = 0;
                        }
                    }
                }
                break;
            }

            if (dwEncodeType == kDXT3 || dwEncodeType == kDXT5)
                block.bForceFourColors = true;
            else
                block.bForceFourColors = options->bForceDXT1FourColors;

            if (block.n == 0)
            {
                for (int k = 0; k < 2; k++)
                {
                    block.endPoint[k][2] = 0;
                    block.endPoint[k][1] = 0;
                    block.endPoint[k][0] = 0;
                }
                for (int k = 0; k < 16; k++)
                    _ASSERTE(index[k] == -1);
            }
            else
            {
                switch (options->weightType)
                {
                case kObjectSpaceNormalMapWeighting:
                    {
                        double len;

                        block.weight[0] = 0;
                        block.weight[1] = 0;
                        block.weight[2] = 0;
                        for (int i = 0; i < block.n; i++)
                        {
                            double x, y, z;

                            if (index[i] == -1)
                                continue;

                            x = block.colors[i][0] * 2 - 1;
                            y = block.colors[i][1] * 2 - 1;
                            z = block.colors[i][2] * 2 - 1;
                            block.weight[0] += x;
                            block.weight[1] += y;
                            block.weight[2] += z;
                        }

                        len = sqrt(block.weight[0] * block.weight[0] + block.weight[1] * block.weight[1] +
                                   block.weight[2] * block.weight[2]);
                        block.weight[0] /= len;
                        block.weight[1] /= len;
                        block.weight[2] /= len;
                        block.weight[0] = fabs(block.weight[0]);
                        block.weight[1] = fabs(block.weight[1]);
                        block.weight[2] = fabs(block.weight[2]);

                        if (block.weight[0] >= block.weight[1] && block.weight[0] >= block.weight[2])
                        {
                            if (block.weight[1] >= block.weight[2])
                            {
                                block.weight[0] = 0.5;
                                block.weight[1] = 0.3;
                                block.weight[2] = 0.2;
                            }
                            else
                            {
                                block.weight[0] = 0.5;
                                block.weight[2] = 0.3;
                                block.weight[1] = 0.2;
                            }
                        }
                        else if (block.weight[1] >= block.weight[0] && block.weight[1] >= block.weight[2])
                        {
                            if (block.weight[0] >= block.weight[2])
                            {
                                block.weight[1] = 0.5;
                                block.weight[0] = 0.3;
                                block.weight[2] = 0.2;
                            }
                            else
                            {
                                block.weight[1] = 0.5;
                                block.weight[2] = 0.3;
                                block.weight[0] = 0.2;
                            }
                        }
                        else
                        {
                            if (block.weight[0] >= block.weight[1])
                            {
                                block.weight[2] = 0.5;
                                block.weight[0] = 0.3;
                                block.weight[1] = 0.2;
                            }
                            else
                            {
                                block.weight[2] = 0.5;
                                block.weight[1] = 0.3;
                                block.weight[0] = 0.2;
                            }
                        }

                        if (block.weight[0] < 0.01)
                            block.weight[0] = 0.01;
                        if (block.weight[1] < 0.01)
                            block.weight[1] = 0.01;
                        if (block.weight[2] < 0.01)
                            block.weight[2] = 0.01;
                    }
                    break;
                }

                block.quality = options->quality;
                CodeRGBBlock(&block);
            }

            if (dwEncodeType == kDXT5 || dwEncodeType == kDXT3)
                _ASSERTE(block.nColors == 4);

            for (int k = 0; k < 2; k++)
            {
                _ASSERTE(block.endPoint[k][0] >= 0 && block.endPoint[k][0] <= 31);
                _ASSERTE(block.endPoint[k][1] >= 0 && block.endPoint[k][1] <= 63);
                _ASSERTE(block.endPoint[k][2] >= 0 && block.endPoint[k][2] <= 31);
                endPt[k] = (block.endPoint[k][0] << 11) | (block.endPoint[k][1] << 5) | block.endPoint[k][2];
            }

            if (endPt[0] == endPt[1])
            {
                if (dwEncodeType == kDXT1a)
                {
                    endPt[1]++;
                    for (int k = 0; k < block.n; k++)
                        block.index[k] = 0;
                    block.nColors = 3;
                }
                else
                {
                    endPt[0]++;
                    for (int k = 0; k < block.n; k++)
                        block.index[k] = 1;
                }
            }

            if ((endPt[0] > endPt[1]) == (block.nColors == 3))
            {
                unsigned short sw = endPt[0];
                endPt[0] = endPt[1];
                endPt[1] = sw;
                bSwapped = 1;
            }
            else
                bSwapped = 0;

            for (int k = 0; k < 2; k++, lpDstBuf += 2)
                *(unsigned short *)lpDstBuf = endPt[k];

            if (lpSrc->dwHeight < 4 || lpSrc->dwWidth < 4)
            {
                int h = lpSrc->dwHeight;
                int w = lpSrc->dwWidth;

                if (h > 4)
                    h = 4;
                if (w > 4)
                    w = 4;

                switch ((h << 4) | w)
                {
                case 0x42:
                    index[3] = index[2] = index[1];
                    index[7] = index[6] = index[5];
                    index[11] = index[10] = index[9];
                    index[15] = index[14] = index[13];
                    break;
                case 0x41:
                    index[3] = index[2] = index[1] = index[0];
                    index[7] = index[6] = index[5] = index[4];
                    index[11] = index[10] = index[9] = index[8];
                    index[15] = index[14] = index[13] = index[12];
                    break;
                case 0x24:
                    index[12] = index[8] = index[4];
                    index[13] = index[9] = index[5];
                    index[14] = index[10] = index[6];
                    index[15] = index[11] = index[7];
                    break;
                case 0x22:
                    index[3] = index[2] = index[1];
                    index[7] = index[6] = index[5];
                    index[11] = index[10] = index[5];
                    index[14] = index[15] = index[5];
                    index[12] = index[8] = index[4];
                    break;
                case 0x21:
                    index[3] = index[2] = index[1] = index[0];
                    index[7] = index[6] = index[5] = index[4];
                    index[8] = index[9] = index[10] = index[11] = index[4];
                    index[12] = index[13] = index[14] = index[15] = index[4];
                    break;
                case 0x14:
                    index[12] = index[8] = index[4] = index[0];
                    index[13] = index[9] = index[5] = index[1];
                    index[14] = index[10] = index[6] = index[2];
                    index[15] = index[11] = index[7] = index[3];
                    break;
                case 0x12:
                    index[4] = index[8] = index[12] = index[0];
                    index[5] = index[9] = index[13] = index[1];
                    index[2] = index[6] = index[10] = index[14] = index[1];
                    index[3] = index[7] = index[11] = index[15] = index[1];
                    break;
                case 0x11:
                    index[3] = index[2] = index[1] = index[0];
                    index[7] = index[6] = index[5] = index[0];
                    index[11] = index[10] = index[9] = index[0];
                    index[15] = index[14] = index[13] = index[10];
                    break;
                }
            }

            for (int k = 15; k >= 0; k--)
            {
                dwIndex <<= 2;
                if (index[k] < 0)
                    dwIndex |= 3;
                else
                {
                    _ASSERTE(block.index[index[k]] >= 0 && block.index[index[k]] < block.nColors);
                    dwIndex |= block.index[index[k]];
                    if (bSwapped)
                    {
                        if (block.nColors == 4)
                            dwIndex ^= 1;
                        else
                            dwIndex ^= ((dwIndex & 2) >> 1) ^ 1;
                    }
                }
            }

            *(unsigned int *)lpDstBuf = dwIndex;
            lpDstBuf += 4;
        }
    }
}
