/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_dither.obj: error diffusion of an RGBA image before it is reduced to fewer bits per
 * channel.  The channels are processed as 12-bit fixed point shorts (8.4); each pixel is rounded to the target precision
 * and its error is spread to the right neighbour (1/2), the pixel below (1/4) and the pixels one and three to the left
 * on the next row (1/8 each).  No public source: the statement structure and the local names (XSize, YSize, pSrc,
 * pDest, pTempPix, r / g / b / a, rErr ..., rMask ...) come from the /Od debug build of the same object
 * (LIBS/lib/debug/nvDXTlib*d.lib, CodeView S_BPREL32 records); the temporary pixel types are unnamed there.
 */

#include "NV_Common.h"
#include "wu.h"
#include <dds/nvdxt_options.h>


struct TempPixel3
{
    short r, g, b;
};

struct TempPixel4
{
    short r, g, b, a;
};


unsigned char Clamp(short x)
{
    if (x > 255)
        x = 255;
    else if (x < 0)
        x = 0;
    return (unsigned char)x;
}


void DiffuseError4(RGBAImage &image, long aBits, long rBits, long gBits, long bBits)
{
    int XSize, YSize;
    rgba_t *pSrc;
    TempPixel4 *pTempPix, *pDest;
    short r, g, b, a;
    short rErr, gErr, bErr, aErr;
    short rMask, gMask, bMask, aMask;
    long x, y;

    rMask = (1 << (12 - rBits)) - 1;
    gMask = (1 << (12 - gBits)) - 1;
    bMask = (1 << (12 - bBits)) - 1;
    aMask = (1 << (12 - aBits)) - 1;

    XSize = image.width();
    YSize = image.height();

    pTempPix = new TempPixel4[XSize * YSize];
    pDest = pTempPix;
    pSrc = image.pixels();

    for (y = 0; y < YSize; y++)
    {
        for (x = 0; x < XSize; x++)
        {
            r = pSrc[x].r;
            g = pSrc[x].g;
            b = pSrc[x].b;
            a = pSrc[x].a;

            pDest[x].r = r << 4;
            pDest[x].g = g << 4;
            pDest[x].b = b << 4;
            pDest[x].a = a << 4;
        }
        pSrc += XSize;
        pDest += XSize;
    }

    pDest = pTempPix;
    for (y = 0; y < YSize - 1; y++)
    {
        for (x = 0; x < XSize - 1; x++)
        {
            r = pDest[x].r;
            g = pDest[x].g;
            b = pDest[x].b;
            a = pDest[x].a;

            rErr = r - ((r + rMask / 2) & ~rMask);
            gErr = g - ((g + gMask / 2) & ~gMask);
            bErr = b - ((b + bMask / 2) & ~bMask);
            aErr = a - ((a + aMask / 2) & ~aMask);

            r -= rErr;
            g -= gErr;
            b -= bErr;
            a -= aErr;

            pDest[x].r = r;
            pDest[x].g = g;
            pDest[x].b = b;
            pDest[x].a = a;

            pDest[x + 1].r += rErr / 2;
            pDest[x + 1].g += gErr / 2;
            pDest[x + 1].b += bErr / 2;
            pDest[x + 1].a += aErr / 2;

            pDest[x + XSize].r += rErr / 4;
            pDest[x + XSize].g += gErr / 4;
            pDest[x + XSize].b += bErr / 4;
            pDest[x + XSize].a += aErr / 4;

            if (x != 0)
            {
                pDest[x + XSize - 1].r += rErr / 8;
                pDest[x + XSize - 1].g += gErr / 8;
                pDest[x + XSize - 1].b += bErr / 8;
                pDest[x + XSize - 1].a += aErr / 8;

                if (x > 2)
                {
                    pDest[x + XSize - 3].r += rErr / 8;
                    pDest[x + XSize - 3].g += gErr / 8;
                    pDest[x + XSize - 3].b += bErr / 8;
                    pDest[x + XSize - 3].a += aErr / 8;
                }
            }
        }

        r = pDest[x].r;
        g = pDest[x].g;
        b = pDest[x].b;
        a = pDest[x].a;

        rErr = r - ((r + rMask / 2) & ~rMask);
        gErr = g - ((g + gMask / 2) & ~gMask);
        bErr = b - ((b + bMask / 2) & ~bMask);
        aErr = a - ((a + aMask / 2) & ~aMask);

        r -= rErr;
        g -= gErr;
        b -= bErr;
        a -= aErr;

        pDest[x].r = r;
        pDest[x].g = g;
        pDest[x].b = b;
        pDest[x].a = a;

        pDest += XSize;
    }

    for (x = 0; x < XSize; x++)
    {
        r = pDest[x].r;
        g = pDest[x].g;
        b = pDest[x].b;
        a = pDest[x].a;

        rErr = r - ((r + rMask / 2) & ~rMask);
        gErr = g - ((g + gMask / 2) & ~gMask);
        bErr = b - ((b + bMask / 2) & ~bMask);
        aErr = a - ((a + aMask / 2) & ~aMask);

        r -= rErr;
        g -= gErr;
        b -= bErr;
        a -= aErr;

        pDest[x].r = r;
        pDest[x].g = g;
        pDest[x].b = b;
        pDest[x].a = a;
    }

    pDest = pTempPix;
    pSrc = image.pixels();

    rMask >>= 4;
    gMask >>= 4;
    bMask >>= 4;
    aMask >>= 4;

    for (y = 0; y < YSize; y++)
    {
        for (x = 0; x < XSize; x++)
        {
            pSrc[x].r = Clamp(pDest[x].r >> 4) & ~rMask;
            pSrc[x].g = Clamp(pDest[x].g >> 4) & ~gMask;
            pSrc[x].b = Clamp(pDest[x].b >> 4) & ~bMask;
            pSrc[x].a = Clamp(pDest[x].a >> 4) & ~aMask;
        }
        pSrc += XSize;
        pDest += XSize;
    }

    delete [] pTempPix;
}


