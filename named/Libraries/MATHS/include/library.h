// Declarations used by the C++ sources, with the project's assertion macro.
#ifndef MATHS_LIBRARY_H
#define MATHS_LIBRARY_H

#include "types.h"

#ifndef NULL
#define NULL 0
#endif

extern "C" {
double sqrt(double x);
float sqrtf(float x);
float floorf(float x);
void *memset(void *dst, int c, size_t n);
int UAssert(char *pExpression, char *pFilename, unsigned int lineNum);
}

// The original assertion breaks into the debugger when UAssert returns one.
#define UASSERT(line, exp) \
    if (!(exp) && UAssert(#exp, __FILE__, line) == 1) { \
        __asm__("break 1"); \
    }

#endif
