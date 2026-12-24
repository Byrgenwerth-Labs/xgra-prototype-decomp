// weaponsub.c -- what the weapons fire: bullets, rockets, mines, smoke and beams

#include "common.h"
#include "maths/inc/vecmat.h"
#include "utility.h"
#include "input/inc/input.h"
#include "maths/inc/plane.h"
#include "xg4camera.h"
#include "maths/inc/mathtrig.h"

static inline f32 WeaponSubRandom(f32 min, f32 max);

sVec3 gWindDir = { 1.0f, 0.0f, 0.0f };

sVec3 gPosOffset = { 0.0f };

sVec3 gNN = { 1.0f, 0.0f, 0.0f };

f32 gMVY = 2.0f;

f32 gAdjust = 32.0f;

f32 gTolerance = 0.0f;

f32 gTopSpeed = 0.1f;

/*
================
WeaponSubInit
================
*/
void WeaponSubInit(void)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;

    if (!MemFragPoolDEBUGCreate((sMemFragPool **) pWeaponSubVars, 16, 320, 292, 0,
            __FILE__, 155)) {
        UASSERT(157, 0);
    }

    pWeaponSubVars->pAutonomousListEnd = NULL;
    pWeaponSubVars->pAutonomousListStart = NULL;
    pWeaponSubVars->autonomousCount = 0;
    pWeaponSubVars->count = 0;
}

/*
================
WeaponSubAdd
================
*/
sWeaponSub *WeaponSubAdd(sWeaponSub *pSub, sWeaponSubRes *pRes, void *pParent, sVec3 *pPosOffset, f32 time)
{
    sWeaponSub *pNewSub = MemFragDEBUGCreate(gWeaponSubVar.pSubPool, "X:/Dev/XG4/CODE/MAIN/src/weaponsub.c", 173);
    sWeapon *pParentWep = NULL;
    sVec3 tempPos;
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    s32 whichVfx = 0;
    s32 spawnCount = 0;
    sWeaponSubRes2 *pVeffectRes;

    UASSERT(182, pNewSub);

    if (pParent) {
        pParentWep = pParent;
        pNewSub->type = pParentWep->type;
        pNewSub->autonomous = 0;
    } else {
        pNewSub->type = -1;
        pNewSub->autonomous = 1;
    }

    switch (pRes->type) {
    case 0:
        pNewSub->pSetupFn = WeaponSubSetupBullet;
        pNewSub->pControlFn = WeaponSubControlBullet;
        break;
    case 1:
        pNewSub->pSetupFn = WeaponSubSetupBomb;
        pNewSub->pControlFn = WeaponSubControlBomb;
        break;
    case 2:
        pNewSub->pSetupFn = WeaponSubSetupRapier;
        pNewSub->pControlFn = WeaponSubControlRapier;
        break;
    case 4:
        pNewSub->pSetupFn = WeaponSubSetupRocket;
        pNewSub->pControlFn = WeaponSubControlRocket;
        break;
    case 3:
        pNewSub->pSetupFn = WeaponSubSetupHeatseek;
        pNewSub->pControlFn = WeaponSubControlHeatseek;
        break;
    case 5:
        pNewSub->pSetupFn = WeaponSubSetupMine;
        pNewSub->pControlFn = WeaponSubControlMine;
        break;
    case 6:
        pNewSub->pSetupFn = WeaponSubSetupRobo;
        pNewSub->pControlFn = WeaponSubControlRobo;
        break;
    case 7:
        pNewSub->pSetupFn = WeaponSubSetupRoboBullet;
        pNewSub->pControlFn = WeaponSubControlRoboBullet;
        break;
    case 8:
        pNewSub->pSetupFn = WeaponSubSetupSmokeburst;
        pNewSub->pControlFn = WeaponSubControlSmokeburst;
        break;
    default:
        UASSERT(236, 0);
        break;
    }

    pNewSub->timeWhenStarted = time;

    if (pRes->sublifetime < 0) {
        pNewSub->timeToDie = -1.0f;
    } else {
        pNewSub->timeToDie = time + pRes->sublifetime;
    }

    pNewSub->pSubRes = pRes;

    pNewSub->pOwner = pParent;
    pNewSub->accelMode = 0;
    pNewSub->misc = 0;
    pNewSub->speed = 0.0f;
    pNewSub->trackAdjust = 0.0f;
    pNewSub->sfxHandle = -1;

    if (pParentWep) {
        Mat33_Copy(&pNewSub->mat, &pParentWep->mat);
        Vec3_MulMat(&tempPos, pPosOffset, &pNewSub->mat);
        Vec3_Add(&pNewSub->pos, &pParentWep->pos, &tempPos);

        Vec3_Copy(&pNewSub->acc, &pNewSub->pSubRes->subacc);
        pNewSub->acc.z += pParentWep->parentSpeed;
        Vec3_MulMat(&pNewSub->acc, &pNewSub->acc, &pNewSub->mat);

        pNewSub->owner = pParentWep->owner;

        WeaponSubListInsert(pNewSub, pParentWep);
    } else {
        pNewSub->owner = 0;
        WeaponSubListInsert(pNewSub, NULL);
    }

    Vec3_Copy(&pNewSub->posOld, &pNewSub->pos);
    Vec3_Set(&pNewSub->vel, 0.0f, 0.0f, 0.0f);
    Vec3_MulMat(&norm, &norm, &pNewSub->mat);

    if (pRes->misc == 1 && pParentWep) {
        if (pParentWep->pHeld->totalFired % 2) {
            whichVfx = 1;
        }
    }

    for (ct = 0; ct < 4; ct++) {
        pNewSub->pVeffect[ct] = NULL;
    }

    if (pRes->pVeffectRes) {
        for (ct = 0; ct < pRes->pVeffectRes->num; ct++) {
            pVeffectRes = &pRes->pVeffectRes->veffect[ct];

            if (pVeffectRes->whenSpawned == 0) {
                if (pVeffectRes->misc) {
                    if (ct == whichVfx) {
                        pNewSub->pVeffect[spawnCount] =
                                VeffectAdd((u32) pVeffectRes->pVeffectRes, pNewSub, NULL, &norm, 2, NULL, 1);
                        spawnCount++;
                    }
                    continue;
                }

                pNewSub->pVeffect[ct] = VeffectAdd((u32) pVeffectRes->pVeffectRes, pNewSub, NULL, &norm, 2, NULL, 1);
            }
        }
    }

    pNewSub->pXMD = pRes->pXMD;

    pNewSub->emit.pMat = &pNewSub->mat;
    pNewSub->emit.pNormal = &pNewSub->norm;
    pNewSub->emit.pOldPos = &pNewSub->posOld;
    pNewSub->emit.pPos = &pNewSub->pos;

    pNewSub->pSetupFn(pNewSub, time);

    return pNewSub;
}

/*
================
WeaponSubControl
================
*/
void WeaponSubControl(sWeaponSub *pSub, f32 time)
{
    while (pSub) {
        pSub->pControlFn(pSub, time);

        if (pSub->timeToDie != -1.0f && time > pSub->timeToDie) {
            sWeaponSub *pRemoveMe = pSub;

            pSub = pSub->pNext;
            WeaponSubRemove(pRemoveMe);
        } else {
            pSub = pSub->pNext;
        }
    }
}

/*
================
WeaponSubRender
================
*/
void WeaponSubRender(sWeaponSub *pSub)
{
    XEnable(X_CLIPPING);

    while (pSub) {
        if (pSub->pXMD) {
            XMatrixMode(X_MODEL);
            XPushMatrix();
            XTranslate(pSub->pos.x, pSub->pos.y, pSub->pos.z);
            XMultMatrix33(&pSub->mat);
            XRenderObject(pSub->pXMD);
            XPopMatrix();
        }
        pSub = pSub->pNext;
    }

    XDisable(X_CLIPPING);
}

/*
================
WeaponSubSetupBullet
================
*/
void WeaponSubSetupBullet(sWeaponSub *pSub, f32 time)
{
    Vec3_Set(&pSub->velLocal, 0.0f, 0.0f, 0.0f);
}

