// racelogic.c -- starts, restarts and ends races, and notes the lap times

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/Input.h"
#include "maths/inc/plane.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

/*
================
RaceLogicRestart
================
*/
void RaceLogicRestart(void)
{
    sCycle *pCycle;
    sMat33 mat;

    VControlInstancesTerm(gLevelVar.pLevelRes->pVControlInstances);
    VControlInstancesInit(gLevelVar.pLevelRes->pVControlInstances, gGameVar.gameTime / 1000.0f);
    VeffectTerm();
    ParticleSystemLevelTerm(NULL);
    ParticleSystemLevelInit(NULL, CameraGetMatrix(0), CameraGetPos(0));
    {
        u32 i;

        for (i = 0; i < gCycleVar.numCycles; i++) {
            pCycle = CycleGetCycle(i);
            XAIGetGridMat(i, &mat);
            PhysicsInitCycle(pCycle, XAIGetGridPos(i), &mat);
            ItemsCycleInit(&pCycle->items, i, pCycle->team);
            CycleStatusInit(pCycle);
        }

        gAIVar.aiGameStatus &= 0xFFFFFFFE;
        XAIRaceInit();

        CycleEnableCycles();

        DestructLevelTerm();
        DestructLevelInit();

        WeaponLev_Term(gLevelVar.pLevelRes->pWeaponInstances);
        WeaponLev_Init(gLevelVar.pLevelRes->pWeaponInstances);
    }

    gItemsVar.activateTime = gGameVar.gameTime / 1000.0f + 2000.0f;
}

/*
================
RaceLogicExit
================
*/
void RaceLogicExit(void)
{
    GameChangeState(GAME_STATE_LEVEL_TERM);
    XG4DemoStopMusic();
    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    FeckLibSetStartMenu(35);
}

/*
================
RaceLogicUpdate
================
*/
void RaceLogicUpdate(u32 gameTimeMS, u32 timeDeltaMS)
{
    s32 cycle;
    s32 numCycles;
    sCycle *pCycle;
    sTriggerData *pTriggers;
    sTriggerTestResult res;
    u32 time;
    s32 lap;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char text[20];    // unused as well

    pTriggers = gLevelVar.pLevelRes->pSplitTimeTriggers;
    if (!pTriggers) {
        return;
    }

    UASSERT(165, pTriggers->numTriggers == MAX_SPLITTIMES);

    numCycles = CycleGetNumCycles();

    for (cycle = 0; cycle < numCycles; cycle++) {
        pCycle = CycleGetCycle(cycle);

        TriggerRayTest(&res, &pTriggers->trigger[pCycle->raceInfo.nextSplit], &pCycle->raceInfo.lastPos, &pCycle->pos);
        Vec3_Copy(&pCycle->raceInfo.lastPos, &pCycle->pos);

        if (res.intersect) {
            if (res.tValue >= 0.0f && res.tValue <= 1.0f) {
                time = res.tValue * 1000.0f;
                time = gameTimeMS - (1000 - time) * timeDeltaMS / 1000;

                pCycle->raceInfo.lapTimes[pCycle->raceInfo.lap].splitTime[pCycle->raceInfo.nextSplit] = time;

                DebugPrintf(0xDFFFFFFF, "Bike %d passed split point %d @ %dMS\n", cycle, pCycle->raceInfo.nextSplit,
                        time);

                if (pCycle->raceInfo.nextSplit == 0) {
                    pCycle->raceInfo.lap++;
                }

                pCycle->raceInfo.nextSplit++;
                if (pCycle->raceInfo.nextSplit >= MAX_SPLITTIMES) {
                    pCycle->raceInfo.nextSplit = 0;
                }
            }
        }
    }
}

/*
================
RaceLogicStartEvent
================
*/
void RaceLogicStartEvent(s32 numBikes, s32 numHuman, s32 currentClass, s32 currentEvent, s32 currentRace)
{
    sRaceInfo *pRaceInfo;

    pRaceInfo = &gGameVar.raceInfo;

    pRaceInfo->maxHumanPlayers = numHuman;
    pRaceInfo->maxTotalPlayers = numBikes;

    pRaceInfo->classNo = currentClass;
    pRaceInfo->eventNo = currentEvent;
    pRaceInfo->raceNo = currentRace;

    pRaceInfo->levelNo = FEGetTrackNFO(currentClass, currentEvent, currentRace, NFO_TRACKNUM);
    pRaceInfo->numLaps = FEGetTrackNFO(currentClass, currentEvent, currentRace, NFO_NUMLAPS);
    pRaceInfo->raceType = RACE_TYPE_CAREER;
    pRaceInfo->raceSubType = CAREER_RACE_NORMAL;

    pRaceInfo->bAIPlayers = true;
    pRaceInfo->bGhostPlayers = false;
    pRaceInfo->bNoTurbo = false;

    pRaceInfo->bReplayAllowed = true;
    pRaceInfo->bRestartAllowed = true;

    GameChangeState(GAME_STATE_PRERACE_LOADINTRO);
}

/*
================
RaceLogicStartup
================
*/
void RaceLogicStartup(s32 numBikes, s32 numHuman, s32 levelNo, eRaceType raceType, eRaceSubType raceSubType)
{
    sRaceInfo *pRaceInfo;

    pRaceInfo = &gGameVar.raceInfo;

    pRaceInfo->classNo = 0;
    pRaceInfo->eventNo = 0;
    pRaceInfo->raceNo = 0;

    pRaceInfo->levelNo = levelNo;
    pRaceInfo->raceType = raceType;
    pRaceInfo->raceSubType = raceSubType;
    pRaceInfo->maxHumanPlayers = numHuman;
    pRaceInfo->maxTotalPlayers = numBikes;
    pRaceInfo->numLaps = 3;
    pRaceInfo->bAIPlayers = true;
    pRaceInfo->bNoTurbo = false;
    pRaceInfo->bGhostPlayers = false;
    pRaceInfo->bReplayAllowed = true;
    pRaceInfo->bRestartAllowed = true;

    GameChangeState(GAME_STATE_PRERACE_LOADINTRO);
}

/*
================
RaceLogicCheckEndCondition
================
*/
s32 RaceLogicCheckEndCondition(void)
{
    s32 numCycles;
    s32 cycle;
    sCycle *pCycle;
    s32 stillRacing;

    switch (gGameVar.raceInfo.raceType) {
    case RACE_TYPE_CAREER:
    case RACE_TYPE_ARCADE:
        numCycles = CycleGetNumCycles();
        stillRacing = 0;

        for (cycle = 0; cycle < numCycles; cycle++) {
            pCycle = CycleGetCycle(cycle);

            if (pCycle->pPlayer->playerType == PLAYER_HUMAN && pCycle->pPlayer->inputType == PLAYER_HUMAN) {
                if (pCycle->raceInfo.lap >= gGameVar.raceInfo.numLaps) {
                    pCycle->pPlayer->inputType = PLAYER_AI;
                } else {
                    stillRacing++;
                }
            }
        }

        if (stillRacing == 0) {
            GameChangeState(GAME_STATE_LEVEL_TERM);
        }
        break;
    case RACE_TYPE_TIMETRIAL:
        break;
    case RACE_TYPE_BOOST:
        break;
    case RACE_TYPE_DEATHMATCH:
        break;
    }

    return 0;
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;
