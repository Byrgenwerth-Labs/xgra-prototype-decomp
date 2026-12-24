// xvideo_ps2.c -- the video mode, the frame buffers and clearing them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "x.h"
#include "xdma_ps2.inl"

/*
================
XVideoInit
================
*/
void XVideoInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->screenAdjustX = 0;
    pXClass->screenAdjustY = 0;

    pXClass->ntsc = 0;
    pXClass->interlace = 0;

    pXClass->frameNumber = 0;
}

/*
================
XVideoMode
================
*/
void XVideoMode(eXVideoMode mode, eXFormat colour, eXFormat depth, s32 width, s32 height)
{
    sXClass *pXClass = &gXClass;
    s16 interlace;
    s16 vidmode;
    s16 colourFormat;
    u32 colourBufferSize;
    s16 depthFormat;
    u32 depthBufferSize;
    u32 frontBufferPos;
    u32 drawBufferPos;
    u32 zBufferPos;
    u32 texBufferPos;
    s32 realHeight;

    interlace = 1;
    if (mode == X_PAL_NON_INTERLACED || mode == X_NTSC_NON_INTERLACED) {
        interlace = 0;
    }
    vidmode = 3;
    if (mode == X_NTSC_NON_INTERLACED || mode == X_NTSC_INTERLACED) {
        vidmode = 2;

        UASSERT(136, height == 512);
        height = 448;
    }

    sceGsResetPath();

    XGifClearVram();
    sceGsSyncV(0);

    sceGsSyncV(0);
    if (interlace == 1) {
        sceGsResetGraph(0, 1, vidmode, 1);
    } else {
        sceGsResetGraph(0, 1, vidmode, 0);
    }

    if (interlace == 1) {
        height >>= 1;
    }

    switch (colour) {
    case X_32BIT:
        colourFormat = 0;
        colourBufferSize = 4;
        break;
    case X_16BIT:
        colourFormat = 10;
        colourBufferSize = 2;
        break;
    default:
        UASSERT(168, 0);
        colourFormat = 0;
        colourBufferSize = 0;
    }
    switch (depth) {
    case X_32BIT:
        depthFormat = 48;
        depthBufferSize = 4;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFFFFFF;
        break;
    case X_24BIT:
        depthFormat = 49;
        depthBufferSize = 4;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFFFF;
        break;
    case X_16BIT:
        if (colour == X_16BIT) {
            depthFormat = 58;
        } else {
            depthFormat = 50;
        }
        depthBufferSize = 2;
        pXClass->minZValue = 0;
        pXClass->maxZValue = 0xFFFF;
        break;
    default:
        UASSERT(196, 0);
        depthFormat = 0;
        depthBufferSize = 0;
    }

    realHeight = (height + 63) / 64 * 64;
    frontBufferPos = 0;
    drawBufferPos = frontBufferPos + realHeight * width / 4096;
    zBufferPos = drawBufferPos + ((realHeight * width * colourBufferSize) >> 13);
    texBufferPos = zBufferPos + ((realHeight * width * depthBufferSize) >> 13);

    if (vidmode == 2) {
        sceGsSetDefDispEnv(&pXClass->dispEnv, 2, (short) width, (short) height, 0, 0);
        pXClass->dispEnv.display.DX = pXClass->screenAdjustX * 3 + 620;
        pXClass->dispEnv.display.DY = pXClass->screenAdjustY + 46;
    } else {
        sceGsSetDefDispEnv(&pXClass->dispEnv, 2, (short) width, (short) height, 0, 0);
        pXClass->dispEnv.display.DX = pXClass->screenAdjustX * 3 + 656;
        pXClass->dispEnv.display.DY = pXClass->screenAdjustY + 56;
    }
    pXClass->dispEnv.dispfb.FBP = frontBufferPos;

    memset(&pXClass->drawEnvTag, 0, sizeof(pXClass->drawEnvTag));
    pXClass->drawEnvTag.NLOOP = 14;
    pXClass->drawEnvTag.EOP = 1;
    pXClass->drawEnvTag.NREG = 1;
    pXClass->drawEnvTag.REGS0 = 14;
    sceGsSetDefDrawEnv(&pXClass->drawEnv, colourFormat, (short) width, (short) height, 0, depthFormat);
    pXClass->drawEnv.frame1.FBP = drawBufferPos;
    pXClass->drawEnv.zbuf1.ZBP = zBufferPos;
    pXClass->drawEnv.zbuf1.ZMSK = 0;
    sceGsSetDefClear(&pXClass->drawClear, 0, 0, 0, (short) width, (short) height, 0, 0, 0, 0, 0);

    memset(&pXClass->drawScreenEnvTag, 0, sizeof(pXClass->drawScreenEnvTag));
    pXClass->drawScreenEnvTag.NLOOP = 16;
    pXClass->drawScreenEnvTag.EOP = 1;
    pXClass->drawScreenEnvTag.NREG = 1;
    pXClass->drawScreenEnvTag.REGS0 = 14;
    sceGsSetDefDrawEnv(&pXClass->drawScreenEnv, 2, (short) width, (short) height, 0, depthFormat);
    pXClass->drawScreenEnv.zbuf1.ZMSK = 1;
    pXClass->drawScreenEnv.frame1.FBP = frontBufferPos;
    pXClass->drawScreenEnv.zbuf1.ZBP = frontBufferPos;
    pXClass->drawScreenEnv.xyoffset1.OFX = 0;
    pXClass->drawScreenEnv.xyoffset1.OFY = 0;

    memset(&pXClass->drawScreenCopy, 0, sizeof(pXClass->drawScreenCopy));
    pXClass->drawScreenCopy.tex0.TBP0 = (unsigned int) (drawBufferPos * 32);
    pXClass->drawScreenCopy.tex0.TBW = width / 64;
    pXClass->drawScreenCopy.tex0.PSM = colourFormat;
    pXClass->drawScreenCopy.tex0.TW = 10;
    pXClass->drawScreenCopy.tex0.TH = 8;
    pXClass->drawScreenCopy.tex0Reg = 6;

    pXClass->drawScreenCopy.tex1.LCM = 0;
    pXClass->drawScreenCopy.tex1.MXL = 0;
    pXClass->drawScreenCopy.tex1.MMAG = 0;
    pXClass->drawScreenCopy.tex1.MMIN = 0;
    pXClass->drawScreenCopy.tex1.MTBA = 0;
    pXClass->drawScreenCopy.tex1.L = 0;
    pXClass->drawScreenCopy.tex1.K = 0;
    pXClass->drawScreenCopy.tex1Reg = 20;

    pXClass->drawScreenCopy.prim.PRIM = 6;
    pXClass->drawScreenCopy.prim.TME = 1;
    pXClass->drawScreenCopy.prim.FST = 1;
    pXClass->drawScreenCopy.primReg = 0;

    pXClass->drawScreenCopy.rgbaq.R = 128;
    pXClass->drawScreenCopy.rgbaq.G = 128;
    pXClass->drawScreenCopy.rgbaq.B = 128;
    pXClass->drawScreenCopy.rgbaq.A = 0;
    pXClass->drawScreenCopy.rgbaqReg = 1;

    pXClass->drawScreenCopy.uv1.U = 0;
    pXClass->drawScreenCopy.uv1.V = 0;
    pXClass->drawScreenCopy.uv1Reg = 3;

    pXClass->drawScreenCopy.xyz1.X = 0;
    pXClass->drawScreenCopy.xyz1.Y = 0;
    pXClass->drawScreenCopy.xyz1Reg = 5;

    pXClass->drawScreenCopy.uv2.U = width * 16;
    pXClass->drawScreenCopy.uv2.V = height * 16;
    pXClass->drawScreenCopy.uv2Reg = 3;

    pXClass->drawScreenCopy.xyz2.X = width * 16;
    pXClass->drawScreenCopy.xyz2.Y = height * 16;
    pXClass->drawScreenCopy.xyz2Reg = 5;

    pXClass->videoWidth = width;
    pXClass->videoHeight = height;
    pXClass->currVideoWidth = pXClass->videoWidth;
    pXClass->currVideoHeight = pXClass->videoHeight;
    pXClass->videoMode = mode;
    pXClass->frameBufferFormat = colour;
    pXClass->depthBufferFormat = depth;

    pXClass->field = 0;
    pXClass->clearR = 0;
    pXClass->clearG = 0;
    pXClass->clearB = 0;
    pXClass->clearA = 0;
    pXClass->clearDepth = 0;

    pXClass->textureStart = texBufferPos * 32;
    pXClass->textureStartVRAM = pXClass->textureStart;
    pXClass->textureNext = pXClass->textureStart;

    pXClass->depthPointer = zBufferPos;
    pXClass->currDepthPointer = pXClass->depthPointer;

    pXClass->ntsc = vidmode == 2;
    pXClass->interlace = interlace == 1;
    pXClass->ps2FrameFormat = colourFormat;
    pXClass->ps2DepthFormat = depthFormat;

    sceGsSyncV(0);

    FlushCache(0);
    sceGsPutDispEnv(&pXClass->dispEnv);
    sceGsPutDrawEnv(&pXClass->drawEnvTag);

    pXClass->currFrameReg = *(u64 *) &pXClass->drawEnv.frame1;
    pXClass->frameReg = pXClass->currFrameReg;

    sceGsSyncV(0);

    sceGsSyncPath(0, 0);
}

