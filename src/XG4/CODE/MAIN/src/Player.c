// Player.c -- the players, human or not, and what they press

#include "common.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"
#include "xg4camera.h"
#include "xai.h"
#include "utility.h"

sLevelViewer gLevelViewer;
u8 gAIDEBUG_BreakPoint;
sPlayerClass gPlayerVar;
sHumanPlayer gHumanPlayer[4];
static char point[20];
char analogueInputXLate[128];

/*
================
PlayerCreateHumanPlayerTEMP
================
*/
void PlayerCreateHumanPlayerTEMP(s32 player)
{
    sHumanPlayer *pHuman;
    sPlayer *pPlayer;

    pHuman = &gHumanPlayer[player];
    pPlayer = &gHumanPlayer[player].base;
    pPlayer->cycleNo = -1;
    pPlayer->playerNo = player;
    pPlayer->playerType = PLAYER_HUMAN;
    pPlayer->inputType = PLAYER_HUMAN;
    pPlayer->bikeNo = 1;
    pPlayer->bikeEvo = 1;
    pPlayer->rider = RIDER_CHARACTER_1;
    pPlayer->team = XG_TEAM_TERRANOVA;
    ControlsGetDefaultControls(&pHuman->controlsConfig);
    strcpy(pHuman->name, "Ming :-)");

    gPlayerVar.numPlayers = player + 1;
    gPlayerVar.player[player] = &gHumanPlayer[player].base;
}

/*
================
PlayerLevelInit
================
*/
void PlayerLevelInit(void)
{
    sPlayer *pPlayer;
    u32 playerNo;

    for (playerNo = PlayerGetNumPlayers(); playerNo < 4; playerNo++) {
        pPlayer = &gHumanPlayer[playerNo].base;
        pPlayer->cycleNo = -1;
        pPlayer->playerNo = playerNo;
        pPlayer->playerType = PLAYER_AI;
        pPlayer->inputType = PLAYER_AI;
        pPlayer->bikeNo = 1;
        pPlayer->bikeEvo = 1;
        pPlayer->rider = playerNo;
        pPlayer->team = playerNo % 10;

        gPlayerVar.player[playerNo] = pPlayer;
        gPlayerVar.numPlayers++;
    }

    for (playerNo = 0; playerNo < gPlayerVar.numPlayers; playerNo++) {
        pPlayer = PlayerGetPlayer(playerNo);
        CycleCreate(pPlayer);
    }

    ControlsLevelInit(gGameVar.bIsReplay);
}

/*
================
PlayerLevelTerm
================
*/
void PlayerLevelTerm(void)
{
    CycleDeleteCycles();

    if (gLevelViewer.bLoad) {
        gPlayerVar.numPlayers = 1;
    }
}

/*
================
PlayerGetNumPlayers
================
*/
u32 PlayerGetNumPlayers(void)
{
    return gPlayerVar.numPlayers;
}

/*
================
PlayerGetPlayer
================
*/
sPlayer *PlayerGetPlayer(u32 playerNo)
{
    sPlayer *pPlayer;

    if (playerNo >= gPlayerVar.numPlayers) {
        return NULL;
    }

    pPlayer = gPlayerVar.player[playerNo];

    UASSERT(127, pPlayer==&gHumanPlayer[playerNo].base);

    return pPlayer;
}

/*
================
PlayerGetHumanPlayer
================
*/
sHumanPlayer *PlayerGetHumanPlayer(u32 playerNo)
{
    sPlayer *pPlayer;

    pPlayer = PlayerGetPlayer(playerNo);
    UASSERT(137, pPlayer && pPlayer->playerType==PLAYER_HUMAN);

    if (!pPlayer || pPlayer->playerType) {
        return NULL;
    }
    UASSERT(141, 1);    // the compiler worked out the test, so its text is lost
    return (sHumanPlayer *) pPlayer;
}

