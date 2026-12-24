// game.c -- the game's states, defaults, clock and pause

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

sGameClass gGameVar;
sLevelViewer gLevelViewer;
u8 gAIDEBUG_BreakPoint;
sBoidWorld gBoids;
s32 gGameMusicTrack = 1;

/*
================
GameUpdateState
================
*/
static void GameUpdateState(sGameClass *pGameVar)
{
    if (pGameVar->newgameState) {
        pGameVar->gameState = pGameVar->newgameState;
        *(eGameState *) &pGameVar->newgameState = GAME_STATE_NULL;

        DebugPrintf(0xDFFFFFFF, "Changed to state %s\n", GameGetStateName(pGameVar->gameState));
    }
}

/*
================
GameDefaultsInit
================
*/
void GameDefaultsInit(void)
{
    sRaceInfo *pRaceInfo;

    GameChangeState(GAME_STATE_FRONTEND);

    GameUpdateState(&gGameVar);

    pRaceInfo = &gGameVar.raceInfo;
    pRaceInfo->levelNo = 1;
    pRaceInfo->raceType = RACE_TYPE_CAREER;
    pRaceInfo->raceSubType = CAREER_RACE_NORMAL;

    pRaceInfo->classNo = 0;
    pRaceInfo->eventNo = 0;
    pRaceInfo->raceNo = 0;

    pRaceInfo->maxHumanPlayers = 1;
    pRaceInfo->maxTotalPlayers = 4;
    pRaceInfo->numLaps = 3;
    pRaceInfo->bAIPlayers = true;
    pRaceInfo->bNoTurbo = false;
    pRaceInfo->bGhostPlayers = false;
    pRaceInfo->bReplayAllowed = true;
    pRaceInfo->bRestartAllowed = true;

    FeckLibPreInit();
    FrontEndPreInit("FeckData.DAT");
}

/*
================
GameUpdateSysTime
================
*/
static void GameUpdateSysTime(sGameClass *pGameVar)
{
    u32 elapsedTime;

    if (gGameVar.sysTime == 0) {
        gGameVar.sysTime = GetTimeUS() - 16675;
    }

    elapsedTime = (GetTimeUS() - pGameVar->sysTime);
    pGameVar->numFramesElapsed = elapsedTime / 16675;

    pGameVar->sysTime += pGameVar->numFramesElapsed * 16675;

    if (pGameVar->numFramesElapsed < 4) {
        pGameVar->numFramesToProcess = pGameVar->numFramesElapsed;
    } else if (pGameVar->numFramesElapsed < 20) {
        pGameVar->numFramesToProcess = 4;
    } else {
        pGameVar->numFramesToProcess = 1;
    }
    if (gGameVar.b1TickPerFrame) {
        pGameVar->numFramesToProcess = 1;
    }
}

/*
================
GameGetGameTime
================
*/
u64 GameGetGameTime(void)
{
    UASSERT(209, gGameVar.gameState==GAME_STATE_RACE);
    return gGameVar.gameTime;
}

/*
================
GamePauseRace
================
*/
void GamePauseRace(bool bPause)
{
    UASSERT(215, gGameVar.gameState==GAME_STATE_RACE);
    gGameVar.bRacePaused = bPause;
}

/*
================
GameIsRacePaused
================
*/
bool GameIsRacePaused(void)
{
    return gGameVar.bRacePaused;
}

/*
================
GameGetSysTime
================
*/
u64 GameGetSysTime(void)
{
    return gGameVar.sysTime;
}

/*
================
GameGetStateName
================
*/
char *GameGetStateName(eGameState state)
{
    switch (state) {
    case GAME_STATE_NULL:
        return "GAME_STATE_NULL";
    case GAME_STATE_DEBUG_FRONTEND:
        return "GAME_STATE_DEBUG_FRONTEND";
    case GAME_STATE_FRONTEND:
        return "GAME_STATE_FRONTEND";
    case GAME_STATE_PRERACE_LOADINTRO:
        return "GAME_STATE_PRERACE_LOADINTRO";
    case GAME_STATE_RACEINTRO_LOADLEVEL:
        return "GAME_STATE_RACEINTRO_LOADLEVEL";
    case GAME_STATE_RACE:
        return "GAME_STATE_RACE";
    case GAME_STATE_LEVEL_TERM:
        return "GAME_STATE_LEVEL_TERM";
    }
    UASSERT(241, 0);
    return NULL;
}

