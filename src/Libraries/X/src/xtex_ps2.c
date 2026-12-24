// xtex_ps2.c -- textures: their place in video memory, their upload, and render targets (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

s32 globalL = 1;

s32 globalK = -128;

static const u64 gXTexFlush[4] = { 0x1000000000008001L, 14, 0, 63 };

static const u32 gXTexMaskPath3Sync[168] = {
    0x13000000, 0x6000000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x6008000
};

/*
================
XTexInit
================
*/
s32 XTexInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->textureEnd = 0x4000;
    pXClass->uploadCount = 1;

    pXClass->texUsePath3 = 0;
    pXClass->maxPasses = 4;

    return 1;
}

/*
================
XTexTerm
================
*/
void XTexTerm(void)
{
}

/*
================
XTexSwapBuffers
================
*/
void XTexSwapBuffers(void)
{
}

/*
================
XTexFlush
================
*/
void XTexFlush(void)
{
    XDMAAddRefDirect(X_VIF1, gXTexFlush, 2);
}

int texUploadMask = 1;

int texAllowWraparound = 0;

int texWrapAllowance = 1024;

int reportAllTextures = 0;

int texPreventWrapError = 1;

/*
================
XTexEnsureResident
================
*/
s32 XTexEnsureResident(sXTexture *pTex)
{
    sXClass *pXClass = &gXClass;
    u32 bitmap;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u32 clut;    // unused as well
    s32 uploaded;
    u128 *pData;
    u128 *pDmaStart;
    s32 i;

    uploaded = 0;

    if (pTex == (sXTexture *) -1 || pTex == (sXTexture *) 0xFFFFFFFE) {
        if (reportAllTextures) {
            printf("Screen texture\n");
        }
        return 0;
    }

    if (pTex->upload == pXClass->uploadCount) {
        if ((pTex->tex0_1 & 0x3FFF) + (unsigned int) (pXClass->textureEnd
                - pXClass->textureStart) < (unsigned int) (pXClass->textureNext + texWrapAllowance)) {
            if (reportAllTextures) {
                printf("   (texture was at block %4x in count %4x)\n", pTex->tex0_1 & 0x3FFF, pTex->upload);
            }
            if (texPreventWrapError) {
                pTex->upload--;
            }
        }
    }

    if (pTex->format) {
        if (reportAllTextures) {
            printf("special ");
        }
    }

    if (pTex->upload != pXClass->uploadCount && pTex->format == 0) {
        if (texAllowWraparound && pTex->upload == pXClass->uploadCount - 1) {
            if ((pTex->tex0_1 & 0x3FFF) > (unsigned int) (pXClass->textureNext + texWrapAllowance)) {
                if (reportAllTextures) {
                    printf("texture at %08x reused from block %4x (count %4x)\n", pTex, pTex->tex0_1 & 0x3FFF,
                            pTex->upload);
                }
                return 0;
            }
        }

        if (pXClass->textureNext + pTex->blocks > pXClass->textureEnd) {
            pXClass->uploadCount++;
            pXClass->textureNext = pXClass->textureStart;
        }

        for (i = 0; i < pTex->numSwizzles; i++) {
            if (pTex->swizzles[i].blockOffset & 0xFFFFC000) {
                printf("panic\n");
            }
            *pTex->swizzles[i].pSwizzleFixup = (*pTex->swizzles[i].pSwizzleFixup & ~0xFFFF)
                    | (pTex->swizzles[i].blockOffset + pXClass->textureNext);
        }

        pTex->tex0_1 = (pTex->tex0_1 & ~0x3FFF) | pXClass->textureNext;

        if (pTex->ps2Format) {
            pTex->tex0_1 = (pTex->tex0_1 & 0xFFF8001FFFFFFFFFL)
                    | (((u64) pXClass->textureNext + pTex->swizzles[0].blockOffset) << 37);
        }

        pTex->upload = pXClass->uploadCount;

        if (texUploadMask) {
            int temp = pXClass->textureNext + pTex->blocks;

            temp += 31;
            temp &= ~0x1F;
            pXClass->textureNext = temp;
            if (temp > pXClass->textureEnd) {
                pXClass->textureNext = pXClass->textureStart;
            }
        } else {
            pXClass->textureNext += pTex->blocks;
        }

        for (i = 0; i < pTex->numSwizzles; i++) {
            pDmaStart = (u128 *) ((int) pTex->swizzles[i].pSwizzleFixup & 0xFFFFFFF0);
            pDmaStart--;

            pData = XMemAlloc(80);
            if (!pData) {
                return 0;
            }
            memcpy(pData, pDmaStart, 80);

            if (pXClass->texUsePath3) {
                XDMAAddRef(X_GIF, pData, 5);

                XDMAAddRef(X_GIF, pDmaStart + 5, pTex->swizzles[i].qwc - 5);

                XDMAAddRef(X_VIF1, gXTexMaskPath3Sync, 42);
            } else {
                XDMAAddRefDirect(X_VIF1, pData, 5);

                XDMAAddRefDirect(X_VIF1, pDmaStart + 5, pTex->swizzles[i].qwc - 5);
            }

            pXClass->texUploads++;
        }

        if (reportAllTextures) {
            printf("texture at %08x uploaded to block %4x (count %4x) (blocks %d)\n", pTex, pTex->tex0_1 & 0x3FFF,
                    pTex->upload, pTex->blocks);
        }
        return 1;
    }

    if (reportAllTextures) {
        printf("texture at %08x reused from block %4x (count %4x)\n", pTex, pTex->tex0_1 & 0x3FFF, pTex->upload);
    }

    return 0;
}

