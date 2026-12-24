#ifndef ASSERTIVE_H
#define ASSERTIVE_H
#define assert(exp) ((void)0)
#define assertWithInt(exp, value) ((void)0)
#define assertWithDouble(exp, value) ((void)0)
#define assertFail(msg) ((void)0)
#define sanityCheck(exp) ((void)0)
#define ARRAY_COUNT(array) (sizeof(array)/sizeof((array)[0]))
#endif
