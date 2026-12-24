// maths.h -- float functions

#ifndef MATHS_H
#define MATHS_H

/*
================
Math_FToLTrunc
================
*/
static inline u32 Math_FToLTrunc(f32 f)
{
    return (unsigned int) f;
}

/*
================
Math_Fabs
================
*/
static inline f32 Math_Fabs(f32 param)
{
    return fabsf(param);
}

/*
================
Math_Sqrt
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
================
*/
static inline f32 Math_Inv(f32 f)
{
    UASSERT(161, f != 0.0f);
    return 1.0f / f;
}

/*
================
Math_Sqr
================
*/
static inline f32 Math_Sqr(f32 f)
{
    return f * f;
}

#endif
