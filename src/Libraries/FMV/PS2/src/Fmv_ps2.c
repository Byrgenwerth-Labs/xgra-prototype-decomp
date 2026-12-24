// Fmv_ps2.c -- plays a movie from the disc: Sony's mpeg sample code adapted to the game's memory and files (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"

static sFMVPs2Class gFMVPs2Var;
sceGsDispEnv dispEnv;
char gMuxBuff[16384];

/*
================
FMVPlatformBlit
================
*/
void FMVPlatformBlit(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;

    if (gFMVVar.bHasBackground) {
        loadImage(pG->rsrcs.path3tag);

        XBegin(X_TRIANGLES);
        XColor(45, 0, 45, 0);
        XVertex(0.0f, 0.0f, 0.0f);
        XVertex(0.0f, 0.0f, 0.0f);
        XVertex(0.0f, 0.0f, 0.0f);
        XEnd();
    } else {
        XClearColor(0, 0, 0, 0);
        XClear(3);
    }
}

/*
================
FMVCDName
================
*/
char *FMVCDName(char *filename)
{
    sFMVClass *pFMVVar = &gFMVVar;
    static char CDName[256];
    s32 fileLen;
    char *p;

    strcpy(CDName, filename);

    while ((p = strstr(CDName, " ")) != NULL) {
        strcpy(p, p + 1);
    }

    fileLen = strlen(CDName) - strlen((char const *) pFMVVar);
    if (fileLen >= 13) {
        strcpy(&CDName[strlen(CDName) - fileLen + 6], "~1.");
        strcat(CDName, &filename[strlen(filename) - 3]);
        return CDName;
    } else {
        return filename;
    }

    return filename;
}

/*
================
FMVPlatformInit
================
*/
void FMVPlatformInit(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    sFMVClass *pFMVVar = &gFMVVar;

    sceSifInitRpc(0);
    sceSifInitIopHeap();

    pG->rsrcs.mpegBuff = memalign64(743272, "mpeg work area");
    pG->rsrcs.mpegBuffSize = 743272;

    pG->rsrcs.rgb32 = memalign64(0xA0000, "rgb32 buffer");

    pG->rsrcs.path3tag = memalign64(0x2000, "path 3 tags");

    pG->rsrcs.demuxBuff = memalign64(0x30000, "demux buffer");
    pG->rsrcs.demuxBuffSize = 0x30000;

    pG->rsrcs.audioBuff = memalign64(0xC000, "audio buffer");
    pG->rsrcs.audioBuffSize = 0xC000;

    pG->rsrcs.iopBuff = iopalloc(0x6000, "audio buffer");
    pG->rsrcs.iopBuffSize = 0x6000;

    pG->rsrcs.zeroBuff = memalign64(2048, "zero buffer");
    pG->rsrcs.iopZeroBuff = iopalloc(2048, "zero buffer");

    if (!strFileOpen(FMVCDName(pFMVVar->fullName))) {
        printf("FMV Play Error: Can't open file %s\n", FMVCDName(pFMVVar->fullName));
    } else {
        pG->drawid = 1;

        sceGsResetPath();

        sceMpegInit();

        pG->isStarted = 0;

        XClearColor(0, 0, 0, 0);
        XClear(3);

        sceMpegCreate(&pG->mp, pG->rsrcs.mpegBuff, pG->rsrcs.mpegBuffSize);

        sceMpegAddStrCallback(&pG->mp, sceMpegStrM2V, 0, videoCallback, NULL);

        sceMpegAddCallback(&pG->mp, sceMpegCbNodata, nodataCallback, NULL);
        sceMpegAddCallback(&pG->mp, sceMpegCbBackground, backgroundCallback, NULL);
        sceMpegAddCallback(&pG->mp, sceMpegCbError, errorCallback, NULL);

        pG->muxBuffFullness = 0;

        pG->demuxBuff = pG->rsrcs.demuxBuff;
        pG->demuxBuffPast = pG->demuxBuff + 16;
        pG->demuxBuffPresent = pG->demuxBuff;
        pG->demuxBuffFuture = pG->demuxBuff + 16;

        pG->fileRead = strFileRead;
        while (fillBuff(1)) {
        }
        while (sceGsSyncV(0) == 1) {
        }
    }
}

