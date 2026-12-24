// frontend.c -- the front end: its data, its state and the functions its scripts call

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "Utility.h"

sFrontEndClass gFrontEndVar;

f32 feckZNear = 0.3f;

/*
================
FrontEndPreInit
================
*/
void FrontEndPreInit(char *pFeckDataResFilename)
{
    sFrontEndClass *pG = &gFrontEndVar;
    sFeckDataDAT *pRes = NULL;

    pG->pFeckDataDat = NULL;

    FrontEndChangeState(FE_STATE_NOT_LOADED);

    if (!ResLoad(pFeckDataResFilename, (void **) &pG->pFeckDataDat, 0xFFFFFFFF)) {
        UASSERTTEXT(119, 0, "ERROR! FrontEndInit requires a FeckData.DAT resource.\n");
    }

    memset(&pG->config, 0, sizeof(pG->config));
    memset(&pG->gameData, 0, sizeof(pG->gameData));

    FrontEndRegisterScriptFunctions();
}

/*
================
FrontEndTestMemCards
================
*/
void FrontEndTestMemCards(void)
{
    static eMemCardResult slotResult;
    s32 slot = 0;
}

/*
================
FrontEndInit
================
*/
void FrontEndInit(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERTTEXT(264, pG->bInitialised == FALSE, "FrontEndInit already initialised!");

    pG->bInitialised = true;

    pG->bReload = false;

    gGameMusicTrack = 0;

    FeckLibInit();

    MemCardInit();
    CardSlotInit(512, 1036, 5);

    ScriptSetGameVar(15, (u32) &gFrontEndVar.gameData);
    ScriptSetGameVar(16, (u32) &gFrontEndVar.saveInfoData);

    ScriptSetGameVar(85, 0);
    ScriptSetGameVar(82, 0);

    FrontEndTestMemCards();
}

/*
================
FrontEndLoad
================
*/
void FrontEndLoad(void)
{
    sFrontEndClass *pG = &gFrontEndVar;

    FeckLibResLoad(pG->pFeckDataDat->ppFekFilenames[pG->pFeckDataDat->activeFrontEnd]);

    FeckLibResSTCLoad(pG->pFeckDataDat->ppSTCFilenames[pG->pFeckDataDat->activeFrontEnd]);

    FrontEndChangeState(FE_STATE_LOADED);

    XG4DemoSetMusicVol(60);
    XG4DemoPlayMusicTrack(0);
}

/*
================
FrontEndTerm
================
*/
void FrontEndTerm(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERTTEXT(321, pG->bInitialised == TRUE, "FrontEndInit not initialised!");

    pG->bInitialised = false;

    DebugPrintf(0xDFFFFFFF, "Front End Term : Information\n");
    DebugPrintf(0xDFFFFFFF, "----------------------------\n\n");
    DebugPrintf(0xDFFFFFFF, "MusicGenre = %d\n", ScriptGetGameVar(6));
    DebugPrintf(0xDFFFFFFF, "NumBikes = %d\n", ScriptGetGameVar(1));
    DebugPrintf(0xDFFFFFFF, "DemoCharacter = %d\n", ScriptGetGameVar(3));
    DebugPrintf(0xDFFFFFFF, "DemoBikeNum = %d\n", ScriptGetGameVar(4));
    DebugPrintf(0xDFFFFFFF, "NumPlayers = %d\n", ScriptGetGameVar(2));

    XG4DemoStopMusic();

    gGameMusicTrack = ScriptGetGameVar(6);

    if (gGameMusicTrack == 1) {
        XG4DemoSetMusicVol(60);
    } else {
        XG4DemoSetMusicVol(100);
    }
    CardSlotTerm();
    MemCardTerm();

    FeckLibTerm();

    FrontEndChangeState(FE_STATE_NOT_LOADED);
}

/*
================
FrontEndChangeState
================
*/
void FrontEndChangeState(eFEState state)
{
    sFrontEndClass *pG = &gFrontEndVar;

    pG->state = state;
}

/*
================
FrontEndUpdate
================
*/
void FrontEndUpdate(sGameClass *pGameVar)
{
    sFrontEndClass *pG = &gFrontEndVar;

    if (pGameVar->gameState == GAME_STATE_FRONTEND) {
        if (pG->bInitialised == false) {
            FrontEndInit();
        }

        if (pG->state == FE_STATE_NOT_LOADED) {
            FrontEndLoad();

            FMVInit();

            FMVChDir("\\MOVIES\\PS2\\");
            FMVPlayBackground("talon.fmv");
        }

        if (pG->state == FE_STATE_LOADED) {
            s32 language;    // unused in the original as well: the debug info and the stack frame have it

            FMVPlayBackgroundUpdate();

            StringTableSetLanguage(ScriptGetGameVar(67));

            FeckLibProcess();

            if (pG->bReload) {
                FrontEndTerm();

                FMVTerm();

                FrontEndChangeState(FE_STATE_NOT_LOADED);
                GameChangeState(GAME_STATE_FRONTEND);
            } else {
                if (gFeckLibVar.bExit) {
                    FrontEndTerm();

                    FMVTerm();

                    FrontEndChangeState(FE_STATE_NOT_LOADED);

                    GameChangeState(GAME_STATE_PRERACE_LOADINTRO);

                    gAIDEBUG_BreakPoint = ScriptGetGameVar(73);
                }
            }
        }
    }
}

