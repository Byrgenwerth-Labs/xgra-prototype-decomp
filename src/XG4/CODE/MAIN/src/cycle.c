// cycle.c -- the cycles: creates, moves and draws them, with their effects, shield and lights

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "xai.h"
#include "xg4camera.h"
#include "utility.h"
#include "maths/inc/plane.h"
#include "res/inc/res.h"

static inline void CycleSetPos(sCycle *pCycle, sVec3 *pPos);
static inline void CycleSetMat(sCycle *pCycle, sMat33 *pMat);

char *gpCycleStartTypeString = "CycleStart";

char *gpCycleEndTypeString = "CycleEnd";

/*
================
CycleGetNumCycles
================
*/
u32 CycleGetNumCycles(void)
{
    return gCycleVar.numCycles;
}

/*
================
CycleGetInput
================
*/
sCycleInput *CycleGetInput(u32 playerNo)
{
    sCycle *pCycle;

    pCycle = CycleGetCycle(playerNo);
    if (!pCycle) {
        return NULL;
    }
    return &pCycle->input;
}

/*
================
CycleGetCycle
================
*/
sCycle *CycleGetCycle(u32 playerNo)
{
    sPlayer *pPlayer;

    UASSERT(170, gGameVar.gameState==GAME_STATE_RACE);

    pPlayer = PlayerGetPlayer(playerNo);
    if (!pPlayer) {
        return NULL;
    }

    UASSERT(176, pPlayer->cycleNo==playerNo);
    UASSERT(177, pPlayer->cycleNo<gCycleVar.numCycles);

    return &gCycleVar.cycle[pPlayer->cycleNo];
}

/*
================
CycleCreate
================
*/
void CycleCreate(sPlayer *pPlayer)
{
    sCycle *pCycle;
    sVec3 pos;
    sMat33 mat;
    sVec3 tpos = { 0 };

    gCycleVar.numCycles++;

    UASSERT(214, pPlayer->cycleNo==0xFFFFFFFF);

    pPlayer->cycleNo = pPlayer->playerNo;
    pCycle = &gCycleVar.cycle[pPlayer->cycleNo];
    memset(pCycle, 0, sizeof(*pCycle));
    UASSERT(220, 1 /* a test that is always true: its text is not in the executable */);

    *(s32 *) &pCycle->cycleNo = pPlayer->cycleNo;
    pCycle->pPlayer = pPlayer;

    pCycle->render.pPos = &pCycle->pos;
    pCycle->render.pMat = &pCycle->mat;

    pCycle->pStartTypeString = gpCycleStartTypeString;
    pCycle->pEndTypeString = gpCycleEndTypeString;

    XAIGetGridMat(pPlayer->cycleNo, &mat);
    pos = *XAIGetGridPos(gPlayerVar.numPlayers - pPlayer->cycleNo);

    memset(&pCycle->raceInfo, 0, sizeof(pCycle->raceInfo));

    if (pCycle->cycleNo == 0) {
        pCycle->model = ScriptGetGameVar(4);
    }

    pCycle->model = pPlayer->bikeNo - 1;
    pCycle->subModel = pPlayer->bikeEvo - 1;
    pCycle->teamLivery = rand() % 3;

    pCycle->team = pPlayer->team;

    PhysicsInitCycle(pCycle, &pos, &mat);

    UASSERT(267, gCycleVar.pBikeResource!=NULL);
    pCycle->pCycleResVeffect = gCycleVar.pBikeResource->pBikes[pCycle->model]->pVeffectRes;

    CycleVeffectInit(pCycle);
    CycleWeaponInit(pCycle);
    CycleStatusInit(pCycle);

    ItemsCycleInit(&pCycle->items, pCycle->cycleNo, pCycle->team);

    XAI_InitStartWeapons(pCycle);

    CycleAnimInit(pCycle);

    pCycle->team = rand() % 3;
    pCycle->subModel = 1;
    pCycle->model = 0;
}

bool gBikeShowLODInfo = false;

f32 gBikeHighDis = 10.0f;

f32 gBikeMedDis = 20.0f;

f32 gBikeLowDis = 200.0f;

f32 gBikeBounceMag = 0.09f;

f32 gBikeBounceMagAdd = -0.05f;

f32 gBikeMaxPitch = 0.07f;

f32 gBikeWheelieMaxSpeedMPH = 120.0f;

f32 gBikeMaxWheelieAngle = 0.4f;

f32 gBikeWheelieRiseRate = 0.007f;

f32 gBikeWheelieFallRate = 0.01f;

f32 gBikeBlurWheelMPH = 20.0f;

u32 gBikeTeamLivery = 0;

u32 gBikeTier = 0;

u32 gBikeModel = 0;

f32 gFORWARDFRACTION_SCALER = 10.0f;

