// level.c -- loads, starts and ends the level of a race

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"
#include "camera.h"
#include "res/inc/res.h"

static void LevelIntroInit(void);
static void LevelInit(void);

sLevelList gLevelList[40] = {
    { "level0.lvl", 0 },
    { "level1.lvl", 0 },
    { "level2.lvl", 0 },
    { "level3.lvl", 0 },
    { "level4.lvl", 0 },
    { "level5.lvl", 0 },
    { "level6.lvl", 0 },
    { "level7.lvl", 0 },
    { "level8.lvl", 0 },
    { "level9.lvl", 0 },
    { "cycle0.lvl", 0 },
    { "cycle1.lvl", 0 },
    { "cycle2.lvl", 0 },
    { "cycle3.lvl", 0 },
    { "cycle4.lvl", 0 },
    { "cycle5.lvl", 0 },
    { "cycle6.lvl", 0 },
    { "cycle7.lvl", 0 },
    { "cycle8.lvl", 0 },
    { "cycle9.lvl", 0 },
    { "character0.lvl", 0 },
    { "character1.lvl", 0 },
    { "character2.lvl", 0 },
    { "character3.lvl", 0 },
    { "character4.lvl", 0 },
    { "character5.lvl", 0 },
    { "character6.lvl", 0 },
    { "character7.lvl", 0 },
    { "character8.lvl", 0 },
    { "character9.lvl", 0 },
    { "misc0.lvl", 0 },
    { "misc1.lvl", 0 },
    { "misc2.lvl", 0 },
    { "misc3.lvl", 0 },
    { "misc4.lvl", 0 },
    { "misc5.lvl", 0 },
    { "misc6.lvl", 0 },
    { "misc7.lvl", 0 },
    { "misc8.lvl", 0 },
    { "misc9.lvl", 0 }
};

/*
================
LevelIntroLoad
================
*/
static void LevelIntroLoad(u32 level)
{
    bool finished;

    gLevelVar.levelNo = level;

    finished = CycleLoadBikeRes();

    if (finished) {
        LevelIntroInit();
    }
}

/*
================
LevelIntroInit
================
*/
static void LevelIntroInit(void)
{
    GameChangeState(GAME_STATE_RACEINTRO_LOADLEVEL);
}

/*
================
LevelIntroTerm
================
*/
void LevelIntroTerm(void)
{
}

/*
================
LevelLoad
================
*/
static void LevelLoad(void)
{
    static int tick;
    sGameCoreRes *pCoreRes;

    if (gLevelViewer.bLoad == true) {
        tick++;
        if (!(tick & 3)) {
            ResLoad(gLevelList[gLevelVar.levelNo].pFilename, (void **) &gLevelVar.pLevelRes, 0xFFFFFFFF);
            gLevelViewer.bLoad = false;

            LevelIntroTerm();
            LevelInit();
            tick = 0;
            gLevelViewer.bPreviousLevelResLoaded = true;
        }
        return;
    }

    pCoreRes = gGameVar.pCoreRes;

    if (!ResIsStreamLoaded(&pCoreRes->pStreamedLevelRes[gLevelVar.levelNo])) {
        ResStreamLoad(pCoreRes, &pCoreRes->pStreamedLevelRes[gLevelVar.levelNo], NULL);
    } else {
        gLevelVar.pLevelRes = pCoreRes->pStreamedLevelRes[gLevelVar.levelNo];

        LevelIntroTerm();
        LevelInit();
    }
}

