// xmem_ps2.c -- the two buffers for what is drawn, one a frame

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

u32 gXMemSpace = 0x300000;

u32 xMemWatermark = 0;

/*
================
XMemInit
================
*/
s32 XMemInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->bufferSize = gXMemSpace;
    if (!MemDEBUGBlockAllocLoAlign((memHandle *) &pXClass->pFrameBuffer[0], gXMemSpace, 64, __FILE__, 99)) {
        UASSERTTEXT(101, 0, "Unable to allocate X render buffer 0");
        return 0;
    }

    UASSERT(106, ((u32)pXClass->pFrameBuffer[0] & 0xf) == 0);

    if (!MemDEBUGBlockAllocLoAlign((memHandle *) &pXClass->pFrameBuffer[1], gXMemSpace, 64,
            __FILE__, 109)) {
        UASSERTTEXT(111, 0, "Unable to allocate X render buffer 1");
        return 0;
    }

    UASSERT(116, ((u32)pXClass->pFrameBuffer[1] & 0xf) == 0);

    pXClass->pFrameBuffer[0] = (u8 *) (((u32) pXClass->pFrameBuffer[0] & 0xFFFFFFF) | 0x20000000);
    pXClass->pFrameBuffer[1] = (u8 *) (((u32) pXClass->pFrameBuffer[1] & 0xFFFFFFF) | 0x20000000);
    FlushCache(0);

    pXClass->pNextSpace = pXClass->pFrameBuffer[0];
    pXClass->pSpaceLimit = &pXClass->pNextSpace[pXClass->bufferSize];
    pXClass->memCurrBuffer = 0;

    return 1;
}

/*
================
XMemTerm
================
*/
void XMemTerm(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->bufferSize = 0;
    MemDEBUGBlockFree((memHandle *) &pXClass->pFrameBuffer[0], __FILE__, 138);
    MemDEBUGBlockFree((memHandle *) &pXClass->pFrameBuffer[1], "X:/Dev/Libraries/X/src/xmem_ps2.c", 139);
    pXClass->pNextSpace = NULL;
    pXClass->pSpaceLimit = NULL;
    pXClass->memCurrBuffer = -1;
}

/*
================
XMemSwapBuffers
================
*/
void XMemSwapBuffers(void)
{
    u8 *pBuff;
    sXClass *pXClass = &gXClass;

    if (pXClass->pNextSpace - pXClass->pFrameBuffer[pXClass->memCurrBuffer] > xMemWatermark) {
        xMemWatermark = pXClass->pNextSpace - pXClass->pFrameBuffer[pXClass->memCurrBuffer];

        printf("xMemWatermark = %u\n", xMemWatermark);
    }

    pXClass->memCurrBuffer ^= 1;

    pBuff = pXClass->pFrameBuffer[pXClass->memCurrBuffer];
    pXClass->pNextSpace = pBuff;
    pXClass->pSpaceLimit = &pBuff[pXClass->bufferSize];
}

/*
================
XMemAlloc
================
*/
void *XMemAlloc(s32 size)
{
    sXClass *pXClass = &gXClass;
    void *pData;

    if (&pXClass->pNextSpace[size] > pXClass->pSpaceLimit) {
        printf("Out of X Render Memory:-\n  sync path error could occur\n  object will disapear\n");
        return NULL;
    }

    size += 15;
    size &= ~0xF;

    pData = pXClass->pNextSpace;
    pXClass->pNextSpace = (u8 *) ((int) pData + size);

    return pData;
}
