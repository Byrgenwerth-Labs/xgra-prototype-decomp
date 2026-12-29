// C++ subset of the project's types.h. The C header defines its own bool.
#ifndef MATHS_TYPES_H
#define MATHS_TYPES_H

typedef unsigned int size_t;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef float f32;

struct _sVec3 {
    f32 x;
    f32 y;
    f32 z;
};
typedef struct _sVec3 sVec3;

struct _sMat33 {
    f32 Xx;
    f32 Xy;
    f32 Xz;
    f32 Yx;
    f32 Yy;
    f32 Yz;
    f32 Zx;
    f32 Zy;
    f32 Zz;
};
typedef struct _sMat33 sMat33;

struct sSplineKnot {
    sVec3 pos;
    sVec3 in;
    sVec3 out;
};
typedef struct sSplineKnot sSplineKnot;

struct _sSpline {
    u16 flags;
    u16 numKnots;
    sSplineKnot *pKnot;
};
typedef struct _sSpline sSpline;

#endif