/*
================
FMVPlatformProcess
================
*/
bool FMVPlatformProcess(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;

    *(volatile int *) 0x10000010 = 131;
    *(volatile int *) 0x10000000 = 0;

    while (sceMpegGetPicture(&pG->mp, pG->rsrcs.rgb32, 640) < 0) {
        printf("sceMpegGetPicture failed\n");
        while (1) {
        }
    }

    if (pG->mp.frameCount == 0) {
        int origin_x = (640 - pG->mp.width) / 2;
        int origin_y = (256 - pG->mp.height) / 2;

        setLoadImageTags(pG->rsrcs.path3tag, pG->rsrcs.rgb32, origin_x, origin_y, pG->mp.width, pG->mp.height);
        pG->bgDuration = (int) ((float) pG->mp.width * pG->mp.height * 0.000151f);
    }

    sceGsSyncPath(0, 0);
    loadImage(pG->drawid ? pG->rsrcs.path3tag + 0x400 : pG->rsrcs.path3tag);

    audioDecSendToIOP(&pG->audioDec);

    if (pG->isStarted == 0 && audioDecIsPreset(&pG->audioDec)) {
        audioDecStart(&pG->audioDec);
        pG->isStarted = 1;
    }

    while (*(volatile int *) 0x10000000 < 600U) {
        fillBuff(0);
    }

    while (sceGsSyncV(0) == 1) {
    }

    XSwapBuffers();

    return sceMpegIsEnd(&pG->mp);
}

/*
================
FMVPlatformBackgroundProcess
================
*/
bool FMVPlatformBackgroundProcess(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    sFMVClass *pGtop = &gFMVVar;

    if (pGtop->bEnded) {
        return true;
    }

    *(volatile int *) 0x10000010 = 131;
    *(volatile int *) 0x10000000 = 0;

    if (pGtop->bFrame == false) {
        while (sceMpegGetPicture(&pG->mp, pG->rsrcs.rgb32, 640) < 0) {
            printf("sceMpegGetPicture failed\n");
            while (1) {
            }
        }

        if (pG->mp.frameCount == 0) {
            int origin_x = (640 - pG->mp.width) / 2;
            int origin_y = (256 - pG->mp.height) / 2;

            setLoadImageTags(pG->rsrcs.path3tag, pG->rsrcs.rgb32, origin_x, origin_y, pG->mp.width, pG->mp.height);

            pG->bgDuration = ((float) pG->mp.width * pG->mp.height * 0.000151f);
        }
    }

    pGtop->bFrame ^= true;

    return sceMpegIsEnd(&pG->mp);
}

/*
================
FMVPlatformLoop
================
*/
void FMVPlatformLoop(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    sFMVClass *pFMVVar = &gFMVVar;

    sceMpegInit();

    sceMpegReset(&pG->mp);

    sceMpegCreate(&pG->mp, pG->rsrcs.mpegBuff, pG->rsrcs.mpegBuffSize);

    strFileClose();
    if (!strFileOpen(FMVCDName(pFMVVar->fullName))) {
        printf("FMV Play Error: Can't open file %s\n", FMVCDName(pFMVVar->fullName));
    } else {
        sceMpegAddStrCallback(&pG->mp, sceMpegStrM2V, 0, videoCallback, NULL);
        sceMpegAddCallback(&pG->mp, sceMpegCbNodata, nodataCallback, NULL);
        sceMpegAddCallback(&pG->mp, sceMpegCbBackground, backgroundCallback, NULL);
        sceMpegAddCallback(&pG->mp, sceMpegCbError, errorCallback, NULL);

        pG->muxBuffFullness = 0;

        pG->demuxBuff = pG->rsrcs.demuxBuff;
        pG->demuxBuffPast = pG->demuxBuff + 16;
        pG->demuxBuffPresent = pG->demuxBuff;
        pG->demuxBuffFuture = pG->demuxBuff + 16;

        pG->fileRead = strFileRead;

        pFMVVar->bEnded = false;
    }
}

