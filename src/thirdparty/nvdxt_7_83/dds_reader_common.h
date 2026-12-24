/* DDS read-side mip sizing, pixel interpretation and channel conversion. */
#ifndef DDS_READER_COMMON_H
#define DDS_READER_COMMON_H

#include <iostream>
#include <math.h>
#include <string.h>
#include <ddraw.h>
#include <d3d9types.h>
#include <dds/ConvertColor.h>
#include <dxtlib/dxtlib.h>
#include "nvDXTCompression.h"
#include "dds_header.h"

inline int calcMaxMipmap(int width, int height)
{
    int count = 0;
    int size = width > height ? width : height;
    while (size)
    {
        ++count;
        size >>= 1;
    }
    return count;
}

#endif