/*
================
GameGetSubStateName
================
*/
char *GameGetSubStateName(eGameSubState substate)
{
    switch (substate) {
    case GAME_SUBSTATE_NONE:
        return "GAME_SUBSTATE_NONE";
    case GAME_SUBSTATE_COUNTDOWN:
        return "GAME_SUBSTATE_COUNTDOWN";
    case GAME_SUBSTATE_RACING:
        return "GAME_SUBSTATE_RACING";
    case GAME_SUBSTATE_RESULTS:
        return "GAME_SUBSTATE_RESULTS";
    }
    UASSERT(256, 0);
    return NULL;
}

/*
================
GameRaceUpdate
================
*/
static void GameRaceUpdate(sGameClass *pGameVar)
{
    u32 elapsedTime;
    u32 timeDelta;
    int tick;
    int numTicks;
    float vfxTimeDelta;

    if (pGameVar->gameState != GAME_STATE_RACE) {
        return;
    }
    if (pGameVar->bRacePaused == false) {
        elapsedTime = pGameVar->numFramesToProcess * 16675;

        RandomDEBUGLock("X:/Dev/XG4/CODE/MAIN/src/game.c", 284);

        numTicks = pGameVar->numFramesToProcess * 2;

        timeDelta = 8337;
        for (tick = 0; tick < numTicks; tick++) {
            pGameVar->gameTime += timeDelta;

            CycleUpdateCycles(timeDelta);
            XG4CameraGameloopUpdate(timeDelta);
            XAIGameloopUpdate(timeDelta);
            PickupProcessAll(pGameVar->gameTime);
            DestructProcess((unsigned int) (pGameVar->gameTime / 1000.0f));
            VptControlAll(pGameVar->gameTime / 1000.0f);
            VControlUpdate(pGameVar->gameTime / 1000.0f);
            RaceLogicUpdate((int) (pGameVar->gameTime / 1000), timeDelta / 1000);
            WeaponUpdate(pGameVar->gameTime / 1000.0f);

            RaceLogicCheckEndCondition();
        }

        RandomDEBUGUnlock("X:/Dev/XG4/CODE/MAIN/src/game.c", 314);

        vfxTimeDelta = elapsedTime / 1000000.0f;
        ParticleSystemUpdate(vfxTimeDelta);
        VeffectUpdate(vfxTimeDelta);
    }
}

/*
================
GameLoadCoreRes
================
*/
static bool GameLoadCoreRes(void)
{
    bool bLoaded;

    bLoaded = ResLoad("XG4Core.cor", (void **) &gGameVar.pCoreRes, 7);

    if (gGameVar.pCoreRes->numLevels != 4) {
        DebugPrintf(0xDFFFFFFF, "\n**** ERROR **** **** ERROR **** **** ERROR ****\n");
        DebugPrintf(0xDFFFFFFF, "**** ERROR ****   XG4Core.Cor   **** ERROR ****\n");
        DebugPrintf(0xDFFFFFFF, "**** ERROR **** **** ERROR **** **** ERROR ****\n\n");

        if (bLoaded) {
            ResFree((void **) &gGameVar.pCoreRes);
        }
        return false;
    }

    return true;
}

