// physics.c -- the cycles' physics: steering, speed, grip, and contact with the track and walls

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "XG4Camera.h"
#include "utility.h"

static void PhysicsBikeBikeCollisions(void);
static void PhysicsBikeBikeCollisionHandler(sPhysics *pPhysicsA, sPhysics *pPhysicsB);
static inline sVec3 *XDir(sMat33 *pMat);
static inline sVec3 *YDir(sMat33 *pMat);
static inline sVec3 *ZDir(sMat33 *pMat);

static sPhysicsCycleDef physicsCycleDef;
static sPhysicsCycleDef physicsCycleDef;

static bool physicsFreezeMode = false;

static const sPhysicsCycleDef defaultCycleDef = {
    180.0f, 0.766f, 0.01f, 0.003f, 0.0076901f, 0.038f, 0.0247f, 0.793f, 0.0401f, 0.001f, 500.0f, 3.0f, 0.02791f,
    10, 20, 50, 50, 0, 0, 50, 10, { 0 }, { 0 }
};

char szXG4PhysTxtFile[16] = "XG4Phys.txt";

/*
================
PhysicsLoadDefaultCycleDef
================
*/
void PhysicsLoadDefaultCycleDef(void)
{
    int result;

    result = DebugOnScreenPrompt("YN", "Confirm load of CODE DEFAULTS (Y/N)?");
    if (result != 89) {
        return;
    }
    physicsCycleDef = defaultCycleDef;
    DebugOnScreenMessage("Code defaults loaded!");
}

/*
================
PhysicsLoadCycleDef
================
*/
void PhysicsLoadCycleDef(void)
{
    sPhysicsCycleDef def;
    char *ptr;
    char buf[1024];
    int result;

    result = DebugOnScreenPrompt("YN", "Confirm load of %s (Y/N)?", szXG4PhysTxtFile);
    if (result != 89) {
        return;
    }
    result = PCFileLoadData(szXG4PhysTxtFile, buf, 1024);
    if (result) {
        ptr = buf;
        ptr = ptr + strcspn(ptr, "\n");
        if (*ptr) {
            ptr++;
        }
        result =
                sscanf(ptr, "%ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff, %ff", &def, &def.time0To60,
                &def.gripStrength, &def.slipStrength, &def.steerEffect, &def.steerChangeLimit, &def.steerChangeLimitD2,
                &def.leanScale, &def.leanRate, &def.airBrakeSteerEffect, &def.airBrakeSteerLimit,
                &def.airBrakeBrakeEffect);

        if (result == 13) {
            physicsCycleDef = def;
            DebugOnScreenMessage("%s loaded", szXG4PhysTxtFile);
        } else {
            DebugOnScreenMessage("Error %s invalid format", szXG4PhysTxtFile);
        }
        return;
    }
    DebugOnScreenMessage("Error %s not found", szXG4PhysTxtFile);
}

/*
================
PhysicsSaveCycleDef
================
*/
void PhysicsSaveCycleDef(void)
{
    char *ptr;
    char buf[1024];
    int result;

    result = DebugOnScreenPrompt("YN", "Confirm save of %s (Y/N)?", szXG4PhysTxtFile);
    if (result != 89) {
        return;
    }

    ptr = buf;
    ptr = ptr + sprintf(ptr, "//  Top     0-60    grip        steer        steerLim  steer     sideSlip    sideSlip    lean    lean    AirBrakeSteer   AirBrake\n    ");
    UASSERT(147, sizeof(sPhysicsCycleDef)==13*sizeof(float));
    ptr = ptr + sprintf(ptr, "%.1ff, ", physicsCycleDef.maxMph);
    ptr = ptr + sprintf(ptr, "%.4ff,", physicsCycleDef.time0To60);
    ptr = ptr + sprintf(ptr, "%.4ff,    ", physicsCycleDef.gripStrength);
    ptr = ptr + sprintf(ptr, "%.4ff,    ", physicsCycleDef.slipStrength);
    ptr = ptr + sprintf(ptr, "%.7ff,  ", physicsCycleDef.steerEffect);
    ptr = ptr + sprintf(ptr, "%.4ff,  ", physicsCycleDef.steerChangeLimit);
    ptr = ptr + sprintf(ptr, "%.5ff, ", physicsCycleDef.steerChangeLimitD2);
    ptr = ptr + sprintf(ptr, "%.4ff,", physicsCycleDef.leanScale);
    ptr = ptr + sprintf(ptr, "%.4ff,", physicsCycleDef.leanRate);
    ptr = ptr + sprintf(ptr, "%.4ff,", physicsCycleDef.airBrakeSteerEffect);
    ptr = ptr + sprintf(ptr, "%.4ff,", physicsCycleDef.airBrakeSteerLimit);
    ptr = ptr + sprintf(ptr, "%.6ff", physicsCycleDef.airBrakeBrakeEffect);

    result = PCFileSaveData(szXG4PhysTxtFile, buf, strlen(buf));
    if (result) {
        DebugOnScreenMessage("%s saved!", szXG4PhysTxtFile);
    } else {
        DebugOnScreenMessage("Error saving %s!", szXG4PhysTxtFile);
    }
}

sVarInfo cycleDefVars[] = {
    { VARTYPE_F32, { &physicsCycleDef }, "Top Flat MPH" },
    { VARTYPE_F32, { &physicsCycleDef.time0To60 }, "0-60MPH time" },
    { VARTYPE_F32, { &physicsCycleDef.gripStrength }, "GripStrength" },
    { VARTYPE_F32, { &physicsCycleDef.slipStrength }, "SlipStrength" },
    { VARTYPE_F32, { &physicsCycleDef.steerEffect }, "SteerEffect" },
    { VARTYPE_F32, { &physicsCycleDef.steerChangeLimit }, "SteerChangeLim" },
    { VARTYPE_F32, { &physicsCycleDef.steerChangeLimitD2 }, "SteerAclChgLim" },
    { VARTYPE_F32, { &physicsCycleDef.leanScale }, "LeanScale" },
    { VARTYPE_F32, { &physicsCycleDef.leanRate }, "LeanRate" },
    { VARTYPE_F32, { &physicsCycleDef.wheelBrakeStrength }, "BrakeStrength" },
    { VARTYPE_U8, { &physicsCycleDef.ABZeroZone }, "ABZeroZone" },
    { VARTYPE_U8, { &physicsCycleDef.ABFullZone }, "ABFullZone" },
    { VARTYPE_U8, { &physicsCycleDef.ABRampBot }, "ABRampBot" },
    { VARTYPE_U8, { &physicsCycleDef.ABRampTop }, "ABRampTop" },
    { VARTYPE_U8, { &physicsCycleDef.WBZeroZone }, "WBZeroZone" },
    { VARTYPE_U8, { &physicsCycleDef.WBFullZone }, "WBFullZone" },
    { VARTYPE_U8, { &physicsCycleDef.WBRampBot }, "WBRampBot" },
    { VARTYPE_U8, { &physicsCycleDef.WBRampTop }, "WBRampTop" },
    { VARTYPE_BOOL, { &gPhysicsVar }, "ShowDebugInfo" },
    { VARTYPE_BOOL, { &gPhysicsVar.bDebugCurves }, "ShowCurves" }
};

