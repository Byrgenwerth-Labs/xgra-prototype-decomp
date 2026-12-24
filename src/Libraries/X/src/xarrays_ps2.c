// xarrays_ps2.c -- vertex arrays: draws them, and builds a model from them (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xlibvu0_ps2.inl"
#include "xdma_ps2.inl"

/*
================
XArrayInit
================
*/
void XArrayInit(void)
{
    sXClass *pXClass = &gXClass;
    s32 i;

    pXClass->pColorArray = NULL;
    pXClass->colorArrayStride = 0;
    pXClass->pEdgeFlagArray = NULL;
    pXClass->edgeFlagArrayStride = 0;
    pXClass->pNormalArray = NULL;
    pXClass->normalArrayStride = 0;
    for (i = 0; i < 4; i++) {
        pXClass->pTexCoordArray[i] = NULL;
        pXClass->texCoordArrayStride[i] = 0;
    }
    pXClass->pVertexArray = NULL;
    pXClass->vertexArrayStride = 0;
}

/*
================
XVertexPointer
================
*/
void XVertexPointer(f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pVertexArray = pPtr;
        pXClass->vertexArrayStride = stride;
    } else {
        pXClass->pVertexArray = NULL;
        pXClass->vertexArrayStride = 0;
    }
}

/*
================
XColorPointer
================
*/
void XColorPointer(u8 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pColorArray = pPtr;
        pXClass->colorArrayStride = stride;
    } else {
        pXClass->pColorArray = NULL;
        pXClass->colorArrayStride = 0;
    }
}

/*
================
XTexCoordPointer
================
*/
void XTexCoordPointer(s32 pass, f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    UASSERT(156, pass >= 0 && pass < 4);

    if (pPtr) {
        pXClass->pTexCoordArray[pass] = pPtr;
        pXClass->texCoordArrayStride[pass] = stride;
    } else {
        pXClass->pTexCoordArray[pass] = NULL;
        pXClass->texCoordArrayStride[pass] = 0;
    }
}

/*
================
XNormalPointer
================
*/
void XNormalPointer(f32 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pNormalArray = pPtr;
        pXClass->normalArrayStride = stride;
    } else {
        pXClass->pNormalArray = NULL;
        pXClass->normalArrayStride = 0;
    }
}

/*
================
XEdgeFlagPointer
================
*/
void XEdgeFlagPointer(s8 *pPtr, s32 stride)
{
    sXClass *pXClass = &gXClass;

    if (pPtr) {
        pXClass->pEdgeFlagArray = pPtr;
        pXClass->edgeFlagArrayStride = stride;
    } else {
        pXClass->pEdgeFlagArray = NULL;
        pXClass->edgeFlagArrayStride = 0;
    }
}