f32 gCamZ = 0.0f;

/*
================
FrontEndRender
================
*/
void FrontEndRender(void)
{
    sFrontEndClass *pG = &gFrontEndVar;

    if (pG->state == FE_STATE_LOADED) {
        FeckLibRender();
    }
}

/*
================
FrontEndUseRes
================
*/
u32 FrontEndUseRes(u32 fekIdx)
{
    u32 prevIdx = gFrontEndVar.pFeckDataDat->activeFrontEnd;

    gFrontEndVar.pFeckDataDat->activeFrontEnd = fekIdx;

    return prevIdx;
}

/*
================
FEGetBikeEvoNFO
================
*/
u8 FEGetBikeEvoNFO(eXGClass classNum, eXGTeam teamNum, bool bGetBikeModel)
{
    sFrontEndClass *pG = &gFrontEndVar;

    UASSERT(466, pG->pFeckDataDat);
    UASSERT(467, pG->pFeckDataDat->pTracksNFO);

    UASSERT(469, classNum >= XG_CLASS_OPEN);
    UASSERT(470, classNum < XG_CLASS_MAX);
    UASSERT(471, teamNum >= XG_TEAM_TERRANOVA);
    UASSERT(472, teamNum < XG_TEAM_MAX);

    if (bGetBikeModel) {
        return pG->pFeckDataDat->pBikeEvoNFO->bikeModel[classNum][teamNum];
    } else {
        return pG->pFeckDataDat->pBikeEvoNFO->bikeEvo[classNum][teamNum];
    }
}

/*
================
ScriptFnFEGetSaveInfo
================
*/
u32 ScriptFnFEGetSaveInfo(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    static char pFEScriptBuf[256];
    s32 cardId;
    s32 cardSlot;
    s32 infoCode;

    cardId = pParams->uParameters.scInt[0];
    cardSlot = pParams->uParameters.scInt[1];
    infoCode = pParams->uParameters.scInt[2];

    UASSERT(503, pParams->numValidParams==3);

    // the original jumps from here to the next statement: a switch without cases leaves that
    switch (infoCode) {
    }

    sprintf(pFEScriptBuf, "%d?%d?%d", cardId, cardSlot, infoCode);

    return (u32) pFEScriptBuf;
}

/*
================
ScriptFnFEPrepareSave
================
*/
void ScriptFnFEPrepareSave(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 bForSave;

    bForSave = pParams->uParameters.scInt[0];

    UASSERT(525, pParams->numValidParams==1);

    if (bForSave) {
        pG->gameData.unlockedClass = ScriptGetGameVar(82);
        pG->gameData.unlockedEvent = ScriptGetGameVar(83);
        pG->gameData.unlockedRace = ScriptGetGameVar(84);
        pG->gameData.currentClass = ScriptGetGameVar(85);
        pG->gameData.currentEvent = ScriptGetGameVar(86);
        pG->gameData.currentRace = ScriptGetGameVar(87);

        pG->gameData.currentEvent1 = ScriptGetGameVar(88);
        pG->gameData.currentEvent2 = ScriptGetGameVar(89);
        pG->gameData.currentEvent3 = ScriptGetGameVar(90);
        pG->gameData.currentEvent4 = ScriptGetGameVar(91);
    } else {
        ScriptSetGameVar(82, pG->gameData.unlockedClass);
        ScriptSetGameVar(83, pG->gameData.unlockedEvent);
        ScriptSetGameVar(84, pG->gameData.unlockedRace);
        ScriptSetGameVar(85, pG->gameData.currentClass);
        ScriptSetGameVar(86, pG->gameData.currentEvent);
        ScriptSetGameVar(87, pG->gameData.currentRace);

        ScriptSetGameVar(88, pG->gameData.currentEvent1);
        ScriptSetGameVar(89, pG->gameData.currentEvent2);
        ScriptSetGameVar(90, pG->gameData.currentEvent3);
        ScriptSetGameVar(91, pG->gameData.currentEvent4);
    }
}

/*
================
ScriptFnFEGetRiderStat
================
*/
s32 ScriptFnFEGetRiderStat(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 rider;
    s32 stat;

    rider = pParams->uParameters.scInt[0];
    stat = pParams->uParameters.scInt[1];

    UASSERT(565, pParams->numValidParams==2);

    UASSERT(567, (rider > -3) && (rider < NUM_RIDERS));
    UASSERT(568, (stat >= 0 ) && (stat < NUM_STATS));

    return pG->pFeckDataDat->pRiderStats->stats[rider][stat];
}

