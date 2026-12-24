/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: CFloat, the fpPixel picture "device" of NVIDIA's zoom port (Paul Heckbert's Pic interface, pic.h)
 * that feeds and receives the filtered float images.  Class, member function names and signatures from the 7.83 objects'
 * symbols (zfloat.obj; the inline constructor / destructor and the vtable live in fp.obj and dxtlib.obj); the data member
 * layout (+0x08 open mode, +0x0C image, +0x18 gamma-corrected copy, +0x24 box) is measured from the code, the member names
 * are guesses.
 */

#ifndef ZFLOAT_H
#define ZFLOAT_H

#include <dds/tPixel.h>
#include <dds/ConvertColor.h>

#include "pic.h"


class CFloat : public Pic
{
public:
    int mode;                       /* 1 = read (open "r"), 2 = write */
    nvMatrix<fpPixel> image;
    nvMatrix<fpPixel> lockImage;    /* gamma corrected copy handed out by Lock */
    int ox, oy, dx, dy;             /* box set by set_box */

    CFloat()
    {
        mode = 0;
        image.clear();
        lockImage.clear();
        type = 2;
    }

    int open(char *name, char *mode);
    void close();

    char *get_name();
    void clear(Pixel1 pv);
    void clear_rgba(Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a);

    void set_nchan(int nchan);
    void set_box(int ox, int oy, int dx, int dy);
    void write_pixel(int x, int y, Pixel1 v);
    void write_pixel_rgba(int x, int y, Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a);
    void write_row(int y, int x0, int nx, Pixel1 *buf);
    void write_row(int y, int x0, int nx, float *buf);
    void write_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf);
    void write_row_rgba(int y, int x0, int nx, fpPixel *buf);

    int get_nchan();
    void get_box(int *ox, int *oy, int *dx, int *dy);
    Pixel1 read_pixel(int x, int y);
    void read_pixel_rgba(int x, int y, Pixel1_rgba *pv);
    void read_row(int y, int x0, int nx, Pixel1 *buf);
    void read_row(int y, int x0, int nx, float *buf);
    void read_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf);
    void read_row_rgba(int y, int x0, int nx, fpPixel *buf);

    void CreateImage(int width, int height);
    void SetImageData(nvMatrix<fpPixel> &src, float gamma);
    void FreeImage();
    nvMatrix<fpPixel> &Lock(float gamma);
    void UnLock();
};

#endif