/*
================
PhysicsStartEditor
================
*/
void PhysicsStartEditor(void)
{
    DebugVarList(cycleDefVars, 20, "Default Physics Parameters");
}

/*
================
PhysicsInit
================
*/
void PhysicsInit(void *unused)
{
    sControlsCurve curve;

    physicsCycleDef = defaultCycleDef;

    curve.deadzone = physicsCycleDef.ABZeroZone;
    curve.fullzone = physicsCycleDef.ABFullZone;
    curve.ramp1 = physicsCycleDef.ABRampBot;
    curve.ramp2 = physicsCycleDef.ABRampTop;
    ControlsCalcInputCurve(&curve, (char *) &physicsCycleDef.ABtable);

    curve.deadzone = physicsCycleDef.WBZeroZone;
    curve.fullzone = physicsCycleDef.WBFullZone;
    curve.ramp1 = physicsCycleDef.WBRampBot;
    curve.ramp2 = physicsCycleDef.WBRampTop;
    ControlsCalcInputCurve(&curve, (char *) &physicsCycleDef.WBtable);
    {
        int h;

        h = PCFileOpen(szXG4PhysTxtFile, 1);
        if (h >= 0) {
            PCFileClose(h);
            PhysicsLoadCycleDef();
        }
    }
}

/*
================
PhysicsGetCycleNo
================
*/
static int PhysicsGetCycleNo(sPhysics *pPhysics)
{
    int cycleNo;

    for (cycleNo = 0; cycleNo < 4; cycleNo++) {
        if (pPhysics == &gCycleVar.cycle[cycleNo].physics) {
            return cycleNo;
        }
    }
    UASSERT(254, cycleNo<MAX_CYCLES);
    return 0;
}

static float thrustChangeLimit = 0.03f;

/*
================
PhysicsUpdateControls
================
*/
static void PhysicsUpdateControls(sCycle *pCycle)
{
    sPhysics *pPhysics;
    sPhysicsCycleDef *pDef;
    sCycleInput *pInput;
    float targetSteer;
    float combo;
    float comboChange;
    int idx;

    pPhysics = &pCycle->physics;
    pInput = &pCycle->input;
    pDef = pPhysics->pDef;

    combo = pInput->thrust / 127.0f;
    comboChange = combo - pPhysics->combothrust;
    if ((combo > 0.0f && pPhysics->combothrust < 0.0f) || (combo < 0.0f && pPhysics->combothrust > 0.0f)) {
        comboChange = -pPhysics->combothrust;
    } else if (comboChange > thrustChangeLimit) {
        comboChange = thrustChangeLimit;
    } else if (-thrustChangeLimit > comboChange) {
        comboChange = -thrustChangeLimit;
    }
    pPhysics->combothrust += comboChange;

    if (pPhysics->combothrust > 0.0f) {
        pPhysics->thrust = pPhysics->combothrust;
    } else {
        pPhysics->thrust = 0.0f;
    }

    idx = (63.5f - pPhysics->combothrust * 63.5f);
    UASSERT(298, idx>=0 && idx<=127);
    pPhysics->airbrake = pPhysics->pDef->ABtable[idx] / 127.0f;

    if (pPhysics->combothrust < 0.0f) {
        idx = (int) -(pPhysics->combothrust * 127.0f);
        UASSERT(305, idx>=0 && idx<=127);
        pPhysics->brake = pPhysics->pDef->WBtable[idx] / 127.0f;
    } else {
        pPhysics->brake = 0.0f;
    }

    pPhysics->extraSteer = 0.0f;

    targetSteer = pInput->steer / 127.0f;
    targetSteer = targetSteer < -1.0f ? -1.0f : targetSteer > 1.0f ? 1.0f : targetSteer;
    pPhysics->steering =
            ControlsDampedInput(targetSteer, pPhysics->steering, &pPhysics->steerChange, pDef->steerChangeLimit,
            pDef->steerChangeLimitD2);
    pPhysics->pitch = pInput->pitch;
}

/*
================
ResetWheelPos
================
*/
static void ResetWheelPos(sPhysics *pPhysics)
{
    sVec3 delta;

    Vec3_MulMat(&delta, &pPhysics->frontWheelOffset, &pPhysics->mat);
    Vec3_Add(&pPhysics->frontWheelPos, &pPhysics->pos, &delta);
    Vec3_MulMat(&delta, &pPhysics->rearWheelOffset, &pPhysics->mat);
    Vec3_Add(&pPhysics->rearWheelPos, &pPhysics->pos, &delta);
}

/*
================
PhysicsCheckEmbedded
================
*/
void PhysicsCheckEmbedded(sVec3 *pVel, sPhysics *pPhysics)
{
    bool hitPoly;
    float dotp;
    sVec3 wheelPos;
    sVec3 start;
    sVec3 end;
    sVec3 hitPos;
    sVec3 hitNorm;
    sVec3 vec;
    int hitMtl;

    wheelPos = pPhysics->frontWheelPos;
    start = wheelPos;
    Vec3_Add(&end, &start, XDir(&pPhysics->mat));
    hitPoly = XG4ColRayCast(&start, &end, &hitPos, &hitNorm, &hitMtl);

    if (hitPoly) {
        if (hitMtl == 2) {
            Vec3_Sub(&vec, &hitPos, &wheelPos);
            dotp = Vec3_Len(&vec);
            if (dotp < pPhysics->wheelRadius) {
                Vec3_ScaleAdd(pVel, XDir(&pPhysics->mat), dotp - pPhysics->wheelRadius);
                pPhysics->bProblemPoly = true;
                pPhysics->problemNormal = hitNorm;
            }
        }
        return;
    }

    start = wheelPos;
    Vec3_Sub(&end, &start, XDir(&pPhysics->mat));
    hitPoly = XG4ColRayCast(&start, &end, &hitPos, &hitNorm, &hitMtl);

    if (hitPoly) {
        if (hitMtl == 2) {
            Vec3_Sub(&vec, &hitPos, &wheelPos);
            dotp = Vec3_Len(&vec);
            if (dotp < pPhysics->wheelRadius) {
                Vec3_ScaleAdd(pVel, XDir(&pPhysics->mat), pPhysics->wheelRadius - dotp);
                pPhysics->bProblemPoly = true;
                pPhysics->problemNormal = hitNorm;
            }
        }
    }
}

