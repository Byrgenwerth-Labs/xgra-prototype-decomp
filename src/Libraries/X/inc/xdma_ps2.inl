// xdma_ps2.inl -- builds and sends the lists of DMA tags for the graphics hardware

#ifndef XDMA_PS2_INL
#define XDMA_PS2_INL

static inline void XDMAAddRefUnpack(eXDmaChannel channel, void *pData, u32 qwc, u32 vuaddr, u32 format, u32 recvQwc);    // not matched yet: notes/open

/*
================
XDMAVIF1DisablePath3
================
*/
static inline void XDMAVIF1DisablePath3(void)
{
    *D_STAT = 2;

    *D1_QWC = 0;

    *D1_TADR = (u32) gXDMADisablePath3 & 0xFFFFFFF;

    *D1_CHCR = 0x145;
    SYNC();
}

/*
================
XDMASendData
================
*/
static inline void XDMASendData(eXDmaChannel channel)
{
    sXClass *pXClass = &gXClass;

    FlushCache(0);
    SYNC();

    switch (channel) {
    case X_VIF0:
        *D0_QWC = 0;
        *D0_TADR = (u32) pXClass->dmaControl[channel].pDMASendTag & 0xFFFFFFF;
        *D_STAT = 1;
        FlushCache(0);
        *D0_CHCR = 0x145;
        break;
    case X_VIF1:
        *D_STAT = 2;

        *D1_QWC = 0;

        *D1_TADR = (u32) pXClass->dmaControl[channel].pDMASendTag & 0xFFFFFFF;

        *D1_CHCR = 0x145;
        SYNC();
        break;
    case X_GIF:
        if (pXClass->texUsePath3) {
            UASSERT(161, (*GIF_STAT & 0x2) == 2);
        }

        *D_STAT = 4;

        *D2_QWC = 0;

        *D2_TADR = (u32) pXClass->dmaControl[channel].pDMASendTag & 0xFFFFFFF;

        *D2_CHCR = 0x105;
        SYNC();
        break;
    }
}

/*
================
XDMAAddCall
================
*/
static inline void XDMAAddCall(eXDmaChannel channel, void *pPacket)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(188, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x50;                    // call
    pTag->mark = 0;
    pTag->pNext = (void *) ((u32) pPacket & 0xFFFFFFF);
    pTag->qwc = 0;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0;

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMAAddRef
================
*/
static inline void XDMAAddRef(eXDmaChannel channel, void *pPacket, u32 qwc)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(208, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x30;                    // ref
    pTag->mark = 0;
    pTag->pNext = (void *) ((u32) pPacket & 0xFFFFFFF);
    pTag->qwc = qwc;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0;

    UASSERT(217, qwc < 32768);

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMAAddRefDirect
================
*/
static inline void XDMAAddRefDirect(eXDmaChannel channel, void *pData, u32 qwc)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(250, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x30;                    // ref
    pTag->mark = 0;
    pTag->pNext = (void *) ((u32) pData & 0xFFFFFFF);
    pTag->qwc = qwc;
    pTag->vif[0] = 0;
    pTag->vif[1] = qwc | 0x50000000;

    UASSERT(259, qwc < 32768);

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMAAddFlush
================
*/
static inline void XDMAAddFlush(eXDmaChannel channel)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(272, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x10;                    // cnt
    pTag->mark = 0;
    pTag->pNext = NULL;
    pTag->qwc = 0;
    pTag->vif[0] = 0;
    pTag->vif[1] = 0x11000000;

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMAAddMSCAL
================
*/
static inline void XDMAAddMSCAL(eXDmaChannel channel, void *pProg)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(292, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x10;                    // cnt
    pTag->mark = 0;
    pTag->pNext = NULL;
    pTag->qwc = 0;
    pTag->vif[0] = ((unsigned int) pProg >> 3) | 0x14000000;
    pTag->vif[1] = 0x11000000;

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMAAddMSCNT
================
*/
static inline void XDMAAddMSCNT(eXDmaChannel channel)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(312, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x10;                    // cnt
    pTag->mark = 0;
    pTag->pNext = NULL;
    pTag->qwc = 0;
    pTag->vif[0] = 0x17000000;
    pTag->vif[1] = 0x11000000;

    pXClass->dmaControl[channel].pDMACurrTag++;
}

/*
================
XDMALoadProg
================
*/
static inline void XDMALoadProg(eXDmaChannel channel, u32 *pProg)
{
    sXClass *pXClass = &gXClass;

    if ((u32) pProg != pXClass->currProg) {
        XDMAAddCall(channel, pProg);
        pXClass->currProg = (u32) pProg;
    }
}

/*
================
XDMAIsLoaded
================
*/
static inline s32 XDMAIsLoaded(eXDmaChannel channel, u32 *pProg)
{
    sXClass *pXClass = &gXClass;

    if ((u32) pProg == pXClass->currProg) {
        return 1;
    }
    return 0;
}

/*
================
XTexBitCount
================
*/
static inline s32 XTexBitCount(s32 wd)
{
    int leadingZeroCount = 0;

    wd--;

    __asm__ __volatile__("plzcw %0, %1" : "=r"(leadingZeroCount) : "r"(wd));

    leadingZeroCount = 31 - leadingZeroCount;

    return leadingZeroCount;
}

#endif
