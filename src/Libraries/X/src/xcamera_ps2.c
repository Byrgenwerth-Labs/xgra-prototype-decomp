// xcamera_ps2.c -- projection, and the planes that cut off what the camera can't see

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

/*
================
XCameraInit
================
*/
void XCameraInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->znear = 1.0f;
    pXClass->zfar = 100.0f;
    pXClass->fov = 60.0f;
    pXClass->aspect = 4.0f / 3.0f;
    pXClass->xClipVolume = 1850.0f;
    pXClass->yClipVolume = 1850.0f;
    pXClass->fovZScale = 1.0f;
}

/*
================
XReCalcProjMatrices
================
*/
void XReCalcProjMatrices(void)
{
    sXClass *pXClass = &gXClass;
    sXMathClass *pXMath = &gXMathClass;
    u32 *pData;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u32 *pDataStart;    // unused as well
    sMat44 proj;
    f32 ay;
    f32 az;
    f32 gsx;
    f32 gsy;
    f32 scrz;
    f32 zmin;
    f32 zmax;
    f32 angle;
    f32 h;
    f32 w;
    sceVu0FMATRIX mat;
    sceVu0FMATRIX ident;

    ay = (float) pXClass->currVideoHeight / pXClass->currVideoWidth * pXClass->aspect;
    zmin = pXClass->minZValue - pXClass->offsetZ;
    zmax = pXClass->maxZValue;
    scrz = pXClass->currVideoWidth * 0.5f / tanf(pXClass->fov * 0.5f * DEG2RAD(1.0f));
    gsx = pXClass->znear * (pXClass->xClipVolume / 2.0f) / scrz;
    gsy = pXClass->znear * (pXClass->yClipVolume / 2.0f) / scrz;

    az = pXClass->zfar * pXClass->znear * (-zmin + zmax) / (-pXClass->znear + pXClass->zfar);

    sceVu0UnitMatrix(pXClass->projViewClip);
    pXClass->projViewClip[0][0] = pXClass->znear * 2.0f / (gsx + gsx);
    pXClass->projViewClip[1][1] = pXClass->znear * 2.0f / (gsy + gsy);
    pXClass->projViewClip[2][2] = (pXClass->zfar + pXClass->znear) / (pXClass->zfar - pXClass->znear);
    pXClass->projViewClip[3][2] = pXClass->zfar * pXClass->znear * -2.0f / (pXClass->zfar - pXClass->znear);
    pXClass->projViewClip[2][3] = 1.0f;
    pXClass->projViewClip[3][3] = 0.0f;

    sceVu0UnitMatrix(pXClass->projClipScreen);
    pXClass->projClipScreen[0][0] = scrz * gsx / pXClass->znear;
    pXClass->projClipScreen[1][1] = scrz * ay * gsy / pXClass->znear;
    pXClass->projClipScreen[2][2] = (-zmax + zmin) * 0.5f;
    pXClass->projClipScreen[3][2] = (zmax + zmin) * 0.5f;
    pXClass->projClipScreen[3][0] = pXClass->offsetX;
    pXClass->projClipScreen[3][1] = pXClass->offsetY;
    pXClass->projClipScreen[3][3] = 1.0f;

    sceVu0MulMatrix(pXClass->projViewScreen, pXClass->projClipScreen, pXClass->projViewClip);

    h = cosf(pXClass->fov * DEG2RAD(1.0f) * 0.5f) / sinf(pXClass->fov * DEG2RAD(1.0f) * 0.5f);
    w = pXClass->currVideoWidth / pXClass->aspect;
    proj.Xx = pXClass->znear * 2.0f / w;
    proj.Xy = 0.0f;
    proj.Xz = 0.0f;
    proj.Xw = 0.0f;

    proj.Yx = 0.0f;
    proj.Yy = pXClass->znear * 2.0f / h;
    proj.Yz = 0.0f;
    proj.Yw = 0.0f;

    proj.Zx = 0.0f;
    proj.Zy = 0.0f;
    proj.Zz = pXClass->zfar / (pXClass->zfar - pXClass->znear);
    proj.Zw = 1.0f;

    proj.Wx = 0.0f;
    proj.Wy = 0.0f;
    proj.Wz = pXClass->znear * pXClass->zfar / (pXClass->znear - pXClass->zfar);
    proj.Ww = 0.0f;

    XMatrixMode(X_PROJECTION);
    XLoadMatrix44(&proj);
    XMatrixMode(X_MODEL);

    sceVu0UnitMatrix(ident);

    angle = pXClass->fov * 0.5f * DEG2RAD(1.0f);
    sceVu0RotMatrixY(mat, ident, -angle);
    pXClass->clippingPlanes[0][0] = -1.0f;
    pXClass->clippingPlanes[0][1] = 0.0f;
    pXClass->clippingPlanes[0][2] = 0.0f;
    pXClass->clippingPlanes[0][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[0], mat, pXClass->clippingPlanes[0]);

    sceVu0RotMatrixX(mat, ident, angle);
    pXClass->clippingPlanes[1][0] = 0.0f;
    pXClass->clippingPlanes[1][1] = -1.0f;
    pXClass->clippingPlanes[1][2] = 0.0f;
    pXClass->clippingPlanes[1][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[1], mat, pXClass->clippingPlanes[1]);

    angle = atanf(pXClass->xClipVolume / scrz);

    sceVu0RotMatrixY(mat, ident, -angle);
    pXClass->clippingPlanes[2][0] = -1.0f;
    pXClass->clippingPlanes[2][1] = 0.0f;
    pXClass->clippingPlanes[2][2] = 0.0f;
    pXClass->clippingPlanes[2][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[2], mat, pXClass->clippingPlanes[2]);

    sceVu0RotMatrixX(mat, ident, angle);
    pXClass->clippingPlanes[3][0] = 0.0f;
    pXClass->clippingPlanes[3][1] = -1.0f;
    pXClass->clippingPlanes[3][2] = 0.0f;
    pXClass->clippingPlanes[3][3] = 0.0f;
    sceVu0ApplyMatrix(pXClass->clippingPlanes[3], mat, pXClass->clippingPlanes[3]);

    pXClass->fovZScale = 1.0f / (scrz / 554.2562f);    // 320 / tan(30 degrees): scrz at 60 degrees and 640 pixels
}

