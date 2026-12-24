// xrenderstate_ps2.c -- the render states: keeps them, and sends the GS registers of those that changed (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xdma_ps2.inl"

/*
================
XRenderStateInit
================
*/
void XRenderStateInit(void)
{
    sXClass *pXClass = &gXClass;

    pXClass->alphaCompFunc = X_COMP_ALWAYS;
    pXClass->alphaCompRef = 63;
    pXClass->depthCompFunc = X_COMP_GEQUAL;
    pXClass->depthMask = 1;
    pXClass->scissorX = 3;
    pXClass->scissorY = 3;
    pXClass->scissorW = 634;
    pXClass->scissorH = 250;
    pXClass->minFilter = X_FILTER_BILINEAR;
    pXClass->maxFilter = X_FILTER_BILINEAR;
    pXClass->clampMode = X_CLAMP_REPEAT;
    pXClass->colClamp = true;
    pXClass->offsetX = 2048;
    pXClass->offsetY = 2048;
    pXClass->offsetZ = 0.0f;
    pXClass->minZValue = 0;
    pXClass->maxZValue = 0xFFFF;
    pXClass->blendReg = 0x2000000029L;
    pXClass->primOverride = 1;
    pXClass->renderState[X_DEPTH_TEST] = 1;
    pXClass->renderState[X_ALPHA_TEST] = 0;
    pXClass->renderState[X_CULL_FACE] = 0;
    pXClass->renderState[X_RENDERER_OFF] = 0;
    pXClass->renderState[X_LIGHTING] = 0;
    pXClass->renderState[X_FOG] = 0;
    pXClass->renderState[X_DEPTH_OF_FIELD] = 0;
    pXClass->renderState[X_MOTION_BLUR] = 0;
    pXClass->renderState[X_ANTI_ALIAS] = 0;
    pXClass->renderState[X_IGNORE_NORMALS] = 0;

    pXClass->renderState[X_TEXTURE_MATRIX_0] = 0;
    pXClass->renderState[X_TEXTURE_MATRIX_1] = 0;
    pXClass->renderState[X_TEXTURE_MATRIX_2] = 0;
    pXClass->renderState[X_TEXTURE_MATRIX_3] = 0;

    pXClass->renderState[X_TEXTURE_PASS_0] = 1;
    pXClass->renderState[X_TEXTURE_PASS_1] = 0;
    pXClass->renderState[X_TEXTURE_PASS_2] = 0;
    pXClass->renderState[X_TEXTURE_PASS_3] = 0;

    pXClass->renderState[X_WHITE] = 0;

    XLight(X_LIGHT_AMBIENT, 0.0f, 0.0f, 1.0f, 0.0f, 128, 128, 128);
    XLight(X_LIGHT0, 0.0f, 0.0f, 1.0f, 0.0f, 128, 128, 128);
    XLight(X_LIGHT1, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    XLight(X_LIGHT2, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    pXClass->lightingMode = X_LIGHT_DIRECTIONAL;

    pXClass->texCoordMode[0] = X_TEXCOORD_PASS_THRU;
    pXClass->texCoordMode[1] = X_TEXCOORD_PASS_THRU;
    pXClass->texCoordMode[2] = X_TEXCOORD_PASS_THRU;
    pXClass->texCoordMode[3] = X_TEXCOORD_PASS_THRU;

    pXClass->texaReg = 0xFF000000FFL;

    pXClass->motionBlur = 0.5f;

    pXClass->dirtyRenderStates = 0xFFFFFFFF;

    pXClass->blendFunc[0] = X_BLEND_NONE;
    pXClass->blendFunc[1] = X_BLEND_NONE;
    pXClass->blendFunc[2] = X_BLEND_NONE;
    pXClass->blendFunc[3] = X_BLEND_NONE;
}

/*
================
XRenderStateData
================
*/
u32 *XRenderStateData(void)
{
    sXClass *pXClass = &gXClass;
    s32 size;
    s32 regs;
    u32 *pDmaData;
    u32 *pDmaPtr;
    u64 regdata;

    if (pXClass->dirtyRenderStates == 0) {
        return NULL;
    }

    size = 1;
    size++;

    regs = 0;
    if (pXClass->dirtyRenderStates & 1) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 2) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 4) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 8) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x10) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x20) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x40) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x80) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x100) {
        regs += 2;
    }
    if (pXClass->dirtyRenderStates & 0x200) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x400) {
        regs++;
    }
    if (pXClass->dirtyRenderStates & 0x800) {
        regs++;
    }
    size += regs;

    pDmaPtr = pDmaData = XMemAlloc(size * 16);
    if (!pDmaPtr) {
        return NULL;
    }
    UASSERT(191, pDmaData != NULL);

    *pDmaPtr++ = (size - 1) | 0x60000000;
    *pDmaPtr++ = 0;

    *pDmaPtr++ = 0x11000000;
    *pDmaPtr++ = (size - 1) | 0x50000000;

    *pDmaPtr++ = regs | 0x8000;
    *pDmaPtr++ = 0x10000000;
    *pDmaPtr++ = 14;
    *pDmaPtr++ = 0;

    if (pXClass->dirtyRenderStates & 0x800) {
        *pDmaPtr++ = pXClass->currFrameReg & 0xFFFFFFFF;
        *pDmaPtr++ = (int) (pXClass->currFrameReg >> 32);
        *pDmaPtr++ = 76;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 1) {
        regdata = 0;
        switch (pXClass->clampMode) {
        case X_CLAMP_CLAMP:
            regdata |= 5;
            break;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = (int) (regdata >> 32);
        *pDmaPtr++ = 8;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x400) {
        regdata = 0;
        if (pXClass->colClamp) {
            regdata = 1;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = 0;
        *pDmaPtr++ = 70;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 2) {
        regdata = (unsigned int) ((pXClass->alphaCompRef << 4) | 0x10001);
        if (pXClass->renderState[X_ALPHA_TEST]) {
            switch (pXClass->alphaCompFunc) {
            case X_COMP_ALWAYS:
                regdata |= 2;
                break;
            case X_COMP_LESS:
                regdata |= 4;
                break;
            case X_COMP_LEQUAL:
                regdata |= 6;
                break;
            case X_COMP_EQUAL:
                regdata |= 8;
                break;
            case X_COMP_GEQUAL:
                regdata |= 0xA;
                break;
            case X_COMP_GREATER:
                regdata |= 0xC;
                break;
            case X_COMP_NOTEQUAL:
                regdata |= 0xE;
                break;
            }
        } else {
            regdata |= 2;
        }

        regdata |= (unsigned int) (pXClass->alphaFailFunc << 12);

        if (pXClass->renderState[X_DEPTH_TEST]) {
            switch (pXClass->depthCompFunc) {
            case X_COMP_ALWAYS:
                regdata |= 0x20000;
                break;
            case X_COMP_GEQUAL:
                regdata |= 0x40000;
                break;
            case X_COMP_GREATER:
                regdata |= 0x60000;
                break;
            }
        } else {
            regdata |= 0x20000;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = (int) (regdata >> 32);
        *pDmaPtr++ = 71;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 4) {
        *pDmaPtr++ = pXClass->scissorX | ((pXClass->scissorX + pXClass->scissorW) << 16);
        *pDmaPtr++ = pXClass->scissorY | ((pXClass->scissorY + pXClass->scissorH) << 16);
        *pDmaPtr++ = 64;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x40) {
        *pDmaPtr++ = (int) pXClass->blendReg;
        *pDmaPtr++ = (int) (pXClass->blendReg >> 32);
        *pDmaPtr++ = 66;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x80) {
        *pDmaPtr++ = (int) pXClass->texaReg;
        *pDmaPtr++ = (int) (pXClass->texaReg >> 32);
        *pDmaPtr++ = 59;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x20) {
        *pDmaPtr++ = (int) pXClass->tex0ToUse;
        *pDmaPtr++ = (int) (pXClass->tex0ToUse >> 32);
        *pDmaPtr++ = 6;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 8) {
        regdata = 0;
        switch (pXClass->maxFilter) {
        case X_FILTER_BILINEAR:
        case X_FILTER_TRILINEAR:
            regdata |= 0x20;
            break;
        }

        switch (pXClass->minFilter) {
        case X_FILTER_BILINEAR:
            regdata |= 0x40;
            break;
        case X_FILTER_TRILINEAR:
            regdata |= 0x140;
            break;
        }
        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = (int) (regdata >> 32);
        *pDmaPtr++ = 20;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x10) {
        switch (pXClass->depthBufferFormat) {
        case X_32BIT:
            regdata = 0;
            break;
        case X_24BIT:
            regdata = 0x1000000;
            break;
        case X_16BIT:
            if (pXClass->frameBufferFormat == X_16BIT) {
                regdata = 0xA000000;
            } else {
                regdata = 0x2000000;
            }
            break;
        default:
            UASSERT(362, 0);
            regdata = 0;
            break;
        }

        regdata |= pXClass->currDepthPointer;

        *pDmaPtr++ = (int) regdata;
        *pDmaPtr++ = pXClass->depthMask == 0;
        *pDmaPtr++ = 78;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x100) {
        regdata = 0x6071243571603524L;

        *pDmaPtr++ = regdata & 0xFFFFFFFF;
        *pDmaPtr++ = (int) (regdata >> 32);
        *pDmaPtr++ = 68;
        *pDmaPtr++ = 0;

        if (pXClass->ps2FrameFormat != 10) {
            *pDmaPtr++ = 0;
        } else {
            *pDmaPtr++ = pXClass->renderState[X_DITHER];
        }
        *pDmaPtr++ = 0;
        *pDmaPtr++ = 69;
        *pDmaPtr++ = 0;
    }

    if (pXClass->dirtyRenderStates & 0x200) {
        *pDmaPtr++ = pXClass->fogR | (pXClass->fogG << 8) | (pXClass->fogB << 16);
        *pDmaPtr++ = 0;
        *pDmaPtr++ = 61;
        *pDmaPtr++ = 0;
    }

    pXClass->dirtyRenderStates = 0;

    return pDmaData;
}

/*
================
XCullFace
================
*/
void XCullFace(eXCullFace cullFace)
{
}

/*
================
XFrontFace
================
*/
void XFrontFace(eXFrontFace frontFace)
{
}

/*
================
XEnable
================
*/
void XEnable(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    pXClass->renderState[rs] = 1;

    switch (rs) {
    case X_ALPHA_TEST:
        pXClass->dirtyRenderStates |= 2;
        break;
    case X_DEPTH_TEST:
        pXClass->dirtyRenderStates |= 2;
        break;
    case X_DITHER:
        pXClass->dirtyRenderStates |= 0x100;
        break;
    }
}

/*
================
XDisable
================
*/
void XDisable(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    pXClass->renderState[rs] = 0;

    switch (rs) {
    case X_ALPHA_TEST:
        pXClass->dirtyRenderStates |= 2;
        break;
    case X_DEPTH_TEST:
        pXClass->dirtyRenderStates |= 2;
        break;
    case X_DITHER:
        pXClass->dirtyRenderStates |= 0x100;
        break;
    }
}

/*
================
XIsEnabled
================
*/
s32 XIsEnabled(eRenderStates rs)
{
    sXClass *pXClass = &gXClass;

    return pXClass->renderState[rs] != 0;
}

/*
================
XGetInteger
================
*/
s32 XGetInteger(eXGetInteger gi)
{
    sXClass *pXClass = &gXClass;

    switch (gi) {
    case X_INTEGER_NUMSHAPES:
        return pXClass->shapesDrawn;
    case X_INTEGER_NUMPOLYS:
        return pXClass->polysDrawn;
    case X_INTEGER_NUMVERTS:
        return pXClass->vertsDrawn;
    case X_INTEGER_FIELD:
        return pXClass->field;
    case X_INTEGER_FRAME_NUMBER:
        return pXClass->frameNumber;
    case X_INTEGER_WIDTH:
        return pXClass->videoWidth;
    case X_INTEGER_HEIGHT:
        if (pXClass->interlace) {
            return pXClass->videoHeight * 2;
        } else {
            return pXClass->videoHeight;
        }
        // fall through
    case X_INTEGER_HIGHRES:
        return pXClass->interlace == 0;
    case X_INTEGER_NUMTEXUPLOADS:
        return pXClass->texUploads;
    case X_INTEGER_FBPOS:
        return pXClass->drawEnv.frame1.FBP;
    }
    return -1;
}

/*
================
XGetFloat
================
*/
f32 XGetFloat(eXGetFloat gf)
{
    sXClass *pXClass = &gXClass;

    switch (gf) {
    case X_FLOAT_FOV:
        return pXClass->fov;
    case X_FLOAT_ASPECT_RATIO:
        return pXClass->aspect;
    case X_FLOAT_FOV_Z_SCALE:
        return pXClass->fovZScale;
    }
    return -1.0f;
}

/*
================
XAlphaFunc
================
*/
void XAlphaFunc(eXCompFunc func, u32 ref)
{
    sXClass *pXClass = &gXClass;

    pXClass->alphaCompFunc = func;
    pXClass->alphaCompRef = (ref >> 1) & 0xFF;
    pXClass->dirtyRenderStates |= 2;
}

/*
================
XAlphaFailFunc
================
*/
void XAlphaFailFunc(eXFailFunc func)
{
    sXClass *pXClass = &gXClass;

    pXClass->alphaFailFunc = func;
    pXClass->dirtyRenderStates |= 2;
}

/*
================
XBlendFunc
================
*/
void XBlendFunc(s32 pass, eXBlendFunc func)
{
    sXClass *pXClass = &gXClass;

    UASSERT(555, pass >= 0 && pass < 4);
    pXClass->blendFunc[pass] = func;

    switch (func) {
    case X_BLEND_NONE:
        pXClass->blendReg = 0;
        break;
    case X_BLEND_ADDITIVE:
        pXClass->blendReg = 0x8000000029L;
        break;
    case X_BLEND_SUBTRACTIVE:
        pXClass->blendReg = 0x80000000A1L;
        break;
    case X_BLEND_ALPHACHANNEL:
        pXClass->blendReg = 0x8000000044L;
        break;
    case X_BLEND_DSTALPHACHANNEL:
        pXClass->blendReg = 0x8000000054L;
        break;
    default:
        UASSERT(576, 0);
    }
    pXClass->dirtyRenderStates |= 0x40;
}

/*
================
XDepthFunc
================
*/
void XDepthFunc(eXCompFunc func)
{
    sXClass *pXClass = &gXClass;

    pXClass->depthCompFunc = func;
    pXClass->dirtyRenderStates |= 2;
}

/*
================
XDepthMask
================
*/
void XDepthMask(s32 flag)
{
    sXClass *pXClass = &gXClass;

    pXClass->depthMask = flag;
    pXClass->dirtyRenderStates |= 0x10;
}

/*
================
XSetTexture
================
*/
void XSetTexture(s32 pass, sXTexture *pTexture)
{
    sXClass *pXClass = &gXClass;
    u64 tex0;

    UASSERT(612, pass >= 0 && pass < 4);

    pXClass->pTexture[pass] = pTexture;

    if (!pTexture) {
        pXClass->textureSet = 0;
    } else {
        if (pTexture == (sXTexture *) -1) {
            tex0 = SCE_GS_SET_TEX0(pXClass->drawEnv.frame1.FBP * 32, MAX(1, pXClass->videoWidth / 64), 0,
                    XTexBitCount(pXClass->videoWidth), XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

            pXClass->textureSet = 1;
            pXClass->tex0ToUse = tex0;
            pXClass->dirtyRenderStates |= 0x20;
        } else {
            if (pTexture == (sXTexture *) 0xFFFFFFFE) {
                tex0 = SCE_GS_SET_TEX0(0, MAX(1, pXClass->videoWidth / 64), 2, XTexBitCount(pXClass->videoWidth),
                        XTexBitCount(pXClass->videoHeight), 0, 0, 0, 0, 0, 0, 0);

                pXClass->textureSet = 1;
                pXClass->tex0ToUse = tex0;
                pXClass->dirtyRenderStates |= 0x20;
            } else {
                if (XTexEnsureResident(pTexture)) {
                    XTexFlush();
                }

                pXClass->textureSet = 1;
                pXClass->tex0ToUse = pTexture->tex0_1;
                pXClass->dirtyRenderStates |= 0x20;
            }
        }
    }
}

/*
================
XScissor
================
*/
void XScissor(s32 x, s32 y, s32 width, s32 height)
{
    sXClass *pXClass = &gXClass;
    s32 videoWidthMinus1 = pXClass->currVideoWidth - 1;
    s32 videoHeightMinus1 = pXClass->currVideoHeight * 2 - 1;

    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    x = MIN(videoWidthMinus1, x);
    y = MIN(videoHeightMinus1, y);
    if (x + width > videoWidthMinus1) {
        width = videoWidthMinus1 - x;
    }
    if (y + height > videoHeightMinus1) {
        height = videoHeightMinus1 - y;
    }
    pXClass->scissorX = x;
    pXClass->scissorW = width;

    if (pXClass->interlace) {
        pXClass->scissorY = y >> 1;
        pXClass->scissorH = height >> 1;
    } else {
        pXClass->scissorY = y;
        pXClass->scissorH = height;
    }
    pXClass->dirtyRenderStates |= 4;
}

/*
================
XDrawOffset
================
*/
void XDrawOffset(s32 x, s32 y)
{
    sXClass *pXClass = &gXClass;

    pXClass->offsetX = x + 2048;
    if (pXClass->interlace) {
        pXClass->offsetY = y + 2048;
    } else {
        pXClass->offsetY = (y * 2.0f + 2048.0f);
    }

    XReCalcProjMatrices();
}

/*
================
XDepthOffset
================
*/
void XDepthOffset(f32 offset)
{
    sXClass *pXClass = &gXClass;

    pXClass->offsetZ = offset;

    XReCalcProjMatrices();
}

/*
================
XDepthRange
================
*/
void XDepthRange(f32 znear, f32 zfar)
{
    sXClass *pXClass = &gXClass;
    f32 zmax;

    switch (pXClass->depthBufferFormat) {
    case X_32BIT:
        zmax = 4294967295.0f;
        break;
    case X_24BIT:
        zmax = 16777215.0f;
        break;
    case X_16BIT:
        zmax = 65535.0f;
        break;
    default:
        UASSERT(750, 0);
        zmax = 0.0f;
        break;
    }
    pXClass->minZValue = (znear * zmax);
    pXClass->maxZValue = (zfar * zmax);

    XReCalcProjMatrices();
}

/*
================
XLight
================
*/
void XLight(eXLight light, f32 rad, f32 nx, f32 ny, f32 nz, u8 r, u8 g, u8 b)
{
    sXClass *pXClass = &gXClass;

    if (light >= X_LIGHT3) {
        return;
    }
    pXClass->lights[light].direction[0] = nx;
    pXClass->lights[light].direction[1] = ny;
    pXClass->lights[light].direction[2] = nz;
    pXClass->lights[light].direction[3] = 0.0f;

    pXClass->lights[light].color[0] = r / 255.0f;
    pXClass->lights[light].color[1] = g / 255.0f;
    pXClass->lights[light].color[2] = b / 255.0f;
    if (light == X_LIGHT_AMBIENT) {
        pXClass->lights[light].color[3] = 0.0f;
    } else {
        pXClass->lights[light].color[3] = 1.0f;
    }
    pXClass->lights[light].radius = rad;
}

/*
================
XLightingMode
================
*/
void XLightingMode(eXLightingMode mode)
{
    sXClass *pXClass = &gXClass;

    pXClass->lightingMode = mode;
}

/*
================
XFog
================
*/
void XFog(eXFogType fogtype, f32 fogdensity, f32 fogstart, f32 fogend, u8 r, u8 g, u8 b)
{
    sXClass *pXClass = &gXClass;

    pXClass->fogStart = fogstart;
    pXClass->fogEnd = fogend;
    pXClass->fogDensity = (1.0f - fogdensity) * 255.0f;
    pXClass->fogR = r / 2;
    pXClass->fogG = g / 2;
    pXClass->fogB = b / 2;

    pXClass->dirtyRenderStates |= 0x200;
}

/*
================
XTexCoordMode
================
*/
void XTexCoordMode(s32 pass, eXTexCoordMode mode)
{
    sXClass *pXClass = &gXClass;

    UASSERT(821, pass >= 0 && pass < 4);
    pXClass->texCoordMode[pass] = mode;
}

/*
================
XSetTexPasses
================
*/
void XSetTexPasses(s32 p)
{
    sXClass *pXClass = &gXClass;

    pXClass->maxPasses = p;
}