/*
================
PhysicsUpdateVelocity
================
*/
static void PhysicsUpdateVelocity(sPhysics *pPhysics)
{
    sPhysicsCycleDef *pDef;
    sVec3 dragAcc;
    sVec3 brakeAcc;
    sVec3 thrustAcc;
    sVec3 gravityAcc;
    sVec3 magneticAcc;
    sVec3 gripAcc;
    sVec3 velocity;
    sVec3 delta;
    float drag;
    float power;
    float f;
    float maxSpeed;
    float brake;
    sVec3 forward;
    sVec3 upwards;
    sVec3 right;
    sVec3 start;
    sVec3 end;
    sVec3 vec;
    sVec3 hitPos;
    sVec3 hitNorm;
    float lateralVel;
    bool hitPoly;
    int hitMtl;

    pDef = pPhysics->pDef;

    pPhysics->enginePower = 1.0f / (pPhysics->pDef->time0To60 * 375.0f);
    maxSpeed = pPhysics->pDef->maxMph / 225.0f;
    pPhysics->airResistance = pPhysics->enginePower / (maxSpeed * maxSpeed);

    power = pPhysics->thrust * pPhysics->enginePower;
    if (pPhysics->bRearWheelContact == false) {
        power = 0.0f;
    }
    Vec3_ScaleCopy(&thrustAcc, ZDir(&pPhysics->mat), power);

    drag = pPhysics->speed * pPhysics->airResistance;

    if (pPhysics->trackColType >= 4) {
        drag *= 2.0f;
    }
    Vec3_ScaleCopy(&dragAcc, &pPhysics->vel, -drag);

    brake = pPhysics->brake * pPhysics->pDef->wheelBrakeStrength;
    if (brake > pPhysics->speed) {
        brake = pPhysics->speed;
    }
    Vec3_Copy(&vec, &pPhysics->vel);
    Vec3_Normalise(&vec);
    Vec3_ScaleCopy(&brakeAcc, &vec, -brake);

    gravityAcc.x = 0.0f;
    gravityAcc.y = -1.0f / 1440.0f;
    gravityAcc.z = 0.0f;

    if (pPhysics->trackColType == 0) {
        if (pPhysics->pitch > 0.0f) {
            gravityAcc.y += pPhysics->pitch / 127.0f * 1.5f * -10.0f / 14400.0f;
        } else {
            gravityAcc.y += pPhysics->pitch / 127.0f * 0.5f * -10.0f / 14400.0f;
        }
    }

    Vec3_ScaleCopy(&magneticAcc, &pPhysics->trackNormal, gravityAcc.y * 5.0f);

    lateralVel = Vec3_Dot(XDir(&pPhysics->mat), &pPhysics->vel);
    if (lateralVel > pDef->gripStrength) {
        pPhysics->gripMag = -pDef->slipStrength;
        pPhysics->bSliping = true;
    } else {
        if (-pDef->gripStrength > lateralVel) {
            pPhysics->gripMag = pDef->slipStrength;
            pPhysics->bSliping = true;
        } else {
            pPhysics->gripMag = -lateralVel;
            pPhysics->bSliping = false;
        }
    }
    Vec3_ScaleCopy(&gripAcc, XDir(&pPhysics->mat), pPhysics->gripMag);

    velocity = pPhysics->vel;
    Vec3_AddEq(&velocity, &thrustAcc);
    Vec3_AddEq(&velocity, &brakeAcc);
    Vec3_AddEq(&velocity, &dragAcc);
    Vec3_AddEq(&velocity, &gravityAcc);
    Vec3_AddEq(&velocity, &magneticAcc);
    Vec3_AddEq(&velocity, &gripAcc);

    Vec3_AddEq(&velocity, &pPhysics->directForce);
    Vec3_Set(&pPhysics->directForce, 0.0f, 0.0f, 0.0f);
    Vec3_AddEq(&velocity, &pPhysics->directDampedForce);
    Vec3_Scale(&pPhysics->directDampedForce, pPhysics->directDampRate);

    PhysicsCheckEmbedded(&velocity, pPhysics);

    pPhysics->frontWheelVel = velocity;
    pPhysics->rearWheelVel = velocity;

    if (pPhysics->bFrontWheelContact) {
        f = Vec3_Dot(&pPhysics->frontWheelContactNorm, &velocity);
        if (f < 0.0f) {
            Vec3_ScaleAdd(&pPhysics->frontWheelVel, &pPhysics->frontWheelContactNorm, -f);
        }
    }
    if (pPhysics->bRearWheelContact) {
        f = Vec3_Dot(&pPhysics->rearWheelContactNorm, &velocity);
        if (f < 0.0f) {
            Vec3_ScaleAdd(&pPhysics->rearWheelVel, &pPhysics->rearWheelContactNorm, -f);
        }
    }

    Vec3_AddEq(&pPhysics->frontWheelPos, &pPhysics->frontWheelVel);
    Vec3_AddEq(&pPhysics->rearWheelPos, &pPhysics->rearWheelVel);

    Vec3_Sub(&forward, &pPhysics->frontWheelPos, &pPhysics->rearWheelPos);
    Vec3_Normalise(&forward);
    Vec3_Cross(&right, &forward, YDir(&pPhysics->mat));
    Vec3_Cross(&upwards, &right, &forward);
    *XDir(&pPhysics->mat) = right;
    *YDir(&pPhysics->mat) = upwards;
    *ZDir(&pPhysics->mat) = forward;

    Vec3_MulMat(&delta, &pPhysics->frontWheelOffset, &pPhysics->mat);
    Vec3_Sub(&pPhysics->pos, &pPhysics->frontWheelPos, &delta);

    Vec3_Sub(&pPhysics->vel, &pPhysics->pos, &pPhysics->oldPos);

    pPhysics->speed = Vec3_Len(&pPhysics->vel);

    Vec3_ScaleCopy(&vec, YDir(&pPhysics->mat), 5.0f);
    Vec3_Sub(&end, &pPhysics->pos, &vec);
    Vec3_ScaleCopy(&vec, YDir(&pPhysics->mat), 1.5f);
    Vec3_Add(&start, &pPhysics->pos, &vec);
    hitMtl = 0;
    hitPoly = XG4ColRayCast(&start, &end, &hitPos, &hitNorm, &hitMtl);
    pPhysics->trackColType = hitMtl;
    if (hitPoly && (hitMtl == 1 || hitMtl == 4)) {
        pPhysics->trackNormal = hitNorm;
    } else {
        pPhysics->trackNormal.y += 0.01f;
        Vec3_Normalise(&pPhysics->trackNormal);
    }
}

