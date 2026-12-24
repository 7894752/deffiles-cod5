/* Primitive value kinds and target platforms accepted by the asset manager. */

#ifndef CONVERTER_CONVERT_TYPES_H
#define CONVERTER_CONVERT_TYPES_H

enum {
	CV_STRING,
	CV_INT,
	CV_FLOAT
};

enum Platform {
	CONVERTER_PLATFORM_NOT_SET,
	CONVERTER_PLATFORM_PC,
	CONVERTER_PLATFORM_XENON,
	CONVERTER_PLATFORM_PS3,
	CONVERTER_PLATFORM_WII
};

#endif