/*
================
XProjection
================
*/
void XProjection(f32 fov, f32 aspect, f32 znear, f32 zfar)
{
    sXClass *pXClass = &gXClass;

    pXClass->fov = fov;
    pXClass->aspect = aspect;
    pXClass->znear = znear;
    pXClass->zfar = zfar;

    XReCalcProjMatrices();
}

/*
================
XProjectionSetData
================
*/
void XProjectionSetData(f32 *pData)
{
    sXClass *pXClass = &gXClass;

    UASSERT(255, pData != NULL);

    memcpy(&pXClass->projViewClip, pData, 3 * sizeof(sceVu0FMATRIX));
    pData += 48;

    pXClass->znear = *pData++;
    pXClass->zfar = *pData++;
    pXClass->offsetX = *pData++;
    pXClass->offsetY = *pData++;
    pXClass->aspect = *pData++;
    pXClass->fovZScale = *pData++;
    pXClass->fov = *pData;
}

/*
================
XProjectionGetData
================
*/
void XProjectionGetData(f32 *pData)
{
    sXClass *pXClass = &gXClass;

    UASSERT(276, pData != NULL);

    memcpy(pData, &pXClass->projViewClip, 3 * sizeof(sceVu0FMATRIX));
    pData += 48;

    *pData++ = pXClass->znear;
    *pData++ = pXClass->zfar;
    *pData++ = pXClass->offsetX;
    *pData++ = pXClass->offsetY;
    *pData++ = pXClass->aspect;
    *pData++ = pXClass->fovZScale;
    *pData = pXClass->fov;
}

/*
================
XSetViewPort
================
*/
void XSetViewPort(s32 x, s32 y, s32 width, s32 height, f32 minz, f32 maxz)
{
    UASSERT(295, 0);
}
