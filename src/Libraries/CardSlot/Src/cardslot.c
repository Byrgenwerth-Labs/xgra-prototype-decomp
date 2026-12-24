// cardslot.c -- saved games and settings in the slots of a memory card

#include "common.h"
#include "maths/inc/maths.h"

static void CardSlotWaitTillReady(void);

sCardSlotClass gCardSlotVar;

/*
================
CardSlotInit
================
*/
void CardSlotInit(u32 configSize, u32 slotSize, u32 numSlots)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    u32 card;

    UASSERT(94, pCardSlotVar->bInitialised == FALSE);

    pCardSlotVar->bInitialised = true;

    pCardSlotVar->configSize = configSize;
    pCardSlotVar->slotSize = slotSize;
    pCardSlotVar->numSlots = numSlots;

    pCardSlotVar->cardSlotSize = slotSize * numSlots + configSize;

    for (card = 0; card < 2; card++) {
        pCardSlotVar->cardState[card] = MEMCARD_RESULT_NOT_READY;
    }

    pCardSlotVar->bCheckingCard = false;
    pCardSlotVar->cardToCheck = 0;

    pCardSlotVar->pSlotData = NULL;

    MemDEBUGBlockAllocLo((memHandle *) &pCardSlotVar->pSlotData, pCardSlotVar->cardSlotSize,
            __FILE__, 118);

    MemDEBUGBlockSet32(pCardSlotVar->pSlotData, 0, pCardSlotVar->cardSlotSize,
            __FILE__, 120);
}

/*
================
CardSlotTerm
================
*/
void CardSlotTerm(void)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;

    UASSERT(136, pCardSlotVar->bInitialised == TRUE);

    MemDEBUGBlockFree((memHandle *) &pCardSlotVar->pSlotData, __FILE__, 138);

    pCardSlotVar->bInitialised = false;
}

/*
================
ScriptFnCardSlotReset
================
*/
void ScriptFnCardSlotReset(sScriptParameters *pParams)
{
    UASSERT(155, pParams->numValidParams==0);

    CardSlotReset();
}

/*
================
CardSlotReset
================
*/
void CardSlotReset(void)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;

    UASSERT(165, pCardSlotVar->bInitialised == TRUE);

    MemDEBUGBlockSet32(pCardSlotVar->pSlotData, 0, pCardSlotVar->cardSlotSize,
            __FILE__, 167);
}

/*
================
ScriptFnCardSlotGetResult
================
*/
eMemCardResult ScriptFnCardSlotGetResult(sScriptParameters *pParams)
{
    UASSERT(180, pParams->numValidParams==0);

    return CardSlotGetResult();
}

/*
================
CardSlotGetResult
================
*/
eMemCardResult CardSlotGetResult(void)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    eMemCardResult result;

    if (MemCardGetResult(&result)) {
        return result;
    }

    return MEMCARD_RESULT_NOT_READY;
}

/*
================
ScriptFnCardSlotGetState
================
*/
eMemCardResult ScriptFnCardSlotGetState(sScriptParameters *pParams)
{
    u32 cardId;

    UASSERT(209, pParams->numValidParams==1);

    cardId = pParams->uParameters.scInt[0];

    return CardSlotGetState(cardId);
}

/*
================
CardSlotGetState
================
*/
eMemCardResult CardSlotGetState(u32 cardId)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    eMemCardResult result;

    UASSERT(223, pCardSlotVar->bInitialised == TRUE);

    if (pCardSlotVar->bCheckingCard) {
        if (MemCardGetResult(&result)) {
            pCardSlotVar->cardState[pCardSlotVar->cardToCheck] = result;

            pCardSlotVar->bCheckingCard = false;
            pCardSlotVar->cardToCheck = (pCardSlotVar->cardToCheck + 1) & 1;
        }
    }

    if (pCardSlotVar->bCheckingCard == false) {
        if (MemCardGetState(pCardSlotVar->cardToCheck, NULL)) {
            pCardSlotVar->bCheckingCard = true;
        } else {
            UASSERT(245, 0);
        }
    }

    return pCardSlotVar->cardState[cardId];
}

/*
================
ScriptFnCardSlotFindSavedGame
================
*/
eMemCardResult ScriptFnCardSlotFindSavedGame(sScriptParameters *pParams)
{
    u32 cardId = pParams->uParameters.scInt[0];

    UASSERT(263, pParams->numValidParams==1);

    return CardSlotFindSavedGame(cardId);
}

/*
================
CardSlotFindSavedGame
================
*/
eMemCardResult CardSlotFindSavedGame(u32 cardId)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;

    UASSERT(274, pCardSlotVar->bInitialised == TRUE);

    CardSlotWaitTillReady();

    if (MemCardSaveExists(cardId, NULL)) {
        return MEMCARD_RESULT_READY;
    }

    return MEMCARD_RESULT_FAILED;
}