/*
================
WeaponSubControlBullet
================
*/
void WeaponSubControlBullet(sWeaponSub *pSub, f32 time)
{
    sCycle *pOwnerCycle = CycleGetCycle(pSub->owner);
    sVec3 nullPos = { 0 };
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;
    sVec3 bikeVel;
    s32 colScenery;
    sCycle *pTargetCycle;
    sWeaponLev_Instance *pTurret;
    int ct;

    colScenery = 0;
    pTargetCycle = NULL;

    ct = 0;

    UASSERT(427, (sWeapon *)pSub->pOwner);

    if (pSub->accelMode == 0) {
        Vec3_Add(&pSub->velLocal, &pSub->velLocal, &pSub->pSubRes->subacc);

        if (Vec3_Len(&pSub->velLocal) > pSub->pSubRes->subvel) {
            pSub->accelMode = 1;
        }
    }

    bikeVel.x = 0.0f;
    bikeVel.y = 0.0f;
    if (pOwnerCycle) {
        bikeVel.z = pOwnerCycle->physics.speed;
    } else {
        bikeVel.z = 0.0f;
    }
    Vec3_Add(&pSub->vel, &pSub->velLocal, &bikeVel);
    Vec3_MulMat(&pSub->vel, &pSub->vel, &pSub->mat);

    Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);

    pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    colScenery = DestructColTemp(&pSub->pos);

    pTargetCycle = WeaponCycleColTemp(&pSub->pos, pSub->owner);

    pTurret = WeaponInstanceColTemp(&pSub->pos);

    if (pCol) {
        sVec3 raise;

        Vec3_ScaleCopy(&raise, &colNorm, 0.01f);
        Vec3_Add(&raise, &colPoi, &raise);

        for (ct = 0; ct < pSub->pSubRes->pVeffectRes->num; ct++) {
            if (pSub->pSubRes->pVeffectRes->veffect[ct].whenSpawned == 2) {
                VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[ct].pVeffectRes, NULL, &raise, &colNorm, 4, NULL,
                        0);
            }
        }

        WeaponSubRemove(pSub);
    } else {
        if (colScenery) {
            WeaponSubRemove(pSub);
        } else {
            if (pTargetCycle) {
                colNorm.x = 0.0f;
                colNorm.y = 1.0f;
                colNorm.z = 0.0f;
                Vec3_MulMat(&colNorm, &colNorm, &pTargetCycle->mat);

                VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, NULL, &pSub->pos, &colNorm, 4,
                        NULL, 0);

                if (pOwnerCycle) {
                    CycleDamageReceive(pTargetCycle, (int) pSub->pSubRes->damage, pOwnerCycle->items.quad);
                } else {
                    CycleDamageReceive(pTargetCycle, (int) pSub->pSubRes->damage, 0);
                }

                WeaponSubRemove(pSub);
            } else {
                if (pTurret) {
                    sVec3 norm = { 0.0f, 1.0f, 0.0f };

                    VeffectAdd((u32) pTurret->pWeapon->pVeffectRes[2]->pVeffectRes, NULL, &pTurret->pWeapon->pos, &norm,
                            4, NULL, 0);
                    WeaponRemove(&pTurret->pWeapon, time);
                    pTurret->pWeapon = NULL;
                    WeaponSubRemove(pSub);
                } else {
                    // nothing under this test in the release
                }
            }
        }
    }
}

/*
================
WeaponSubSetupRocket
================
*/
void WeaponSubSetupRocket(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sWeaponResRockets *pRes = (sWeaponResRockets *) pWeapon->pRes;
    sMat33 tempMat;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    Vec3_MulMat(&norm, &norm, &pWeapon->mat);

    pSub->pVeffect[0] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[0].pVeffectRes, pSub, &gPosOffset, &norm, 2, NULL, 0);

    Mat33_Copy(&pSub->pVeffect[0]->mat, &pWeapon->mat);

    norm.x = 1.0f;
    norm.y = 1.0f;
    norm.z = 0.0f;
    WeaponBuildMat(&tempMat, &norm);
    Mat33_Mul(&pSub->pVeffect[0]->mat, &tempMat, &pSub->pVeffect[0]->mat);

    pSub->pVeffect[0]->stopMode = 1;

    Vec3_Copy(&pSub->pVeffect[0]->pos, &pSub->pos);

    pSub->sfxHandle = XG4DemoSoundLaunchRocket(&pSub->pos, &pSub->vel);

    pSub->pVeffect[1] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[1].pVeffectRes, pSub, NULL, &norm, 2, NULL, 0);

    Mat33_CopyInverse(&tempMat, &pWeapon->mat);
    Vec3_MulMat(&pSub->velLocal, &pSub->vel, &tempMat);

    pSub->trackAdjust = pRes->gunOffset[0].y;

    pSub->miscF2 = pOwner->pitch;

    pSub->speed = pOwner->physics.speed;

    pSub->misc = 0;
}

/*
================
WeaponSubControlRocket
================
*/
void WeaponSubControlRocket(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 nullPos = { 0 };
    sVec3 diff;
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    int colMtl = 0;
    s32 colScenery = 0;
    sCycle *pTargetCycle = NULL;
    sWeaponLev_Instance *pTurret;
    sVec3 adjustVel = { 0 };
    s32 restoreVelLocal = 0;
    sVec3 norm = { 0.0f, 1.0f, 0.0f };
    s32 offset;

    offset = (int) ((pSub->pVeffect[0]->misc2 - 1.0f) * 36.0f);

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    if (pSub->accelMode == 0) {
        Vec3_Add(&pSub->velLocal, &pSub->velLocal, &pSub->pSubRes->subacc);

        if (Vec3_Len(&pSub->velLocal) > pSub->pSubRes->subvel) {
            pSub->accelMode = 1;
        }
    }

    if (pSub->misc == 0) {
        pSub->miscF -= pSub->miscF2 * pSub->speed;

        restoreVelLocal = WeaponSubTrackAdjust(pSub, &adjustVel);

        if (restoreVelLocal == 2) {
            sVec3 newNorm = { 0.0f, 1.0f, 0.0f };

            Vec3_MulMat(&newNorm, &newNorm, &pSub->mat);

            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, NULL, &pSub->pos, &newNorm, 4, NULL,
                    0);
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[3].pVeffectRes, NULL, &pSub->pos, &newNorm, 4, NULL,
                    0);

            XG4DemoSoundDestroyRocket(pSub->sfxHandle, &pSub->pos);
            pSub->sfxHandle = -1;

            WeaponSubRemove(pSub);
            return;
        }

        Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pSub->mat);

        Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);

        Vec3_Add(&pSub->pos, &pSub->pos, &pWeapon->vel);

        if (restoreVelLocal) {
            Vec3_Sub(&pSub->velLocal, &pSub->velLocal, &adjustVel);
        }

        if (restoreVelLocal == 3) {
            Vec3_Sub(&pSub->vel, &pSub->pos, &pSub->posOld);
            pSub->misc = 1;
        }
    } else {
        Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);
    }

    pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

    Vec3_Sub(&diff, &pSub->posOld, &pSub->pos);
    pSub->speed = Vec3_Len(&diff);

    UASSERT(771, pSub->pVeffect[0]);

    UASSERT(797, pSub->sfxHandle != -1);

    XG4DemoSoundMoveRocket(pSub->sfxHandle, &pSub->pos, &pSub->vel);

    colScenery = DestructColTemp(&pSub->pos);

    pTargetCycle = WeaponCycleColTemp(&pSub->pos, pSub->owner);

    pTurret = WeaponInstanceColTemp(&pSub->pos);

    if (pCol) {
        VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, NULL, &colPoi, &colNorm, 4, NULL, 0);
        VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[3].pVeffectRes, NULL, &pSub->pos, &colNorm, 4, NULL, 0);

        XG4DemoSoundDestroyRocket(pSub->sfxHandle, &pSub->pos);
        pSub->sfxHandle = -1;

        WeaponSubRemove(pSub);
    } else {
        if (colScenery) {
            WeaponSubRemove(pSub);
        } else {
            if (pTargetCycle) {
                colNorm.x = 0.0f;
                colNorm.y = 1.0f;
                colNorm.z = 0.0f;
                Vec3_MulMat(&colNorm, &colNorm, &pTargetCycle->mat);

                XG4DemoSoundPlayExplosion(&colPoi);

                CycleDamageReceive(pTargetCycle, (int) pSub->pSubRes->damage, pOwner->items.quad);

                WeaponSubRemove(pSub);
            } else {
                if (pTurret) {
                    sVec3 norm = { 0.0f, 1.0f, 0.0f };

                    VeffectAdd((u32) pTurret->pWeapon->pVeffectRes[2]->pVeffectRes, NULL, &pTurret->pWeapon->pos, &norm,
                            4, NULL, 0);
                    WeaponRemove(&pTurret->pWeapon, time);
                    pTurret->pWeapon = NULL;
                    WeaponSubRemove(pSub);
                } else {
                    // nothing under this test in the release
                }
            }
        }
    }
}

