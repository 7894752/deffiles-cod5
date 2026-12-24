// round.h -- biased x87 float to int rounding to nearest

#ifndef ROUND_H
#define ROUND_H

#include <math.h>

__inline int RoundToInt( float value ) {
	double bias = 9.31322574615478515625e-10;
	int rounded;
	__asm {
		fld value
		fadd bias
		fistp rounded
	}
	return rounded;
}

#endif