/*
================
FMVPlatformTerm
================
*/
void FMVPlatformTerm(void)
{
    sFMVPs2Class *pG = &gFMVPs2Var;

    XScissor(0, 0, 640, 512);
    XClearColor(0, 0, 0, 0);
    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    sceMpegReset(&pG->mp);

    sceMpegDelete(&pG->mp);

    strFileClose();

    MemDEBUGBlockFree((memHandle *) pG, __FILE__, 515);
    MemDEBUGBlockFree((memHandle *) &pG->rsrcs.rgb32, __FILE__, 516);
    MemDEBUGBlockFree((memHandle *) &pG->rsrcs.path3tag, __FILE__, 517);
    MemDEBUGBlockFree(&pG->rsrcs.demuxBuff, __FILE__, 518);
    MemDEBUGBlockFree((memHandle *) &pG->rsrcs.audioBuff, __FILE__, 519);
    sceSifFreeIopHeap((void *) pG->rsrcs.iopBuff);
    MemDEBUGBlockFree((memHandle *) &pG->rsrcs.zeroBuff, __FILE__, 521);
    sceSifFreeIopHeap((void *) pG->rsrcs.iopZeroBuff);
}

/*
================
loadModule
================
*/
void loadModule(char *moduleName)
{
    while (sceSifLoadModule(moduleName, 0, "") < 0) {
        printf("Cannot load '%s'\n", moduleName);
    }

    printf("Loaded IOP module '%s'\n", moduleName);
}

/*
================
memalign64
================
*/
void *memalign64(size_t size, char *desc)
{
    void *ret = NULL;

    MemDEBUGBlockAllocLoAlign(&ret, size, 64, __FILE__, 553);

    if (!ret) {
        printf("Cannot allocate %d bytes of EE memory for %s\n", size, desc);
        while (1) {
        }
    } else {
        printf("Allocated %7d bytes of  EE memory for %s\n", size, desc);
    }

    return ret;
}

/*
================
iopalloc
================
*/
int iopalloc(unsigned int size, char *desc)
{
    void *ret;

    ret = sceSifAllocIopHeap(size);
    if (!ret) {
        printf("Cannot allocate %d bytes of IOP memory for %s\n", size, desc);
        while (1) {
        }
    } else {
        printf("Allocated %7d bytes of IOP memory for %s\n", size, desc);
    }

    return ret;
}

/*
================
videoCallback
================
*/
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    int availSpace;
    int spill;

    availSpace = pG->demuxBuffPresent - pG->demuxBuffPast;
    if (availSpace < 0) {
        availSpace += pG->rsrcs.demuxBuffSize;
    }
    if (availSpace == 0 && pG->demuxBuffPresent == pG->demuxBuffFuture) {
        availSpace = pG->rsrcs.demuxBuffSize;
    }
    if (availSpace < cbstr->len) {
        return 0;
    }
    spill = pG->demuxBuffPast - pG->demuxBuff + cbstr->len - pG->rsrcs.demuxBuffSize;

    if (spill > 0) {
        memcpy((void *) (((int) pG->demuxBuffPast & 0xFFFFFFF) | 0x20000000), cbstr->data, cbstr->len - spill);
        memcpy((void *) (((int) pG->demuxBuff & 0xFFFFFFF) | 0x20000000), &cbstr->data[cbstr->len - spill], spill);

        pG->demuxBuffPast = pG->demuxBuff + spill;
    } else {
        memcpy((void *) (((int) pG->demuxBuffPast & 0xFFFFFFF) | 0x20000000), cbstr->data, cbstr->len);
        pG->demuxBuffPast += cbstr->len;
    }

    return 1;
}

