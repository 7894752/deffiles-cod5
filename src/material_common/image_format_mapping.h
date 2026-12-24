#ifndef IMAGE_FORMAT_MAPPING_H
#define IMAGE_FORMAT_MAPPING_H

#include "image.h"

struct ImageFormatMapping
{
	int iwiFormat;
	D3DFORMAT srcFormat;
	D3DFORMAT dstFormat;		// D3DFMT_UNKNOWN = this source can't be written in this .iwi format
	const char *error;
};

extern const ImageFormatMapping s_mappings[];

#endif
