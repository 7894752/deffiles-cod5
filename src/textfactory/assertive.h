#ifndef TEXTFACTORY_ASSERTIVE_H
#define TEXTFACTORY_ASSERTIVE_H
#include <assert.h>
#define assertWithInt(exp, value) assert(exp)
#define assertWithFloat(exp, value) assert(exp)
#define assertMsg(exp, msg) assert(exp)
#define assertFail(msg) assert(0)
#endif
