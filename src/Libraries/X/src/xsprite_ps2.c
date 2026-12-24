// xsprite_ps2.c -- draws a rectangle in screen coordinates, with or without a texture (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"
#include "xlibvu0_ps2.inl"

/*
================
XSprite
================
*/
void XSprite(sXSprite *pSprite)
{
    sXClass *pXClass = &gXClass;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR vec2;
    u32 *pDma;
    u32 *pDmaStart;
    s32 texture;
    s32 alpha;
    s32 loop;

    texture = 0;
    alpha = 0;

    if (pXClass->textureSet) {
        texture = 1;
    }
    if (pXClass->renderState[X_BLEND]) {
        alpha = 1;
    }

    pDma = XRenderStateData();
    if (pDma) {
        XDMAAddCall(X_VIF1, pDma);
    }

    pDma = pDmaStart = XMemAlloc(160);
    if (!pDma) {
        return;
    }

    *(long *) pDma = (SCE_GS_SET_PRIM(5, 0, texture, 0, alpha, 0, 1, 0, 0) << 47) | 0x9000400000008001L;
    pDma += 2;
    *pDma++ = 892679473;

    *pDma++ = 5;

    if (pXClass->textureSet) {
        *pDma++ = (pSprite->r + 1) >> 1;
        *pDma++ = (pSprite->g + 1) >> 1;
        *pDma++ = (pSprite->b + 1) >> 1;
        *pDma++ = (pSprite->a + 1) >> 1;
    } else {
        *pDma++ = pSprite->r;
        *pDma++ = pSprite->g;
        *pDma++ = pSprite->b;
        *pDma++ = (pSprite->a >> 1) & 0xFFFF;
    }

    for (loop = 0; loop < 4; loop++) {
        *pDma++ = (int) (pSprite->texture[loop].x * 16.0f);
        *pDma++ = (int) (pSprite->texture[loop].y * 16.0f);
        *pDma++ = 0;
        *pDma++ = 0;

        vec[0] = 0.0f;
        vec[1] = 0.0f;
        vec[2] = pSprite->pos[loop].z;
        vec[3] = 1.0f;
        XVu0ApplyMatrix(vec, pXClass->projViewScreen, vec);
        vec[2] /= vec[3];
        XVu0FTOI4Vector(vec2, vec);
        *pDma++ = (int) ((pSprite->pos[loop].x + pXClass->offsetX - (pXClass->currVideoWidth >> 1)) * 16.0f);
        if (pXClass->interlace) {
            *pDma++ =
                    (int) ((pSprite->pos[loop].y * 0.5f + pXClass->offsetY - (pXClass->currVideoHeight >> 1)) * 16.0f);
        } else {
            *pDma++ = (int) ((pSprite->pos[loop].y + pXClass->offsetY - (pXClass->currVideoHeight >> 1)) * 16.0f);
        }
        *pDma++ = vec2[2];
        *pDma++ = 0;
    }

    XDMAAddRefDirect(X_VIF1, pDmaStart, 10);
}

/*
================
XSprite2
================
*/
void XSprite2(sXSprite *pSprite, u32 *rgba)
{
    sXClass *pXClass = &gXClass;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR vec2;
    u32 *pDma;
    u32 *pDmaStart;
    s32 texture;
    s32 alpha;
    s32 loop;

    texture = 0;
    alpha = 0;

    if (pXClass->textureSet) {
        texture = 1;
    }
    if (pXClass->renderState[X_BLEND]) {
        alpha = 1;
    }

    pDma = XRenderStateData();
    if (pDma) {
        XDMAAddCall(X_VIF1, pDma);
    }

    pDma = pDmaStart = XMemAlloc(208);
    if (!pDma) {
        return;
    }

    *(long *) pDma = (SCE_GS_SET_PRIM(5, 1, texture, 0, alpha, 0, 1, 0, 0) << 47) | 0xC000400000008001L;
    pDma += 2;
    *pDma++ = 827528497;

    *pDma++ = 21269;

    for (loop = 0; loop < 4; loop++) {
        *pDma++ = (rgba[loop] & 0xFF) >> 1;
        *pDma++ = ((rgba[loop] >> 8) & 0xFF) >> 1;
        *pDma++ = ((rgba[loop] >> 16) & 0xFF) >> 1;
        *pDma++ = ((rgba[loop] >> 24) & 0xFF) >> 1;

        *pDma++ = (int) (pSprite->texture[loop].x * 16.0f);
        *pDma++ = (int) (pSprite->texture[loop].y * 16.0f);
        *pDma++ = 0;
        *pDma++ = 0;

        vec[0] = 0.0f;
        vec[1] = 0.0f;
        vec[2] = pSprite->pos[loop].z;
        vec[3] = 1.0f;
        XVu0ApplyMatrix(vec, pXClass->projViewScreen, vec);
        vec[2] /= vec[3];
        XVu0FTOI4Vector(vec2, vec);
        *pDma++ = (int) ((pSprite->pos[loop].x + pXClass->offsetX - (pXClass->currVideoWidth >> 1)) * 16.0f);
        if (pXClass->interlace) {
            *pDma++ =
                    (int) ((pSprite->pos[loop].y * 0.5f + pXClass->offsetY - (pXClass->currVideoHeight >> 1)) * 16.0f);
        } else {
            *pDma++ = (int) ((pSprite->pos[loop].y + pXClass->offsetY - (pXClass->currVideoHeight >> 1)) * 16.0f);
        }
        *pDma++ = vec2[2];
        *pDma++ = 0;
    }

    XDMAAddRefDirect(X_VIF1, pDmaStart, 13);
}
