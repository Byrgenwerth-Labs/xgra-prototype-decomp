// memcard_ps2.c -- memory cards: a thread that checks, formats, saves and loads (PS2)

#include "common.h"

static bool MemCardThreadInit(void);
static bool MemCardThreadTerm(void);
static bool MemCardGetCommandResult(eMemCardResult *pResult);
static void MemCardCreateIconHeader(sceMcIconSys *pIcon, sceVu0IVECTOR *pBgColor, sceVu0FVECTOR *pLightDir,
        sceVu0FVECTOR *pLightCol, sceVu0FVECTOR *pAmbient, char *title, u32 bgTrans, u16 lineBreakPos);
static void CardMarkAllRefreshNeeded(void);
static bool MemCardCreateDirectoryASync(s32 slotNo, char *dirName);
static bool MemCardChangeDirectoryASync(s32 slotNo, char *path, char *pwd);
static bool MemCardWaitASyncFuncResult(bool *result);
static bool MemCardWriteFileASync(u32 card, char *fileName, u32 numBytes, u8 *pData, bool *result);
static bool MemCardExistsFileASync(u32 card, char *fileName, bool *result, bool *exists);
static bool MemCardEraseFileASync(u32 card, char *fileName, bool *result);
static bool MemCardThread(void);

sMemCardSaveIconRes *gpMemCardSaveIconRes = NULL;
u32 *gpMemCardMCRResource = NULL;
sMemCardClass gMemCardVar;
sMemCardThread gMemCardThreadVar;
sMemCardLoadSaveInfo gMemCardLoadSaveVar;
sceMcIconSys gMemCardIcon;

/*
================
MemCardInit
================
*/
bool MemCardInit(void)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    u32 *pMemCardRes;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    bool bInited;

    bInited = false;

    UASSERT(184, pMemCardVar->bInitialised == FALSE);

    CardMarkAllRefreshNeeded();

    switch (sceMcInit()) {
    case 0:
        DebugPrintf(0x80000000, "Memory Cards Initialised Ok\n");
        pMemCardVar->bInitialised = true;
        bInited = true;
        break;
    case -101:
        DebugPrintf(0x80000000, "Memory Cards Initialisation Failed\n");
        break;
    case -120:
        DebugPrintf(0x80000000, "Version of mcserv.irx is old\n");
        break;
    case -121:
        DebugPrintf(0x80000000, "Version of mcman.irx is old\n");
        break;
    }

    if (bInited) {
        bInited = MemCardThreadInit();
    }

    ResLoad("MCARD.MCD", (void **) &gpMemCardMCRResource, 0xFFFFFFFF);

    gpMemCardSaveIconRes = (sMemCardSaveIconRes *) *gpMemCardMCRResource;

    return bInited;
}

/*
================
MemCardTerm
================
*/
void MemCardTerm(void)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;

    UASSERT(247, pMemCardVar->bInitialised == TRUE);

    if (gpMemCardSaveIconRes) {
        ResFree((void **) &gpMemCardMCRResource);
    }

    MemCardThreadTerm();

    DebugPrintf(0x80000000, "Memory Card System Terminated\n");

    pMemCardVar->bInitialised = false;
}

/*
================
MemCardThreadInit
================
*/
static bool MemCardThreadInit(void)
{
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERT(277, gMemCardThreadVar.bInitialised == FALSE);

    gMemCardThreadVar._result = MEMCARD_RESULT_INVALID;
    gMemCardThreadVar._command = MEMCARD_COMMAND_INVALID;
    gMemCardThreadVar._param = -1;

    DebugPrintf(0x80000000, "Memory Card Thread Initialised\n");

    gMemCardThreadVar.bInitialised = true;

    return true;
}

/*
================
MemCardThreadTerm
================
*/
static bool MemCardThreadTerm(void)
{
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERT(302, gMemCardThreadVar.bInitialised == TRUE);

    DebugPrintf(0x80000000, "Memory Card Thread Terminated\n");

    gMemCardThreadVar.bInitialised = false;

    return true;
}

/*
================
MemCardGenerateChecksum
================
*/
static u32 MemCardGenerateChecksum(u32 *pData, u32 size)
{
    u32 i;
    u32 loop;
    u32 checkSum;

    checkSum = 0;

    UASSERT(322, pData != NULL);

    UASSERT(325, size > 0);

    UASSERT(328, MEM_ALIGNED_32BIT(size));

    loop = size >> 2;

    for (i = 0; i < loop; i++) {
        checkSum ^= *pData;

        pData++;
    }

    return checkSum;
}

/*
================
MemCardSendCommandAsync
================
*/
static bool MemCardSendCommandAsync(eMemCardCommand command, s32 param)
{
    bool result;

    UASSERT(355, gMemCardThreadVar.bInitialised == TRUE);

    UASSERT(357, command>=MEMCARD_COMMAND_CHECK);

    UASSERT(359, gMemCardThreadVar._command==MEMCARD_COMMAND_INVALID);

    gMemCardThreadVar._command = command;
    gMemCardThreadVar._param = param;

    result = MemCardThread();

    if (result == false) {
        return false;
    }

    return true;
}

