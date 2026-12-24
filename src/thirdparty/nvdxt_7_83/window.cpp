/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction.  Base text: Paul Heckbert's zoom 1.3 libpic/window.c;
 * NVIDIA's version: members of class Zoom, ZMax / ZMin templates instead of the MAX / MIN macros, printing through
 * Zoom::zprintf.
 */

#include "simple.h"
#include "zoom.h"

static char rcsid[] = "$Header: window.c,v 2.0 89/11/20 20:23:22 ph Locked $";

void
Zoom::window_set(int x0, int y0, int x1, int y1, Window *a)
{
    a->x0 = x0;
    a->y0 = y0;
    a->x1 = x1;
    a->y1 = y1;
}

/* a=intersect(a,b), return overlap bit */
int
Zoom::window_clip(Window *a, Window *b)
{
    int overlap;

    overlap = window_overlap(a, b);
    window_intersect(a, b, a);
    return overlap;
}

/* c = intersect(a,b) */
void
Zoom::window_intersect(Window *a, Window *b, Window *c)
{
    c->x0 = ZMax(a->x0, b->x0);
    c->y0 = ZMax(a->y0, b->y0);
    c->x1 = ZMin(a->x1, b->x1);
    c->y1 = ZMin(a->y1, b->y1);
}

int
Zoom::window_overlap(Window *a, Window *b)
{
    return a->x0<=b->x1 && a->x1>=b->x0 && a->y0<=b->y1 && a->y1>=b->y0;
}

void
Zoom::window_print(char *str, Window *a)
{
    zprintf("%s{%d,%d,%d,%d}%dx%d",
	str, a->x0, a->y0, a->x1, a->y1, a->x1-a->x0+1, a->y1-a->y0+1);
}

/*----------------------------------------------------------------------*/

void
Zoom::window_box_intersect(Window_box *a, Window_box *b, Window_box *c)
{
    c->x0 = ZMax(a->x0, b->x0);
    c->y0 = ZMax(a->y0, b->y0);
    c->x1 = ZMin(a->x1, b->x1);
    c->y1 = ZMin(a->y1, b->y1);
    window_box_set_size(c);
}

void
Zoom::window_box_print(char *str, Window_box *a)
{
    zprintf("%s{%d,%d,%d,%d}%dx%d",
	str, a->x0, a->y0, a->x1, a->y1, a->nx, a->ny);
}

void
Zoom::window_box_set_max(Window_box *a)
{
    a->x1 = a->x0+a->nx-1;
    a->y1 = a->y0+a->ny-1;
}

void
Zoom::window_box_set_size(Window_box *a)
{
    a->nx = a->x1-a->x0+1;
    a->ny = a->y1-a->y0+1;
}
