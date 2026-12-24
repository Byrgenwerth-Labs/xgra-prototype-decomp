// controls.c -- turns the pads' sticks and buttons into steering, and records it

#include "common.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"

sControlsClass gControlsVar;
sLevelViewer gLevelViewer;
static sReplayInfo replayInfo[4];

static sControlsRes _temp_ControlsRes = {
    { 10, 2, 40, 20 }, { 0, 97, 10, 10 },
    { 0, PAD_R1, PAD_L1, PAD_CROSS, PAD_CIRCLE, PAD_SQUARE, PAD_TRIANGLE, PAD_SELECT }
};

sVarInfo controlsDebugVars[] = {
    { VARTYPE_BOOL, { &gControlsVar.bDebugInfo }, "ShowDebugInfo" },
    { VARTYPE_U8, { &_temp_ControlsRes.stickCurve.deadzone }, "StickZeroZone" },
    { VARTYPE_U8, { &_temp_ControlsRes.stickCurve.fullzone }, "StickFullZone" },
    { VARTYPE_U8, { &_temp_ControlsRes.stickCurve.ramp1 }, "StickStartCurvy" },
    { VARTYPE_U8, { &_temp_ControlsRes.stickCurve.ramp2 }, "StickEndCurvy" },
    { VARTYPE_U8, { &_temp_ControlsRes.triggerCurve.deadzone }, "TriggerZeroZone" },
    { VARTYPE_U8, { &_temp_ControlsRes.triggerCurve.fullzone }, "TriggerFullZone" },
    { VARTYPE_U8, { &_temp_ControlsRes.triggerCurve.ramp1 }, "TriggerStartCurvy" },
    { VARTYPE_U8, { &_temp_ControlsRes.triggerCurve.ramp2 }, "TriggerEndCurvy" }
};

int controlsNumDebugVars = sizeof(controlsDebugVars) / sizeof(controlsDebugVars[0]);

static int maxReplayPackets = 1;

/*
================
ControlsInit
================
*/
void ControlsInit(sControlsRes *pRes)
{
    int i;

    pRes = &_temp_ControlsRes;

    gControlsVar.pControlsRes = pRes;

    ControlsCalcInputCurve(&pRes->stickCurve, gControlsVar.stickXLate);
    ControlsCalcInputCurve(&pRes->triggerCurve, gControlsVar.triggerXLate);

    for (i = 0; i < 4; i++) {
        MemDEBUGBlockAllocLo((memHandle *) &replayInfo[i].pReplayData, maxReplayPackets * sizeof(sControlsPacket),
                __FILE__, 111);
    }
}

/*
================
ControlsGetDefaultControls
================
*/
void ControlsGetDefaultControls(sControlsConfig *pControlsConfig)
{
    sControlsRes *pControlsRes;

    pControlsRes = gControlsVar.pControlsRes;
    memcpy(pControlsConfig, &pControlsRes->defaultConfig, sizeof(*pControlsConfig));
}

/*
================
ControlsApplyCurve
================
*/
s8 ControlsApplyCurve(s8 x, char *pCurveData)
{
    if (x > 0) {
        return pCurveData[x];
    } else {
        return -pCurveData[-x];
    }
}

/*
================
ControlsApplyDeadZone
================
*/
void ControlsApplyDeadZone(int *pX, int *pY)
{
    *pX = ControlsApplyCurve(*pX, gControlsVar.stickXLate);
    *pY = ControlsApplyCurve(*pY, gControlsVar.stickXLate);
}

