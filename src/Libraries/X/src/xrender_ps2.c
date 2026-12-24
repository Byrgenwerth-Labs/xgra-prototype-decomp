// xrender_ps2.c -- sets up the VU1 programs for a model's lighting, fog, clipping and texturing, and sorts triangles by depth (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xlibvu0_ps2.inl"
#include "xdma_ps2.inl"

static inline void XRenderSetupPass(u32 xtxFlags, u64 tex0, u64 alpha, u64 frame, u64 fogcol, s32 texflush);

sceVu0FVECTOR in = { -0.32079f, -0.26194f, -0.9102f, 1.0f };

/*
================
XRenderBuildTextureMatrixForTexGen
================
*/
void XRenderBuildTextureMatrixForTexGen(float (*result)[4], s32 pass)
{
    sceVu0FMATRIX texture;    // unused in the original as well: the debug info and the stack frame have it
    sceVu0FMATRIX localView;
    sceVu0FVECTOR out;    // unused as well

    XVu0MulMatrix(localView, (float (*)[4]) XGetView(), (float (*)[4]) XGetModel());

    (*result)[0] = localView[0][0];
    (*result)[1] = localView[0][1];
    (*result)[2] = localView[0][2];
    (*result)[3] = 0.0f;

    result[1][0] = localView[1][0];
    result[1][1] = localView[1][1];
    result[1][2] = localView[1][2];
    result[1][3] = 0.0f;

    result[2][0] = localView[2][0];
    result[2][1] = localView[2][1];
    result[2][2] = localView[2][2];
    result[2][3] = 0.0f;

    result[3][0] = 0.0f;
    result[3][1] = 0.0f;
    result[3][2] = 0.0f;
    result[3][3] = 1.0f;

    XVu0MulMatrix(result, (float (*)[4]) XGetTexture(pass), result);
}

/*
================
XRenderBuildTextureMatrixForTexMatOnly
================
*/
void XRenderBuildTextureMatrixForTexMatOnly(float (*result)[4], s32 pass)
{
    XVu0CopyMatrix(result, (float (*)[4]) XGetTexture(pass));
}

