/*
 * scanline: package of generic scanline operations
 * Performs various filtering operations on scanlines of pixels.
 * black&white or color, at 1, 2, or 4 bytes per pixel.
 * Operations are currently implemented for only a subset of the possible data
 * type combinations.
 *
 * Paul Heckbert	12 Sept 1988
 */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of scanline.obj.  Base text: Paul Heckbert's zoom/scanline.c (rcsid of the 1988 revision NVIDIA
 * used, from the 7.83 object); NVIDIA's version is a set of class Zoom members that accumulate in floating point
 * (float / fpPixel accumulators, double weights), adds the rgba variants pixel11/pixel44 and reports errors through
 * Zoom::zoom_error instead of exiting.
 */

static char rcsid[] = "$Header: scanline.c,v 3.0 88/10/10 13:51:11 ph Locked $";

#include "simple.h"
#include "zoom.h"

#define BYTES(buf) ((buf)->type&PIXEL_BYTESMASK)
#define CHAN(buf) ((buf)->type&PIXEL_CHANMASK)
#define TYPECOMB(type1, type2) ((type1)<<8 | (type2))

#define YOU_LOSE(routine) { \
    zoom_error("scanline_%s: bad scanline type: %d\n", routine, buf->type); \
    zoom_error(1); \
}

#define YOU_BLEW_IT(routine) { \
    zoom_error("scanline_%s: bad type combination: %d & %d\n", \
	routine, abuf->type, bbuf->type); \
    zoom_error(1); \
}

inline unsigned char clamp1(int x)
{
    if (x < 0)
	return 0;
    else if (x > CHANWHITE)
	return CHANWHITE;
    return x;
}

/*
 * scanline_alloc: allocate memory for scanline buf of the given type and length
 */
void
Zoom::scanline_alloc(Scanline *buf, int type, int len)
{
    buf->type = type;
    buf->len = len;
    switch (type) {
	case PIXEL_MONO|PIXEL1: ALLOC(buf->u.row1, Pixel1, len); break;
	case PIXEL_MONO|PIXEL2: ALLOC(buf->u.row2, Pixel2, len); break;
	case PIXEL_MONO|PIXEL4: ALLOC(buf->u.row4, float, len); break;
	case PIXEL_RGB |PIXEL1:
	    ALLOC(buf->u.row1_rgb, Scanline_rgb1, len); break;
	case PIXEL_RGB |PIXEL2:
	    ALLOC(buf->u.row2_rgb, Scanline_rgb2, len); break;
	case PIXEL_RGB |PIXEL4:
	    ALLOC(buf->u.row4_rgb, Scanline_rgb4, len); break;
	default: YOU_LOSE("alloc");
    }
}

/*
 * scanline_free: free the memory used by buf (but not buf itself)
 */
void
Zoom::scanline_free(Scanline *buf)
{
    switch (buf->type) {
	case PIXEL_MONO|PIXEL1: delete [] buf->u.row1; break;
	case PIXEL_MONO|PIXEL2: delete [] buf->u.row2; break;
	case PIXEL_MONO|PIXEL4: delete [] buf->u.row4; break;
	case PIXEL_RGB |PIXEL1: delete [] buf->u.row1_rgb; break;
	case PIXEL_RGB |PIXEL2: delete [] buf->u.row2_rgb; break;
	case PIXEL_RGB |PIXEL4: delete [] buf->u.row4_rgb; break;
	default: YOU_LOSE("ZOOM_FREE");
    }
}

/*
 * scanline_zero: zero a scanline
 */
void
Zoom::scanline_zero(Scanline *buf)
{
    switch (buf->type) {
	case PIXEL_MONO|PIXEL4:
	    memset(buf->u.row4, 0, buf->len*sizeof(float));
	    break;
	case PIXEL_RGB |PIXEL4:
	    memset(buf->u.row4_rgb, 0, buf->len*sizeof(Scanline_rgb4));
	    break;
	default:
	    YOU_LOSE("zero");
    }
}

/*
 * scanline_read: read buf->len pixels into buf starting at (x0,y0) in picture p
 */