/*
================
WeaponSubSetupHeatseek
================
*/
void WeaponSubSetupHeatseek(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sWeaponResHeatseeker *pRes = (sWeaponResHeatseeker *) pWeapon->pRes;
    sVeffectSpriteChain *pSpriteInfo = NULL;
    sVeffectSpriteChainRun *pSpriteRun;    // unused in the original as well: the debug info and the stack frame have it
    sMat33 tempMat;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    Vec3_MulMat(&norm, &norm, &pWeapon->mat);

    pSub->acc = pWeapon->acc;

    pSub->miscF = pWeapon->miscF * 0.6f;
    pSub->miscF2 = 0.0f;

    pSub->miscVec1.x = WeaponSubRandom(pRes->bezierOffsets[0].x, pRes->bezierOffsets[1].x);
    pSub->miscVec1.y = WeaponSubRandom(pRes->bezierOffsets[0].y, pRes->bezierOffsets[1].y);

    pSub->miscVec2.x = WeaponSubRandom(pRes->bezierOffsets[0].x, pRes->bezierOffsets[1].x);
    pSub->miscVec2.y = WeaponSubRandom(pRes->bezierOffsets[0].y, pRes->bezierOffsets[1].y);

    pSub->miscVec1.z = WeaponSubRandom(pRes->bezierOffsets[0].z, 0.2f);

    pSub->miscVec2.z = WeaponSubRandom(pRes->bezierOffsets[1].z, 0.8f);

    pSub->miscVec1.x *= pWeapon->miscF2;
    pSub->miscVec2.x *= pWeapon->miscF2;
    pSub->miscVec2.y *= pWeapon->miscF2;
    pSub->miscVec1.y *= pWeapon->miscF2;

    pSub->pVeffect[0] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[0].pVeffectRes, pSub, &gPosOffset, &norm, 2, NULL, 0);

    Mat33_Copy(&pSub->pVeffect[0]->mat, &pSub->mat);

    norm.x = 1.0f;
    norm.y = 1.0f;
    norm.z = 0.0f;
    WeaponBuildMat(&tempMat, &norm);
    Mat33_Mul(&pSub->pVeffect[0]->mat, &tempMat, &pSub->pVeffect[0]->mat);

    pSub->pVeffect[0]->stopMode = 1;

    Vec3_Copy(&pSub->pVeffect[0]->pos, &pSub->pos);

    pSub->pVeffect[2] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, pSub, &gPosOffset, &norm, 2, NULL, 0);

    Mat33_Copy(&pSub->pVeffect[2]->mat, &pSub->mat);

    norm.x = 1.0f;
    norm.y = 1.0f;
    norm.z = 0.0f;
    WeaponBuildMat(&tempMat, &norm);
    Mat33_Mul(&pSub->pVeffect[2]->mat, &tempMat, &pSub->pVeffect[2]->mat);

    pSub->pVeffect[2]->stopMode = 1;

    Vec3_Copy(&pSub->pVeffect[2]->pos, &pSub->pos);

    pSub->pVeffect[3] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[3].pVeffectRes, pSub, &gPosOffset, &norm, 2, NULL, 0);

    Mat33_Copy(&pSub->pVeffect[3]->mat, &pSub->mat);

    norm.x = 1.0f;
    norm.y = 1.0f;
    norm.z = 0.0f;
    WeaponBuildMat(&tempMat, &norm);
    Mat33_Mul(&pSub->pVeffect[2]->mat, &tempMat, &pSub->pVeffect[3]->mat);

    pSub->pVeffect[3]->stopMode = 1;

    Vec3_Copy(&pSub->pVeffect[3]->pos, &pSub->pos);

    pSub->pVeffect[1] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[1].pVeffectRes, pSub, NULL, &norm, 2, NULL, 0);

    Mat33_Copy(&pSub->matRender, &pWeapon->mat);
}

/*
================
WeaponSubControlHeatseek
================
*/
void WeaponSubControlHeatseek(sWeaponSub *pSub, f32 time)
{
    sVec3 pos;
    sVec3 cp1;
    sVec3 cp2;
    sVec3 delta;
    sMat33 inv;
    sWeapon *pWeapon = pSub->pOwner;
    sVec3 norm = { 0.0f, 1.0f, 0.0f };
    s32 colScenery = 0;
    sWeaponLev_Instance *pTurret = NULL;
    sCycle *pTargetCycle;

    Vec3_Sub(&pSub->vel, pSub->pTargetPos, &pSub->acc);

    Mat33_CopyInverse(&inv, &pWeapon->mat);
    Vec3_MulMat(&pos, &pSub->acc, &inv);
    cp1.z = pos.z * pSub->miscVec1.z;
    cp1.x = pos.x * pSub->miscVec1.z + pSub->miscVec1.x;
    cp1.y = pos.y * pSub->miscVec1.z + pSub->miscVec1.y;
    Vec3_MulMat(&cp1, &cp1, &pWeapon->mat);
    Vec3_Add(&cp1, &cp1, &pSub->vel);

    cp2.z = pos.z * pSub->miscVec2.z;
    cp2.x = pos.x * pSub->miscVec2.z + pSub->miscVec2.x;
    cp2.y = pos.y * pSub->miscVec2.z + pSub->miscVec2.y;
    Vec3_MulMat(&cp2, &cp2, &pWeapon->mat);
    Vec3_Add(&cp2, &cp2, &pSub->vel);

    WeaponSubBezierCubic(&pSub->pos, &pSub->vel, pSub->pTargetPos, &cp1, &cp2, pSub->miscF2);
    pSub->miscF2 += pSub->miscF;

    Vec3_Sub(&delta, &pSub->posOld, &pSub->pos);
    pSub->speed = Vec3_Len(&delta);

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    colScenery = DestructColTemp(&pSub->pos);

    pTurret = WeaponInstanceColTemp(&pSub->pos);

    pTargetCycle = WeaponCycleColTemp(&pSub->pos, pSub->owner);

    if (colScenery) {
        sVec3 norm = { 0.0f, 1.0f, 0.0f };

        VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[4].pVeffectRes, NULL, &pSub->pos, &norm, 4, NULL, 0);
        WeaponSubRemove(pSub);
    } else {
        if (pTurret) {
            sVec3 norm = { 0.0f, 1.0f, 0.0f };

            VeffectAdd((u32) pTurret->pWeapon->pVeffectRes[2]->pVeffectRes, NULL, &pTurret->pWeapon->pos, &norm, 4,
                    NULL, 0);
            WeaponRemove(&pTurret->pWeapon, time);
            pTurret->pWeapon = NULL;
        } else {
            if (pTargetCycle) {
                sCycle *pOwner = CycleGetCycle(pSub->owner);

                UASSERT(1128, pOwner);

                CycleDamageReceive(pTargetCycle, (int) pSub->pSubRes->damage, pOwner->items.quad);

                WeaponSubRemove(pSub);
            } else {
                if (pSub->miscF2 >= 1.0f) {
                    WeaponSubRemove(pSub);
                }
            }
        }
    }
}

/*
================
WeaponSubSetupRail
================
*/
void WeaponSubSetupRail(sWeaponSub *pSub, f32 time)
{
    Vec3_Set(&pSub->acc, 0.0f, 0.0f, 0.02f);
}