/*
================
XRenderSetupVU
================
*/
void XRenderSetupVU(s32 *pOffsets, s32 *pNeedNormals, s32 *pNeedFog, s32 useTexMat, eXTexCoordMode texCoordMode,
        s32 pass)
{
    sXClass *pXClass = &gXClass;
    sXMatrices *pXMatrices = &gXMatrices;
    u128 *pData;
    u128 *pDataStart;
    sceVu0FMATRIX texture;

    *pOffsets = 1;
    *pNeedNormals = 0;

    if (pXClass->renderState[X_CLIPPING]) {
        if (pXClass->renderState[X_FOG]) {
            if (!XDMAIsLoaded(X_VIF1, &gXVU1ClipFogPaths)) {
                XDMALoadProg(X_VIF1, &gXVU1ClipFogPaths);
            }

            *pNeedFog = 1;

            if (pXClass->renderState[X_LIGHTING]) {
                if (pXClass->lightingMode == X_LIGHT_DIRECTIONAL) {
                    if (useTexMat) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(496);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        pData++;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 31, 0x8000, 0xC000000, 31);

                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XDMAAddMSCAL(X_VIF1, &vuClipFogDirLightTexMat);
                            *pOffsets = 2;
                        } else {
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuClipFogDirLightTexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuClipFogDirLightTexNormal);
                            }
                        }
                        *pNeedNormals = 1;
                    } else {
                        pDataStart = pData = XMemAlloc(432);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        pData++;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 27, 0x8000, 0xC000000, 27);
                        XDMAAddMSCAL(X_VIF1, &vuDirLightTexMat);
                        *pOffsets = 2;
                        *pNeedNormals = 1;
                    }
                } else {
                    XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                            pXClass->lights[3].color, pXClass->lights[0].color);
                    XVu0ScaleVector(pXMatrices->lightColor[0], pXMatrices->lightColor[0], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[1], pXMatrices->lightColor[1], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[2], pXMatrices->lightColor[2], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[3], pXMatrices->lightColor[3], 255.0f);

                    XVu0SubVector(pXMatrices->localLight[0], pXClass->lights[1].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[0][3] = pXClass->lights[1].radius * pXClass->lights[1].radius;
                    pXMatrices->lightColor[0][3] = 1.0f / pXMatrices->localLight[0][3];
                    XVu0SubVector(pXMatrices->localLight[1], pXClass->lights[2].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[1][3] = pXClass->lights[2].radius * pXClass->lights[2].radius;
                    pXMatrices->lightColor[1][3] = 1.0f / pXMatrices->localLight[1][3];
                    XVu0SubVector(pXMatrices->localLight[2], pXClass->lights[3].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[2][3] = pXClass->lights[3].radius * pXClass->lights[3].radius;
                    pXMatrices->lightColor[2][3] = 1.0f / pXMatrices->localLight[2][3];

                    if (useTexMat) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(496);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        pData++;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 31, 0x8000, 0xC000000, 31);

                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XDMAAddMSCAL(X_VIF1, &vuClipFogPointLight4TexMat);
                        } else {
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuClipFogPointLight4TexNormal);
                                *pNeedNormals = 1;
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuClipFogPointLight4TexNormal);
                                *pNeedNormals = 1;
                            }
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(432);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        pData++;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 27, 0x8000, 0xC000000, 27);
                        XDMAAddMSCAL(X_VIF1, &vuClipFogPointLight4);
                    }
                }
            } else {
                if (useTexMat) {
                    XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                    pDataStart = pData = XMemAlloc(368);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    pData += 4;
                    memcpy(pData, texture, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->localView, 64);
                    pData += 4;
                    *(float *) pData = pXClass->fogDensity;
                    ((float *) pData)[1] = pXClass->fogEnd;
                    ((int *) pData)[2] = 0;
                    ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                    pData++;
                    *(float *) pData = -2048.0f;
                    ((float *) pData)[1] = -2048.0f;
                    ((float *) pData)[2] = -32768.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    *(float *) pData = 1.0f / pXClass->xClipVolume;
                    ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                    ((float *) pData)[2] = 1.0f / 32767.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    memcpy(pData, pXMatrices->localClip, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->clipScreen, 64);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 23, 0x8000, 0xC000000, 23);

                    if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                        XDMAAddMSCAL(X_VIF1, &vuClipFogTexMat);
                    } else {
                        if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                            XDMAAddMSCAL(X_VIF1, &vuDirLight);
                            *pNeedNormals = 1;
                        } else {
                            XDMAAddMSCAL(X_VIF1, &vuDirLight);
                            *pNeedNormals = 1;
                        }
                    }
                } else {
                    pDataStart = pData = XMemAlloc(304);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->localView, 64);
                    pData += 4;
                    *(float *) pData = pXClass->fogDensity;
                    ((float *) pData)[1] = pXClass->fogEnd;
                    ((int *) pData)[2] = 0;
                    ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                    pData++;
                    *(float *) pData = -2048.0f;
                    ((float *) pData)[1] = -2048.0f;
                    ((float *) pData)[2] = -32768.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    *(float *) pData = 1.0f / pXClass->xClipVolume;
                    ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                    ((float *) pData)[2] = 1.0f / 32767.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    memcpy(pData, pXMatrices->localClip, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->clipScreen, 64);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 19, 0x8000, 0xC000000, 19);
                    XDMAAddMSCAL(X_VIF1, &vuTrans);
                }
            }
        } else {
            if (!XDMAIsLoaded(X_VIF1, &gXVU1ClipPaths)) {
                XDMALoadProg(X_VIF1, &gXVU1ClipPaths);
            }

            *pNeedFog = 0;

            if (pXClass->renderState[X_LIGHTING]) {
                if (pXClass->lightingMode == X_LIGHT_DIRECTIONAL) {
                    if (useTexMat) {
                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(416);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            pData += 4;
                            *(float *) pData = -2048.0f;
                            ((float *) pData)[1] = -2048.0f;
                            ((float *) pData)[2] = -32768.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            *(float *) pData = 1.0f / pXClass->xClipVolume;
                            ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                            ((float *) pData)[2] = 1.0f / 32767.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            memcpy(pData, pXMatrices->localClip, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->clipScreen, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 26, 0x8000, 0xC000000, 26);
                            XDMAAddMSCAL(X_VIF1, &vuClipDirLightTexMat);
                            *pOffsets = 2;
                            *pNeedNormals = 1;
                        } else {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(480);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localView, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            pData += 4;
                            *(float *) pData = -2048.0f;
                            ((float *) pData)[1] = -2048.0f;
                            ((float *) pData)[2] = -32768.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            *(float *) pData = 1.0f / pXClass->xClipVolume;
                            ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                            ((float *) pData)[2] = 1.0f / 32767.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            memcpy(pData, pXMatrices->localClip, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->clipScreen, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 30, 0x8000, 0xC000000, 30);
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuClipDirLightTexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuClipDirLightTexNormal);
                            }
                            *pNeedNormals = 1;
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(352);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 22, 0x8000, 0xC000000, 22);
                        XDMAAddMSCAL(X_VIF1, &vuClipDirLight);
                        *pOffsets = 2;
                        *pNeedNormals = 1;
                    }
                } else {
                    XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                            pXClass->lights[3].color, pXClass->lights[0].color);
                    XVu0ScaleVector(pXMatrices->lightColor[0], pXMatrices->lightColor[0], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[1], pXMatrices->lightColor[1], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[2], pXMatrices->lightColor[2], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[3], pXMatrices->lightColor[3], 255.0f);

                    XVu0SubVector(pXMatrices->localLight[0], pXClass->lights[1].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[0][3] = pXClass->lights[1].radius * pXClass->lights[1].radius;
                    pXMatrices->lightColor[0][3] = 1.0f / pXMatrices->localLight[0][3];
                    XVu0SubVector(pXMatrices->localLight[1], pXClass->lights[2].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[1][3] = pXClass->lights[2].radius * pXClass->lights[2].radius;
                    pXMatrices->lightColor[1][3] = 1.0f / pXMatrices->localLight[1][3];
                    XVu0SubVector(pXMatrices->localLight[2], pXClass->lights[3].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[2][3] = pXClass->lights[3].radius * pXClass->lights[3].radius;
                    pXMatrices->lightColor[2][3] = 1.0f / pXMatrices->localLight[2][3];

                    if (useTexMat) {
                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(416);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            pData += 4;
                            *(float *) pData = -2048.0f;
                            ((float *) pData)[1] = -2048.0f;
                            ((float *) pData)[2] = -32768.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            *(float *) pData = 1.0f / pXClass->xClipVolume;
                            ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                            ((float *) pData)[2] = 1.0f / 32767.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            memcpy(pData, pXMatrices->localClip, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->clipScreen, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 26, 0x8000, 0xC000000, 26);
                            XDMAAddMSCAL(X_VIF1, &vuClipPointLight4TexMat);
                        } else {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(480);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localView, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            pData += 4;
                            *(float *) pData = -2048.0f;
                            ((float *) pData)[1] = -2048.0f;
                            ((float *) pData)[2] = -32768.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            *(float *) pData = 1.0f / pXClass->xClipVolume;
                            ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                            ((float *) pData)[2] = 1.0f / 32767.5f;
                            ((int *) pData)[3] = 0;
                            pData++;
                            memcpy(pData, pXMatrices->localClip, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->clipScreen, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 30, 0x8000, 0xC000000, 30);
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuClipPointLight4TexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuClipPointLight4TexNormal);
                            }
                            *pNeedNormals = 1;
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(352);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 22, 0x8000, 0xC000000, 22);
                        XDMAAddMSCAL(X_VIF1, &vuClipPointLight4);
                    }
                }
            } else {
                if (useTexMat) {
                    if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(288);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 18, 0x8000, 0xC000000, 18);
                        XDMAAddMSCAL(X_VIF1, &vuClipTexMat);
                    } else {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(352);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        *(float *) pData = -2048.0f;
                        ((float *) pData)[1] = -2048.0f;
                        ((float *) pData)[2] = -32768.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        *(float *) pData = 1.0f / pXClass->xClipVolume;
                        ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                        ((float *) pData)[2] = 1.0f / 32767.5f;
                        ((int *) pData)[3] = 0;
                        pData++;
                        memcpy(pData, pXMatrices->localClip, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->clipScreen, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 22, 0x8000, 0xC000000, 22);
                        if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                            XDMAAddMSCAL(X_VIF1, &vuClipTexNormal);
                        } else {
                            XDMAAddMSCAL(X_VIF1, &vuClipTexNormal);
                        }
                        *pNeedNormals = 1;
                    }
                } else {
                    pDataStart = pData = XMemAlloc(224);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    pData += 4;
                    *(float *) pData = -2048.0f;
                    ((float *) pData)[1] = -2048.0f;
                    ((float *) pData)[2] = -32768.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    *(float *) pData = 1.0f / pXClass->xClipVolume;
                    ((float *) pData)[1] = 1.0f / pXClass->yClipVolume;
                    ((float *) pData)[2] = 1.0f / 32767.5f;
                    ((int *) pData)[3] = 0;
                    pData++;
                    memcpy(pData, pXMatrices->localClip, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->clipScreen, 64);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 14, 0x8000, 0xC000000, 14);
                    XDMAAddMSCAL(X_VIF1, &vuTrans);
                }
            }
        }
    } else {
        if (pXClass->renderState[X_FOG]) {
            if (!XDMAIsLoaded(X_VIF1, &gXVU1NonClipFogPaths)) {
                XDMALoadProg(X_VIF1, &gXVU1NonClipFogPaths);
            }

            *pNeedFog = 1;

            if (pXClass->renderState[X_LIGHTING]) {
                if (pXClass->lightingMode == X_LIGHT_DIRECTIONAL) {
                    if (useTexMat) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(336);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 21, 0x8000, 0xC000000, 21);

                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XDMAAddMSCAL(X_VIF1, &vuFogDirLightTexMat);
                            *pOffsets = 2;
                        } else {
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuFogDirLightTexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuFogDirLightTexNormal);
                            }
                        }
                        *pNeedNormals = 1;
                    } else {
                        pDataStart = pData = XMemAlloc(272);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 17, 0x8000, 0xC000000, 17);
                        XDMAAddMSCAL(X_VIF1, &vuFogDirLight);
                        *pOffsets = 2;
                        *pNeedNormals = 1;
                    }
                } else {
                    XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                            pXClass->lights[3].color, pXClass->lights[0].color);
                    XVu0ScaleVector(pXMatrices->lightColor[0], pXMatrices->lightColor[0], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[1], pXMatrices->lightColor[1], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[2], pXMatrices->lightColor[2], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[3], pXMatrices->lightColor[3], 255.0f);

                    XVu0SubVector(pXMatrices->localLight[0], pXClass->lights[1].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[0][3] = pXClass->lights[1].radius * pXClass->lights[1].radius;
                    pXMatrices->lightColor[0][3] = 1.0f / pXMatrices->localLight[0][3];
                    XVu0SubVector(pXMatrices->localLight[1], pXClass->lights[2].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[1][3] = pXClass->lights[2].radius * pXClass->lights[2].radius;
                    pXMatrices->lightColor[1][3] = 1.0f / pXMatrices->localLight[1][3];
                    XVu0SubVector(pXMatrices->localLight[2], pXClass->lights[3].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[2][3] = pXClass->lights[3].radius * pXClass->lights[3].radius;
                    pXMatrices->lightColor[2][3] = 1.0f / pXMatrices->localLight[2][3];

                    if (useTexMat) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(336);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 21, 0x8000, 0xC000000, 21);

                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XDMAAddMSCAL(X_VIF1, &vuFogPointLight4TexMat);
                        } else {
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuFogPointLight4TexNormal);
                                *pNeedNormals = 1;
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuFogPointLight4TexNormal);
                                *pNeedNormals = 1;
                            }
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(272);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        *(float *) pData = pXClass->fogDensity;
                        ((float *) pData)[1] = pXClass->fogEnd;
                        ((int *) pData)[2] = 0;
                        ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 17, 0x8000, 0xC000000, 17);
                        XDMAAddMSCAL(X_VIF1, &vuFogPointLight4);
                    }
                }
            } else {
                if (useTexMat) {
                    XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                    pDataStart = pData = XMemAlloc(208);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    pData += 4;
                    memcpy(pData, texture, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->localView, 64);
                    pData += 4;
                    *(float *) pData = pXClass->fogDensity;
                    ((float *) pData)[1] = pXClass->fogEnd;
                    ((int *) pData)[2] = 0;
                    ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 13, 0x8000, 0xC000000, 13);

                    if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                        XDMAAddMSCAL(X_VIF1, &vuFogTexMat);
                    } else {
                        if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                            XDMAAddMSCAL(X_VIF1, &vuFogTexNormal);
                            *pNeedNormals = 1;
                        } else {
                            XDMAAddMSCAL(X_VIF1, &vuFogTexNormal);
                            *pNeedNormals = 1;
                        }
                    }
                } else {
                    pDataStart = pData = XMemAlloc(144);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    pData += 4;
                    memcpy(pData, pXMatrices->localView, 64);
                    pData += 4;
                    *(float *) pData = pXClass->fogDensity;
                    ((float *) pData)[1] = pXClass->fogEnd;
                    ((int *) pData)[2] = 0;
                    ((float *) pData)[3] = 255.0f / (pXClass->fogStart - pXClass->fogEnd);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 9, 0x8000, 0xC000000, 9);
                    XDMAAddMSCAL(X_VIF1, &vuTrans);
                }
            }
        } else {
            if (!XDMAIsLoaded(X_VIF1, &gXVU1NonClipPaths)) {
                XDMALoadProg(X_VIF1, &gXVU1NonClipPaths);
            }

            *pNeedFog = 0;

            if (pXClass->renderState[X_LIGHTING]) {
                if (pXClass->lightingMode == X_LIGHT_DIRECTIONAL) {
                    if (useTexMat) {
                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            if (!pData) {
                                return;
                            }
                            pDataStart = pData = XMemAlloc(256);
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 16, 0x8000, 0xC000000, 16);
                            XDMAAddMSCAL(X_VIF1, &vuDirLightTexMat);
                            *pOffsets = 2;
                            *pNeedNormals = 1;
                        } else {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(320);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localView, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 20, 0x8000, 0xC000000, 20);
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuDirLightTexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuDirLightTexNormal);
                            }
                            *pNeedNormals = 1;
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(192);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 12, 0x8000, 0xC000000, 12);
                        XDMAAddMSCAL(X_VIF1, &vuDirLight);
                        *pOffsets = 2;
                        *pNeedNormals = 1;
                    }
                } else {
                    XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                            pXClass->lights[3].color, pXClass->lights[0].color);
                    XVu0ScaleVector(pXMatrices->lightColor[0], pXMatrices->lightColor[0], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[1], pXMatrices->lightColor[1], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[2], pXMatrices->lightColor[2], 255.0f);
                    XVu0ScaleVector(pXMatrices->lightColor[3], pXMatrices->lightColor[3], 255.0f);

                    XVu0SubVector(pXMatrices->localLight[0], pXClass->lights[1].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[0][3] = pXClass->lights[1].radius * pXClass->lights[1].radius;
                    pXMatrices->lightColor[0][3] = 1.0f / pXMatrices->localLight[0][3];
                    XVu0SubVector(pXMatrices->localLight[1], pXClass->lights[2].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[1][3] = pXClass->lights[2].radius * pXClass->lights[2].radius;
                    pXMatrices->lightColor[1][3] = 1.0f / pXMatrices->localLight[1][3];
                    XVu0SubVector(pXMatrices->localLight[2], pXClass->lights[3].direction, pXMatrices->localWorld[3]);
                    pXMatrices->localLight[2][3] = pXClass->lights[3].radius * pXClass->lights[3].radius;
                    pXMatrices->lightColor[2][3] = 1.0f / pXMatrices->localLight[2][3];

                    if (useTexMat) {
                        if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(288);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 18, 0x8000, 0xC000000, 18);
                            XDMAAddMSCAL(X_VIF1, &vuPointLight4TexMat);
                        } else {
                            XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                            pDataStart = pData = XMemAlloc(320);
                            if (!pData) {
                                return;
                            }
                            memcpy(pData, pXMatrices->localScreen, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localView, 64);
                            pData += 4;
                            memcpy(pData, texture, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->localLight, 64);
                            pData += 4;
                            memcpy(pData, pXMatrices->lightColor, 64);
                            XDMAAddRefUnpack(X_VIF1, pDataStart, 20, 0x8000, 0xC000000, 20);
                            if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                                XDMAAddMSCAL(X_VIF1, &vuPointLight4TexNormal);
                            } else {
                                XDMAAddMSCAL(X_VIF1, &vuPointLight4TexNormal);
                            }
                            *pNeedNormals = 1;
                        }
                    } else {
                        pDataStart = pData = XMemAlloc(192);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localLight, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->lightColor, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 12, 0x8000, 0xC000000, 12);
                        XDMAAddMSCAL(X_VIF1, &vuPointLight4);
                    }
                }
            } else {
                if (useTexMat) {
                    if (texCoordMode == X_TEXCOORD_PASS_THRU) {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(128);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 8, 0x8000, 0xC000000, 8);
                        XDMAAddMSCAL(X_VIF1, &vuTexMat);
                    } else {
                        XRenderBuildTextureMatrixForTexMatOnly(texture, pass);

                        pDataStart = pData = XMemAlloc(192);
                        if (!pData) {
                            return;
                        }
                        memcpy(pData, pXMatrices->localScreen, 64);
                        pData += 4;
                        memcpy(pData, pXMatrices->localView, 64);
                        pData += 4;
                        memcpy(pData, texture, 64);
                        XDMAAddRefUnpack(X_VIF1, pDataStart, 12, 0x8000, 0xC000000, 12);
                        if (texCoordMode == X_TEXCOORD_USE_NORMAL) {
                            XDMAAddMSCAL(X_VIF1, &vuTexNormal);
                        } else {
                            XDMAAddMSCAL(X_VIF1, &vuTexNormal);
                        }
                        *pNeedNormals = 1;
                    }
                } else {
                    pDataStart = pData = XMemAlloc(64);
                    if (!pData) {
                        return;
                    }
                    memcpy(pData, pXMatrices->localScreen, 64);
                    XDMAAddRefUnpack(X_VIF1, pDataStart, 4, 0x8000, 0xC000000, 4);
                    XDMAAddMSCAL(X_VIF1, &vuTrans);
                }
            }
        }
    }
}

