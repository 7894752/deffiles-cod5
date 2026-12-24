/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source reconstruction of fpReadDXT.obj.
 * Reconstructed from the /Od twin in the public 7.83 debug library with the June 2005 stack palette
 * (PALETTEENTRY palette[256]) passed into DXTCdecode.
 */

#include <assert.h>
#include <crtdbg.h>
#include <math.h>
#include <string.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "dds.h"

#include <dxtlib/dxtlib.h>
#include <ddraw.h>
#include <d3d9types.h>
#include <dds/nvdxt_options.h>
#include <dds/ConvertColor.h>

#ifndef D3DFMT_R16F
#define D3DFMT_R16F ((D3DFORMAT)111)
#endif
#ifndef D3DFMT_A16B16G16R16F
#define D3DFMT_A16B16G16R16F ((D3DFORMAT)113)
#endif
#ifndef D3DFMT_R32F
#define D3DFMT_R32F ((D3DFORMAT)114)
#endif
#ifndef D3DFMT_A32B32G32R32F
#define D3DFMT_A32B32G32R32F ((D3DFORMAT)116)
#endif
#ifndef D3DFMT_CxV8U8
#define D3DFMT_CxV8U8 ((D3DFORMAT)117)
#endif

inline int calcMaxMipmap(int w, int h)
{
    int n = 0;
    int count = 0;

    count = w > h ? w : h;
    while (count)
    {
        n++;
        count >>= 1;
    }
    return n;
}

