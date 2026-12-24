// xmath_ps2.c -- the matrix stacks (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"
#include "xlibvu0_ps2.inl"

sXMathClass gXMathClass;

static const sMat44 gXSphereMap =
        { 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 0.0f };

/*
================
XMathInit
================
*/
void XMathInit(void)
{
    sXMathClass *pXMath = &gXMathClass;
    s32 i;

    pXMath->currStack = 0;

    for (i = 0; i < 7; i++) {
        pXMath->currDepth[i] = 0;
        sceVu0UnitMatrix(pXMath->stack[i][0]);
        pXMath->isIdentity[i][0] = 1;

        if (i >= 3 || i < 7) {
            pXMath->stack[i][0][0][0] = gXSphereMap.Xx;
            pXMath->stack[i][0][0][1] = gXSphereMap.Xy;
            pXMath->stack[i][0][0][2] = gXSphereMap.Xz;
            pXMath->stack[i][0][0][3] = gXSphereMap.Xw;
            pXMath->stack[i][0][1][0] = gXSphereMap.Yx;
            pXMath->stack[i][0][1][1] = gXSphereMap.Yy;
            pXMath->stack[i][0][1][2] = gXSphereMap.Yz;
            pXMath->stack[i][0][1][3] = gXSphereMap.Yw;
            pXMath->stack[i][0][2][0] = gXSphereMap.Zx;
            pXMath->stack[i][0][2][1] = gXSphereMap.Zy;
            pXMath->stack[i][0][2][2] = gXSphereMap.Zz;
            pXMath->stack[i][0][2][3] = gXSphereMap.Zw;
            pXMath->stack[i][0][3][0] = gXSphereMap.Wx;
            pXMath->stack[i][0][3][1] = gXSphereMap.Wy;
            pXMath->stack[i][0][3][2] = gXSphereMap.Wz;
            pXMath->stack[i][0][3][3] = gXSphereMap.Ww;
        }
    }

    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = 1;
}

/*
================
XMatrixMode
================
*/
void XMatrixMode(eXMathStack stack)
{
    sXMathClass *pXMath = &gXMathClass;

    pXMath->currStack = stack;
    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
}

/*
================
XLoadIdentity
================
*/
void XLoadIdentity(void)
{
    sXMathClass *pXMath = &gXMathClass;

    XVu0UnitMatrix((float (*)[4]) pXMath->pCurrMatrix);

    pXMath->isCurrentIdentity = 1;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 1;
}

/*
================
XPushMatrix
================
*/
void XPushMatrix(void)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX *pMat;

    if (pXMath->currDepth[pXMath->currStack] < 31) {
        pXMath->currDepth[pXMath->currStack]++;
        pMat = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
        XVu0CopyMatrix((float (*)[4]) pMat, (float (*)[4]) pXMath->pCurrMatrix);
        pXMath->pCurrMatrix = pMat;
        pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = pXMath->isCurrentIdentity;
    } else {
        UASSERT(200, 0);
    }
}

/*
================
XPopMatrix
================
*/
void XPopMatrix(void)
{
    sXMathClass *pXMath = &gXMathClass;

    if (pXMath->currDepth[pXMath->currStack] == 0) {
        UASSERT(219, 0);
        return;
    }

    pXMath->currDepth[pXMath->currStack]--;
    pXMath->pCurrMatrix = &pXMath->stack[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
    pXMath->isCurrentIdentity = pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]];
}

/*
================
XRotate
================
*/
void XRotate(f32 angle, f32 x, f32 y, f32 z)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX rotMat;
    f32 sAng;
    f32 cAng;
    f32 x2;
    f32 y2;
    f32 z2;

    angle *= DEG2RAD(1.0f);
    sAng = sinf(angle);
    cAng = cosf(angle);

    x2 = x * x;
    y2 = y * y;
    z2 = z * z;

    rotMat[0][0] = cAng + (1.0f - cAng) * x2;
    rotMat[1][0] = (1.0f - cAng) * x * y - z * sAng;
    rotMat[2][0] = (1.0f - cAng) * x * z + y * sAng;
    rotMat[3][0] = 0.0f;
    rotMat[0][1] = (1.0f - cAng) * x * y + z * sAng;
    rotMat[1][1] = cAng + (1.0f - cAng) * y2;
    rotMat[2][1] = (1.0f - cAng) * y * z - x * sAng;
    rotMat[3][1] = 0.0f;
    rotMat[0][2] = (1.0f - cAng) * x * z - y * sAng;
    rotMat[1][2] = (1.0f - cAng) * y * z + x * sAng;
    rotMat[2][2] = cAng + (1.0f - cAng) * z2;
    rotMat[3][2] = 0.0f;
    rotMat[0][3] = 0.0f;
    rotMat[1][3] = 0.0f;
    rotMat[2][3] = 0.0f;
    rotMat[3][3] = 1.0f;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, rotMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XScale