/*
================
XRenderSortTris
================
*/
int XRenderSortTris(void *pA, void *pB)
{
    sPS2TriDepth *pTri1 = pA;
    sPS2TriDepth *pTri2 = pB;

    if (pTri1->depth < pTri2->depth) {
        return 1;
    }
    if (pTri2->depth < pTri1->depth) {
        return -1;
    }
    return 0;
}

/*
================
XRenderDepthSort
================
*/
void XRenderDepthSort(float (*localView)[4], f32 **ppXYZ, f32 ***ppUV, f32 **ppRGB, f32 **ppNorm, s32 vertices)
{
    sXClass *pXClass = &gXClass;
    sPS2TriDepth *pTriDepth;
    f32 *pNewXYZ;
    f32 *pNewUV[4];
    f32 *pNewRGB;
    f32 *pNewNorm;
    s32 i;
    s32 uv;
    s32 triangles;
    f32 z;
    f32 *pUV;
    s128 *pSrc;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s128 *pDst;    // unused as well

    triangles = vertices / 3;

    pNewXYZ = XMemAlloc(vertices * 16);
    if (!pNewXYZ) {
        return;
    }
    pNewRGB = XMemAlloc(vertices * 16);
    if (!pNewRGB) {
        return;
    }
    if (*ppNorm) {
        pNewNorm = XMemAlloc(vertices * 16);
        if (!pNewNorm) {
            return;
        }
    } else {
        pNewNorm = NULL;
    }

    for (i = 0; i < 4; i++) {
        pUV = (f32 *) ppUV[i];

        if (pUV) {
            pNewUV[i] = XMemAlloc(vertices * 16);
            if (!pNewUV[i]) {
                return;
            }
            continue;
        }

        pNewUV[i] = NULL;
    }

    for (i = 0; i < vertices; i++) {
        z = (*localView)[2] * (*ppXYZ)[i * 4] + localView[1][2] * (*ppXYZ)[i * 4 + 1] + localView[2][2]
                * (*ppXYZ)[i * 4 + 2] + localView[3][2];
        pNewXYZ[i * 4] = z;
    }

    pTriDepth = XMemAlloc(triangles * 8);
    if (!pTriDepth) {
        return;
    }
    for (i = 0; i < triangles; i++) {
        pTriDepth[i].depth = pNewXYZ[i * 12] + pNewXYZ[i * 12 + 4] + pNewXYZ[i * 12 + 8];
        pTriDepth[i].tri = i;
    }

    qsort(pTriDepth, triangles, 8, XRenderSortTris);

    for (i = 0; i < triangles; i++) {
        *(u_long128 *) &pNewXYZ[i * 12] = *(u_long128 *) &(*ppXYZ)[pTriDepth[i].tri * 12];
        *(u_long128 *) &pNewXYZ[(i * 3 + 1) * 4] = *(u_long128 *) &(*ppXYZ)[(pTriDepth[i].tri * 3 + 1) * 4];
        *(u_long128 *) &pNewXYZ[(i * 3 + 2) * 4] = *(u_long128 *) &(*ppXYZ)[(pTriDepth[i].tri * 3 + 2) * 4];
    }

    for (i = 0; i < triangles; i++) {
        *(u_long128 *) &pNewRGB[i * 12] = *(u_long128 *) &(*ppRGB)[pTriDepth[i].tri * 12];
        *(u_long128 *) &pNewRGB[(i * 3 + 1) * 4] = *(u_long128 *) &(*ppRGB)[(pTriDepth[i].tri * 3 + 1) * 4];
        *(u_long128 *) &pNewRGB[(i * 3 + 2) * 4] = *(u_long128 *) &(*ppRGB)[(pTriDepth[i].tri * 3 + 2) * 4];
    }

    if (pNewNorm) {
        for (i = 0; i < triangles; i++) {
            *(u_long128 *) &pNewNorm[i * 12] = *(u_long128 *) &(*ppNorm)[pTriDepth[i].tri * 12];
            *(u_long128 *) &pNewNorm[(i * 3 + 1) * 4] = *(u_long128 *) &(*ppNorm)[(pTriDepth[i].tri * 3 + 1) * 4];
            *(u_long128 *) &pNewNorm[(i * 3 + 2) * 4] = *(u_long128 *) &(*ppNorm)[(pTriDepth[i].tri * 3 + 2) * 4];
        }
    }

    for (uv = 0; uv < 4; uv++) {
        if (pNewUV[uv]) {
            for (i = 0; i < triangles; i++) {
                pUV = (f32 *) ppUV[uv];

                *(u_long128 *) &pNewUV[uv][i * 12] = *(u_long128 *) &pUV[pTriDepth[i].tri * 12];
                *(u_long128 *) &pNewUV[uv][(i * 3 + 1) * 4] = *(u_long128 *) &pUV[(pTriDepth[i].tri * 3 + 1) * 4];
                *(u_long128 *) &pNewUV[uv][(i * 3 + 2) * 4] = *(u_long128 *) &pUV[(pTriDepth[i].tri * 3 + 2) * 4];
            }
        }
    }

    *ppXYZ = pNewXYZ;
    *ppRGB = pNewRGB;
    *ppNorm = pNewNorm;
    *ppUV = (f32 **) pNewUV[0];
    ppUV[1] = (f32 **) pNewUV[1];
    ppUV[2] = (f32 **) pNewUV[2];
    ppUV[3] = (f32 **) pNewUV[3];
}

