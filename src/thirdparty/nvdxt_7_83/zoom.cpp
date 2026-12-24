/*
 * zoom: subroutines for arbitrary-scale, filtered zoom of a picture
 *
 * Paul Heckbert	12 Sept 1988
 * UC Berkeley
 * ph@miro.berkeley.edu
 */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of zoom.obj.  Base text: Paul Heckbert's zoom/zoom.c (the 1988 revision whose rcsid the 7.83
 * object carries; the zoom-1.3 text is the guide); NVIDIA's version is a set of class Zoom members working with double
 * filter weights and float / fpPixel scanlines (pixel type in Zoom::pixeltype), without the diagnostic printing.
 */

static char rcsid[] = "$Header: zoom.c,v 3.0 88/10/10 13:52:07 ph Locked $";

#include <math.h>

#include "simple.h"
#include "filt.h"
#include "zoom.h"

#define EPSILON 1e-7			/* error tolerance */
#define UNDEF PIC_UNDEFINED

#define WEIGHTBITS  0			/* # bits in filter coefficients */
#define FINALSHIFT  (2*WEIGHTBITS-CHANBITS) /* shift after x&y filter passes */
#define WEIGHTONE  (1<<WEIGHTBITS)	/* filter weight of one */

#define INTEGER(x) (fabs((x)-floor((x)+.5)) < EPSILON)	/* is x an integer? */

/* the mapping from discrete dest coord b to continuous source coord: */
#define MAP(b, scale, offset)  (((b)+(offset))/(scale))

void
Zoom::zoom(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Filt *xfilt, Filt *yfilt)
{
    Mapping map;

    window_box_set_size(a);
    window_box_set_size(b);
    if (a->nx<=0 || a->ny<=0) return;
    map.sx = (double)b->nx/a->nx;
    map.sy = (double)b->ny/a->ny;
    map.tx = b->x0-.5 - map.sx*(a->x0-.5);
    map.ty = b->y0-.5 - map.sy*(a->y0-.5);
    zoom_continuous(apic, a, bpic, b, &map, xfilt, yfilt);
}

/*
 * zoom_opt: window-to-window zoom with options.
 * Like zoom() but has options to make mapping square (preserve pixel shape)
 * and round to the next lowest integer scale factor.
 */

void
Zoom::zoom_opt(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Filt *xfilt, Filt *yfilt, int square, int intscale)
{
    Mapping map;

    if (b->x0==UNDEF) {
	zprintf("zoom_opt: undefined window for dest %s: ",
	    bpic->get_name());
	window_print("", (Window *)b);
	zprintf("\n");
	zoom_error(1);
    }
    window_box_set_size(a);
    window_box_set_size(b);
    if (a->nx<=0 || a->ny<=0) return;
    map.sx = (double)b->nx/a->nx;
    map.sy = (double)b->ny/a->ny;
    if (square) {
	if (map.sx>map.sy) {	/* use the smaller scale for both sx and sy */
	    map.sx = map.sy;
	    b->nx = (int) ceil(a->nx*map.sx);
	}
	else {
	    map.sy = map.sx;
	    b->ny = (int) ceil(a->ny*map.sy);
	}
    }
    if (intscale) {
	if (map.sx>1.) {
	    map.sx = floor(map.sx);
	    b->nx = (int) ceil(a->nx*map.sx);
	}
	if (map.sy>1.) {
	    map.sy = floor(map.sy);
	    b->ny = (int) ceil(a->ny*map.sy);
	}
    }
    window_box_set_max(b);
    map.tx = b->x0-.5 - map.sx*(a->x0-.5);
    map.ty = b->y0-.5 - map.sy*(a->y0-.5);
    zoom_continuous(apic, a, bpic, b, &map, xfilt, yfilt);
}