/*
================
PhysicsKeepWheelAboveGround
================
*/
static void PhysicsKeepWheelAboveGround(sPhysics *pPhysics, int wheelNo)
{
    sVec3 *pWheelPos;
    sVec3 *pWheelContactNorm;
    sVec3 *pWheelContactPos;
    sVec3 start;
    sVec3 end;
    sVec3 vec;
    sVec3 hitPos;
    sVec3 hitNorm;
    sVec3 impactVec;
    bool hitPoly;
    bool *pbWheelContact;
    int hitMtl;
    float dist;

    if (wheelNo == 0) {
        pWheelPos = &pPhysics->frontWheelPos;
        pWheelContactNorm = &pPhysics->frontWheelContactNorm;
        pWheelContactPos = &pPhysics->frontWheelContactPos;
        pbWheelContact = &pPhysics->bFrontWheelContact;
    } else {
        pWheelPos = &pPhysics->rearWheelPos;
        pWheelContactNorm = &pPhysics->rearWheelContactNorm;
        pWheelContactPos = &pPhysics->rearWheelContactPos;
        pbWheelContact = &pPhysics->bRearWheelContact;
    }

    Vec3_ScaleCopy(&vec, YDir(&pPhysics->mat), 3.5f);
    Vec3_Add(&start, pWheelPos, &vec);
    Vec3_Sub(&end, pWheelPos, &vec);

    Vec3_Set(&hitNorm, 0.0f, 0.0f, 0.0f);
    hitPoly = XG4ColRayCast(&start, &end, &hitPos, &hitNorm, &hitMtl);
    if (hitPoly) {
        if (hitMtl == 1 || hitMtl == 4) {
            Vec3_Sub(&impactVec, &hitPos, pWheelPos);
            dist = -Vec3_Dot(&impactVec, &hitNorm);

            Vec3_ScaleAdd(pWheelPos, &hitNorm, pPhysics->wheelRadius - dist);

            *pbWheelContact = true;
            *pWheelContactNorm = hitNorm;
            *pWheelContactPos = hitPos;
        } else {
            if (hitMtl == 2 && *pbWheelContact) {
                Vec3_Sub(&impactVec, pWheelContactPos, pWheelPos);
                dist = -Vec3_Dot(&impactVec, pWheelContactNorm);

                Vec3_ScaleAdd(pWheelPos, pWheelContactNorm, pPhysics->wheelRadius - dist);

                *pbWheelContact = false;
                Vec3_Set(pWheelContactNorm, 0.0f, 0.0f, 0.0f);
                Vec3_Set(pWheelContactPos, 0.0f, 0.0f, 0.0f);
            }
        }
        return;
    }

    *pbWheelContact = false;
    Vec3_Set(pWheelContactNorm, 0.0f, 0.0f, 0.0f);
    Vec3_Set(pWheelContactPos, 0.0f, 0.0f, 0.0f);
}

/*
================
PhysicsUpdateMatrix
================
*/
static void PhysicsUpdateMatrix(sPhysics *pPhysics)
{
    sPhysicsCycleDef *pDef;
    sMat33 m;
    sVec3 delta;
    sVec3 right;
    sVec3 upwards;
    sVec3 forwards;
    float steerFactor;
    float f;

    pDef = pPhysics->pDef;

    if (fabsf(pPhysics->speed) < 1.0f) {
        steerFactor = fabsf(pPhysics->speed);
    } else {
        steerFactor = 1.0f;
    }

    if (pPhysics->bFrontWheelContact == false) {
        steerFactor *= 0.1f;
    }

    f = (pPhysics->steering + pPhysics->extraSteer) * steerFactor * pDef->steerEffect;
    Mat33_SetRotYFloat(&m, f);
    Mat33_Mul(&pPhysics->mat, &m, &pPhysics->mat);

    ResetWheelPos(pPhysics);

    PhysicsKeepWheelAboveGround(pPhysics, 0);
    PhysicsKeepWheelAboveGround(pPhysics, 1);

    Vec3_Sub(&forwards, &pPhysics->frontWheelPos, &pPhysics->rearWheelPos);

    if (pPhysics->bProblemPoly) {
        f = Vec3_Dot(&forwards, &pPhysics->problemNormal);
        if (f < 0.0f) {
            Vec3_ScaleAdd(&forwards, &pPhysics->problemNormal, -f);
            Vec3_Normalise(&forwards);
        }
        pPhysics->bProblemPoly = false;
        Vec3_Set(&pPhysics->problemNormal, 0.0f, 0.0f, 0.0f);
    }
    Vec3_Normalise(&forwards);

    Vec3_ScaleCopy(&upwards, &pPhysics->trackNormal, 0.5f);
    Vec3_AddEq(&upwards, YDir(&pPhysics->mat));
    Vec3_Normalise(&upwards);

    Vec3_Cross(&right, &forwards, &upwards);
    Vec3_Cross(&upwards, &right, &forwards);
    *XDir(&pPhysics->mat) = right;
    *YDir(&pPhysics->mat) = upwards;
    *ZDir(&pPhysics->mat) = forwards;

    Vec3_MulMat(&delta, &pPhysics->frontWheelOffset, &pPhysics->mat);
    Vec3_Sub(&pPhysics->pos, &pPhysics->frontWheelPos, &delta);

    ResetWheelPos(pPhysics);
}