/*
================
XVideoSwapBuffers
================
*/
void XVideoSwapBuffers(void)
{
    sXClass *pXClass = &gXClass;
    s32 field;

    XTimeBarEnd(1);
    sceGsSyncPath(0, 0);

    UASSERT(358, (*GIF_STAT & 0x1) == 0);
    UASSERT(359, (*GIF_STAT & 0x2) == 0);

    XTimeBarEnd(0);

    field = sceGsSyncV(0);
    XTimeBarStart(0);
    XTimeBarStart(1);

    pXClass->field = field;

    if (pXClass->interlace) {
        sceGsSetHalfOffset(&pXClass->drawEnv, 2048, 2048, (short) field);
    }

    sceGsPutDispEnv(&pXClass->dispEnv);
    sceGsPutDrawEnv(&pXClass->drawScreenEnvTag);

    sceGsSyncPath(0, 0);
    sceGsPutDrawEnv(&pXClass->drawEnvTag);
    sceGsSyncPath(0, 0);

    pXClass->currFrameReg = pXClass->frameReg;

    pXClass->frameNumber++;

    pXClass->vertsDrawn = 0;
    pXClass->shapesDrawn = 0;
    pXClass->polysDrawn = 0;
    pXClass->clippedVertsDrawn = 0;
    pXClass->clippedShapesDrawn = 0;
    pXClass->clippedPolysDrawn = 0;
    pXClass->texUploads = 0;

    pXClass->dirtyRenderStates |= 0xC;
}

