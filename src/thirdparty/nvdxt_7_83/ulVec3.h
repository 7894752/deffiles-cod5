/*********************************************************************NVMH2****
Path:  C:\Dev\devrel\Nv_sdk_4\CommonSrc\Utility
File:  ulVec3.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:


******************************************************************************/

/*
 * nvDXT 7.8x: Vec3 as NVIDIA's public NVSDK Utility ulVec3.h (rev 1.2)
 * declares it, reduced to the members the 7.83 objects use (the double constructor and the INLINE normalize, which the
 * 7.83 code both inlines and emits out of line).
 */

#ifndef __NVIDIA_ULVEC3_H__
#define __NVIDIA_ULVEC3_H__


#include "ulCommon.h"


class Vec3
{

public:

    union
    {
        real n[3];
        struct
        {
            real x,y,z;
        };
    };

public:

    // Constructors

    Vec3() {}
    Vec3(const real _x, const real _y, const real _z) {x = _x; y = _y; z = _z;}
    Vec3(const Vec3& v){x = v.x; y = v.y; z = v.z;}          // copy constructor

    void set(real _x, real _y, real _z){ x = _x; y = _y; z = _z;}

    real& operator [] ( int i) { return n[i]; };       // indexing
    const real& operator[](int i) const { return n[i];}

    // special functions

    HRESULT normalize();
};


INLINE HRESULT Vec3::normalize() // it is up to caller to avoid divide-by-zero
{
    return ulNormalize(x, y, z);
}


class Vec3f
{
public:
    float x, y, z;

    Vec3f(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
    INLINE HRESULT normalize() { return ulNormalize(x, y, z); }
};

#endif