/*
================
WeaponSubControlRail
================
*/
void WeaponSubControlRail(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 moveAlong = { 0.0f, 0.0f, 0.02f };
    sVec3 tempPos = { 0.0f, 0.0f, 1.0f };

    Vec3_Copy(&pSub->pos, &pOwner->pos);
    Vec3_MulMat(&tempPos, &tempPos, &pOwner->mat);
    Vec3_Add(&pSub->pos, &pSub->pos, &tempPos);

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    Mat33_Copy(&pSub->mat, &pOwner->mat);
    Vec3_Add(&pSub->acc, &pSub->acc, &moveAlong);
    Vec3_MulMat(&pSub->norm, &pSub->acc, &pSub->mat);
    Vec3_Add(&pSub->norm, &pSub->norm, &pSub->pos);
    VeffectOffsetModify(pSub->pVeffect[0], &pSub->norm, 0);
}

/*
================
WeaponSubSetupBomb
================
*/
void WeaponSubSetupBomb(sWeaponSub *pSub, f32 time)
{
    sVec3 norm = { 0.0f, 1.0f, 0.0f };
    sMat33 matt;
    sWeapon *pWeapon;
    sWeaponResBomb *pRes;
    sCycle *pOwner;
    s32 angle;
    sVec3 localVel;

    pWeapon = pSub->pOwner;
    pRes = (sWeaponResBomb *) pWeapon->pRes;
    pOwner = CycleGetCycle(pWeapon->owner);

    pSub->misc = 0;
    pSub->miscF = pRes->localGravity;
    pSub->number = pWeapon->misc;

    Vec3_Copy(&pSub->vel, &pSub->pSubRes->subacc);

    if (pWeapon->type == 6) {
        angle = pSub->number * 2048 - 2048;
    } else {
        angle = pSub->number * 2048 - 3072;
    }
    Mat33_SetRotXYZ(&matt, 0, angle, 0);

    Vec3_MulMat(&pSub->velLocal, &pSub->vel, &matt);

    Vec3_Copy(&localVel, &pSub->velLocal);
    localVel.z += pOwner->physics.speed;

    Vec3_MulMat(&pSub->vel, &localVel, &pWeapon->mat);
}

/*
================
WeaponSubControlBomb
================
*/
void WeaponSubControlBomb(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;

    if (pSub->misc == 0) {
        sVec3 localVel;

        Vec3_Copy(&pSub->posOld, &pSub->pos);

        pSub->velLocal.y -= pSub->miscF;

        Vec3_Copy(&localVel, &pSub->velLocal);
        localVel.z += pOwner->physics.speed;

        Vec3_MulMat(&pSub->vel, &localVel, &pWeapon->mat);

        Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);

        pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

        if (pCol) {
            sWeaponSubRes2 *pVeffectRes = &pSub->pSubRes->pVeffectRes->veffect[1];
            sVec3 nullPos = { 0 };

            pSub->misc = 1;

            if (pSub->pVeffect[0]) {
                VeffectRemove(pSub->pVeffect[0]);
                pSub->pVeffect[0] = NULL;
            }

            pSub->pVeffect[1] = VeffectAdd((u32) pVeffectRes->pVeffectRes, pSub, &nullPos, &pSub->norm, 2, NULL, 4);
        }
    }

    if (pSub->misc == 1) {
        u32 ct;

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            sCycle *pCycle = CycleGetCycle(ct);
            sVec3 delta;
            f32 dist;

            if (ct == pWeapon->owner) {
                continue;
            }

            Vec3_Sub(&delta, &pSub->pos, &pCycle->pos);
            dist = Vec3_Len(&delta);

            if (dist < pSub->pSubRes->miscF) {
                dist = pSub->pSubRes->damage * pSub->pSubRes->miscF / dist;
                CycleDamageReceive(pCycle, dist, pOwner->items.quad);
            }
        }
    }
}

/*
================
WeaponSubSetupRapier
================
*/
void WeaponSubSetupRapier(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sWeaponResRapier *pRes = (sWeaponResRapier *) pWeapon->pRes;

    pSub->number = pWeapon->misc;
    pSub->miscF = time + 5000.0f;

    Vec3_MulMat(&pSub->norm, &pRes->norms[pSub->number], &pWeapon->mat);

    pSub->pVeffect[0] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[0].pVeffectRes, pSub, NULL, &pSub->norm, 2, NULL, 1);

    ParticleSystemBuildMat(&pSub->pVeffect[0]->mat, &pSub->norm);

    pSub->pVeffect[0]->parentMatrix = 0;
}

/*
================
WeaponSubControlRapier
================
*/
void WeaponSubControlRapier(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sWeaponResRapier *pRes = (sWeaponResRapier *) pWeapon->pRes;
    sVec3 offset;
    bool pCol;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;

    pCol = false;

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    Vec3_MulMat(&offset, &pRes->gunOffset[pSub->number], &pWeapon->mat);
    Vec3_Add(&pSub->pos, &pWeapon->pos, &offset);

    Vec3_MulMat(&pSub->norm, &pRes->norms[pSub->number], &pWeapon->mat);

    ParticleSystemBuildMat(&pSub->mat, &pSub->norm);
    Vec3_Copy(&pSub->pVeffect[0]->pos, &pSub->pos);
    Mat33_Copy(&pSub->pVeffect[0]->mat, &pSub->mat);

    offset.y = 0.0f;
    offset.z = 0.0f;
    if (pSub->number == 0) {
        offset.x = -pRes->beamLength;
    } else {
        offset.x = pRes->beamLength;
    }
    Vec3_MulMat(&offset, &offset, &pWeapon->mat);
    Vec3_Add(&offset, &offset, &pSub->pos);

    pCol = XG4ColRayCast(&pSub->pos, &offset, &colPoi, &colNorm, &colMtl);

    if (pCol) {
        Vec3_Copy(&pSub->miscVec2, &colPoi);

        if (!pSub->pVeffect[2]) {
            pSub->pVeffect[2] =
                    VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, &pSub->miscVec2, &gPosOffset,
                    &colNorm, 4, NULL, 5);
            UASSERT(1494, pSub->pVeffect[2]);
        }
        WeaponSubRapierSlice(pSub, time, &colPoi, &colNorm, 1);
    } else {
        if (pSub->pVeffect[2]) {
            VeffectRemove(pSub->pVeffect[2]);
            pSub->pVeffect[2] = NULL;
        }
        WeaponSubRapierSlice(pSub, time, &colPoi, &colNorm, 0);
    }
}

/*
================
WeaponSubRapierSlice
================
*/
void WeaponSubRapierSlice(sWeaponSub *pSub, f32 time, sVec3 *pNewPos, sVec3 *pColNorm, s32 mode)
{
    sVeffectSpriteChain *pSpriteInfo = NULL;
    sVeffectSpriteChainRun *pSpriteRun;
    sVec3 norm = { 0.0f, 1.0f, 0.0f };

    if (mode == 0) {
        return;
    }

    if (pSub->pVeffect[1]) {
        pSpriteInfo = pSub->pVeffect[1]->pMiscInfo;
    }

    if (!pSub->pVeffect[1]) {
        pSub->pVeffect[1] =
                VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[1].pVeffectRes, NULL, &gPosOffset, pColNorm, 3,
                NULL, 1);
        pSpriteInfo = pSub->pVeffect[1]->pMiscInfo;
        pSpriteRun = pSub->pVeffect[1]->pMiscPtr;

        pSub->pVeffect[1]->misc2 = 1.0f;

        Vec3_Copy(&pSub->pVeffect[1]->pos, pNewPos);
        Vec3_Copy((sVec3 *) pSpriteRun, pNewPos);
    } else {
        s32 offset;

        offset = ((pSub->pVeffect[1]->misc2 - 1.0f) * 36.0f);
        pSpriteRun = (sVeffectSpriteChainRun *) (pSub->pVeffect[1]->pMiscPtr + offset);

        Vec3_Copy((sVec3 *) pSpriteRun, pNewPos);
    }
}

