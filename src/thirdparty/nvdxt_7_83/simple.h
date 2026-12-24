/* simple.h: definitions of some simple, common constants and macros */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source reconstruction.  Base text: Paul Heckbert's
 * zoom 1.3 libsys/simple.h; NVIDIA's C++ version allocates with new and clears the memory (filt_window: operator new
 * followed by a zero fill of the whole block).
 */

#ifndef SIMPLE_HDR
#define SIMPLE_HDR

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define str_eq(a, b)	(strcmp(a, b) == 0)
#define MIN(a, b)	((a)<(b) ? (a) : (b))
#define MAX(a, b)	((a)>(b) ? (a) : (b))
#define ABS(a)		((a)>=0 ? (a) : -(a))
#define SWAP(a, b, t)	{t = a; a = b; b = t;}
#define LERP(t, a, b)	((a)+(t)*((b)-(a)))
#define ALLOC(ptr, type, n)  { ptr = new type[n]; memset(ptr, 0, (n)*sizeof(type)); }

#define PI 3.14159265358979323846264338
#define RAD_TO_DEG(x) ((x)*(180./PI))
#define DEG_TO_RAD(x) ((x)*(PI/180.))

#endif