void
Zoom::zoom_continuous(Pic *apic, Window_box *awin, Pic *bpic, Window_box *bwin, Mapping *m, Filt *xfilt, Filt *yfilt)
{
    int xy;
    Window_box a, b, bc, t;
    Filtpar ax, ay;

    /* we consider 3 channel and 4 channel to be the same */
    if ((apic->get_nchan()==1) != (bpic->get_nchan()==1)) {
	zprintf("zoom_continuous: source has %d channels, dest has %d channels\n",
	    apic->get_nchan(), bpic->get_nchan());
	return;
    }
    if (m->sx<=0. || m->sy<=0.) {
	zprintf("zoom_continuous: negative scales not allowed\n");
	return;
    }

    a = *awin;
    b = *bwin;
    window_box_set_size(&a);
    window_box_set_size(&b);

    /*
     * find scale of filter in a space (source space)
     * when minifying, ascale=1/scale, but when magnifying, ascale=1
     */
    ax.scale = xfilt->blur*ZMax(1., 1./m->sx);
    ay.scale = yfilt->blur*ZMax(1., 1./m->sy);
    /*
     * find support radius of scaled filter
     * if ax.supp and ay.supp are both <=.5 then we've got point sampling.
     * Point sampling is essentially a special filter whose width is fixed
     * at one source pixel.
     */
    ax.supp = ZMax(.5, ax.scale*xfilt->supp);
    ay.supp = ZMax(.5, ay.scale*yfilt->supp);
    ax.wid = (int) ceil(2.*ax.supp);
    ay.wid = (int) ceil(2.*ay.supp);

    /* clip source and dest windows against their respective pictures */
    window_box_intersect(&a, (Window_box *)pic_get_window(apic, (Window *)&t), &a);
    if (pic_get_window(bpic, (Window *)&t)->x0 != UNDEF)
	window_box_intersect(&b, &t, &b);

    /* find valid dest window (transformed source + support margin) */
    bc.x0 = (int) ceil(m->sx*(a.x0-ax.supp)+m->tx+EPSILON);
    bc.y0 = (int) ceil(m->sy*(a.y0-ay.supp)+m->ty+EPSILON);
    bc.x1 = (int) floor(m->sx*(a.x1+ax.supp)+m->tx-EPSILON);
    bc.y1 = (int) floor(m->sy*(a.y1+ay.supp)+m->ty-EPSILON);
    window_box_set_size(&bc);

    if (b.x0<bc.x0 || b.x1>bc.x1 || b.y0<bc.y0 || b.y1>bc.y1) {
	/* requested dest window lies outside the valid dest, so clip dest */
	window_box_print("    clipping odst=", &b);
	window_box_print(" to ", &bc);
	zprintf("\n");
	window_box_intersect(&b, &bc, &b);
    }
    pic_set_window(bpic, (Window *)&b);

    /* compute offsets for MAP (these will be .5 if zoom() routine was called)*/
    m->ux = b.x0-m->sx*(a.x0-.5)-m->tx;
    m->uy = b.y0-m->sy*(a.y0-.5)-m->ty;

    if (a.nx<=0 || a.ny<=0 || b.nx<=0 || b.ny<=0) return;

    /* check for high-level simplifications of filter */
    xfilt = simplify_filter("x", zoom_coerce, xfilt, &ax, m->sx, m->ux);
    yfilt = simplify_filter("y", zoom_coerce, yfilt, &ay, m->sy, m->uy);

    /*
     * decide which filtering order (xy or yx) is faster for this mapping by
     * counting convolution multiplies
     */
    xy = zoom_xy!=UNDEF ? zoom_xy :
	b.nx*(a.ny*ax.wid+b.ny*ay.wid) < b.ny*(b.nx*ax.wid+a.nx*ay.wid);

    /* choose the appropriate filtering routine */
    if (str_eq(xfilt->name, "point") && str_eq(yfilt->name, "point"))
	zoom_unfiltered(apic, &a, bpic, &b, m);
    else if (xy)
	zoom_filtered_xy(apic, &a, bpic, &b, m, xfilt, &ax, yfilt, &ay);
    else
	zoom_filtered_yx(apic, &a, bpic, &b, m, xfilt, &ax, yfilt, &ay);
}

/*----------------------------------------------------------------------
 * zoom: simplest entry point; window-to-window zoom.
 * Zoom window a of apic to window b of bpic using the specified filters.
 * Window a represents the pixels with x in [a->x0..a->x1]
 * and y in [a->y0..a->y1], (ranges are inclusive).  Likewise for b.
 * apic and bpic may be equal and a and b may overlap, no sweat.
 */