/*
================
ScriptFnCardSlotCheckFreeSpace
================
*/
eMemCardResult ScriptFnCardSlotCheckFreeSpace(sScriptParameters *pParams)
{
    u32 cardId = pParams->uParameters.scInt[0];

    UASSERT(329, pParams->numValidParams==1);

    return CardSlotCheckFreeSpace(cardId);
}

/*
================
CardSlotCheckFreeSpace
================
*/
eMemCardResult CardSlotCheckFreeSpace(u32 cardId)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;

    UASSERT(340, pCardSlotVar->bInitialised == TRUE);

    return MEMCARD_RESULT_NOT_READY;
}

/*
================
ScriptFnCardSlotFormatCard
================
*/
eMemCardResult ScriptFnCardSlotFormatCard(sScriptParameters *pParams)
{
    u32 cardId = pParams->uParameters.scInt[0];

    UASSERT(361, pParams->numValidParams==1);

    return CardSlotFormatCard(cardId);
}

/*
================
CardSlotFormatCard
================
*/
eMemCardResult CardSlotFormatCard(u32 cardId)
{
    CardSlotWaitTillReady();

    if (MemCardFormat(cardId, NULL)) {
        return MEMCARD_RESULT_READY;
    }

    return MEMCARD_RESULT_FAILED;
}

/*
================
ScriptFnCardSlotGetSaveInfo
================
*/
eMemCardResult ScriptFnCardSlotGetSaveInfo(sScriptParameters *pParams)
{
    char *pSaveInfo;
    u32 slotNum;
    u32 cardId;

    UASSERT(395, pParams->numValidParams==3);

    cardId = pParams->uParameters.scInt[0];
    slotNum = pParams->uParameters.scInt[1];
    pSaveInfo = (char *) pParams->uParameters.scInt[2];

    return CardSlotGetSaveInfo(cardId, slotNum, pSaveInfo);
}

/*
================
CardSlotGetSaveInfo
================
*/
eMemCardResult CardSlotGetSaveInfo(u32 cardId, u32 slotNum, char *pSaveInfo)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    char *pSlotAddr;
    u32 slotOffset;

    UASSERT(412, pCardSlotVar->bInitialised == TRUE);

    UASSERT(415, slotNum < pCardSlotVar->numSlots);

    UASSERT(418, pSaveInfo != NULL);

    slotOffset = slotNum * pCardSlotVar->slotSize + pCardSlotVar->configSize;

    pSlotAddr = pCardSlotVar->pSlotData + slotOffset;

    memcpy(pSaveInfo, pSlotAddr, pCardSlotVar->slotSize);

    return MEMCARD_RESULT_READY;
}

/*
================
CardSlotGetSaveInfoPtr
================
*/
void *CardSlotGetSaveInfoPtr(u32 cardId, u32 slotNum, char *pSaveInfo)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    void *pSlotAddr;
    u32 slotOffset;

    UASSERT(440, pCardSlotVar->bInitialised == TRUE);

    UASSERT(443, slotNum < pCardSlotVar->numSlots);

    slotOffset = slotNum * pCardSlotVar->slotSize + pCardSlotVar->configSize;

    pSlotAddr = pCardSlotVar->pSlotData + slotOffset;

    return pSlotAddr;
}

/*
================
ScriptFnCardSlotSaveGame
================
*/
eMemCardResult ScriptFnCardSlotSaveGame(sScriptParameters *pParams)
{
    char *pGameData;
    u32 slotNum;
    u32 cardId;

    UASSERT(467, pParams->numValidParams==3);

    cardId = pParams->uParameters.scInt[0];
    slotNum = pParams->uParameters.scInt[1];
    pGameData = (char *) pParams->uParameters.scInt[2];

    return CardSlotSaveGame(cardId, slotNum, pGameData);
}

/*
================
CardSlotSaveGame
================
*/
eMemCardResult CardSlotSaveGame(u32 cardId, u32 slotNum, char *pGameData)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    sMemCardFileData *pFileData;
    char *pSlotAddr;
    u32 slotOffset;

    UASSERT(491, pCardSlotVar->bInitialised == TRUE);

    UASSERT(494, slotNum < pCardSlotVar->numSlots);

    UASSERT(496, pGameData != NULL);

    CardSlotWaitTillReady();

    slotOffset = slotNum * pCardSlotVar->slotSize + pCardSlotVar->configSize;

    pSlotAddr = pCardSlotVar->pSlotData + slotOffset;

    memcpy(pSlotAddr, pGameData, pCardSlotVar->slotSize);

    pFileData = &pCardSlotVar->fileData;

    pFileData->slotNo = cardId;
    pFileData->pGameData = pCardSlotVar->pSlotData;
    pFileData->dataSize = pCardSlotVar->cardSlotSize;

    if (MemCardFileSave((s32) pFileData, NULL)) {
        return MEMCARD_RESULT_READY;
    }

    return MEMCARD_RESULT_FAILED;
}