/*
================
XRenderDepthSortV2
================
*/
void XRenderDepthSortV2(float (*localView)[4], f32 **ppXYZ, f32 ***ppUV, f32 **ppRGB, f32 **ppNorm, s32 vertices)
{
    sXClass *pXClass = &gXClass;
    sPS2TriDepth *pTriDepth;
    f32 *pNewXYZ;
    f32 *pNewUV[4];
    f32 *pNewRGB;
    f32 *pNewNorm;
    s32 i;
    s32 uv;
    s32 triangles;
    f32 z;
    f32 *pUV;
    s128 *pSrc;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s128 *pDst;    // unused as well

    triangles = vertices / 3;

    pNewXYZ = XMemAlloc(vertices * 16);
    if (!pNewXYZ) {
        return;
    }
    pNewRGB = XMemAlloc(vertices * 4);
    if (!pNewRGB) {
        return;
    }
    if (*ppNorm) {
        pNewNorm = XMemAlloc(vertices * 16);
        if (!pNewNorm) {
            return;
        }
    } else {
        pNewNorm = NULL;
    }

    for (i = 0; i < 4; i++) {
        pUV = (f32 *) ppUV[i];

        if (pUV) {
            pNewUV[i] = XMemAlloc(vertices * 16);
            if (!pNewUV[i]) {
                return;
            }
            continue;
        }

        pNewUV[i] = NULL;
    }

    for (i = 0; i < vertices; i++) {
        z = (*localView)[2] * (*ppXYZ)[i * 4] + localView[1][2] * (*ppXYZ)[i * 4 + 1] + localView[2][2]
                * (*ppXYZ)[i * 4 + 2] + localView[3][2];
        pNewXYZ[i * 4] = z;
    }

    pTriDepth = XMemAlloc(triangles * 8);
    if (!pTriDepth) {
        return;
    }
    for (i = 0; i < triangles; i++) {
        pTriDepth[i].depth = pNewXYZ[i * 12] + pNewXYZ[i * 12 + 4] + pNewXYZ[i * 12 + 8];
        pTriDepth[i].tri = i;
    }

    qsort(pTriDepth, triangles, 8, XRenderSortTris);

    for (i = 0; i < triangles; i++) {
        *(u_long128 *) &pNewXYZ[i * 12] = *(u_long128 *) &(*ppXYZ)[pTriDepth[i].tri * 12];
        *(u_long128 *) &pNewXYZ[(i * 3 + 1) * 4] = *(u_long128 *) &(*ppXYZ)[(pTriDepth[i].tri * 3 + 1) * 4];
        *(u_long128 *) &pNewXYZ[(i * 3 + 2) * 4] = *(u_long128 *) &(*ppXYZ)[(pTriDepth[i].tri * 3 + 2) * 4];
    }

    for (i = 0; i < triangles; i++) {
        ((u32 *) pNewRGB)[i * 3] = ((u32 *) *ppRGB)[pTriDepth[i].tri * 3];
        ((u32 *) pNewRGB)[i * 3 + 1] = ((u32 *) *ppRGB)[pTriDepth[i].tri * 3 + 1];
        ((u32 *) pNewRGB)[i * 3 + 2] = ((u32 *) *ppRGB)[pTriDepth[i].tri * 3 + 2];
    }

    if (pNewNorm) {
        for (i = 0; i < triangles; i++) {
            *(u_long128 *) &pNewNorm[i * 12] = *(u_long128 *) &(*ppNorm)[pTriDepth[i].tri * 12];
            *(u_long128 *) &pNewNorm[(i * 3 + 1) * 4] = *(u_long128 *) &(*ppNorm)[(pTriDepth[i].tri * 3 + 1) * 4];
            *(u_long128 *) &pNewNorm[(i * 3 + 2) * 4] = *(u_long128 *) &(*ppNorm)[(pTriDepth[i].tri * 3 + 2) * 4];
        }
    }

    for (uv = 0; uv < 4; uv++) {
        if (pNewUV[uv]) {
            for (i = 0; i < triangles; i++) {
                pUV = (f32 *) ppUV[uv];

                *(u_long128 *) &pNewUV[uv][i * 12] = *(u_long128 *) &pUV[pTriDepth[i].tri * 12];
                *(u_long128 *) &pNewUV[uv][(i * 3 + 1) * 4] = *(u_long128 *) &pUV[(pTriDepth[i].tri * 3 + 1) * 4];
                *(u_long128 *) &pNewUV[uv][(i * 3 + 2) * 4] = *(u_long128 *) &pUV[(pTriDepth[i].tri * 3 + 2) * 4];
            }
        }
    }

    *ppXYZ = pNewXYZ;
    *ppRGB = pNewRGB;
    *ppNorm = pNewNorm;
    *ppUV = (f32 **) pNewUV[0];
    ppUV[1] = (f32 **) pNewUV[1];
    ppUV[2] = (f32 **) pNewUV[2];
    ppUV[3] = (f32 **) pNewUV[3];
}