/*
================
XClearColor
================
*/
void XClearColor(u8 r, u8 g, u8 b, u8 a)
{
    sXClass *pXClass = &gXClass;

    pXClass->clearR = r >> 1;
    pXClass->clearG = g >> 1;
    pXClass->clearB = b >> 1;
    pXClass->clearA = a >> 1;
}

/*
================
XClearDepth
================
*/
void XClearDepth(f32 depth)
{
    sXClass *pXClass = &gXClass;

    pXClass->clearDepth = (unsigned int) depth;
}

/*
================
XClear
================
*/
void XClear(u32 mask)
{
    sXClass *pXClass = &gXClass;
    u32 *pDma;
    u32 *pPtr;

    pDma = XRenderStateData();
    if (pDma) {
        XDMAAddCall(X_VIF1, pDma);
    }

    pPtr = pDma = XMemAlloc(112);
    if (!pPtr) {
        return;
    }

    *pPtr++ = 0x60000006;
    *pPtr++ = 0;

    *pPtr++ = 0x11000000;
    *pPtr++ = 0x50000006;

    *pPtr++ = 0x8001;
    *pPtr++ = 0x50034000;
    *pPtr++ = 351982;
    *pPtr++ = 0;

    *pPtr++ = 0x30003;
    *pPtr++ = 0;
    *pPtr++ = 71;
    *pPtr++ = 0;

    *pPtr++ = pXClass->currDepthPointer;
    *pPtr++ = 0;
    *pPtr++ = 78;
    *pPtr++ = 0;

    *pPtr++ = pXClass->clearR | (pXClass->clearG << 8) | (pXClass->clearB << 16) | (pXClass->clearA << 24);
    *pPtr++ = 0x3F800000;
    *pPtr++ = 1;
    *pPtr++ = 0;

    *pPtr++ = (1984 - (pXClass->videoWidth >> 1)) << 4;
    *pPtr++ = (1984 - (pXClass->videoHeight >> 1)) << 4;
    *pPtr++ = pXClass->clearDepth;
    *pPtr++ = 0;

    *pPtr++ = ((pXClass->videoWidth >> 1) + 2112) << 4;
    *pPtr++ = ((pXClass->videoHeight >> 1) + 2112) << 4;
    *pPtr++ = pXClass->clearDepth;
    *pPtr++ = 0;

    XDMAAddCall(X_VIF1, pDma);

    pXClass->dirtyRenderStates |= 0x12;
}