/*
================
PhysicsCompleteFrame
================
*/
static void PhysicsCompleteFrame(sCycle *pCycle)
{
    sPhysics *pPhysics;
    sPhysicsCycleDef *pDef;
    sMat33 mat;
    float tan;
    float desiredLean;
    float leanChange;

    pPhysics = &pCycle->physics;
    pDef = pPhysics->pDef;

    pPhysics->oldPos = pPhysics->pos;
    pPhysics->oldMat = pPhysics->mat;

    tan = pPhysics->speed * pPhysics->steering;

    tan = atanf(-tan);

    if (pPhysics->bSliping == false) {
        desiredLean = pDef->leanScale * tan;
    } else {
        desiredLean = pDef->leanScale * -pPhysics->gripMag * 150.0f;
    }
    leanChange = desiredLean - pPhysics->leanAngle;

    if (leanChange < 0.0f) {
        if (leanChange * pDef->leanRate < pPhysics->leanAngleChange) {
            pPhysics->leanAngleChange = leanChange * pDef->leanRate;
        }
    } else {
        if (leanChange * pDef->leanRate > pPhysics->leanAngleChange) {
            pPhysics->leanAngleChange = leanChange * pDef->leanRate;
        }
    }

    if (leanChange < 0.0f) {
        if (leanChange > pPhysics->leanAngleChange) {
            pPhysics->leanAngleChange = leanChange;
        }
    } else {
        if (leanChange < pPhysics->leanAngleChange) {
            pPhysics->leanAngleChange = leanChange;
        }
    }

    pPhysics->leanAngle += pPhysics->leanAngleChange;

    Mat33_SetRotZFloat(&mat, pPhysics->leanAngle);
    Mat33_Mul(&pPhysics->renderMat, &mat, &pPhysics->mat);
}

/*
================
PhysicsSphereCollision
================
*/
void PhysicsSphereCollision(sPhysics *pPhysics)
{
    sVec3 forwards;
    sVec3 right;
    sVec3 norm;
    sVec3 pos;
    int mtlId;
    int i;
    float obliqueness;
    float dotp;
    float len;

    Vec3_Set(&pPhysics->colSphere[0].pos, 0.0f, 0.8f, 0.0f);
    Vec3_Set(&pPhysics->colSphere[1].pos, 0.0f, 0.4f, 1.0f);
    Vec3_Set(&pPhysics->colSphere[2].pos, 0.0f, 0.4f, -1.0f);
    pPhysics->colSphere[0].radius = 0.6f;
    pPhysics->colSphere[1].radius = 0.39f;
    pPhysics->colSphere[2].radius = 0.39f;

    for (i = 0; i < 3; i++) {
        Vec3_MulMat(&pPhysics->colSphere[i].pos, &pPhysics->colSphere[i].pos, &pPhysics->mat);
        Vec3_AddEq(&pPhysics->colSphere[i].pos, &pPhysics->pos);
        pPhysics->colSphere[i].vel = pPhysics->vel;
    }

    i = XG4ColMultiSphereCast(pPhysics->colSphere, 3, &norm, &mtlId);
    if (i < 0) {
        return;
    }

    if (mtlId == 2 && pPhysics->collidedLastFrame == 9) {
        pPhysics->repeatCollisions++;
        Vec3_ScaleCopy(&right, &norm, pPhysics->repeatCollisions * 0.02f);
        PhysicsApplyDampedForce(pPhysics, &right);
    } else {
        pPhysics->repeatCollisions = 0;
    }

    pPhysics->collidedLastFrame = 10;

    if (mtlId == 2 || i == 0) {
        static u64 lastClunkTime;
        static u64 lastPittCrewTime;

        if (gGameVar.gameTime - lastClunkTime > 200000) {
            pos = pPhysics->colSphere[i].pos;
            Vec3_ScaleAdd(&pos, &norm, -1.0f);
            XG4DemoSoundPlayCollision(&pos);
            lastClunkTime = gGameVar.gameTime;
        }

        if (pPhysics == &CycleGetCycle(0)->physics) {
            if (gGameVar.gameTime - lastPittCrewTime > 2000000) {
                lastPittCrewTime = gGameVar.gameTime;

                if (rand() % 7 == 3) {
                    SndOneShotPlay(4, rand() % 11);
                }
            }
        }
    }

    switch (mtlId) {
    case 1:
        break;
    case 2:
        Vec3_Cross(&forwards, YDir(&pPhysics->mat), &norm);
        Vec3_Normalise(&forwards);
        dotp = Vec3_Dot(&forwards, ZDir(&pPhysics->mat));
        if (dotp < 0.0f) {
            forwards.x = -forwards.x;
            forwards.y = -forwards.y;
            forwards.z = -forwards.z;
            dotp = -dotp;
        }

        obliqueness = dotp;

        Vec3_ScaleAdd(&forwards, &norm, 0.01f);

        Vec3_Cross(&right, &forwards, YDir(&pPhysics->mat));
        Vec3_Normalise(&right);
        Vec3_Normalise(&forwards);
        *XDir(&pPhysics->mat) = right;
        *ZDir(&pPhysics->mat) = forwards;

        ResetWheelPos(pPhysics);

        Vec3_ScaleAdd(&forwards, &norm, 0.03f);
        Vec3_Normalise(&forwards);
        len = Vec3_Len(&pPhysics->vel);
        Vec3_ScaleCopy(&pPhysics->vel, &forwards, len);

        dotp = fabsf(obliqueness);
        dotp *= 0.13f;
        dotp += 0.85f;
        pPhysics->speed *= dotp;
        Vec3_Scale(&pPhysics->vel, dotp);
        break;
    }
}

static int slot = 0;