/*
================
MemCardSendCommand
================
*/
static eMemCardResult MemCardSendCommand(eMemCardCommand command, s32 param)
{
    eMemCardResult result;

    if (!MemCardSendCommandAsync(command, param)) {
        return MEMCARD_RESULT_BUSY;
    }

    for (;;) {
        if (MemCardGetCommandResult(&result)) {
            break;
        }
        sceGsSyncV(0);
    }

    return result;
}

/*
================
MemCardGetCommand
================
*/
static eMemCardCommand MemCardGetCommand(s32 *pParam)
{
    eMemCardCommand command;
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERT(412, gMemCardThreadVar.bInitialised == TRUE);

    UASSERT(414, pParam);

    if (gMemCardThreadVar._command == MEMCARD_COMMAND_INVALID) {
        UASSERT(418, 0);
    }

    command = gMemCardThreadVar._command;
    *pParam = gMemCardThreadVar._param;

    return command;
}

/*
================
MemCardGetResult
================
*/
bool MemCardGetResult(eMemCardResult *pResult)
{
    bool result;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(444, pMemCardVar->bInitialised == TRUE);

    UASSERT(447, gMemCardThreadVar.bInitialised == TRUE);

    if (MemCardGetCommandResult(pResult)) {
        return true;
    }

    return false;
}

/*
================
MemCardGetState
================
*/
bool MemCardGetState(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(477, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_CHECK, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_CHECK, param);
    }

    return result;
}

/*
================
MemCardSaveExists
================
*/
bool MemCardSaveExists(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(513, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_EXISTS, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_EXISTS, param);
    }

    return result;
}

/*
================
MemCardGetDirectory
================
*/
bool MemCardGetDirectory(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(547, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_GETDIR, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_GETDIR, param);
    }

    return result;
}

/*
================
MemCardFormat
================
*/
bool MemCardFormat(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(582, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_FORMAT, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_FORMAT, param);
    }

    return result;
}

/*
================
MemCardFileDelete
================
*/
bool MemCardFileDelete(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(618, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_DELETE, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_DELETE, param);
    }

    return result;
}

/*
================
MemCardFileSave
================
*/
bool MemCardFileSave(s32 param, eMemCardResult *pResult)
{
    bool result;
    sMemCardClass *pMemCardVar;

    pMemCardVar = &gMemCardVar;

    UASSERT(654, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_SAVE, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_SAVE, param);
    }

    return result;
}

/*
================
MemCardFileLoad
================
*/
bool MemCardFileLoad(s32 param, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    bool result;

    UASSERT(690, pMemCardVar->bInitialised == TRUE);

    if (pResult) {
        *pResult = MemCardSendCommand(MEMCARD_COMMAND_LOAD, param);
        return true;
    } else {
        result = MemCardSendCommandAsync(MEMCARD_COMMAND_LOAD, param);
    }

    return result;
}

/*
================
MemCardDoGetState
================
*/
static bool MemCardDoGetState(s32 slotNo)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 type;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s32 free;    // unused as well
    s32 formatted;    // unused as well
    s32 result;    // unused as well

    UASSERT(722, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (sceMcGetInfo(slotNo, 0, &gMemCardVar.card[slotNo].type, &gMemCardVar.card[slotNo].free,
            &gMemCardVar.card[slotNo].formatted)) {
        DebugPrintf(0x80000000, "sceMcGetInfo() function failed to register\n");

        return false;
    }

    return true;
}

/*
================
MemCardResultDoGetState
================
*/
static bool MemCardResultDoGetState(s32 slotNo, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 result;

    if (!sceMcSync(1, NULL, &result)) {
        return false;
    }

    switch (result) {
    case 0:
        break;
    case -1:
        pMemCardVar->card[slotNo].bRefreshNeeded = true;

        DebugPrintf(0x80000000, "Card %d Status - Changed to Formatted\n", slotNo);
        break;
    case -2:
        pMemCardVar->card[slotNo].bRefreshNeeded = true;

        DebugPrintf(0x80000000, "Card %d Status - Changed to UnFormatted\n", slotNo);
        break;
    default:
        pMemCardVar->card[slotNo].status = 7;
        *pResult = MEMCARD_RESULT_NO_CARD;

        return true;
    }

    switch (gMemCardVar.card[slotNo].type) {
        static s32 prevMsg = -1;

    case 1:
        if (prevMsg != 1) {
            DebugPrintf(0x80000000, "Card %d Type - 15 Block 128K\n", slotNo);
        }
        prevMsg = 1;

        pMemCardVar->card[slotNo].status = 7;
        *pResult = MEMCARD_RESULT_NO_CARD;
        break;
    case 2:
        if (gMemCardVar.card[slotNo].formatted) {
            if (prevMsg != 2) {
                DebugPrintf(0x80000000, "Card %d Type - PS2 8MB\t", slotNo);
                DebugPrintf(0x80000000, "Formatted \n");
            }
            prevMsg = 2;
            pMemCardVar->card[slotNo].status = MEMCARD_STATUS_NO_CARD;

            *pResult = MEMCARD_RESULT_READY;
        } else {
            if (prevMsg != 3) {
                DebugPrintf(0x80000000, "Card %d Type - PS2 8MB\t", slotNo);
                DebugPrintf(0x80000000, "Unformatted \n");
            }
            prevMsg = 3;
            pMemCardVar->card[slotNo].status = 3;

            *pResult = MEMCARD_RESULT_NOT_FORMATTED;
        }

        pMemCardVar->card[slotNo].freeClusters = gMemCardVar.card[slotNo].free;
        break;
    case 3:
        if (prevMsg != 4) {
            DebugPrintf(0x80000000, "Card %d Type - 15 Block Type Pocket Station\n", slotNo);
        }
        prevMsg = 4;
        pMemCardVar->card[slotNo].status = 7;

        *pResult = MEMCARD_RESULT_NO_CARD;
        break;
    default:
        if (prevMsg != 5) {
            DebugPrintf(0x80000000, "Card %d Type - Unknown\n", slotNo);
        }
        prevMsg = 5;
        pMemCardVar->card[slotNo].status = 7;

        *pResult = MEMCARD_RESULT_NO_CARD;
    }
    return true;
}

