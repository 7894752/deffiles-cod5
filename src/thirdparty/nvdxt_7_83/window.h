#ifndef WINDOW_HDR
#define WINDOW_HDR

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source reconstruction.  Base text: Paul Heckbert's
 * zoom 1.3 libpic/window.h; NVIDIA made the structures classes and the window routines members of class Zoom (zoom.h).
 */

class Window {		/* WINDOW: A DISCRETE 2-D RECTANGLE */
public:
    int x0, y0;		/* xmin and ymin */
    int x1, y1;		/* xmax and ymax (inclusive) */
};

class Window_box {	/* WINDOW_BOX: A DISCRETE 2-D RECTANGLE */
public:
    int x0, y0;		/* xmin and ymin */
    int x1, y1;		/* xmax and ymax (inclusive) */
    int nx, ny;		/* xsize=x1-x0+1 and ysize=y1-y0+1 */
};

/*
 * note: because of the redundancy in the above structure, nx and ny should
 * be recomputed with window_box_set_size() when they cannot be trusted
 */

/* caution: we exploit positional coincidences in the following: */
#define window_box_overlap(a, b) \
    window_overlap((Window *)(a), (Window *)(b))

template <class T> T ZMax(const T &a, const T &b)
{
    return a < b ? b : a;
}

template <class T> T ZMin(const T &a, const T &b)
{
    return a < b ? a : b;
}

#endif