/*
================
XBuildXMDFromArrays
================
*/
static sXMD *XBuildXMDFromArrays(eXPrimitive prim, s32 first, s32 count, s32 persist)
{
    sXClass *pXClass = &gXClass;
    sXMDMat *pMat;
    sXMD *pXMD;
    s32 pass;
    s32 i;
    f32 *pSrc;
    f32 *pDst;
    u8 *pSrc8;
    u8 *pDst8;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u8 *pEdge;
    s32 setAdc;
    u8 *pData;
    s32 size;
    s32 numPasses;

    for (numPasses = 0; numPasses < 4; numPasses++) {
        if (pXClass->renderState[numPasses + 14] == 0) {
            break;
        }
    }

    size = 128;
    size += ((count * 16 + 15) & 0xFFFFFFF0) * 3;
    size += ((count * 16 + 15) & 0xFFFFFFF0) * numPasses;

    if (persist) {
        pData = NULL;
        MemDEBUGBlockAllocLo((memHandle *) &pData, size, "X:/Dev/Libraries/X/src/xarrays_ps2.c", 247);
    } else {
        pData = XMemAlloc(size);
        if (!pData) {
            return NULL;
        }
    }

    pXMD = (sXMD *) pData;
    pData += 32;

    pMat = (sXMDMat *) pData;
    pData += 96;

    pXMD->triangles = 0;
    pXMD->vertices = count;
    pXMD->pFixups = NULL;
    pXMD->flags = 0;
    pXMD->materials = 1;
    pXMD->pMaterialList[0] = pMat;

    for (pMat->numPasses = 0; pMat->numPasses < numPasses; pMat->numPasses++) {
        pMat->vertices = count;
        pMat->selfIllumination = 0.0f;
        pMat->pass[pMat->numPasses].pTexture = pXClass->pTexture[pMat->numPasses];
        pMat->pass[pMat->numPasses].blend = pXClass->blendFunc[pMat->numPasses];
        pMat->pass[pMat->numPasses].texCoordMode = pXClass->texCoordMode[pMat->numPasses];
    }

    pMat->pXYZ = (f32 *) pData;
    pData = &pData[count * 16];
    pMat->pNorm = (f32 *) pData;
    pData = &pData[count * 16];
    pMat->pRGB = (f32 *) pData;
    pData = &pData[count * 16];
    for (pass = 0; pass < pMat->numPasses; pass++) {
        pMat->pUV[pass] = (f32 *) pData;
        pData = &pData[count * 16];
    }

    UASSERT(307, pXClass->pVertexArray != NULL);
    pSrc = pXClass->pVertexArray;
    pDst = pMat->pXYZ;
    for (i = 0; i < count; i++) {
        *pDst = *pSrc;
        pDst[1] = pSrc[1];
        pDst[2] = pSrc[2];
        pDst += 4;
        pSrc = (f32 *) ((int) pSrc + pXClass->vertexArrayStride);
    }

    if (pXClass->pNormalArray) {
        pSrc = pXClass->pNormalArray;
        pDst = pMat->pNorm;
        pEdge = (u8 *) pXClass->pEdgeFlagArray;
        setAdc = 0;
        if (pEdge) {
            for (i = 0; i < count; i++) {
                if (*pEdge) {
                    setAdc = 2;
                }
                *pDst = *pSrc;
                pDst[1] = pSrc[1];
                pDst[2] = pSrc[2];
                if (setAdc) {
                    ((u32 *) pDst)[3] = 0x3F808000;
                } else {
                    ((u32 *) pDst)[3] = 0x3F800000;
                }
                pDst += 4;
                pSrc = (f32 *) ((int) pSrc + pXClass->normalArrayStride);
                pEdge = &pEdge[pXClass->edgeFlagArrayStride];

                if (setAdc) {
                    setAdc--;
                }
            }
        } else {
            for (i = 0; i < count; i++) {
                *pDst = *pSrc;
                pDst[1] = pSrc[1];
                pDst[2] = pSrc[2];
                ((u32 *) pDst)[3] = 0x3F808000;
                pDst += 4;
                pSrc = (f32 *) ((int) pSrc + pXClass->normalArrayStride);
            }
        }
    }

    if (pXClass->pColorArray) {
        pSrc8 = pXClass->pColorArray;
        pDst = pMat->pRGB;
        for (i = 0; i < count; i++) {
            if (pXClass->textureSet) {
                ((u32 *) pDst)[0] = *pSrc8 >> 1;
                ((u32 *) pDst)[1] = pSrc8[1] >> 1;
                ((u32 *) pDst)[2] = pSrc8[2] >> 1;
                ((u32 *) pDst)[3] = pSrc8[3] >> 1;
            } else {
                ((u32 *) pDst)[0] = pSrc8[0];
                ((u32 *) pDst)[1] = pSrc8[1];
                ((u32 *) pDst)[2] = pSrc8[2];
                ((u32 *) pDst)[3] = pSrc8[3];
            }
            pDst += 4;
            pSrc8 = &pSrc8[pXClass->colorArrayStride];
        }
    } else {
        pDst = pMat->pRGB;
        for (i = 0; i < count; i++) {
            ((u32 *) pDst)[0] = 128;
            ((u32 *) pDst)[1] = 128;
            ((u32 *) pDst)[2] = 128;
            ((u32 *) pDst)[3] = 128;
            pDst += 4;
        }
    }

    for (pass = 0; pass < pMat->numPasses; pass++) {
        for (i = 0; i < count; i++) {
            if (pXClass->pTexCoordArray[pass]) {
                pSrc = pXClass->pTexCoordArray[pass];
                pDst = pMat->pUV[pass];
                pEdge = (u8 *) pXClass->pEdgeFlagArray;
                setAdc = 0;
                if (pEdge) {
                    for (i = 0; i < count; i++) {
                        if (*pEdge) {
                            setAdc = 2;
                        }
                        *pDst = *pSrc;
                        pDst[1] = pSrc[1];
                        pDst[2] = 1.0f;
                        if (setAdc) {
                            ((u32 *) pDst)[3] = 0x3F808000;
                        } else {
                            ((u32 *) pDst)[3] = 0x3F800000;
                        }
                        pDst += 4;
                        pSrc = (f32 *) ((int) pSrc + pXClass->texCoordArrayStride[pass]);
                        pEdge = &pEdge[pXClass->edgeFlagArrayStride];

                        if (setAdc) {
                            setAdc--;
                        }
                    }
                } else {
                    for (i = 0; i < count; i++) {
                        *pDst = *pSrc;
                        pDst[1] = pSrc[1];
                        pDst[2] = 1.0f;
                        ((u32 *) pDst)[3] = 0x3F800000;
                        pDst += 4;
                        pSrc = (f32 *) ((int) pSrc + pXClass->texCoordArrayStride[pass]);
                    }
                }
                continue;
            }

            pDst = pMat->pUV[pass];
            pEdge = (u8 *) pXClass->pEdgeFlagArray;
            setAdc = 0;
            if (pEdge) {
                for (i = 0; i < count; i++) {
                    if (*pEdge) {
                        setAdc = 2;
                    }
                    *pDst = 0.0f;
                    pDst[1] = 0.0f;
                    pDst[2] = 1.0f;
                    if (setAdc) {
                        ((u32 *) pDst)[3] = 0x3F808000;
                    } else {
                        ((u32 *) pDst)[3] = 0x3F800000;
                    }
                    pDst += 4;
                    pEdge = &pEdge[pXClass->edgeFlagArrayStride];

                    if (setAdc) {
                        setAdc--;
                    }
                }
                continue;
            }

            for (i = 0; i < count; i++) {
                *pDst = 0.0f;
                pDst[1] = 0.0f;
                pDst[2] = 1.0f;
                ((u32 *) pDst)[3] = 0x3F800000;
                pDst += 4;
            }
        }
    }

    return pXMD;
}