Filt *
Zoom::simplify_filter(char *dim, bool coerce, Filt *filter, Filtpar *a, double s, double u)
{
    zprintf("");
    if (coerce && (a->supp<=.5 ||
	filter->cardinal && INTEGER(1./a->scale) && INTEGER(1./(s*a->scale))
	&& INTEGER((u/s-.5)/a->scale))) {
	    filter = filt_find("point");
	    a->scale = 1.;
	    a->supp = .5;
	    a->wid = 1;
	}
    return filter;
}

/*----------------------------------------------------------------------*/

/*
 * make_weighttab: sample the continuous filter, scaled by ap->scale and
 * positioned at continuous source coordinate cen, for source coordinates in
 * the range [0..len-1], writing the weights into wtab.
 * Scale the weights so they sum to WEIGHTONE, and trim leading and trailing
 * zeros if trimzeros!=0.
 * b is the dest coordinate (for diagnostics).
 */

void
Zoom::zoom_unfiltered(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m)
{
    int overlap;

    /* do source and dest windows overlap? */
    overlap = apic==bpic && window_box_overlap(a, b);

    /*
     * note: We have only x-resample before y-resample versions of the
     * unfiltered zoom case; we could optimize further by creating
     * y-resample before x-resample versions.
     */
    if (apic->type == PIXEL4) {
	if (apic->get_nchan()==1)
	    zoom_unfiltered_mono4(apic, a, bpic, b, m, overlap);
	else
	    zoom_unfiltered_rgb4 (apic, a, bpic, b, m, overlap);
    }
    else {
	if (apic->get_nchan()==1)
	    zoom_unfiltered_mono(apic, a, bpic, b, m, overlap);
	else
	    zoom_unfiltered_rgb (apic, a, bpic, b, m, overlap);
    }
}

/*
 * zoom_continuous: zoom with explicit, continuous scale&tran control.
 * Zoom according to the mapping defined in m,
 * reading from window awin of apic and writing to window bwin of bpic.
 * Like zoom but allows continuous, subpixel scales and translates.
 * Meaning of m is explained above.  Pixels in the dest window bwin outside
 * of the support of the mapped source window will be left unchanged.
 * Scales in m should be positive.
 */

void
Zoom::zoom_unfiltered_mono4(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap)
{
    int byi, by, ay, ayold, bx, ax;
    float *abuf, *bbuf, *bp;	/* source and dest scanline buffers */
    float **xmap, **xp;		/* mapping from abuf to bbuf (optimization) */
    int *ymap;			/* order of dst y coords that avoids feedback */
    char *linewritten;		/* has scanline y been written? (debugging) */

    ALLOC(abuf, float, a->nx);
    ALLOC(bbuf, float, b->nx);
    ALLOC(xmap, float *, b->nx);
    ALLOC(ymap, int, b->ny);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, .5, a->y0, b->y0, b->ny, overlap, ymap);

    for (bx=0; bx<b->nx; bx++) {
	ax = (int) MAP(bx, m->sx, m->ux);
	xmap[bx] = &abuf[ax];
    }

    ayold = -1;		/* impossible value for ay */
    for (byi=0; byi<b->ny; byi++) {
	by = ymap[byi];
	ay = (int) MAP(by, m->sy, m->uy);
	/* scan line a.y0+ay goes to b.y0+by */
	if (ay!=ayold) {		/* new scan line; read it in */
	    ayold = ay;
	    /* read scan line into abuf */
	    apic->read_row(a->y0+ay, a->x0, a->nx, abuf);
	    /* resample in x */
	    for (bp=bbuf, xp=xmap, bx=0; bx<b->nx; bx++)
		*bp++ = **xp++;
	}
	bpic->write_row(b->y0+by, b->x0, b->nx, bbuf);
	linewritten[b->y0+by] = 1;
    }
    delete [] abuf;
    delete [] bbuf;
    delete [] xmap;
    delete [] ymap;
}

/* zoom_unfiltered_mono: monochrome unfiltered zoom */