D3DFORMAT nvDXTCompression::readDXTC(fpImage &outputImage,
                                     long (*fileReadRoutine)(size_t count, void *buffer, void *userData),
                                     int readMIPMapCount, void *userData)
{
    int totalWidth;
    int nfaces = 1;
    int bCubeMap;
    int volumeDepth;
    bool bIsCompressed;
    unsigned long dwMagic;
    int xOffset;
    unsigned int maxMipMapCount = 0;
    unsigned int dwMipMapCount = 0;
    int depth = 0;
    D3DFORMAT format;
    bool bHasAlphaLocal;
    int paletteSize;
    DDS_HEADER ddsd;
    PALETTEENTRY palette[256];

    fileReadRoutine(4, &dwMagic, userData);
    if (dwMagic != MAKEFOURCC('D', 'D', 'S', ' '))
        return D3DFMT_UNKNOWN;

    memset(&ddsd, 0, sizeof(ddsd));
    fileReadRoutine(sizeof(ddsd), &ddsd, userData);

    if ((ddsd.dwFlags & DDSD_MIPMAPCOUNT) && ddsd.dwMipMapCount > 0)
    {
        maxMipMapCount = calcMaxMipmap(ddsd.dwWidth, ddsd.dwHeight);
        dwMipMapCount = ddsd.dwMipMapCount;
        if (readMIPMapCount == 0)
        {
            readMIPMapCount = maxMipMapCount < dwMipMapCount ? maxMipMapCount : dwMipMapCount;
        }
        else
        {
            int n = maxMipMapCount < dwMipMapCount ? maxMipMapCount : dwMipMapCount;
            readMIPMapCount = n < readMIPMapCount ? n : readMIPMapCount;
        }
    }
    else
    {
        dwMipMapCount = 1;
        maxMipMapCount = 1;
        readMIPMapCount = 1;
    }

    bCubeMap = ddsd.ddsCaps.dwCaps2 & DDS_CUBEMAP_ALLFACES;
    if (bCubeMap)
        nfaces = 6;

    if (ddsd.dwFlags & DDSD_DEPTH)
    {
        volumeDepth = ddsd.dwDepth;
        nfaces = volumeDepth;
        depth = volumeDepth;
    }
    else
    {
        volumeDepth = 0;
    }

    bHasAlphaLocal = true;
    paletteSize = 0;
    bIsCompressed = false;

    if (ddsd.ddpfPixelFormat.dwFourCC)
    {
        format = (D3DFORMAT)ddsd.ddpfPixelFormat.dwFourCC;
        switch (ddsd.ddpfPixelFormat.dwFourCC)
        {
        case D3DFMT_DXT1:
        case D3DFMT_DXT2:
        case D3DFMT_DXT3:
        case D3DFMT_DXT4:
        case D3DFMT_DXT5:
            bIsCompressed = true;
            break;
        }
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == (DDPF_RGB | DDPF_ALPHAPIXELS) &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 32 &&
             ddsd.ddpfPixelFormat.dwRGBAlphaBitMask == 0xff000000)
    {
        format = D3DFMT_A8R8G8B8;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 24)
    {
        format = D3DFMT_R8G8B8;
        bHasAlphaLocal = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 32)
    {
        format = D3DFMT_X8R8G8B8;
        bHasAlphaLocal = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwGBitMask == 0x3e0)
    {
        format = D3DFMT_X1R5G5B5;
        bHasAlphaLocal = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwGBitMask == 0x7e0)
    {
        format = D3DFMT_R5G6B5;
        bHasAlphaLocal = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == (DDPF_RGB | DDPF_ALPHAPIXELS) &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwRGBAlphaBitMask == 0x8000)
    {
        format = D3DFMT_A1R5G5B5;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == (DDPF_RGB | DDPF_ALPHAPIXELS) &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwRGBAlphaBitMask == 0xf000)
    {
        format = D3DFMT_A4R4G4B4;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_PALETTEINDEXED8)
    {
        format = D3DFMT_P8;
        bHasAlphaLocal = true;
        paletteSize = 256;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_PALETTEINDEXED4)
    {
        format = D3DFMT_P8;
        bHasAlphaLocal = true;
        paletteSize = 16;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_BUMPDUDV)
    {
        format = D3DFMT_V8U8;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_ALPHA)
    {
        format = D3DFMT_A8;
        bHasAlphaLocal = true;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == (DDPF_LUMINANCE | DDPF_ALPHAPIXELS))
    {
        format = D3DFMT_A8L8;
        bHasAlphaLocal = true;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_LUMINANCE)
    {
        format = D3DFMT_L8;
        bHasAlphaLocal = false;
    }
    else
    {
        return D3DFMT_UNKNOWN;
    }

    if (readMIPMapCount == 1)
        totalWidth = ddsd.dwWidth * nfaces;
    else
        totalWidth = ddsd.dwWidth * 2 * nfaces;

    outputImage.resize(totalWidth, ddsd.dwHeight);
    outputImage.SetToZero();

    xOffset = 0;
    bHasAlpha = false;
    bAlphaBorder = false;

    if (volumeDepth == 0)
    {
        for (int face = 0; face < nfaces; face++)
        {
            unsigned int mip;
            int w, h;
            for (mip = 0, w = ddsd.dwWidth, h = ddsd.dwHeight; mip < dwMipMapCount; mip++, w = NextMip(w), h = NextMip(h))
            {
                unsigned int size;
                switch (format)
                {
                case D3DFMT_DXT1:
                    size = GetMipByteSize(w, h, kDXT1);
                    break;
                case D3DFMT_DXT2:
                    size = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT3:
                    size = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT4:
                    size = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_DXT5:
                    size = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_A8R8G8B8:
                    size = w * h * 4;
                    break;
                case D3DFMT_X8R8G8B8:
                    size = w * h * 4;
                    break;
                case D3DFMT_Q8W8V8U8:
                    size = w * h * 4;
                    break;
                case D3DFMT_R8G8B8:
                    size = w * h * 3;
                    break;
                case D3DFMT_R5G6B5:
                    size = w * h * 2;
                    break;
                case D3DFMT_X1R5G5B5:
                    size = w * h * 2;
                    break;
                case D3DFMT_A1R5G5B5:
                    size = w * h * 2;
                    break;
                case D3DFMT_A4R4G4B4:
                    size = w * h * 2;
                    break;
                case D3DFMT_P8:
                    size = w * h;
                    if (paletteSize == 16)
                        size >>= 1;
                    if (mip == 0)
                        size += paletteSize * 4;
                    break;
                case D3DFMT_V8U8:
                    size = w * h * 2;
                    break;
                case D3DFMT_CxV8U8:
                    size = w * h * 2;
                    break;
                case D3DFMT_A8:
                    size = w * h;
                    break;
                case D3DFMT_A8L8:
                    size = w * h * 2;
                    break;
                case D3DFMT_L8:
                    size = w * h;
                    break;
                case D3DFMT_R32F:
                    size = w * h * 4;
                    break;
                case D3DFMT_A32B32G32R32F:
                    size = w * h * 16;
                    break;
                case D3DFMT_A16B16G16R16F:
                    size = w * h * 8;
                    break;
                case D3DFMT_R16F:
                    size = w * h * 2;
                    break;
                }

                unsigned char *pMem = new unsigned char[size];
                assert(pMem != 0);
                fileReadRoutine(size, pMem, userData);

                if ((int)mip >= readMIPMapCount)
                {
                    delete[] pMem;
                    pMem = 0;
                    continue;
                }

                DDS_HEADER descIn;
                memset(&descIn, 0, sizeof(descIn));
                descIn.dwSize = sizeof(descIn);
                descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
                descIn.dwWidth = w;
                descIn.dwHeight = h;

                if (format == D3DFMT_P8 && mip == 0)
                {
                    memcpy(palette, pMem, paletteSize * 4);
                    descIn.lpSurface = pMem + paletteSize * 4;
                }
                else
                {
                    descIn.lpSurface = pMem;
                }

                if (!bIsCompressed)
                {
                    memcpy(&descIn.ddpfPixelFormat, &ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
                }
                else
                {
                    descIn.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
                    descIn.ddpfPixelFormat.dwFourCC = 0xdeadbabe;
                    descIn.ddpfPixelFormat.dwRGBBitCount = ddsd.ddpfPixelFormat.dwRGBBitCount;
                }

                fpImage tempImage;
                DXTCdecode(&descIn, tempImage, format, paletteSize, palette);

                for (unsigned int y = 0; y < tempImage.height(); y++)
                {
                    for (unsigned int x = 0; x < tempImage.width(); x++)
                    {
                        fpPixel &src = tempImage(y, x);
                        fpPixel &dst = outputImage(y, x + xOffset);
                        dst = src;
                    }
                }

                xOffset += w;
                delete[] pMem;
                pMem = 0;
            }
        }
    }

    return format;
}

void nvDXTCompression::DXTCdecode(DDS_HEADER *lpSrc, fpImage &dstImage, D3DFORMAT format, int paletteSize,
                                  PALETTEENTRY *palette)
{
    _ASSERTE(lpSrc != NULL);
    _ASSERTE(lpSrc->dwSize = sizeof(DDS_HEADER));
    _ASSERTE((lpSrc->dwFlags & (DDSD_WIDTH | DDSD_HEIGHT | DDSD_LPSURFACE | DDSD_PIXELFORMAT)) ==
             (DDSD_WIDTH | DDSD_HEIGHT | DDSD_LPSURFACE | DDSD_PIXELFORMAT));

    dstImage.resize(lpSrc->dwWidth, lpSrc->dwHeight);
    unsigned char *lpSrcBuf = (unsigned char *)lpSrc->lpSurface;
    int y;

    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
        {
            unsigned char *p = lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    fpPixel &pix = dstImage(y, x);
                    pix.b = nvColorConvert::UnsignedToFloat(*p++);
                    pix.g = nvColorConvert::UnsignedToFloat(*p++);
                    pix.r = nvColorConvert::UnsignedToFloat(*p++);
                    pix.a = nvColorConvert::UnsignedToFloat(*p++);
                }
            }
        }
        return;

    case D3DFMT_Q8W8V8U8:
        {
            char *p = (char *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    fpPixel &pix = dstImage(y, x);
                    pix.r = nvColorConvert::SignedToFloat(*p++);
                    pix.g = nvColorConvert::SignedToFloat(*p++);
                    pix.b = nvColorConvert::SignedToFloat(*p++);
                    pix.a = nvColorConvert::SignedToFloat(*p++);
                }
            }
        }
        return;

    case D3DFMT_V8U8:
        {
            char *p = (char *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    fpPixel &pix = dstImage(y, x);
                    pix.r = nvColorConvert::SignedToFloat(*p++);
                    pix.g = nvColorConvert::SignedToFloat(*p++);
                    pix.b = 1.0f;
                    pix.a = 0.0f;
                }
            }
        }
        return;

    case D3DFMT_CxV8U8:
        {
            char *p = (char *)lpSrcBuf;
            for (int iy = 0; iy < (int)lpSrc->dwHeight; iy++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    float u = nvColorConvert::SignedToFloat(*p++);
                    float v = nvColorConvert::SignedToFloat(*p++);
                    float u2 = u * u;
                    float v2 = v * v;
                    float w2 = 1.0f - (u2 + v2);
                    if (w2 < 0.0f)
                        w2 = 0.0f;
                    float w = sqrt(w2);
                    fpPixel &pix = dstImage(iy, x);
                    pix.r = u;
                    pix.g = v;
                    pix.b = w;
                    pix.a = 0.0f;
                }
            }
        }
        return;

    case D3DFMT_R8G8B8:
        {
            unsigned char *p = lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    fpPixel &pix = dstImage(y, x);
                    pix.b = nvColorConvert::UnsignedToFloat(*p++);
                    pix.g = nvColorConvert::UnsignedToFloat(*p++);
                    pix.r = nvColorConvert::UnsignedToFloat(*p++);
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_R5G6B5:
        {
            unsigned short *p = (unsigned short *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    unsigned int v = *p++;
                    int r = (unsigned char)(((v & 0xf800) >> 8) | ((v >> 13) & 7));
                    int g = (unsigned char)(((v & 0x7e0) >> 3) | ((v >> 9) & 3));
                    int b = (unsigned char)(((v & 0x1f) << 3) | ((v >> 2) & 7));
                    fpPixel &pix = dstImage(y, x);
                    pix.r = nvColorConvert::UnsignedToFloat(r);
                    pix.g = nvColorConvert::UnsignedToFloat(g);
                    pix.b = nvColorConvert::UnsignedToFloat(b);
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_A1R5G5B5:
        {
            unsigned short *p = (unsigned short *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    unsigned int v = *p++;
                    int r = (unsigned char)(((v & 0x7c00) >> 7) | ((v >> 12) & 7));
                    int g = (unsigned char)(((v & 0x3e0) >> 2) | ((v >> 7) & 7));
                    int b = (unsigned char)(((v & 0x1f) << 3) | ((v >> 2) & 7));
                    fpPixel &pix = dstImage(y, x);
                    pix.r = nvColorConvert::UnsignedToFloat(r);
                    pix.g = nvColorConvert::UnsignedToFloat(g);
                    pix.b = nvColorConvert::UnsignedToFloat(b);
                    if (v & 0x8000)
                        pix.a = 1.0f;
                    else
                        pix.a = 0.0f;
                }
            }
        }
        return;

    case D3DFMT_X1R5G5B5:
        {
            unsigned short *p = (unsigned short *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    unsigned int v = *p++;
                    fpPixel &pix = dstImage(y, x);
                    int r = (unsigned char)(((v & 0x7c00) >> 7) | ((v >> 12) & 7));
                    int g = (unsigned char)(((v & 0x3e0) >> 2) | ((v >> 7) & 7));
                    int b = (unsigned char)(((v & 0x1f) << 3) | ((v >> 2) & 7));
                    pix.r = nvColorConvert::UnsignedToFloat(r);
                    pix.g = nvColorConvert::UnsignedToFloat(g);
                    pix.b = nvColorConvert::UnsignedToFloat(b);
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_A4R4G4B4:
        {
            unsigned short *p = (unsigned short *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    unsigned int v = *p++;
                    int r = (unsigned char)(((v & 0xf00) >> 4) | ((v >> 8) & 0xf));
                    int g = (unsigned char)((v & 0xf0) | ((v >> 4) & 0xf));
                    int b = (unsigned char)(((v & 0xf) << 4) | (v & 0xf));
                    int a = (unsigned char)(((v & 0xf000) >> 8) | ((v >> 12) & 0xf));
                    fpPixel &pix = dstImage(y, x);
                    pix.r = nvColorConvert::UnsignedToFloat(r);
                    pix.g = nvColorConvert::UnsignedToFloat(g);
                    pix.b = nvColorConvert::UnsignedToFloat(b);
                    pix.a = nvColorConvert::UnsignedToFloat(a);
                }
            }
        }
        return;

    case D3DFMT_P8:
        {
            if (paletteSize == 256)
            {
                unsigned char *p = lpSrcBuf;
                for (y = 0; y < (int)lpSrc->dwHeight; y++)
                {
                    for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                    {
                        int idx = *p++;
                        PALETTEENTRY *pe = &palette[idx];
                        int r = pe->peRed;
                        int g = pe->peGreen;
                        int b = pe->peBlue;
                        int a = pe->peFlags;
                        fpPixel &pix = dstImage(y, x);
                        pix.r = nvColorConvert::UnsignedToFloat(r);
                        pix.g = nvColorConvert::UnsignedToFloat(g);
                        pix.b = nvColorConvert::UnsignedToFloat(b);
                        pix.a = nvColorConvert::UnsignedToFloat(a);
                    }
                }
            }
            else
            {
                unsigned char *p = lpSrcBuf;
                for (y = 0; y < (int)lpSrc->dwHeight; y++)
                {
                    for (unsigned int x = 0; x < lpSrc->dwWidth; x += 2)
                    {
                        int val = *p++;
                        int idx0 = val & 0xf;
                        PALETTEENTRY *pe0 = &palette[idx0];
                        int r = pe0->peRed;
                        int g = pe0->peGreen;
                        int b = pe0->peBlue;
                        int a = pe0->peFlags;
                        fpPixel &pix0 = dstImage(y, x);
                        pix0.r = nvColorConvert::UnsignedToFloat(r);
                        pix0.g = nvColorConvert::UnsignedToFloat(g);
                        pix0.b = nvColorConvert::UnsignedToFloat(b);
                        pix0.a = nvColorConvert::UnsignedToFloat(a);

                        int idx1 = (val >> 4) & 0xf;
                        PALETTEENTRY *pe1 = &palette[idx1];
                        r = pe1->peRed;
                        g = pe1->peGreen;
                        b = pe1->peBlue;
                        a = pe1->peFlags;
                        fpPixel &pix1 = dstImage(y, x + 1);
                        pix1.r = nvColorConvert::UnsignedToFloat(r);
                        pix1.g = nvColorConvert::UnsignedToFloat(g);
                        pix1.b = nvColorConvert::UnsignedToFloat(b);
                        pix1.a = nvColorConvert::UnsignedToFloat(a);
                    }
                }
            }
        }
        return;

    case D3DFMT_A8:
        {
            char *p = (char *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    fpPixel &pix = dstImage(y, x);
                    pix.b = 0.0f;
                    pix.g = 0.0f;
                    pix.r = 0.0f;
                    pix.a = nvColorConvert::UnsignedToFloat(*p++);
                }
            }
        }
        return;

    case D3DFMT_A8L8:
        {
            char *p = (char *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    int l = *p++;
                    int a = *p++;
                    fpPixel &pix = dstImage(y, x);
                    pix.b = nvColorConvert::UnsignedToFloat(l);
                    pix.g = nvColorConvert::UnsignedToFloat(l);
                    pix.r = nvColorConvert::UnsignedToFloat(l);
                    pix.a = nvColorConvert::UnsignedToFloat(a);
                }
            }
        }
        return;

    case D3DFMT_L8:
        {
            char *p = (char *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    int l = *p++;
                    fpPixel &pix = dstImage(y, x);
                    pix.b = nvColorConvert::UnsignedToFloat(l);
                    pix.g = nvColorConvert::UnsignedToFloat(l);
                    pix.r = nvColorConvert::UnsignedToFloat(l);
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_R32F:
        {
            float *p = (float *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    float r = *p++;
                    fpPixel &pix = dstImage(y, x);
                    pix.r = r;
                    pix.g = r;
                    pix.b = r;
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_R16F:
        {
            nvhalf *p = (nvhalf *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    float r = nvColorConvert::HalfToFloat(*p++);
                    fpPixel &pix = dstImage(y, x);
                    pix.r = r;
                    pix.g = r;
                    pix.b = r;
                    pix.a = 1.0f;
                }
            }
        }
        return;

    case D3DFMT_A16B16G16R16F:
        {
            nvhalf *p = (nvhalf *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    float r = nvColorConvert::HalfToFloat(p[0]);
                    float g = nvColorConvert::HalfToFloat(p[1]);
                    float b = nvColorConvert::HalfToFloat(p[2]);
                    float a = nvColorConvert::HalfToFloat(p[3]);
                    fpPixel &pix = dstImage(y, x);
                    pix.r = r;
                    pix.g = g;
                    pix.b = b;
                    pix.a = a;
                    p += 4;
                }
            }
        }
        return;

    case D3DFMT_A32B32G32R32F:
        {
            float *p = (float *)lpSrcBuf;
            for (y = 0; y < (int)lpSrc->dwHeight; y++)
            {
                for (unsigned int x = 0; x < lpSrc->dwWidth; x++)
                {
                    float r = p[0];
                    float g = p[1];
                    float b = p[2];
                    float a = p[3];
                    fpPixel &pix = dstImage(y, x);
                    pix.r = r;
                    pix.g = g;
                    pix.b = b;
                    pix.a = a;
                    p += 4;
                }
            }
        }
        return;
    }

    for (y = 0; y < (int)lpSrc->dwHeight; y += 4)
    {
        int yBlock = (lpSrc->dwHeight - y < 4) ? (lpSrc->dwHeight - y) : 4;
        for (int x = 0; x < (int)lpSrc->dwWidth; x += 4)
        {
            fpPixel colors[8];
            int xBlock = (lpSrc->dwWidth - x < 4) ? (lpSrc->dwWidth - x) : 4;
            int iy, ix;

            switch (format)
            {
            case D3DFMT_DXT2:
            case D3DFMT_DXT3:
                for (iy = 0; iy < 4; iy++)
                {
                    unsigned short alphaRow = *(unsigned short *)lpSrcBuf;
                    lpSrcBuf += 2;
                    if (iy < yBlock)
                    {
                        for (ix = 0; ix < 4; ix++, alphaRow >>= 4)
                        {
                            fpPixel &pix = dstImage(y + iy, x + ix);
                            if (ix < xBlock)
                                pix.a = (alphaRow & 0xf) / 15.0f;
                        }
                    }
                }
                break;

            case D3DFMT_DXT4:
            case D3DFMT_DXT5:
                {
                    decodeAlpha(lpSrcBuf, colors);
                    lpSrcBuf += 2;
                    unsigned int bits = *(unsigned int *)lpSrcBuf;
                    for (iy = 0; iy < 4; iy++)
                    {
                        if (iy == 2)
                            bits = *(unsigned int *)(lpSrcBuf + 3);
                        if (iy < yBlock)
                        {
                            for (ix = 0; ix < 4; ix++, bits >>= 3)
                            {
                                fpPixel &pix = dstImage(y + iy, x + ix);
                                if (ix < xBlock)
                                    pix.a = colors[bits & 7].a;
                            }
                        }
                    }
                    lpSrcBuf += 6;
                }
                break;
            }

            bTransparent = false;
            decodeRGB((unsigned short *)lpSrcBuf, colors);
            lpSrcBuf += 4;

            for (iy = 0; iy < 4; iy++)
            {
                unsigned char bits = *lpSrcBuf++;
                if (iy < yBlock)
                {
                    for (ix = 0; ix < 4; ix++, bits >>= 2)
                    {
                        if (ix < xBlock)
                        {
                            fpPixel &pix = dstImage(y + iy, x + ix);
                            if (format == D3DFMT_DXT1)
                            {
                                pix = colors[bits & 3];
                                if (bTransparent && (bits & 3) == 3)
                                    bAlphaBorder = true;
                            }
                            else
                            {
                                pix.r = colors[bits & 3].r;
                                pix.g = colors[bits & 3].g;
                                pix.b = colors[bits & 3].b;
                            }
                        }
                    }
                }
            }
        }
    }
}
