// xlibvu0_ps2.inl -- vectors and matrices with vector unit 0, after Sony's libvu0

#ifndef XLIBVU0_PS2_INL
#define XLIBVU0_PS2_INL


/*
================
XVu0ApplyMatrix
================
*/
static inline void XVu0ApplyMatrix(float *v0, float (*m0)[4], float *v1)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        : : "r"(v0), "r"(m0), "r"(v1));
}

/*
================
XVu0MulMatrix
================
*/
static inline void XVu0MulMatrix(float (*m0)[4], float (*m1)[4], float (*m2)[4])
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        "lqc2         vf8, 0x10(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x10(%0)\n"
        "lqc2         vf8, 0x20(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x20(%0)\n"
        "lqc2         vf8, 0x30(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1), "r"(m2));
}

/*
================
XVu0TranslateMatrix
================
*/
static inline void XVu0TranslateMatrix(float (*m0)[4], float *v0)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%0)\n"
        "lqc2         vf5, 0x10(%0)\n"
        "lqc2         vf6, 0x20(%0)\n"
        "lqc2         vf7, 0x30(%0)\n"
        "lqc2         vf8, 0x00(%1)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(v0));
}

/*
================
XVu0MulMatrixNoTrans
================
*/
static inline void XVu0MulMatrixNoTrans(float (*m0)[4], float (*m1)[4], float (*m2)[4])
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        "lqc2         vf8, 0x10(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x10(%0)\n"
        "lqc2         vf8, 0x20(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x20(%0)\n"
        "sqc2         vf0, 0x30(%0)\n"
        : : "r"(m0), "r"(m1), "r"(m2));
}

/*
================
XVu0MulMatrixNegY
================
*/
static inline void XVu0MulMatrixNegY(float (*m0)[4], float (*m1)[4], float (*m2)[4])
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf8, 0x00(%2)\n"
        "lqc2         vf5, 0x10(%1)\n"
        "lqc2         vf6, 0x20(%1)\n"
        "lqc2         vf7, 0x30(%1)\n"
        "sqc2         vf0, 0x00(%0)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "lqc2         vf8, 0x10(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vsub.y       vf9, vf0, vf9\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "sqc2         vf9, 0x00(%0)\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "lqc2         vf8, 0x20(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vsub.y       vf9, vf0, vf9\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "sqc2         vf9, 0x10(%0)\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "lqc2         vf8, 0x30(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vsub.y       vf9, vf0, vf9\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "sqc2         vf9, 0x20(%0)\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "vsub.y       vf9, vf0, vf9\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1), "r"(m2));
}

/*
================
XVu0Normalize
================
*/
static inline void XVu0Normalize(float *v0, float *v1)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "vmul.xyz     vf5, vf4, vf4\n"
        "vaddy.x      vf5, vf5, vf5y\n"
        "vaddz.x      vf5, vf5, vf5z\n"
        "vsqrt        Q, vf5x\n"
        "vwaitq\n"
        "vaddq.x      vf5, vf0, Q\n"
        "vsub.xyzw    vf6, vf0, vf0\n"
        "vnop\n"
        "vdiv         Q, vf0w, vf5x\n"
        "vwaitq\n"
        "vmulq.xyz    vf6, vf4, Q\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1));
}

/*
================
XVu0TransposeMatrix
================
*/
static inline void XVu0TransposeMatrix(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lq           $8, 0x00(%1)\n"
        "lq           $9, 0x10(%1)\n"
        "lq           $10, 0x20(%1)\n"
        "lq           $11, 0x30(%1)\n"
        "pextlw       $12, $9, $8\n"
        "pextuw       $13, $9, $8\n"
        "pextlw       $14, $11, $10\n"
        "pextuw       $15, $11, $10\n"
        "pcpyld       $8, $14, $12\n"
        "pcpyud       $9, $12, $14\n"
        "pcpyld       $10, $15, $13\n"
        "pcpyud       $11, $13, $15\n"
        "sq           $8, 0x00(%0)\n"
        "sq           $9, 0x10(%0)\n"
        "sq           $10, 0x20(%0)\n"
        "sq           $11, 0x30(%0)\n"
        : : "r"(m0), "r"(m1));
}