void
Zoom::zoom_unfiltered_mono(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap)
{
    int byi, by, ay, ayold, bx, ax;
    Pixel1 *abuf, *bbuf, *bp;	/* source and dest scanline buffers */
    Pixel1 **xmap, **xp;	/* mapping from abuf to bbuf (optimization) */
    int *ymap;			/* order of dst y coords that avoids feedback */
    char *linewritten;		/* has scanline y been written? (debugging) */

    ALLOC(abuf, Pixel1, a->nx);
    ALLOC(bbuf, Pixel1, b->nx);
    ALLOC(xmap, Pixel1 *, b->nx);
    ALLOC(ymap, int, b->ny);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, .5, a->y0, b->y0, b->ny, overlap, ymap);

    for (bx=0; bx<b->nx; bx++) {
	ax = (int) MAP(bx, m->sx, m->ux);
	xmap[bx] = &abuf[ax];
    }

    ayold = -1;		/* impossible value for ay */
    for (byi=0; byi<b->ny; byi++) {
	by = ymap[byi];
	ay = (int) MAP(by, m->sy, m->uy);
	/* scan line a.y0+ay goes to b.y0+by */
	if (ay!=ayold) {		/* new scan line; read it in */
	    ayold = ay;
	    /* read scan line into abuf */
	    apic->read_row(a->y0+ay, a->x0, a->nx, abuf);
	    /* resample in x */
	    for (bp=bbuf, xp=xmap, bx=0; bx<b->nx; bx++)
		*bp++ = **xp++;
	}
	bpic->write_row(b->y0+by, b->x0, b->nx, bbuf);
	linewritten[b->y0+by] = 1;
    }
    delete [] abuf;
    delete [] bbuf;
    delete [] xmap;
    delete [] ymap;
}

/* zoom_unfiltered_rgb4: color unfiltered zoom of floating point pictures */

void
Zoom::zoom_unfiltered_rgb4(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap)
{
    int byi, by, ay, ayold, bx, ax;
    fpPixel *abuf, *bbuf, *bp;	/* source and dest scanline buffers */
    fpPixel **xmap, **xp;	/* mapping from abuf to bbuf */
    int *ymap;			/* order of dst y coords that avoids feedback */
    char *linewritten;		/* has scanline y been written? (debugging) */

    ALLOC(abuf, fpPixel, a->nx);
    ALLOC(bbuf, fpPixel, b->nx);
    ALLOC(xmap, fpPixel *, b->nx);
    ALLOC(ymap, int, b->ny);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, .5, a->y0, b->y0, b->ny, overlap, ymap);

    for (bx=0; bx<b->nx; bx++) {
	ax = (int) MAP(bx, m->sx, m->ux);
	xmap[bx] = &abuf[ax];
    }

    ayold = -1;		/* impossible value for ay */
    for (byi=0; byi<b->ny; byi++) {
	by = ymap[byi];
	ay = (int) MAP(by, m->sy, m->uy);
	/* scan line a.y0+ay goes to b.y0+by */
	if (ay!=ayold) {		/* new scan line; read it in */
	    ayold = ay;
	    /* read scan line into abuf */
	    apic->read_row_rgba(a->y0+ay, a->x0, a->nx, abuf);
	    /* resample in x */
	    for (bp=bbuf, xp=xmap, bx=0; bx<b->nx; bx++)
		*bp++ = **xp++;
	}
	bpic->write_row_rgba(b->y0+by, b->x0, b->nx, bbuf);
	linewritten[b->y0+by] = 1;
    }
    delete [] abuf;
    delete [] bbuf;
    delete [] xmap;
    delete [] ymap;
}

/* zoom_unfiltered_rgb: color unfiltered zoom */

