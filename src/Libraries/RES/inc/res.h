// res.h -- resources: is one that is streamed in there yet?

#ifndef RES_H
#define RES_H

/*
================
ResIsStreamLoaded
================
*/
static inline bool ResIsStreamLoaded(void *pPointer)
{
    u32 test = *(u32 *) pPointer;

    return (test & 3) == 0;
}

#endif
