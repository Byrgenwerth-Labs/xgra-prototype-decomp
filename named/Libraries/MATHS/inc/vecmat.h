#ifndef VECMAT_H
#define VECMAT_H

#include "maths.h"

extern "C" {

static inline f32 Mat33_Det(sMat33 *pMat);

/*
================
Vec3_Sub

Subtracts the second vector from the first.
================
*/
static inline void Vec3_Sub(sVec3 *pDst, const sVec3 *pV1, const sVec3 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
    pDst->z = pV1->z - pV2->z;
}

/*
================
Vec3_Scale

Multiplies each component by the scale factor.
================
*/
static inline void Vec3_Scale(sVec3 *pDst, f32 s)
{
    pDst->x *= s;
    pDst->y *= s;
    pDst->z *= s;
}

/*
================
Vec3_Norm

Normalizes a nonzero vector and returns its original length.
================
*/
static inline f32 Vec3_Norm(sVec3 *pVec)
{
    f32 len = Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);

    if (len > 0.0f) {
        Vec3_Scale(pVec, Math_Inv(len));
    }

    return len;
}

/*
================
Vec3_Len

Returns the length of a vector.
================
*/
static inline f32 Vec3_Len(const sVec3 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

/*
================
Mat33_CopyInverse

Scales the transpose by the reciprocal determinant.
================
*/
static inline void Mat33_CopyInverse(sMat33 *pDst, sMat33 *pSrc)
{
    f32 invDet = 1.0f / Mat33_Det(pSrc);

    pDst->Xx = pSrc->Xx * invDet;
    pDst->Xy = pSrc->Yx * invDet;
    pDst->Xz = pSrc->Zx * invDet;
    pDst->Yx = pSrc->Xy * invDet;
    pDst->Yy = pSrc->Yy * invDet;
    pDst->Yz = pSrc->Zy * invDet;
    pDst->Zx = pSrc->Xz * invDet;
    pDst->Zy = pSrc->Yz * invDet;
    pDst->Zz = pSrc->Zz * invDet;
}

/*
================
Mat33_Det

Computes the determinant of a three by three matrix.
================
*/
static inline f32 Mat33_Det(sMat33 *pMat)
{
    return pMat->Xx * (pMat->Yy * pMat->Zz - pMat->Yz * pMat->Zy) - pMat->Xy
            * (pMat->Yx * pMat->Zz - pMat->Yz * pMat->Zx) + pMat->Xz * (pMat->Yx * pMat->Zy - pMat->Yy * pMat->Zx);
}

}

#endif