/*
================
audioCallback
================
*/
int audioCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int spill;

    audioDecBeginPut(&pG->audioDec, &pd0, &d0, &pd1, &d1);

    cbstr->len -= 4;
    cbstr->data += 4;

    if (cbstr->len > d0 + d1) {
        return 0;
    }
    spill = cbstr->len - d0;

    if (spill > 0) {
        memcpy(pd0, cbstr->data, cbstr->len - spill);
        memcpy(pd1, &cbstr->data[cbstr->len - spill], spill);
    } else {
        memcpy(pd0, cbstr->data, cbstr->len);
    }

    audioDecEndPut(&pG->audioDec, cbstr->len);
    return 1;
}

/*
================
nodataCallback
================
*/
int nodataCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    int dmaSize;
    int availData;

    pG->demuxBuffPresent = pG->demuxBuffFuture;

    availData = pG->demuxBuffPast - pG->demuxBuffFuture;
    if (availData < 0) {
        availData += pG->rsrcs.demuxBuffSize;
    }
    while (availData < 0x1000) {
        if (!fillBuff(1)) {
            printf("End of stream presumed\n");
            availData += 15;
            break;
        }

        availData = pG->demuxBuffPast - pG->demuxBuffFuture;
        if (availData < 0) {
            availData += pG->rsrcs.demuxBuffSize;
        }
    }
    dmaSize = availData & ~0xF;
    if (dmaSize >= 0x1001) {
        dmaSize = 0x1000;
    }
    if (pG->demuxBuffPresent + dmaSize > pG->demuxBuff + pG->rsrcs.demuxBuffSize) {
        dmaSize = pG->demuxBuff + pG->rsrcs.demuxBuffSize - pG->demuxBuffPresent;
    }

    *(volatile int *) 0x1000B420 = dmaSize / 16;
    *(volatile int *) 0x1000B410 = (int) pG->demuxBuffPresent;
    *(volatile int *) 0x1000B400 = 257;

    pG->demuxBuffFuture = pG->demuxBuffPresent + dmaSize;

    if (pG->demuxBuffFuture >= pG->demuxBuff + pG->rsrcs.demuxBuffSize) {
        pG->demuxBuffFuture -= pG->rsrcs.demuxBuffSize;
    }
    return 1;
}

/*
================
backgroundCallback
================
*/
int backgroundCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    int dueTime;

    dueTime = *(volatile int *) 0x10000000 + pG->bgDuration;

    while ((unsigned int) *(volatile int *) 0x10000000 < dueTime) {
        fillBuff(0);
    }
    return 1;
}

/*
================
errorCallback
================
*/
int errorCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    sceMpegCbDataError *cberr;

    cberr = (sceMpegCbDataError *) cbstr;

    printf("MPEG decoding error: '%s'\n", cberr->errMessage);
    while (1) {
    }
    return 1;
}

/*
================
fillBuff
================
*/
int fillBuff(int blocking)
{
    sFMVPs2Class *pG = &gFMVPs2Var;
    char *startPos;
    int procBytes;

    if (pG->muxBuffFullness) {
        startPos = gMuxBuff + 0x4000 - pG->muxBuffFullness;
    } else {
        do {
            pG->muxBuffFullness = pG->fileRead(gMuxBuff, 0x4000);

            if (pG->muxBuffFullness == 0 && blocking == 0) {
                return 0;
            }
            if (blocking) {
                sceGsSyncV(0);
            }
        } while (pG->muxBuffFullness == 0);

        startPos = gMuxBuff;
    }

    procBytes = sceMpegDemuxPss(&pG->mp, startPos, pG->muxBuffFullness);
    pG->muxBuffFullness -= procBytes;

    return procBytes;
}