/*
================
ScriptFnCardSlotLoad
================
*/
eMemCardResult ScriptFnCardSlotLoad(sScriptParameters *pParams)
{
    u32 cardId;

    UASSERT(537, pParams->numValidParams==1);

    cardId = pParams->uParameters.scInt[0];

    return CardSlotLoad(cardId);
}

/*
================
CardSlotLoad
================
*/
eMemCardResult CardSlotLoad(u32 cardId)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    sMemCardFileData *pFileData;

    UASSERT(557, pCardSlotVar->bInitialised == TRUE);

    CardSlotWaitTillReady();

    pFileData = &pCardSlotVar->fileData;

    pFileData->slotNo = cardId;
    pFileData->pGameData = pCardSlotVar->pSlotData;
    pFileData->dataSize = pCardSlotVar->cardSlotSize;

    if (MemCardFileLoad((s32) pFileData, NULL)) {
        return MEMCARD_RESULT_READY;
    }

    return MEMCARD_RESULT_FAILED;
}

/*
================
ScriptFnCardSlotLoadGame
================
*/
eMemCardResult ScriptFnCardSlotLoadGame(sScriptParameters *pParams)
{
    char *pGameData;
    u32 slotNum;
    u32 cardId;

    UASSERT(589, pParams->numValidParams==3);

    cardId = pParams->uParameters.scInt[0];
    slotNum = pParams->uParameters.scInt[1];
    pGameData = (char *) pParams->uParameters.scInt[2];

    return CardSlotLoadGame(cardId, slotNum, pGameData);
}

/*
================
CardSlotLoadGame
================
*/
eMemCardResult CardSlotLoadGame(u32 cardId, u32 slotNum, char *pGameData)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    char *pSlotAddr;
    u32 slotOffset;

    UASSERT(612, pCardSlotVar->bInitialised == TRUE);

    UASSERT(615, slotNum < pCardSlotVar->numSlots);

    UASSERT(618, pGameData != NULL);

    slotOffset = slotNum * pCardSlotVar->slotSize + pCardSlotVar->configSize;

    pSlotAddr = pCardSlotVar->pSlotData + slotOffset;

    memcpy(pGameData, pSlotAddr, pCardSlotVar->slotSize);

    return MEMCARD_RESULT_READY;
}

/*
================
ScriptFnCardSlotSaveConfig
================
*/
eMemCardResult ScriptFnCardSlotSaveConfig(sScriptParameters *pParams)
{
    char *pConfigData;
    u32 cardId;

    UASSERT(644, pParams->numValidParams==2);

    cardId = pParams->uParameters.scInt[0];
    pConfigData = (char *) pParams->uParameters.scInt[1];

    return CardSlotSaveConfig(cardId, pConfigData);
}

/*
================
CardSlotSaveConfig
================
*/
eMemCardResult CardSlotSaveConfig(u32 cardId, char *pConfigData)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    sMemCardFileData *pFileData;
    char *pConfigAddr;

    UASSERT(666, pCardSlotVar->bInitialised == TRUE);

    UASSERT(668, pConfigData != NULL);

    CardSlotWaitTillReady();

    pConfigAddr = pCardSlotVar->pSlotData;

    memcpy(pConfigAddr, pConfigData, pCardSlotVar->configSize);

    pFileData = &pCardSlotVar->fileData;

    pFileData->slotNo = cardId;
    pFileData->pGameData = pCardSlotVar->pSlotData;
    pFileData->dataSize = pCardSlotVar->cardSlotSize;

    if (MemCardFileSave((s32) pFileData, NULL)) {
        return MEMCARD_RESULT_READY;
    }

    return MEMCARD_RESULT_FAILED;
}

/*
================
ScriptFnCardSlotLoadConfig
================
*/
eMemCardResult ScriptFnCardSlotLoadConfig(sScriptParameters *pParams)
{
    char *pConfigData;
    u32 cardId;

    UASSERT(707, pParams->numValidParams==2);

    cardId = pParams->uParameters.scInt[0];
    pConfigData = (char *) pParams->uParameters.scInt[1];

    return CardSlotLoadConfig(cardId, pConfigData);
}

/*
================
CardSlotLoadConfig
================
*/
eMemCardResult CardSlotLoadConfig(u32 cardId, char *pConfigData)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    char *pConfigAddr;

    UASSERT(729, pCardSlotVar->bInitialised == TRUE);

    UASSERT(731, pConfigData != NULL);

    pConfigAddr = pCardSlotVar->pSlotData;

    memcpy(pConfigData, pConfigAddr, pCardSlotVar->configSize);

    return MEMCARD_RESULT_READY;
}

/*
================
CardSlotWaitTillReady
================
*/
static void CardSlotWaitTillReady(void)
{
    sCardSlotClass *pCardSlotVar = &gCardSlotVar;
    eMemCardResult result;

    if (pCardSlotVar->bCheckingCard) {
        while (!MemCardGetResult(&result)) {
        }
        pCardSlotVar->bCheckingCard = false;
    }
}