/*
================
XTexReserveVRAM
================
*/
u32 XTexReserveVRAM(u32 size)
{
    sXClass *pXClass = &gXClass;
    u32 vramReserved;

    UASSERT(393, pXClass->textureStart + (size >> 8) - pXClass->textureEnd > 1000);

    vramReserved = pXClass->textureStart << 8;
    pXClass->textureStart += size >> 8;

    pXClass->uploadCount += 2;
    pXClass->textureNext = pXClass->textureStart;

    return vramReserved;
}

/*
================
XTexResetVRAM
================
*/
void XTexResetVRAM(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->textureStart = pXClass->textureStartVRAM;
    pXClass->textureNext = pXClass->textureStart;

    pXClass->uploadCount += 2;
}

/*
================
XTexResetTextures
================
*/
void XTexResetTextures(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->textureNext = pXClass->textureStart;

    pXClass->uploadCount += 2;
}

/*
================
XTextureGetWidth
================
*/
u32 XTextureGetWidth(sXTexture *pTexture)
{
    UASSERT(437, pTexture!=NULL);

    return pTexture->width;
}

/*
================
XTextureGetHeight
================
*/
u32 XTextureGetHeight(sXTexture *pTexture)
{
    UASSERT(450, pTexture!=NULL);

    return pTexture->height;
}

/*
================
XSetRenderTarget
================
*/
void XSetRenderTarget(sXTexture *pColourBuffer, sXTexture *pDepthBuffer, eXCubeMapFace face)
{
    sXClass *pXClass = &gXClass;
    sceGifTag *pGifTag;
    sceGsDrawEnv1 *pDrawEnv;
    u8 *pData;

    pData = XMemAlloc(144);
    if (!pData) {
        return;
    }
    pGifTag = (sceGifTag *) pData;
    pDrawEnv = (sceGsDrawEnv1 *) (pData + 16);

    memset(pGifTag, 0, sizeof(*pGifTag));
    pGifTag->NLOOP = 8;
    pGifTag->EOP = 1;
    pGifTag->NREG = 1;
    pGifTag->REGS0 = 14;

    if (!pColourBuffer) {
        pXClass->currFrameReg = pXClass->frameReg;
        pXClass->currDepthPointer = pXClass->depthPointer;
        memcpy(pDrawEnv, &pXClass->drawEnv, sizeof(*pDrawEnv));
        pXClass->currVideoWidth = pXClass->videoWidth;
        pXClass->currVideoHeight = pXClass->videoHeight;
    } else {
        UASSERT(490, pColourBuffer->format == X_TEXTURE_HARDWARE_TARGET);
        if (pDepthBuffer) {
            UASSERT(493, pDepthBuffer->format == X_TEXTURE_BACK_BUFFER);
            sceGsSetDefDrawEnv(pDrawEnv, (short) pColourBuffer->ps2Format, (short) pColourBuffer->width,
                    (short) pColourBuffer->height, 0, (short) pDepthBuffer->ps2Format);
            pDrawEnv->zbuf1.ZBP = pDepthBuffer->upload;
            pXClass->currDepthPointer = pDepthBuffer->upload;
        } else {
            sceGsSetDefDrawEnv(pDrawEnv, (short) pColourBuffer->ps2Format, (short) pColourBuffer->width,
                    (short) pColourBuffer->height, 0, (short) pXClass->ps2DepthFormat);
            pDrawEnv->zbuf1.ZBP = pXClass->depthPointer;
            pXClass->currDepthPointer = pXClass->depthPointer;
        }
        pDrawEnv->frame1.FBP = pColourBuffer->upload;
        pDrawEnv->zbuf1.ZMSK = 0;
        pXClass->currFrameReg = *(u64 *) &pDrawEnv->frame1;
        pXClass->dirtyRenderStates = 0xFFFFFFFF;
        pXClass->currVideoWidth = pColourBuffer->width;
        pXClass->currVideoHeight = pColourBuffer->height;
    }

    XReCalcProjMatrices();

    XDMAAddRefDirect(X_VIF1, pData, 9);

    pXClass->dirtyRenderStates |= 4;
}

