#ifndef ASSERTIVE_H
#define ASSERTIVE_H
void MyAssertHandler(const char *filename, int line, int type, const char *fmt, ...);
int DoStackTrace(char *msg, int skipCount, int type);
extern int alwaysfails;
#include <assert.h>
#define sanityCheck(exp) ((void)0)
#define assertWithInt(exp, value) ((void)0)
#define assertWithFloat(exp, value) ((void)0)
#endif