void DiffuseError3(RGBAImage &image, long rBits, long gBits, long bBits)
{
    int XSize, YSize;
    rgba_t *pSrc;
    TempPixel3 *pTempPix, *pDest;
    short r, g, b;
    short rErr, gErr, bErr;
    short rMask, gMask, bMask;
    long x, y;

    rMask = (1 << (12 - rBits)) - 1;
    gMask = (1 << (12 - gBits)) - 1;
    bMask = (1 << (12 - bBits)) - 1;

    XSize = image.width();
    YSize = image.height();

    pTempPix = new TempPixel3[XSize * YSize];
    pDest = pTempPix;
    pSrc = image.pixels();

    for (y = 0; y < YSize; y++)
    {
        for (x = 0; x < XSize; x++)
        {
            r = pSrc[x].r;
            g = pSrc[x].g;
            b = pSrc[x].b;

            pDest[x].r = r << 4;
            pDest[x].g = g << 4;
            pDest[x].b = b << 4;
        }
        pSrc += XSize;
        pDest += XSize;
    }

    pDest = pTempPix;
    for (y = 0; y < YSize - 1; y++)
    {
        for (x = 0; x < XSize - 1; x++)
        {
            r = pDest[x].r;
            g = pDest[x].g;
            b = pDest[x].b;

            rErr = r - ((r + rMask / 2) & ~rMask);
            gErr = g - ((g + gMask / 2) & ~gMask);
            bErr = b - ((b + bMask / 2) & ~bMask);

            r -= rErr;
            g -= gErr;
            b -= bErr;

            pDest[x].r = r;
            pDest[x].g = g;
            pDest[x].b = b;

            pDest[x + 1].r += rErr / 2;
            pDest[x + 1].g += gErr / 2;
            pDest[x + 1].b += bErr / 2;

            pDest[x + XSize].r += rErr / 4;
            pDest[x + XSize].g += gErr / 4;
            pDest[x + XSize].b += bErr / 4;

            if (x != 0)
            {
                pDest[x + XSize - 1].r += rErr / 8;
                pDest[x + XSize - 1].g += gErr / 8;
                pDest[x + XSize - 1].b += bErr / 8;

                if (x > 2)
                {
                    pDest[x + XSize - 3].r += rErr / 8;
                    pDest[x + XSize - 3].g += gErr / 8;
                    pDest[x + XSize - 3].b += bErr / 8;
                }
            }
        }

        r = pDest[x].r;
        g = pDest[x].g;
        b = pDest[x].b;

        rErr = r - ((r + rMask / 2) & ~rMask);
        gErr = g - ((g + gMask / 2) & ~gMask);
        bErr = b - ((b + bMask / 2) & ~bMask);

        r -= rErr;
        g -= gErr;
        b -= bErr;

        pDest[x].r = r;
        pDest[x].g = g;
        pDest[x].b = b;

        pDest += XSize;
    }

    for (x = 0; x < XSize; x++)
    {
        r = pDest[x].r;
        g = pDest[x].g;
        b = pDest[x].b;

        rErr = r - ((r + rMask / 2) & ~rMask);
        gErr = g - ((g + gMask / 2) & ~gMask);
        bErr = b - ((b + bMask / 2) & ~bMask);

        r -= rErr;
        g -= gErr;
        b -= bErr;

        pDest[x].r = r;
        pDest[x].g = g;
        pDest[x].b = b;
    }

    pDest = pTempPix;
    pSrc = image.pixels();

    rMask >>= 4;
    gMask >>= 4;
    bMask >>= 4;

    for (y = 0; y < YSize; y++)
    {
        for (x = 0; x < XSize; x++)
        {
            pSrc[x].r = Clamp(pDest[x].r >> 4) & ~rMask;
            pSrc[x].g = Clamp(pDest[x].g >> 4) & ~gMask;
            pSrc[x].b = Clamp(pDest[x].b >> 4) & ~bMask;
        }
        pSrc += XSize;
        pDest += XSize;
    }

    delete [] pTempPix;
}