/*
================
PhysicsZap
================
*/
void PhysicsZap(sPhysics *pPhysics)
{
    static sVec3 pos[200];
    static sMat33 mat[200];
    static sVec3 oldPos[200];
    static sMat33 oldMat[200];
    static sVec3 frontWheelVel[200];
    static sVec3 frontWheelPos[200];
    static bool bFrontWheelContact[200];
    static sVec3 frontWheelContactNorm[200];
    static sVec3 rearWheelVel[200];
    static sVec3 rearWheelPos[200];
    static bool bRearWheelContact[200];
    static sVec3 rearWheelContactNorm[200];
    static sVec3 trackNormal[200];
    static sVec3 vel[200];
    static float speed[200];
    static float leanAngle[200];
    static float leanAngleChange[200];
    static int repeatCollisions[200];
    static int collidedLastFrame[200];

    if (physicsFreezeMode != true) {
        if (physicsFreezeMode == 2) {
            physicsFreezeMode = true;
        }
        slot = (slot + 1) % 200;
        pos[slot] = pPhysics->pos;
        mat[slot] = pPhysics->mat;
        oldPos[slot] = pPhysics->oldPos;
        oldMat[slot] = pPhysics->oldMat;
        frontWheelVel[slot] = pPhysics->frontWheelVel;
        frontWheelPos[slot] = pPhysics->frontWheelPos;
        bFrontWheelContact[slot] = pPhysics->bFrontWheelContact;
        frontWheelContactNorm[slot] = pPhysics->frontWheelContactNorm;
        rearWheelVel[slot] = pPhysics->rearWheelVel;
        rearWheelPos[slot] = pPhysics->rearWheelPos;
        bRearWheelContact[slot] = pPhysics->bRearWheelContact;
        rearWheelContactNorm[slot] = pPhysics->rearWheelContactNorm;
        trackNormal[slot] = pPhysics->trackNormal;
        vel[slot] = pPhysics->vel;
        speed[slot] = pPhysics->speed;
        leanAngle[slot] = pPhysics->leanAngle;
        leanAngleChange[slot] = pPhysics->leanAngleChange;
        repeatCollisions[slot] = pPhysics->repeatCollisions;
        collidedLastFrame[slot] = pPhysics->collidedLastFrame;
    } else {
        if (physicsFreezeMode == true) {
            pPhysics->pos = pos[slot];
            pPhysics->mat = mat[slot];
            pPhysics->oldPos = oldPos[slot];
            pPhysics->oldMat = oldMat[slot];
            pPhysics->frontWheelVel = frontWheelVel[slot];
            pPhysics->frontWheelPos = frontWheelPos[slot];
            pPhysics->bFrontWheelContact = bFrontWheelContact[slot];
            pPhysics->frontWheelContactNorm = frontWheelContactNorm[slot];
            pPhysics->rearWheelVel = rearWheelVel[slot];
            pPhysics->rearWheelPos = rearWheelPos[slot];
            pPhysics->bRearWheelContact = bRearWheelContact[slot];
            pPhysics->rearWheelContactNorm = rearWheelContactNorm[slot];
            pPhysics->trackNormal = trackNormal[slot];
            pPhysics->vel = vel[slot];
            pPhysics->speed = speed[slot];
            pPhysics->leanAngle = leanAngle[slot];
            pPhysics->leanAngleChange = leanAngleChange[slot];
            pPhysics->repeatCollisions = repeatCollisions[slot];
            pPhysics->collidedLastFrame = collidedLastFrame[slot];
        }
    }
}

/*
================
PhysicsCycleControl
================
*/
void PhysicsCycleControl(u32 timeDeltaUS)
{
    u32 cycleNo;
    u32 numCycles;
    sCycle *pCycle;
    sPhysics *pPhysics;

    gPhysicsVar.tickPeriod = 8337;
    UASSERT(1088, timeDeltaUS==gPhysicsVar.tickPeriod);

    numCycles = CycleGetNumCycles();
    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        pCycle = CycleGetCycle(cycleNo);
        pPhysics = &pCycle->physics;

        if (pPhysics->controlMode == PHYSICS_CONTROL_ON) {
            PhysicsZap(pPhysics);
            if (physicsFreezeMode == false) {
                PhysicsUpdateControls(pCycle);
            }
            PhysicsUpdateVelocity(pPhysics);
            PhysicsUpdateMatrix(pPhysics);
        }
    }
    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        pCycle = CycleGetCycle(cycleNo);
        pPhysics = &pCycle->physics;

        if (pPhysics->controlMode == PHYSICS_CONTROL_ON) {
            PhysicsSphereCollision(pPhysics);
        }
    }

    PhysicsBikeBikeCollisions();

    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        pCycle = CycleGetCycle(cycleNo);
        pPhysics = &pCycle->physics;

        if (pPhysics->controlMode == PHYSICS_CONTROL_ON) {
            PhysicsCompleteFrame(pCycle);
        }
    }
}

/*
================
PhysicsBikeBikeCollisions
================
*/
static void PhysicsBikeBikeCollisions(void)
{
    static const sVec3 cycleHalfSize = { 1.5f, 1.5f, 1.5f };
    u32 cycleA;
    u32 cycleB;
    u32 numCycles;
    int sphereA;
    int sphereB;
    sPhysics *pCycleA;
    sPhysics *pCycleB;
    sVec3 minA;
    sVec3 maxA;
    sVec3 minB;
    sVec3 maxB;
    float t;

    numCycles = CycleGetNumCycles();
    for (cycleA = 0; cycleA < numCycles; cycleA++) {
        pCycleA = &CycleGetCycle(cycleA)->physics;
        if (pCycleA->bikeCollisionLastFrame) {
            pCycleA->bikeCollisionLastFrame--;
        }
    }

    for (cycleA = 0; cycleA < numCycles; cycleA++) {
        pCycleA = &CycleGetCycle(cycleA)->physics;
        if (pCycleA->controlMode != PHYSICS_CONTROL_ON) {
            continue;
        }
        Vec3_Sub(&minA, &pCycleA->pos, &cycleHalfSize);
        Vec3_Add(&maxA, &pCycleA->pos, &cycleHalfSize);

        if (pCycleA->vel.x > 0.0f) {
            maxA.x += pCycleA->vel.x;
        } else {
            minA.x += pCycleA->vel.x;
        }
        if (pCycleA->vel.y > 0.0f) {
            maxA.y += pCycleA->vel.y;
        } else {
            minA.y += pCycleA->vel.y;
        }
        if (pCycleA->vel.z > 0.0f) {
            maxA.z += pCycleA->vel.z;
        } else {
            minA.z += pCycleA->vel.z;
        }

        for (cycleB = cycleA + 1; cycleB < numCycles; cycleB++) {
            pCycleB = &CycleGetCycle(cycleB)->physics;
            if (pCycleB->controlMode != PHYSICS_CONTROL_ON) {
                continue;
            }
            Vec3_Sub(&minB, &pCycleB->pos, &cycleHalfSize);
            Vec3_Add(&maxB, &pCycleB->pos, &cycleHalfSize);

            if (pCycleB->vel.x > 0.0f) {
                maxB.x += pCycleB->vel.x;
            } else {
                minB.x += pCycleB->vel.x;
            }
            if (pCycleB->vel.y > 0.0f) {
                maxB.y += pCycleB->vel.y;
            } else {
                minB.y += pCycleB->vel.y;
            }
            if (pCycleB->vel.z > 0.0f) {
                maxB.z += pCycleB->vel.z;
            } else {
                minB.z += pCycleB->vel.z;
            }
            if (maxA.x < minB.x) {
                continue;
            }
            if (minA.x > maxB.x) {
                continue;
            }
            if (maxA.y < minB.y) {
                continue;
            }
            if (minA.y > maxB.y) {
                continue;
            }
            if (maxA.z < minB.z) {
                continue;
            }
            if (minA.z > maxB.z) {
                continue;
            }

            for (sphereA = 0; sphereA < 3; sphereA++) {
                for (sphereB = 0; sphereB < 3; sphereB++) {
                    if (XG4ColSphereSpherePredict(&pCycleA->colSphere[sphereA],
                            &pCycleB->colSphere[sphereB], &t)) {
                        pCycleA->colSphere[sphereA].id = 3;
                        pCycleB->colSphere[sphereB].id = 3;
                        PhysicsBikeBikeCollisionHandler(pCycleA, pCycleB);

                        sphereA = sphereB = 3;
                        break;
                    }
                }
            }
        }
    }
}

