// xmain.c -- starts and stops the graphics library's parts, and swaps the buffers

#include "common.h"
#include "maths/inc/vecmat.h"

sXClass gXClass;
sATXManagerClass gATXManagerClass;

/*
================
XInit
================
*/
s32 XInit(void)
{
    // the original begins with a declaration that leaves no variable here, such as a prototype
    XVideoInit();

    XMemInit();

    XDMAInit();

    XRenderStateInit();

    XArrayInit();

    XMathInit();

    XCameraInit();

    XTexInit();

    X_ATXInit();

    return 1;
}

/*
================
XTerm
================
*/
void XTerm(void)
{
    // the original begins with a declaration that leaves no variable here, such as a prototype
    XTexTerm();

    XMemTerm();

    XDMATerm();
}

/*
================
XSwapBuffers
================
*/
void XSwapBuffers(void)
{
    // the original begins with a declaration that leaves no variable here, such as a prototype
    XEffectsSwapBuffers();

    XVideoSwapBuffers();
    XTexSwapBuffers();

    XDMASwapBuffers();

    XMemSwapBuffers();
}