/*
================
GameLoop
================
*/
s32 GameLoop(void)
{
    bool bDemoLoadingScreen = true;
    sGameClass *pGameVar = &gGameVar;

    DebugInfoInit();

    if (GameLoadCoreRes()) {
        ControlsInit(gGameVar.pCoreRes->pControlsInfo);
        PhysicsInit(gGameVar.pCoreRes->pPhysicsParameters);
        ItemsInit(gGameVar.pCoreRes->pItemsList);
    }

    DebugFrontEndActivate();

    XScissor(0, 0, XGetInteger(X_INTEGER_WIDTH), XGetInteger(X_INTEGER_HEIGHT));
    XClearColor(0, 0, 0, 0);
    XClear(3);

    while (1) {
        DynLightingFrameUpdate();

        GameUpdateSysTime(pGameVar);

        GameUpdateState(pGameVar);

        InputPadUpdateState();

        DemoPauseUpdate();

        LevelUpdate(pGameVar);
        GameRaceUpdate(pGameVar);
        FrontEndUpdate(pGameVar);
        WorldRenderUpdate(pGameVar);
        HudUpdate(pGameVar);

        WorldSplineAnimUpdateProcess(pGameVar);

        XScissor(0, 0, XGetInteger(X_INTEGER_WIDTH), XGetInteger(X_INTEGER_HEIGHT));
        XClearColor(0, 0, 0, 0);

        if (pGameVar->gameState != GAME_STATE_FRONTEND) {
            XClear(3);
        }

        DebugInfoGameTick();

        if (pGameVar->gameState == GAME_STATE_RACE) {
            UASSERT(430, gLevelVar.pLevelRes!=NULL);

            DestructRender(pGameVar);

            PickupDisplayAll();

            VeffectRender();
            VeffectRenderParticleSystems();
            WeaponRender();

            DestructRender(pGameVar);
            WorldBoidsUpdateAll(0.005f);
            WorldShadowProcess(pGameVar);
            WorldRenderRender(pGameVar, gLevelVar.pLevelRes->pWorld);

            VptRenderAll();
            VeffectRenderAll();

            HudRender();

            DemoPauseRender();

            DebugInfoRender();

            SoundUpdate(gGameVar.bRacePaused);
        } else {
            if (pGameVar->gameState == GAME_STATE_PRERACE_LOADINTRO) {
                if (bDemoLoadingScreen) {
                    DebugDemoLoadingScreen(NULL);
                } else {
                    XClearColor(16, 16, 80, 0);
                    XClear(3);
                    FontSetDefaults();
                    FontSetResidentFont(1);
                    FontPrintf(0.0f, 0.0f, true, "Pre-Race Screen");
                    FontSetResidentFont(0);
                    FontPrintf(0.0f, 20.0f, true, "(Frontend race information screen)");
                    FontPrintf(0.0f, 160.0f, true, "GAME STATE PRERACE LOADINTRO");
                    FontPrintf(0.0f, 180.0f, true, "(Streaming in bikes & level %d intro SBB)",
                            pGameVar->raceInfo.levelNo);
                }
            } else {
                if (pGameVar->gameState == GAME_STATE_RACEINTRO_LOADLEVEL) {
                    if (bDemoLoadingScreen) {
                        DebugDemoLoadingScreen("Loading...");
                    } else {
                        XClearColor(0, 96, 96, 0);
                        XClear(3);
                        FontSetDefaults();
                        FontSetResidentFont(1);
                        FontPrintf(0.0f, 0.0f, true, "In-Race Intro");
                        FontSetResidentFont(0);
                        FontPrintf(0.0f, 20.0f, true, "(In-game real time movie)");
                        FontPrintf(0.0f, 160.0f, true, "GAME STATE RACEINTRO LOADLEVEL");
                        FontPrintf(0.0f, 180.0f, true, "(Streaming in main SBB for level %d)",
                                pGameVar->raceInfo.levelNo);
                    }
                    SoundUpdate(1);
                } else {
                    if (pGameVar->gameState == GAME_STATE_FRONTEND) {
                        FrontEndRender();
                        SoundUpdate(1);
                    }
                }
            }
        }

        XSwapBuffers();

        if (pGameVar->gameState == GAME_STATE_FRONTEND) {
            XScissor(0, 0, 640, 512);
            XClear(2);
            FMVPlayBackgroundDraw();
        }
    }
}

/*
================
GameChangeState
================
*/
void GameChangeState(eGameState newState)
{
    sGameClass *pGameVar = &gGameVar;

    UASSERT(534, pGameVar->newgameState==GAME_STATE_NULL);
    *(eGameState *) &pGameVar->newgameState = newState;

    DebugPrintf(0xDFFFFFFF, ":Game State: %s -> %s\n", GameGetStateName(pGameVar->gameState),
            GameGetStateName(newState));
}

/*
================
GameChangeSubState
================
*/
void GameChangeSubState(eGameSubState newSubState)
{
    sGameClass *pGameVar = &gGameVar;
    eGameSubState oldSubState;

    UASSERT(549, gGameVar.gameState==GAME_STATE_RACEINTRO_LOADLEVEL || gGameVar.gameState<=GAME_STATE_RACE);

    UASSERT(551, gGameVar.gameState!=GAME_STATE_LEVEL_TERM || newSubState==GAME_SUBSTATE_NONE);

    oldSubState = pGameVar->gameSubState;
    *(eGameSubState *) &pGameVar->gameSubState = newSubState;

    DebugPrintf(0xDFFFFFFF, "Changing from subState %s to subState %s\n", GameGetSubStateName(oldSubState),
            GameGetSubStateName(newSubState));
}