/*
================
XCreateTexture
================
*/
void XCreateTexture(sXTexture **ppTexture, u32 width, u32 height, eXTextureUsage usage)
{
    sXClass *pXClass = &gXClass;
    sXTexture *pTex;
    u32 vramNeeded;
    u32 vramLocation;
    u32 ps2Format;
    s32 bpp;

    UASSERT(534, *ppTexture == NULL);
    MemDEBUGBlockAllocLo((memHandle *) ppTexture, 144, "X:/Dev/Libraries/X/src/xtex_ps2.c", 535);
    pTex = *ppTexture;
    UASSERT(537, pTex);

    UASSERT(540, usage == X_TEXTURE_HARDWARE_TARGET || usage == X_TEXTURE_BACK_BUFFER);

    if (usage == X_TEXTURE_HARDWARE_TARGET) {
        ps2Format = 0;
        bpp = 4;
    } else {
        ps2Format = 1;
        bpp = 4;
    }

    UASSERT(555, width == 16 || width == 32 || width == 64 || width == 128 || width == 256 || width == 512);
    UASSERT(556, height == 16 || height == 32 || height == 64 || height == 128 || height == 256 || height == 512);

    vramLocation = pXClass->textureStart;

    vramNeeded = width * height;

    vramNeeded *= bpp;

    vramNeeded /= 256;

    pXClass->textureStart += vramNeeded;
    pXClass->uploadCount += 2;
    pXClass->textureNext = pXClass->textureStart;

    pTex->width = width;
    pTex->height = height;
    pTex->format = usage;
    pTex->blocks = vramNeeded;
    pTex->ps2Format = ps2Format;
    pTex->upload = vramLocation / 32;
    pTex->numSwizzles = 0;
    pTex->flags = 0;

    if (bpp == 2) {
        pTex->tex0_1 = SCE_GS_SET_TEX0(vramLocation, MAX(1, width >> 6), ps2Format, XTexBitCount(width), XTexBitCount(height),
                0, 0, 0, 0, 0, 0, 0);
    } else {
        pTex->tex0_1 = SCE_GS_SET_TEX0(vramLocation, MAX(1, width >> 6), ps2Format, XTexBitCount(width), XTexBitCount(height),
                1, 0, 0, 0, 0, 0, 0);
    }
}

/*
================
XDeleteTexture
================
*/
void XDeleteTexture(sXTexture **ppTexture)
{
    UASSERT(624, *ppTexture != NULL);
    MemDEBUGBlockFree((memHandle *) ppTexture, __FILE__, 625);
    *ppTexture = NULL;

    XTexResetVRAM();
}

/*
================
XTexClamp
================
*/
void XTexClamp(eXClamp clamp)
{
    sXClass *pXClass = &gXClass;

    pXClass->clampMode = clamp;
    pXClass->dirtyRenderStates |= 1;
}

/*
================
XTexFilter
================
*/
void XTexFilter(eXFilter magFilter, eXFilter minFilter)
{
    sXClass *pXClass = &gXClass;

    pXClass->maxFilter = magFilter;
    pXClass->minFilter = minFilter;
    pXClass->dirtyRenderStates |= 8;
}
