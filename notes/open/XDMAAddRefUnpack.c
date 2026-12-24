// XDMAAddRefUnpack.c -- open: 5 of 109 instructions use another register. It belongs in Libraries/X/inc/xdma_ps2.inl, line 225
//
// Differs only in the last tag word, original line 237. The original works out (vuaddr | recvQwc << 16) and (format | 0x60000000) and joins the two:
//     sll a0,s4,16;  or v1,s2,a0;  lui a1,0x6000;  or a0,s3,a1;  or v1,v1,a0
// The compiler takes a constant out of a chain of `|` and joins it last or first, so all of these give another order:
//   - vuaddr | (recvQwc << 16) | (0x60000000 | format), with every other placing of the brackets and the constant
//   - the constant in front, or cast to u32
// `format + 0x60000000` keeps the order (2 instructions differ: addu for or). So something keeps the compiler from seeing that both are `|`.

#include "common.h"

static inline void XDMAAddRefUnpack(eXDmaChannel channel, void *pData, u32 qwc, u32 vuaddr, u32 format, u32 recvQwc)
{
    sXClass *pXClass = &gXClass;
    sXDMATag *pTag = pXClass->dmaControl[channel].pDMACurrTag;

    UASSERT(230, pTag < pXClass->dmaControl[channel].pDMAPrepTag + gXDmaChannelTags[channel]);

    pTag->id = 0x30;                    // ref
    pTag->mark = 0;
    pTag->pNext = (void *) ((u32) pData & 0xFFFFFFF);
    pTag->qwc = qwc;
    pTag->vif[0] = 0x1000404;
    pTag->vif[1] = (vuaddr | (recvQwc << 16)) | (format | 0x60000000);

    pXClass->dmaControl[channel].pDMACurrTag++;
}
