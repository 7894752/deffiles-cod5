/*********************************************************************NVMH2****
Path:  C:\Dev\devrel\Nv_sdk_4\CommonSrc\Utility
File:  ulCommon.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:

Things common to all ul classes - like types & things the classes need
  to define themselves.

******************************************************************************/

/*
 * nvDXT 7.8x (June 2005): the part of NVIDIA's Utility library header
 * that the library objects instantiate.  Text from the public NVSDK copy (anonymous CVS nvsdk/Common/src/Utility, ulCommon.h
 * rev 1.2, 2002-01-08), reduced to the declarations nvDXT uses: INLINE is
 * NV_Common.h's inline, real is double (the 7.83 objects instantiate ulNormalize<double> and Vec3( double, double,
 * double )), and the 7.8x epsilon is DBL_EPSILON (2.220446049250313e-16 and its square in the 7.83 code; rev 1.2 had 1e-12).
 * The 7.8x copy does not pull in the iostream / ATL headers of rev 1.2 (no std::_Iosb statics in NVI_NormalMapMaker32F.obj).
 */


#pragma warning(disable:4244)  //conversion from 'double' to 'float', possible loss of data

#ifndef __NVIDIA_ULCOMMON_H__
#define __NVIDIA_ULCOMMON_H__


#include "NV_Common.h"


// set this to the size of the floating point that you want
#ifndef FLOAT_SIZE
#define FLOAT_SIZE 64
#endif


#include <math.h>
#include <float.h>


// Error code
#define ULERR_CANTMAKEMATRIX    -20000
#define ULERR_CANTNORMALIZE     -20001
#define UL_CANTINVERTMATRIX     -20002
#define ULERR_CANTMAKEVECTOR    -20003


#define UL_EPS DBL_EPSILON
#define UL_EPS2 (UL_EPS * UL_EPS)


#if (FLOAT_SIZE==32)
typedef float Float;
typedef float real;
#else
typedef double Float;
typedef double real;
#endif


typedef float				Float32;
typedef float				real32;
typedef double				Float64;
typedef double				real64;

	INLINE real64 ulsqrt(real64 x)
	{
		return sqrt(x);
	}

	INLINE real64 ulrsqrt(real64 x)
	{
		return 1.0 / sqrt(x);
	}

	INLINE real32 ulsqrt(real32 x)
	{
		return (real32)sqrt(x);
	}

	INLINE real32 ulrsqrt(real32 x)
	{
		return (real32)(1.0 / sqrt(x));
	}


// forward references
class Vec3;


/* ulnormal.cpp */

template < class T > INLINE HRESULT ulNormalize(T &x, T &y, T &z)
{
    T u;
    u = x * x + y * y + z * z;

    if ( fabs(u - 1.0) < UL_EPS)
        return 0; // already normalized

    if ( fabs(u) < UL_EPS2)
    {
        x = y = z = 0.0;
        return ULERR_CANTNORMALIZE;
    }

    u = (real)ulrsqrt((real64)u);

    x *= u;
    y *= u;
    z *= u;
    return 0;
}


#endif		// #ifndef __NVIDIA_ULCOMMON_H__
