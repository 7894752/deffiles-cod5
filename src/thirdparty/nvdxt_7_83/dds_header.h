/* dds_header.h: the surface description the nvDXT encoder / decoder interface works on (reconstruction) */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction.  The library passes .dds headers around as `struct DDS_HEADER` (7.83 symbols: PAUDDS_HEADER@@);
 * its assert strings use the DirectDraw DDSURFACEDESC2 member names (lpSrc->dwFlags, lpDesc->dwSize = sizeof (DDS_HEADER),
 * lpSrc->ddpfPixelFormat.dwFlags & DDPF_RGB, lpDesc->ddpfPixelFormat.dwFourCC = DXTC_FOURCC) and the 7.83 code reads the
 * fields at the DDSURFACEDESC2 offsets (dwHeight +8, dwWidth +0xC, lpSurface +0x24, ddpfPixelFormat +0x48), so the
 * structure is written as the DDSURFACEDESC2 member list.  The header file name is a guess.
 */

#ifndef DDS_HEADER_H
#define DDS_HEADER_H

#include <ddraw.h>

#define DXTC_FOURCC 0x12345678

struct DDS_HEADER
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    union
    {
        LONG lPitch;
        DWORD dwLinearSize;
    };
    union
    {
        DWORD dwBackBufferCount;
        DWORD dwDepth;
    };
    union
    {
        DWORD dwMipMapCount;
        DWORD dwRefreshRate;
        DWORD dwSrcVBHandle;
    };
    DWORD dwAlphaBitDepth;
    DWORD dwReserved;
    LPVOID lpSurface;
    union
    {
        DDCOLORKEY ddckCKDestOverlay;
        DWORD dwEmptyFaceColor;
    };
    DDCOLORKEY ddckCKDestBlt;
    DDCOLORKEY ddckCKSrcOverlay;
    DDCOLORKEY ddckCKSrcBlt;
    union
    {
        DDPIXELFORMAT ddpfPixelFormat;
        DWORD dwFVF;
    };
    DDSCAPS2 ddsCaps;
    DWORD dwTextureStage;
};

#endif