/*
================
CycleUpdatePosMat
================
*/
void CycleUpdatePosMat(sCycle *pCycle)
{
    sMat33 mat;
    sMat33 m33;
    sVec3 offset;
    sVec3 pos;
    sVec3 v1;
    sVec3 v2;
    sVec3 w1;
    sVec3 w2;
    sPhysics *pPhysics;
    float fwdspeed;
    sCycleRenderInfo *pRender;
    static bool AINULL = false;
    sPlayer *pPlayer;
    sAIBikeDetails *pBikeDetails;

    pPlayer = PlayerGetPlayer(pCycle->cycleNo);
    pBikeDetails = &gAIVar.raceAIBikeDetails[pPlayer->cycleNo];

    UASSERT(334, DEBUGValidateCycle(pCycle));

    if (pCycle->physics.controlMode == PHYSICS_CONTROL_OFF) {
        CycleSetPos(pCycle, &pBikeDetails->pos);
        CycleSetMat(pCycle, &pBikeDetails->mat);

        pRender = &pCycle->render;
        Vec3_Set(&pRender->frontWheelPos, 0.0f, 0.4f, 1.0f);
        Vec3_Set(&pRender->rearWheelPos, 0.0f, 0.4f, -1.0f);
        Mat33_SetIdentity(&pRender->rearWheelMat);
        Mat33_SetIdentity(&pRender->frontWheelMat);

        pCycle->physics.speed = pBikeDetails->currentSpeed;
    } else {
        pPhysics = &pCycle->physics;
        pRender = &pCycle->render;

        mat = pPhysics->renderMat;
        pos = pPhysics->pos;

        if (pCycle->physics.speed < gBikeWheelieMaxSpeedMPH / 225.0f && pCycle->input.thrust >= 0.99f
                && pCycle->input.pitch < -120) {
            float x;

            x = pCycle->wheelie / gBikeMaxWheelieAngle;

            pCycle->wheelie += (1.0f - x) * gBikeWheelieRiseRate * (1.0f - x);
        } else {
            pCycle->wheelie -= gBikeWheelieFallRate;
        }
        if (pCycle->wheelie < 0.0f) {
            pCycle->wheelie = 0.0f;
        }
        if (pCycle->wheelie > gBikeMaxWheelieAngle) {
            pCycle->wheelie = gBikeMaxWheelieAngle;
        }

        Vec3_Set(&v1, 0.0f, 0.4f, -1.0f);
        Vec3_MulMat(&v1, &v1, &mat);

        Mat33_SetRotXFloat(&m33, -pCycle->wheelie);
        Mat33_Mul(&mat, &m33, &mat);

        Vec3_Set(&v2, 0.0f, 0.4f, -1.0f);
        Vec3_MulMat(&v2, &v2, &mat);
        Vec3_Sub(&offset, &v1, &v2);
        Vec3_AddEq(&pos, &offset);

        pPhysics = &pCycle->physics;
        pRender = &pCycle->render;

        mat = pPhysics->renderMat;
        pos = pPhysics->pos;

        if (pCycle->physics.speed < gBikeWheelieMaxSpeedMPH / 225.0f && pCycle->input.thrust >= 0.99f
                && pCycle->input.pitch < -120) {
            pCycle->wheelie += gBikeWheelieRiseRate;
        } else {
            pCycle->wheelie -= gBikeWheelieFallRate;
        }
        if (pCycle->wheelie < 0.0f) {
            pCycle->wheelie = 0.0f;
        }
        if (pCycle->wheelie > gBikeMaxWheelieAngle) {
            pCycle->wheelie = gBikeMaxWheelieAngle;
        }

        Vec3_Set(&v1, 0.0f, 0.4f, -1.0f);
        Vec3_MulMat(&v1, &v1, &mat);

        Mat33_SetRotXFloat(&m33, -pCycle->wheelie);
        Mat33_Mul(&mat, &m33, &mat);

        Vec3_Set(&v2, 0.0f, 0.4f, -1.0f);
        Vec3_MulMat(&v2, &v2, &mat);
        Vec3_Sub(&offset, &v1, &v2);
        Vec3_AddEq(&pos, &offset);

        Vec3_Set(&w1, 0.0f, 0.4f, 1.0f);
        Vec3_Set(&w2, 0.0f, 0.4f, -1.0f);
        Vec3_MulMat(&w1, &w1, &mat);
        Vec3_MulMat(&w2, &w2, &mat);

        Vec3_Set(&v1, 0.0f, 0.4f, 0.0f);
        Vec3_MulMat(&v1, &v1, &mat);

        Mat33_SetRotXFloat(&m33, pCycle->pitch);
        Mat33_Mul(&mat, &m33, &mat);

        Vec3_Set(&v2, 0.0f, 0.4f, 0.0f);
        Vec3_MulMat(&v2, &v2, &mat);
        Vec3_Sub(&offset, &v1, &v2);
        Vec3_AddEq(&pos, &offset);

        CycleSetMat(pCycle, &mat);
        CycleSetPos(pCycle, &pos);

        Vec3_MulMatTransp(&pRender->frontWheelPos, &w1, &mat);
        Vec3_MulMatTransp(&pRender->rearWheelPos, &w2, &mat);

        fwdspeed = Vec3_Dot(&pPhysics->vel, (sVec3 *) &pPhysics->mat.Zx);
        if (gBikeBlurWheelMPH / 225.0f < fwdspeed) {
            pRender->bBlurWheel = true;
        } else {
            pRender->bBlurWheel = false;
        }
        pRender->wheelRotAngle += fwdspeed / 0.4f;
        pRender->wheelRotAngle -= (int) (pRender->wheelRotAngle / DEG2RAD(360.0f)) * DEG2RAD(360.0f);

        Mat33_SetRotXFloat(&pRender->frontWheelMat, pRender->wheelRotAngle);
        pRender->rearWheelMat = pRender->frontWheelMat;

        if (pPlayer->cycleNo) {
            if (!pBikeDetails->pTargetNode || !pBikeDetails->pLastNode || !gLevelVar.pLevelRes->pAINodes) {
                if (AINULL == false) {
                    DebugPrintf(0xDFFFFFFF, "\nSHIT!!! AI NODES ARE NULL!!!!");
                    DebugPrintf(0xDFFFFFFF, "\nSHIT!!! AI NODES ARE NULL!!!!");
                    DebugPrintf(0xDFFFFFFF, "\nSHIT!!! AI NODES ARE NULL!!!!");
                    AINULL = true;
                }
                return;
            }

            if (pPhysics->speed != 0.0f) {
                f32 start;
                f32 end;
                f32 forwardFraction;

                forwardFraction = pPhysics->speed / pBikeDetails->node2nodeDistance
                        * (pBikeDetails->splineFrac2 - pBikeDetails->splineFrac1);

                forwardFraction *= gFORWARDFRACTION_SCALER;
                start = pBikeDetails->splineFrac - forwardFraction;
                end = pBikeDetails->splineFrac + forwardFraction;

                if (start < 0.0f) {
                    start += 1.0f;
                }
                XAIGet_t_Pos(pPlayer->cycleNo, pBikeDetails, &pPhysics->pos, start, end);
            }
        }
    }
}

/*
================
CycleEnableCycles
================
*/
void CycleEnableCycles(void)
{
    u32 cycleNo;

    for (cycleNo = 0; cycleNo < CycleGetNumCycles(); cycleNo++) {
        gCycleVar.cycle[cycleNo].physics.controlMode = PHYSICS_CONTROL_ON;
    }
}

/*
================
CycleUpdateCycles
================
*/
void CycleUpdateCycles(u32 timeDeltaUS)
{
    u32 cycleNo;
    u32 numCycles;
    sCycle *pCycle;

    if (gGameVar.gameState != GAME_STATE_RACE) {
        return;
    }
    numCycles = CycleGetNumCycles();

    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        pCycle = CycleGetCycle(cycleNo);

        UASSERT(599, DEBUGValidateCycle(pCycle));

        PlayerUpdateInput(pCycle->pPlayer);
        pCycle->pitch = pCycle->input.pitch * gBikeMaxPitch / 127.0f;
    }

    PhysicsCycleControl(timeDeltaUS);

    gAIDEBUG_TIMER[0] = GetTimeUS();

    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        pCycle = CycleGetCycle(cycleNo);
        CycleUpdatePosMat(pCycle);
    }

    XAICalcBike2BikeSqDistances();

    gAIDEBUG_TIMER[0] = GetTimeUS() - gAIDEBUG_TIMER[0];

    gUpdateNearest_t_pos_Counter++;

    if (gUpdateNearest_t_pos_Counter >= numCycles) {
        gUpdateNearest_t_pos_Counter = 1;
    }

    for (cycleNo = 0; cycleNo < numCycles; cycleNo++) {
        f32 gameTime;

        gameTime = gGameVar.gameTime / 1000.0f;
        pCycle = CycleGetCycle(cycleNo);

        CycleWeaponUpdate(pCycle, gameTime);

        CycleVeffectUpdate(pCycle, gameTime);

        CycleItemsAction(pCycle, gameTime);

        CycleStatusUpdate(pCycle, gameTime);

        CycleAnimUpdate(pCycle, gGameVar.gameTime);
    }
}