/*
================
PhysicsBikeBikeCollisionHandler
================
*/
static void PhysicsBikeBikeCollisionHandler(sPhysics *pPhysicsA, sPhysics *pPhysicsB)
{
    sVec3 relVel;
    sVec3 norm;
    sVec3 impact;
    float spd;

    Vec3_Sub(&relVel, &pPhysicsB->vel, &pPhysicsA->vel);

    Vec3_Sub(&norm, &pPhysicsA->pos, &pPhysicsB->pos);
    Vec3_Normalise(&norm);

    spd = Vec3_Dot(&norm, &relVel);
    if (spd < 0.0f) {
        spd = 0.01f;
    }
    Vec3_ScaleCopy(&impact, &norm, spd);

    Vec3_Scale(&impact, -1.01f);

    PhysicsApplyDirectForce(pPhysicsB, &impact);
    Vec3_Neg(&impact);
    PhysicsApplyDirectForce(pPhysicsA, &impact);
}

/*
================
PhysicsApplyDirectForce
================
*/
void PhysicsApplyDirectForce(sPhysics *pPhysics, sVec3 *pVec)
{
    Vec3_AddEq(&pPhysics->directForce, pVec);
}

/*
================
PhysicsApplyDampedForce
================
*/
void PhysicsApplyDampedForce(sPhysics *pPhysics, sVec3 *pVec)
{
    Vec3_AddEq(&pPhysics->directDampedForce, pVec);
}

/*
================
PhysicsInitCycle
================
*/
void PhysicsInitCycle(sCycle *pCycle, sVec3 *pPos, sMat33 *pMat)
{
    sPhysics *pPhysics = &pCycle->physics;

    memset(pPhysics, 0, sizeof(*pPhysics));

    pPhysics->controlMode = PHYSICS_CONTROL_OFF;
    pPhysics->pos = *pPos;
    pPhysics->mat = *pMat;
    pPhysics->oldPos = *pPos;

    Vec3_Set(&pPhysics->vel, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pPhysics->frontWheelContactNorm, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pPhysics->rearWheelContactNorm, 0.0f, 0.0f, 0.0f);

    pPhysics->pDef = &physicsCycleDef;

    Vec3_Set(&pPhysics->frontWheelOffset, 0.0f, 0.4f, 1.0f);
    Vec3_Set(&pPhysics->rearWheelOffset, 0.0f, 0.4f, -1.0f);
    pPhysics->wheelRadius = 0.4f;

    Vec3_MulMat(&pPhysics->frontWheelPos, &pPhysics->frontWheelOffset, &pPhysics->mat);
    Vec3_AddEq(&pPhysics->frontWheelPos, &pPhysics->pos);
    Vec3_MulMat(&pPhysics->rearWheelPos, &pPhysics->rearWheelOffset, &pPhysics->mat);
    Vec3_AddEq(&pPhysics->rearWheelPos, &pPhysics->pos);
}

sVec3 testStart = { -1103.0f, 686.0f, -752.0f };

sVec3 testEnd = { -1102.0f, 684.0f, -752.0f };

sXG4ColSphere testSphere = { { -1094.15f, 683.599f, -752.44f }, 0.8f, { 2.82f, -0.480002f, 0.0f }, 0 };