/*
================
XRenderObject
================
*/
void XRenderObject(sXMD *pObject)
{
    sXClass *pXClass = &gXClass;
    sXMatrices *pXMatrices = &gXMatrices;
    s32 mat;
    s32 pass;
    s32 vertices;
    s32 startVertex;
    u32 sendQWC;
    s32 useTexture;
    s32 useFog;
    u32 dataOffset;
    sXMDMat *pMat;
    sXMDMatPass *pPass;
    u32 *pStateData;
    sceVu0FMATRIX revYMat;
    sceVu0FMATRIX textureMat;    // unused in the original as well: the debug info and the stack frame have it
    u32 *pData;
    u32 *pDataStart;
    u128 giftag;
    u64 alpha;
    u64 test;    // unused as well
    u64 frame;
    u64 prim;
    u64 fogcol;
    s32 uploaded;
    s32 needNormals;
    s32 offsets;
    s32 vertsPerBlock;
    s32 white;
    s32 i;
    eXTexCoordMode texCoordMode;
    s32 useTexMat;
    f32 *pXYZ;
    f32 *pUV[4];
    f32 *pRGB;
    f32 *pNorm;
    u64 tex0;
    u32 rgbFormat;
    u32 sendRGBQWC;

    if (pXClass->renderState[X_RENDERER_OFF]) {
        return;
    }

    if (pXClass->renderState[X_CLIPPING]) {
        pXClass->clippedShapesDrawn++;
    } else {
        pXClass->shapesDrawn++;
    }

    rgbFormat = 0xC000000;
    if (pObject->flags >> 16 >= 2) {
        rgbFormat = 0xE000000;
    }

    pXClass->dirtyRenderStates |= 0x12;
    pXClass->dirtyRenderStates &= 0xFFFFF597;

    pStateData = XRenderStateData();
    if (pStateData) {
        XDMAAddCall(X_VIF1, pStateData);
    }

    XVu0UnitMatrix(revYMat);
    revYMat[1][1] = -1.0f;

    XVu0CopyMatrix((float (*)[4]) pXMatrices, (float (*)[4]) XGetModel());
    XVu0CopyMatrix(pXMatrices->worldView, (float (*)[4]) XGetView());
    XVu0MulMatrixNegY(pXMatrices->localView, pXMatrices->worldView, (float (*)[4]) pXMatrices);

    XVu0MulMatrix(pXMatrices->localScreen, pXClass->projViewScreen, pXMatrices->localView);

    if (pXClass->renderState[X_CLIPPING]) {
        XVu0MulMatrixNegY(pXMatrices->localClip, pXClass->projViewClip, pXMatrices->localView);
        XVu0CopyMatrixNegY(pXMatrices->clipScreen, pXClass->projClipScreen);
    }

    if (pXClass->renderState[X_LIGHTING]) {
        XVu0NormalLightMatrix(pXMatrices->localLight, pXClass->lights[1].direction, pXClass->lights[2].direction,
                pXClass->lights[3].direction);
        XVu0MulMatrixNoTrans(pXMatrices->localLight, pXMatrices->localLight, (float (*)[4]) pXMatrices);

        XVu0LightColorMatrix(pXMatrices->lightColor, pXClass->lights[1].color, pXClass->lights[2].color,
                pXClass->lights[3].color, pXClass->lights[0].color);
    }

    for (mat = 0; mat < pObject->materials; mat++) {
        pMat = pObject->pMaterialList[mat];

        pXYZ = pMat->pXYZ;
        pUV[0] = pMat->pUV[0];
        pUV[1] = pMat->pUV[1];
        pUV[2] = pMat->pUV[2];
        pUV[3] = pMat->pUV[3];
        pRGB = pMat->pRGB;
        pNorm = pMat->pNorm;

        if (pObject->flags & 1) {
            if (rgbFormat == 0xC000000) {
                XRenderDepthSort(pXMatrices->localView, &pXYZ, (f32 ***) pUV, &pRGB, &pNorm, pMat->vertices);
            } else {
                XRenderDepthSortV2(pXMatrices->localView, &pXYZ, (f32 ***) pUV, &pRGB, &pNorm, pMat->vertices);
            }
        }

        for (pass = 0; pass < pMat->numPasses && pass < pXClass->maxPasses; pass++) {
            pPass = &pMat->pass[pass];

            if (pXClass->renderState[X_CLIPPING]) {
                pXClass->clippedVertsDrawn += pMat->vertices;
            } else {
                pXClass->vertsDrawn += pMat->vertices;
            }

            useTexture = 0;
            frame = pXClass->currFrameReg;
            fogcol = pXClass->fogR | (pXClass->fogG << 8) | (pXClass->fogB << 16);
            switch (pPass->blend) {
            case X_BLEND_NONE:
                alpha = 0;
                break;
            case X_BLEND_ADDITIVE:
                alpha = 0x8000000029L;
                fogcol = 0;
                break;
            case X_BLEND_SUBTRACTIVE:
                alpha = 0x80000000A1L;
                fogcol = 0;
                break;
            case X_BLEND_ALPHACHANNEL:
                alpha = 0x8000000044L;
                break;
            case X_BLEND_DSTALPHACHANNEL:
                alpha = 0x8000000054L;
                break;
            case X_BLEND_ALPHAMASK:
                alpha = 0;
                frame |= 0xFFFFFF00000000L;
                break;
            case X_BLEND_DSTALPHAADDITIVE:
                alpha = 68719476824L;
                fogcol = 0;
                break;
            case X_BLEND_BUMP:
                UASSERT(1878, 0);
                break;
            default:
                UASSERT(1882, 0);
                break;
            }

            switch (pPass->texCoordMode) {
            case X_TEXCOORD_PASS_THRU:
                useTexMat = 0;
                texCoordMode = X_TEXCOORD_PASS_THRU;
                break;
            case X_TEXCOORD_USE_NORMAL:
                useTexMat = 1;
                texCoordMode = X_TEXCOORD_USE_NORMAL;
                break;
            case X_TEXCOORD_USE_REFLECTION:
                useTexMat = 1;
                texCoordMode = X_TEXCOORD_USE_REFLECTION;
                break;
            case X_TEXCOORD_USE_POSITION:
                UASSERT(1907, 0);
                break;
            default:
                break;
            }

            white = 0;
            if (pXClass->renderState[X_WHITE] || (pMat->selfIllumination == 1.0f && pass == 1)) {
                white = 1;
            }

            if (pXClass->renderState[X_WHITE]) {
                alpha = 0;
            }

            if (pPass->pTexture && pXClass->renderState[X_WHITE] == 0) {
                uploaded = XTexEnsureResident(pPass->pTexture);
                useTexture = 1;

                if ((int) pPass->pTexture == -1) {
                    tex0 = SCE_GS_SET_TEX0(pXClass->drawEnv.frame1.FBP * 32, MAX(1, pXClass->videoWidth / 64), 0,
                            XTexBitCount(pXClass->videoWidth), XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

                    XRenderSetupPass(pPass->pTexture->flags, tex0, alpha, frame, fogcol, uploaded);
                } else {
                    if ((int) pPass->pTexture == -2) {
                        tex0 = SCE_GS_SET_TEX0(0, MAX(1, pXClass->videoWidth / 64), 2,
                                XTexBitCount(pXClass->videoWidth), XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

                        XRenderSetupPass(0, tex0, alpha, frame, fogcol, uploaded);
                    } else {
                        XRenderSetupPass(pPass->pTexture->flags, pPass->pTexture->tex0_1, alpha, frame, fogcol,
                                uploaded);
                    }
                }
            } else {
                XRenderSetupPass(0, 0, alpha, frame, fogcol, 0);
            }

            XRenderSetupVU(&offsets, &needNormals, &useFog, useTexMat, texCoordMode, pass);

            if (pXClass->renderState[X_CLIPPING]) {
                if (offsets == 1) {
                    vertsPerBlock = 74;
                } else {
                    vertsPerBlock = 54;
                }
            } else {
                if (offsets == 1) {
                    vertsPerBlock = 82;
                } else {
                    vertsPerBlock = 62;
                }
            }

            if (white) {
                if (rgbFormat == 0xC000000) {
                    pRGB = XMemAlloc(pMat->vertices * 16);
                    if (!pRGB) {
                        return;
                    }
                    for (i = 0; i < pMat->vertices * 4; i += 4) {
                        ((u32 *) pRGB)[i] = 255;
                        ((u32 *) pRGB)[i + 1] = 255;
                        ((u32 *) pRGB)[i + 2] = 255;
                        ((u32 *) pRGB)[i + 3] = 128;
                    }
                } else {
                    pRGB = XMemAlloc(pMat->vertices * 4);
                    if (!pRGB) {
                        return;
                    }
                    for (i = 0; i < pMat->vertices; i++) {
                        ((u32 *) pRGB)[i] = 0x80FFFFFF;
                    }
                }
            }

            startVertex = 0;
            vertices = vertsPerBlock;
            if (vertices > pMat->vertices) {
                vertices = pMat->vertices;
            }
            while (vertices - 2 > startVertex) {
                sendQWC = vertices - startVertex;
                if (rgbFormat == 0xC000000) {
                    sendRGBQWC = sendQWC;
                } else {
                    sendRGBQWC = (sendQWC + 3) >> 2;
                }
                dataOffset = startVertex * 4;

                pDataStart = pData = XMemAlloc(16);
                if (!pDataStart) {
                    return;
                }
                *pData++ = sendQWC | 0x8000;

                prim = 12;
                if (alpha) {
                    prim |= 0x40;
                }
                if (useTexture) {
                    prim |= 0x10;
                }
                if (useFog) {
                    prim |= 0x20;
                }
                *pData++ = (int) ((prim << 15) | 0x30004000);

                *pData++ = 1042;
                *pData++ = 0;
                {
                    u128 *pBigData;

                    pBigData = (u128 *) pData;
                    memcpy(pBigData, &giftag, 16);
                }
                XDMAAddRefUnpack(X_VIF1, pDataStart, 1, 0x8000, 0xC000000, 1);

                if (pXClass->renderState[X_CLIPPING]) {
                    if (offsets == 1) {
                        if (rgbFormat == 0xC000000) {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, 32845, rgbFormat, sendQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, 32845, rgbFormat,
                                    sendRGBQWC << 2);
                        }
                        if (needNormals) {
                            UASSERT(2070, pNorm);
                            XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, 32921, 0xC000000, sendQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, 32921, 0xC000000, sendQWC);
                        }
                        XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                    } else {
                        UASSERT(2079, pNorm);
                        if (rgbFormat == 0xC000000) {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, 32826, rgbFormat, sendRGBQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, 32826, rgbFormat,
                                    sendRGBQWC << 2);
                        }
                        XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                        XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, 32883, 0xC000000, sendQWC);
                        XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, 32940, 0xC000000, sendQWC);
                    }
                } else {
                    if (offsets == 1) {
                        if (rgbFormat == 0xC000000) {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, 0x8054, rgbFormat, sendRGBQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, 0x8054, rgbFormat,
                                    sendRGBQWC << 2);
                        }
                        if (needNormals) {
                            UASSERT(2107, pNorm);
                            XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, 32935, 0xC000000, sendQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, 32935, 0xC000000, sendQWC);
                        }
                        XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                    } else {
                        UASSERT(2116, pNorm);
                        if (rgbFormat == 0xC000000) {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset], sendRGBQWC, 32831, rgbFormat, sendRGBQWC);
                        } else {
                            XDMAAddRefUnpack(X_VIF1, &pRGB[dataOffset >> 2], sendRGBQWC, 32831, rgbFormat,
                                    sendRGBQWC << 2);
                        }
                        XDMAAddRefUnpack(X_VIF1, &pXYZ[dataOffset], sendQWC, 0x8001, 0xC000000, sendQWC);
                        XDMAAddRefUnpack(X_VIF1, dataOffset + pUV[pass], sendQWC, 32893, 0xC000000, sendQWC);
                        XDMAAddRefUnpack(X_VIF1, &pNorm[dataOffset], sendQWC, 32955, 0xC000000, sendQWC);
                    }
                }

                startVertex = vertices - 2;
                vertices = startVertex + vertsPerBlock;
                if (vertices > pMat->vertices) {
                    vertices = pMat->vertices;
                }

                XDMAAddMSCNT(X_VIF1);
            }
        }
    }

    pXClass->dirtyRenderStates |= 0xA69;
}