void
Zoom::zoom_unfiltered_rgb(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, int overlap)
{
    int byi, by, ay, ayold, bx, ax;
    Pixel1_rgba *abuf, *bbuf, *bp;	/* source and dest scanline buffers */
    Pixel1_rgba **xmap, **xp;		/* mapping from abuf to bbuf */
    int *ymap;			/* order of dst y coords that avoids feedback */
    char *linewritten;		/* has scanline y been written? (debugging) */

    ALLOC(abuf, Pixel1_rgba, a->nx);
    ALLOC(bbuf, Pixel1_rgba, b->nx);
    ALLOC(xmap, Pixel1_rgba *, b->nx);
    ALLOC(ymap, int, b->ny);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, .5, a->y0, b->y0, b->ny, overlap, ymap);

    for (bx=0; bx<b->nx; bx++) {
	ax = (int) MAP(bx, m->sx, m->ux);
	xmap[bx] = &abuf[ax];
    }

    ayold = -1;		/* impossible value for ay */
    for (byi=0; byi<b->ny; byi++) {
	by = ymap[byi];
	ay = (int) MAP(by, m->sy, m->uy);
	/* scan line a.y0+ay goes to b.y0+by */
	if (ay!=ayold) {		/* new scan line; read it in */
	    ayold = ay;
	    /* read scan line into abuf */
	    apic->read_row_rgba(a->y0+ay, a->x0, a->nx, abuf);
	    /* resample in x */
	    for (bp=bbuf, xp=xmap, bx=0; bx<b->nx; bx++)
		*bp++ = **xp++;
	}
	bpic->write_row_rgba(b->y0+by, b->x0, b->nx, bbuf);
	linewritten[b->y0+by] = 1;
    }
    delete [] abuf;
    delete [] bbuf;
    delete [] xmap;
    delete [] ymap;
}

/*----------------------------------------------------------------------*/

/*
 * zoom_filtered_xy: filtered zoom, xfilt before yfilt
 *
 * note: when calling make_weighttab, we can trim leading and trailing
 * zeros from the x weight buffers as an optimization,
 * but not for y weight buffers since the split formula is anticipating
 * a constant amount of buffering of source scanlines;
 * trimming zeros in yweight could cause feedback.
 */

void
Zoom::zoom_filtered_xy(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, Filt *xfilt, Filtpar *ax,
		       Filt *yfilt, Filtpar *ay)
{
    int ayf, bx, byi, by, overlap, nchan;

    Scanline abbuf;		/* src&dst scanline bufs */
    Scanline accum;		/* accumulator buf for yfilt */
    Scanline *linebuf, *tbuf;	/* circular buf of active lines */

    int *ymap;			/* order of dst y coords that avoids feedback */
    Weighttab *xweights;	/* sampled filter at each dst x pos; for xfilt*/
    double *xweightbuf, *xwp;	/* big block of memory addressed by xweights */
    Weighttab yweight;		/* a single sampled filter for current y pos */
    char *linewritten;		/* has scanline y been written? (debugging) */

    nchan = apic->get_nchan()==1 ? PIXEL_MONO : PIXEL_RGB;
    scanline_alloc(&abbuf, pixeltype|nchan, ZMax(a->nx, b->nx));
    scanline_alloc(&accum, PIXEL4|nchan, b->nx);
    ALLOC(linebuf, Scanline, ay->wid);
    /* construct circular buffer of ay->wid intermediate scanlines */
    for (ayf=0; ayf<ay->wid; ayf++) {
	scanline_alloc(&linebuf[ayf], pixeltype|nchan, b->nx);
	linebuf[ayf].y = -1;		/* mark scanline as unread */
    }

    ALLOC(ymap, int, b->ny);
    ALLOC(xweights, Weighttab, b->nx);
    ALLOC(xweightbuf, double, b->nx*ax->wid);
    ALLOC(yweight.weight, double, ay->wid);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* do source and dest windows overlap? */
    overlap = apic==bpic && window_box_overlap(a, b);

    /*
     * prepare a weighttab (a sampled filter for source pixels) for
     * each dest x position
     */
    for (xwp=xweightbuf, bx=0; bx<b->nx; bx++, xwp+=ax->wid) {
	xweights[bx].weight = xwp;
	make_weighttab(b->x0+bx, MAP(bx, m->sx, m->ux),
	    xfilt, ax, a->nx, zoom_trimzeros, &xweights[bx]);
    }

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, ay->supp, a->y0, b->y0, b->ny, overlap,
	ymap);

    for (byi=0; byi<b->ny; byi++) {	/* loop over dest scanlines */
	by = ymap[byi];
	/* prepare a weighttab for dest y position by */
	make_weighttab(b->y0+by, MAP(by, m->sy, m->uy),
	    yfilt, ay, a->ny, 0, &yweight);
	scanline_zero(&accum);

	/* loop over source scanlines that influence this dest scanline */
	for (ayf=yweight.i0; ayf<yweight.i1; ayf++) {
	    tbuf = &linebuf[ayf % ay->wid];
	    if (tbuf->y != ayf) {	/* scanline needs to be read in */
		tbuf->y = ayf;
		/* read source scanline into abbuf */
		abbuf.len = a->nx;
		scanline_read(apic, a->x0, a->y0+ayf, &abbuf);
		/* and filter it into the appropriate line of linebuf (xfilt) */
		scanline_filter(CHANBITS, xweights, &abbuf, tbuf);
	    }
	    /* add weighted tbuf into accum (these do yfilt) */
	    scanline_accum(yweight.weight[ayf-yweight.i0], tbuf, &accum);
	}

	/* shift accum down into abbuf and write out dest scanline */
	abbuf.len = b->nx;
	scanline_shift(FINALSHIFT, &accum, &abbuf);
	scanline_write(bpic, b->x0, b->y0+by, &abbuf);
	linewritten[b->y0+by] = 1;
    }

    scanline_free(&abbuf);
    scanline_free(&accum);
    for (ayf=0; ayf<ay->wid; ayf++)
	scanline_free(&linebuf[ayf]);
    delete [] ymap;
    delete [] linebuf;
    delete [] xweights;
    delete [] xweightbuf;
    delete [] yweight.weight;
    delete [] linewritten;
    statistics();
}

