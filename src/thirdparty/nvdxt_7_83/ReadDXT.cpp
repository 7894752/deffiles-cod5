/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - ReadDXT.cpp reconstruction.
 * Not called by the converters; present in the public library object.
 */
#include <windows.h>
#include <d3d9types.h>
#include <math.h>
#include <assert.h>
#include <string.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "dds_reader_common.h"

void nvDXTCompression::DXTCdecode(DDS_HEADER *ddsdIn, DDS_HEADER *ddsdOut, void *pDest, int depth,
                                  D3DFORMAT format, int paletteSize, PALETTEENTRY *palette)
{
    assert(ddsdIn != 0);
    assert(ddsdIn->dwSize == sizeof(DDS_HEADER));
    assert(ddsdOut != 0);
    assert(ddsdOut->dwSize == sizeof(DDS_HEADER));
    assert((ddsdIn->dwFlags & DDSD_LPSURFACE) && (ddsdIn->lpSurface != 0));
    assert(pDest != 0);

    ddsdOut->dwFlags = DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
    ddsdOut->dwWidth = ddsdIn->dwWidth;
    ddsdOut->dwHeight = ddsdIn->dwHeight;
    ddsdOut->lpSurface = pDest;

    switch (depth)
    {
    case 8:
        ddsdOut->lPitch = ddsdIn->dwWidth * 4;
        break;
    case 16:
        ddsdOut->lPitch = ddsdIn->dwWidth * 8;
        break;
    case 32:
        ddsdOut->lPitch = ddsdIn->dwWidth * 16;
        break;
    }

    ddsdOut->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    ddsdOut->ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
    ddsdOut->ddpfPixelFormat.dwRGBBitCount = 32;
    ddsdOut->ddpfPixelFormat.dwRBitMask = 0x00ff0000;
    ddsdOut->ddpfPixelFormat.dwGBitMask = 0x0000ff00;
    ddsdOut->ddpfPixelFormat.dwBBitMask = 0x000000ff;
    ddsdOut->ddpfPixelFormat.dwRGBAlphaBitMask = 0xff000000;

    int y;
    unsigned char *src = (unsigned char *)ddsdIn->lpSurface;
    unsigned int *dst = (unsigned int *)ddsdOut->lpSurface;
    nvColorConvert cnv;

    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                d[2] = *s++;
                d[1] = *s++;
                d[0] = *s++;
                d[3] = *s++;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_Q8W8V8U8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                d[0] = *s++;
                d[1] = *s++;
                d[2] = *s++;
                d[3] = *s++;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_V8U8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int u = *s++;
                unsigned int v = *s++;
                d[0] = (unsigned char)((u + 128) & 0xff);
                d[1] = (unsigned char)((v + 128) & 0xff);
                d[2] = 0xff;
                d[3] = 0;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_CxV8U8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (int yy = 0; yy < (int)ddsdIn->dwHeight; yy++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int u = *s++;
                unsigned int v = *s++;
                float fu = (float)u / 127.5f;
                float fv = (float)v / 127.5f;
                fu = (float)(fu - 1.0);
                fv = (float)(fv - 1.0);
                float fu2 = fu * fu;
                float fv2 = fv * fv;
                float z2 = 1.0f - (fu2 + fv2);
                if (z2 < 0.0f)
                    z2 = 0.0f;
                float fz = sqrt(z2);
                int bz = (int)((fz + 1.0f) * 127.5f);
                if (bz > 255)
                    bz = 255;
                d[0] = (unsigned char)u;
                d[1] = (unsigned char)v;
                d[2] = (unsigned char)bz;
                d[3] = 0;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_R8G8B8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                d[2] = *s++;
                d[1] = *s++;
                d[0] = *s++;
                d[3] = 0xff;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_R5G6B5:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int v = *s++;
                d[0] = (unsigned char)(((v & 0xf800) >> 8) | ((v >> 13) & 7));
                d[1] = (unsigned char)(((v & 0x07e0) >> 3) | ((v >> 9) & 3));
                d[2] = (unsigned char)(((v & 0x001f) << 3) | ((v >> 2) & 7));
                d[3] = 0xff;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_A1R5G5B5:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int v = *s++;
                d[0] = (unsigned char)(((v & 0x7c00) >> 7) | ((v >> 12) & 7));
                d[1] = (unsigned char)(((v & 0x03e0) >> 2) | ((v >> 7) & 7));
                d[2] = (unsigned char)(((v & 0x001f) << 3) | ((v >> 2) & 7));
                if (v & 0x8000)
                    d[3] = 0xff;
                else
                    d[3] = 0;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_X1R5G5B5:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int v = *s++;
                d[0] = (unsigned char)(((v & 0x7c00) >> 7) | ((v >> 12) & 7));
                d[1] = (unsigned char)(((v & 0x03e0) >> 2) | ((v >> 7) & 7));
                d[2] = (unsigned char)(((v & 0x001f) << 3) | ((v >> 2) & 7));
                d[3] = 0xff;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_A4R4G4B4:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                unsigned int v = *s++;
                d[0] = (unsigned char)(((v & 0x0f00) >> 4) | ((v >> 8) & 0xf));
                d[1] = (unsigned char)((v & 0x00f0) | ((v >> 4) & 0xf));
                d[2] = (unsigned char)(((v & 0x000f) << 4) | (v & 0xf));
                d[3] = (unsigned char)(((v & 0xf000) >> 8) | ((v >> 12) & 0xf));
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_P8:
    {
        if (paletteSize == 256)
        {
            unsigned char *s = src;
            unsigned char *s2 = src;
            unsigned char *d = (unsigned char *)dst;
            for (y = 0; y < (int)ddsdIn->dwHeight; y++)
            {
                for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
                {
                    int idx = *s++;
                    PALETTEENTRY *pe = &palette[idx];
                    d[0] = pe->peRed;
                    d[1] = pe->peGreen;
                    d[2] = pe->peBlue;
                    d[3] = pe->peFlags;
                    d += 4;
                }
            }
        }
        else
        {
            unsigned char *s = src;
            unsigned char *d = (unsigned char *)dst;
            for (y = 0; y < (int)ddsdIn->dwHeight; y++)
            {
                for (unsigned int x = 0; x < (ddsdIn->dwWidth >> 1); x++)
                {
                    int v = *s++;
                    int lo = v & 0xf;
                    PALETTEENTRY *pe0 = &palette[lo];
                    d[0] = pe0->peRed;
                    d[1] = pe0->peGreen;
                    d[2] = pe0->peBlue;
                    d[3] = pe0->peFlags;
                    d += 4;
                    int hi = (v >> 4) & 0xf;
                    PALETTEENTRY *pe1 = &palette[hi];
                    d[0] = pe1->peRed;
                    d[1] = pe1->peGreen;
                    d[2] = pe1->peBlue;
                    d[3] = pe1->peFlags;
                    d += 4;
                }
            }
        }
        break;
    }
    case D3DFMT_A8:
    {
        unsigned char *s = src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                d[0] = 0;
                d[1] = 0;
                d[2] = 0;
                d[3] = *s++;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_A8L8:
    {
        char *s = (char *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                int l = *s++;
                int a = *s++;
                d[0] = (unsigned char)l;
                d[1] = (unsigned char)l;
                d[2] = (unsigned char)l;
                d[3] = (unsigned char)a;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_L8:
    {
        char *s = (char *)src;
        unsigned char *d = (unsigned char *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                int l = *s++;
                d[0] = (unsigned char)l;
                d[1] = (unsigned char)l;
                d[2] = (unsigned char)l;
                d[3] = 0xff;
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_R32F:
    {
        float *s = (float *)src;
        unsigned short *d = (unsigned short *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                int v = FloatToUnsignedPS(*s++, 16);
                d[0] = (unsigned short)v;
                d[1] = (unsigned short)v;
                d[2] = (unsigned short)v;
                d[3] = (unsigned short)FloatToUnsignedPS(1.0f, 16);
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_R16F:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned short *d = (unsigned short *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                float f = nvColorConvert::HalfToFloat(*s++);
                int v = FloatToUnsignedPS(f, 16);
                d[0] = (unsigned short)v;
                d[1] = (unsigned short)v;
                d[2] = (unsigned short)v;
                d[3] = (unsigned short)FloatToUnsignedPS(1.0f, 16);
                d += 4;
            }
        }
        break;
    }
    case D3DFMT_A16B16G16R16F:
    {
        unsigned short *s = (unsigned short *)src;
        unsigned short *d = (unsigned short *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                float r = nvColorConvert::HalfToFloat(s[0]);
                float g = nvColorConvert::HalfToFloat(s[1]);
                float b = nvColorConvert::HalfToFloat(s[2]);
                float a = nvColorConvert::HalfToFloat(s[3]);
                d[0] = (unsigned short)cnv.FloatToUnsignedPS(r, 16);
                d[1] = (unsigned short)cnv.FloatToUnsignedPS(g, 16);
                d[2] = (unsigned short)cnv.FloatToUnsignedPS(b, 16);
                d[3] = (unsigned short)cnv.FloatToUnsignedPS(a, 16);
                d += 4;
                s += 4;
            }
        }
        break;
    }
    case D3DFMT_A32B32G32R32F:
    {
        float *s = (float *)src;
        unsigned short *d = (unsigned short *)dst;
        for (y = 0; y < (int)ddsdIn->dwHeight; y++)
        {
            for (unsigned int x = 0; x < ddsdIn->dwWidth; x++)
            {
                float r = s[0];
                float g = s[1];
                float b = s[2];
                float a = s[3];
                d[0] = (unsigned short)cnv.FloatToUnsignedPS(r, 16);
                d[1] = (unsigned short)cnv.FloatToUnsignedPS(g, 16);
                d[2] = (unsigned short)cnv.FloatToUnsignedPS(b, 16);
                d[3] = (unsigned short)cnv.FloatToUnsignedPS(a, 16);
                d += 4;
                s += 4;
            }
        }
        break;
    }
    default:
    {
        unsigned int stride = ddsdOut->dwWidth;
        for (y = 0; y < (int)ddsdIn->dwHeight; y += 4, dst += stride)
        {
            int yCount = (ddsdIn->dwHeight - y < 4) ? (ddsdIn->dwHeight - y) : 4;
            unsigned int *blockDst = dst;
            for (int x = 0; x < (int)ddsdIn->dwWidth; x += 4, blockDst += 4)
            {
                int xCount = (ddsdIn->dwWidth - x < 4) ? (ddsdIn->dwWidth - x) : 4;
                unsigned int *pOut;
                int by, bx;
                unsigned int table[8];
                switch (format)
                {
                case D3DFMT_DXT2:
                case D3DFMT_DXT3:
                {
                    pOut = blockDst;
                    for (by = 0; by < 4; by++, pOut += ddsdOut->dwWidth - 4)
                    {
                        unsigned short alphaRow = *(unsigned short *)src;
                        src += 2;
                        if (by < yCount)
                        {
                            for (bx = 0; bx < 4; bx++, alphaRow >>= 4, pOut++)
                            {
                                if (bx < xCount)
                                {
                                    int a = (int)floor(((float)(alphaRow & 0xf) / 15.0f) * 255.0f);
                                    *pOut = (a << 24) | 0xffffff;
                                }
                            }
                        }
                    }
                    break;
                }
                case D3DFMT_DXT4:
                case D3DFMT_DXT5:
                {
                    decodeAlpha(src, table);
                    pOut = blockDst;
                    src += 2;
                    unsigned int bits = *(unsigned int *)src;
                    for (by = 0; by < 4; by++, pOut += ddsdOut->dwWidth - 4)
                    {
                        if (by == 2)
                            bits = *(unsigned int *)(src + 3);
                        if (by < yCount)
                        {
                            for (bx = 0; bx < 4; bx++, bits >>= 3, pOut++)
                            {
                                if (bx < xCount)
                                {
                                    *pOut = table[bits & 7];
                                }
                            }
                        }
                    }
                    src += 6;
                    break;
                }
                default:
                    break;
                }

                bTransparent = false;
                decodeRGB((unsigned short *)src, table);
                src += 4;
                pOut = blockDst;
                for (by = 0; by < 4; by++, pOut += ddsdOut->dwWidth - 4)
                {
                    unsigned char bits = *src++;
                    if (by < yCount)
                    {
                        for (bx = 0; bx < 4; bx++, bits >>= 2, pOut++)
                        {
                            if (bx < xCount)
                            {
                                if (format == D3DFMT_DXT1)
                                {
                                    *pOut = table[bits & 3];
                                    if (bTransparent && (bits & 3) == 3)
                                        bAlphaBorder = true;
                                }
                                else
                                {
                                    *pOut &= 0xff000000;
                                    table[bits & 3] &= 0xffffff;
                                    *pOut |= table[bits & 3];
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    }
    }
}

D3DFORMAT nvDXTCompression::readDXTC(imgdes &outputImage, FileReadCallback fileReadRoutine,
                                     int readMIPMapCount, void *userData)
{
    int nFaces = 1;
    int depthSlices = 0;
    outputImage.imageData = 0;
    outputImage.width = 0;
    outputImage.height = 0;

    unsigned int fileMipMaps = 0;
    unsigned int maxMipMaps = 0;

    DWORD magic;
    fileReadRoutine(4, &magic, userData);
    if (magic != 0x20534444)
        return D3DFMT_UNKNOWN;

    DDS_HEADER ddsd;
    memset(&ddsd, 0, sizeof(DDS_HEADER));
    fileReadRoutine(sizeof(DDS_HEADER), &ddsd, userData);

    if ((ddsd.dwFlags & DDSD_MIPMAPCOUNT) && ddsd.dwMipMapCount > 0)
    {
        maxMipMaps = calcMaxMipmap(ddsd.dwWidth, ddsd.dwHeight);
        fileMipMaps = ddsd.dwMipMapCount;
        if (readMIPMapCount == 0)
        {
            readMIPMapCount = (maxMipMaps < fileMipMaps) ? maxMipMaps : fileMipMaps;
        }
        else
        {
            int m = (maxMipMaps < fileMipMaps) ? maxMipMaps : fileMipMaps;
            readMIPMapCount = (m < readMIPMapCount) ? m : readMIPMapCount;
        }
    }
    else
    {
        fileMipMaps = 1;
        maxMipMaps = 1;
        readMIPMapCount = 1;
    }

    outputImage.nMipMapsInImage = readMIPMapCount;

    DWORD cubeFlags = ddsd.ddsCaps.dwCaps2 & (DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_ALLFACES);
    if (cubeFlags)
        nFaces = 6;

    int volumeDepth;
    if (ddsd.dwFlags & DDSD_DEPTH)
    {
        volumeDepth = ddsd.dwDepth;
        nFaces = volumeDepth;
        depthSlices = volumeDepth;
    }
    else
    {
        volumeDepth = 0;
    }

    bool bHasAlphaFmt = true;
    int depth = 8;
    int paletteSize = 0;
    bool bIsCompressed = false;
    D3DFORMAT format;
    PALETTEENTRY palette[256];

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
        case D3DFMT_R16F:
        case D3DFMT_A16B16G16R16F:
        case D3DFMT_R32F:
        case D3DFMT_A32B32G32R32F:
            depth = 32;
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
        bHasAlphaFmt = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 32)
    {
        format = D3DFMT_X8R8G8B8;
        bHasAlphaFmt = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwGBitMask == 0x03e0)
    {
        format = D3DFMT_X1R5G5B5;
        bHasAlphaFmt = false;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_RGB &&
             ddsd.ddpfPixelFormat.dwRGBBitCount == 16 &&
             ddsd.ddpfPixelFormat.dwGBitMask == 0x07e0)
    {
        format = D3DFMT_R5G6B5;
        bHasAlphaFmt = false;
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
        bHasAlphaFmt = true;
        paletteSize = 256;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_PALETTEINDEXED4)
    {
        format = D3DFMT_P8;
        bHasAlphaFmt = true;
        paletteSize = 16;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_BUMPDUDV)
    {
        format = D3DFMT_V8U8;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_ALPHA)
    {
        format = D3DFMT_A8;
        bHasAlphaFmt = true;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == (DDPF_LUMINANCE | DDPF_ALPHAPIXELS))
    {
        format = D3DFMT_A8L8;
        bHasAlphaFmt = true;
    }
    else if (ddsd.ddpfPixelFormat.dwFlags == DDPF_LUMINANCE)
    {
        format = D3DFMT_L8;
        bHasAlphaFmt = false;
    }
    else
    {
        return D3DFMT_UNKNOWN;
    }

    outputImage.format = format;

    int totalWidth;
    if (readMIPMapCount == 1)
        totalWidth = ddsd.dwWidth * nFaces;
    else
        totalWidth = ddsd.dwWidth * 2 * nFaces;

    if (readMIPMapCount == 1)
    {
        if (bHasAlphaFmt)
            MYallocimage(&outputImage, totalWidth, ddsd.dwHeight, 4, depth);
        else
            MYallocimage(&outputImage, totalWidth, ddsd.dwHeight, 3, depth);
    }
    else if (bIsCompressed)
    {
        if (bHasAlphaFmt)
        {
            MYallocimage(&outputImage, totalWidth, (ddsd.dwHeight < 8) ? 8 : ddsd.dwHeight, 4, depth);
            memset(outputImage.imageData, 0, totalWidth * ddsd.dwHeight * 4);
        }
        else
        {
            MYallocimage(&outputImage, totalWidth, (ddsd.dwHeight < 8) ? 8 : ddsd.dwHeight, 3, depth);
            memset(outputImage.imageData, 0, totalWidth * ddsd.dwHeight * 3);
        }
    }
    else
    {
        if (bHasAlphaFmt)
            MYallocimage(&outputImage, totalWidth, ddsd.dwHeight, 4, depth);
        else
            MYallocimage(&outputImage, totalWidth, ddsd.dwHeight, 3, depth);
    }

    outputImage.base_width = ddsd.dwWidth;

    int xOffset = 0;
    bHasAlpha = false;
    bAlphaBorder = false;

    if (volumeDepth == 0)
    {
        for (int face = 0; face < nFaces; face++)
        {
            int w, h;
            unsigned int mip;
            for (mip = 0, w = ddsd.dwWidth, h = ddsd.dwHeight; mip < fileMipMaps; mip++, w = NextMip(w), h = NextMip(h))
            {
                unsigned int byteSize;
                switch (format)
                {
                case D3DFMT_DXT1:
                    byteSize = GetMipByteSize(w, h, kDXT1);
                    break;
                case D3DFMT_DXT2:
                    byteSize = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT3:
                    byteSize = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT4:
                    byteSize = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_DXT5:
                    byteSize = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_A8R8G8B8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_Q8W8V8U8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_X8R8G8B8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_R8G8B8:
                    byteSize = w * h * 3;
                    break;
                case D3DFMT_R5G6B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A1R5G5B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_X1R5G5B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A4R4G4B4:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_P8:
                    byteSize = w * h;
                    if (paletteSize == 16)
                        byteSize >>= 1;
                    if (mip == 0)
                        byteSize += paletteSize * 4;
                    break;
                case D3DFMT_V8U8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_CxV8U8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A8:
                    byteSize = w * h;
                    break;
                case D3DFMT_A8L8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_L8:
                    byteSize = w * h;
                    break;
                case D3DFMT_R32F:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_A32B32G32R32F:
                    byteSize = w * h * 16;
                    break;
                case D3DFMT_A16B16G16R16F:
                    byteSize = w * h * 8;
                    break;
                case D3DFMT_R16F:
                    byteSize = w * h * 2;
                    break;
                }

                unsigned char *pSrc = new unsigned char[byteSize];
                assert(pSrc);
                fileReadRoutine(byteSize, pSrc, userData);

                if ((int)mip >= readMIPMapCount)
                {
                    delete[] pSrc;
                    pSrc = 0;
                    continue;
                }

                DDS_HEADER ddsdIn;
                memset(&ddsdIn, 0, sizeof(DDS_HEADER));
                ddsdIn.dwSize = sizeof(DDS_HEADER);
                ddsdIn.dwFlags = DDSD_HEIGHT | DDSD_WIDTH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
                ddsdIn.dwWidth = w;
                ddsdIn.dwHeight = h;

                if (format == D3DFMT_P8 && mip == 0)
                {
                    memcpy(palette, pSrc, paletteSize * 4);
                    ddsdIn.lpSurface = pSrc + paletteSize * 4;
                }
                else
                {
                    ddsdIn.lpSurface = pSrc;
                }

                if (!bIsCompressed)
                {
                    memcpy(&ddsdIn.ddpfPixelFormat, &ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
                }
                else
                {
                    ddsdIn.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
                    ddsdIn.ddpfPixelFormat.dwFourCC = 0xdeadbabe;
                    ddsdIn.ddpfPixelFormat.dwRGBBitCount = ddsd.ddpfPixelFormat.dwRGBBitCount;
                }

                unsigned char *pDest;
                switch (depth)
                {
                case 32:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 2 * 8];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 2 * 8);
                    break;
                case 16:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 8];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 8);
                    break;
                case 8:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 4];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 4);
                    break;
                }

                DDS_HEADER ddsdOut;
                memset(&ddsdOut, 0, sizeof(DDS_HEADER));
                ddsdOut.dwSize = sizeof(DDS_HEADER);

                DXTCdecode(&ddsdIn, &ddsdOut, pDest, depth, format, paletteSize, palette);

                switch (depth)
                {
                case 8:
                    if (!bHasAlphaFmt)
                    {
                        unsigned char *s = pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned char *d = outputImage.imageData + xOffset * 3 + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        unsigned char *s = pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned char *d = outputImage.imageData + xOffset * 4 + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                case 16:
                    if (!bHasAlphaFmt)
                    {
                        unsigned short *s = (unsigned short *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned short *d = (unsigned short *)(outputImage.imageData + xOffset * 3 * 2 + y * outputImage.bytepitch);
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        unsigned short *s = (unsigned short *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned short *d = (unsigned short *)(outputImage.imageData + xOffset * 4 * 2 + y * outputImage.bytepitch);
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                case 32:
                    if (!bHasAlphaFmt)
                    {
                        float *s = (float *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            float *d = (float *)(outputImage.imageData + xOffset * 3 * 4 + y * outputImage.bytepitch);
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        float *s = (float *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            float *d = (float *)(outputImage.imageData + xOffset * 4 * 4 + y * outputImage.bytepitch);
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s != 0.0f)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                }

                xOffset += w;
                delete[] pSrc;
                pSrc = 0;
                delete[] pDest;
                pDest = 0;
            }
        }
    }
    else
    {
        int w, h;
        int mip;
        for (mip = 0, w = ddsd.dwWidth, h = ddsd.dwHeight; mip < readMIPMapCount; mip++, w = NextMip(w), h = NextMip(h))
        {
            for (int slice = 0; slice < depthSlices; slice++)
            {
                unsigned int byteSize;
                switch (format)
                {
                case D3DFMT_DXT1:
                    byteSize = GetMipByteSize(w, h, kDXT1);
                    break;
                case D3DFMT_DXT2:
                    byteSize = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT3:
                    byteSize = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT4:
                    byteSize = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_DXT5:
                    byteSize = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_A8R8G8B8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_Q8W8V8U8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_X8R8G8B8:
                    byteSize = w * h * 4;
                    break;
                case D3DFMT_R8G8B8:
                    byteSize = w * h * 3;
                    break;
                case D3DFMT_R5G6B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A1R5G5B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_X1R5G5B5:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A4R4G4B4:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_P8:
                    byteSize = w * h;
                    if (mip == 0)
                        byteSize += paletteSize * 4;
                    break;
                case D3DFMT_V8U8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_CxV8U8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_A8:
                    byteSize = w * h;
                    break;
                case D3DFMT_A8L8:
                    byteSize = w * h * 2;
                    break;
                case D3DFMT_L8:
                    byteSize = w * h;
                    break;
                case D3DFMT_R32F:
                    byteSize = w * h * 4;
                    depth = 16;
                    break;
                case D3DFMT_A32B32G32R32F:
                    byteSize = w * h * 16;
                    depth = 16;
                    break;
                case D3DFMT_A16B16G16R16F:
                    byteSize = w * h * 8;
                    depth = 16;
                    break;
                case D3DFMT_R16F:
                    byteSize = w * h * 2;
                    depth = 16;
                    break;
                }

                unsigned char *pSrc = new unsigned char[byteSize];
                memset(pSrc, 0, byteSize);
                assert(pSrc);
                fileReadRoutine(byteSize, pSrc, userData);

                DDS_HEADER ddsdIn;
                memset(&ddsdIn, 0, sizeof(DDS_HEADER));
                ddsdIn.dwSize = sizeof(DDS_HEADER);
                ddsdIn.dwFlags = DDSD_HEIGHT | DDSD_WIDTH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
                ddsdIn.dwWidth = w;
                ddsdIn.dwHeight = h;

                if (format == D3DFMT_P8 && mip == 0)
                {
                    memcpy(palette, pSrc, paletteSize * 4);
                    ddsdIn.lpSurface = pSrc + paletteSize * 4;
                }
                else
                {
                    ddsdIn.lpSurface = pSrc;
                }

                if (!bIsCompressed)
                {
                    memcpy(&ddsdIn.ddpfPixelFormat, &ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
                }
                else
                {
                    ddsdIn.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
                    ddsdIn.ddpfPixelFormat.dwFourCC = 0xdeadbabe;
                    ddsdIn.ddpfPixelFormat.dwRGBBitCount = ddsd.ddpfPixelFormat.dwRGBBitCount;
                }

                unsigned char *pDest;
                switch (depth)
                {
                case 32:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 2 * 8];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 2 * 8);
                    break;
                case 16:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 8];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 8);
                    break;
                case 8:
                    pDest = new unsigned char[ddsdIn.dwWidth * ddsdIn.dwHeight * 4];
                    memset(pDest, 0, ddsdIn.dwWidth * ddsdIn.dwHeight * 4);
                    break;
                }

                DDS_HEADER ddsdOut;
                memset(&ddsdOut, 0, sizeof(DDS_HEADER));
                ddsdOut.dwSize = sizeof(DDS_HEADER);

                DXTCdecode(&ddsdIn, &ddsdOut, pDest, depth, format, paletteSize, palette);

                switch (depth)
                {
                case 8:
                    if (!bHasAlphaFmt)
                    {
                        int xoff = xOffset * 3;
                        unsigned char *s = pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned char *d = outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        int xoff = xOffset * 4;
                        unsigned char *s = pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned char *d = outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                case 16:
                    if (!bHasAlphaFmt)
                    {
                        int xoff = xOffset * 3;
                        unsigned short *s = (unsigned short *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned short *d = (unsigned short *)outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        int xoff = xOffset * 4;
                        unsigned short *s = (unsigned short *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            unsigned short *d = (unsigned short *)outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                case 32:
                    if (!bHasAlphaFmt)
                    {
                        int xoff = xOffset * 3;
                        float *s = (float *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            float *d = (float *)outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                s++;
                            }
                        }
                    }
                    else
                    {
                        int xoff = xOffset * 4;
                        float *s = (float *)pDest;
                        for (unsigned int y = 0; y < ddsdOut.dwHeight; y++)
                        {
                            float *d = (float *)outputImage.imageData + xoff + y * outputImage.bytepitch;
                            for (unsigned int x = 0; x < (unsigned int)w; x++)
                            {
                                *d++ = *s++;
                                *d++ = *s++;
                                *d++ = *s++;
                                if (*s != 0.0f)
                                    bHasAlpha = true;
                                *d++ = *s++;
                            }
                        }
                    }
                    break;
                }

                xOffset += w;
                delete[] pSrc;
                pSrc = 0;
                delete[] pDest;
                pDest = 0;
            }
            depthSlices >>= 1;
            if (outputImage.nMipMapsInImage == 1)
                break;
        }
    }

    bool bStripAlpha = false;
    if (bHasAlphaFmt)
    {
        if (format == D3DFMT_DXT1)
        {
            if (!bAlphaBorder)
                bStripAlpha = true;
        }
        else
        {
            if (!bHasAlpha)
                bStripAlpha = true;
        }
    }

    if (bStripAlpha)
    {
        switch (depth)
        {
        case 16:
        {
            imgdes rgb;
            MYallocimage(&rgb, totalWidth, ddsd.dwHeight, 3, depth);
            int count = 0;
            for (unsigned int y = 0; y < outputImage.height; y++)
            {
                unsigned short *s = (unsigned short *)(outputImage.imageData + y * outputImage.bytepitch);
                unsigned short *d = (unsigned short *)(rgb.imageData + y * rgb.bytepitch);
                for (unsigned int x = 0; x < outputImage.width; x++)
                {
                    *d++ = *s++;
                    *d++ = *s++;
                    *d++ = *s++;
                    count++;
                    s++;
                }
            }
            delete[] outputImage.imageData;
            outputImage.imageData = 0;
            outputImage.imageData = rgb.imageData;
            outputImage.bytepitch = rgb.bytepitch;
            outputImage.planes = 3;
            break;
        }
        case 8:
        {
            imgdes rgb;
            MYallocimage(&rgb, totalWidth, ddsd.dwHeight, 3, depth);
            int count = 0;
            for (unsigned int y = 0; y < outputImage.height; y++)
            {
                unsigned char *s = outputImage.imageData + y * outputImage.bytepitch;
                unsigned char *d = rgb.imageData + y * rgb.bytepitch;
                for (unsigned int x = 0; x < outputImage.width; x++)
                {
                    *d++ = *s++;
                    *d++ = *s++;
                    *d++ = *s++;
                    count++;
                    s++;
                }
            }
            delete[] outputImage.imageData;
            outputImage.imageData = 0;
            outputImage.planes = 3;
            outputImage.imageData = rgb.imageData;
            outputImage.bytepitch = rgb.bytepitch;
            break;
        }
        case 32:
        {
            imgdes rgb;
            MYallocimage(&rgb, totalWidth, ddsd.dwHeight, 3, depth);
            int count = 0;
            for (unsigned int y = 0; y < outputImage.height; y++)
            {
                float *s = (float *)(outputImage.imageData + y * outputImage.bytepitch);
                float *d = (float *)(rgb.imageData + y * rgb.bytepitch);
                for (unsigned int x = 0; x < outputImage.width; x++)
                {
                    *d++ = *s++;
                    *d++ = *s++;
                    *d++ = *s++;
                    count++;
                    s++;
                }
            }
            delete[] outputImage.imageData;
            outputImage.imageData = 0;
            outputImage.imageData = rgb.imageData;
            outputImage.bytepitch = rgb.bytepitch;
            outputImage.planes = 3;
            break;
        }
        }
    }

    return format;
}