/*
================
XVideoAdjust
================
*/
void XVideoAdjust(s32 dx, s32 dy)
{
    sXClass *pXClass = &gXClass;

    pXClass->screenAdjustX = dx;
    pXClass->screenAdjustY = dy;

    if (pXClass->ntsc) {
        pXClass->dispEnv.display.DX = dx * 3 + 620;
        pXClass->dispEnv.display.DY = dy + 46;
    } else {
        pXClass->dispEnv.display.DX = dx * 3 + 656;
        pXClass->dispEnv.display.DY = dy + 56;
    }
}

/*
================
XGifClearVram
================
*/
void XGifClearVram(void)
{
    sceGifPacket gif_pkt;
    sceDmaChan *dmaGIF;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u32 pixel_mode;

    dmaGIF = NULL;

    r = g = b = a = 0;

    pixel_mode = 0;

    dmaGIF = sceDmaGetChan(2);

    sceGifPkInit(&gif_pkt, (u_long128 *) 0x70000000);
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, 0x100000000000800AL);
    sceGifPkAddGsData(&gif_pkt, 14);

    sceGifPkAddGsData(&gif_pkt, 1);
    sceGifPkAddGsData(&gif_pkt, 26);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, 69);

    sceGifPkAddGsData(&gif_pkt, 0x100000);
    sceGifPkAddGsData(&gif_pkt, 76);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, 24);

    sceGifPkAddGsData(&gif_pkt, 0x3FF000003FF0000L);
    sceGifPkAddGsData(&gif_pkt, 64);

    sceGifPkAddGsData(&gif_pkt, 0x30000);
    sceGifPkAddGsData(&gif_pkt, 71);

    sceGifPkAddGsData(&gif_pkt, 6);
    sceGifPkAddGsData(&gif_pkt, 0);

    sceGifPkAddGsData(&gif_pkt, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt, 1);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, 4);

    sceGifPkAddGsData(&gif_pkt, 1072709616);
    sceGifPkAddGsData(&gif_pkt, 4);

    sceGifPkTerminate(&gif_pkt);

    sceGsSyncPath(0, 0);

    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt.pBase | ~0x7FFFFFFF), sceGifPkSize(&gif_pkt));
    sceGsSyncPath(0, 0);
}

/*
================
XGetZBufferVal
================
*/
f32 XGetZBufferVal(s32 ScreenX, s32 ScreenY)
{
    return 1.0f;
}