/*
================
ScriptFnFESetRiderStat
================
*/
void ScriptFnFESetRiderStat(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 rider;
    s32 stat;
    s32 value;

    rider = pParams->uParameters.scInt[0];
    stat = pParams->uParameters.scInt[1];
    value = pParams->uParameters.scInt[2];

    UASSERT(581, pParams->numValidParams==3);

    UASSERT(583, (rider > -3) && (rider < NUM_RIDERS));
    UASSERT(584, (stat >= 0 ) && (stat < NUM_STATS));
    UASSERT(585, (value > 0 ) && (value < 256));

    pG->pFeckDataDat->pRiderStats->stats[rider][stat] = value;
}

/*
================
ScriptFnFERenderAnim
================
*/
void ScriptFnFERenderAnim(sScriptParameters *pParams)
{
}

/*
================
FEGetTrackNFO
================
*/
u8 FEGetTrackNFO(s32 classNum, s32 eventNum, s32 raceNum, eNFOCodes NFOCode)
{
    sFrontEndClass *pG = &gFrontEndVar;
    sEventNFO *pEventNFO;
    sRaceNFO *pRaceNFO;
    u8 *pNFO;
    s32 i;
    s32 numRaces;

    UASSERT(672, pG->pFeckDataDat);
    UASSERT(673, pG->pFeckDataDat->pTracksNFO);

    UASSERT(675, classNum >= XG_CLASS_OPEN);
    UASSERT(676, classNum < XG_CLASS_MAX);
    UASSERT(677, eventNum >= 0);
    UASSERT(678, eventNum < pG->pFeckDataDat->pTracksNFO->numEvents[classNum]);

    UASSERT(680, raceNum >= 0);
    UASSERT(681, raceNum < pG->pFeckDataDat->pTracksNFO->pEvents[classNum]->numRaces);

    UASSERT(683, NFOCode >= 0);
    UASSERT(684, NFOCode < sizeof(sRaceNFO));

    pEventNFO = pG->pFeckDataDat->pTracksNFO->pEvents[classNum];
    numRaces = pEventNFO->numRaces;

    for (i = 0; i < eventNum; i++) {
        pEventNFO++;

        pEventNFO = (sEventNFO *) &pEventNFO[-1].raceNFO[numRaces];
    }

    pRaceNFO = &pEventNFO->raceNFO[raceNum];

    pNFO = (u8 *) ((int) pRaceNFO + NFOCode);

    return *pNFO;
}

/*
================
ScriptFnFEGetTrackNFO
================
*/
u32 ScriptFnFEGetTrackNFO(sScriptParameters *pParams)
{
    s32 classNum = pParams->uParameters.scInt[0];
    s32 eventNum = pParams->uParameters.scInt[1];
    s32 raceNum = pParams->uParameters.scInt[2];
    s32 NFOCode = pParams->uParameters.scInt[3];

    return FEGetTrackNFO(classNum, eventNum, raceNum, NFOCode);
}

/*
================
ScriptFnRaceLogicStartup
================
*/
void ScriptFnRaceLogicStartup(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 numBikes;
    s32 numHuman;
    s32 levelNo;
    s32 raceType;
    s32 raceSubType;

    numBikes = pParams->uParameters.scInt[0];
    numHuman = pParams->uParameters.scInt[1];
    levelNo = pParams->uParameters.scInt[2];
    raceType = pParams->uParameters.scInt[3];
    raceSubType = pParams->uParameters.scInt[4];

    RaceLogicStartup(numBikes, numHuman, levelNo, raceType, raceSubType);
}

/*
================
ScriptFnRaceLogicStartEvent
================
*/
void ScriptFnRaceLogicStartEvent(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 numBikes;
    s32 numHuman;
    s32 currentClass;
    s32 currentEvent;
    s32 currentRace;

    numBikes = pParams->uParameters.scInt[0];
    numHuman = pParams->uParameters.scInt[1];
    currentClass = pParams->uParameters.scInt[2];
    currentEvent = pParams->uParameters.scInt[3];
    currentRace = pParams->uParameters.scInt[4];

    RaceLogicStartEvent(numBikes, numHuman, currentClass, currentEvent, currentRace);
}

/*
================
ScriptFnGetTimeMS
================
*/
u32 ScriptFnGetTimeMS(sScriptParameters *pParams)
{
    u32 time = GetTimeMS();

    return time;
}

/*
================
FrontEndRegisterScriptFunctions
================
*/
void FrontEndRegisterScriptFunctions(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEGETSAVEINFO, ScriptFnFEGetSaveInfo);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEPREPARESAVE, ScriptFnFEPrepareSave);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEGETRIDERSTAT, ScriptFnFEGetRiderStat);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FESETRIDERSTAT, ScriptFnFESetRiderStat);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FERENDERANIM, ScriptFnFERenderAnim);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEGETTRACKNFO, ScriptFnFEGetTrackNFO);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_RACELOGICSTARTUP, ScriptFnRaceLogicStartup);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_RACELOGICSTARTEVENT, ScriptFnRaceLogicStartEvent);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_GETTIMEMS, ScriptFnGetTimeMS);
}