void
Zoom::scanline_read(Pic *p, int x0, int y0, Scanline *buf)
{
    switch (buf->type) {
	case PIXEL_MONO|PIXEL1:
	    p->read_row(y0, x0, buf->len, buf->u.row1);
	    break;
	case PIXEL_RGB |PIXEL1:
	    p->read_row_rgba(y0, x0, buf->len, buf->u.row1_rgb);
	    break;
	case PIXEL_RGB |PIXEL4:
	    p->read_row_rgba(y0, x0, buf->len, buf->u.row4_rgb);
	    break;
	default:
	    YOU_LOSE("read");
    }
}

/*
 * scanline_write: write buf->len pixels from buf into pic p starting at (x0,y0)
 */
void
Zoom::scanline_write(Pic *p, int x0, int y0, Scanline *buf)
{
    switch (buf->type) {
	case PIXEL_MONO|PIXEL1:
	    p->write_row(y0, x0, buf->len, buf->u.row1);
	    break;
	case PIXEL_RGB |PIXEL1:
	    p->write_row_rgba(y0, x0, buf->len, buf->u.row1_rgb);
	    break;
	case PIXEL_RGB |PIXEL4:
	    p->write_row_rgba(y0, x0, buf->len, buf->u.row4_rgb);
	    break;
	default:
	    YOU_LOSE("write");
    }
}

/*
 * scanline_filter: convolve abuf with the sampled filter in wtab,
 * writing the result to bbuf
 * length of arrays taken to be bbuf->len
 */
void
Zoom::scanline_filter(int shift, Weighttab *wtab, Scanline *abuf, Scanline *bbuf)
{
    switch (TYPECOMB(abuf->type, bbuf->type)) {
	case TYPECOMB(PIXEL_MONO|PIXEL1, PIXEL_MONO|PIXEL2):
	    pixel12_filter(bbuf->len, shift, wtab, abuf->u.row1, bbuf->u.row2);
	    break;
	case TYPECOMB(PIXEL_MONO|PIXEL4, PIXEL_MONO|PIXEL1):
	    pixel41_filter(bbuf->len, shift, wtab, abuf->u.row4, bbuf->u.row1);
	    break;
	case TYPECOMB(PIXEL_RGB |PIXEL1, PIXEL_RGB |PIXEL1):
	    pixel11_rgba_filter(bbuf->len, shift, wtab,
		abuf->u.row1_rgb, bbuf->u.row1_rgb);
	    break;
	case TYPECOMB(PIXEL_RGB |PIXEL1, PIXEL_RGB |PIXEL2):
	    pixel12_rgba_filter(bbuf->len, shift, wtab,
		abuf->u.row1_rgb, bbuf->u.row2_rgb);
	    break;
	case TYPECOMB(PIXEL_RGB |PIXEL4, PIXEL_RGB |PIXEL1):
	    pixel41_rgba_filter(bbuf->len, shift, wtab,
		abuf->u.row4_rgb, bbuf->u.row1_rgb);
	    break;
	case TYPECOMB(PIXEL_RGB |PIXEL4, PIXEL_RGB |PIXEL4):
	    pixel44_rgba_filter(bbuf->len, shift, wtab,
		abuf->u.row4_rgb, bbuf->u.row4_rgb);
	    break;
	default:
	    YOU_BLEW_IT("filter");
    }
}

void
Zoom::pixel12_filter(int bn, int shift, Weighttab *wtab, Pixel1 *abuf, Pixel2 *bbuf)
{
    register int af;
    register double sum;
    register Pixel1 *ap;
    register double *wp;
    int b;

    for (b=0; b<bn; b++, wtab++) {
	for (sum=0, wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--)
		sum += *wp++ * *ap++;
	*bbuf++ = sum + .5;
    }
}

/*
 * scanline_accum: bbuf += weight*accum
 * length of arrays taken to be bbuf->len
 */