/*
================
ControlsCalcInputCurve
================
*/
void ControlsCalcInputCurve(sControlsCurve *pCurve, char *pTable)
{
    sVec3 curve[4];
    sVec3 pos;
    float t;
    float dt;
    int x;

    if (pCurve->deadzone > 127) {
        pCurve->deadzone = 127;
    }
    if (pCurve->fullzone > 127) {
        pCurve->fullzone = 127;
    }
    if (pCurve->ramp1 > 127) {
        pCurve->ramp1 = 127;
    }
    if (pCurve->ramp2 > 127) {
        pCurve->ramp2 = 127;
    }

    memset(curve, 0, sizeof(curve));
    curve[0].x = pCurve->deadzone;
    curve[1].x = (float) pCurve->deadzone + pCurve->ramp1;
    curve[2].x = 127.0f - pCurve->fullzone - pCurve->ramp2;
    curve[2].y = 127.0f;
    curve[3].x = 127.0f - pCurve->fullzone;
    curve[3].y = 127.0f;

    memset(pTable, 0, 128);

    t = 0.0f;
    for (x = pCurve->deadzone; x <= 127 - pCurve->fullzone; x++) {
        dt = 1.0f - t;

        for (;;) {
            dt /= 2.0f;
            BCGetVertex(curve, &pos, t + dt);
            if (x - pos.x > 0.1f) {
                t += dt;
            } else if (x - pos.x < -0.1f) {
                continue;
            }
            pTable[x] = pos.y;
            break;
        }
    }

    for (x = 127 - pCurve->fullzone; x < 128; x++) {
        pTable[x] = 127;
    }
}

/*
================
ControlsDampedInput
================
*/
float ControlsDampedInput(float input, float current, float *pLastChange, float speedLimit, float accelLimit)
{
    f32 steps;
    u32 isteps;
    f32 delta;
    f32 absChange;
    f32 change;
    f32 minMove;
    f32 sign;
    u32 triSteps;
    f32 maxIncrease;

    change = *pLastChange;
    absChange = fabsf(change);
    delta = input - current;
    steps = absChange / accelLimit;
    sign = change < 0.0f ? -1.0f : 1.0f;
    isteps = (unsigned int) steps;
    triSteps = ((isteps + 1) * isteps) >> 1;
    maxIncrease = sign * MINF(speedLimit - absChange, accelLimit);

    minMove = isteps * change;
    minMove += sign * accelLimit * (steps - triSteps);

    if (change > 0.0f && minMove > delta) {
        change = MAXF(0.0f, change - accelLimit);
    }

    if (change < 0.0f && minMove < delta) {
        change = MINF(0.0f, change + accelLimit);
    }

    if (delta > 0.0f && minMove < delta) {
        change += accelLimit;
        if (change > delta) {
            change = delta;
        }
    }
    if (delta < 0.0f && minMove > delta) {
        change -= accelLimit;
        if (change < delta) {
            change = delta;
        }
    }
    if (delta == 0.0f) {
        change = 0.0f;
    }
    change = MAXF(-speedLimit, MINF(change, speedLimit));

    current += change;
    current = MAXF(-1.0f, MINF(1.0f, current));

    *pLastChange = change;

    return current;
}

/*
================
GetInputPadInput
================
*/
static bool GetInputPadInput(u32 playerNo, sControlsPacket *pInput)
{
    sControlsConfig *pConfig;
    int steer;
    int pitch;
    int thrust;
    int newthrust;
    int brake;
    int newbrake;
    int combo;

    pConfig = &PlayerGetHumanPlayer(playerNo)->controlsConfig;

    steer = InputPadGetStick(playerNo, pConfig->steering, 0);
    pInput->steer = ControlsApplyCurve(steer, gControlsVar.stickXLate);

    pitch = InputPadGetStick(playerNo, pConfig->steering, 1);
    pInput->pitch = ControlsApplyCurve(pitch, gControlsVar.stickXLate);

    thrust = (InputPadGetButtonAnalogue(playerNo, pConfig->thrust) >> 1);
    newthrust = ControlsApplyCurve(thrust, gControlsVar.triggerXLate);

    brake = (InputPadGetButtonAnalogue(playerNo, pConfig->brake) >> 1);
    newbrake = ControlsApplyCurve(brake, gControlsVar.triggerXLate);

    combo = newthrust - newbrake - newthrust * newbrake / 512;
    pInput->thrust = MIN(127, MAX(-127, combo));

    pInput->fire1 = InputPadIsButtonHeld(playerNo, pConfig->fire1);
    pInput->fire2 = InputPadIsButtonHeld(playerNo, pConfig->fire2);
    pInput->weaponselect = InputPadIsButtonHeld(playerNo, pConfig->weaponselect);
    pInput->lookback = InputPadIsButtonHeld(playerNo, pConfig->lookback);
    pInput->changeview = InputPadIsButtonHeld(playerNo, pConfig->changeview);

    return true;
}