/*
================
WeaponSubSetupMine
================
*/
void WeaponSubSetupMine(sWeaponSub *pSub, f32 time)
{
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    sMat33 matt;
    sWeapon *pWeapon;
    sWeaponResMines *pRes;
    s32 angle;
    s32 angleStep;

    pWeapon = pSub->pOwner;
    pRes = (sWeaponResMines *) pWeapon->pRes;

    Vec3_Copy(&pSub->vel, &pSub->pSubRes->subacc);

    angleStep = (pRes->angleOfSpread / (pRes->coreData.numShots - 1)) * 2;
    angle = -pRes->angleOfSpread + angleStep * pWeapon->misc;

    Mat33_Rot(&matt, &norm, (unsigned short) angle);

    Mat33_Mul(&pSub->mat, &matt, &pSub->mat);

    Vec3_MulMat(&pSub->vel, &pSub->vel, &pSub->mat);
}

/*
================
WeaponSubControlMine
================
*/
void WeaponSubControlMine(sWeaponSub *pSub, f32 time)
{
    s32 col = 0;
    sWeapon *pWeapon = pSub->pOwner;

    if (pSub->misc == 0) {
        bool pCol = false;
        sVec3 colPoi;
        sVec3 colNorm;
        int colMtl;

        colMtl = 0;

        Vec3_Add(&pSub->vel, &pSub->vel, &gGravity);

        Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);

        pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

        if (pCol) {
            col = 1;

            WeaponReflectRayPoly(&pSub->vel, &colNorm);

            Vec3_Scale(&pSub->vel, pSub->pSubRes->subvel);
        } else {
            col = 0;
        }

        Vec3_Copy(&pSub->posOld, &pSub->pos);

        if (col && pSub->number) {
            Vec3_Scale(&pSub->vel, 0.95f);
        }

        if (Vec3_Len(&pSub->vel) < 0.01f) {
            pSub->misc = 1;
        }

        pSub->number = col;
    }
}

/*
================
WeaponSubSetupRobo
================
*/
void WeaponSubSetupRobo(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;

    Vec3_Set(&pSub->vel, 0.0f, 0.0f, 0.0f);

    pSub->miscF = 256.0f;

    pSub->trackAdjust = 0.0f;

    pSub->miscVec1.x = 0.0f;
    pSub->miscVec1.y = 0.0f;
    pSub->miscVec1.z = 0.0f;

    pSub->misc = -1;

    WeaponBuildMat(&pSub->mat, &pSub->norm);

    pSub->miscF2 = 0.0f;

    pSub->miscVec2.x = 0.0f;

    pSub->accelMode = 0;
    pSub->pTargetPos = NULL;

    UASSERT(1724, pWeapon);
    pSub->number = pWeapon->misc;
}

/*
================
WeaponSubControlRobo
================
*/
void WeaponSubControlRobo(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sWeaponResRobohunter *pWeaponRes = NULL;
    sVec3 diff;
    u32 ct;
    sCycle *pCycle;
    f32 dist;
    f32 bestDist;
    s32 bestCycle;

    bestDist = -1.0f;
    bestCycle = -1;

    if (pWeapon) {
        pWeaponRes = (sWeaponResRobohunter *) pWeapon->pRes;
    }

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    if (pSub->autonomous == 1) {
        sVec3 cp1;
        sVec3 cp2;

        if (pSub->accelMode == 0) {
            pSub->accelMode = 3;
            Vec3_Copy(&pSub->miscVec1, &pSub->velLocal);
            pSub->miscF2 = 0.0f;
            pSub->trackAdjust = 3.0f;
            pSub->pOwner = NULL;
            pSub->timeWhenStarted = time + pSub->number * 500;
        }

        if (time > pSub->timeWhenStarted) {
            sVec3 weaponPos;
            sCycle *pParent;

            pParent = CycleGetCycle(pSub->misc);
            pWeaponRes = (sWeaponResRobohunter *) pSub->pTargetPos;

            UASSERT(1770, pParent);
            UASSERT(1771, pWeaponRes);

            cp1.z = pSub->vel.z * pWeaponRes->gunOffset[4].z;
            cp1.x = pSub->vel.x + pWeaponRes->gunOffset[4].x;
            cp1.y = pSub->vel.y + pWeaponRes->gunOffset[4].y;

            cp2.z = pSub->vel.z * pWeaponRes->gunOffset[3].z;
            cp2.x = pSub->vel.x + pWeaponRes->gunOffset[3].x;
            cp2.y = pSub->vel.y + pWeaponRes->gunOffset[3].y;

            WeaponSubBezierCubic(&pSub->velLocal, &pSub->miscVec1, &pWeaponRes->gunOffset[1], &cp1, &cp2, pSub->miscF2);
            pSub->miscF2 += 0.01f;

            if (pSub->miscF2 >= 1.0f) {
                WeaponSubRemove(pSub);
                return;
            }

            Vec3_MulMat(&weaponPos, pWeaponRes->gunOffset, &pParent->mat);
            Vec3_Add(&weaponPos, &pParent->pos, &weaponPos);

            Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pParent->mat);

            Vec3_Add(&pSub->pos, &weaponPos, &pSub->vel);
            return;
        } else {
            Vec3_Copy(&pSub->miscVec1, &pSub->velLocal);
        }
    }

    if (pSub->trackAdjust == 0.0f) {
        sVec3 cp1;
        sVec3 cp2;

        cp1.z = pSub->vel.z * pWeaponRes->gunOffset[3].z;
        cp1.x = pSub->vel.x + pWeaponRes->gunOffset[3].x;
        cp1.y = pSub->vel.y + pWeaponRes->gunOffset[3].y;

        cp2.z = pSub->vel.z * pWeaponRes->gunOffset[4].z;
        cp2.x = pSub->vel.x + pWeaponRes->gunOffset[4].x;
        cp2.y = pSub->vel.y + pWeaponRes->gunOffset[4].y;

        WeaponSubBezierCubic(&pSub->velLocal, &pWeaponRes->gunOffset[1], &pWeaponRes->gunOffset[2], &cp1, &cp2,
                pSub->miscF2);
        pSub->miscF2 += 0.01f;
        if (pSub->miscF2 >= 1.0f) {
            pSub->trackAdjust = 1.0f;
        }

        Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pWeapon->mat);

        Vec3_Add(&pSub->pos, &pWeapon->pos, &pSub->vel);
    }

    if (pSub->trackAdjust == 1.0f || pSub->trackAdjust == 2.0f || pSub->trackAdjust == 3.0f) {
        pSub->miscF += pSub->miscVec2.x;

        if (pSub->miscVec2.x < pSub->pSubRes->misc) {
            pSub->miscVec2.x += pWeaponRes->accel;
        }

        if (pSub->miscF > 1023.0f) {
            pSub->miscF -= 1023.0f;
        }

        pSub->velLocal.x = -gPSysClass.rotateTable[(int) pSub->miscF].y;
        pSub->velLocal.z = gPSysClass.rotateTable[(int) pSub->miscF].x;
        pSub->velLocal.y = 0.0f;

        Vec3_Scale(&pSub->velLocal, pSub->pSubRes->miscF);

        if (pSub->pOwner) {
            Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pWeapon->mat);

            Vec3_Add(&pSub->pos, &pWeapon->pos, &pSub->vel);
        } else {
            sVec3 weaponPos;
            sCycle *pParent;

            pParent = CycleGetCycle(pSub->misc);
            pWeaponRes = (sWeaponResRobohunter *) pSub->pTargetPos;

            UASSERT(1884, pParent);
            UASSERT(1885, pWeaponRes);

            Vec3_MulMat(&weaponPos, pWeaponRes->gunOffset, &pParent->mat);
            Vec3_Add(&weaponPos, &pParent->pos, &weaponPos);

            Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pParent->mat);

            Vec3_Add(&pSub->pos, &weaponPos, &pSub->vel);
        }
    }

    if (pSub->trackAdjust == 1.0f) {
        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            if (ct == pWeapon->owner) {
                continue;
            }

            pCycle = CycleGetCycle(ct);

            Vec3_Sub(&diff, &pSub->pos, &pCycle->pos);
            dist = Vec3_Len(&diff);

            if (bestDist > 0.0f) {
                if (dist < bestDist) {
                    bestDist = dist;
                    bestCycle = ct;
                }
                continue;
            }

            bestDist = dist;
            bestCycle = ct;
        }

        if (bestDist < pWeaponRes->gunRange) {
            pSub->trackAdjust = 2.0f;
            pSub->misc = bestCycle;
        }
        return;
    }
    if (pSub->trackAdjust == 2.0f) {
        if (time > pSub->miscVec1.x) {
            if (pSub->miscVec1.z < pWeaponRes->shots && time > pSub->miscVec1.y) {
                sWeaponSub *pSubBullet;
                sWeaponSubRes *pSubBulletRes = pWeaponRes->pSubBulletRes;
                sVec3 posOffset = { 0 };

                pSubBullet = WeaponSubAdd(NULL, pSubBulletRes, NULL, &posOffset, time);
                pSub->miscVec1.z++;

                pSubBullet->misc = pSub->misc;
                Vec3_Copy(&pSubBullet->pos, &pSub->pos);

                if (pSub->miscVec1.z == pWeaponRes->shots) {
                    pSub->miscVec1.x = time + pWeaponRes->rate;
                    pSub->miscVec1.z = 0.0f;
                    pSub->trackAdjust = 1.0f;
                } else {
                    pSub->miscVec1.y = time + pWeaponRes->rateShots;
                }
            }
        }
    }
}

