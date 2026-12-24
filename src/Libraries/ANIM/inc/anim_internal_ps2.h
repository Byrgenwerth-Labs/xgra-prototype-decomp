// anim_internal_ps2.h -- skins the vertices of an animated model with vector unit 0

#ifndef ANIM_INTERNAL_PS2_H
#define ANIM_INTERNAL_PS2_H

/*
================
AnimMulLoadMat
================
*/
static inline void AnimMulLoadMat(sMat44 *pMat)
{
    __asm__ __volatile__(
        "lqc2         vf1, 0x00(%0)\n"
        "lqc2         vf2, 0x10(%0)\n"
        "lqc2         vf3, 0x20(%0)\n"
        "lqc2         vf4, 0x30(%0)\n"
        : : "r"(pMat));
}

/*
================
AnimMulLoadPar
================
*/
static inline void AnimMulLoadPar(sMat44 *pMat)
{
    __asm__ __volatile__(
        "lqc2         vf5, 0x00(%0)\n"
        "lqc2         vf6, 0x10(%0)\n"
        "lqc2         vf7, 0x20(%0)\n"
        "lqc2         vf8, 0x30(%0)\n"
        : : "r"(pMat));
}

/*
================
AnimMul
================
*/
static inline void AnimMul(sAnimSkinVertPos *pSkinVert, sVec4 *pPosF, sVec4 *pNormF)
{
    __asm__ __volatile__(
        "lqc2         vf9, 0x00(%0)\n"
        "lqc2         vf11, 0x20(%0)\n"
        "vmulax.xyzw  ACC, vf1, vf11x\n"
        "vmadday.xyzw ACC, vf2, vf11y\n"
        "vmaddz.xyzw  vf14, vf3, vf11z\n"
        "vmove.w      vf14, vf11\n"
        "vmulax.xyzw  ACC, vf1, vf9x\n"
        "vmadday.xyzw ACC, vf2, vf9y\n"
        "vmaddaz.xyzw ACC, vf3, vf9z\n"
        "vmaddw.xyzw  vf12, vf4, vf0w\n"
        "sqc2         vf12, 0x00(%1)\n"
        "sqc2         vf14, 0x00(%2)\n"
        : : "r"(pSkinVert), "r"(pPosF), "r"(pNormF));
}

/*
================
AnimBlend
================
*/
static inline void AnimBlend(sAnimSkinVertPos *pSkinVert, sVec4 *pPosF, sVec4 *pNormF)
{
    __asm__ __volatile__(
        "lqc2         vf9, 0x00(%0)\n"
        "lqc2         vf10, 0x10(%0)\n"
        "lqc2         vf11, 0x20(%0)\n"
        "vmulax.xyzw  ACC, vf1, vf9x\n"
        "vmadday.xyzw ACC, vf2, vf9y\n"
        "vmaddaz.xyzw ACC, vf3, vf9z\n"
        "vmaddw.xyzw  vf12, vf4, vf0w\n"
        "vmulax.xyzw  ACC, vf5, vf10x\n"
        "vmadday.xyzw ACC, vf6, vf10y\n"
        "vmaddaz.xyzw ACC, vf7, vf10z\n"
        "vmaddw.xyzw  vf13, vf8, vf0w\n"
        "vmulax.xyzw  ACC, vf1, vf11x\n"
        "vmadday.xyzw ACC, vf2, vf11y\n"
        "vmaddz.xyzw  vf15, vf3, vf11z\n"
        "vmulax.xyzw  ACC, vf5, vf11x\n"
        "vmadday.xyzw ACC, vf6, vf11y\n"
        "vmaddz.xyzw  vf16, vf7, vf11z\n"
        "vmulaw.xyzw  ACC, vf12, vf10w\n"
        "vmaddaw.xyzw ACC, vf13, vf0w\n"
        "vmsubw.xyzw  vf14, vf13, vf10w\n"
        "vmulaw.xyzw  ACC, vf15, vf10w\n"
        "vmaddaw.xyzw ACC, vf16, vf0w\n"
        "vmsubw.xyzw  vf17, vf16, vf10w\n"
        "vmove.w      vf17, vf11\n"
        "sqc2         vf14, 0x00(%1)\n"
        "sqc2         vf17, 0x00(%2)\n"
        : : "r"(pSkinVert), "r"(pPosF), "r"(pNormF));
}

#endif