/*
================
CycleVeffectInit
================
*/
void CycleVeffectInit(sCycle *pCycle)
{
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    sVec3 offset = { 0.0f, 0.0f, 10.0f };

    UASSERT(675, DEBUGValidateCycle(pCycle));

    UASSERT(677, pCycle->pCycleResVeffect);

    gAIDEBUG_BreakPoint = 0;

    if (pCycle->pCycleResVeffect->pHeadlights) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pHeadlights->num; ct++) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pHeadlights->vr + ct;

            pCycle->veffectInfo.pHeadlight[ct] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pHeadlight[ct], 0);
        }
    }

    if (pCycle->pCycleResVeffect->pBrakelights) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pBrakelights->num; ct++) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pBrakelights->vr + ct;

            pCycle->veffectInfo.pBrakeLights[ct] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pBrakeLights[ct], 0);
        }
    }

    if (pCycle->pCycleResVeffect->pEngineTrailLeft) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineTrailLeft->num; ct++) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pEngineTrailLeft->vr + ct;

            pCycle->veffectInfo.pEngineTrailLeft[ct] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pEngineTrailLeft[ct], 0);
        }
    }

    if (pCycle->pCycleResVeffect->pEngineTrailRight) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineTrailRight->num; ct++) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pEngineTrailRight->vr + ct;

            pCycle->veffectInfo.pEngineTrailRight[ct] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pEngineTrailRight[ct], 0);
        }
    }

    if (pCycle->pCycleResVeffect->pEngineConeLeft) {
        u8 i;

        for (i = 0; i < pCycle->pCycleResVeffect->pEngineConeLeft->num; i++) {
            sVeffectEngineCones *pSpriteInfo;
            sCycleVR2 *pCycleVR2;

            pCycleVR2 = &pCycle->pCycleResVeffect->pEngineConeLeft->vr + i;
            pCycle->veffectInfo.pEngineConeLeft[i] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pEngineConeLeft[i], 0);

            pSpriteInfo = pCycleVR2->pVeffect->pMiscInfo;

            for (ct = 0; ct < pSpriteInfo->numSprites; ct++) {
                pSpriteInfo->scale[ct] = 1.0f;

                pSpriteInfo->scale[ct] -= ct / 12.0f;
            }
        }
    }

    if (pCycle->pCycleResVeffect->pEngineConeRight) {
        u8 i;

        for (i = 0; i < pCycle->pCycleResVeffect->pEngineConeRight->num; i++) {
            sVeffectEngineCones *pSpriteInfo;
            sCycleVR2 *pCycleVR2;

            pCycleVR2 = &pCycle->pCycleResVeffect->pEngineConeRight->vr + i;
            pCycle->veffectInfo.pEngineConeRight[i] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2, &norm, 0,
                    &pCycle->veffectInfo.pEngineConeRight[i], 0);

            pSpriteInfo = pCycleVR2->pVeffect->pMiscInfo;

            for (ct = 0; ct < pSpriteInfo->numSprites; ct++) {
                pSpriteInfo->scale[ct] = 1.0f;

                pSpriteInfo->scale[ct] -= ct / 12.0f;
            }
        }
    }

    if (pCycle->pCycleResVeffect->pMisc) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pMisc->num; ct++) {
            pCycle->veffectInfo.pMisc[ct] = NULL;
        }
    }

    if (pCycle->pCycleResVeffect->pExplosion) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pExplosion->num; ct++) {
            pCycle->veffectInfo.pExplosion[ct] = NULL;
        }
    }
}

/*
================
CycleVeffectDust
================
*/
void CycleVeffectDust(sCycle *pCycle)
{
    s32 ct;

    UASSERT(846, DEBUGValidateCycle(pCycle));

    if (!pCycle->pCycleResVeffect->pMisc) {
        return;
    }

    if (pCycle->physics.trackColType == 4) {
        f32 valueRate = 0.0f;

        if (pCycle->physics.speed != 0.0f) {
            valueRate = -1.0f / (pCycle->physics.speed * 180.0f);
        }

        if (!pCycle->veffectInfo.pMisc[0]) {
            sVec3 norm;
            sCycleVR2 *pCycleVR2;

            pCycleVR2 = &pCycle->pCycleResVeffect->pMisc->vr;

            Vec3_Copy(&norm, &pCycle->physics.rearWheelContactNorm);
            if (pCycle->physics.rearWheelContactNorm.x == 0.0f && pCycle->physics.rearWheelContactNorm.y == 0.0f
                    && pCycle->physics.rearWheelContactNorm.z == 0.0f) {
                norm.y = 1.0f;
            }

            pCycle->veffectInfo.pMisc[0] =
                    VeffectAdd((u32) pCycleVR2->pVeffect, pCycle, (sVec3 *) pCycleVR2,
                    &pCycle->physics.rearWheelContactNorm, 0, &pCycle->veffectInfo.pMisc, 4);
        }

        if (valueRate > 1.0f) {
            valueRate = 1.0f;
        }
        if (valueRate < 0.05f && pCycle->physics.speed > 0.1f) {
            valueRate = 0.05f;
        }

        UASSERT(910, pCycle->veffectInfo.pMisc[0]->pPsys[0]);

        VeffectUpdateParams(pCycle->veffectInfo.pMisc[0], 0, valueRate, 1);
    } else {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pMisc->num; ct++) {
            if (pCycle->veffectInfo.pMisc[ct]) {
                VeffectStop(pCycle->veffectInfo.pMisc[ct], 0);
            }
        }
    }
}

f32 AB_scale_factor = 20.0f;

f32 AB_MinSpeed = 0.02f;