void
Zoom::scanline_accum(double weight, Scanline *abuf, Scanline *bbuf)
{
    if (weight==0) return;
    switch (abuf->type) {
	case PIXEL_MONO|PIXEL1:
	    pixel14_accum(bbuf->len, weight, abuf->u.row1, bbuf->u.row4);
	    break;
	case PIXEL_MONO|PIXEL2:
	    pixel24_accum(bbuf->len, weight, abuf->u.row2, bbuf->u.row4);
	    break;
	case PIXEL_RGB |PIXEL1:
	    pixel14_rgba_accum(bbuf->len, weight,
		abuf->u.row1_rgb, bbuf->u.row4_rgb);
	    break;
	case PIXEL_RGB |PIXEL2:
	    pixel24_rgba_accum(bbuf->len, weight,
		abuf->u.row2_rgb, bbuf->u.row4_rgb);
	case PIXEL_RGB |PIXEL4:
	    pixel44_rgba_accum(bbuf->len, weight,
		abuf->u.row4_rgb, bbuf->u.row4_rgb);
	    break;
	default:
	    YOU_BLEW_IT("accum");
    }
}

void
Zoom::pixel14_accum(int n, double weight, Pixel1 *buf, float *accum)
{
    for (; n>0; n--)
	*accum++ += (int)weight * *buf++;
}

void
Zoom::pixel24_accum(int n, double weight, Pixel2 *buf, float *accum)
{
    for (; n>0; n--)
	*accum++ += weight * *buf++;
}

void
Zoom::pixel14_rgba_accum(int n, double weight, Scanline_rgb1 *buf, Scanline_rgb4 *accum)
{
    if (premultiplied)
	return;

    for (; n>0; n--, accum++, buf++) {
	accum->a += weight * buf->a;
	accum->r += weight * buf->r;
	accum->g += weight * buf->g;
	accum->b += weight * buf->b;
    }
}

void
Zoom::pixel24_rgba_accum(int n, double weight, Scanline_rgb2 *buf, Scanline_rgb4 *accum)
{
    for (; n>0; n--, accum++, buf++) {
	accum->a += weight * buf->a;
	accum->r += weight * buf->r;
	accum->g += weight * buf->g;
	accum->b += weight * buf->b;
    }
}

void
Zoom::pixel44_rgba_accum(int n, double weight, Scanline_rgb4 *buf, Scanline_rgb4 *accum)
{
    if (premultiplied) {
	for (; n>0; n--, accum++, buf++) {
	    accum->a += buf->a * weight;
	    float alpha = buf->a;
	    accum->r += buf->r * weight * alpha;
	    accum->g += buf->g * weight * alpha;
	    accum->b += buf->b * weight * alpha;
	}
    }
    else {
	for (; n>0; n--, accum++, buf++) {
	    accum->a += buf->a * weight;
	    accum->r += buf->r * weight;
	    accum->g += buf->g * weight;
	    accum->b += buf->b * weight;
	}
    }
}

/*
 * scanline_shift: bbuf = abuf rounded to the type of bbuf
 * length of arrays taken to be bbuf->len
 */
void
Zoom::scanline_shift(int shift, Scanline *abuf, Scanline *bbuf)
{
    switch (abuf->type) {
	case PIXEL_MONO:
	    pixel41_shift(bbuf->len, shift, abuf->u.row4, bbuf->u.row1);
	    break;
	case PIXEL_RGB:
	    pixel41_rgba_shift(bbuf->len, shift,
		abuf->u.row4_rgb, bbuf->u.row1_rgb);
	    break;
	case PIXEL_RGB|PIXEL4:
	    pixel44_rgba_shift(bbuf->len, shift,
		abuf->u.row4_rgb, bbuf->u.row4_rgb);
	    break;
	default:
	    YOU_BLEW_IT("shift");
    }
}

void
Zoom::pixel41_filter(int bn, int shift, Weighttab *wtab, float *abuf, Pixel1 *bbuf)
{
    register int af;
    register float sum;
    register float *ap;
    register double *wp;
    int b;

    for (b=0; b<bn; b++, wtab++) {
	for (sum=0, wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--)
		sum += *ap++ * *wp++;
	*bbuf++ = clamp1(sum + .5f);
    }
}

void
Zoom::pixel41_shift(int n, int shift, float *accum, Pixel1 *bbuf)
{
    for (; n>0; n--)
	*bbuf++ = clamp1(*accum++ + .5f);
}

