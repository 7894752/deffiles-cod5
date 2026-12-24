/* zoom.h: class Zoom - Heckbert's zoom package as NVIDIA's C++ class */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source reconstruction.  Base text: Paul Heckbert's
 * zoom 1.3 (zoom/zoom.c, zoom/scanline.c, libpic/window.c); NVIDIA turned the file-level routines into members of
 * class Zoom and the zoom.c globals into data members.  Members are added here as the zoom / scanline / window objects
 * are reconstructed.  Data member offsets are measured from the code (scanline.obj +0x10, zoom.obj +0x18 / +0x1C);
 * the names of members no reconstructed code reads yet are Heckbert's zoom.c globals in their original order.
 */

#ifndef ZOOM_HDR
#define ZOOM_HDR

#include "window.h"
#include "scanline.h"

class Filt;

typedef struct {	/* SOURCE TO DEST COORDINATE MAPPING */
    double sx, sy;	/* x and y scales */
    double tx, ty;	/* x and y translations */
    double ux, uy;	/* x and y offset used by MAP, private fields */
} Mapping;

typedef struct {	/* ZOOM-SPECIFIC FILTER PARAMETERS */
    double scale;	/* filter scale (spacing between centers in a space) */
    double supp;	/* scaled filter support radius */
    int wid;		/* filter width: max number of nonzero samples */
} Filtpar;

class Zoom {
public:
    /* inline in the 7.83 header (COMDATs of dxtlib.obj / fp.obj; bodies from the /Od twins) */
    void SetOutSize(int type)
    {
        pixeltype = type;
    }

    Zoom()
    {
        premultiplied = false;
        zoom_quiet = 0;
        zoom_coerce = true;
        zoom_xy = PIC_UNDEFINED;
        zoom_trimzeros = 1;
        nzero = 0;
        ntot = 0;
        nzmax = 0;
        pixeltype = 0;
    }

    void zprintf(char *fmt, ...);
    void zoom_error(char *fmt, ...);
    void zoom_error(int code);

    /* window.cpp */
    void window_set(int x0, int y0, int x1, int y1, Window *a);
    int window_clip(Window *a, Window *b);
    void window_intersect(Window *a, Window *b, Window *c);
    int window_overlap(Window *a, Window *b);
    void window_print(char *str, Window *a);
    void window_box_intersect(Window_box *a, Window_box *b, Window_box *c);
    void window_box_print(char *str, Window_box *a);
    void window_box_set_max(Window_box *a);
    void window_box_set_size(Window_box *a);

    /* scanline.cpp */
    void scanline_alloc(Scanline *buf, int type, int len);
    void scanline_free(Scanline *buf);
    void scanline_zero(Scanline *buf);
    void scanline_read(Pic *p, int x0, int y0, Scanline *buf);
    void scanline_write(Pic *p, int x0, int y0, Scanline *buf);
    void scanline_filter(int shift, Weighttab *wtab, Scanline *abuf, Scanline *bbuf);
    void scanline_accum(double weight, Scanline *abuf, Scanline *bbuf);
    void scanline_shift(int shift, Scanline *abuf, Scanline *bbuf);

    void pixel12_filter(int bn, int shift, Weighttab *wtab, Pixel1 *abuf, Pixel2 *bbuf);
    void pixel41_filter(int bn, int shift, Weighttab *wtab, float *abuf, Pixel1 *bbuf);
    void pixel11_rgba_filter(int bn, int shift, Weighttab *wtab, Pixel1_rgba *abuf, Pixel1_rgba *bbuf);
    void pixel12_rgba_filter(int bn, int shift, Weighttab *wtab, Pixel1_rgba *abuf, Pixel2_rgba *bbuf);
    void pixel41_rgba_filter(int bn, int shift, Weighttab *wtab, fpPixel *abuf, Pixel1_rgba *bbuf);
    void pixel44_rgba_filter(int bn, int shift, Weighttab *wtab, fpPixel *abuf, fpPixel *bbuf);
    void pixel14_accum(int n, double weight, Pixel1 *buf, float *accum);
    void pixel24_accum(int n, double weight, Pixel2 *buf, float *accum);
    void pixel14_rgba_accum(int n, double weight, Pixel1_rgba *buf, fpPixel *accum);
    void pixel24_rgba_accum(int n, double weight, Pixel2_rgba *buf, fpPixel *accum);
    void pixel44_rgba_accum(int n, double weight, fpPixel *buf, fpPixel *accum);
    void pixel41_shift(int n, int shift, float *accum, Pixel1 *bbuf);
    void pixel41_rgba_shift(int n, int shift, fpPixel *accum, Pixel1_rgba *bbuf);
    void pixel44_rgba_shift(int n, int shift, fpPixel *accum, fpPixel *bbuf);

    /* zoom.cpp */
    void zoom_unfiltered_mono4(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap);
    void zoom_unfiltered_mono(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap);
    void zoom_unfiltered_rgb4(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap);
    void zoom_unfiltered_rgb(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap);
    void zoom_filtered_xy(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, Filt *xfilt, Filtpar *ax,
			  Filt *yfilt, Filtpar *ay);
    void zoom_filtered_yx(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, Filt *xfilt, Filtpar *ax,
			  Filt *yfilt, Filtpar *ay);
    void zoom_unfiltered(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m);
    void zoom_continuous(Pic *apic, Window_box *awin, Pic *bpic, Window_box *bwin, Mapping *m, Filt *xfilt, Filt *yfilt);
    void zoom(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Filt *xfilt, Filt *yfilt);
    void zoom_opt(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Filt *xfilt, Filt *yfilt, int square, int intscale);

private:
    Filt *simplify_filter(char *dim, bool coerce, Filt *filter, Filtpar *a, double s, double u);
    void make_weighttab(int b, double cen, Filt *filter, Filtpar *ap, int len, int trimzeros, Weighttab *wtab);
    void make_map_table(double scale, double tran, double asupp, int a0, int b0, int bn, int overlap, int *map);
    void statistics();

public:

    int nzero, ntot, nzmax;	/* +0x00: statistics counters (zoom.c statics) */
    int pixeltype;		/* +0x0C: PIXEL1 or PIXEL4, channel type of the scanline buffers */
    bool premultiplied;		/* +0x10: rgba data carries premultiplied alpha (scanline accumulation) */
    int zoom_quiet;		/* +0x14 */
    bool zoom_coerce;		/* +0x18: simplify filters if possible? */
    int zoom_xy;		/* +0x1C: filter x before y (1) or vice versa (0)? */
    int zoom_trimzeros;		/* +0x20: trim zeros in x filter weight tables? */
};

#endif