/* zoom_filtered_yx: filtered zoom, yfilt before xfilt */

void
Zoom::zoom_filtered_yx(Pic *apic, Window_box *a, Pic *bpic, Window_box *b, Mapping *m, Filt *xfilt, Filtpar *ax,
		       Filt *yfilt, Filtpar *ay)
{
    int ayf, bx, byi, by, overlap, nchan;

    Scanline bbuf;		/* dst scanline buf */
    Scanline accum;		/* accumulator buf for yfilt */
    Scanline *linebuf, *tbuf;	/* circular buf of active lines */

    int *ymap;			/* order of dst y coords that avoids feedback */
    Weighttab *xweights;	/* sampled filter at each dst x pos; for xfilt*/
    double *xweightbuf, *xwp;	/* big block of memory addressed by xweights */
    Weighttab yweight;		/* a single sampled filter for current y pos */
    char *linewritten;		/* has scanline y been written? (debugging) */

    nchan = apic->get_nchan()==1 ? PIXEL_MONO : PIXEL_RGB;
    scanline_alloc(&bbuf, pixeltype|nchan, b->nx);
    scanline_alloc(&accum, PIXEL4|nchan, a->nx);
    ALLOC(linebuf, Scanline, ay->wid);
    /* construct circular buffer of ay->wid intermediate scanlines */
    for (ayf=0; ayf<ay->wid; ayf++) {
	scanline_alloc(&linebuf[ayf], pixeltype|nchan, a->nx);
	linebuf[ayf].y = -1;		/* mark scanline as unread */
    }

    ALLOC(ymap, int, b->ny);
    ALLOC(xweights, Weighttab, b->nx);
    ALLOC(xweightbuf, double, b->nx*ax->wid);
    ALLOC(yweight.weight, double, ay->wid);
    ALLOC(linewritten, char, ZMax(a->y1, b->y1)+1);

    /* do source and dest windows overlap? */
    overlap = apic==bpic && window_box_overlap(a, b);

    /*
     * prepare a weighttab (a sampled filter for source pixels) for
     * each dest x position
     */
    for (xwp=xweightbuf, bx=0; bx<b->nx; bx++, xwp+=ax->wid) {
	xweights[bx].weight = xwp;
	make_weighttab(b->x0+bx, MAP(bx, m->sx, m->ux),
	    xfilt, ax, a->nx, zoom_trimzeros, &xweights[bx]);
    }

    /* if overlapping src & dst, find magic y ordering that avoids feedback */
    make_map_table(m->sy, m->ty, ay->supp, a->y0, b->y0, b->ny, overlap,
	ymap);

    for (byi=0; byi<b->ny; byi++) {     /* loop over dest scanlines */
	by = ymap[byi];
	/* prepare a weighttab for dest y position by */
	make_weighttab(b->y0+by, MAP(by, m->sy, m->uy),
	    yfilt, ay, a->ny, 0, &yweight);
	scanline_zero(&accum);

	/* loop over source scanlines that influence this dest scanline */
	for (ayf=yweight.i0; ayf<yweight.i1; ayf++) {
	    tbuf = &linebuf[ayf % ay->wid];
	    if (tbuf->y != ayf) {	/* scanline needs to be read in */
		tbuf->y = ayf;
		/* read source scanline into linebuf */
		scanline_read(apic, a->x0, a->y0+ayf, tbuf);
	    }
	    /* add weighted tbuf into accum (these do yfilt) */
	    scanline_accum(yweight.weight[ayf-yweight.i0], tbuf, &accum);
	}

	/* and filter it into the appropriate line of linebuf (xfilt) */
	scanline_filter(FINALSHIFT, xweights, &accum, &bbuf);
	/* and write out dest scanline in bbuf */
	scanline_write(bpic, b->x0, b->y0+by, &bbuf);
	linewritten[b->y0+by] = 1;
    }

    scanline_free(&bbuf);
    scanline_free(&accum);
    for (ayf=0; ayf<ay->wid; ayf++)
	scanline_free(&linebuf[ayf]);
    delete [] ymap;
    delete [] linebuf;
    delete [] xweights;
    delete [] xweightbuf;
    delete [] yweight.weight;
    delete [] linewritten;
    statistics();
}

