// platform_ps2.c -- starts the PlayStation: its I/O processor, modules, memory and libraries

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"

sLevelViewer gLevelViewer;
sPlatform gPlatform;

sResConstructor gMainResConstructTable[] = {
    { "BCR", 0, XG4ColBCRInit },
    { "PSD", 0, PSDConstructDaemon },
    { "WLD", 0, WLDConstructDaemon }
};

/*
================
PlatformInit
================
*/
void PlatformInit(void)
{
    sPlatform *pPlatform = &gPlatform;
    s32 size = 28700 * 1024;

    sceSifInitRpc(0);
    sceCdInit(0);

    while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP243.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);
    sceCdInit(0);

    switch (sceCdGetDiskType()) {
    case SCECdPS2DVD:
        sceCdMmode(SCECdDVD);
        break;
    case SCECdPS2CD:
        sceCdMmode(SCECdCD);
        break;
    default:
        UASSERTTEXT(184, 0, "Unknown CD/DVD Media Type\n");
    }

    sceFsReset();

    printf("%d\n", sceSifLoadModule("cdrom0:\\IRX\\SIO2MAN.IRX;1", 0, NULL));
    if (sceSifLoadModule("cdrom0:\\IRX\\SIO2MAN.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(216, 0, "IRX Failure: cdrom0:\\IRX\\SIO2MAN.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\PADMAN.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(218, 0, "IRX Failure: cdrom0:\\IRX\\PADMAN.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\LIBSD.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(220, 0, "IRX Failure: cdrom0:\\IRX\\LIBSD.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\SDRDRV.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(222, 0, "IRX Failure: cdrom0:\\IRX\\SDRDRV.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\MCMAN.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(224, 0, "IRX Failure: cdrom0:\\IRX\\MCMAN.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\MCSERV.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(226, 0, "IRX Failure: cdrom0:\\IRX\\MCSERV.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\MAINDEB.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(228, 0, "IRX Failure: cdrom0:\\IRX\\MAINDEB.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\USBD.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(230, 0, "IRX Failure: cdrom0:\\IRX\\USBD.IRX;1");
    }
    if (sceSifLoadModule("cdrom0:\\IRX\\LGDEV.IRX;1", 0, NULL) < 0) {
        UASSERTTEXT(232, 0, "IRX Failure: cdrom0:\\IRX\\LGDEV.IRX;1");
    }

    DebugPrintf(0xDFFFFFFF, "Memory attempting to allocate: %dKb\n", 28700);
    pPlatform->pMemoryPool = malloc(28700 * 1024);

    if (!pPlatform->pMemoryPool) {
        while (!pPlatform->pMemoryPool) {
            size -= 1024;
            pPlatform->pMemoryPool = malloc(size);
        }
    }
    MemDEBUGBlockInit((u32) pPlatform->pMemoryPool, size, "X:/Dev/XG4/CODE/MAIN/src/platform_ps2.c", 252);
    DebugPrintf(0xDFFFFFFF, "Succeeded in allocating: %dKb\n", size / 1024);

    MemDEBUGSetFlags(0, 4, printf);

    StreamInit(14, 14, STREAM_CD);

    StreamCreateStream(0, 0, 0x20000, STREAM_FILE);

    FMInit(0);

    XInit();
    XVideoMode(X_PAL_INTERLACED, X_32BIT, X_32BIT, 640, 512);

    FMVInit();

    ResInit(RES_PLATFORM_PS2, "");

    ResRegisterConstructDaemons(gMainResConstructTable, 3);

    gWorldRender.znear = 0.002f;
    gWorldRender.zfar = 15000.0f;
}

/*
================
PlatformTerm
================
*/
void PlatformTerm(void)
{
    XTerm();

    ResTerm();

    FMTerm();

    MemDEBUGBlockTerm(__FILE__, 306);
}