/*
================
XVu0SubVector
================
*/
static inline void XVu0SubVector(float *v0, float *v1, float *v2)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "lqc2         vf5, 0x00(%2)\n"
        "vsub.xyzw    vf6, vf4, vf5\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1), "r"(v2));
}

/*
================
XVu0ScaleVector
================
*/
static inline void XVu0ScaleVector(float *v0, float *v1, float t)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "mfc1         $8, %2\n"
        "qmtc2        $8, vf5\n"
        "vmulx.xyzw   vf6, vf4, vf5x\n"
        "sqc2         vf6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1), "f"(t));
}

/*
================
XVu0CopyVector
================
*/
static inline void XVu0CopyVector(float *v0, float *v1)
{
    __asm__ __volatile__(
        "lq           $6, 0x00(%1)\n"
        "sq           $6, 0x00(%0)\n"
        : : "r"(v0), "r"(v1));
}

/*
================
XVu0CopyMatrix
================
*/
static inline void XVu0CopyMatrix(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lq           $6, 0x00(%1)\n"
        "lq           $7, 0x10(%1)\n"
        "lq           $8, 0x20(%1)\n"
        "lq           $9, 0x30(%1)\n"
        "sq           $6, 0x00(%0)\n"
        "sq           $7, 0x10(%0)\n"
        "sq           $8, 0x20(%0)\n"
        "sq           $9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1));
}

/*
================
XVu0CopyMatrixNegY
================
*/
static inline void XVu0CopyMatrixNegY(float (*m0)[4], float (*m1)[4])
{
    __asm__ __volatile__(
        "lqc2         vf6, 0x00(%1)\n"
        "lqc2         vf7, 0x10(%1)\n"
        "lqc2         vf8, 0x20(%1)\n"
        "lqc2         vf9, 0x30(%1)\n"
        "vsub.y       vf6, vf0, vf6\n"
        "vsub.y       vf7, vf0, vf7\n"
        "vsub.y       vf8, vf0, vf8\n"
        "vsub.y       vf9, vf0, vf9\n"
        "sqc2         vf6, 0x00(%0)\n"
        "sqc2         vf7, 0x10(%0)\n"
        "sqc2         vf8, 0x20(%0)\n"
        "sqc2         vf9, 0x30(%0)\n"
        : : "r"(m0), "r"(m1));
}

/*
================
XVu0FTOI4Vector
================
*/
static inline void XVu0FTOI4Vector(int *v0, float *v1)
{
    __asm__ __volatile__(
        "lqc2         vf4, 0x00(%1)\n"
        "vftoi4.xyzw  vf5, vf4\n"
        "sqc2         vf5, 0x00(%0)\n"
        : : "r"(v0), "r"(v1));
}

/*
================
XVu0UnitMatrix
================
*/
static inline void XVu0UnitMatrix(float (*m0)[4])
{
    __asm__ __volatile__(
        "vmr32.xyzw   vf5, vf0\n"
        "vmr32.xyzw   vf6, vf5\n"
        "vmr32.xyzw   vf7, vf6\n"
        "sqc2         vf0, 0x30(%0)\n"
        "sqc2         vf5, 0x20(%0)\n"
        "sqc2         vf6, 0x10(%0)\n"
        "sqc2         vf7, 0x00(%0)\n"
        : : "r"(m0));
}

/*
================
XVu0NormalLightMatrix
================
*/
static inline void XVu0NormalLightMatrix(float (*m)[4], float *l0, float *l1, float *l2)
{
    sceVu0FVECTOR t;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    XVu0ScaleVector(t, l0, -1.0f);
    XVu0Normalize((float *) m, t);
    XVu0ScaleVector(t, l1, -1.0f);
    XVu0Normalize(m[1], t);
    XVu0ScaleVector(t, l2, -1.0f);
    XVu0Normalize(m[2], t);

    m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;

    XVu0TransposeMatrix(m, m);
}

/*
================
XVu0LightColorMatrix
================
*/
static inline void XVu0LightColorMatrix(float (*m)[4], float *c0, float *c1, float *c2, float *a)
{
    XVu0CopyVector((float *) m, c0);
    XVu0CopyVector(m[1], c1);
    XVu0CopyVector(m[2], c2);
    XVu0CopyVector(m[3], a);
}

#endif