/* zoom_unfiltered: do unfiltered zoom (point sampling) */


void
Zoom::make_weighttab(int b, double cen, Filt *filter, Filtpar *ap, int len, int trimzeros, Weighttab *wtab)
{
    zprintf("");
    int i0, i1, i, stillzero, lastnonzero = 0, nz;
    double *wp, t, sum;
    double den, sc, tr;

    /* find the source coord range of this positioned filter: [i0..i1-1] */
    i0 = (int) (cen-ap->supp+.5);
    i1 = (int) (cen+ap->supp+.5);
    if (i0>=len) i0 = len-1;
    if (i0<0) i0 = 0;
    if (i1>len) i1 = len;
    /* the range of source samples to buffer: */
    wtab->i0 = i0;
    wtab->i1 = i1;

    /* find scale factor sc to normalize the filter */
    for (den=0, i=i0; i<i1; i++)
	den += filt_func(filter, (i+.5-cen)/ap->scale);
    /* set sc so that sum of sc*func() is approximately WEIGHTONE */
    sc = den==0. ? WEIGHTONE : WEIGHTONE/den;

    /* compute the discrete, sampled filter coefficients */
    stillzero = trimzeros;
    for (sum=0, wp=wtab->weight, i=i0; i<i1; i++) {

	/* evaluate the filter function: */
	tr = sc*filt_func(filter, (i+.5-cen)/ap->scale);

	t = tr;
	if (stillzero && t==0) i0++;	/* find first nonzero */
	else {
	    stillzero = 0;
	    *wp++ = t;			/* add weight to table */
	    sum += t;
	    if (t!=0) lastnonzero = i;	/* find last nonzero */
	}
    }
    ntot += wtab->i1-wtab->i0;
    if (sum==0) {
	nz = wtab->i1-wtab->i0;
	wtab->i0 = (wtab->i0+wtab->i1) >> 1;
	wtab->i1 = wtab->i0+1;
	wtab->weight[0] = WEIGHTONE;
    }
    else {
	if (trimzeros) {		/* skip leading and trailing zeros */
	    /* set wtab->i0 and ->i1 to the nonzero support of the filter */
	    nz = wtab->i1-wtab->i0-(lastnonzero-i0+1);
	    wtab->i0 = i0;
	    wtab->i1 = i1 = lastnonzero+1;
	}
	else				/* keep leading and trailing zeros */
	    nz = 0;
	if (sum!=WEIGHTONE) {
	    /*
	     * Fudge the center slightly to make sum=WEIGHTONE exactly.
	     * Is this the best way to normalize a discretely sampled
	     * continuous filter?
	     */
	    i = (int) (cen+.5);
	    if (i<i0) i = i0; else if (i>=i1) i = i1-1;
	    t = WEIGHTONE-sum;
	    wtab->weight[i-i0] += t;	/* fudge center sample */
	}
    }
    if (nz>nzmax) nzmax = nz;
    nzero += nz;
}