/*
================
WeaponSubSetupRoboBullet
================
*/
void WeaponSubSetupRoboBullet(sWeaponSub *pSub, f32 time)
{
    Vec3_Set(&pSub->velLocal, 0.0f, 0.0f, 0.0f);
}

/*
================
WeaponSubControlRoboBullet
================
*/
void WeaponSubControlRoboBullet(sWeaponSub *pSub, f32 time)
{
    sVec3 diff;
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;
    sCycle *pTarget;

    pTarget = CycleGetCycle(pSub->misc);

    if (pSub->accelMode == 0) {
        Vec3_Add(&pSub->velLocal, &pSub->velLocal, &pSub->pSubRes->subacc);

        if (Vec3_Len(&pSub->velLocal) > pSub->pSubRes->subvel) {
            pSub->accelMode = 1;
        }
    }

    Vec3_Sub(&diff, &pTarget->pos, &pSub->pos);
    Vec3_Normalise(&diff);
    WeaponBuildMat(&pSub->mat, &diff);
    Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pSub->mat);

    Vec3_Add(&pSub->pos, &pSub->pos, &pSub->vel);

    pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

    Vec3_Copy(&pSub->posOld, &pSub->pos);

    if (pCol) {
        sVec3 raise;

        Vec3_ScaleCopy(&raise, &colNorm, 0.01f);
        Vec3_Add(&raise, &colPoi, &raise);

        WeaponSubRemove(pSub);
    }
}

/*
================
WeaponSubSetupSmokeburst
================
*/
void WeaponSubSetupSmokeburst(sWeaponSub *pSub, f32 time)
{
    sWeapon *pWeapon = pSub->pOwner;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sVec3 norm = { 0.0f, 0.0f, -1.0f };
    sMat33 gravityMat;    // unused as well

    UASSERT(2073, pOwner);

    Vec3_Copy(&pSub->velLocal, &pSub->pSubRes->subacc);

    pSub->velLocal.z += pOwner->physics.speed;

    Vec3_MulMat(&pSub->vel, &pSub->velLocal, &pWeapon->mat);

    pSub->misc = 0;
    pSub->miscF = 0.0f;
    pSub->miscF2 = 0.0f;
    pSub->accelMode = (s32) pWeapon->pRes;

    pSub->pXMD = pSub->pSubRes->pXMD;
    UASSERT(2090, pSub->pSubRes->pXMD);

    pSub->acc.x = RandomDEBUGGetNDRange(0, 512, __FILE__, 2093);
    pSub->acc.y = RandomDEBUGGetNDRange(0, 512, __FILE__, 2094);
    pSub->acc.z = RandomDEBUGGetNDRange(0, 512, __FILE__, 2095);

    if (RandomDEBUGGetNDRange(0, 1, __FILE__, 2097)) {
        pSub->acc.x = -pSub->acc.x;
    }
    if (RandomDEBUGGetNDRange(0, 1, __FILE__, 2101)) {
        pSub->acc.y = -pSub->acc.y;
    }
    if (RandomDEBUGGetNDRange(0, 1, __FILE__, 2105)) {
        pSub->acc.z = -pSub->acc.z;
    }

    Mat33_Copy(&pSub->matRender, &pWeapon->mat);

    Vec3_Set(&pSub->miscVec1, 0.0f, -0.005f, 0.0f);

    norm.z = 1.0f;
    Vec3_MulMat(&norm, &norm, &pSub->mat);
    pSub->pVeffect[0] =
            VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[0].pVeffectRes, pSub, NULL, &norm, 2, &pSub->pVeffect,
            4);
}

/*
================
WeaponSubControlSmokeburst
================
*/
void WeaponSubControlSmokeburst(sWeaponSub *pSub, f32 time)
{
    sWeaponResSmokeburst *pRes = (sWeaponResSmokeburst *) pSub->accelMode;
    s32 col = 0;
    sVec3 realVel;

    if (pSub->misc != 2 && pSub->misc != 3) {
        sMat33 rotateMat;
        bool pCol;
        sVec3 colPoi;
        sVec3 colNorm;
        s32 colMtl;

        pCol = false;

        pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

        Mat33_SetRotXYZ(&rotateMat, pSub->acc.x, pSub->acc.y, pSub->acc.z);
        Mat33_Mul(&pSub->mat, &pSub->mat, &rotateMat);

        pCol = XG4ColRayCast(&pSub->posOld, &pSub->pos, &colPoi, &colNorm, &colMtl);

        if (pCol) {
            pSub->miscF += 1.0f;

            pSub->acc.x = -pSub->acc.x;
            pSub->acc.y = -pSub->acc.y;
            pSub->acc.z = -pSub->acc.z;

            pSub->velLocal.y = -(pSub->velLocal.y * pRes->bounceDamp);
        }

        Vec3_Copy(&pSub->posOld, &pSub->pos);

        Vec3_Add(&pSub->velLocal, &pSub->velLocal, &pSub->miscVec1);

        Vec3_MulMat(&realVel, &pSub->velLocal, &pSub->matRender);
        Vec3_Add(&pSub->pos, &pSub->pos, &realVel);

        if (pSub->miscF >= pRes->colRepeat) {
            sMat33 mat;
            sVec3 normal = { 0.0f, 0.0f, 1.0f };

            WeaponBuildMat(&mat, &colNorm);
            Mat33_Copy(&pSub->mat, &mat);

            Vec3_Scale(&colNorm, 0.07f);
            Vec3_Add(&pSub->pos, &colPoi, &colNorm);

            pSub->misc = 3;
            pSub->miscF2 = time + 1.0f;
        }
    }

    if (pSub->misc == 3) {
        if (time > pSub->miscF2) {
            sVec3 offset = { 0 };

            VeffectRemove(pSub->pVeffect[0]);
            pSub->pVeffect[0] = NULL;

            pSub->pVeffect[1] =
                    VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[1].pVeffectRes, pSub, &offset, &gWindDir, 2,
                    &pSub->pVeffect[1], 4);
            pSub->misc = 2;

            pSub->timeToDie = time + pRes->smokeLifetime;
        }
    }

    if (pSub->misc == 2) {
        s32 ct;
        f32 dist;
        sVec3 delta;
        sWeapon *pWeapon;

        pWeapon = pSub->pOwner;

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            sCycle *pCycle = CycleGetCycle(ct);

            UASSERT(2227, pCycle);

            Vec3_Sub(&delta, &pCycle->pos, &pSub->pos);
            dist = Vec3_Len(&delta);
            if (dist < 10.0f) {
                pCycle->weaponInfo.smokeHitMe = 1;

                pCycle->weaponInfo.smokeHitMePlayers |= 1 << pWeapon->owner;

                if (pCycle->pPlayer->playerType == PLAYER_HUMAN) {
                    if (!pCycle->weaponInfo.pSmokeVeffect) {
                        sVec3 norm = { 0.0f, 0.0f, 1.0f };

                        pCycle->weaponInfo.pSmokeVeffect =
                                VeffectAdd((u32) pSub->pSubRes->pVeffectRes->veffect[2].pVeffectRes, CycleGetCycle(ct),
                                NULL, &norm, 0, &pCycle->weaponInfo.pSmokeVeffect, 4);
                    }
                } else {
                    // nothing under this test in the release
                }

                continue;
            }

            if (pCycle->pPlayer->playerType == PLAYER_HUMAN) {
                if (pCycle->weaponInfo.pSmokeVeffect) {
                    pCycle->weaponInfo.smokeHitMePlayers &= ~(1 << pWeapon->owner);

                    if (pCycle->weaponInfo.smokeHitMePlayers == 0) {
                        VeffectRemove(pCycle->weaponInfo.pSmokeVeffect);
                    }
                }
                continue;
            }
        }
    }
}

