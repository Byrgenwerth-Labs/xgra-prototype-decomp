// fm.c -- reads files through one stream; only one can be open at a time

#include "common.h"

char *gpFMTypeString = "FM File";
sFMClass gFMVar;

/*
================
FMInit
================
*/
bool FMInit(u32 streamId)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(99, pFMVar->bInitialised != TRUE);

    pFMVar->bInitialised = true;

    pFMStreamInfo->streamId = streamId;
    pFMStreamInfo->bStreamOpen = false;

    return true;
}

/*
================
FMTerm
================
*/
void FMTerm(void)
{
    sFMClass *pFMVar = &gFMVar;

    UASSERT(127, pFMVar->bInitialised != FALSE);

    UASSERT(130, pFMVar->numOpen == 0);

    FMCloseAll();
}

/*
================
FMOpen
================
*/
bool FMOpen(sFMFile **ppFile, char *pFilename, eFMPermissions perms)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;
    s32 percentage;
    eStreamState state;

    strncpy(pFMVar->lastOpenFile, pFilename, 255);
    pFMVar->lastOpenFile[255] = '\0';
    printf("opening %s\n", pFilename);

    UASSERT(162, pFMVar->bInitialised == TRUE);

    UASSERT(165, pFilename != NULL);

    UASSERT(168, perms == FM_PERMISSION_READ_ONLY);

    UASSERT(171, pFMStreamInfo->bStreamOpen != TRUE);

    if (StreamOpenFile(pFMStreamInfo->streamId, pFilename) == -1) {
        UASSERTTEXT(175, 1==2, pFilename);
        return false;
    }

    state = StreamGetState(pFMStreamInfo->streamId, 1, &percentage);
    if (state) {
        printf("file state : %s\n", StreamGetStateName(state));

        UASSERTTEXT(187, 1==2, pFilename);
        return false;
    }

    pFMStreamInfo->length = StreamGetFileSize(pFMStreamInfo->streamId);
    if (pFMStreamInfo->length < 0) {    // never true: length is unsigned, so the compiler left the test out
        UASSERT(195, 1==2);
        return false;
    }

    pFMStreamInfo->offset = 0;

    pFMStreamInfo->bStreamOpen = true;

    return true;
}

/*
================
FMClose
================
*/
void FMClose(sFMFile **ppFile)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;
    u32 percentage;

    UASSERT(224, pFMVar->bInitialised == TRUE);

    UASSERT(227, pFMStreamInfo->bStreamOpen == TRUE);

    if (StreamCloseFile(pFMStreamInfo->streamId) == -1) {
        UASSERT(231, 1==2);
    }

    if (StreamGetState(pFMStreamInfo->streamId, 1, (s32 *) &percentage)) {
        UASSERT(236, 1==2);
    }

    pFMStreamInfo->bStreamOpen = false;
}

/*
================
FMCloseAll
================
*/
void FMCloseAll(void)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(260, pFMVar->bInitialised == TRUE);

    if (pFMStreamInfo->bStreamOpen == true) {
        FMClose(NULL);
    }
}

/*
================
FMRead
================
*/
bool FMRead(sFMFile *pFile, void *pBuffer, u32 bytesToRead)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;
    eStreamState state;

    UASSERT(286, pFMVar->bInitialised == TRUE);

    if (pFMStreamInfo->bStreamOpen != true) {
        printf("File read error - FM stream not open\n");
        printf("Filename: %s\n", pFMVar->lastOpenFile);
        printf("Possible cause - file does not exist\n");
    }

    UASSERT(297, pFMStreamInfo->bStreamOpen == TRUE);

    UASSERT(300, MEM_ALIGNED_128BIT(pBuffer));

    UASSERT(303, bytesToRead > 0);

    if (pFMStreamInfo->offset + bytesToRead > pFMStreamInfo->length + 16) {
        printf("File read error - read beyond end of file\n");
        printf("Filename: %s\n", pFMVar->lastOpenFile);
        printf("File size: %d, current position: %d, amount to read: %d\n", pFMStreamInfo->length,
                pFMStreamInfo->offset, bytesToRead);
    }

    UASSERT(314, (pFMStreamInfo->offset + bytesToRead) <= pFMStreamInfo->length + 16);

    if (StreamReadFile(pFMStreamInfo->streamId, pFMStreamInfo->offset, bytesToRead, pBuffer) == -1) {
        UASSERTTEXT(318, 1==2, pFMVar->lastOpenFile);
        return false;
    }

    state = StreamGetState(pFMStreamInfo->streamId, 1, NULL);
    if (state) {
        printf("file state : %s\n", StreamGetStateName(state));

        UASSERTTEXT(330, 1==2, pFMVar->lastOpenFile);
        return false;
    }

    return true;
}

