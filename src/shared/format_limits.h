/* Shared converter utility definitions. */

#ifndef CONVERTER_FORMAT_LIMITS_H
#define CONVERTER_FORMAT_LIMITS_H

#define MAX_VA_STRING 32000
#define ARRAY_COUNT( array ) ( sizeof( array ) / sizeof( (array)[0] ) )

typedef unsigned char byte;

struct EnumName {
	const char *name;
	int value;
};

#endif