/*
================
WeaponSubSmokeburstTidyup
================
*/
void WeaponSubSmokeburstTidyup(sWeaponSub *pSub)
{
    s32 ct;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        sCycle *pCycle = CycleGetCycle(ct);

        pCycle->weaponInfo.smokeHitMePlayers &= ~(1 << pSub->owner);

        if (pCycle->weaponInfo.smokeHitMePlayers == 0) {
            if (pCycle->weaponInfo.pSmokeVeffect) {
                VeffectRemove(pCycle->weaponInfo.pSmokeVeffect);
            }
        }
    }
}

/*
================
WeaponSubControlHandover
================
*/
void WeaponSubControlHandover(sWeaponSub *pSub, f32 time)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;

    if (!pSub) {
        return;
    }

    if (pWeaponSubVars->pAutonomousListEnd) {
        pWeaponSubVars->pAutonomousListEnd->pNext = pSub;
        pSub->pPrev = pWeaponSubVars->pAutonomousListEnd;
    } else {
        pWeaponSubVars->pAutonomousListEnd = pSub;
        pWeaponSubVars->pAutonomousListStart = pSub;
    }

    while (pSub) {
        sWeapon *pParent;

        UASSERT(2347, pSub->autonomous == WEAPONSUB_CONTROL_PARENT);

        pParent = pSub->pOwner;
        pParent->subNumberSpawned--;
        pParent->subNumberSpawnedTotal--;
        if (pParent->subNumberSpawned == 0) {
            pParent->pWeaponSubStart = NULL;
            pParent->pWeaponSubEnd = NULL;
        }

        pSub->autonomous = 1;
        pWeaponSubVars->autonomousCount++;

        if (!pSub->pNext) {
            pWeaponSubVars->pAutonomousListEnd = pSub;
        }
        pSub = pSub->pNext;
    }
}

/*
================
WeaponSubControlAutonomous
================
*/
void WeaponSubControlAutonomous(f32 time)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;
    sWeaponSub *pSub = pWeaponSubVars->pAutonomousListStart;

    if (pSub) {
        WeaponSubControl(pSub, time);
        pSub = pSub->pNext;
    }
}

/*
================
WeaponSubRenderAutonomous
================
*/
void WeaponSubRenderAutonomous(void)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;
    sWeaponSub *pSub = pWeaponSubVars->pAutonomousListStart;

    if (pSub) {
        WorldRenderInsertSortObject(pSub, WeaponSubRender, &pSub->pos);
        pSub = pSub->pNext;
    }
}

/*
================
WeaponSubRemove
================
*/
void WeaponSubRemove(sWeaponSub *pSub)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;
    s32 ct;

    if (pSub->pSubRes->pVeffectRes) {
        for (ct = 0; ct < 4; ct++) {
            if (pSub->pVeffect[ct]) {
                if (pSub->pVeffect[ct]->stopMode == 1) {
                    pSub->pVeffect[ct]->stopMode = 2;
                    pSub->pVeffect[ct]->pParent = NULL;
                } else {
                    VeffectRemove(pSub->pVeffect[ct]);
                    pSub->pVeffect[ct] = NULL;
                }
            }
        }

        if (pSub->sfxHandle != -1) {
            SndStop(pSub->sfxHandle);
            SndDestroySource(pSub->sfxHandle, 1);
        }
    }

    if (pSub->type == 19) {
        WeaponSubSmokeburstTidyup(pSub);
    }

    WeaponSubListRemove(pSub, pSub->pOwner);

    MemFragDEBUGDelete(pWeaponSubVars->pSubPool, pSub, __FILE__, 2462);
}

/*
================
WeaponSubListInsert
================
*/
void WeaponSubListInsert(sWeaponSub *pWeaponSub, sWeapon *pParent)
{
    if (pParent) {
        sWeaponSub *pListEnd = pParent->pWeaponSubEnd;

        UASSERT(2478, pWeaponSub->autonomous != WEAPONSUB_CONTROL_AUTONOMOUS);

        if (!pParent->pWeaponSubStart) {
            pParent->pWeaponSubStart = pWeaponSub;
            pParent->pWeaponSubEnd = pWeaponSub;
            pWeaponSub->pNext = NULL;
            pWeaponSub->pPrev = NULL;
        } else {
            UASSERT(2491, pParent->pWeaponSubEnd);

            pParent->pWeaponSubEnd->pNext = pWeaponSub;

            pWeaponSub->pPrev = pParent->pWeaponSubEnd;

            pParent->pWeaponSubEnd = pWeaponSub;
            pWeaponSub->pNext = NULL;
        }

        pParent->subNumberSpawned++;
        pParent->subNumberSpawnedTotal++;
    } else {
        sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;

        if (!pWeaponSubVars->pAutonomousListStart) {
            pWeaponSubVars->pAutonomousListStart = pWeaponSub;
            pWeaponSubVars->pAutonomousListEnd = pWeaponSub;
            pWeaponSub->pNext = NULL;
            pWeaponSub->pPrev = NULL;
        } else {
            pWeaponSubVars->pAutonomousListEnd->pNext = pWeaponSub;
            pWeaponSub->pPrev = pWeaponSubVars->pAutonomousListEnd;
            pWeaponSubVars->pAutonomousListEnd = pWeaponSub;
            pWeaponSub->pNext = NULL;
        }

        pWeaponSubVars->autonomousCount++;
    }
}

/*
================
WeaponSubListRemove
================
*/
void WeaponSubListRemove(sWeaponSub *pWeaponSub, sWeapon *pParent)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;

    if (pWeaponSub->autonomous == 1) {
        UASSERT(2545, pWeaponSubVars->pAutonomousListStart);
        UASSERT(2546, pWeaponSubVars->pAutonomousListEnd);

        if (!pWeaponSubVars->pAutonomousListStart->pNext && !pWeaponSubVars->pAutonomousListStart->pPrev) {
            UASSERT(2551, !pWeaponSubVars->pAutonomousListStart->pNext);
            UASSERT(2552, !pWeaponSubVars->pAutonomousListEnd->pPrev);

            pWeaponSubVars->pAutonomousListStart = NULL;
            pWeaponSubVars->pAutonomousListEnd = NULL;
        } else {
            if (pWeaponSub->pNext) {
                if (pWeaponSub->pPrev) {
                    pWeaponSub->pPrev->pNext = pWeaponSub->pNext;
                    pWeaponSub->pNext->pPrev = pWeaponSub->pPrev;
                } else {
                    pWeaponSub->pNext->pPrev = NULL;
                    pWeaponSubVars->pAutonomousListStart = pWeaponSub->pNext;
                }
            } else {
                UASSERT(2579, pWeaponSub->pPrev);

                pWeaponSub->pPrev->pNext = NULL;
                pWeaponSubVars->pAutonomousListEnd = pWeaponSub->pPrev;
            }
        }
        pWeaponSubVars->autonomousCount--;

        UASSERT(2587, pWeaponSubVars->autonomousCount >= 0);
        return;
    }

    UASSERT(2593, pParent);
    UASSERT(2594, pParent->pWeaponSubStart);

    if (!pParent->pWeaponSubStart->pNext && !pParent->pWeaponSubStart->pPrev) {
        UASSERT(2599, !pParent->pWeaponSubStart->pNext);
        UASSERT(2600, !pParent->pWeaponSubStart->pPrev);

        pParent->pWeaponSubStart = NULL;
        pParent->pWeaponSubEnd = NULL;
    } else {
        if (pWeaponSub->pNext) {
            if (pWeaponSub->pPrev) {
                pWeaponSub->pPrev->pNext = pWeaponSub->pNext;
                pWeaponSub->pNext->pPrev = pWeaponSub->pPrev;
            } else {
                pWeaponSub->pNext->pPrev = NULL;
                pParent->pWeaponSubStart = pWeaponSub->pNext;
            }
        } else {
            UASSERT(2627, pWeaponSub->pPrev);

            pWeaponSub->pPrev->pNext = NULL;
            pParent->pWeaponSubEnd = pWeaponSub->pPrev;
        }
    }

    pParent->subNumberSpawned--;

    UASSERT(2636, pParent->subNumberSpawned >= 0);
}