/*
================
PlayerUpdateInput
================
*/
void PlayerUpdateInput(sPlayer *pPlayer)
{
    sControlsPacket inputPacket;
    sCycleInput *pInput;
    bool b;

    if (pPlayer->inputType == PLAYER_AI) {
        XAIPlayerUpdateAIInput(pPlayer);
        return;
    }

    b = ControlsGetInput(pPlayer->playerNo, &inputPacket);
    UASSERT(161, b);

    pInput = CycleGetInput(pPlayer->cycleNo);

    pInput->steer = inputPacket.steer;

    pInput->pitch = inputPacket.pitch;

    pInput->thrust = inputPacket.thrust;

    if (!inputPacket.fire1) {
        pInput->firePrimary = 0;
    } else if (pInput->firePrimary) {
        pInput->firePrimary = 1;
    } else {
        pInput->firePrimary = 3;
    }

    if (!inputPacket.fire2) {
        pInput->fireSecondary = 0;
    } else if (pInput->fireSecondary) {
        pInput->fireSecondary = 1;
    } else {
        pInput->fireSecondary = 3;
    }

    if (!inputPacket.weaponselect) {
        pInput->weaponSelect = 0;
    } else if (pInput->weaponSelect) {
        pInput->weaponSelect = 1;
    } else {
        pInput->weaponSelect = 3;
    }

    if (!inputPacket.lookback) {
        pInput->lookback = 0;
    } else if (pInput->lookback) {
        pInput->lookback = 1;
    } else {
        pInput->lookback = 3;
    }

    if (!inputPacket.changeview) {
        pInput->changeView = 0;
    } else if (pInput->changeView) {
        pInput->changeView = 1;
    } else {
        pInput->changeView = 3;
    }
}

/*
================
DrawInputCurve
================
*/
static void DrawInputCurve(void)
{
    static bool bInit;
    float pixelZ;
    int i;

    if (bInit == false) {
        for (i = 0; i < 20U; i++) {
            point[i] = RandomDEBUGGetND(__FILE__, 224);
        }
        bInit = true;
    }

    pixelZ = Enter2DMode();
    {
        float f;
        float x;
        float y;
        int ix;
        int iy;

        ix = InputPadGetStick1X(1);
        iy = InputPadGetStick1Y(1);
        ControlsApplyDeadZone(&ix, &iy);
        x = ix * 2.0f;
        y = iy * 2.0f;

        XBegin(X_LINES);
        XColor(128, 64, 64, 255);
        XVertex(x - 5.0f, y, pixelZ);
        XColor(128, 64, 64, 255);
        XVertex(x + 5.0f, y, pixelZ);
        XColor(128, 64, 64, 255);
        XVertex(x, y - 5.0f, pixelZ);
        XColor(128, 64, 64, 255);
        XVertex(x, y + 5.0f, pixelZ);
        XEnd();

        XBegin(X_LINE_STRIP);
        for (f = 0.0f; f <= 2.0 * 3.14159265358979323846 + 0.001f; f += 2.0f * 3.1415927f / 64.0f) {
            XColor(128, 64, 64, 255);
            XVertex(sinf(f) * 255.0f, cosf(f) * 255.0f, pixelZ);
        }
        XEnd();

        XBegin(X_POINTS);
        for (i = 0; i < 20U; i += 2) {
            XColor(128, 128, 128, 255);
            XVertex(point[i] * 2.0f, point[i + 1] * 2.0f, pixelZ);
        }
        XEnd();
    }

    XBegin(X_LINES);
    for (i = 0; i < 127; i++) {
        XColor(255, 255, 255, 255);
        XVertex(i, gControlsVar.stickXLate[i], pixelZ);
    }
    XEnd();

    Exit2DMode();
}

/*
================
PlayerDebugInfo
================
*/
void PlayerDebugInfo(void)
{
    if (gPlayerVar.bDebugInfo == false) {
        return;
    }
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    XDisable(X_BLEND);

    DrawInputCurve();
}