================
*/
void XScale(f32 x, f32 y, f32 z)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX scaleMat;

    scaleMat[0][0] = x;
    scaleMat[1][0] = 0.0f;
    scaleMat[2][0] = 0.0f;
    scaleMat[3][0] = 0.0f;
    scaleMat[0][1] = 0.0f;
    scaleMat[1][1] = y;
    scaleMat[2][1] = 0.0f;
    scaleMat[3][1] = 0.0f;
    scaleMat[0][2] = 0.0f;
    scaleMat[1][2] = 0.0f;
    scaleMat[2][2] = z;
    scaleMat[3][2] = 0.0f;
    scaleMat[0][3] = 0.0f;
    scaleMat[1][3] = 0.0f;
    scaleMat[2][3] = 0.0f;
    scaleMat[3][3] = 1.0f;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, scaleMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XTranslate
================
*/
void XTranslate(f32 x, f32 y, f32 z)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FVECTOR transVec;

    transVec[0] = x;
    transVec[1] = y;
    transVec[2] = z;
    transVec[3] = 1.0f;

    XVu0TranslateMatrix((float (*)[4]) pXMath->pCurrMatrix, transVec);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XLoadMatrix33
================
*/
void XLoadMatrix33(sMat33 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX loadMat;

    loadMat[0][0] = pMat->Xx;
    loadMat[0][1] = pMat->Xy;
    loadMat[0][2] = pMat->Xz;
    loadMat[0][3] = 0.0f;
    loadMat[1][0] = pMat->Yx;
    loadMat[1][1] = pMat->Yy;
    loadMat[1][2] = pMat->Yz;
    loadMat[1][3] = 0.0f;
    loadMat[2][0] = pMat->Zx;
    loadMat[2][1] = pMat->Zy;
    loadMat[2][2] = pMat->Zz;
    loadMat[2][3] = 0.0f;
    loadMat[3][0] = 0.0f;
    loadMat[3][1] = 0.0f;
    loadMat[3][2] = 0.0f;
    loadMat[3][3] = 1.0f;

    sceVu0CopyMatrix((float (*)[4]) pXMath->pCurrMatrix, loadMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XLoadMatrix43
================
*/
void XLoadMatrix43(sMat43 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX loadMat;

    loadMat[0][0] = pMat->Xx;
    loadMat[0][1] = pMat->Xy;
    loadMat[0][2] = pMat->Xz;
    loadMat[0][3] = 0.0f;
    loadMat[1][0] = pMat->Yx;
    loadMat[1][1] = pMat->Yy;
    loadMat[1][2] = pMat->Yz;
    loadMat[1][3] = 0.0f;
    loadMat[2][0] = pMat->Zx;
    loadMat[2][1] = pMat->Zy;
    loadMat[2][2] = pMat->Zz;
    loadMat[2][3] = 0.0f;
    loadMat[3][0] = pMat->Wx;
    loadMat[3][1] = pMat->Wy;
    loadMat[3][2] = pMat->Wz;
    loadMat[3][3] = 0.0f;

    sceVu0CopyMatrix((float (*)[4]) pXMath->pCurrMatrix, loadMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XLoadMatrix44
================
*/
void XLoadMatrix44(sMat44 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX loadMat;

    loadMat[0][0] = pMat->Xx;
    loadMat[0][1] = pMat->Xy;
    loadMat[0][2] = pMat->Xz;
    loadMat[0][3] = pMat->Xw;
    loadMat[1][0] = pMat->Yx;
    loadMat[1][1] = pMat->Yy;
    loadMat[1][2] = pMat->Yz;
    loadMat[1][3] = pMat->Yw;
    loadMat[2][0] = pMat->Zx;
    loadMat[2][1] = pMat->Zy;
    loadMat[2][2] = pMat->Zz;
    loadMat[2][3] = pMat->Zw;
    loadMat[3][0] = pMat->Wx;
    loadMat[3][1] = pMat->Wy;
    loadMat[3][2] = pMat->Wz;
    loadMat[3][3] = pMat->Ww;

    sceVu0CopyMatrix((float (*)[4]) pXMath->pCurrMatrix, loadMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XGetMatrix43
================
*/
void XGetMatrix43(sMat43 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    f32 *pCurrMatrix = (f32 *) pXMath->pCurrMatrix;

    pMat->Xx = *pCurrMatrix;
    pMat->Xy = pCurrMatrix[1];
    pMat->Xz = pCurrMatrix[2];
    pMat->Yx = pCurrMatrix[4];
    pMat->Yy = pCurrMatrix[5];
    pMat->Yz = pCurrMatrix[6];
    pMat->Zx = pCurrMatrix[8];
    pMat->Zy = pCurrMatrix[9];
    pMat->Zz = pCurrMatrix[10];
    pMat->Wx = pCurrMatrix[12];
    pMat->Wy = pCurrMatrix[13];
    pMat->Wz = pCurrMatrix[14];

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XGetMatrix44
================
*/
void XGetMatrix44(sMat44 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;

    memcpy(pMat, *pXMath->pCurrMatrix, sizeof(*pMat));

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XMultMatrix33
================
*/
void XMultMatrix33(sMat33 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX mulMat;

    mulMat[0][0] = pMat->Xx;
    mulMat[0][1] = pMat->Xy;
    mulMat[0][2] = pMat->Xz;
    mulMat[0][3] = 0.0f;
    mulMat[1][0] = pMat->Yx;
    mulMat[1][1] = pMat->Yy;
    mulMat[1][2] = pMat->Yz;
    mulMat[1][3] = 0.0f;
    mulMat[2][0] = pMat->Zx;
    mulMat[2][1] = pMat->Zy;
    mulMat[2][2] = pMat->Zz;
    mulMat[2][3] = 0.0f;
    mulMat[3][0] = 0.0f;
    mulMat[3][1] = 0.0f;
    mulMat[3][2] = 0.0f;
    mulMat[3][3] = 1.0f;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, mulMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XMultMatrix43
================
*/
void XMultMatrix43(sMat43 *pMat)
{
    UASSERT(539, 0);
}

/*
================
XMultMatrix44
================
*/
void XMultMatrix44(sMat44 *pMat)
{
    sXMathClass *pXMath = &gXMathClass;
    sceVu0FMATRIX mulMat;

    mulMat[0][0] = pMat->Xx;
    mulMat[0][1] = pMat->Xy;
    mulMat[0][2] = pMat->Xz;
    mulMat[0][3] = pMat->Xw;
    mulMat[1][0] = pMat->Yx;
    mulMat[1][1] = pMat->Yy;
    mulMat[1][2] = pMat->Yz;
    mulMat[1][3] = pMat->Yw;
    mulMat[2][0] = pMat->Zx;
    mulMat[2][1] = pMat->Zy;
    mulMat[2][2] = pMat->Zz;
    mulMat[2][3] = pMat->Zw;
    mulMat[3][0] = pMat->Wx;
    mulMat[3][1] = pMat->Wy;
    mulMat[3][2] = pMat->Wz;
    mulMat[3][3] = pMat->Ww;

    XVu0MulMatrix((float (*)[4]) pXMath->pCurrMatrix, (float (*)[4]) pXMath->pCurrMatrix, mulMat);

    pXMath->isCurrentIdentity = 0;
    pXMath->isIdentity[pXMath->currStack][pXMath->currDepth[pXMath->currStack]] = 0;
}

/*
================
XGetModel
================
*/
sceVu0FMATRIX *XGetModel(void)
{
    sXMathClass *pXMath = &gXMathClass;

    return &pXMath->stack[0][pXMath->currDepth[0]];
}

/*
================
XGetView
================
*/
sceVu0FMATRIX *XGetView(void)
{
    sXMathClass *pXMath = &gXMathClass;

    return &pXMath->stack[1][pXMath->currDepth[1]];
}

/*
================
XGetTexture
================
*/
sceVu0FMATRIX *XGetTexture(s32 pass)
{
    sXMathClass *pXMath = &gXMathClass;

    UASSERT(621, pass >= 0 && pass < 4);

    return &pXMath->stack[pass + 3][pXMath->currDepth[pass + 3]];
}