/*
================
MemCardDoSaveExists
================
*/
static bool MemCardDoSaveExists(s32 slotNo)
{
    char fileName[64];

    UASSERT(874, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    strcpy(fileName, "/");
    strcat(fileName, gpMemCardSaveIconRes->productCode);
    strcat(fileName, "/");
    strcat(fileName, gpMemCardSaveIconRes->productCode);

    if (sceMcOpen(slotNo, 0, fileName, 2)) {
        DebugPrintf(0x80000000, "sceMcOpen() failed to register");

        return false;
    }

    return true;
}

/*
================
MemCardResultDoSaveExists
================
*/
static bool MemCardResultDoSaveExists(s32 slotNo, eMemCardResult *pResult)
{
    s32 descriptor;
    u32 result;

    if (!sceMcSync(1, NULL, &descriptor)) {
        return false;
    }

    if (descriptor < 0) {
        *pResult = MEMCARD_RESULT_NOFILE;
    } else {
        sceMcClose(descriptor);

        sceMcSync(0, NULL, (int *) &result);

        *pResult = MEMCARD_RESULT_READY;
    }

    return true;
}

/*
================
MemCardDoFormat
================
*/
static bool MemCardDoFormat(s32 slotNo)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERT(932, pMemCardVar->bInitialised == TRUE);

    UASSERT(935, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (sceMcFormat(slotNo, 0)) {
        DebugPrintf(0x80000000, "sceMcFormat() function failed to register\n");

        return false;
    }

    return true;
}

/*
================
MemCardResultDoFormat
================
*/
static bool MemCardResultDoFormat(s32 slotNo, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 result;

    UASSERT(954, pMemCardVar->bInitialised == TRUE);

    UASSERT(956, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (!sceMcSync(1, NULL, &result)) {
        return false;
    }

    if (result == 0) {
        DebugPrintf(0x80000000, "Formatting of Card %d succesful\n", slotNo);
        pMemCardVar->card[slotNo].status = MEMCARD_STATUS_NO_CARD;
        *pResult = MEMCARD_RESULT_READY;
    } else {
        DebugPrintf(0x80000000, "Formatting of Card %d failed\n", slotNo);
        *pResult = MEMCARD_RESULT_FAILED;
    }

    return true;
}

/*
================
MemCardDoSaveFile
================
*/
static bool MemCardDoSaveFile(sMemCardFileData *pData)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    char fileName[64];

    UASSERT(995, pMemCardVar->bInitialised == TRUE);

    UASSERT(998, pData!=NULL);

    UASSERT(1001, (pData->slotNo >= 0) && (pData->slotNo < MEMCARD_MAX_CARDS));

    UASSERT(1004, pData->pGameData!=NULL);

    strcpy(fileName, "/");
    strcat(fileName, gpMemCardSaveIconRes->productCode);

    if (!MemCardChangeDirectoryASync(pData->slotNo, fileName, NULL)) {
        return false;
    }

    gMemCardLoadSaveVar.state = 0;

    return true;
}

/*
================
MemCardResultDoSaveFile
================
*/
static eMemCardResult MemCardResultDoSaveFile(sMemCardFileData *pData, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    sMemCardSaveIconData *pIconData;
    s32 descriptor;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u32 result;
    u32 exists;
    char directoryName[64];

    UASSERT(1042, (pData->slotNo >= 0) && (pData->slotNo < MEMCARD_MAX_CARDS));

    pIconData = gpMemCardSaveIconRes->pSaveIcons[0];

    switch (gMemCardLoadSaveVar.state) {
    case 0:
        if (!MemCardWaitASyncFuncResult((bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            if (pData->overwriteExistingSave) {
                *pResult = MEMCARD_RESULT_FAILED;
                return MEMCARD_RESULT_READY;
            } else {
                strcpy(directoryName, "/");
                strcat(directoryName, gpMemCardSaveIconRes->productCode);

                if (!MemCardCreateDirectoryASync(pData->slotNo, directoryName)) {
                    *pResult = MEMCARD_RESULT_FAILED;
                    return MEMCARD_RESULT_READY;
                }

                gMemCardLoadSaveVar.state = 1;
                return MEMCARD_RESULT_NOT_READY;
            }
        } else {
            if (pData->overwriteExistingSave) {
                gMemCardLoadSaveVar.state = 8;
                return MEMCARD_RESULT_NOT_READY;
            } else {
                gMemCardLoadSaveVar.subState = 7;
                gMemCardLoadSaveVar.state = 10;
                return MEMCARD_RESULT_NOT_READY;
            }
        }
        // fall through
    case 1:
        if (!MemCardWaitASyncFuncResult((bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            strcpy(directoryName, "/");
            strcat(directoryName, gpMemCardSaveIconRes->productCode);

            if (!MemCardChangeDirectoryASync(pData->slotNo, directoryName, NULL)) {
                *pResult = MEMCARD_RESULT_FAILED;
                return MEMCARD_RESULT_READY;
            } else {
                gMemCardLoadSaveVar.state = 2;
                return MEMCARD_RESULT_NOT_READY;
            }
        }
        // fall through
    case 2:
        if (!MemCardWaitASyncFuncResult((bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            gMemCardLoadSaveVar.state = 3;
            return MEMCARD_RESULT_NOT_READY;
        }
        // fall through
    case 3:
        MemCardCreateIconHeader(&gMemCardIcon, pIconData->pBgColor[0], pIconData->pLightDir[0],
                pIconData->pLightCols[0], pIconData->pAmbientCols, pIconData->pSaveNameString, pIconData->bgTransVal,
                pIconData->lineBreakPos);

        gMemCardLoadSaveVar.subState = 1;
        gMemCardLoadSaveVar.state = 4;

        return MEMCARD_RESULT_NOT_READY;
    case 4:
        if (!MemCardWriteFileASync(pData->slotNo, "icon.sys", 964, gMemCardIcon.Head, (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            gMemCardLoadSaveVar.subState = 1;
            gMemCardLoadSaveVar.state = 5;
            return MEMCARD_RESULT_NOT_READY;
        }
        // fall through
    case 5:
        if (!MemCardWriteFileASync(pData->slotNo, "ICON1.ICO", pIconData->iconSizes[0], pIconData->pIconData[0],
                (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            gMemCardLoadSaveVar.subState = 1;
            gMemCardLoadSaveVar.state = 6;
            return MEMCARD_RESULT_NOT_READY;
        }
        // fall through
    case 6:
        if (!MemCardWriteFileASync(pData->slotNo, "ICON2.ICO", pIconData->iconSizes[1], pIconData->pIconData[1],
                (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            gMemCardLoadSaveVar.subState = 1;
            gMemCardLoadSaveVar.state = 7;
            return MEMCARD_RESULT_NOT_READY;
        }
        // fall through
    case 7:
        if (!MemCardWriteFileASync(pData->slotNo, "ICON3.ICO", pIconData->iconSizes[2], pIconData->pIconData[2],
                (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        } else {
            gMemCardLoadSaveVar.state = 8;
            return MEMCARD_RESULT_NOT_READY;
        }
        // fall through
    case 8:
        {
            u32 checkSum;
            u8 *pCheckSumPos;
            u32 *pCheckSum;

            gMemCardLoadSaveVar.saveDataSize = pData->dataSize + 4;

            MemDEBUGBlockAllocLo((memHandle *) &gMemCardLoadSaveVar.pSaveData, gMemCardLoadSaveVar.saveDataSize,
                    __FILE__, 1291);
            memset(gMemCardLoadSaveVar.pSaveData, 0, gMemCardLoadSaveVar.saveDataSize);

            checkSum = MemCardGenerateChecksum((u32 *) pData->pGameData, pData->dataSize);

            memcpy(gMemCardLoadSaveVar.pSaveData, pData->pGameData, pData->dataSize);

            pCheckSumPos = gMemCardLoadSaveVar.pSaveData + pData->dataSize;

            pCheckSum = (u32 *) pCheckSumPos;

            *pCheckSum = checkSum;

            gMemCardLoadSaveVar.subState = 1;
            gMemCardLoadSaveVar.state = 9;

            return MEMCARD_RESULT_NOT_READY;
        }
    case 9:
        if (!MemCardWriteFileASync(pData->slotNo, gpMemCardSaveIconRes->productCode, gMemCardLoadSaveVar.saveDataSize,
                gMemCardLoadSaveVar.pSaveData, (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        MemDEBUGBlockFree((memHandle *) &gMemCardLoadSaveVar.pSaveData, __FILE__,
                1322);

        if (result == 0) {
            *pResult = MEMCARD_RESULT_FAILED;
        } else {
            *pResult = MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_READY;
    case 10:
        if (!MemCardExistsFileASync(pData->slotNo, "icon.sys", (bool *) &result, (bool *) &exists)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            if (exists == 1) {
                gMemCardLoadSaveVar.state = 11;
                gMemCardLoadSaveVar.subState = 9;
            } else {
                gMemCardLoadSaveVar.state = 12;
                gMemCardLoadSaveVar.subState = 7;
            }
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 11:
        if (!MemCardEraseFileASync(pData->slotNo, "icon.sys", (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            gMemCardLoadSaveVar.state = 12;
            gMemCardLoadSaveVar.subState = 7;
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 12:
        if (!MemCardExistsFileASync(pData->slotNo, "ICON1.ICO", (bool *) &result, (bool *) &exists)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            if (exists == 1) {
                gMemCardLoadSaveVar.state = 13;
                gMemCardLoadSaveVar.subState = 9;
            } else {
                gMemCardLoadSaveVar.state = 14;
                gMemCardLoadSaveVar.subState = 7;
            }
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 13:
        if (!MemCardEraseFileASync(pData->slotNo, "ICON1.ICO", (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            gMemCardLoadSaveVar.state = 14;
            gMemCardLoadSaveVar.subState = 7;
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 14:
        if (!MemCardExistsFileASync(pData->slotNo, "ICON2.ICO", (bool *) &result, (bool *) &exists)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            if (exists == 1) {
                gMemCardLoadSaveVar.state = 15;
                gMemCardLoadSaveVar.subState = 9;
            } else {
                gMemCardLoadSaveVar.state = 16;
                gMemCardLoadSaveVar.subState = 7;
            }
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 15:
        if (!MemCardEraseFileASync(pData->slotNo, "ICON2.ICO", (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            gMemCardLoadSaveVar.state = 16;
            gMemCardLoadSaveVar.subState = 7;
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 16:
        if (!MemCardExistsFileASync(pData->slotNo, "ICON3.ICO", (bool *) &result, (bool *) &exists)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            if (exists == 1) {
                gMemCardLoadSaveVar.state = 17;
                gMemCardLoadSaveVar.subState = 9;
            } else {
                gMemCardLoadSaveVar.state = 3;
            }
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    case 17:
        if (!MemCardEraseFileASync(pData->slotNo, "ICON3.ICO", (bool *) &result)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (result == 1) {
            gMemCardLoadSaveVar.state = 3;
        } else {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        return MEMCARD_RESULT_NOT_READY;
    }

    UASSERT(1563, 1==2);

    return MEMCARD_RESULT_NOT_READY;
}

/*
================
MemCardDoLoadFile
================
*/
static bool MemCardDoLoadFile(sMemCardFileData *pData)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    char fileName[64];

    UASSERT(1587, pMemCardVar->bInitialised == TRUE);

    UASSERT(1590, pData!=NULL);

    UASSERT(1593, (pData->slotNo >= 0) && (pData->slotNo < MEMCARD_MAX_CARDS));

    UASSERT(1596, pData->pGameData!=NULL);

    strcpy(fileName, "/");
    strcat(fileName, gpMemCardSaveIconRes->productCode);
    strcat(fileName, "/");
    strcat(fileName, gpMemCardSaveIconRes->productCode);

    if (sceMcOpen(pData->slotNo, 0, fileName, 1)) {
        return false;
    }

    gMemCardLoadSaveVar.state = 0;

    return true;
}

/*
================
MemCardResultDoLoadFile
================
*/
static eMemCardResult MemCardResultDoLoadFile(sMemCardFileData *pData, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 descriptor;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u32 result;    // unused as well

    UASSERT(1626, (pData->slotNo >= 0) && (pData->slotNo < MEMCARD_MAX_CARDS));

    switch (gMemCardLoadSaveVar.state) {
    case 0:
        if (!sceMcSync(1, NULL, &gMemCardLoadSaveVar.descriptor)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (gMemCardLoadSaveVar.descriptor < 0) {
            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        gMemCardLoadSaveVar.saveDataSize = pData->dataSize + 4;

        MemDEBUGBlockAllocLo((memHandle *) &gMemCardLoadSaveVar.pSaveData, gMemCardLoadSaveVar.saveDataSize,
                __FILE__, 1645);
        memset(gMemCardLoadSaveVar.pSaveData, 0, gMemCardLoadSaveVar.saveDataSize);

        if (sceMcRead(gMemCardLoadSaveVar.descriptor, gMemCardLoadSaveVar.pSaveData,
                gMemCardLoadSaveVar.saveDataSize)) {
            sceMcClose(gMemCardLoadSaveVar.descriptor);
            MemDEBUGBlockFree((memHandle *) &gMemCardLoadSaveVar.pSaveData,
                    __FILE__, 1651);

            *pResult = MEMCARD_RESULT_FAILED;
            return MEMCARD_RESULT_READY;
        }

        gMemCardLoadSaveVar.state = 1;

        return MEMCARD_RESULT_NOT_READY;
    case 1:
        if (!sceMcSync(1, NULL, (int *) &gMemCardLoadSaveVar.bytesRead)) {
            return MEMCARD_RESULT_NOT_READY;
        }

        if (sceMcClose(gMemCardLoadSaveVar.descriptor)) {
            *pResult = MEMCARD_RESULT_FAILED;
            MemDEBUGBlockFree((memHandle *) &gMemCardLoadSaveVar.pSaveData,
                    __FILE__, 1672);

            return MEMCARD_RESULT_READY;
        }

        gMemCardLoadSaveVar.state = 2;

        return MEMCARD_RESULT_NOT_READY;
    case 2:
        {
            u32 result;
            u32 checkSum;
            u8 *pCheckSumPos;
            u32 *pCheckSum;

            if (!sceMcSync(1, NULL, (int *) &result)) {
                return MEMCARD_RESULT_NOT_READY;
            }

            if (result || gMemCardLoadSaveVar.bytesRead != gMemCardLoadSaveVar.saveDataSize) {
                *pResult = MEMCARD_RESULT_FAILED;
                MemDEBUGBlockFree((memHandle *) &gMemCardLoadSaveVar.pSaveData,
                        __FILE__, 1697);

                return MEMCARD_RESULT_READY;
            }

            checkSum = MemCardGenerateChecksum((u32 *) gMemCardLoadSaveVar.pSaveData, pData->dataSize);

            pCheckSumPos = gMemCardLoadSaveVar.pSaveData + pData->dataSize;

            pCheckSum = (u32 *) pCheckSumPos;

            if (*pCheckSum == checkSum) {
                memcpy(pData->pGameData, gMemCardLoadSaveVar.pSaveData, pData->dataSize);
                *pResult = MEMCARD_RESULT_READY;
            } else {
                *pResult = MEMCARD_RESULT_FAILED;
            }

            MemDEBUGBlockFree((memHandle *) &gMemCardLoadSaveVar.pSaveData,
                    __FILE__, 1718);

            return MEMCARD_RESULT_READY;
        }
    }
    UASSERT(1724, 1==2);

    return MEMCARD_RESULT_NOT_READY;
}

/*
================
MemCardDoGetDirectory
================
*/
static bool MemCardDoGetDirectory(s32 slotNo)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;

    UASSERT(1748, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (sceMcGetDir(slotNo, 0, "", 0, 99, pMemCardVar->card[slotNo].dirTable)) {
        DebugPrintf(0x80000000, "Reading Directory Table Function for Card %d failed to register\n", slotNo);

        pMemCardVar->card[slotNo].entriesFound = 0;

        return false;
    }

    return true;
}

/*
================
MemCardResultDoGetDirectory
================
*/
static bool MemCardResultDoGetDirectory(s32 slotNo, eMemCardResult *pResult)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    s32 entriesFound;

    UASSERT(1770, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (!sceMcSync(1, NULL, &entriesFound)) {
        return false;
    }

    if (entriesFound >= 0) {
        DebugPrintf(0x80000000, "Reading Directory Table for Card %d successful\n", slotNo);

        pMemCardVar->card[slotNo].entriesFound = entriesFound;

        pMemCardVar->card[slotNo].bRefreshNeeded = false;

        *pResult = MEMCARD_RESULT_READY;
    } else {
        DebugPrintf(0x80000000, "Reading Directory Table for Card %d failed\n", slotNo);

        pMemCardVar->card[slotNo].entriesFound = 0;

        *pResult = MEMCARD_RESULT_FAILED;
    }

    return true;
}

/*
================
MemCardGetCommandResult
================
*/
static bool MemCardGetCommandResult(eMemCardResult *pResult)
{
    eMemCardCommand command;
    s32 param;
    bool result;

    UASSERT(1814, gMemCardThreadVar.bInitialised == TRUE);

    UASSERT(1816, pResult);

    command = MemCardGetCommand(&param);

    switch (command) {
    case MEMCARD_COMMAND_CHECK:
        result = MemCardResultDoGetState(param, pResult);
        break;
    case MEMCARD_COMMAND_EXISTS:
        result = MemCardResultDoSaveExists(param, pResult);
        break;
    case MEMCARD_COMMAND_GETDIR:
        result = MemCardResultDoGetDirectory(param, pResult);
        break;
    case MEMCARD_COMMAND_FORMAT:
        result = MemCardResultDoFormat(param, pResult);
        break;
    case MEMCARD_COMMAND_LOAD:
        result = MemCardResultDoLoadFile((sMemCardFileData *) param, pResult);
        break;
    case MEMCARD_COMMAND_SAVE:
        result = MemCardResultDoSaveFile((sMemCardFileData *) param, pResult);
        break;
    case MEMCARD_COMMAND_DELETE:
        break;
    default:
        UASSERT(1859, 0);
        break;
    }
    if (result) {
        gMemCardThreadVar._command = MEMCARD_COMMAND_INVALID;
        gMemCardThreadVar._param = -1;
    }

    return result;
}

/*
================
MemCardCreateIconHeader
================
*/
static void MemCardCreateIconHeader(sceMcIconSys *pIcon, sceVu0IVECTOR *pBgColor, sceVu0FVECTOR *pLightDir,
        sceVu0FVECTOR *pLightCol, sceVu0FVECTOR *pAmbient, char *title, u32 bgTrans, u16 lineBreakPos)
{
    memset(pIcon, 0, sizeof(*pIcon));

    strcpy((char *) pIcon, "PS2D");
    strncpy((char *) &pIcon->TitleName, title, 32);

    ASCIIStringToJIS(title, (u16 *) &pIcon->TitleName, 32);

    pIcon->OffsLF = lineBreakPos;
    pIcon->TransRate = bgTrans;

    memcpy(pIcon->BgColor, pBgColor, sizeof(pIcon->BgColor));
    memcpy(pIcon->LightDir, pLightDir, sizeof(pIcon->LightDir));
    memcpy(pIcon->LightColor, pLightCol, sizeof(pIcon->LightColor));
    memcpy(pIcon->Ambient, *pAmbient, sizeof(pIcon->Ambient));

    strcpy((char *) &pIcon->FnameView, "ICON1.ICO");
    strcpy((char *) &pIcon->FnameCopy, "ICON2.ICO");
    strcpy((char *) &pIcon->FnameDel, "ICON3.ICO");
}

/*
================
MemCardFileExists
================
*/
static bool MemCardFileExists(s32 slotNo, char *fileName)
{
    s32 descriptor;
    u32 result;

    UASSERT(1934, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (sceMcOpen(slotNo, 0, fileName, 2)) {
        DebugPrintf(0x80000000, "sceMcOpen() failed to register");

        return false;
    }

    sceMcSync(0, NULL, &descriptor);

    if (descriptor < 0) {
        return false;
    }

    sceMcClose(descriptor);

    sceMcSync(0, NULL, (int *) &result);

    return result == 0;
}

/*
================
MemCardFileErase
================
*/
static bool MemCardFileErase(s32 slotNo, char *fileName)
{
    u32 result;

    UASSERT(1973, (slotNo >= 0) && (slotNo < MEMCARD_MAX_CARDS));

    if (sceMcDelete(slotNo, 0, fileName)) {
        DebugPrintf(0x80000000, "sceMcDelete() failed to register");

        return false;
    }

    sceMcSync(0, NULL, (int *) &result);

    return result == 0;
}

/*
================
CardMarkAllRefreshNeeded
================
*/
static void CardMarkAllRefreshNeeded(void)
{
    sMemCardClass *pMemCardVar = &gMemCardVar;
    u32 i;

    for (i = 0; i < 2; i++) {
        pMemCardVar->card[i].bRefreshNeeded = true;
    }
}

/*
================
MemCardCreateDirectoryASync
================
*/
static bool MemCardCreateDirectoryASync(s32 slotNo, char *dirName)
{
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (sceMcMkdir(slotNo, 0, dirName)) {
        DebugPrintf(0x80000000, "sceMcMkdir() failed to register\n");

        return false;
    }

    return true;
}

/*
================
MemCardChangeDirectoryASync
================
*/
static bool MemCardChangeDirectoryASync(s32 slotNo, char *path, char *pwd)
{
    s32 result;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (sceMcChdir(slotNo, 0, path, pwd)) {
        DebugPrintf(0x80000000, "Changing to Directory %s on Card %d failed\n", path, slotNo);

        return false;
    }

    return true;
}

/*
================
MemCardWaitASyncFuncResult
================
*/
static bool MemCardWaitASyncFuncResult(bool *result)
{
    s32 result1;

    if (!sceMcSync(1, NULL, &result1)) {
        return false;
    }

    *result = result1 == 0;

    return true;
}

/*
================
MemCardOpenFileASync
================
*/
static bool MemCardOpenFileASync(u32 card, char *fileName, u32 flags)
{
    if (sceMcOpen(card, 0, fileName, flags)) {
        return false;
    }

    return true;
}

/*
================
MemCardWaitASyncOpenResult
================
*/
static bool MemCardWaitASyncOpenResult(bool *result)
{
    s32 fileHandle;

    if (!sceMcSync(1, NULL, &fileHandle)) {
        return false;
    }

    if (fileHandle < 0) {
        *result = false;
    } else {
        gMemCardLoadSaveVar.descriptor = fileHandle;
        *result = true;
    }

    return true;
}

/*
================
MemCardWriteDataASync
================
*/
static bool MemCardWriteDataASync(u32 card, char *fileName, u32 numBytes, u8 *pData)
{
    if (sceMcWrite(gMemCardLoadSaveVar.descriptor, pData, numBytes)) {
        return false;
    }

    return true;
}

/*
================
MemCardWaitASyncWriteResult
================
*/
static bool MemCardWaitASyncWriteResult(bool *result)
{
    s32 bytesWritten;

    if (!sceMcSync(1, NULL, &bytesWritten)) {
        return false;
    }

    if (bytesWritten < 0) {
        *result = false;
    } else {
        gMemCardLoadSaveVar.bytesWritten = bytesWritten;
        *result = true;
    }

    return true;
}

/*
================
MemCardCloseFileASync
================
*/
static bool MemCardCloseFileASync(void)
{
    if (sceMcClose(gMemCardLoadSaveVar.descriptor)) {
        return false;
    }

    return true;
}

/*
================
MemCardFileExistsASync
================
*/
static bool MemCardFileExistsASync(u32 card, char *fileName)
{
    if (sceMcOpen(card, 0, fileName, 2)) {
        return false;
    }

    return true;
}

/*
================
MemCardWaitASyncExistResult
================
*/
static bool MemCardWaitASyncExistResult(bool *result)
{
    s32 fileHandle;

    if (!sceMcSync(1, NULL, &fileHandle)) {
        return false;
    }

    if (fileHandle < 0) {
        *result = false;
    } else {
        gMemCardLoadSaveVar.descriptor = fileHandle;
        *result = true;
    }

    return true;
}

/*
================
MemCardFileEraseASync
================
*/
static bool MemCardFileEraseASync(u32 card, char *fileName)
{
    if (sceMcDelete(card, 0, fileName)) {
        return false;
    }

    return true;
}

/*
================
MemCardWriteFileASync
================
*/
static bool MemCardWriteFileASync(u32 card, char *fileName, u32 numBytes, u8 *pData, bool *result)
{
    bool retVal;

    retVal = false;

    switch (gMemCardLoadSaveVar.subState) {
    case 1:
        if (!MemCardOpenFileASync(card, fileName, 515)) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 2;
            retVal = false;
        }

        break;
    case 2:
        if (!MemCardWaitASyncOpenResult(result)) {
            retVal = false;
        } else {
            if (*result == true) {
                gMemCardLoadSaveVar.subState = 3;
                retVal = false;
            } else {
                retVal = true;
            }
        }

        break;
    case 3:
        if (!MemCardWriteDataASync(card, fileName, numBytes, pData)) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 4;
            retVal = false;
        }

        break;
    case 4:
        if (!MemCardWaitASyncWriteResult(result)) {
            retVal = false;
        } else {
            if (*result == true && gMemCardLoadSaveVar.bytesWritten == numBytes) {
                gMemCardLoadSaveVar.subState = 5;
                retVal = false;
            } else {
                *result = false;
                retVal = true;
            }
        }

        break;
    case 5:
        if (!MemCardCloseFileASync()) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 6;
            retVal = false;
        }

        break;
    case 6:
        if (!MemCardWaitASyncFuncResult(result)) {
            retVal = false;
        } else {
            gMemCardLoadSaveVar.subState = 0;
            retVal = true;
        }

        break;
    case 0:
        UASSERT(2320, 1==2);
    }

    return retVal;
}

/*
================
MemCardExistsFileASync
================
*/
static bool MemCardExistsFileASync(u32 card, char *fileName, bool *result, bool *exists)
{
    bool retVal;

    retVal = false;

    switch (gMemCardLoadSaveVar.subState) {
    case 7:
        if (!MemCardFileExistsASync(card, fileName)) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 8;
            retVal = false;
        }

        break;
    case 8:
        if (!MemCardWaitASyncExistResult(result)) {
            retVal = false;
        } else {
            if (*result == true) {
                gMemCardLoadSaveVar.subState = 5;
                retVal = false;
            } else {
                retVal = true;
                *result = true;
                *exists = false;
            }
        }

        break;
    case 5:
        if (!MemCardCloseFileASync()) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 6;
            retVal = false;
        }

        break;
    case 6:
        if (!MemCardWaitASyncFuncResult(result)) {
            retVal = false;
        } else {
            gMemCardLoadSaveVar.subState = 0;
            *exists = true;
            retVal = true;
        }

        break;
    case 0:
        UASSERT(2411, 1==2);
    }

    return retVal;
}

/*
================
MemCardEraseFileASync
================
*/
static bool MemCardEraseFileASync(u32 card, char *fileName, bool *result)
{
    bool retVal;

    retVal = false;

    switch (gMemCardLoadSaveVar.subState) {
    case 9:
        if (!MemCardFileEraseASync(card, fileName)) {
            *result = false;
            retVal = true;
        } else {
            gMemCardLoadSaveVar.subState = 10;
            retVal = false;
        }

        break;
    case 10:
        if (!MemCardWaitASyncFuncResult(result)) {
            retVal = false;
        } else {
            gMemCardLoadSaveVar.subState = 0;
            retVal = true;
        }

        break;
    case 0:
        UASSERT(2461, 1==2);
    }

    return retVal;
}

/*
================
MemCardThread
================
*/
static bool MemCardThread(void)
{
    eMemCardCommand command;
    bool result;
    s32 param;

    command = MemCardGetCommand(&param);

    switch (command) {
    case MEMCARD_COMMAND_CHECK:
        result = MemCardDoGetState(param);
        break;
    case MEMCARD_COMMAND_EXISTS:
        result = MemCardDoSaveExists(param);
        break;
    case MEMCARD_COMMAND_GETDIR:
        result = MemCardDoGetDirectory(param);
        break;
    case MEMCARD_COMMAND_FORMAT:
        result = MemCardDoFormat(param);
        break;
    case MEMCARD_COMMAND_LOAD:
        result = MemCardDoLoadFile((sMemCardFileData *) param);
        break;
    case MEMCARD_COMMAND_SAVE:
        result = MemCardDoSaveFile((sMemCardFileData *) param);
        break;
    case MEMCARD_COMMAND_DELETE:
        break;
    default:
        UASSERT(2524, 0);
        break;
    }
    return true;
}
