/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of zoom_image.obj: the picture glue of the zoom package.  pic_get_window / pic_set_window are
 * Paul Heckbert's libpic window helpers on NVIDIA's abstract Pic class (pic.h), and CRaw is NVIDIA's raw-buffer Pic
 * implementation (reconstructed from the /Od twin in the 7.83 debug library).
 */

#include <string.h>

#include "simple.h"
#include "pic.h"
#include <dds/ConvertColor.h>

int CRaw::open(char *name, char *m)
{
    if (m[0] == 'r')
        mode = 1;
    else
        mode = 2;
    return 0;
}

void CRaw::close()
{
    if (mode == 2 && data)
    {
        delete data;
        data = 0;
    }
}

void CRaw::clear_rgba(Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a)
{
    unsigned char *row = data;

    if (nchan == 3)
    {
        for (int y = 0; y < height; y++)
        {
            unsigned char *p = row;
            for (int x = 0; x < width; x++)
            {
                p[0] = b;
                p[1] = g;
                p[2] = r;
                p[3] = 255;
                p += 3;
            }
            row += pitch;
        }
    }
    else if (nchan == 4)
    {
        for (int y = 0; y < height; y++)
        {
            unsigned char *p = row;
            for (int x = 0; x < width; x++)
            {
                p[0] = b;
                p[1] = g;
                p[2] = r;
                p[3] = a;
                p += 4;
            }
            row += pitch;
        }
    }
}

char *CRaw::get_name()
{
    return 0;
}

void CRaw::clear(Pixel1 pv)
{
    unsigned char *row = data;

    for (int y = 0; y < height; y++)
    {
        memset(row, pv, width);
        row += pitch;
    }
}

void CRaw::write_row(int y, int x0, int nx, Pixel1 *buf)
{
    unsigned char *p = data + y * pitch + x0 * nchan;
    memcpy(p, buf, nx);
}

void CRaw::write_row(int y, int x0, int nx, float *buf)
{
    unsigned char *p = data + y * pitch + x0 * nchan;

    for (int i = 0; i < nx; i++)
    {
        float v = *buf++;
        *p++ = (unsigned char)nvColorConvert::FloatToUnsigned(v);
    }
}

void CRaw::write_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf)
{
    if (nchan == 3)
    {
        unsigned char *p = data + y * pitch + x0 * nchan;
        for (int i = 0; i < nx; i++)
        {
            p[0] = buf->b;
            p[1] = buf->g;
            p[2] = buf->r;
            p += 3;
            buf++;
        }
    }
    else if (nchan == 4)
    {
        unsigned char *p = data + y * pitch + x0 * nchan;
        for (int i = 0; i < nx; i++)
        {
            p[0] = buf->b;
            p[1] = buf->g;
            p[2] = buf->r;
            p[3] = buf->a;
            buf++;
            p += 4;
        }
    }
}

int CRaw::get_nchan()
{
    return nchan;
}

void CRaw::get_box(int *ox, int *oy, int *dx, int *dy)
{
    if (mode == 1)
    {
        *ox = 0;
        *oy = 0;
        *dx = width;
        *dy = height;
    }
    else
    {
        *ox = PIC_UNDEFINED;
        *oy = PIC_UNDEFINED;
        *dx = PIC_UNDEFINED;
        *dy = PIC_UNDEFINED;
    }
}

Pixel1 CRaw::read_pixel(int x, int y)
{
    unsigned char *p = data + y * pitch + x * nchan;
    return *p;
}

void CRaw::read_pixel_rgba(int x, int y, Pixel1_rgba *pv)
{
    unsigned char *p = data + y * pitch + x * nchan;
    pv->b = p[0];
    pv->g = p[1];
    pv->r = p[2];
    pv->a = p[3];
}

void CRaw::read_row(int y, int x0, int nx, Pixel1 *buf)
{
    unsigned char *p = data + y * pitch + x0 * nchan;
    memcpy(buf, p, nx);
}

void CRaw::read_row(int y, int x0, int nx, float *buf)
{
    unsigned char *p = data + y * pitch + x0 * nchan;

    for (int i = 0; i < nx; i++)
    {
        *buf++ = nvColorConvert::UnsignedToFloat(*p++);
    }
}

void CRaw::read_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf)
{
    if (nchan == 3)
    {
        unsigned char *p = data + y * pitch + x0 * nchan;
        for (int i = 0; i < nx; i++)
        {
            buf->b = p[0];
            buf->g = p[1];
            buf->r = p[2];
            buf->a = 255;
            p += 3;
            buf++;
        }
    }
    else if (nchan == 4)
    {
        unsigned char *p = data + y * pitch + x0 * nchan;
        for (int i = 0; i < nx; i++)
        {
            buf->b = p[0];
            buf->g = p[1];
            buf->r = p[2];
            buf->a = p[3];
            p += 4;
            buf++;
        }
    }
}

void CRaw::set_nchan(int ch)
{
    nchan = ch;
}

void CRaw::set_box(int ox, int oy, int dx, int dy)
{
    if (mode == 2)
    {
        width = ox + dx;
        height = oy + dy;
    }
}

void CRaw::write_pixel(int x, int y, Pixel1 v)
{
    unsigned char *p = data + y * pitch + x * nchan;
    *p = v;
}

void CRaw::write_pixel_rgba(int x, int y, Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a)
{
    unsigned char *p = data + y * pitch + x * nchan;
    p[0] = b;
    p[1] = g;
    p[2] = r;
    p[3] = a;
}

void CRaw::CreateImage(int w, int h, int ch)
{
    mode = 2;
    width = w;
    height = h;
    nchan = ch;
    pitch = w * ch;
    data = new unsigned char[width * height * nchan];
}

void CRaw::FreeImage()
{
    if (mode == 2)
    {
        width = 0;
        height = 0;
        nchan = 0;
        pitch = 0;
        if (data)
            delete data;
        data = 0;
    }
}

void CRaw::SetImageData(unsigned char *d, int w, int h, int p, int ch)
{
    mode = 1;
    width = w;
    height = h;
    nchan = ch;
    pitch = p;
    data = d;
}

void CRaw::read_row_rgba(int y, int x0, int nx, fpPixel *buf)
{
}

void CRaw::write_row_rgba(int y, int x0, int nx, fpPixel *buf)
{
}

/*
 * pic_get_window: get the window of picture p (allocate one if win is NULL)
 */
Window *pic_get_window(Pic *p, Window *win)
{
    int nx, ny;

    if (!win) ALLOC(win, Window, 1);
    p->get_box(&win->x0, &win->y0, &nx, &ny);
    win->x1 = win->x0+nx-1;
    win->y1 = win->y0+ny-1;
    return win;
}

/*
 * pic_set_window: set the window of picture p
 */
void pic_set_window(Pic *p, Window *win)
{
    p->set_box(win->x0, win->y0, win->x1-win->x0+1, win->y1-win->y0+1);
}