/*
================
WeaponSubLevelTerm
================
*/
void WeaponSubLevelTerm(void)
{
    sWeaponSubClass *pWeaponSubVars = &gWeaponSubVar;

    while (pWeaponSubVars->pAutonomousListEnd) {
        WeaponSubRemove(pWeaponSubVars->pAutonomousListEnd);
    }

    UASSERT(2654, !pWeaponSubVars->pAutonomousListEnd);
    UASSERT(2655, !pWeaponSubVars->pAutonomousListStart);
}

/*
================
WeaponSubTrackAdjust
================
*/
s32 WeaponSubTrackAdjust(sWeaponSub *pSub, sVec3 *pAdjust)
{
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;
    sVec3 rayEnd = { 0 };

    rayEnd.y = -10.0f;
    Vec3_MulMat(&rayEnd, &rayEnd, &pSub->mat);
    Vec3_Add(&rayEnd, &rayEnd, &pSub->pos);
    pCol = XG4ColRayCast(&pSub->pos, &rayEnd, &colPoi, &colNorm, &colMtl);

    if (pCol) {
        f32 dist;
        sVec3 diff;

        Vec3_Sub(&diff, &pSub->pos, &colPoi);
        dist = Vec3_Len(&diff);

        if (dist > pSub->miscF) {
            pAdjust->y = -(dist - pSub->miscF);
        }

        if (dist < pSub->miscF) {
            pAdjust->y = pSub->miscF - dist;
        }

        if (colMtl == 2 && dist < 0.8f) {
            return 2;
        }
        if (colMtl == 2) {
            return 3;
        }

        Vec3_Add(&pSub->velLocal, &pSub->velLocal, pAdjust);

        return 1;
    }

    return 3;
}

/*
================
WeaponSubLerp
================
*/
void WeaponSubLerp(sVec3 *pDest, sVec3 *pStart, sVec3 *pEnd, f32 point)
{
    pDest->x = pStart->x + (pEnd->x - pStart->x) * point;
    pDest->y = pStart->y + (pEnd->y - pStart->y) * point;
    pDest->z = pStart->z + (pEnd->z - pStart->z) * point;
}

/*
================
WeaponSubBezierCubic
================
*/
void WeaponSubBezierCubic(sVec3 *pDest, sVec3 *pStart, sVec3 *pEnd, sVec3 *pCP1, sVec3 *pCP2, f32 point)
{
    sVec3 ab;
    sVec3 bc;
    sVec3 cd;
    sVec3 abbc;
    sVec3 bccd;

    WeaponSubLerp(&ab, pStart, pCP1, point);
    WeaponSubLerp(&bc, pCP1, pCP2, point);
    WeaponSubLerp(&cd, pCP2, pEnd, point);
    WeaponSubLerp(&abbc, &ab, &bc, point);
    WeaponSubLerp(&bccd, &bc, &cd, point);
    WeaponSubLerp(pDest, &abbc, &bccd, point);
}

/*
================
WeaponSubDebug
================
*/
void WeaponSubDebug(void)
{
    s32 ct;
    s32 totalAlive = 0;
    sWeapon *pWeapon = gWeaponVar.pWeaponListStart;

    for (ct = 0; ct < gWeaponVar.weaponCount; ct++) {
        totalAlive += pWeapon->subNumberSpawned;
        pWeapon = pWeapon->pNext;
    }

    ConPrintf(2, 7, false, "NORM %d   AUTO %d", totalAlive, gWeaponSubVar.autonomousCount);
}

/*
================
WeaponSubOcolTemp
================
*/
s32 WeaponSubOcolTemp(sWeaponSub *pWeapon, sVec3 *pGroundPos, s32 mode, f32 damp)
{
    if (pWeapon->pos.y < pGroundPos->y) {
        if (mode) {
            pWeapon->vel.y = -pWeapon->vel.y;

            if (pWeapon->vel.y < 0.0f) {
                pWeapon->vel.y = -pWeapon->vel.y;
            }

            pWeapon->vel.y *= damp;

            pWeapon->pos.y = pGroundPos->y;
        }

        return 1;
    }
    return 0;
}

/*
================
WeaponSubRandom
================
*/
static inline f32 WeaponSubRandom(f32 min, f32 max)
{
    u32 number;

    gPSysClass.seed = gPSysClass.seed * 1664525 + 1013904223;
    number = gPSysClass.seed ^ (gPSysClass.seed >> 10);
    number &= 0xFFFF;

    return min + (max - min) * (number / 65535.0f);
}

/*
================
WeaponSubDebugDisplay
================
*/
void WeaponSubDebugDisplay(sWeaponSub *pSub)
{
    sVec3 dir[3];
    s32 r;
    s32 b;

    dir[0].x = 0.5f;
    dir[0].y = 0.0f;
    dir[0].z = 0.0f;

    dir[1].x = 0.0f;
    dir[1].y = 0.5f;
    dir[1].z = 0.0f;

    dir[2].x = 0.0f;
    dir[2].y = 0.0f;
    dir[2].z = 0.6f;

    r = 64;
    b = 255;

    Vec3_MulMat(dir, dir, &pSub->mat);
    Vec3_MulMat(&dir[1], &dir[1], &pSub->mat);
    Vec3_MulMat(&dir[2], &dir[2], &pSub->mat);

    Vec3_Add(dir, dir, &pSub->pos);
    Vec3_Add(&dir[1], &dir[1], &pSub->pos);
    Vec3_Add(&dir[2], &dir[2], &pSub->pos);

    XBegin(X_LINES);
    XColor(64, 64, 255, 255);
    XVertex(pSub->pos.x, pSub->pos.y, pSub->pos.z);
    XVertex(dir[0].x, dir[0].y, dir[0].z);

    XColor(255, 64, 255, 255);
    XVertex(pSub->pos.x, pSub->pos.y, pSub->pos.z);
    XVertex(dir[1].x, dir[1].y, dir[1].z);

    XColor(64, 255, 64, 255);
    XVertex(pSub->pos.x, pSub->pos.y, pSub->pos.z);
    XVertex(dir[2].x, dir[2].y, dir[2].z);
    XEnd();
}

/*
================
WeaponSubDebugCamera
================
*/
void WeaponSubDebugCamera(sWeaponSub *pSub)
{
    sVec3 camOffset = { 10.0f, 0.0f, 0.0f };
    sMat33 tempMat;

    Vec3_Copy(&gXG4CameraVar.XG4Camera[0].pos, &pSub->pos);

    Vec3_MulMat(&camOffset, &camOffset, &pSub->mat);
    Vec3_Add(&gXG4CameraVar.XG4Camera[0].pos, &gXG4CameraVar.XG4Camera[0].pos, &camOffset);

    Mat33_SetRotXYZ(&tempMat, 0, 0x4000, 0);
    Mat33_Mul(&gXG4CameraVar.XG4Camera[0].mat, &tempMat, &gXG4CameraVar.XG4Camera[0].mat);
}

sWeaponSubClass gWeaponSubVar;

sLevelViewer gLevelViewer;
