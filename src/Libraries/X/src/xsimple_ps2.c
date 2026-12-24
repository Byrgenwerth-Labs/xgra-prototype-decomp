// xsimple_ps2.c -- draws single vertices, collected in a list of 64

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

static sXSimpleClass gXSimpleClass = { 0 };

/*
================
XBegin
================
*/
void XBegin(eXPrimitive prim)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;
    s32 i;

    UASSERT(116, !pXSimple->mode);

    pXSimple->VertexData.colour = 0xFFFFFFFF;
    pXSimple->VertexData.normal.x = 0.0f;
    pXSimple->VertexData.normal.y = 1.0f;
    pXSimple->VertexData.normal.z = 0.0f;
    pXSimple->VertexData.pos.x = 0.0f;
    pXSimple->VertexData.pos.y = 0.0f;
    pXSimple->VertexData.pos.z = 0.0f;
    for (i = 0; i < 4; i++) {
        pXSimple->VertexData.texcoord[i].x = 0.0f;
        pXSimple->VertexData.texcoord[i].y = 0.0f;
    }
    pXSimple->VertexData.edgeFlag = 0;

    pXSimple->mode = 1;
    pXSimple->prim = prim;
    pXSimple->index = 0;
}

/*
================
XSimpleFlush
================
*/
static void XSimpleFlush(void)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;
    sXClass *pXClass = &gXClass;
    f32 *pOldVertexPtr;
    f32 *pOldNormalPtr;
    u8 *pOldColorPtr;
    s8 *pOldEdgeFlagPtr;
    f32 *pOldTexCoordPtr[4];
    u32 oldVertexStride;
    u32 oldNormalStride;
    u32 oldColorStride;
    u32 oldEdgeFlagStride;
    u32 oldTexCoordStride[4];
    s32 i;

    pOldVertexPtr = pXClass->pVertexArray;
    pOldNormalPtr = pXClass->pNormalArray;
    pOldColorPtr = pXClass->pColorArray;
    pOldEdgeFlagPtr = pXClass->pEdgeFlagArray;
    for (i = 0; i < 4; i++) {
        pOldTexCoordPtr[i] = pXClass->pTexCoordArray[i];
    }

    oldVertexStride = pXClass->vertexArrayStride;
    oldNormalStride = pXClass->normalArrayStride;
    oldColorStride = pXClass->colorArrayStride;
    oldEdgeFlagStride = pXClass->edgeFlagArrayStride;
    for (i = 0; i < 4; i++) {
        oldTexCoordStride[i] = pXClass->texCoordArrayStride[i];
    }

    pXClass->pVertexArray = &pXSimple->VertexList[0].pos.x;
    pXClass->pNormalArray = &pXSimple->VertexList[0].normal.x;
    pXClass->pColorArray = (u8 *) &pXSimple->VertexList[0].colour;
    pXClass->pEdgeFlagArray = &pXSimple->VertexList[0].edgeFlag;
    for (i = 0; i < 4; i++) {
        pXClass->pTexCoordArray[i] = &pXSimple->VertexList[0].texcoord[i].x;
    }
    pXClass->vertexArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->normalArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->colorArrayStride = sizeof(pXSimple->VertexList[0]);
    pXClass->edgeFlagArrayStride = sizeof(pXSimple->VertexList[0]);
    for (i = 0; i < 4; i++) {
        pXClass->texCoordArrayStride[i] = sizeof(pXSimple->VertexList[0]);
    }

    XDrawArrays(pXSimple->prim, 0, pXSimple->index);

    pXClass->pVertexArray = pOldVertexPtr;
    pXClass->pNormalArray = pOldNormalPtr;
    pXClass->pColorArray = pOldColorPtr;
    pXClass->pEdgeFlagArray = pOldEdgeFlagPtr;
    for (i = 0; i < 4; i++) {
        pXClass->pTexCoordArray[i] = pOldTexCoordPtr[i];
    }

    pXClass->vertexArrayStride = oldVertexStride;
    pXClass->normalArrayStride = oldNormalStride;
    pXClass->colorArrayStride = oldColorStride;
    pXClass->edgeFlagArrayStride = oldEdgeFlagStride;
    for (i = 0; i < 4; i++) {
        pXClass->texCoordArrayStride[i] = oldTexCoordStride[i];
    }

    pXSimple->index = 0;
}

/*
================
XColor
================
*/
void XColor(u8 r, u8 g, u8 b, u8 a)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(229, pXSimple->mode);

    pXSimple->VertexData.colour = r | (g << 8) | (b << 16) | (a << 24);
}

/*
================
XTexCoord
================
*/
void XTexCoord(s32 pass, f32 u, f32 v)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(242, pass >= 0 && pass < 4);

    UASSERT(245, pXSimple->mode);

    pXSimple->VertexData.texcoord[pass].x = u;
    pXSimple->VertexData.texcoord[pass].y = v;
}

/*
================
XNormal
================
*/
void XNormal(f32 nx, f32 ny, f32 nz)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(259, pXSimple->mode);

    pXSimple->VertexData.normal.x = nx;
    pXSimple->VertexData.normal.y = ny;
    pXSimple->VertexData.normal.z = nz;
}

/*
================
XEdgeFlag
================
*/
void XEdgeFlag(s32 flag)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(274, pXSimple->mode);

    pXSimple->VertexData.edgeFlag = flag;
}

/*
================
XVertex
================
*/
void XVertex(f32 x, f32 y, f32 z)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(287, pXSimple->mode);

    if (pXSimple->index >= 64) {
        XSimpleFlush();
    }

    pXSimple->VertexData.pos.x = x;
    pXSimple->VertexData.pos.y = y;
    pXSimple->VertexData.pos.z = z;

    memcpy(&pXSimple->VertexList[pXSimple->index], &pXSimple->VertexData, sizeof(pXSimple->VertexData));
    pXSimple->index++;
}

/*
================
XEnd
================
*/
void XEnd(void)
{
    sXSimpleClass *pXSimple = &gXSimpleClass;

    UASSERT(312, pXSimple->mode);

    if (pXSimple->index > 0) {
        XSimpleFlush();
    }

    pXSimple->mode = 0;
}
