// xdma_ps2.c -- the two DMA lists of a frame, and their swap (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

s32 gXDmaChannelTags[3] = { 8192, 0x10000, 8192 };

s32 gXMaxChannelTags[3] = { 0 };

u32 gXDMADisablePath3[4] = { 0x70000000, 0, 0x6008000 };

u32 gXDMAEnablePath3[4] = { 0x6000000 };

u32 gXDMAFlushA[4] = { 0x13000000 };

/*
================
XDMAInit
================
*/
s32 XDMAInit(void)
{
    sXClass *pXClass = &gXClass;
    eXDmaChannel channel;

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        pXClass->dmaControl[channel].pDMATags[0] = NULL;
        pXClass->dmaControl[channel].pDMATags[1] = NULL;
        MemDEBUGBlockAllocLoAlign((memHandle *) &pXClass->dmaControl[channel], gXDmaChannelTags[channel] * 16, 64,
                __FILE__, 128);
        MemDEBUGBlockAllocLoAlign((memHandle *) &pXClass->dmaControl[channel].pDMATags[1],
                gXDmaChannelTags[channel] * 16, 64, __FILE__, 129);
        UASSERT(130, pXClass->dmaControl[channel].pDMATags[0] != NULL);
        UASSERT(131, pXClass->dmaControl[channel].pDMATags[1] != NULL);
        if (!pXClass->dmaControl[channel].pDMATags[1] || !pXClass->dmaControl[channel].pDMATags[1]) {
            UASSERT(135, 0);
            return 0;
        }
        memset(pXClass->dmaControl[channel].pDMATags[0], 0, gXDmaChannelTags[channel] * 16);
        memset(pXClass->dmaControl[channel].pDMATags[1], 0, gXDmaChannelTags[channel] * 16);

        pXClass->dmaControl[channel].pDMAPrepTag = pXClass->dmaControl[channel].pDMATags[0];
        pXClass->dmaControl[channel].pDMASendTag = pXClass->dmaControl[channel].pDMATags[1];
        pXClass->dmaControl[channel].pDMACurrTag = pXClass->dmaControl[channel].pDMAPrepTag;
    }

    pXClass->currProg = 0;

    *(volatile int *) 0x10003010 &= 0xFFFFFFFB;

    return 1;
}

/*
================
XDMATerm
================
*/
void XDMATerm(void)
{
    sXClass *pXClass = &gXClass;
    eXDmaChannel channel;

    sceGsSyncPath(0, 0);

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        MemDEBUGBlockFree((memHandle *) &pXClass->dmaControl[channel], __FILE__, 175);
        MemDEBUGBlockFree((memHandle *) &pXClass->dmaControl[channel].pDMATags[1], __FILE__,
                176);
    }
}

/*
================
XDMASwapBuffers
================
*/
void XDMASwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag;
    eXDmaChannel channel;
    s32 send;
    u32 tags;

    sceGsSyncPath(0, 0);

    if (pXClass->texUsePath3) {
        XDMAVIF1DisablePath3();
        sceGsSyncPath(0, 0);

        XDMAAddRef(X_VIF1, gXDMAEnablePath3, 1);
    }

    FlushCache(0);

    for (channel = X_GIF; channel < X_DMA_NUM_CHANNELS; channel++) {
        pTag = pXClass->dmaControl[channel].pDMACurrTag;

        UASSERT(213, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

        pTag->id = 112;
        pTag->mark = 0;
        pTag->pNext = NULL;
        pTag->qwc = 0;
        if (channel == X_GIF) {
            pTag->vif[0] = 0;
        } else {
            pTag->vif[0] = 0x11000000;
        }
        pTag->vif[1] = 0;

        send = pXClass->dmaControl[channel].pDMACurrTag != pXClass->dmaControl[channel].pDMAPrepTag;

        tags = pTag - pXClass->dmaControl[channel].pDMAPrepTag;
        if (tags > gXMaxChannelTags[channel]) {
            gXMaxChannelTags[channel] = tags;
        }

        pXClass->dmaControl[channel].pDMACurrTag = pXClass->dmaControl[channel].pDMASendTag;
        pXClass->dmaControl[channel].pDMASendTag = pXClass->dmaControl[channel].pDMAPrepTag;
        pXClass->dmaControl[channel].pDMAPrepTag = pXClass->dmaControl[channel].pDMACurrTag;

        if (send) {
            XDMASendData(channel);
        }
    }

    pXClass->numObjects = 0;
}
