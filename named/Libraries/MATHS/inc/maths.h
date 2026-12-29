#line 1 "inc/maths.h"
#ifndef MATHS_H
#define MATHS_H

#include "library.h"

extern "C" {

/*
================
Math_Sqrt

Returns the square root after checking the argument.
================
*/
static inline f32 Math_Sqrt(f32 f)
{
    UASSERT(144, f >= 0.0f);

    return sqrtf(f);
}

/*
================
Math_Inv

Returns the reciprocal of a nonzero scalar.
================
*/
static inline f32 Math_Inv(f32 f)
{
    UASSERT(161, f != 0.0f);
    return 1.0f / f;
}

}

#endif
