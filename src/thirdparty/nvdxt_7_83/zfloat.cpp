/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of zfloat.obj: the CFloat picture device (zfloat.h).  The byte / pixel access procedures of the
 * Pic interface that the float pipeline does not use are empty.
 */

#include <math.h>

#include "zfloat.h"


int CFloat::open(char *name, char *mode)
{
    this->mode = (*mode == 'r') ? 1 : 2;
    return 0;
}


char *CFloat::get_name()
{
    return 0;
}


int CFloat::get_nchan()
{
    return 4;
}


void CFloat::read_row(int y, int x0, int nx, float *buf)
{
}


void CFloat::set_nchan(int nchan)
{
}


void CFloat::set_box(int ox, int oy, int dx, int dy)
{
    if (mode == 2)
    {
        this->ox = ox;
        this->oy = oy;
        this->dx = dx;
        this->dy = dy;
    }
}


Pixel1 CFloat::read_pixel(int x, int y)
{
    return 0;
}


void CFloat::read_pixel_rgba(int x, int y, Pixel1_rgba *pv)
{
}


void CFloat::read_row(int y, int x0, int nx, Pixel1 *buf)
{
}


void CFloat::write_pixel(int x, int y, Pixel1 v)
{
}


void CFloat::write_pixel_rgba(int x, int y, Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a)
{
}


void CFloat::read_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf)
{
}


void CFloat::clear_rgba(Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a)
{
    for (size_t y = 0; y < image.height(); y++)
    {
        for (size_t x = 0; x < image.width(); x++)
        {
            fpPixel &p = image(y, x);

            p.r = nvColorConvert::UnsignedToFloat(r);
            p.g = nvColorConvert::UnsignedToFloat(g);
            p.b = nvColorConvert::UnsignedToFloat(b);
            p.a = nvColorConvert::UnsignedToFloat(a);
        }
    }
}


void CFloat::clear(Pixel1 pv)
{
    float v = nvColorConvert::UnsignedToFloat(pv);

    for (size_t y = 0; y < image.height(); y++)
    {
        for (size_t x = 0; x < image.width(); x++)
        {
            fpPixel &p = image(y, x);

            p.r = v;
            p.g = v;
            p.b = v;
            p.a = v;
        }
    }
}


void CFloat::write_row(int y, int x0, int nx, Pixel1 *buf)
{
    for (int i = 0; i < nx; i++)
    {
        fpPixel &p = image(y, x0 + i);
        float v = nvColorConvert::UnsignedToFloat(*buf);

        buf += 2;

        p.r = v;
        p.g = v;
        p.b = v;
        p.a = v;
    }
}


void CFloat::write_row(int y, int x0, int nx, float *buf)
{
    for (int i = 0; i < nx; i++)
    {
        fpPixel &p = image(y, x0 + i);
        float v = *buf++;

        p.r = v;
        p.g = v;
        p.b = v;
        p.a = v;
    }
}


void CFloat::write_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf)
{
    for (int i = 0; i < nx; i++)
    {
        fpPixel &p = image(y, x0 + i);

        p.r = nvColorConvert::UnsignedToFloat(buf->r);
        p.g = nvColorConvert::UnsignedToFloat(buf->g);
        p.b = nvColorConvert::UnsignedToFloat(buf->b);
        p.a = nvColorConvert::UnsignedToFloat(buf->a);
        buf++;
    }
}


void CFloat::get_box(int *ox, int *oy, int *dx, int *dy)
{
    if (mode == 1)
    {
        *ox = 0;
        *oy = 0;
        *dx = image.width();
        *dy = image.height();
    }
    else
    {
        *ox = PIC_UNDEFINED;
        *oy = PIC_UNDEFINED;
        *dx = PIC_UNDEFINED;
        *dy = PIC_UNDEFINED;
    }
}


void CFloat::read_row_rgba(int y, int x0, int nx, fpPixel *buf)
{
    for (int i = 0; i < nx; i++)
        *buf++ = image(y, x0 + i);
}


void CFloat::write_row_rgba(int y, int x0, int nx, fpPixel *buf)
{
    for (int i = 0; i < nx; i++)
        image(y, x0 + i) = *buf++;
}


void CFloat::close()
{
    if (mode == 2)
        image.clear();
}


void CFloat::UnLock()
{
    lockImage.clear();
}


void CFloat::FreeImage()
{
    if (mode == 2)
        image.clear();
}


nvMatrix<fpPixel> &CFloat::Lock(float gamma)
{
    int width = image.width();
    int height = image.height();

    if (gamma == 0.0)
        return image;

    lockImage.resize(width, height);

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            fpPixel &src = image(y, x);
            fpPixel &dst = lockImage(y, x);

            for (int c = 0; c < 4; c++)
                dst.p[c] = pow(src.p[c], gamma);
        }
    }

    return lockImage;
}


void CFloat::CreateImage(int width, int height)
{
    mode = 2;
    image.resize(width, height);
}


void CFloat::SetImageData(nvMatrix<fpPixel> &src, float gamma)
{
    mode = 1;
    image.resize(src.width(), src.height());

    if (gamma != 0)
    {
        double invGamma = 1.0 / gamma;

        for (size_t y = 0; y < src.height(); y++)
        {
            for (size_t x = 0; x < src.width(); x++)
            {
                fpPixel &s = src(y, x);
                fpPixel &d = image(y, x);

                for (int c = 0; c < 4; c++)
                    d.p[c] = pow((double)s.p[c], invGamma);
            }
        }
    }
    else
    {
        for (size_t y = 0; y < src.height(); y++)
            for (size_t x = 0; x < src.width(); x++)
                image(y, x) = src(y, x);
    }
}