void
Zoom::pixel41_rgba_shift(int n, int shift, Scanline_rgb4 *accum, Scanline_rgb1 *bbuf)
{
    for (; n>0; n--, accum++, bbuf++) {
	bbuf->a = clamp1(accum->a + .5f);
	bbuf->r = clamp1(accum->r + .5f);
	bbuf->g = clamp1(accum->g + .5f);
	bbuf->b = clamp1(accum->b + .5f);
    }
}

void
Zoom::pixel44_rgba_shift(int n, int shift, Scanline_rgb4 *accum, Scanline_rgb4 *bbuf)
{
    for (; n>0; n--, accum++, bbuf++) {
	bbuf->a = accum->a;
	bbuf->r = accum->r;
	bbuf->g = accum->g;
	bbuf->b = accum->b;
    }
}

void
Zoom::pixel44_rgba_filter(int bn, int shift, Weighttab *wtab, Scanline_rgb4 *abuf, Scanline_rgb4 *bbuf)
{
    register Scanline_rgb4 *ap;
    register double *wp;
    register float sumr, sumg, sumb, suma;
    register int af;
    int b;

    for (b=0; b<bn; b++, wtab++, bbuf++) {
	sumr = sumg = sumb = suma = 0;
	for (wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--, wp++, ap++) {
		suma += ap->a * *wp;
		sumr += ap->r * *wp;
		sumg += ap->g * *wp;
		sumb += ap->b * *wp;
	    }
	bbuf->a = suma;
	bbuf->r = sumr;
	bbuf->g = sumg;
	bbuf->b = sumb;
    }
}

void
Zoom::pixel41_rgba_filter(int bn, int shift, Weighttab *wtab, Scanline_rgb4 *abuf, Scanline_rgb1 *bbuf)
{
    register Scanline_rgb4 *ap;
    register double *wp;
    register float sumr, sumg, sumb, suma;
    register int af;
    int b;

    for (b=0; b<bn; b++, wtab++, bbuf++) {
	sumr = sumg = sumb = suma = 0;
	for (wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--, wp++, ap++) {
		suma += ap->a * *wp;
		sumr += ap->r * *wp;
		sumg += ap->g * *wp;
		sumb += ap->b * *wp;
	    }
	bbuf->a = clamp1(suma + .5f);
	bbuf->r = clamp1(sumr + .5f);
	bbuf->g = clamp1(sumg + .5f);
	bbuf->b = clamp1(sumb + .5f);
    }
}

void
Zoom::pixel12_rgba_filter(int bn, int shift, Weighttab *wtab, Scanline_rgb1 *abuf, Scanline_rgb2 *bbuf)
{
    register Scanline_rgb1 *ap;
    register double *wp;
    register float sumr, sumg, sumb, suma;
    register int af;
    int b;

    for (b=0; b<bn; b++, wtab++, bbuf++) {
	sumr = sumg = sumb = suma = 0;
	for (wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--, wp++, ap++) {
		suma += *wp * ap->a;
		sumr += *wp * ap->r;
		sumg += *wp * ap->g;
		sumb += *wp * ap->b;
	    }
	bbuf->a = suma + .5f;
	bbuf->r = sumr + .5f;
	bbuf->g = sumg + .5f;
	bbuf->b = sumb + .5f;
    }
}

void
Zoom::pixel11_rgba_filter(int bn, int shift, Weighttab *wtab, Scanline_rgb1 *abuf, Scanline_rgb1 *bbuf)
{
    register Scanline_rgb1 *ap;
    register double *wp;
    register float sumr, sumg, sumb, suma;
    register int af;
    int b;

    for (b=0; b<bn; b++, wtab++, bbuf++) {
	sumr = sumg = sumb = suma = 0;
	for (wp=wtab->weight, ap= &abuf[wtab->i0],
	    af=wtab->i1-wtab->i0; af>0; af--, wp++, ap++) {
		suma += *wp * ap->a;
		sumr += *wp * ap->r;
		sumg += *wp * ap->g;
		sumb += *wp * ap->b;
	    }
	bbuf->a = clamp1(suma + .5f);
	bbuf->r = clamp1(sumr + .5f);
	bbuf->g = clamp1(sumg + .5f);
	bbuf->b = clamp1(sumb + .5f);
    }
}