/*
================
CycleVeffectUpdate
================
*/
void CycleVeffectUpdate(sCycle *pCycle, f32 timeDelta)
{
    sPlayer *pPlayer;
    f32 currentSpeed = 0.0f;
    u8 ct;
    u8 firstTimeIn;

    firstTimeIn = 0;

    UASSERT(960, DEBUGValidateCycle(pCycle));

    CycleVeffectDust(pCycle);

    if (pCycle->status.explosion.active) {
        VeffectBikeExplosion(pCycle, timeDelta, 1);
    }

    pPlayer = PlayerGetPlayer(pCycle->cycleNo);

    if (gAIDEBUG_BreakPoint) {
        return;
    }

    if (gAIVar.raceAIBikeDetails[pCycle->cycleNo].bikeFlags & 1) {
        return;
    }

    if (pPlayer && pPlayer->playerType == PLAYER_HUMAN) {
        currentSpeed = pCycle->physics.speed;
    } else {
        currentSpeed = gAIVar.raceAIBikeDetails[pCycle->cycleNo].currentSpeed;
    }

    if (pCycle->veffectInfo.pEngineTrailLeft[0]) {
        sVec3 d;
        f32 CameraDistance;
        f32 TravelDistance;

        CameraDistance = 0.0f;
        TravelDistance = 0.0f;

        if (pCycle->cycleNo == 4) {
            firstTimeIn = 1;
        }

        if (currentSpeed != 0.0f) {
            if (pPlayer && pPlayer->playerType == PLAYER_HUMAN) {
                TravelDistance = pCycle->physics.speed;
            } else {
                Vec3_Sub(&d, pCycle->veffectInfo.pEngineTrailLeft[0]->pXYZs,
                        &pCycle->veffectInfo.pEngineTrailLeft[0]->pXYZs[1]);
                TravelDistance = Vec3_Len(&d);
            }

            Vec3_Sub(&d, &pCycle->pos, &gXG4CameraVar.XG4Camera[0].bikeCamPos);

            CameraDistance = Vec3_LenSquared(&d);
        }

        if (pCycle->veffectInfo.pEngineGlow[0]) {
            sVeffectSprite *pSpriteInfo = pCycle->veffectInfo.pEngineGlow[0]->pMiscInfo;
            f32 scale_factor;

            scale_factor = AB_scale_factor / 10.0f;

            pCycle->veffectInfo.pEngineGlow[0]->scale = 0.0f;

            if (pSpriteInfo) {
                if (currentSpeed > AB_MinSpeed) {
                    pCycle->veffectInfo.pEngineGlow[0]->scale = 1.25f;

                    pCycle->veffectInfo.pEngineGlow[0]->scale += currentSpeed * scale_factor;

                    if (pCycle->veffectInfo.pEngineGlow[0]->scale > scale_factor) {
                        pCycle->veffectInfo.pEngineGlow[0]->scale = scale_factor;
                    }

                    if (CameraDistance >= 250000.0f) {
                        pCycle->veffectInfo.pEngineGlow[0]->scale = 8.0f;
                    } else {
                        pCycle->veffectInfo.pEngineGlow[0]->scale += CameraDistance / 250000.0f * 8.0f;
                    }
                }
            }

            for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineGlow->num; ct++) {
                pCycle->veffectInfo.pEngineGlow[ct]->scale = pCycle->veffectInfo.pEngineGlow[0]->scale;
            }
        }

        if (pCycle->veffectInfo.pEngineConeLeft[0] || pCycle->veffectInfo.pEngineConeRight[0]) {
            s32 i;

            for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineConeLeft->num; ct++) {
                sVeffect *pConeLeft = pCycle->veffectInfo.pEngineConeLeft[ct];
                sVeffect *pConeRight = pCycle->veffectInfo.pEngineConeRight[ct];
                sVeffectEngineCones *pSpriteInfoLeft;
                sVeffectEngineCones *pSpriteInfoRight;

                pSpriteInfoLeft = pConeLeft->pMiscInfo;
                pSpriteInfoRight = pConeRight->pMiscInfo;

                for (i = 0; i < pSpriteInfoLeft->numSprites; i++) {
                    if (pConeLeft) {
                        pSpriteInfoLeft->scale[i] -= 1.0f / 12.0f;

                        if (pSpriteInfoLeft->scale[i] <= 0.0f) {
                            pSpriteInfoLeft->scale[i] = 1.0f;
                        }
                    }
                    if (pConeRight) {
                        pSpriteInfoRight->scale[i] -= 1.0f / 12.0f;

                        if (pSpriteInfoRight->scale[i] <= 0.0f) {
                            pSpriteInfoRight->scale[i] = 1.0f;
                        }
                    }
                }
            }
        }
        {
            sVeffectSprite *pSpriteInfo;

            pSpriteInfo = pCycle->veffectInfo.pEngineTrailLeft[0]->pMiscInfo;

            pCycle->veffectInfo.pEngineTrailLeft[0]->scale = 0.0f;

            if (pSpriteInfo) {
                pCycle->veffectInfo.pEngineTrailLeft[0]->scale = 0.0001f;

                pCycle->veffectInfo.pEngineTrailLeft[0]->scale += currentSpeed * AB_scale_factor;

                if (pCycle->veffectInfo.pEngineTrailLeft[0]->scale > AB_scale_factor) {
                    pCycle->veffectInfo.pEngineTrailLeft[0]->scale = AB_scale_factor;
                }

                pCycle->veffectInfo.pEngineTrailLeft[0]->scale += TravelDistance / 250000.0f * 8.0f;
                pCycle->veffectInfo.pEngineTrailLeft[0]->scale /= 3.0f;
            }

            for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineTrailLeft->num; ct++) {
                pCycle->veffectInfo.pEngineTrailLeft[ct]->scale = pCycle->veffectInfo.pEngineTrailLeft[0]->scale;
                pCycle->veffectInfo.pEngineTrailRight[ct]->scale = pCycle->veffectInfo.pEngineTrailLeft[0]->scale;
            }
        }
    }
}