/*
================
ControlsLevelInit
================
*/
void ControlsLevelInit(bool bReplay)
{
    replayInfo[0].currentPacket = 0;
    replayInfo[1].currentPacket = 0;
    replayInfo[2].currentPacket = 0;
    replayInfo[3].currentPacket = 0;
    if (bReplay) {
        UASSERT(317, replayInfo[0].numPackets>0);
    }
}

/*
================
ControlsGetInput
================
*/
bool ControlsGetInput(u32 playerNo, sControlsPacket *pInput)
{
    sPlayer *pPlayer;
    sReplayInfo *pInfo;

    pInfo = &replayInfo[playerNo];

    pPlayer = PlayerGetPlayer(playerNo);

    UASSERT(335, pPlayer->inputType!=PLAYER_AI);
    UASSERT(336, pInfo->pReplayData);

    if (pPlayer->inputType == PLAYER_HUMAN) {
        GetInputPadInput(playerNo, pInput);
        if (pInfo->currentPacket < maxReplayPackets - 1) {
            pInfo->pReplayData[pInfo->currentPacket] = *pInput;
            pInfo->currentPacket++;
            pInfo->numPackets = pInfo->currentPacket;
        }
    } else {
        if (pPlayer->inputType == PLAYER_REPLAY && pInfo->currentPacket < pInfo->numPackets - 1) {
            if (pInfo->currentPacket < pInfo->numPackets - 1) {
                *pInput = pInfo->pReplayData[pInfo->currentPacket];
                pInfo->currentPacket++;
            }
        } else {
            memset(pInput, 0, sizeof(*pInput));
            return false;
        }
    }
    return true;
}