/*
 * make_map_table:
 * construct a table for the mapping a = (b-t)/s for b-b0 in [0..bn-1]
 * ordered so that the buffer resampling operation
 *	    for (bi=0; bi<bn; bi++) {
 *		b = map[bi];
 *		a = MAP(b, scale, offset);
 *		buf[b] = buf[a];
 *	    }
 * can work IN PLACE without feedback
 *
 * a and b here are source and dest coordinates, in either x or y.
 * This is needed only if there is overlap between source and dest windows.
 */

void
Zoom::make_map_table(double scale, double tran, double asupp, int a0, int b0, int bn, int overlap, int *map)
{
    zprintf("");
    int split, b, i0;
    double z, u;

    /* find fixed point of mapping; let split=b-b0 at the point where a=b */

    if (overlap) {			/* source and dest windows overlap */
	if (scale==1.)			/* no scale change, translation only */
	    /* if moving left then scan to right, and vice versa */
	    split = a0<b0 ? 0 : bn;
	else {				/* magnify or minify */

	    /* THE MAGIC SPLIT FORMULA: */

	    if (scale>1.) {		/* magnify */
		/*
		 * choose integer nearest midpoint of valid interval:
		 *	x < split <= x+s/(s-1)
		 * where x=(tran+scale*asupp)/(1-scale)-b0
		 */
		split = (int) floor((tran+scale*asupp-.5)/(1.-scale)-b0+1.);
	    }
	    else {			/* minify */
		/*
		 * only one valid split pt in this case:
		 *	x <= split < x+1
		 * so we take extra care (x as above)
		 */
		split = (int) ceil((tran+scale*asupp)/(1.-scale)-b0);
		/*
		 * The above formula is perfect for exact arithmetic,
		 * but hardware roundoff can cause split to be one too big.
		 * Check for roundoff by simulating precisely the calculation
		 * of i0 in make_weighttab.
		 */
		u = b0-scale*(a0-.5)-tran;	/* recalculate offset */
		z = MAP(split-1, scale, u);	/* cen at b=split-1 */
		z = z-asupp+.5;
		i0 = (int) z;				/* i0 at b=split-1 */
		if (a0+i0>=b0+split)		/* feedback at b=split-1? */
		    split--;			/* correct for roundoff */
	    }
	    if (split<0) split = 0;
	    else if (split>bn) split = bn;
	}

	if (scale>=1.) {		/* magnify: scan in toward split */
	    for (b=0;    b<split;  b++) *map++ = b;
	    for (b=bn-1; b>=split; b--) *map++ = b;
	}
	else {				/* minify: scan out away from split */
	    for (b=split-1; b>=0;  b--) *map++ = b;
	    for (b=split;   b<bn;  b++) *map++ = b;
	}
    }
    else				/* no overlap; either order will work */
	for (b=0; b<bn; b++) *map++ = b;	/* we opt for forward order */
}

/* zoom_unfiltered_mono4: monochrome unfiltered zoom of floating point pictures */


void
Zoom::statistics()
{
}

void
Zoom::zoom_error(int code)
{
}

void
Zoom::zoom_error(char *fmt, ...)
{
}

void
Zoom::zprintf(char *fmt, ...)
{
}

/*
 * filter_simplify: check if our discrete sampling of an arbitrary continuous
 * filter, parameterized by the filter spacing (a->scale), its radius (a->supp),
 * and the scale and offset of the coordinate mapping (s and u), causes the
 * filter to reduce to point sampling.
 *
 * It reduces if support is less than 1 pixel or
 * if integer scale and translation, and filter is cardinal
 */