/*
================
CycleVeffectTerm
================
*/
void CycleVeffectTerm(sCycle *pCycle)
{
    s32 ct;

    UASSERT(1155, DEBUGValidateCycle(pCycle));

    if (pCycle->pCycleResVeffect->pHeadlights) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pHeadlights->num; ct++) {
            if (pCycle->veffectInfo.pHeadlight[ct]) {
                VeffectStop(pCycle->veffectInfo.pHeadlight[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pBrakelights) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pBrakelights->num; ct++) {
            if (pCycle->veffectInfo.pBrakeLights[ct]) {
                VeffectStop(pCycle->veffectInfo.pBrakeLights[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pEngineGlow) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineGlow->num; ct++) {
            if (pCycle->veffectInfo.pEngineGlow[ct]) {
                VeffectStop(pCycle->veffectInfo.pEngineGlow[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pEngineConeLeft) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineConeLeft->num; ct++) {
            if (pCycle->veffectInfo.pEngineConeLeft[ct]) {
                VeffectStop(pCycle->veffectInfo.pEngineConeLeft[ct], 0);
            }
        }
    }
    if (pCycle->pCycleResVeffect->pEngineConeRight) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineConeRight->num; ct++) {
            if (pCycle->veffectInfo.pEngineConeRight[ct]) {
                VeffectStop(pCycle->veffectInfo.pEngineConeRight[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pEngineTrailLeft) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineTrailLeft->num; ct++) {
            if (pCycle->veffectInfo.pEngineTrailLeft[ct]) {
                VeffectStop(pCycle->veffectInfo.pEngineTrailLeft[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pEngineTrailRight) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pEngineTrailRight->num; ct++) {
            if (pCycle->veffectInfo.pEngineTrailRight[ct]) {
                VeffectStop(pCycle->veffectInfo.pEngineTrailRight[ct], 0);
            }
        }
    }

    if (pCycle->pCycleResVeffect->pMisc) {
        for (ct = 0; ct < pCycle->pCycleResVeffect->pMisc->num; ct++) {
            if (pCycle->veffectInfo.pMisc[ct]) {
                VeffectStop(pCycle->veffectInfo.pMisc[ct], 0);
            }
        }
    }
}

/*
================
CycleWeaponInit
================
*/
void CycleWeaponInit(sCycle *pCycle)
{
    pCycle->weaponInfo.canFire = 0;
    pCycle->weaponInfo.empHitMe = -1;
    pCycle->weaponInfo.lockBikes = 0;
    pCycle->weaponInfo.pEMPVeffect = NULL;
    pCycle->weaponInfo.smokeHitMe = 0;
    pCycle->weaponInfo.smokeHitMePlayers = 0;
    pCycle->weaponInfo.pSmokeVeffect = NULL;
    pCycle->weaponInfo.leeched = 0;
}

/*
================
CycleWeaponUpdate
================
*/
void CycleWeaponUpdate(sCycle *pCycle, f32 time)
{
    UASSERT(1279, DEBUGValidateCycle(pCycle));

    if (!pCycle->items.active) {
        return;
    }

    WeaponSelect(pCycle->cycleNo, &pCycle->input, time);

    WeaponControls(pCycle->items.pPrimary, pCycle->pPlayer->playerNo, &pCycle->input, 0, time);

    ItemsSecondarySelect(&pCycle->items, pCycle->pPlayer->playerNo, &pCycle->input, time);

    WeaponControls(pCycle->items.pSecondary, pCycle->pPlayer->playerNo, &pCycle->input, 1, time);
}

/*
================
CycleWeaponTerm
================
*/
void CycleWeaponTerm(sCycle *pCycle)
{
}

/*
================
CycleItemsAction
================
*/
void CycleItemsAction(sCycle *pCycle, f32 time)
{
    UASSERT(1319, DEBUGValidateCycle(pCycle));

    if (time > gItemsVar.activateTime) {
        pCycle->items.active = 1;
    }

    if (pCycle->items.pSecondary) {
        if (!pCycle->items.pSecondary->pWeapon && pCycle->items.pSecondary->fired) {
            if (pCycle->items.pSecondary->type == pCycle->items.secondaryHeld) {
                pCycle->items.secondaryHeld = -1;
            }
            pCycle->items.secondaryActive = 0;
            pCycle->items.pSecondary = NULL;
        }
    }

    if (pCycle->items.fullShield) {
        if (time > pCycle->items.fullShieldTimeStep) {
            pCycle->items.fullShieldTimeStep = time + 100.0f;
            pCycle->status.shieldEnergy += pCycle->status.shieldMax / 10;

            if (pCycle->status.shieldEnergy > pCycle->status.shieldMax) {
                pCycle->status.shieldEnergy = pCycle->status.shieldMax;
                pCycle->items.fullShield = 0;
                pCycle->items.secondaryHeld = -1;
                pCycle->items.secondaryActive = 0;
            }
        }
    }

    if (pCycle->items.speedIncrease) {
        if (pCycle->items.speedIncrease == 1) {
            if (time > pCycle->items.speedIncreaseTimeStep) {
                pCycle->items.speedIncreaseTimeStep = time + 100.0f;
                pCycle->items.speedIncreaseValue += 2.0f;

                if (pCycle->items.speedIncreaseValue >= 20.0f) {
                    pCycle->items.speedIncreaseValue = 20.0f;
                    pCycle->items.speedIncrease = 2;
                    pCycle->items.speedIncreaseTimeStep = pCycle->items.speedIncreaseTime - 1000.0f;
                }
            }
        }

        if (pCycle->items.speedIncrease == 2) {
            if (time >= pCycle->items.speedIncreaseTimeStep) {
                pCycle->items.speedIncrease = 3;
                pCycle->items.speedIncreaseTimeStep += 100.0f;
            }
        }

        if (pCycle->items.speedIncrease == 3) {
            if (time > pCycle->items.speedIncreaseTimeStep) {
                pCycle->items.speedIncreaseTimeStep = time + 100.0f;
                pCycle->items.speedIncreaseValue -= 2.0f;

                if (pCycle->items.speedIncreaseValue <= 0.0f) {
                    pCycle->items.speedIncreaseValue = 0.0f;
                    pCycle->items.speedIncrease = 0;
                    pCycle->items.secondaryHeld = -1;
                    pCycle->items.secondaryActive = 0;
                }
            }
        }
    }

    if (pCycle->items.invincible != 0.0f) {
        if (time > pCycle->items.invincibleTime) {
            pCycle->items.invincible = 0.0f;
            pCycle->items.invincibleTime = 0.0f;
            pCycle->items.secondaryHeld = -1;
            pCycle->items.secondaryActive = 0;
        }
    }
}

/*
================
CycleStatusInit
================
*/
void CycleStatusInit(sCycle *pCycle)
{
    pCycle->status.shieldMax = 1000;
    pCycle->status.bodyMax = 1000;
    pCycle->status.shieldEnergy = 1000;
    pCycle->status.bodyEnergy = 1000;
    pCycle->status.weaponEnergy = 1000;
    pCycle->status.weaponMax = 1000;

    pCycle->status.alive = 0;
}

/*
================
CycleStatusUpdate
================
*/
void CycleStatusUpdate(sCycle *pCycle, f32 time)
{
    UASSERT(1467, DEBUGValidateCycle(pCycle));

    if (pCycle->weaponInfo.leeched) {
        if (pCycle->status.alive == 0) {
            s32 damage = (pCycle->status.shieldMax * 0.002f);

            CycleDamageReceive(pCycle, damage, 0);

            damage = (pCycle->status.weaponMax * 0.002f);
            pCycle->status.weaponEnergy -= damage;
            if (pCycle->status.weaponEnergy < 0) {
                pCycle->status.weaponEnergy = 0;
            }
        }
    }
}

/*
================
CycleDamageReceive
================
*/
void CycleDamageReceive(sCycle *pCycle, s32 damage, s32 quad)
{
    s32 overflow = 0;

    UASSERT(1496, DEBUGValidateCycle(pCycle));

    if (quad) {
        damage *= 4;
    }

    if (pCycle->items.invincible != 0.0f) {
        return;
    }

    if (pCycle->status.shieldEnergy) {
        pCycle->status.shieldEnergy -= damage;

        if (pCycle->status.shieldEnergy < 0) {
            overflow = -pCycle->status.shieldEnergy;
            pCycle->status.bodyEnergy -= overflow;

            pCycle->status.shieldEnergy = 0;

            UASSERT(1521, pCycle->status.bodyEnergy > 0);
        }
        return;
    }

    if (pCycle->status.bodyEnergy) {
        pCycle->status.bodyEnergy -= damage;

        if (pCycle->status.bodyEnergy <= 0) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pExplosion->vr;
            sVec3 norm = { 0.0f, 1.0f, 0.0f };

            Vec3_MulMat(&norm, &norm, &pCycle->mat);

            pCycle->status.bodyEnergy = 0;

            pCycle->status.alive = 1;
            CycleVeffectTerm(pCycle);
            {
                sVec3 norm = { 0.0f, 1.0f, 0.0f };
                sWeaponResVeffect2 *pRes;

                pRes = (sWeaponResVeffect2 *) &gWeaponVar.pRes->pLev_Gunturret->coreData.pVeffectRes[1].vef.offset.z;
                VeffectAdd((u32) pRes->pVeffectRes, NULL, &pCycle->pos, &norm, 4, NULL, 0);
            }

            VeffectBikeExplosion(pCycle, gGameVar.gameTime / 1000.0f, 0);
        }
    }
}

/*
================
CycleFreeBikeRes
================
*/
void CycleFreeBikeRes(void)
{
    sGameCoreRes *pCoreRes;

    pCoreRes = gGameVar.pCoreRes;

    if (pCoreRes->pStreamedBikes && ResIsStreamLoaded(&pCoreRes->pStreamedBikes)) {
        UASSERT(1588, pCoreRes->pStreamedBikes==gCycleVar.pBikeResource);
        gCycleVar.pBikeResource = NULL;
        ResStreamFree(pCoreRes, &pCoreRes->pStreamedBikes);
    } else {
        UASSERT(1594, gCycleVar.pBikeResource ==NULL);
    }
}

/*
================
CycleLoadBikeRes
================
*/
bool CycleLoadBikeRes(void)
{
    sGameCoreRes *pCoreRes;

    pCoreRes = gGameVar.pCoreRes;

    if (!ResIsStreamLoaded(&pCoreRes->pStreamedBikes)) {
        ResStreamLoad(pCoreRes, &pCoreRes->pStreamedBikes, NULL);

        if (ResIsStreamLoaded(&pCoreRes->pStreamedBikes)) {
            gCycleVar.pBikeResource = pCoreRes->pStreamedBikes;
            return true;
        }
    }

    return false;
}

f32 gMJARadius = 80.0f;

f32 gMJAR = 0.7f;

f32 gMJAG = 0.8f;

f32 gMJAB = 1.0f;

/*
================
CycleRenderBike
================
*/
void CycleRenderBike(sCycle *pCycle)
{
    sVec3 *pPos;
    sBikeXMDList *pBikeXMDList;
    sMat44 m44;
    f32 distance;
    sMat33 *pRot;
    s32 i;
    s32 modelNo;
    s32 LODLevel;
    sSingleBikeRes *pBikeRes;
    sLightingData lightData;
    f32 speedScale;
    s32 visresult;
    sVec3 min;
    sVec3 max;
    s32 minusl;

    LODLevel = 0;

    minusl = 0;

    pCycle->model = gBikeModel;
    pCycle->teamLivery = gBikeTeamLivery;
    pCycle->subModel = gBikeTier;

    UASSERT(1680, DEBUGValidateCycle(pCycle));

    if (pCycle->status.alive == 2) {
        return;
    }

    pPos = &pCycle->pos;
    pRot = &pCycle->mat;

    distance = Vec3_Distance(gWorldRender.pCameraPos, pPos);

    if (distance <= gBikeHighDis) {
        LODLevel = 2;
    } else {
        if (distance <= gBikeMedDis) {
            LODLevel = 1;
        } else {
            if (distance <= gBikeLowDis) {
                LODLevel = 0;
            } else {
                return;
            }
        }
    }
    min.x = pCycle->pos.x + -1.5f;
    min.y = pCycle->pos.y + *(float *) "";
    min.z = pCycle->pos.z + -1.6f;
    max.x = pCycle->pos.x + 1.5f;
    max.y = pCycle->pos.y + 1.5f;
    max.z = pCycle->pos.z + 1.6f;

    visresult = WorldCullVisibilityAABB(&min, &max);

    if (visresult == 2) {
        XEnable(X_CLIPPING);
    } else {
        if (visresult == 1) {
            XDisable(X_CLIPPING);
        } else {
            return;
        }
    }

    if (pCycle->pPlayer->playerType == PLAYER_HUMAN) {
        speedScale = pCycle->physics.speed;
    } else {
        speedScale = gAIVar.raceAIBikeDetails[pCycle->cycleNo].currentSpeed;
    }
    if (speedScale > 1.0f) {
        speedScale = 1.0f;
    }

    if (gBikeShowLODInfo) {
        FontSetDefaults();
        ConSetFont(*gFontVar.pResidentFonts->ppFontList);
        FontSetWidthScale(0.5f);
        ConPrintf(2, 25, true, "Bike Dis : %.1f   LOD : %d", distance, LODLevel);
    }

    modelNo = pCycle->model;
    pBikeRes = gCycleVar.pBikeResource->pBikes[modelNo];

    pBikeXMDList = pBikeRes->pLODBike[LODLevel];

    if (!pBikeXMDList) {
        return;
    }
    UASSERT(1766, pBikeXMDList);

    if (LODLevel == 2 || LODLevel == 1) {
        DynLightingSetDynamicLight((u32) pCycle, pPos, gMJARadius, gMJAR * speedScale, gMJAG * speedScale,
                gMJAB * speedScale);

        DynLightingSelectLights(pPos, &lightData);
        XEnable(X_LIGHTING);
        XDisable(X_LIGHT_0);
        XDisable(X_LIGHT_1);
        XDisable(X_LIGHT_2);
        XLightingMode(X_LIGHT_DIRECTIONAL);
        XLight(X_LIGHT0, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
        XLight(X_LIGHT1, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
        XLight(X_LIGHT2, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
        XLight(X_LIGHT3, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);

        for (i = 0; i < lightData.numLights; i++) {
            XEnable(i + 21);
            XLight(i + 1, 10000.0f, lightData.lights[i].direction.x, lightData.lights[i].direction.y,
                    lightData.lights[i].direction.z, (lightData.lights[i].color.r * 255.0f),
                    (lightData.lights[i].color.g * 255.0f), (lightData.lights[i].color.b * 255.0f));
        }

        XLight(X_LIGHT_AMBIENT, 10000.0f, 1.0f, 1.0f, 1.0f, 60, 60, 60);
    }

    X_ATXSetToFrame(1, pCycle->teamLivery);

    X_ATXSetToFrame(2, 0);

    XMatrixMode(X_MODEL);
    XPushMatrix();

    XTranslate(pPos->x, pPos->y, pPos->z);
    XMultMatrix33(pRot);

    UASSERT(1821, DEBUGValidateVec3((sVec3*)pPos));
    UASSERT(1822, DEBUGValidateMat33((sMat33*)pRot));

    minusl = 0;
    if (LODLevel == 2) {
        if ((1 << pCycle->subModel) & pBikeRes->pShadowBike->pFrontWheel->flags) {
            m44 = pBikeXMDList->pFrontWheel->mat;
            Mat44_SetFromMat33(&m44, &pCycle->render.frontWheelMat);
            *(sVec3 *) &m44.Wx = pCycle->render.frontWheelPos;

            XPushMatrix();

            UASSERT(1836, DEBUGValidateMat44(&m44));

            XMultMatrix44(&m44);
            XRenderObject(pBikeXMDList->pFrontWheel->pMesh);
            XPopMatrix();
        }

        if ((1 << pCycle->subModel) & pBikeRes->pShadowBike->pBackWheel->flags) {
            m44 = pBikeXMDList->pBackWheel->mat;
            Mat44_SetFromMat33(&m44, &pCycle->render.rearWheelMat);
            *(sVec3 *) &m44.Wx = pCycle->render.rearWheelPos;
            XPushMatrix();

            UASSERT(1851, DEBUGValidateMat44(&m44));

            XMultMatrix44(&m44);
            XRenderObject(pBikeXMDList->pBackWheel->pMesh);
            XPopMatrix();
        }

        minusl = 2;
    }

    for (i = 0; i < pBikeXMDList->numMeshes - minusl; i++) {
        if ((1 << pCycle->subModel) & pBikeXMDList->pBikeMesh[i].flags) {
            m44 = pBikeXMDList->pBikeMesh[i].mat;
            XPushMatrix();
            UASSERT(1871, DEBUGValidateMat44(&m44));

            XMultMatrix44(&m44);
            XRenderObject(pBikeXMDList->pBikeMesh[i].pMesh);
            XPopMatrix();
        }
    }

    CycleAnimRenderUpdate(pCycle, GetTimeMS());

    XPopMatrix();

    XDisable(X_LIGHTING);
}

/*
================
CycleDeleteCycles
================
*/
void CycleDeleteCycles(void)
{
    u32 cycleNo;

    for (cycleNo = 0; cycleNo < gCycleVar.numCycles; cycleNo++) {
        CycleAnimTerm(&gCycleVar.cycle[cycleNo]);
        CycleVeffectTerm(&gCycleVar.cycle[cycleNo]);

        ItemsCycleTerm(&gCycleVar.cycle[cycleNo].items);

        gCycleVar.cycle[cycleNo].pPlayer->cycleNo = -1;
    }

    gCycleVar.numCycles = 0;
    memset(gCycleVar.cycle, 0, sizeof(gCycleVar.cycle));
}

/*
================
DrawCycleMatrix
================
*/
static void DrawCycleMatrix(sCycle *pCycle)
{
    float axisLength = 2.0f;

    XBegin(X_LINES);

    XColor(255, 128, 128, 255);
    XVertex(pCycle->pos.x, pCycle->pos.y, pCycle->pos.z);
    XColor(255, 0, 0, 255);
    XVertex(pCycle->pos.x + pCycle->mat.Xx * axisLength, pCycle->pos.y + pCycle->mat.Xy * axisLength,
            pCycle->pos.z + pCycle->mat.Xz * axisLength);

    XColor(128, 255, 128, 255);
    XVertex(pCycle->pos.x, pCycle->pos.y, pCycle->pos.z);
    XColor(0, 200, 0, 255);
    XVertex(pCycle->pos.x + pCycle->mat.Yx * axisLength, pCycle->pos.y + pCycle->mat.Yy * axisLength,
            pCycle->pos.z + pCycle->mat.Yz * axisLength);

    XColor(128, 128, 255, 255);
    XVertex(pCycle->pos.x, pCycle->pos.y, pCycle->pos.z);
    XColor(0, 0, 255, 255);
    XVertex(pCycle->pos.x + pCycle->mat.Zx * axisLength, pCycle->pos.y + pCycle->mat.Zy * axisLength,
            pCycle->pos.z + pCycle->mat.Zz * axisLength);

    axisLength = 200.0f;
    XColor(128, 128, 255, 255);
    XVertex(pCycle->pos.x, pCycle->pos.y, pCycle->pos.z);
    XColor(128, 128, 255, 255);
    XVertex(pCycle->pos.x + pCycle->mat.Zx * axisLength, pCycle->pos.y + pCycle->mat.Zy * axisLength,
            pCycle->pos.z + pCycle->mat.Zz * axisLength);

    XEnd();
}

/*
================
CycleDebugInfo
================
*/
void CycleDebugInfo(void)
{
    u32 cycleNo;

    if (gCycleVar.bDebugInfo == false) {
        return;
    }
    XDisable(X_BLEND);
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    for (cycleNo = 0; cycleNo < CycleGetNumCycles(); cycleNo++) {
        DrawCycleMatrix(CycleGetCycle(cycleNo));
    }
}

/*
================
Enter2DMode
================
*/
float Enter2DMode(void)
{
    float pixelZ;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pixelZ = XGetInteger(X_INTEGER_WIDTH) / 2 / tanf(XGetFloat(X_FLOAT_FOV) / 2.0f * ONE_DEGREE);
    b2DModeOldZTest = XIsEnabled(X_DEPTH_TEST);

    XDisable(X_DEPTH_TEST);
    return pixelZ;
}

/*
================
Exit2DMode
================
*/
void Exit2DMode(void)
{
    XMatrixMode(X_MODEL);
    XPopMatrix();
    XMatrixMode(X_VIEW);
    XPopMatrix();
    if (b2DModeOldZTest) {
        XEnable(X_DEPTH_TEST);
    }
}

/*
================
CycleRenderShadowBike
================
*/
void CycleRenderShadowBike(sCycle *pCycle)
{
    sVec3 *pPos;
    sMat33 *pRot;
    sMat44 m44;
    s32 i;
    s32 modelNo;
    s32 LODLevel;
    sSingleBikeRes *pBikeRes;

    LODLevel = 0;

    pBikeRes = NULL;

    pCycle->model = gBikeModel;
    pCycle->teamLivery = gBikeTeamLivery;
    pCycle->subModel = gBikeTier;

    UASSERT(2024, DEBUGValidateCycle(pCycle));

    if (pCycle->status.alive) {
        return;
    }

    pPos = &pCycle->pos;
    pRot = &pCycle->mat;

    modelNo = pCycle->model;
    pBikeRes = gCycleVar.pBikeResource->pBikes[modelNo];

    if (!pBikeRes->pShadowBike) {
        return;
    }

    XDisable(X_LIGHTING);

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    UASSERT(2056, DEBUGValidateVec3((sVec3*)pPos));
    UASSERT(2057, DEBUGValidateMat33((sMat33*)pRot));

    XTranslate(pPos->x, pPos->y, pPos->z);
    XMultMatrix33(pRot);

    if ((1 << pCycle->subModel) & pBikeRes->pShadowBike->pFrontWheel->flags) {
        m44 = pBikeRes->pShadowBike->pFrontWheel->mat;
        Mat44_SetFromMat33(&m44, &pCycle->render.frontWheelMat);
        *(sVec3 *) &m44.Wx = pCycle->render.frontWheelPos;

        XPushMatrix();

        UASSERT(2074, DEBUGValidateMat44(&m44));

        XMultMatrix44(&m44);
        XRenderObject(pBikeRes->pShadowBike->pFrontWheel->pMesh);
        XPopMatrix();
    }

    if ((1 << pCycle->subModel) & pBikeRes->pShadowBike->pBackWheel->flags) {
        m44 = pBikeRes->pShadowBike->pBackWheel->mat;
        Mat44_SetFromMat33(&m44, &pCycle->render.rearWheelMat);
        *(sVec3 *) &m44.Wx = pCycle->render.rearWheelPos;
        XPushMatrix();

        UASSERT(2088, DEBUGValidateMat44(&m44));

        XMultMatrix44(&m44);
        XRenderObject(pBikeRes->pShadowBike->pBackWheel->pMesh);
        XPopMatrix();
    }

    for (i = 0; i < pBikeRes->pShadowBike->numMeshes - 2; i++) {
        if ((1 << pCycle->subModel) & pBikeRes->pShadowBike->pBikeMesh[i].flags) {
            m44 = pBikeRes->pShadowBike->pBikeMesh[i].mat;
            XPushMatrix();
            UASSERT(2105, DEBUGValidateMat44(&m44));

            XMultMatrix44(&m44);
            XRenderObject(pBikeRes->pShadowBike->pBikeMesh[i].pMesh);
            XPopMatrix();
        }
    }

    XPopMatrix();
}

/*
================
CycleAnimTerm
================
*/
void CycleAnimTerm(sCycle *pCycle)
{
    s32 i;

    UASSERT(2132, DEBUGValidateCycle(pCycle));

    if (pCycle->anims.numanims == 0) {
        return;
    }
    for (i = 0; i < pCycle->anims.numanims; i++) {
        MemDEBUGBlockFree((memHandle *) &pCycle->anims.pAnimCtrls[i], __FILE__, 2145);
    }
}

/*
================
CycleAnimInit
================
*/
void CycleAnimInit(sCycle *pCycle)
{
    s32 modelNo;
    u32 i;
    sSingleBikeRes *pBikeRes;

    UASSERT(2167, DEBUGValidateCycle(pCycle));

    pCycle->anims.pStartTypeString = gpCycleStartTypeString;
    pCycle->anims.pEndTypeString = gpCycleEndTypeString;

    pCycle->anims.numanims = 0;

    modelNo = pCycle->model;

    UASSERT(2180, gCycleVar.pBikeResource->pBikes[modelNo]!=NULL);
    pBikeRes = gCycleVar.pBikeResource->pBikes[modelNo];

    if (!pBikeRes->pLODBike[2]->pAnims) {
        return;
    }
    UASSERT(2187, pBikeRes->pLODBike[BIKE_LOD_HIGH]->pAnims->numanims <=CYCLE_ANIM_MAX);

    pCycle->anims.numanims = pBikeRes->pLODBike[2]->pAnims->numanims;

    for (i = 0; i < pBikeRes->pLODBike[2]->pAnims->numanims; i++) {
        MemDEBUGBlockAllocLo((memHandle *) &pCycle->anims.pAnimCtrls[i], 64, __FILE__, 2197);
        UASSERT(2198, &pCycle->anims.pAnimCtrls[i]!=NULL);
        AnimConstruct(pCycle->anims.pAnimCtrls[i], pBikeRes->pLODBike[2]->pAnims->ppAnims[i]->pAnimList->pAnim[0],
                pBikeRes->pLODBike[2]->pAnims->ppAnims[i]->pAnimSkel);
        AnimSetRate(pCycle->anims.pAnimCtrls[i], 30.0f);
    }
}

/*
================
CycleAnimRenderUpdate
================
*/
void CycleAnimRenderUpdate(sCycle *pCycle, u64 time)
{
    s32 modelNo;
    s32 i;
    sVec3 *pPos;
    sMat33 *pRot;
    sSingleBikeRes *pBikeRes;

    UASSERT(2221, DEBUGValidateCycle(pCycle));

    modelNo = pCycle->model;

    UASSERT(2226, gCycleVar.pBikeResource->pBikes[modelNo]!=NULL);
    pBikeRes = gCycleVar.pBikeResource->pBikes[modelNo];

    if (pCycle->anims.numanims == 0) {
        return;
    }
    pPos = &pCycle->pos;
    pRot = &pCycle->mat;

    UASSERT(2234, DEBUGValidateVec3(pPos));
    UASSERT(2235, DEBUGValidateMat33(pRot));

    for (i = 0; i < pCycle->anims.numanims; i++) {
        AnimObjRender(pBikeRes->pLODBike[2]->pAnims->ppAnims[i], pCycle->anims.pAnimCtrls[i], pPos, pRot,
                time, NULL);
    }
}

/*
================
CycleAnimUpdate
================
*/
void CycleAnimUpdate(sCycle *pCycle, u64 time)
{
}

/*
================
DEBUGValidateCycle
================
*/
u32 DEBUGValidateCycle(sCycle *pCycle)
{
    UASSERT(2270, pCycle!=NULL);
    UASSERT(2271, pCycle->pEndTypeString == CYCLE_END_TYPE_STRING);
    UASSERT(2272, pCycle->pStartTypeString == CYCLE_START_TYPE_STRING);

    return 1;
}

u8 gAIDEBUG_BreakPoint;

sLevelViewer gLevelViewer;

sCycleClass gCycleVar;

/*
================
CycleSetPos
================
*/
static inline void CycleSetPos(sCycle *pCycle, sVec3 *pPos)
{
    pCycle->pos = *pPos;
}

/*
================
CycleSetMat
================
*/
static inline void CycleSetMat(sCycle *pCycle, sMat33 *pMat)
{
    pCycle->mat = *pMat;
}

bool b2DModeOldZTest;