/*
================
XRenderLine
================
*/
void XRenderLine(sXLineData *pLine)
{
}

/*
================
XGetClipPlane
================
*/
sVec3 *XGetClipPlane(eXClipPlane plane)
{
    sXClass *pXClass = &gXClass;

    return (sVec3 *) &pXClass->clippingPlanes[plane];
}

sXMatrices gXMatrices;

/*
================
XRenderSetupPass
================
*/
static inline void XRenderSetupPass(u32 xtxFlags, u64 tex0, u64 alpha, u64 frame, u64 fogcol, s32 texflush)
{
    sXClass *pXClass = &gXClass;
    s32 qwc;
    u32 *pDataStart;
    u32 *pData;
    u32 clamp;

    qwc = 6;
    if (texflush != 0) {
        qwc++;
    }
    pDataStart = pData = XMemAlloc(qwc * 16);
    if (!pData) {
        return;
    }

    *pData++ = (qwc - 1) | 0x8000;
    *pData++ = 0x10000000;
    *pData++ = 14;
    *pData++ = 0;

    clamp = 5;
    if (xtxFlags & 1) {
        clamp &= 0xC;
    }
    if (xtxFlags & 2) {
        clamp &= 3;
    }
    *pData++ = clamp;
    *pData++ = 0;
    *pData++ = 8;
    *pData++ = 0;

    *pData++ = (int) tex0;
    *pData++ = (int) (tex0 >> 32);
    *pData++ = 6;
    *pData++ = 0;

    *pData++ = (int) alpha;
    *pData++ = (int) (alpha >> 32);
    *pData++ = 66;
    *pData++ = 0;

    *pData++ = (int) frame;
    *pData++ = (int) (frame >> 32);
    *pData++ = 76;
    *pData++ = 0;

    *pData++ = (int) fogcol;
    *pData++ = 0;
    *pData++ = 61;
    *pData++ = 0;
    if (texflush != 0) {
        *pData++ = 0;
        *pData++ = 0;
        *pData++ = 63;
        *pData++ = 0;
    }

    XDMAAddRefDirect(X_VIF1, pDataStart, qwc);
    XDMAAddFlush(X_VIF1);
}