/*
================
PhysicsDebugInfo
================
*/
void PhysicsDebugInfo(void)
{
    sCycle *pCycle = CycleGetCycle(0);
    sPhysics *pPhysics = &pCycle->physics;
    int cx;
    int cy;
    int cycleNo;
    sVec3 vec;
    sVec3 delta;
    float t;

    if (gPhysicsVar.bDebugCurves) {
        sControlsCurve curve;
        float x;
        float y;
        float zval;
        int i;

        curve.deadzone = pPhysics->pDef->ABZeroZone;
        curve.fullzone = pPhysics->pDef->ABFullZone;
        curve.ramp1 = pPhysics->pDef->ABRampBot;
        curve.ramp2 = pPhysics->pDef->ABRampTop;
        ControlsCalcInputCurve(&curve, (char *) &pPhysics->pDef->ABtable);

        curve.deadzone = pPhysics->pDef->WBZeroZone;
        curve.fullzone = pPhysics->pDef->WBFullZone;
        curve.ramp1 = pPhysics->pDef->WBRampBot;
        curve.ramp2 = pPhysics->pDef->WBRampTop;
        ControlsCalcInputCurve(&curve, (char *) &pPhysics->pDef->WBtable);

        XDisable(X_BLEND);
        XDisable(X_DEPTH_TEST);
        XSetTexture(0, NULL);

        zval = DebugEnter2DMode();
        XBegin(X_TRIANGLES);

        Debug2DLine(-50.0f, 3.0f, zval, -50.0f, 130.0f, zval, 128, 128, 128);
        Debug2DLine(78.0f, 3.0f, zval, 78.0f, 130.0f, zval, 128, 128, 128);
        Debug2DLine(206.0f, 3.0f, zval, 206.0f, 130.0f, zval, 128, 128, 128);
        Debug2DLine(-50.0f, 3.0f, zval, 206.0f, 3.0f, zval, 128, 128, 128);

        for (i = 0; i < 255; i += 2) {
            x = 206 - i;
            y = pPhysics->pDef->ABtable[i / 2] + 3.0f;
            Debug2DLine(x, y, zval, x, 3.0f, zval, 64, 128, 128);
        }

        for (i = 0; i < 127; i += 2) {
            x = 78 - i;
            y = pPhysics->pDef->WBtable[i] + 3.0f;
            Debug2DLine(x, y, zval, x, 3.0f, zval, 128, 64, 128);
        }

        XEnd();
        DebugExit2DMode();
    }

    if (gPhysicsVar.bDebugInfo == false) {
        return;
    }
    XDisable(X_BLEND);
    XDisable(X_DEPTH_TEST);
    XSetTexture(0, NULL);
    if (0) {
        XG4ColDEBUGDrawColPolys(XG4CameraGetPos(0));
    }

    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(0.5f);
    FontSetColour(0xFFF0F0F0);
    FontSetHorizSpacing(-4);
    cx = 13;
    cy = 3;
    ConPrintf(cx, cy++, false, "Steer: % .2f  Pitch: % .2f  TCombo:% .2f", pPhysics->steering, pPhysics->pitch,
            pPhysics->combothrust);
    ConPrintf(cx, cy++, false, "Thrust:% .2f  AutoAB:% .2f  Brake: % .2f", pPhysics->thrust, pPhysics->airbrake,
            pPhysics->brake);
    cy++;

    ConPrintf(cx, cy++, false, "Spd% 10.3f   %5.1f mph", pPhysics->speed, pPhysics->speed * 225.0f);

    if (pPhysics->bSliping) {
        ConPrintf(cx + 14, cy++, false, "* SLIPING * ");
    }

    XDisable(X_BLEND);
    XDisable(X_DEPTH_TEST);
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    if (0) {
        bool hitpoly;
        sVec3 hitPos;
        sVec3 hitNorm;
        sVec3 vec;
        sVec3 vec1;
        sVec3 vec2;

        XBegin(X_LINES);

        XColor(54, 54, 255, 255);
        XVertex(testStart.x, testStart.y, testStart.z);
        XColor(54, 54, 255, 255);
        XVertex(testEnd.x, testEnd.y, testEnd.z);

        hitpoly = XG4ColRayCast(&testStart, &testEnd, &hitPos, &hitNorm, NULL);
        if (hitpoly) {
            XColor(255, 255, 255, 255);
            XVertex(hitPos.x, hitPos.y, hitPos.z);
            XColor(255, 255, 255, 255);
            XVertex(hitPos.x + hitNorm.x, hitPos.y + hitNorm.y, hitPos.z + hitNorm.z);

            if (!(hitNorm.z >= 0.5)) {
                Vec3_Set(&vec, hitNorm.y, hitNorm.x, hitNorm.z);
            } else {
                Vec3_Set(&vec, hitNorm.x, hitNorm.z, hitNorm.y);
            }
            Vec3_Cross(&vec1, &vec, &hitNorm);
            Vec3_Normalise(&vec1);
            Vec3_Cross(&vec2, &vec1, &hitNorm);
            Vec3_Scale(&vec1, 0.1f);
            Vec3_Scale(&vec2, 0.1f);

            Vec3_Add(&vec, &hitPos, &vec1);
            XColor(255, 255, 0, 255);
            XVertex(vec.x, vec.y, vec.z);
            Vec3_Sub(&vec, &hitPos, &vec1);
            XColor(255, 255, 0, 255);
            XVertex(vec.x, vec.y, vec.z);
            Vec3_Add(&vec, &hitPos, &vec2);
            XColor(255, 255, 0, 255);
            XVertex(vec.x, vec.y, vec.z);
            Vec3_Sub(&vec, &hitPos, &vec2);
            XColor(255, 255, 0, 255);
            XVertex(vec.x, vec.y, vec.z);
        }
        XEnd();
    }

    XBegin(X_LINES);
    vec = pPhysics->pos;
    XColor(255, 255, 255, 255);
    XVertex(vec.x, vec.y, vec.z);
    Vec3_AddEq(&vec, &pPhysics->trackNormal);
    XColor(255, 255, 255, 255);
    XVertex(vec.x, vec.y, vec.z);

    if (pPhysics->bFrontWheelContact) {
        vec = pPhysics->frontWheelPos;
        Vec3_Set(&delta, 0.0f, -pPhysics->wheelRadius, 0.0f);
        Vec3_MulMat(&delta, &delta, &pPhysics->mat);
        Vec3_AddEq(&vec, &delta);
        XColor(255, 255, 255, 255);
        XVertex(vec.x, vec.y, vec.z);
        Vec3_AddEq(&vec, &pPhysics->frontWheelContactNorm);
        XColor(255, 255, 255, 255);
        XVertex(vec.x, vec.y, vec.z);
    }

    if (pPhysics->bRearWheelContact) {
        vec = pPhysics->rearWheelPos;
        Vec3_Set(&delta, 0.0f, -pPhysics->wheelRadius, 0.0f);
        Vec3_MulMat(&delta, &delta, &pPhysics->mat);
        Vec3_AddEq(&vec, &delta);
        XColor(255, 255, 255, 255);
        XVertex(vec.x, vec.y, vec.z);
        Vec3_AddEq(&vec, &pPhysics->rearWheelContactNorm);
        XColor(255, 255, 255, 255);
        XVertex(vec.x, vec.y, vec.z);
    }
    XEnd();
    if (0) {
        Vec3_Add(&vec, &testSphere.pos, &testSphere.vel);
        DebugDrawSphere(&testSphere.pos, testSphere.radius, false, 255, 255, 255);
        DebugDrawSphere(&vec, testSphere.radius, false, 255, 0, 0);

        XBegin(X_LINES);
        XColor(255, 255, 255, 255);
        XVertex(testSphere.pos.x, testSphere.pos.y, testSphere.pos.z);
        XColor(255, 255, 255, 255);
        XVertex(vec.x, vec.y, vec.z);
        XEnd();

        t = XG4ColSphereCast(&testSphere, NULL, NULL);

        if (t >= 0.0f) {
            vec = testSphere.vel;
            Vec3_Scale(&vec, t);
            Vec3_AddEq(&vec, &testSphere.pos);
            DebugDrawSphere(&vec, testSphere.radius, false, 200, 200, 0);
        }
    }

    return;

    for (cycleNo = CycleGetNumCycles() - 1; cycleNo >= 0; cycleNo--) {
        int i;

        pPhysics = &CycleGetCycle(cycleNo)->physics;

        for (i = 0; i < 3; i++) {
            if (pPhysics->colSphere[i].id) {
                pPhysics->colSphere[i].id--;
                DebugDrawSphere(&pPhysics->colSphere[i].pos, pPhysics->colSphere[i].radius, false, 255, 64, 64);
            } else {
                DebugDrawSphere(&pPhysics->colSphere[i].pos, pPhysics->colSphere[i].radius, false, 192, 192, 192);
            }
        }
    }
}

sPhysicsClass gPhysicsVar;

sLevelViewer gLevelViewer;

/*
================
XDir
================
*/
static inline sVec3 *XDir(sMat33 *pMat)
{
    return (sVec3 *) pMat;
}

/*
================
YDir
================
*/
static inline sVec3 *YDir(sMat33 *pMat)
{
    return (sVec3 *) &pMat->Yx;
}

/*
================
ZDir
================
*/
static inline sVec3 *ZDir(sMat33 *pMat)
{
    return (sVec3 *) &pMat->Zx;
}