/*
================
ControlsDebugInfo
================
*/
void ControlsDebugInfo(void)
{
    sPhysics *pPhysics = &CycleGetCycle(0)->physics;
    float zval;
    float x;
    float y;
    s8 raws;
    s8 rawp;
    s8 rawt;
    s8 rawb;
    s8 s;
    s8 p;
    s8 t;
    s8 b;
    s8 combo;
    int i;

    if (gControlsVar.bDebugInfo == false) {
        return;
    }

    ControlsCalcInputCurve(&gControlsVar.pControlsRes->stickCurve, gControlsVar.stickXLate);
    ControlsCalcInputCurve(&gControlsVar.pControlsRes->triggerCurve, gControlsVar.triggerXLate);

    raws = InputPadGetStick1X(0);
    s = ControlsApplyCurve(raws, gControlsVar.stickXLate);

    rawp = InputPadGetStick1Y(0);
    p = ControlsApplyCurve(rawp, gControlsVar.stickXLate);

    rawt = InputPadGetButtonAnalogue(0, PAD_R1) >> 1;
    t = ControlsApplyCurve(rawt, gControlsVar.triggerXLate);

    rawb = InputPadGetButtonAnalogue(0, PAD_L1) >> 1;
    b = ControlsApplyCurve(rawb, gControlsVar.triggerXLate);

    combo = t - b - t * b / 512;

    ConSetFont(gFontVar.pResidentFonts->ppFontList[0]);
    FontSetWidthScale(0.5f);
    FontSetZoom(1.0f);
    FontSetColour(0xFF80FFFF);
    FontSetHorizSpacing(-4);
    XSetTexture(0, NULL);

    ConPrintf(2, 24, false, "RawSteer=% 4d  RawPitch=% 4d  RawThrust=% 4d  RawBrake=% 4d", raws, rawp, rawt, rawb);
    ConPrintf(2, 25, false, "Steer   =% 4d  Pitch   =% 4d  Thrust   =% 4d  Brake   =% 4d", s, p, t, b);
    ConPrintf(2, 26, false, "                                              Combo   =%-4d", combo);

    DebugOutlineRect(50.0f, 300.0f, 306.0f, 330.0f, 128, 128, 128, 255);
    DebugSolidRect(178.0f, 301.0f, s + 178.0f, 330.0f, 0, 0, 128, 255);
    DebugOutlineRect(raws + 178.0f, 320.0f, raws + 178.0f, 330.0f, 128, 128, 128, 255);

    DebugOutlineRect(170.0f, 50.0f, 200.0f, 178.0f, 128, 128, 128, 255);
    DebugSolidRect(171.0f, 114.0f, 200.0f, 114.0f - p / 2.0f, 0, 128, 0, 255);
    DebugOutlineRect(170.0f, 114.0f - rawp / 2.0f, 180.0f, 114.0f - rawp / 2.0f, 128, 128, 128, 255);

    DebugOutlineRect(270.0f, 50.0f, 300.0f, 178.0f, 128, 128, 128, 255);
    DebugSolidRect(271.0f, 178.0f, 300.0f, 178.0f - t, 192, 192, 0, 255);
    DebugOutlineRect(270.0f, 178.0f - rawt, 280.0f, 178.0f - rawt, 128, 128, 128, 255);

    DebugOutlineRect(220.0f, 50.0f, 250.0f, 178.0f, 128, 128, 128, 255);
    DebugSolidRect(221.0f, 178.0f, 250.0f, 178.0f - b, 128, 32, 0, 255);
    DebugOutlineRect(220.0f, 178.0f - rawb, 230.0f, 178.0f - rawb, 128, 128, 128, 255);

    DebugOutlineRect(330.0f, 50.0f, 360.0f, 306.0f, 128, 128, 128, 255);
    DebugSolidRect(331.0f, 178.0f, 360.0f, 178.0f - combo, 0, 0, 128, 255);
    DebugOutlineRect(330.0f, 178.0f - combo, 340.0f, 178.0f - combo, 128, 128, 128, 255);

    DebugOutlineRect(360.0f, 50.0f, 370.0f, 306.0f, 128, 128, 128, 255);
    DebugSolidRect(361.0f, 178.0f, 370.0f, 178.0f - pPhysics->combothrust * 127.0f, 0, 0, 128, 255);

    XDisable(X_BLEND);
    XDisable(X_DEPTH_TEST);
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    zval = DebugEnter2DMode();
    XBegin(X_TRIANGLES);

    Debug2DLine(60.0f, 190.0f, zval, 60.0f, 63.0f, zval, 128, 128, 128);
    Debug2DLine(60.0f, 63.0f, zval, 187.0f, 63.0f, zval, 128, 128, 128);

    for (i = 0; i < 127; i++) {
        x = i + 60.0f;
        y = gControlsVar.stickXLate[i] + 63.0f;
        Debug2DLine(x, y, zval, x, 63.0f, zval, 64, 128, 128);
    }

    if (raws < 0) {
        raws = -raws;
    }
    Debug2DLine(raws + 60.0f, 63.0f, zval, raws + 60.0f, 190.0f, zval, 255, 0, 0);

    Debug2DLine(60.0f, 40.0f, zval, 60.0f, -87.0f, zval, 128, 128, 128);
    Debug2DLine(60.0f, -87.0f, zval, 187.0f, -87.0f, zval, 128, 128, 128);

    for (i = 0; i < 127; i++) {
        x = i + 60.0f;
        y = -87.0f + gControlsVar.triggerXLate[i];
        Debug2DLine(x, y, zval, x, -87.0f, zval, 64, 128, 128);
    }

    if (rawt < 0) {
        rawt = -rawt;
    }
    Debug2DLine(rawt + 60.0f, -87.0f, zval, rawt + 60.0f, 40.0f, zval, 255, 0, 0);

    XEnd();
    DebugExit2DMode();
}