/*
================
XMemFreeXMD
================
*/
void XMemFreeXMD(sXMD *pXMD)
{
    MemDEBUGBlockFree((memHandle *) &pXMD, __FILE__, 502);
}

/*
================
XProjectAndClipLine
================
*/
void XProjectAndClipLine(sVec3 *pPos1, sVec3 *pPos2)
{
}

/*
================
XDrawLines
================
*/
void XDrawLines(s32 first, s32 count)
{
    sXClass *pXClass = &gXClass;
    sceVu0FMATRIX localWorld;
    sceVu0FMATRIX worldView;
    sceVu0FMATRIX localView;
    sceVu0FMATRIX revYMat;
    sceVu0FVECTOR pos0;    // unused in the original as well: the debug info and the stack frame have it
    sceVu0FVECTOR pos1;    // unused as well
    f32 *pDataStart;
    s32 lines;

    XVu0UnitMatrix(revYMat);
    revYMat[1][1] = -1.0f;

    XVu0CopyMatrix(localWorld, (float (*)[4]) XGetModel());
    XVu0CopyMatrix(worldView, (float (*)[4]) XGetView());
    XVu0MulMatrix(localView, worldView, localWorld);
    XVu0MulMatrix(localView, revYMat, localView);

    lines = count / 2;

    pDataStart = XMemAlloc((lines * 2 + 1) * 16);
    if (!pDataStart) {
        return;
    }
}

/*
================
XDrawLineStrip
================
*/
void XDrawLineStrip(s32 first, s32 count)
{
    sXClass *pXClass = &gXClass;
    sceVu0FMATRIX localWorld;
    sceVu0FMATRIX worldView;
    sceVu0FMATRIX localView;
    sceVu0FMATRIX revYMat;
    sceVu0FVECTOR pos0;    // unused in the original as well: the debug info and the stack frame have it
    sceVu0FVECTOR pos1;    // unused as well
    f32 *pDataStart;
    s32 lines;

    XVu0UnitMatrix(revYMat);
    revYMat[1][1] = -1.0f;

    XVu0CopyMatrix(localWorld, (float (*)[4]) XGetModel());
    XVu0CopyMatrix(worldView, (float (*)[4]) XGetView());
    XVu0MulMatrix(localView, worldView, localWorld);
    XVu0MulMatrix(localView, revYMat, localView);

    lines = count - 1;

    pDataStart = XMemAlloc((lines * 2 + 1) * 16);
    if (!pDataStart) {
        return;
    }
}

/*
================
XDrawArrays
================
*/
void XDrawArrays(eXPrimitive prim, s32 first, s32 count)
{
    sXMD *pXMD;

    if (prim != X_TRIANGLES && prim != X_TRIANGLE_STRIP) {
        if (prim == X_LINES) {
            XDrawLines(first, count);
        } else {
            if (prim == X_LINE_STRIP) {
                XDrawLineStrip(first, count);
            }
        }
        return;
    }

    pXMD = XBuildXMDFromArrays(prim, first, count, 0);
    if (!pXMD) {
        return;
    }

    XRenderObject(pXMD);
}

/*
================
XDrawArraysToXmd
================
*/
sXMD *XDrawArraysToXmd(eXPrimitive prim, s32 first, s32 count)
{
    sXMD *pXMD;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    return XBuildXMDFromArrays(prim, first, count, 1);
}