/*
================
FMReadDirect
================
*/
bool FMReadDirect(sFMFile *pFile, void *pBuffer, u32 bytesToRead)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;
    u32 percentage;
    eStreamState state;

    UASSERT(356, pFMVar->bInitialised == TRUE);

    UASSERT(359, pFMStreamInfo->bStreamOpen == TRUE);

    UASSERT(362, pBuffer != NULL);

    UASSERT(365, MEM_ALIGNED_128BIT(pBuffer));

    UASSERT(368, bytesToRead > 0);

    UASSERT(371, (pFMStreamInfo->offset + bytesToRead) <= pFMStreamInfo->length);

    if (StreamReadFile(pFMStreamInfo->streamId, pFMStreamInfo->offset, bytesToRead, pBuffer) == -1) {
        UASSERTTEXT(375, 1==2, pFMVar->lastOpenFile);
        return false;
    }

    state = StreamGetState(pFMStreamInfo->streamId, 1, (s32 *) &percentage);
    if (state) {
        printf("file state : %s\n", StreamGetStateName(state));

        UASSERTTEXT(387, 1==2, pFMVar->lastOpenFile);
        return false;
    }

    return true;
}

/*
================
FMSeek
================
*/
bool FMSeek(sFMFile *pFile, s32 offset, eFMSeekMode seekMode)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(411, pFMVar->bInitialised == TRUE);

    UASSERT(414, pFMStreamInfo->bStreamOpen == TRUE);

    UASSERT(417, MEM_ALIGNED_32BIT(offset));

    switch (seekMode) {
    case FM_SEEK_MODE_FROM_START:
        if (offset > (int) pFMStreamInfo->length || offset < 0) {
            UASSERT(426, 0);
            return false;
        }
        pFMStreamInfo->offset = offset;
        break;
    case FM_SEEK_MODE_FROM_CURRENT:
        if (pFMStreamInfo->offset + offset > pFMStreamInfo->length) {
            UASSERT(436, 0);
            return false;
        }
        pFMStreamInfo->offset += offset;
        break;
    case FM_SEEK_MODE_FROM_END:
        if (offset > 0) {
            UASSERT(446, 0);
            return false;
        }
        pFMStreamInfo->offset = pFMStreamInfo->length + offset;
        break;
    default:
        UASSERT(454, 0);
        break;
    }
    return true;
}

/*
================
FMLength
================
*/
u32 FMLength(sFMFile *pFile)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo;

    pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(480, pFMVar->bInitialised == TRUE);

    UASSERT(483, pFMStreamInfo->bStreamOpen == TRUE);

    return pFMStreamInfo->length;
}

/*
================
FMOffset
================
*/
u32 FMOffset(sFMFile *pFile)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo;

    pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(506, pFMVar->bInitialised == TRUE);

    UASSERT(509, pFMStreamInfo->bStreamOpen == TRUE);

    return pFMStreamInfo->offset;
}

/*
================
FMExists
================
*/
bool FMExists(char *pFilename)
{
    sFMClass *pFMVar = &gFMVar;
    sFMStreamInfo *pFMStreamInfo;
    s32 percentage;

    pFMStreamInfo = &gFMVar.streamInfo;

    UASSERT(534, pFMVar->bInitialised == TRUE);

    UASSERT(537, pFilename != NULL);

    UASSERT(540, pFMStreamInfo->bStreamOpen != TRUE);

    if (StreamOpenFile(pFMStreamInfo->streamId, pFilename) == -1) {
        UASSERT(545, 1==2);
        return false;
    }

    if (StreamGetState(pFMStreamInfo->streamId, 1, &percentage)) {
        StreamCloseFile(pFMStreamInfo->streamId);
        return false;
    }

    if (StreamCloseFile(pFMStreamInfo->streamId) == -1) {
        UASSERT(557, 1==2);
    }

    if (StreamGetState(pFMStreamInfo->streamId, 1, &percentage)) {
        UASSERT(562, 1==2);
    }

    return true;
}