/*
================
LevelInit
================
*/
static void LevelInit(void)
{
    sGameCameraRect Rect;

    WorldRenderLevelInit(0);
    WorldShadowLevelInit();

    AnimObjInit();

    switch (gPlayerVar.numPlayers) {
    case 1:
        Rect.x = 0;
        Rect.y = 0;
        CameraSetActive(0, true);
        QCameraSetRect(0, &Rect);

        XG4CameraSetMode(0, XG4CAMERA_MODE_FOLLOW_BIKE, 0, NULL, NULL);
        break;
    case 2:
        Rect.x = -160;
        Rect.y = 0;
        CameraSetActive(0, true);
        QCameraSetRect(0, &Rect);

        Rect.x = 160;
        Rect.y = 0;
        CameraSetActive(1, true);
        QCameraSetRect(1, &Rect);

        XG4CameraSetMode(0, XG4CAMERA_MODE_FOLLOW_BIKE, 0, NULL, NULL);
        XG4CameraSetMode(1, XG4CAMERA_MODE_FOLLOW_BIKE, 1, NULL, NULL);
        break;
    case 3:
        Rect.x = -160;
        Rect.y = -120;
        CameraSetActive(0, true);
        QCameraSetRect(0, &Rect);

        Rect.x = 160;
        Rect.y = -120;
        CameraSetActive(1, true);
        QCameraSetRect(1, &Rect);

        Rect.x = -160;
        Rect.y = 120;
        CameraSetActive(2, true);
        QCameraSetRect(2, &Rect);

        XG4CameraSetMode(0, XG4CAMERA_MODE_FOLLOW_BIKE, 0, NULL, NULL);
        XG4CameraSetMode(1, XG4CAMERA_MODE_FOLLOW_BIKE, 1, NULL, NULL);
        XG4CameraSetMode(2, XG4CAMERA_MODE_FOLLOW_BIKE, 2, NULL, NULL);
        break;
    case 4:
        Rect.x = -160;
        Rect.y = -120;
        CameraSetActive(0, true);
        QCameraSetRect(0, &Rect);

        Rect.x = 160;
        Rect.y = -120;
        CameraSetActive(1, true);
        QCameraSetRect(1, &Rect);

        Rect.x = -160;
        Rect.y = 120;
        CameraSetActive(2, true);
        QCameraSetRect(2, &Rect);

        Rect.x = 160;
        Rect.y = 120;
        CameraSetActive(3, true);
        QCameraSetRect(3, &Rect);

        XG4CameraSetMode(0, XG4CAMERA_MODE_FOLLOW_BIKE, 0, NULL, NULL);
        XG4CameraSetMode(1, XG4CAMERA_MODE_FOLLOW_BIKE, 1, NULL, NULL);
        XG4CameraSetMode(2, XG4CAMERA_MODE_FOLLOW_BIKE, 2, NULL, NULL);
        XG4CameraSetMode(3, XG4CAMERA_MODE_FOLLOW_BIKE, 3, NULL, NULL);
        break;
    default:
        UASSERT(377, 1==0);
        break;
    }

    PlayerLevelInit();

    XG4ColLevelInit();

    WorldBoidsInit();

    ParticleSystemLevelInit(NULL, CameraGetMatrix(0), CameraGetPos(0));
    VeffectLevelInit(gLevelVar.pLevelRes->pVeffectInstances);
    WeaponLev_Init(gLevelVar.pLevelRes->pWeaponInstances);
    VControlInstancesInit(gLevelVar.pLevelRes->pVControlInstances, 0.0f);
    VptInstancesAdd(gLevelVar.pLevelRes->pVptInstances);

    XAIRaceInit();

    PickupInit();

    DestructLevelInit();

    DemoPauseInit();

    gGameVar.gameTime = 0;
    GameChangeState(GAME_STATE_RACE);

    XG4DemoPlayMusicTrack(gGameMusicTrack);

    SoundCreateBikeEngines();

    CycleEnableCycles();

    DynLightingReset();
}

/*
================
LevelTerm
================
*/
static void LevelTerm(void)
{
    AnimObjTerm();

    WorldShadowLevelTerm();
    SoundDestroyBikeEngines();
    SoundUpdate(1);
    XG4DemoStopMusic();

    DemoPauseTerm();

    DestructLevelTerm();

    XAIRaceTerm();

    ParticleSystemLevelTerm(NULL);
    WeaponLev_Term(gLevelVar.pLevelRes->pWeaponInstances);
    VeffectLevelTerm(gLevelVar.pLevelRes->pVeffectInstances);
    VControlInstancesTerm(gLevelVar.pLevelRes->pVControlInstances);
    VptInstancesTerm(gLevelVar.pLevelRes->pVptInstances);

    WeaponSubLevelTerm();

    PlayerLevelTerm();
    XG4ColLevelTerm();
}

/*
================
LevelFree
================
*/
static void LevelFree(void)
{
    sGameCoreRes *pCoreRes;

    CycleFreeBikeRes();
    if (pXg4Demo) {
        ResFree((void **) &pXg4Demo);
    }
    pCoreRes = gGameVar.pCoreRes;

    if (gLevelViewer.bPreviousLevelResLoaded == true) {
        ResFree((void **) &gLevelVar.pLevelRes);
    } else {
        ResStreamFree(pCoreRes, &pCoreRes->pStreamedLevelRes[gLevelVar.levelNo]);
    }

    if (gLevelViewer.bLoad) {
        GameChangeState(GAME_STATE_PRERACE_LOADINTRO);
    } else {
        GameChangeState(GAME_STATE_FRONTEND);
    }
}

/*
================
LevelUpdate
================
*/
s32 LevelUpdate(sGameClass *pGameVar)
{
    switch (pGameVar->gameState) {
    case GAME_STATE_PRERACE_LOADINTRO:
        LevelIntroLoad(pGameVar->raceInfo.levelNo);
        break;
    case GAME_STATE_RACEINTRO_LOADLEVEL:
        LevelLoad();
        break;
    case GAME_STATE_LEVEL_TERM:
        LevelTerm();
        LevelFree();
        break;
    }

    return 0;
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sLevelClass gLevelVar;

sBoidWorld gBoids;
