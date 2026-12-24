// weapon.c -- the weapons: setup, control and drawing of each kind, and of the turrets' levels

#include "common.h"
#include "maths/inc/vecmat.h"
#include "utility.h"
#include "input/inc/input.h"
#include "maths/inc/plane.h"
#include "xg4camera.h"
#include "xai.h"
#include "maths/inc/mathtrig.h"
#include "veffect.h"

sVec3 gNullVec = { 0.0f };

sVec3 gGravity = { 0.0f, -0.05f, 0.0f };

sVec3 gGroundPos = { 0.0f, 6.0f, 0.0f };

sVec3 gNorm = { 0.0f, 1.0f, 0.0f };

f32 gTurScale = 1.0f;

s32 gTUrn = 50;

sVec3 gAIM = { 0.0f };

/*
================
WeaponInit
================
*/
void WeaponInit(void)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    if (!MemFragPoolDEBUGCreate(&pWeaponVars->pWeaponMemPool, 10, 60, 312, 0, __FILE__,
            227)) {
        UASSERT(230, 0);
    }

    if (!MemFragPoolDEBUGCreate(&pWeaponVars->pWeaponHeldMemPool, 16, 336, 80, 0, __FILE__,
            238)) {
        UASSERT(240, 0);
    }

    WeaponSubInit();

    pWeaponVars->weaponCount = 0;
    pWeaponVars->pWeaponListStart = NULL;
    pWeaponVars->pWeaponListEnd = NULL;

    if (!ResLoad("XG4.WEP", (void **) &gWeaponVar.pRes, 0)) {
        UASSERT(253, 0);
    }
}

/*
================
WeaponTerm
================
*/
void WeaponTerm(void)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    MemFragPoolDEBUGDelete(&pWeaponVars->pWeaponMemPool, __FILE__, 267);

    MemFragPoolDEBUGDelete(&pWeaponVars->pWeaponHeldMemPool, __FILE__, 269);

    ResFree((void **) &gWeaponVar.pRes);
}

/*
================
WeaponAdd
================
*/
sWeapon *WeaponAdd(s32 type, f32 time, sWeaponHeld *pHeld, s32 owner)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pWeapon;

    pWeapon = MemFragDEBUGCreate(pWeaponVars->pWeaponMemPool, "X:/Dev/XG4/CODE/MAIN/src/weapon.c", 286);

    UASSERT(289, pWeapon != NULL);

    WeaponListInsert(pWeapon);

    if (!pHeld) {
        pWeapon->pCaller = (void *) owner;
        pWeapon->pHeld = NULL;
    } else {
        pHeld->pWeapon = pWeapon;
        pWeapon->pCaller = pHeld;
        pWeapon->pHeld = pHeld;

        if (type >= 15 && type != 15) {
            pHeld->fired = 1;
        } else {
            pHeld->fired = 0;
        }
    }

    pWeapon->type = type;
    pWeapon->subNumberSpawned = 0;
    pWeapon->subNumberSpawnedTotal = 0;
    pWeapon->subTimeLastSpawned = 0.0f;
    pWeapon->fireRequest = 0;
    pWeapon->owner = owner;
    pWeapon->target = -1;
    pWeapon->misc = 0;
    pWeapon->pXMD = NULL;

    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    pWeapon->parentSpeed = 0.0f;

    pWeapon->sfxHandle1 = -1;
    pWeapon->sfxHandle2 = -1;

    WeaponAllocateFunctions(pWeapon);

    WeaponAllocateResources(pWeapon);

    pWeapon->pSetupFn(pWeapon, time);

    return pWeapon;
}

/*
================
WeaponRemove
================
*/
void WeaponRemove(void *pWeapon, f32 time)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pRealWeapon;
    sWeaponHeld *pHeld;
    s32 addr;
    s32 **pAddr;

    addr = (s32) pWeapon;
    pAddr = (s32 **) addr;

    pRealWeapon = (sWeapon *) *pAddr;

    UASSERT(369, pRealWeapon);

    pHeld = pRealWeapon->pHeld;

    pRealWeapon->pTerminateFn(pRealWeapon, time);

    WeaponListRemove(pRealWeapon);

    MemFragDEBUGDelete(pWeaponVars->pWeaponMemPool, pRealWeapon, "X:/Dev/XG4/CODE/MAIN/src/weapon.c", 380);

    if (pHeld) {
        pHeld->totalFired = 0;
        pHeld->pWeapon = NULL;
    }

    *pAddr = NULL;
}

/*
================
WeaponUpdate
================
*/
void WeaponUpdate(f32 time)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pWeapon = pWeaponVars->pWeaponListStart;

    while (pWeapon) {
        pWeapon->pControlFn(pWeapon, time);
        pWeapon = pWeapon->pNext;
    }

    WeaponSubControlAutonomous(time);
}

/*
================
WeaponRender
================
*/
void WeaponRender(void)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeapon *pWeapon = pWeaponVars->pWeaponListStart;

    while (pWeapon) {
        WorldRenderInsertSortObject(pWeapon, WeaponRenderXMD, &pWeapon->pos);

        if (pWeapon->pWeaponSubStart) {
            WorldRenderInsertSortObject(pWeapon->pWeaponSubStart, WeaponSubRender, &pWeapon->pWeaponSubStart->pos);
        }

        pWeapon = pWeapon->pNext;
    }

    WeaponSubRenderAutonomous();
}

/*
================
WeaponRenderXMD
================
*/
void WeaponRenderXMD(sWeapon *pWeapon)
{
    XEnable(X_CLIPPING);

    if (pWeapon->pXMD) {
        XMatrixMode(X_MODEL);
        XPushMatrix();
        XTranslate(pWeapon->pos.x, pWeapon->pos.y, pWeapon->pos.z);

        XMultMatrix33(&pWeapon->mat);
        XRenderObject(pWeapon->pXMD);
        XPopMatrix();
    }
    XDisable(X_CLIPPING);
}

/*
================
WeaponAllocateFunctions
================
*/
void WeaponAllocateFunctions(sWeapon *pWeapon)
{
    switch (pWeapon->type) {
    case 0:
    case 1:
    case 2:
        pWeapon->pSetupFn = WeaponSetupCannon;
        pWeapon->pControlFn = WeaponControlCannon;
        pWeapon->pTerminateFn = WeaponTerminateCannon;
        break;
    case 3:
    case 4:
        pWeapon->pSetupFn = WeaponSetupRockets;
        pWeapon->pControlFn = WeaponControlRockets;
        pWeapon->pTerminateFn = WeaponTerminateRockets;
        break;
    case 5:
        pWeapon->pSetupFn = WeaponSetupHeatseeker;
        pWeapon->pControlFn = WeaponControlHeatseeker;
        pWeapon->pTerminateFn = WeaponTerminateHeatseeker;
        break;
    case 6:
    case 7:
        pWeapon->pSetupFn = WeaponSetupBomb;
        pWeapon->pControlFn = WeaponControlBomb;
        pWeapon->pTerminateFn = WeaponTerminateBomb;
        break;
    case 8:
        pWeapon->pSetupFn = WeaponSetupNuke;
        pWeapon->pControlFn = WeaponControlNuke;
        pWeapon->pTerminateFn = WeaponTerminateNuke;
        break;
    case 9:
        pWeapon->pSetupFn = WeaponSetupElectrical;
        pWeapon->pControlFn = WeaponControlElectrical1;
        pWeapon->pTerminateFn = WeaponTerminateElectrical;
        break;
    case 10:
    case 11:
        pWeapon->pSetupFn = WeaponSetupElectrical;
        pWeapon->pControlFn = WeaponControlElectrical2;
        pWeapon->pTerminateFn = WeaponTerminateElectrical;
        break;
    case 12:
    case 13:
    case 14:
        pWeapon->pSetupFn = WeaponSetupEnergy;
        pWeapon->pControlFn = WeaponControlEnergy;
        pWeapon->pTerminateFn = WeaponTerminateEnergy;
        break;
    case 15:
        pWeapon->pSetupFn = WeaponSetupDeathstrike;
        pWeapon->pControlFn = WeaponControlDeathstrike;
        pWeapon->pTerminateFn = WeaponTerminateDeathstrike;
        break;
    case 16:
        pWeapon->pSetupFn = WeaponSetupRobohunter;
        pWeapon->pControlFn = WeaponControlRobohunter;
        pWeapon->pTerminateFn = WeaponTerminateRobohunter;
        break;
    case 17:
        pWeapon->pSetupFn = WeaponSetupLeech;
        pWeapon->pControlFn = WeaponControlLeech;
        pWeapon->pTerminateFn = WeaponTerminateLeech;
        break;
    case 18:
        pWeapon->pSetupFn = WeaponSetupRapier;
        pWeapon->pControlFn = WeaponControlRapier;
        pWeapon->pTerminateFn = WeaponTerminateRapier;
        break;
    case 19:
        pWeapon->pSetupFn = WeaponSetupSmokeburst;
        pWeapon->pControlFn = WeaponControlSmokeburst;
        pWeapon->pTerminateFn = WeaponTerminateSmokeburst;
        break;
    case 20:
        pWeapon->pSetupFn = WeaponSetupMines;
        pWeapon->pControlFn = WeaponControlMines;
        pWeapon->pTerminateFn = WeaponTerminateMines;
        break;
    case 21:
        pWeapon->pSetupFn = WeaponSetupLev_Gunturret;
        pWeapon->pControlFn = WeaponControlLev_Gunturret;
        pWeapon->pTerminateFn = WeaponTerminateLev_Gunturret;
        break;
    }
}

/*
================
WeaponAllocateResources
================
*/
void WeaponAllocateResources(sWeapon *pWeapon)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sWeaponResGeneric *pRes;
    sWeaponResGeneric **ppRes;
    s32 ct;

    pWeapon->pLockonParam = NULL;

    ct = (int) pWeaponVars->pRes + (pWeapon->type + 1) * 4;
    ppRes = (sWeaponResGeneric **) ct;

    pWeapon->pRes = *ppRes;

    switch (pWeapon->type) {
    case 5:
        pWeapon->pLockonParam = &pWeaponVars->pRes->pRocket3->lockon;
        break;
    case 19:
        Vec3_Set(&pWeapon->vel, 0.0f, 0.0f, 0.0f);
        break;
    }

    pRes = pWeapon->pRes;

    if (pRes->coreData.pVeffectRes) {
        for (ct = 0; ct < pRes->coreData.pVeffectRes->num; ct++) {
            sWeaponResVeffect2 *pVeffectRes = &pRes->coreData.pVeffectRes->vef + ct;

            pWeapon->pVeffectRes[ct] = pVeffectRes;
        }
    }
}

/*
================
WeaponListInsert
================
*/
void WeaponListInsert(sWeapon *pWeapon)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    if (!pWeaponVars->pWeaponListStart) {
        pWeaponVars->pWeaponListStart = pWeapon;
        pWeaponVars->pWeaponListEnd = pWeapon;
        pWeapon->pNext = NULL;
        pWeapon->pPrev = NULL;
    } else {
        UASSERT(663, pWeaponVars->pWeaponListEnd);

        pWeaponVars->pWeaponListEnd->pNext = pWeapon;

        pWeapon->pPrev = pWeaponVars->pWeaponListEnd;

        pWeaponVars->pWeaponListEnd = pWeapon;
        pWeapon->pNext = NULL;
    }

    pWeaponVars->weaponCount++;
}

/*
================
WeaponListRemove
================
*/
void WeaponListRemove(sWeapon *pWeapon)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    UASSERT(688, pWeaponVars->pWeaponListStart);

    if (!pWeaponVars->pWeaponListStart->pNext && !pWeaponVars->pWeaponListStart->pPrev) {
        UASSERT(693, !pWeaponVars->pWeaponListStart->pNext);
        UASSERT(694, !pWeaponVars->pWeaponListStart->pPrev);

        pWeaponVars->pWeaponListStart = NULL;
        pWeaponVars->pWeaponListEnd = NULL;
    } else {
        if (pWeapon->pNext) {
            if (pWeapon->pPrev) {
                pWeapon->pPrev->pNext = pWeapon->pNext;
                pWeapon->pNext->pPrev = pWeapon->pPrev;
            } else {
                pWeapon->pNext->pPrev = NULL;
                pWeaponVars->pWeaponListStart = pWeapon->pNext;
            }
        } else {
            UASSERT(721, pWeapon->pPrev);

            pWeapon->pPrev->pNext = NULL;
            pWeaponVars->pWeaponListEnd = pWeapon->pPrev;
        }
    }

    pWeaponVars->weaponCount--;

    UASSERT(730, pWeaponVars->weaponCount >= 0);
}

/*
================
WeaponCycle
================
*/
sWeaponHeld *WeaponCycle(s32 dir, sWeaponHeld *pHeld, sWeaponHeld *pFirst, f32 time)
{
    sWeaponHeld *pOldHeld = pHeld;
    sCycle *pOwner = CycleGetCycle(pHeld->owner);

    UASSERT(744, pHeld);
    UASSERT(745, pFirst);
    UASSERT(746, pOwner);

    if (pHeld->timeCycle + 300.0f > time) {
        return pHeld;
    }

    if (dir == 0) {
        if (pHeld->pNext) {
            pHeld = pHeld->pNext;
        } else {
            pHeld = pFirst;
        }
    } else {
        if (pHeld->pPrev) {
            pHeld = pHeld->pPrev;
        } else {
            sWeaponHeld *pTemp = pHeld;

            while (pTemp->pNext) {
                pTemp = pTemp->pNext;
            }
            pHeld = pTemp;
        }
    }

    UASSERT(788, pHeld);

    if (pOldHeld) {
        if (pOldHeld->pWeapon) {
            WeaponRemove(pOldHeld, time);
        }
    }

    if (pHeld->mode == 1 || pHeld->mode == 2) {
        if (pOwner->status.weaponEnergy >= pHeld->energyUsage) {
            WeaponAdd(pHeld->type, time, pHeld, pOwner->cycleNo);
        }
    } else {
        pHeld->pWeapon = NULL;
    }

    pHeld->status = 0;
    pHeld->timeFirePressed = 0.0f;
    pHeld->timeFirePressedPrev = 0.0f;
    pHeld->timeCycle = time;

    return pHeld;
}

/*
================
WeaponHeldAdd
================
*/
sWeaponHeld *WeaponHeldAdd(sWeaponHeld *pHeld, s32 weaponNum, s32 owner)
{
    sWeaponHeld *pTempHeld = pHeld;
    sWeaponHeld *pNewHeld;
    sWeaponResCore **ppTempRes;
    sWeaponResCore *pTempRes;

    if (!pHeld) {
        pNewHeld = MemFragDEBUGCreate(gWeaponVar.pWeaponHeldMemPool, "X:/Dev/XG4/CODE/MAIN/src/weapon.c", 840);
        UASSERT(841, pNewHeld);

        pNewHeld->pNext = NULL;
        pNewHeld->pPrev = NULL;
    } else {
        while (pTempHeld->pNext) {
            pTempHeld = pTempHeld->pNext;
        }

        pNewHeld = MemFragDEBUGCreate(gWeaponVar.pWeaponHeldMemPool, "X:/Dev/XG4/CODE/MAIN/src/weapon.c", 854);

        UASSERT(856, pNewHeld);
        pTempHeld->pNext = pNewHeld;
        pNewHeld->pNext = NULL;
        pNewHeld->pPrev = pTempHeld;
    }

    pNewHeld->type = weaponNum;

    ppTempRes = &((sWeaponResCore **) gWeaponVar.pRes)[weaponNum + 1];
    pTempRes = *ppTempRes;
    pNewHeld->mode = pTempRes->fireMode;
    pNewHeld->fireInterval = pTempRes->rate;
    pNewHeld->owner = owner;
    pNewHeld->totalFired = 0;
    pNewHeld->energyUsage = pTempRes->energyUse;
    pNewHeld->timeFirePressed = 0.0f;
    pNewHeld->timeFirePressedPrev = 0.0f;
    pNewHeld->timeCycle = 0.0f;
    pNewHeld->doubleHit = 0.0f;
    pNewHeld->doubleHitTime = 0.0f;
    pNewHeld->quad = 0.0f;
    pNewHeld->quadTime = 0.0f;

    if (pNewHeld->type < 15) {
        pNewHeld->level = pNewHeld->type % 3 + 1;
    } else {
        pNewHeld->level = 0;
    }

    if (pNewHeld->mode == 1 || pNewHeld->mode == 2) {
        if (gCycleVar.cycle[owner].status.weaponEnergy >= pNewHeld->energyUsage) {
            WeaponAdd(pNewHeld->type, 0.0f, pNewHeld, owner);
        }
    } else {
        pNewHeld->pWeapon = NULL;
    }

    return pNewHeld;
}

/*
================
WeaponHeldRemove
================
*/
sWeaponHeld *WeaponHeldRemove(sWeaponHeld *pHeld, s32 weaponNum)
{
    sWeaponHeld *pTempHeld = pHeld;
    s32 found = 0;

    while (pTempHeld && found == 0) {
        if (pTempHeld->type == weaponNum) {
            found = 1;
        } else {
            pTempHeld = pTempHeld->pNext;
        }
    }

    UASSERT(931, pTempHeld);
    UASSERT(932, found);

    if (pHeld == pTempHeld) {
        pHeld = NULL;

        if (pTempHeld->pNext) {
            pHeld = pTempHeld->pNext;
        }
    }

    if (!pTempHeld->pPrev && !pTempHeld->pNext) {
        MemFragDEBUGDelete(gWeaponVar.pWeaponHeldMemPool, pTempHeld, __FILE__, 948);
        pTempHeld = NULL;
    } else {
        if (!pTempHeld->pNext) {
            UASSERT(955, pTempHeld->pPrev);
            pTempHeld->pPrev->pNext = NULL;

            MemFragDEBUGDelete(gWeaponVar.pWeaponHeldMemPool, pTempHeld, __FILE__, 958);
        } else {
            if (pTempHeld->pPrev) {
                pTempHeld->pPrev->pNext = pTempHeld->pNext;
                pTempHeld->pNext->pPrev = pTempHeld->pPrev;
            } else {
                pTempHeld->pNext->pPrev = NULL;
            }
        }
        MemFragDEBUGDelete(gWeaponVar.pWeaponHeldMemPool, pTempHeld, __FILE__, 972);
    }

    return pHeld;
}

/*
================
WeaponSelect
================
*/
void WeaponSelect(s32 player, sCycleInput *pInput, f32 time)
{
    sCycle *pOwner = CycleGetCycle(player);

    if (pInput->weaponSelect) {
        ItemsAdd(&pOwner->items, pOwner->cycleNo, 1, time);
    }
}

/*
================
WeaponControls
================
*/
void WeaponControls(sWeaponHeld *pHeld, s32 player, sCycleInput *pInput, s32 primOrSec, f32 time)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;
    sCycle *pOwner;
    f32 interval;
    s32 ammoDrain;
    f32 intervalTest;

    if (!pHeld) {
        return;
    }

    pOwner = CycleGetCycle(pHeld->owner);
    UASSERT(1013, pOwner);

    if (pHeld->doubleHit != 0.0f) {
        if (time > pHeld->doubleHitTime) {
            pHeld->doubleHit = 0.0f;
            pHeld->doubleHitTime = 0.0f;
            if (pHeld->pWeapon) {
                pHeld->pWeapon->doubleHit = 0;
                pHeld->pWeapon->doubleHitTime = 0.0f;
            }
            pOwner->items.secondaryHeld = -1;
            pOwner->items.secondaryActive = 0;
        }
        intervalTest = pHeld->fireInterval / 2.0f;
    } else {
        intervalTest = pHeld->fireInterval;
    }

    if (pHeld->quad != 0.0f) {
        if (time > pHeld->quadTime) {
            pHeld->quad = 0.0f;
            pHeld->quadTime = 0.0f;
            if (pHeld->pWeapon) {
                pHeld->pWeapon->quad = 0;
                pHeld->pWeapon->quadTime = 0.0f;
            }
            pOwner->items.secondaryHeld = -1;
            pOwner->items.secondaryActive = 0;
        }
    }

    ammoDrain = WeaponAmmoTest(pHeld);

    if (pHeld->mode == 0) {
        if (WeaponFireRequest(player, 0, pInput, primOrSec) != 100) {
            interval = time - pHeld->timeFirePressedPrev;

            if (interval > intervalTest) {
                pHeld->status = 1;
                pHeld->timeFirePressedPrev = time;

                if (!pHeld->pWeapon) {
                    WeaponAdd(pHeld->type, time, pHeld, pHeld->owner);
                } else {
                    pHeld->pWeapon->fireRequest = 1;
                }
                pOwner->status.weaponEnergy -= ammoDrain;
            }
        }
    }

    if (pHeld->mode == 3 || pHeld->mode == 4) {
        if (WeaponFireRequest(player, 1, pInput, primOrSec) != 100) {
            interval = time - pHeld->timeFirePressedPrev;

            if (interval > intervalTest) {
                pHeld->status = 1;
                pHeld->timeFirePressedPrev = time;

                if (!pHeld->pWeapon) {
                    WeaponAdd(pHeld->type, time, pHeld, pHeld->owner);
                } else {
                    pHeld->pWeapon->fireRequest = 1;
                }
            } else {
                if (pHeld->pWeapon) {
                    pHeld->pWeapon->fireRequest = 2;
                }
            }
        } else {
            if (pHeld->mode == 4) {
                if (pHeld->pWeapon) {
                    pHeld->pWeapon->fireRequest = 0;
                }
            } else {
                if (pHeld->pWeapon) {
                    WeaponRemove(pHeld, time);
                }
            }
        }
    }

    if (pHeld->mode == 1) {
        if (WeaponFireRequest(player, 0, pInput, primOrSec) != 100) {
            interval = time - pHeld->timeFirePressedPrev;

            if (interval > intervalTest) {
                pHeld->status = 1;
                pHeld->timeFirePressedPrev = time;

                UASSERT(1174, pHeld->pWeapon);

                pHeld->pWeapon->fireRequest = 1;
            }
        } else {
            if (!pHeld->pWeapon) {
                return;
            }
        }
    }

    if (pHeld->mode == 2) {
        if (WeaponFireRequest(player, 0, pInput, primOrSec) != 100) {
            interval = time - pHeld->timeFirePressedPrev;

            if (interval > intervalTest) {
                pHeld->status = 1;
                pHeld->timeFirePressedPrev = time;

                UASSERT(1208, pHeld->pWeapon);

                pHeld->pWeapon->fireRequest = 1;
            }
            return;
        }

        pHeld->pWeapon->fireRequest = 0;
    }
}

/*
================
WeaponFireRequest
================
*/
s32 WeaponFireRequest(s32 owner, s32 mode, sCycleInput *pInput, s32 primOrSec)
{
    if (pInput->weaponSelect) {
        pInput->oldWeaponSelect = pInput->weaponSelect;
        return 100;
    } else {
        if (pInput->oldWeaponSelect && pInput->firePrimary) {
            return 100;
        }
        pInput->oldWeaponSelect = pInput->weaponSelect;
    }

    if (primOrSec == 0) {
        if (gCycleVar.cycle[owner].pPlayer->playerType == PLAYER_HUMAN) {
            if (mode == 0) {
                if (pInput->firePrimary & 2) {
                    return 1;
                }
            } else {
                if (pInput->firePrimary & 1) {
                    return 1;
                }
            }
            return 100;
        } else {
            return XAIBikeWeaponTarget(owner);
        }
    }

    if (primOrSec == 1) {
        if (gCycleVar.cycle[owner].pPlayer->playerType == PLAYER_HUMAN) {
            if (mode == 0) {
                if (pInput->fireSecondary & 2) {
                    return 1;
                }
            } else {
                if (pInput->fireSecondary & 1) {
                    return 1;
                }
            }
            return 100;
        } else {
            return XAIBikeWeaponTarget(owner);
        }
    }

    return 100;
}

/*
================
WeaponAmmoTest
================
*/
s32 WeaponAmmoTest(sWeaponHeld *pHeld)
{
    s32 energyUsage;
    s32 cost;
    sCycle *pOwner = CycleGetCycle(pHeld->owner);

    UASSERT(1326, pOwner);

    switch (pHeld->type) {
    case 20:
        energyUsage = pHeld->energyUsage / gWeaponVar.pRes->pMines->coreData.numShots;
        break;
    default:
        energyUsage = pHeld->energyUsage;
        break;
    }

    if (pOwner->status.weaponEnergy >= energyUsage) {
        switch (pHeld->type) {
        case 20:
            {
                sWeaponResMines *pMines = gWeaponVar.pRes->pMines;

                if (pOwner->status.weaponEnergy >= pHeld->energyUsage) {
                    cost = pHeld->energyUsage;
                    pHeld->misc = pMines->coreData.numShots;
                } else {
                    f32 tc;

                    tc = (float) pOwner->status.weaponEnergy / energyUsage;
                    pHeld->misc = (int) tc;
                    cost = pHeld->misc * energyUsage;
                }
            }
            break;
        default:
            cost = energyUsage;
            break;
        }

        return cost;
    }
    return 0;
}

/*
================
WeaponSetupCannon
================
*/
void WeaponSetupCannon(sWeapon *pWeapon, f32 time)
{
    sWeaponResCannons *pRes = (sWeaponResCannons *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = 0.0f;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, pRes->gunOffset, &pWeapon->mat);

    pWeapon->misc = 0;

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }
    WeaponSpawnVeffect(pWeapon, time);
}

/*
================
WeaponControlCannon
================
*/
void WeaponControlCannon(sWeapon *pWeapon, f32 time)
{
    sWeaponResCannons *pRes = (sWeaponResCannons *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 rayStart = { 0 };
    s32 whichSide = 0;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, pRes->gunOffset, &pWeapon->mat);

    if (pWeapon->misc == 0) {
        if (pWeapon->timeWhenStarted + pRes->spinupTime > time) {
            return;
        } else {
            pWeapon->sfxHandle1 = XG4DemoSoundPlayCannonLoop();
            pWeapon->misc = 1;
        }
    }

    if (pWeapon->misc == 2) {
        if (pWeapon->sfxHandle1 != -1) {
            XG4DemoSoundStopCannonLoop(pWeapon->sfxHandle1);
            pWeapon->sfxHandle1 = -1;
        }

        if (pWeapon->timeWhenStarted > pRes->spindownTime) {
            WeaponRemove(&pWeapon, time);
            return;
        }
    }

    if (pWeapon->misc == 1) {
        sVec3 rayStart = { 0 };
        sVec3 rayEnd = { 0 };
        sVec3 colPoi;
        sVec3 colNorm;
        s32 colMtl;
        bool pCol;

        colMtl = 0;
        pCol = false;

        rayStart.y = 5.0f - pRes->gunOffset[0].y;
        rayStart.z = 5.0f;
        Vec3_MulMat(&rayStart, &rayStart, &pOwner->physics.mat);
        Vec3_Add(&rayStart, &rayStart, &pWeapon->pos);

        rayEnd.y = -5.0f - pRes->gunOffset[0].y;
        rayEnd.z = 5.0f;
        Vec3_MulMat(&rayEnd, &rayEnd, &pOwner->physics.mat);
        Vec3_Add(&rayEnd, &rayEnd, &pWeapon->pos);

        pCol = XG4ColRayCast(&rayStart, &rayEnd, &colPoi, &colNorm, &colMtl);

        if (pCol == false) {
            // nothing under this test in the release
        } else {
            f32 dist;
            s16 aimUD;
            sMat33 rotMat;

            Vec3_Sub(&colPoi, &colPoi, &rayStart);
            dist = Vec3_Len(&colPoi);
            dist += pRes->gunOffset[0].y;

            dist -= 5.0f;
            colMtl = Math_ArcTan(dist / 5.0f);

            aimUD = colMtl;

            aimUD += (tAngle) (aimUD * (pOwner->physics.speed * 2.0f));

            if ((aimUD < 0 ? -aimUD : aimUD) >= 129) {
                Mat33_SetRotXYZ(&rotMat, (unsigned short) aimUD, 0, 0);

                Mat33_Mul(&pWeapon->mat, &rotMat, &pWeapon->mat);
            }
        }

        if (time > pWeapon->miscF) {
            if (pWeapon->pVeffect[0]) {
                VeffectRemove(pWeapon->pVeffect[0]);
            }
        }
        if (time > pWeapon->miscF2) {
            if (pWeapon->pVeffect[1]) {
                VeffectRemove(pWeapon->pVeffect[1]);
            }
        }

        if (pWeapon->fireRequest == 1) {
            pWeapon->parentSpeed = Vec3_Len(&pOwner->physics.vel);

            whichSide = pWeapon->pHeld->totalFired % 2;

            if (!pWeapon->pWeaponSubStart) {
                pWeapon->pWeaponSubStart =
                        WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[whichSide], time);
                UASSERT(1558, pWeapon->pWeaponSubStart);
                pWeapon->pWeaponSubStart->misc = 0;

                pWeapon->pVeffect[0] =
                        VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[0]->offset, &pWeapon->norm, 1, &pWeapon->pVeffect, 0);
                pWeapon->miscF = time + 50.0f;
            } else {
                sWeaponSub *pSub =
                        WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon,
                        &pRes->gunOffset[whichSide], time);

                UASSERT(1569, pSub);
                pSub->misc = 0;

                UASSERT(1572, !pWeapon->pVeffect[whichSide]);
                pWeapon->pVeffect[whichSide] =
                        VeffectAdd((u32) pWeapon->pVeffectRes[whichSide]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[whichSide]->offset, &pWeapon->norm, 1, &pWeapon->pVeffect[whichSide], 0);
                if (whichSide) {
                    pWeapon->miscF2 = time + 50.0f;
                } else {
                    pWeapon->miscF = time + 50.0f;
                }
            }
            switch (pWeapon->type) {
            case 0:
                XG4DemoSoundPlayCannonfire(&pWeapon->pos, 1);
                break;
            case 1:
                XG4DemoSoundPlayCannonfire(&pWeapon->pos, 2);
                break;
            case 2:
                XG4DemoSoundPlayCannonfire(&pWeapon->pos, 3);
                break;
            }

            pWeapon->pHeld->totalFired++;
            pWeapon->subTimeLastSpawned = time;

            pOwner->status.weaponEnergy -= pRes->coreData.energyUse;
        } else {
            if (pWeapon->fireRequest == 0) {
                pWeapon->misc = 2;
                pWeapon->timeWhenStarted = time;
                pWeapon->fireRequest = 0;
            }
        }
    }

    WeaponSubControl(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponTerminateCannon
================
*/
void WeaponTerminateCannon(sWeapon *pWeapon, f32 time)
{
    s32 ct;

    for (ct = 0; ct < 12; ct++) {
        if (pWeapon->pVeffect[ct]) {
            VeffectRemove(pWeapon->pVeffect[ct]);
        }
    }

    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponSetupRockets
================
*/
void WeaponSetupRockets(sWeapon *pWeapon, f32 time)
{
    sWeaponResRockets *pRes = (sWeaponResRockets *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pOwner->mat);

    pWeapon->pVeffect[0] = NULL;
    pWeapon->pVeffect[1] = NULL;

    if (pRes->timeBetweenShots == 0) {
        for (ct = 0; ct < pRes->coreData.numShots; ct++) {
            if (ct == 0) {
                pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, pRes->gunOffset, time);
                UASSERT(1859, pWeapon->pWeaponSubStart);
                pWeapon->pWeaponSubStart->miscF = pRes->heightOverFloor;
                WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
            } else {
                sWeaponSub *pSub = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[1], time);

                UASSERT(1866, pSub);
                pSub->miscF = pRes->heightOverFloor;
                WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
            }
        }
        pWeapon->misc = pRes->coreData.numShots;
    } else {
        pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[1], time);
        UASSERT(1877, pWeapon->pWeaponSubStart);
        pWeapon->pWeaponSubStart->miscF = pRes->heightOverFloor;
        WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);

        pWeapon->pVeffect[0] =
                VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, pWeapon, &pWeapon->pVeffectRes[0]->offset,
                &pWeapon->norm, 1, &pWeapon->pVeffect, 0);
        pWeapon->miscF = time + 80.0f;

        pWeapon->misc = 1;
    }

    pWeapon->miscF2 = 0.0f;

    Vec3_Copy(&pWeapon->vel, &pOwner->physics.vel);

    pWeapon->subTimeLastSpawned = time;
}

/*
================
WeaponControlRockets
================
*/
void WeaponControlRockets(sWeapon *pWeapon, f32 time)
{
    sWeaponResRockets *pRes = (sWeaponResRockets *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);

    WeaponSubControl(pWeapon->pWeaponSubStart, time);

    if (time > pWeapon->miscF) {
        if (pWeapon->pVeffect[0]) {
            VeffectRemove(pWeapon->pVeffect[0]);
        }
    }
    if (time > pWeapon->miscF2) {
        if (pWeapon->pVeffect[1]) {
            VeffectRemove(pWeapon->pVeffect[1]);
        }
    }

    if (pWeapon->subTimeLastSpawned + pRes->timeBetweenShots < time && pWeapon->misc != pRes->coreData.numShots) {
        sWeaponSub *pSub;

        pWeapon->pVeffect[pWeapon->misc % 2] =
                VeffectAdd((u32) pWeapon->pVeffectRes[pWeapon->misc % 2]->pVeffectRes, pWeapon,
                &pWeapon->pVeffectRes[pWeapon->misc % 2]->offset, &pWeapon->norm, 1,
                &pWeapon->pVeffect[pWeapon->misc % 2], 0);
        if (pWeapon->misc & 1) {
            pWeapon->miscF2 = time + 80.0f;
        } else {
            pWeapon->miscF = time + 80.0f;
        }

        pWeapon->misc++;
        pSub = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[pWeapon->misc % 2], time);
        UASSERT(1944, pSub);
        pSub->miscF = pRes->heightOverFloor;
        WeaponSubControlHandover(pSub, time);
        pWeapon->subTimeLastSpawned = time;
    }

    if (pWeapon->misc == pRes->coreData.numShots && time > pWeapon->miscF2 && time > pWeapon->miscF) {
        WeaponRemove(pWeapon->pCaller, time);
    }
}

/*
================
WeaponTerminateRockets
================
*/
void WeaponTerminateRockets(sWeapon *pWeapon, f32 time)
{
    s32 ct;

    for (ct = 0; ct < 2; ct++) {
        if (pWeapon->pVeffect[ct]) {
            VeffectRemove(pWeapon->pVeffect[ct]);
        }
    }
}

/*
================
WeaponSetupHeatseeker
================
*/
void WeaponSetupHeatseeker(sWeapon *pWeapon, f32 time)
{
    sWeaponResHeatseeker *pRes = (sWeaponResHeatseeker *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    pWeapon->misc3 = 0;
    pWeapon->subTimeLastSpawned = 0.0f;
    pWeapon->misc2 = 0;

    pOwner->weaponInfo.canFire = 0;

    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
}

/*
================
WeaponControlHeatseeker
================
*/
void WeaponControlHeatseeker(sWeapon *pWeapon, f32 time)
{
    sWeaponResHeatseeker *pRes = (sWeaponResHeatseeker *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 *pTargetPos;
    f32 dist;
    sVec3 diff;

    if (pWeapon->misc3 == 0) {
        sVec3 norm = { 0.0f, 0.0f, 1.0f };

        Vec3_Copy(&pWeapon->pos, &pOwner->pos);
        Vec3_MulMat(&pWeapon->norm, &norm, &pOwner->mat);

        WeaponHeatseekerTargets(pWeapon, time);
    }

    if (pOwner->weaponInfo.canFire && pWeapon->fireRequest) {
        pWeapon->misc3 = 1;
        pOwner->status.weaponEnergy -= pRes->coreData.energyUse;
        pWeapon->fireRequest = 0;
    }

    if (pWeapon->misc3 == 1) {
        if (pWeapon->subTimeLastSpawned + pRes->timeBetweenShots < time) {
            switch (pOwner->weaponInfo.lockOnHim[pWeapon->misc2].type) {
            case 0:
                {
                    sDestructInstance *pInstance;

                    pInstance = pOwner->weaponInfo.lockOnHim[pWeapon->misc2].pTarget;
                    pTargetPos = (sVec3 *) &pInstance->mat.Wx;
                    break;
                }
            case 1:
                {
                    sWeaponLev_Instance *pInstance;

                    pInstance = pOwner->weaponInfo.lockOnHim[pWeapon->misc2].pTarget;
                    pTargetPos = &pInstance->pos;
                    break;
                }
            case 2:
                {
                    sCycle *pInstance;

                    pInstance = pOwner->weaponInfo.lockOnHim[pWeapon->misc2].pTarget;
                    pTargetPos = &pInstance->pos;
                    break;
                }
            }

            Vec3_Sub(&diff, pTargetPos, &pWeapon->pos);

            dist = Vec3_Len(&diff);
            Vec3_Copy(&pWeapon->acc, &diff);

            pWeapon->miscF = 1.0f / dist;

            if (dist < 50.0f) {
                pWeapon->miscF2 = dist / 50.0f;
            } else {
                pWeapon->miscF2 = 1.0f;
            }

            Mat33_Copy(&pWeapon->mat, &pOwner->mat);

            if (pWeapon->misc2 == 0) {
                pWeapon->misc = 0;
                pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, pRes->gunOffset, time);

                pWeapon->pWeaponSubStart->number = 0;

                pWeapon->pWeaponSubStart->pTargetPos = pTargetPos;

                WeaponBuildMat(&pWeapon->pWeaponSubStart->mat, &diff);

                WeaponSubControl(pWeapon->pWeaponSubStart, time);
                WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
            } else {
                sWeaponSub *pSub;

                pWeapon->misc = pWeapon->misc2 % 2;
                pSub = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[pWeapon->misc], time);

                pSub->number = pWeapon->misc2;

                pSub->pTargetPos = pTargetPos;

                WeaponBuildMat(&pSub->mat, &diff);

                WeaponSubControl(pSub, time);
                WeaponSubControlHandover(pSub, time);
            }

            pWeapon->subTimeLastSpawned = time;

            pWeapon->misc2++;
            if (pWeapon->misc2 == pRes->coreData.numShots) {
                pWeapon->misc3 = 0;
                pWeapon->misc2 = 0;
                pOwner->weaponInfo.canFire = 0;
            }
        }
    }
}

/*
================
WeaponTerminateHeatseeker
================
*/
void WeaponTerminateHeatseeker(sWeapon *pWeapon, f32 time)
{
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sWeaponResHeatseeker *pRes = (sWeaponResHeatseeker *) pWeapon->pRes;
    s32 ct;

    pWeapon->target = -1;

    for (ct = 0; ct < pRes->coreData.numShots; ct++) {
        pOwner->weaponInfo.lockOnHim[ct].target = -1;
        pOwner->weaponInfo.lockOnHim[ct].pTarget = NULL;
        pOwner->weaponInfo.lockOnHim[ct].canFire = 0;
    }
}

/*
================
WeaponHeatseekerTargets
================
*/
void WeaponHeatseekerTargets(sWeapon *pWeapon, f32 time)
{
    sWeaponResHeatseeker *pRes = (sWeaponResHeatseeker *) pWeapon->pRes;
    sWeaponLev_Instance *pInstance;
    sCycle *pCycle;
    sCycle *pOwner;
    s32 ct;
    s32 totalTargets;
    f32 pointsOffensive;
    f32 pointsDefensive;
    f32 pointsBikes;
    sVec3 delta;
    sVec3 norm2;
    f32 dist;
    f32 dp;
    f32 radius;

    totalTargets = 0;
    pointsOffensive = 0.0f;
    pointsDefensive = 0.0f;
    pointsBikes = 0.0f;

    pOwner = CycleGetCycle(pWeapon->owner);

    pOwner->weaponInfo.lockBikes = 0;
    pOwner->weaponInfo.lockOffensive = 0;
    pOwner->weaponInfo.lockDefensive = 0;

    radius = Math_Cos((pWeapon->pLockonParam->radius * 16384.0f / 90.0f));

    for (ct = 0; ct < (int) gLevelVar.pLevelRes->pDestruct->numObjects; ct++) {
        if (gDestructVar.desFlags[ct] != 2) {
            Vec3_Sub(&delta, &pWeapon->pos, (sVec3 *) &gLevelVar.pLevelRes->pDestruct->pEntrys[ct].pIns->mat.Wx);
            dist = Vec3_Len(&delta);

            if (dist > pWeapon->pLockonParam->range) {
                continue;
            }

            Vec3_NormCopy(&norm2, &delta);
            dp = Vec3_Dot(&pWeapon->norm, &norm2);

            if (dp > 0.0f) {
                continue;
            }

            if (-dp < radius) {
                continue;
            }

            pointsDefensive += 1.0f;

            pOwner->weaponInfo.targets[totalTargets].pTarget = gLevelVar.pLevelRes->pDestruct->pEntrys[ct].pIns;
            pOwner->weaponInfo.targets[totalTargets].type = 0;
            pOwner->weaponInfo.targets[totalTargets].dist = dist;
            pOwner->weaponInfo.lockDefensive++;

            totalTargets++;

            UASSERT(2308, totalTargets < WEAPON_LOCKON_TARGETS);
        }
    }

    if (gLevelVar.pLevelRes->pWeaponInstances) {
        pInstance = gLevelVar.pLevelRes->pWeaponInstances->pWeaponLev_Instances;
        for (ct = 0; ct < gLevelVar.pLevelRes->pWeaponInstances->numInstances; ct++) {
            if (pInstance->pWeapon) {
                Vec3_Sub(&delta, &pWeapon->pos, &pInstance->pWeapon->pos);
                dist = Vec3_Len(&delta);

                if (dist > pWeapon->pLockonParam->range) {
                    pInstance++;
                    continue;
                }

                Vec3_NormCopy(&norm2, &delta);
                dp = Vec3_Dot(&pWeapon->norm, &norm2);

                if (dp > 0.0f) {
                    pInstance++;
                    continue;
                }

                if (-dp < radius) {
                    pInstance++;
                    continue;
                }

                pointsOffensive += 3.0f;

                pOwner->weaponInfo.targets[totalTargets].pTarget = pInstance;
                pOwner->weaponInfo.targets[totalTargets].type = 1;
                pOwner->weaponInfo.targets[totalTargets].dist = dist;
                pOwner->weaponInfo.lockOffensive++;

                totalTargets++;

                UASSERT(2358, totalTargets < WEAPON_LOCKON_TARGETS);
            }
            pInstance++;
        }
    } else {
        pointsOffensive = 0.0f;
    }

    for (ct = 0; ct < (int) gCycleVar.numCycles; ct++) {
        pCycle = CycleGetCycle(ct);

        if (ct == pWeapon->owner) {
            continue;
        }

        if (pCycle->status.alive) {
            continue;
        }

        Vec3_Sub(&delta, &pWeapon->pos, &pCycle->pos);

        Vec3_NormCopy(&norm2, &delta);
        dp = Vec3_Dot(&pWeapon->norm, &norm2);

        if (dp > 0.0f) {
            continue;
        }

        if (-dp < radius) {
            continue;
        }

        dist = Vec3_Len(&delta);
        if (dist > pWeapon->pLockonParam->range) {
            continue;
        }
        pointsBikes += 2.0f;

        pOwner->weaponInfo.targets[totalTargets].pTarget = pCycle;
        pOwner->weaponInfo.targets[totalTargets].type = 2;
        pOwner->weaponInfo.targets[totalTargets].dist = dist;
        pOwner->weaponInfo.lockBikes++;

        totalTargets++;

        UASSERT(2418, totalTargets < WEAPON_LOCKON_TARGETS);
    }

    dp = pointsBikes + pointsOffensive + pointsDefensive;

    if (totalTargets == 0) {
        pOwner->weaponInfo.canFire = 0;
    } else {
        pointsBikes *= pRes->coreData.numShots;
        pointsOffensive *= pRes->coreData.numShots;
        pointsDefensive *= pRes->coreData.numShots;

        pointsBikes /= dp;
        pointsOffensive /= dp;
        pointsDefensive /= dp;

        if (pointsBikes < 1.0f) {
            pointsBikes = 0.0f;
        }
        if (pointsOffensive < 1.0f) {
            pointsOffensive = 0.0f;
        }
        if (pointsDefensive < 1.0f) {
            pointsDefensive = 0.0f;
        }

        pOwner->weaponInfo.rocketBikes = (int) pointsBikes;
        pOwner->weaponInfo.rocketOffensive = (int) pointsOffensive;
        pOwner->weaponInfo.rocketDefensive = (int) pointsDefensive;

        pointsBikes -= pOwner->weaponInfo.rocketBikes;
        pointsOffensive -= pOwner->weaponInfo.rocketOffensive;
        pointsDefensive -= pOwner->weaponInfo.rocketDefensive;

        if (pointsBikes > pointsOffensive && pointsBikes > pointsDefensive) {
            pOwner->weaponInfo.rocketBikes++;
        }
        if (pointsOffensive > pointsDefensive && pointsOffensive > pointsBikes) {
            pOwner->weaponInfo.rocketOffensive++;
        }
        if (pointsDefensive > pointsOffensive && pointsDefensive > pointsBikes) {
            pOwner->weaponInfo.rocketDefensive++;
        }
        if (pointsBikes == pointsOffensive && pointsBikes == pointsDefensive && pointsBikes != 0.0f) {
            pOwner->weaponInfo.rocketOffensive++;
        } else {
            if (pointsBikes == pointsOffensive && pointsBikes != 0.0f) {
                pOwner->weaponInfo.rocketOffensive++;
            } else {
                if (pointsBikes == pointsDefensive && pointsBikes != 0.0f) {
                    pOwner->weaponInfo.rocketBikes++;
                } else {
                    if (pointsDefensive == pointsOffensive && pointsDefensive != 0.0f) {
                        pOwner->weaponInfo.rocketOffensive++;
                    }
                }
            }
        }

        UASSERT(2503, (pOwner->weaponInfo.rocketBikes + pOwner->weaponInfo.rocketOffensive
                + pOwner->weaponInfo.rocketDefensive) == pRes->coreData.numShots);

        WeaponHeatseekerFinalise(pOwner, pOwner->weaponInfo.rocketDefensive, pOwner->weaponInfo.lockDefensive, 0);
        WeaponHeatseekerFinalise(pOwner, pOwner->weaponInfo.rocketOffensive, pOwner->weaponInfo.lockOffensive, 1);
        WeaponHeatseekerFinalise(pOwner, pOwner->weaponInfo.rocketBikes, pOwner->weaponInfo.lockBikes, 2);

        pOwner->weaponInfo.canFire = 1;
    }
}

/*
================
WeaponHeatseekerFinalise
================
*/
void WeaponHeatseekerFinalise(sCycle *pOwner, s32 numRockets, s32 numLocks, s32 type)
{
    if (numRockets) {
        s32 ct2;
        s32 ct;
        s32 offset;
        s32 rocketOffset;

        switch (type) {
        case 0:
            offset = 0;
            rocketOffset = 0;
            break;
        case 1:
            offset = pOwner->weaponInfo.lockDefensive;
            rocketOffset = pOwner->weaponInfo.rocketDefensive;
            break;
        case 2:
            offset = pOwner->weaponInfo.lockDefensive + pOwner->weaponInfo.lockOffensive;
            rocketOffset = pOwner->weaponInfo.rocketDefensive + pOwner->weaponInfo.rocketOffensive;
            break;
        }

        for (ct2 = offset; ct2 < offset + numLocks; ct2++) {
            for (ct = ct2; ct < offset + numLocks; ct++) {
                if (pOwner->weaponInfo.targets[ct].dist < pOwner->weaponInfo.targets[ct2].dist) {
                    f32 temp = pOwner->weaponInfo.targets[ct2].dist;

                    pOwner->weaponInfo.targets[ct2].dist = pOwner->weaponInfo.targets[ct].dist;
                    pOwner->weaponInfo.targets[ct].dist = temp;
                }
            }
        }

        for (ct = 0; ct < numRockets; ct++) {
            pOwner->weaponInfo.lockOnHim[rocketOffset + ct].type = type;
            pOwner->weaponInfo.lockOnHim[rocketOffset + ct].target = -1;

            if (ct >= numLocks) {
                pOwner->weaponInfo.lockOnHim[rocketOffset + ct].pTarget =
                        pOwner->weaponInfo.targets[ct % numLocks + offset].pTarget;
            } else {
                pOwner->weaponInfo.lockOnHim[rocketOffset + ct].pTarget =
                        pOwner->weaponInfo.targets[offset + ct].pTarget;
            }
        }
    }
}

/*
================
WeaponSetupBomb
================
*/
void WeaponSetupBomb(sWeapon *pWeapon, f32 time)
{
    sWeaponResBomb *pRes = (sWeaponResBomb *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    for (ct = 0; ct < pRes->coreData.numShots; ct++) {
        pWeapon->misc = ct;

        if (ct == 0) {
            pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[ct], time);
        } else {
            WeaponSubAdd(pWeapon->pWeaponSubStart, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[ct], time);
        }
    }

    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);

    pWeapon->subTimeLastSpawned = time;
}

/*
================
WeaponControlBomb
================
*/
void WeaponControlBomb(sWeapon *pWeapon, f32 time)
{
    sWeaponResBomb *pRes = (sWeaponResBomb *) pWeapon->pRes;

    WeaponSubControl(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponTerminateBomb
================
*/
void WeaponTerminateBomb(sWeapon *pWeapon, f32 time)
{
}

/*
================
WeaponSetupNuke
================
*/
void WeaponSetupNuke(sWeapon *pWeapon, f32 time)
{
    sWeaponResNuke *pRes = (sWeaponResNuke *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 offset;

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&offset, &pRes->gunOffset, &pWeapon->mat);

    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &offset);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    pWeapon->misc = 0;

    Vec3_Copy(&pWeapon->vel, &pRes->launchVel);

    WeaponSpawnVeffect(pWeapon, time);

    pWeapon->pXMD = pRes->pXMD;
    UASSERT(2705, pWeapon->pXMD);
}

/*
================
WeaponControlNuke
================
*/
void WeaponControlNuke(sWeapon *pWeapon, f32 time)
{
    sWeaponResNuke *pRes = (sWeaponResNuke *) pWeapon->pRes;
    sCycle *pOwnerCycle = CycleGetCycle(pWeapon->owner);

    if (pWeapon->misc == 0) {
        sVec3 rayEnd = { 0.0f, -4.0f, 0.0f };
        sVec3 colpoi;
        sVec3 colnorm;
        s32 colmtl;
        s32 col = 0;
        sVec3 worldVel = { 0 };

        worldVel.y = -pRes->localGravity;

        Vec3_Add(&pWeapon->vel, &pWeapon->vel, &worldVel);

        if (pWeapon->vel.y < -1.0f) {
            pWeapon->vel.y = -1.0f;
        }

        worldVel.z = pOwnerCycle->physics.speed;
        Vec3_Add(&worldVel, &worldVel, &pWeapon->vel);

        Vec3_MulMat(&worldVel, &worldVel, &pWeapon->mat);
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &worldVel);
        Vec3_Copy(&pWeapon->posOld, &pWeapon->pos);

        if (pWeapon->vel.y < 0.0f) {
            Vec3_MulMat(&rayEnd, &rayEnd, &pWeapon->mat);
            Vec3_Add(&rayEnd, &rayEnd, &pWeapon->pos);
            col = XG4ColRayCast(&pWeapon->pos, &rayEnd, &colpoi, &colnorm, &colmtl);

            if (col) {
                if (colmtl == 1) {
                    f32 dist;

                    Vec3_Sub(&rayEnd, &pWeapon->pos, &colpoi);
                    dist = Vec3_Len(&rayEnd);

                    if (dist < 1.0f) {
                        pWeapon->misc = 1;
                        pWeapon->timeWhenEnds = time + pRes->detonateLifetime;

                        VeffectRemove(pWeapon->pVeffect[0]);

                        pWeapon->pVeffect[1] =
                                VeffectAdd((u32) pWeapon->pVeffectRes[1]->pVeffectRes, pWeapon,
                                &pWeapon->pVeffectRes[1]->offset, &colnorm, 1, &pWeapon->pVeffect[1], 0);

                        pWeapon->pVeffect[2] =
                                VeffectAdd((u32) pWeapon->pVeffectRes[2]->pVeffectRes, pWeapon,
                                &pWeapon->pVeffectRes[1]->offset, &colnorm, 1, &pWeapon->pVeffect[2], 0);

                        pWeapon->pXMD = NULL;
                        return;
                    }
                }
            }
        }
    }

    if (pWeapon->misc == 1) {
        // nothing under this test in the release
    }

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponTerminateNuke
================
*/
void WeaponTerminateNuke(sWeapon *pWeapon, f32 time)
{
}

/*
================
WeaponSetupElectrical
================
*/
void WeaponSetupElectrical(sWeapon *pWeapon, f32 time)
{
    sWeaponResElectrical *pRes = (sWeaponResElectrical *) pWeapon->pRes;
    sCycle *pCycle = CycleGetCycle(pWeapon->owner);
    sVec3 tempVec;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->miscF = 1.0f;

    pWeapon->subTimeLastSpawned = 0.0f;
    pWeapon->timeWhenStarted = time;

    pWeapon->misc = 0;
    pWeapon->misc2 = 0;
    pWeapon->misc3 = 0;

    Mat33_Copy(&pWeapon->mat, &pCycle->mat);
    Vec3_Copy(&pWeapon->pos, &pCycle->pos);
    Vec3_MulMat(&tempVec, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempVec);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    WeaponVeffectElectricalMain(pWeapon, time, 0);
}

/*
================
WeaponControlElectrical1
================
*/
void WeaponControlElectrical1(sWeapon *pWeapon, f32 time)
{
    sWeaponResElectrical *pRes = (sWeaponResElectrical *) pWeapon->pRes;
    sCycle *pCycle = CycleGetCycle(pWeapon->owner);
    u32 ct;
    sVec3 tempVec;
    sVec3 delta;
    f32 len;

    Mat33_Copy(&pWeapon->mat, &pCycle->mat);
    Vec3_Copy(&pWeapon->pos, &pCycle->pos);
    Vec3_MulMat(&tempVec, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempVec);

    pWeapon->miscF += pRes->growthRate;
    if (pWeapon->miscF > pRes->radius) {
        pWeapon->miscF = pRes->radius;
    }

    WeaponVeffectElectricalMain(pWeapon, time, 1);

    if (pWeapon->misc == 1) {
        pCycle = CycleGetCycle(pWeapon->target);

        if (pCycle->weaponInfo.empHitMe == pWeapon->owner) {
            if (pCycle->weaponInfo.pEMPVeffect) {
                sVec3 offset = { 0.0f, 1.0f, 0.0f };

                Vec3_Sub(&delta, &pWeapon->pos, &pCycle->pos);
                len = Vec3_Len(&delta);

                Vec3_MulMat(&offset, &offset, &pCycle->mat);
                Vec3_Copy(&pCycle->weaponInfo.pEMPVeffect->posTarget, &pCycle->pos);
                Vec3_Add(&pCycle->weaponInfo.pEMPVeffect->posTarget, &pCycle->weaponInfo.pEMPVeffect->posTarget,
                        &offset);

                pCycle->weaponInfo.pEMPVeffect->misc2 = len / pRes->radius;
            }
        }
    }

    if (pWeapon->misc == 0) {
        sCycle *pTarget = NULL;
        s32 bestTarget = -1;
        f32 bestDistance = -1.0f;

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            pCycle = CycleGetCycle(ct);
            UASSERT(2930, pCycle);

            if (pWeapon->owner == ct) {
                continue;
            }

            Vec3_Sub(&delta, &pWeapon->pos, &pCycle->pos);
            len = Vec3_Len(&delta);

            if (len < pWeapon->miscF) {
                if (len < bestDistance || bestTarget == -1) {
                    bestTarget = ct;
                    bestDistance = len;
                    pTarget = pCycle;
                }
            }
        }

        if (pTarget) {
            pTarget->weaponInfo.empHitMe = pWeapon->owner;
            pTarget->weaponInfo.empHitMeExpire = time + pRes->affectLifetime;

            if (pTarget->weaponInfo.pEMPVeffect) {
                VeffectRemove(pTarget->weaponInfo.pEMPVeffect);
            }
            pTarget->weaponInfo.pEMPVeffect =
                    VeffectAdd((u32) pWeapon->pVeffectRes[1]->pVeffectRes, pWeapon, &pWeapon->pVeffectRes[1]->offset,
                    &pWeapon->norm, 1, &pTarget->weaponInfo.pEMPVeffect, 0);
            pTarget->weaponInfo.pEMPVeffect->misc2 = bestDistance / pRes->radius;

            pWeapon->misc = 1;
            pWeapon->target = bestTarget;
        }
    }

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponControlElectrical2
================
*/
void WeaponControlElectrical2(sWeapon *pWeapon, f32 time)
{
    sWeaponResElectrical *pRes = (sWeaponResElectrical *) pWeapon->pRes;
    sCycle *pCycle = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 tempVec;
    sCycle *pTarget;
    s32 bestTarget;
    f32 bestDistance;
    sCycle *pOriginator;

    pTarget = NULL;
    bestTarget = -1;
    bestDistance = -1.0f;

    Mat33_Copy(&pWeapon->mat, &pCycle->mat);
    Vec3_Copy(&pWeapon->pos, &pCycle->pos);
    Vec3_MulMat(&tempVec, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempVec);

    pWeapon->miscF += pRes->growthRate;
    if (pWeapon->miscF > pRes->radius) {
        pWeapon->miscF = pRes->radius;
    }

    WeaponVeffectElectricalMain(pWeapon, time, 1);

    for (ct = 0; ct < pWeapon->misc3; ct++) {
        sVec3 delta;
        f32 len;
        s32 cycleNum;

        if (pWeapon->misc3 == 1 || ct == 0) {
            pOriginator = NULL;
        } else {
            cycleNum = pWeapon->misc2 >> ((ct - 1) * 4);
            cycleNum &= 0xF;
            pOriginator = CycleGetCycle(cycleNum);
        }

        cycleNum = pWeapon->misc2 >> (ct * 4);
        cycleNum &= 0xF;
        pCycle = CycleGetCycle(cycleNum);

        if (pCycle->weaponInfo.empHitMe == pWeapon->owner) {
            if (pCycle->weaponInfo.pEMPVeffect) {
                sVec3 offset = { 0.0f, 1.0f, 0.0f };

                if (ct == 0) {
                    Vec3_Sub(&delta, &pWeapon->pos, &pCycle->pos);
                } else {
                    UASSERT(3060, pOriginator);
                    Vec3_Sub(&delta, &pOriginator->pos, &pCycle->pos);
                }
                len = Vec3_Len(&delta);

                Vec3_MulMat(&offset, &offset, &pCycle->mat);
                Vec3_Copy(&pCycle->weaponInfo.pEMPVeffect->posTarget, &pCycle->pos);
                Vec3_Add(&pCycle->weaponInfo.pEMPVeffect->posTarget, &pCycle->weaponInfo.pEMPVeffect->posTarget,
                        &offset);

                pCycle->weaponInfo.pEMPVeffect->misc2 = len / pRes->radius;

                pCycle->weaponInfo.pEMPVeffect->colourScale = 0xFFFFFFFF - ct * 0x2A800000;
            }
            continue;
        }
    }

    if (pWeapon->misc3 < 6 && time > pWeapon->subTimeLastSpawned) {
        s32 cycleNum = pWeapon->misc2 >> ((pWeapon->misc3 - 1) * 4);
        sVec3 delta;
        f32 len;

        cycleNum &= 0xF;
        pOriginator = CycleGetCycle(cycleNum);

        for (ct = 0; ct < (int) gCycleVar.numCycles; ct++) {
            pCycle = CycleGetCycle(ct);
            UASSERT(3095, pCycle);

            if (pWeapon->owner == ct) {
                continue;
            }

            if (pCycle->weaponInfo.empHitMe == pWeapon->owner) {
                continue;
            }

            if (pWeapon->misc3 == 0) {
                Vec3_Sub(&delta, &pWeapon->pos, &pCycle->pos);
            } else {
                Vec3_Sub(&delta, &pOriginator->pos, &pCycle->pos);
            }
            len = Vec3_Len(&delta);

            if (len < pWeapon->miscF) {
                if (len < bestDistance || bestTarget == -1) {
                    bestTarget = ct;
                    bestDistance = len;
                    pTarget = pCycle;
                }
            }
        }

        if (pTarget) {
            pTarget->weaponInfo.empHitMe = pWeapon->owner;
            pTarget->weaponInfo.empHitMeExpire = time + pRes->affectLifetime;

            if (pTarget->weaponInfo.pEMPVeffect) {
                VeffectRemove(pTarget->weaponInfo.pEMPVeffect);
            }

            if (pWeapon->misc3 == 0) {
                pTarget->weaponInfo.pEMPVeffect =
                        VeffectAdd((u32) pWeapon->pVeffectRes[1]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[1]->offset, &gNorm, 1, &pTarget->weaponInfo.pEMPVeffect, 0);
            } else {
                sVec3 tempOffset = { 0.0f, 1.0f, 0.0f };

                UASSERT(3154, pOriginator);
                pTarget->weaponInfo.pEMPVeffect =
                        VeffectAdd((u32) pWeapon->pVeffectRes[1]->pVeffectRes, pOriginator, &tempOffset, &gNorm, 0,
                        &pTarget->weaponInfo.pEMPVeffect, 0);
            }
            pTarget->weaponInfo.pEMPVeffect->misc2 = bestDistance / pRes->radius;

            pWeapon->misc2 += bestTarget << (pWeapon->misc3 * 4);
            pWeapon->misc3++;

            pWeapon->subTimeLastSpawned = time + 200.0f;
        }
    }

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponTerminateElectrical
================
*/
void WeaponTerminateElectrical(sWeapon *pWeapon, f32 time)
{
    u32 ct;
    sCycle *pCycle;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        pCycle = CycleGetCycle(ct);
        UASSERT(3188, pCycle);

        if (pCycle->weaponInfo.empHitMe == pWeapon->owner) {
            if (pCycle->weaponInfo.pEMPVeffect) {
                VeffectRemove(pCycle->weaponInfo.pEMPVeffect);
            }
            pCycle->weaponInfo.empHitMe = -1;
        }
    }

    WeaponVeffectElectricalMain(pWeapon, time, 2);
}

/*
================
WeaponVeffectElectricalMain
================
*/
void WeaponVeffectElectricalMain(sWeapon *pWeapon, f32 time, s32 mode)
{
    s32 ct;

    if (mode == 0) {
        sVec3 offset = { -0.5f, -0.5f, 1.6f };
        sVec3 norm = { 0.0f, 0.0f, 1.0f };

        Vec3_MulMat(&norm, &norm, &pWeapon->mat);
        pWeapon->pVeffect[3] =
                VeffectAdd((u32) pWeapon->pVeffectRes[2]->pVeffectRes, pWeapon, &offset, &norm, 1,
                &pWeapon->pVeffect[3], 0);

        offset.x = 0.5f;
        pWeapon->pVeffect[4] =
                VeffectAdd((u32) pWeapon->pVeffectRes[2]->pVeffectRes, pWeapon, &offset, &norm, 1,
                &pWeapon->pVeffect[3], 0);

        offset.z = 0.1f;
        pWeapon->pVeffect[5] =
                VeffectAdd((u32) pWeapon->pVeffectRes[2]->pVeffectRes, pWeapon, &offset, &norm, 1,
                &pWeapon->pVeffect[3], 0);

        offset.x = -0.5f;
        pWeapon->pVeffect[6] =
                VeffectAdd((u32) pWeapon->pVeffectRes[2]->pVeffectRes, pWeapon, &offset, &norm, 1,
                &pWeapon->pVeffect[3], 0);

        mode = 1;
    }

    if (mode == 1) {
        sVec3 posTarget;
        f32 length;

        length = (time - pWeapon->timeWhenStarted) / 1000.0f * 0.3f;
        if (length > 0.3f) {
            length = 0.3f;
        }
        if (length < 0.15f) {
            length = 0.15f;
        }

        for (ct = 3; ct < 7; ct++) {
            posTarget.x = VeffectRandom(-length, length);
            posTarget.y = VeffectRandom(-length, length);
            posTarget.z = VeffectRandom(-length, length);

            Vec3_MulMat(&posTarget, &posTarget, &pWeapon->mat);
            Vec3_Add(&pWeapon->pVeffect[ct]->posTarget, &pWeapon->pVeffect[ct]->pos, &posTarget);
        }
    }

    if (mode == 2) {
        for (ct = 3; ct < 7; ct++) {
            VeffectRemove(pWeapon->pVeffect[ct]);
        }
    }
}

/*
================
WeaponSetupEnergy
================
*/
void WeaponSetupEnergy(sWeapon *pWeapon, f32 time)
{
    sWeaponResCannons *pRes = (sWeaponResCannons *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = 0.0f;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);

    pWeapon->misc = 0;
}

/*
================
WeaponControlEnergy
================
*/
void WeaponControlEnergy(sWeapon *pWeapon, f32 time)
{
    sWeaponResCannons *pRes = (sWeaponResCannons *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    if (pWeapon->misc == 0) {
        if (pWeapon->timeWhenStarted + pRes->spinupTime > time) {
            return;
        } else {
            pWeapon->misc = 1;
        }
    }

    if (pWeapon->misc == 2) {
        if (pWeapon->timeWhenStarted + pRes->spindownTime < time) {
            WeaponRemove(&pWeapon, time);
            return;
        }
    }

    if (pWeapon->misc == 1) {
        Mat33_Copy(&pWeapon->mat, &pOwner->mat);

        if (pWeapon->fireRequest == 1) {
            if (!pWeapon->pWeaponSubStart) {
                pWeapon->pWeaponSubStart =
                        WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon,
                        &pRes->gunOffset[pWeapon->pHeld->totalFired % 2], time);
            } else {
                WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon,
                        &pRes->gunOffset[pWeapon->pHeld->totalFired % 2], time);
            }

            pWeapon->pHeld->totalFired++;
            pWeapon->subTimeLastSpawned = time;

            pOwner->status.weaponEnergy -= pRes->coreData.energyUse;
        } else {
            if (pWeapon->fireRequest == 0) {
                pWeapon->misc = 2;
                pWeapon->timeWhenStarted = time;
                pWeapon->fireRequest = 0;
            }
        }
    }

    WeaponSubControl(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponTerminateEnergy
================
*/
void WeaponTerminateEnergy(sWeapon *pWeapon, f32 time)
{
    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponSetupDeathstrike
================
*/
void WeaponSetupDeathstrike(sWeapon *pWeapon, f32 time)
{
    sWeaponResDeathstrike *pRes = (sWeaponResDeathstrike *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);

    pWeapon->misc = 0;
    pWeapon->misc2 = 0;
    pWeapon->miscF = time;
    pWeapon->misc3 = -1;

    pWeapon->pWeaponSubStart = NULL;
    if (!MemDEBUGBlockAllocLo((memHandle *) &pWeapon->pWeaponSubEnd, gCycleVar.numCycles * 4,
            __FILE__, 3409)) {
        UASSERT(3412, 0);
    }

    MemDEBUGBlockSet32(pWeapon->pWeaponSubEnd, 0, gCycleVar.numCycles * 4, __FILE__, 3415);
}

/*
================
WeaponControlDeathstrike
================
*/
void WeaponControlDeathstrike(sWeapon *pWeapon, f32 time)
{
    sWeaponResDeathstrike *pRes = (sWeaponResDeathstrike *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 *pTargetPos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sCycle *pTarget;
    s32 *pTargetList;
    s32 *pTargetListStart;
    f32 dist;    // unused as well
    sVec3 diff;    // unused as well

    pTarget = NULL;
    pTargetList = (s32 *) pWeapon->pWeaponSubEnd;
    pTargetListStart = &pTargetList[1];

    if (pWeapon->misc == 0) {
        if (WeaponDeathstrikeTargets(pWeapon, time)) {
            pWeapon->misc = 1;

            pWeapon->miscF = time + pRes->targetSwitchDelay;
        }
    }

    if (pWeapon->misc == 1) {
        s32 *pTargetListCount = pTargetList;

        if (time > pWeapon->miscF) {
            pWeapon->misc2++;

            if (pWeapon->misc2 >= *pTargetListCount) {
                pWeapon->misc2 = 0;
                pWeapon->misc = 0;
            } else {
                pTargetList = &pTargetListStart[pWeapon->misc2];
                pTarget = CycleGetCycle(*pTargetList);

                while (pTarget->status.alive) {
                    pWeapon->misc2++;

                    if (pWeapon->misc2 >= *pTargetListCount) {
                        pWeapon->misc2 = 0;
                        pWeapon->misc = 0;
                        break;
                    }
                }

                pWeapon->miscF = time + pRes->targetSwitchDelay;
            }

            pTargetList = &pTargetListStart[pWeapon->misc2];
            pTarget = CycleGetCycle(*pTargetList);
            pWeapon->target = pTarget->cycleNo;
        } else {
            pTargetList = &pTargetListStart[pWeapon->misc2];
            pTarget = CycleGetCycle(*pTargetList);
            pWeapon->target = pTarget->cycleNo;
        }
    }

    if (pWeapon->fireRequest && pTarget) {
        pWeapon->misc = 2;
        pWeapon->fireRequest = 0;
    }

    if (pWeapon->misc == 2) {
        sVec3 offset = { 0.0f, 30.0f, 0.0f };
        sVec3 norm = { 0.0f, 0.0f, 1.0f };

        pTarget = CycleGetCycle(pWeapon->target);

        UASSERT(3519, pTarget);

        if (!pWeapon->pVeffect[0]) {
            pWeapon->pVeffect[0] =
                    VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, pWeapon, &pWeapon->pVeffectRes[0]->offset,
                    &norm, 1, &pWeapon->pVeffect, 0);

            pTarget->status.shieldEnergy = 0;
            CycleDamageReceive(pTarget, pRes->damage, 0);

            pWeapon->timeWhenEnds = time + 1000.0f;
        } else {
            Vec3_Add(&pWeapon->pos, &pTarget->pos, &offset);

            Vec3_Copy(&pWeapon->pVeffect[0]->posTarget, &pTarget->pos);
        }

        if (time > pWeapon->timeWhenEnds) {
            WeaponRemove(&pWeapon, time);
        }
    }
}

/*
================
WeaponTerminateDeathstrike
================
*/
void WeaponTerminateDeathstrike(sWeapon *pWeapon, f32 time)
{
    MemDEBUGBlockFree((memHandle *) &pWeapon->pWeaponSubEnd, __FILE__, 3554);
    pWeapon->pWeaponSubEnd = NULL;

    if (pWeapon->pVeffect[0]) {
        VeffectRemove(pWeapon->pVeffect[0]);
    }

    UASSERT(3563, pWeapon->pHeld);
    pWeapon->pHeld->fired = 1;
}

/*
================
WeaponDeathstrikeTargets
================
*/
s32 WeaponDeathstrikeTargets(sWeapon *pWeapon, f32 time)
{
    sWeaponResDeathstrike *pRes = (sWeaponResDeathstrike *) pWeapon->pRes;
    u32 ct;
    sVec3 delta;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    sVec3 norm2;
    f32 dist;
    f32 dp;
    sCycle *pTarget;
    sCycle *pOwner;
    s32 *pTargetList;
    s32 *pTargetListCount;

    pOwner = CycleGetCycle(pWeapon->owner);
    pTargetList = (s32 *) pWeapon->pWeaponSubEnd;
    pTargetListCount = pTargetList;

    UASSERT(3586, pTargetList);

    *pTargetListCount = 0;

    pTargetList++;

    Vec3_MulMat(&norm, &norm, &pOwner->mat);

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        pTarget = CycleGetCycle(ct);

        if (ct == pWeapon->owner) {
            continue;
        }

        if (pTarget->status.alive) {
            continue;
        }

        Vec3_Sub(&delta, &pTarget->pos, &pOwner->pos);

        Vec3_NormCopy(&norm2, &delta);
        dp = Vec3_Dot(&pWeapon->norm, &norm2);
        if (dp > 0.0f) {
            continue;
        }

        dist = Vec3_Len(&delta);
        if (dist < pRes->minRange || dist > pRes->maxRange) {
            continue;
        }

        *pTargetListCount += 1;
        *pTargetList = ct;
        pTargetList++;
    }

    return *pTargetListCount;
}

/*
================
WeaponSetupRobohunter
================
*/
void WeaponSetupRobohunter(sWeapon *pWeapon, f32 time)
{
    sWeaponResRobohunter *pRes = (sWeaponResRobohunter *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    norm.z = 0.0f;

    pWeapon->misc = 0;

    pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &norm, time);

    pWeapon->subTimeLastSpawned = time;

    pWeapon->misc++;

    UASSERT(3676, pWeapon->pWeaponSubStart);

    pWeapon->timeWhenEnds = time + 6000.0f;
}

/*
================
WeaponControlRobohunter
================
*/
void WeaponControlRobohunter(sWeapon *pWeapon, f32 time)
{
    sWeaponResRobohunter *pRes = (sWeaponResRobohunter *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sVec3 posOffset;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    if (time > pWeapon->timeWhenEnds) {
        s32 ct;
        sWeaponSub *pSub;

        pSub = pWeapon->pWeaponSubStart;

        for (ct = 0; ct < pWeapon->misc; ct++) {
            UASSERT(3703, pSub);
            pSub->misc = pWeapon->owner;
            pSub->pTargetPos = (sVec3 *) pRes;
            pSub = pSub->pNext;
        }

        WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
        WeaponRemove(&pWeapon, time);
    } else {
        if (pWeapon->misc < pOwner->items.level && pWeapon->subTimeLastSpawned + 500.0f < time) {
            WeaponSubAdd(pWeapon->pWeaponSubStart, pRes->coreData.pSubRes, pWeapon, &norm, time);
            pWeapon->subTimeLastSpawned = time;
            pWeapon->misc++;
        }

        WeaponSubControl(pWeapon->pWeaponSubStart, time);

        Vec3_MulMat(&posOffset, pRes->gunOffset, &pOwner->mat);
        Vec3_Add(&pWeapon->pos, &pOwner->pos, &posOffset);
        Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    }
}

/*
================
WeaponTerminateRobohunter
================
*/
void WeaponTerminateRobohunter(sWeapon *pWeapon, f32 time)
{
}

/*
================
WeaponSetupLeech
================
*/
void WeaponSetupLeech(sWeapon *pWeapon, f32 time)
{
    sWeaponResLeech *pRes = (sWeaponResLeech *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    sVec3 tempPos;

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    Vec3_MulMat(&tempPos, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempPos);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    pWeapon->pVeffect[0] =
            VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, pWeapon, &pWeapon->pVeffectRes[0]->offset,
            &pWeapon->norm, 1, &pWeapon->pVeffect, 0);

    pWeapon->misc = 0;
    pWeapon->miscF = 0.0f;
    pWeapon->target = -1;
    pWeapon->misc2 = 0;

    Vec3_MulMat(&pWeapon->velLocal, &norm, &pWeapon->mat);
    Vec3_Scale(&pWeapon->velLocal, pWeapon->miscF);
    Vec3_Add(&pWeapon->velLocal, &pWeapon->velLocal, &pWeapon->pos);
    Vec3_Copy(&pWeapon->pVeffect[0]->posTarget, &pWeapon->velLocal);
}

/*
================
WeaponControlLeech
================
*/
void WeaponControlLeech(sWeapon *pWeapon, f32 time)
{
    sWeaponResLeech *pRes = (sWeaponResLeech *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    sCycle *pTarget;
    sCycle *pTarget2;
    sVec3 tempPos;
    sVec3 deltaTarget;
    f32 extendLength;
    f32 distToTarget;
    u32 ct;
    sMat33 invMat;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    s32 breakOff = 0;
    f32 timeScale;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);

    if (pWeapon->misc2) {
        sMat33 rotMat;

        Mat33_SetRotXYZ(&rotMat, 0, pWeapon->misc2, 0);
        Mat33_Mul(&pWeapon->mat, &pWeapon->mat, &rotMat);
    }

    Mat33_CopyInverse(&invMat, &pOwner->mat);

    if (pWeapon->target != -1) {
        sVec3 delta;
        sVec3 targetPos = { 0.0f, 1.0f, 0.0f };

        pTarget = CycleGetCycle(pWeapon->target);
        UASSERT(3854, pTarget);

        if (pTarget->status.alive) {
            breakOff = 1;
        }

        Mat33_Copy(&pWeapon->mat, &pOwner->mat);
        Vec3_MulMat(&tempPos, &pRes->gunOffset, &pWeapon->mat);
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempPos);

        Vec3_MulMat(&targetPos, &targetPos, &pTarget->mat);
        Vec3_Add(&targetPos, &targetPos, &pTarget->pos);

        Vec3_Sub(&delta, &pWeapon->pos, &targetPos);
        distToTarget = Vec3_Len(&delta);
        Vec3_Normalise(&delta);
        WeaponBuildMat(&pWeapon->mat, &delta);

        Vec3_Copy(&pWeapon->pVeffect[0]->posTarget, &targetPos);

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            pTarget2 = CycleGetCycle(ct);
            UASSERT(3883, pTarget2);

            if (ct == pTarget->cycleNo) {
                continue;
            }

            if ((pTarget2->weaponInfo.leeched >> pWeapon->owner) & 1) {
                if (pTarget2->status.alive) {
                    pTarget2->weaponInfo.leeched &= ~(1 << pWeapon->owner);
                    VeffectRemove(pTarget2->weaponInfo.pLeechVeffect);
                } else {
                    Vec3_Set(&targetPos, 0.0f, 1.0f, 0.0f);

                    Vec3_MulMat(&targetPos, &targetPos, &pTarget2->mat);
                    Vec3_Add(&targetPos, &targetPos, &pTarget2->pos);

                    Vec3_Copy(&pTarget2->weaponInfo.pLeechVeffect->posTarget, &targetPos);

                    Vec3_Copy(&pTarget2->weaponInfo.pLeechVeffect->pos, &pWeapon->pVeffect[0]->posTarget);
                }
            }
        }
    } else {
        Vec3_MulMat(&tempPos, &pRes->gunOffset, &pOwner->mat);
        Vec3_Add(&pWeapon->pos, &pWeapon->pos, &tempPos);

        Vec3_MulMat(&pWeapon->velLocal, &norm, &pWeapon->mat);
        Vec3_Scale(&pWeapon->velLocal, pWeapon->miscF);
        Vec3_Add(&pWeapon->velLocal, &pWeapon->velLocal, &pWeapon->pos);

        Vec3_Copy(&pWeapon->pVeffect[0]->posTarget, &pWeapon->velLocal);
    }

    Vec3_MulMat(&pWeapon->norm, &gNorm, &pWeapon->mat);

    if (pWeapon->target == -1 && pWeapon->misc != 2) {
        f32 closest = -1.0f;
        s32 bestCandidate = -1;

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            pTarget = CycleGetCycle(ct);
            UASSERT(3944, pTarget);

            if (ct == pWeapon->owner) {
                continue;
            }

            if (pTarget->status.alive) {
                continue;
            }

            if (pTarget->weaponInfo.leeched) {
                continue;
            }

            Vec3_Sub(&deltaTarget, &pTarget->pos, &pOwner->pos);
            Vec3_MulMat(&deltaTarget, &deltaTarget, &invMat);

            if (deltaTarget.z > pWeapon->miscF) {
                continue;
            }

            if (deltaTarget.x > 0.5f || deltaTarget.x < -0.5f) {
                continue;
            }

            if (deltaTarget.y > 0.5f || deltaTarget.y < -0.5f) {
                continue;
            }

            if (deltaTarget.z < closest || closest == -1.0f) {
                closest = deltaTarget.z;
                bestCandidate = ct;
            }
        }

        pWeapon->target = bestCandidate;
        pTarget = CycleGetCycle(bestCandidate);

        if (pWeapon->target != -1) {
            pWeapon->misc = 1;
            pWeapon->pVeffect[0]->colourOverride = 0xFF00FFB0;

            pTarget->weaponInfo.leeched |= 1 << pWeapon->owner;

            for (ct = 0; ct < gCycleVar.numCycles; ct++) {
                pTarget2 = CycleGetCycle(ct);
                UASSERT(4007, pTarget2);

                if (ct == pWeapon->owner) {
                    continue;
                }
                if (pTarget2->status.alive) {
                    continue;
                }
                if (pTarget2 == pTarget) {
                    continue;
                }
                if (pTarget2->weaponInfo.leeched) {
                    continue;
                }

                Vec3_Sub(&norm, &pTarget->pos, &pTarget2->pos);
                distToTarget = Vec3_Len(&norm);
                if (distToTarget < pRes->radius) {
                    tempPos.x = 0.0f;
                    tempPos.y = 1.0f;
                    tempPos.z = 0.0f;

                    pTarget2->weaponInfo.leeched |= 1 << pWeapon->owner;
                    pTarget2->weaponInfo.pLeechVeffect =
                            VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, NULL,
                            &pWeapon->pVeffectRes[0]->offset, &pWeapon->norm, 4, &pTarget2->weaponInfo.pLeechVeffect,
                            0);
                    pTarget2->weaponInfo.pLeechVeffect->colourOverride = 0xFF00FFB0;

                    Vec3_MulMat(&tempPos, &tempPos, &pTarget2->mat);
                    Vec3_Add(&tempPos, &tempPos, &pTarget2->pos);
                    Vec3_Copy(&pTarget2->weaponInfo.pLeechVeffect->posTarget, &tempPos);

                    Vec3_Copy(&pTarget2->weaponInfo.pLeechVeffect->pos, &pWeapon->pVeffect[0]->posTarget);
                }
            }
        }
    }

    if (pWeapon->target != -1) {
        sCycle *pTarget = CycleGetCycle(pWeapon->target);
        f32 angle;
        s16 realAngle;

        UASSERT(4060, pTarget);

        Vec3_Sub(&deltaTarget, &pTarget->pos, &pWeapon->pos);
        Vec3_MulMat(&deltaTarget, &deltaTarget, &invMat);
        distToTarget = Vec3_Len(&deltaTarget);

        if (distToTarget > pRes->length) {
            breakOff = 1;
        }

        if (breakOff == 0) {
            angle = deltaTarget.x / deltaTarget.z;
            realAngle = Math_ArcTan(angle);
            if ((realAngle < 0 ? -realAngle : realAngle) > pRes->breakOffAngleLR) {
                breakOff = 1;
            }
        }

        if (breakOff == 0) {
            angle = deltaTarget.y / deltaTarget.z;
            realAngle = Math_ArcTan(angle);
            if ((realAngle < 0 ? -realAngle : realAngle) > pRes->breakOffAngleUD) {
                breakOff = 1;
            }
        }

        if (breakOff) {
            pWeapon->miscF2 = distToTarget;
            pWeapon->pVeffect[0]->colourOverride = 0;
            WeaponLeechTidyup(pWeapon, time);

            timeScale = pRes->extendTime * (distToTarget / pRes->length);
            if (pRes->extendTime < timeScale) {
                timeScale = pRes->extendTime;
            }
            pWeapon->timeWhenEnds = time + timeScale;
        }
    }

    switch (pWeapon->misc) {
    case 0:
        if (pWeapon->timeWhenStarted + pRes->extendTime < time) {
            pWeapon->misc = 1;
            extendLength = 1.0f;
        } else {
            extendLength = (time - pWeapon->timeWhenStarted) / pRes->extendTime;
        }

        pWeapon->miscF = extendLength * pRes->length;
        break;
    case 1:
        if (pWeapon->timeWhenEnds - pRes->extendTime < time) {
            if (pWeapon->target != -1) {
                timeScale = pRes->extendTime * (distToTarget / pRes->length);
                if (pRes->extendTime < timeScale) {
                    timeScale = pRes->extendTime;
                }
                pWeapon->timeWhenEnds -= pRes->extendTime - timeScale;
            }
            pWeapon->pVeffect[0]->colourOverride = 0;
            WeaponLeechTidyup(pWeapon, time);
        }

        if (pWeapon->target != -1) {
            if (distToTarget < pRes->length) {
                extendLength = distToTarget / pRes->length;
            } else {
                extendLength = pRes->length;
            }
        }
        break;
    case 2:
        extendLength = (pWeapon->timeWhenEnds - time) / pRes->extendTime;
        pWeapon->miscF = extendLength * pRes->length;
        break;
    }

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponTerminateLeech
================
*/
void WeaponTerminateLeech(sWeapon *pWeapon, f32 time)
{
    if (pWeapon->pVeffect[0]) {
        VeffectRemove(pWeapon->pVeffect[0]);
    }
}

/*
================
WeaponLeechTidyup
================
*/
void WeaponLeechTidyup(sWeapon *pWeapon, f32 time)
{
    u32 ct;
    sCycle *pTarget;

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        pTarget = CycleGetCycle(ct);

        if (ct == pWeapon->owner) {
            continue;
        }
        if (ct == pWeapon->target) {
            pTarget->weaponInfo.leeched &= ~(1 << pWeapon->owner);
        } else {
            if ((pTarget->weaponInfo.leeched >> pWeapon->owner) & 1) {
                pTarget->weaponInfo.leeched &= ~(1 << pWeapon->owner);

                UASSERT(4216, pTarget->weaponInfo.pLeechVeffect);
                VeffectRemove(pTarget->weaponInfo.pLeechVeffect);
            }
        }
    }
    if (pWeapon->target != -1) {
        sVec3 delta;
        sMat33 invMat;
        sCycle *pOwner;

        pOwner = CycleGetCycle(pWeapon->owner);
        pTarget = CycleGetCycle(pWeapon->target);

        Mat33_CopyInverse(&invMat, &pOwner->mat);

        Vec3_Sub(&delta, &pTarget->pos, &pOwner->pos);
        Vec3_MulMat(&delta, &delta, &invMat);

        pWeapon->misc2 = Math_ArcTan(delta.x / delta.z);
    } else {
        pWeapon->misc2 = 0;
    }

    pWeapon->target = -1;
    pWeapon->misc = 2;
}

/*
================
WeaponSetupRapier
================
*/
void WeaponSetupRapier(sWeapon *pWeapon, f32 time)
{
    sWeaponResRapier *pRes = (sWeaponResRapier *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &gNorm, &pWeapon->mat);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    for (ct = 0; ct < 2; ct++) {
        sWeaponSub *pSub;

        if (!pWeapon->pWeaponSubStart) {
            pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[ct], time);
        } else {
            pSub = WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[ct], time);
        }
        pWeapon->misc++;
        pWeapon->pHeld->totalFired++;
    }
}

/*
================
WeaponControlRapier
================
*/
void WeaponControlRapier(sWeapon *pWeapon, f32 time)
{
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &gNorm, &pWeapon->mat);

    WeaponSubControl(pWeapon->pWeaponSubStart, time);

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponTerminateRapier
================
*/
void WeaponTerminateRapier(sWeapon *pWeapon, f32 time)
{
    s32 ct;
    sWeaponSub *pSub;
    sWeaponSub *pTempSub;

    pSub = pWeapon->pWeaponSubStart;
    for (ct = 0; ct < 2; ct++) {
        UASSERT(4326, pSub);

        pTempSub = pSub->pNext;
        WeaponSubRemove(pSub);
        pSub = pTempSub;
    }
}

/*
================
WeaponSetupSmokeburst
================
*/
void WeaponSetupSmokeburst(sWeapon *pWeapon, f32 time)
{
    sWeaponResSmokeburst *pRes = (sWeaponResSmokeburst *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    Vec3_MulMat(&norm, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &norm);
    Vec3_Copy(&pWeapon->posOld, &pWeapon->pos);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }

    pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset, time);

    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);

    pWeapon->subTimeLastSpawned = time;
}

/*
================
WeaponControlSmokeburst
================
*/
void WeaponControlSmokeburst(sWeapon *pWeapon, f32 time)
{
    sWeaponResBomb *pRes = (sWeaponResBomb *) pWeapon->pRes;

    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(&pWeapon, time);
    }
}

/*
================
WeaponTerminateSmokeburst
================
*/
void WeaponTerminateSmokeburst(sWeapon *pWeapon, f32 time)
{
}

/*
================
WeaponSetupMines
================
*/
void WeaponSetupMines(sWeapon *pWeapon, f32 time)
{
    sWeaponResMines *pRes = (sWeaponResMines *) pWeapon->pRes;
    sCycle *pOwner = CycleGetCycle(pWeapon->owner);
    s32 ct;
    sVec3 norm = { 0.0f, 0.0f, 1.0f };

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = time + pRes->coreData.lifetime;
    pWeapon->pWeaponSubStart = NULL;
    pWeapon->pWeaponSubEnd = NULL;

    Vec3_Copy(&pWeapon->pos, &pOwner->pos);
    Mat33_Copy(&pWeapon->mat, &pOwner->mat);
    Vec3_MulMat(&pWeapon->norm, &norm, &pWeapon->mat);

    Vec3_MulMat(&norm, &pRes->gunOffset, &pWeapon->mat);
    Vec3_Add(&pWeapon->pos, &pWeapon->pos, &norm);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }
    pWeapon->misc = 0;

    pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset, time);

    pWeapon->subTimeLastSpawned = time;

    pWeapon->misc = 1;

    pWeapon->misc2 = pWeapon->pHeld->misc;
}

/*
================
WeaponControlMines
================
*/
void WeaponControlMines(sWeapon *pWeapon, f32 time)
{
    sWeaponResMines *pRes = (sWeaponResMines *) pWeapon->pRes;

    WeaponSubControl(pWeapon->pWeaponSubStart, time);

    if (pWeapon->subTimeLastSpawned + pRes->timeBetweenMines < time) {
        if (pWeapon->misc == pWeapon->misc2) {
            WeaponRemove(&pWeapon, time);
        } else {
            WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset, time);
            pWeapon->subTimeLastSpawned = time;
            pWeapon->misc++;
        }
    }
}

/*
================
WeaponTerminateMines
================
*/
void WeaponTerminateMines(sWeapon *pWeapon, f32 time)
{
    s32 ct;

    for (ct = 0; ct < 12; ct++) {
        if (pWeapon->pVeffect[ct]) {
            VeffectRemove(pWeapon->pVeffect[ct]);
        }
    }

    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponSetupLev_Gunturret
================
*/
void WeaponSetupLev_Gunturret(sWeapon *pWeapon, f32 time)
{
    sWeaponResLev_Gunturret *pRes = (sWeaponResLev_Gunturret *) pWeapon->pRes;
    sWeaponLev_Instance *pInstanceRes = &gWeaponVar.pInstances->pWeaponLev_Instances[pWeapon->owner];
    sVec3 tempVec = { 0.0f, 1.0f, 0.0f };
    sVec3 delta = { 0.0f, 0.0f, -1.0f };
    s32 ct;

    pWeapon->timeWhenStarted = time;
    pWeapon->timeWhenEnds = 0.0f;
    pWeapon->subTimeLastSpawned = 0.0f;

    WeaponSpawnVeffect(pWeapon, time);

    pWeapon->miscF = pRes->coreData.rate;
    pWeapon->misc = 0;
    pWeapon->target = -1;
    pWeapon->miscF2 = pInstanceRes->angle;

    if (pInstanceRes->angle < 0) {
        pWeapon->misc2 = 0;
    } else {
        pWeapon->misc2 = 1;
    }

    pWeapon->doubleHit = 0;

    pWeapon->pXMD = pRes->pXMD;

    Vec3_Copy(&pWeapon->pos, &pInstanceRes->pos);

    Mat33_Copy(&pWeapon->mat, &pInstanceRes->mat);

    Vec3_MulMat(&pWeapon->norm, &delta, &pWeapon->mat);

    for (ct = 0; ct < 12; ct++) {
        pWeapon->pVeffect[ct] = NULL;
    }
}

/*
================
WeaponControlLev_Gunturret
================
*/
void WeaponControlLev_Gunturret(sWeapon *pWeapon, f32 time)
{
    sWeaponResLev_Gunturret *pRes = (sWeaponResLev_Gunturret *) pWeapon->pRes;
    sWeaponLev_Instance *pInstanceRes = &gWeaponVar.pInstances->pWeaponLev_Instances[pWeapon->owner];
    sVec3 delta = { 0.0f, 0.0f, -1.0f };
    sMat33 rotMat;
    s16 aimUD;
    s16 aimLR;

    aimUD = 0;
    aimLR = 0;

    Mat33_Copy(&pWeapon->mat, &pInstanceRes->mat);

    Vec3_MulMat(&pWeapon->norm, &delta, &pWeapon->mat);

    pWeapon->target = WeaponLev_GunturretAim(pWeapon, pRes, &aimUD, &aimLR);

    if (pWeapon->misc == 0 && pWeapon->doubleHit) {
        if (pWeapon->misc2 == 0) {
            if (pWeapon->doubleHit) {
                pWeapon->doubleHit += 200;

                if (pWeapon->doubleHit >= 0) {
                    pWeapon->doubleHit = 0;
                }
            }
        }

        if (pWeapon->misc2 == 1) {
            if (pWeapon->doubleHit) {
                pWeapon->doubleHit -= 200;

                if (pWeapon->doubleHit <= 0) {
                    pWeapon->doubleHit = 0;
                }
            }
        }

        Mat33_SetRotXYZ(&rotMat, 0, pWeapon->doubleHit, 0);
        Mat33_Mul(&pWeapon->mat, &rotMat, &pWeapon->mat);
        Vec3_MulMat(&pWeapon->norm, &delta, &pWeapon->mat);
    }

    if (pWeapon->misc == 1) {
        Mat33_SetRotXYZ(&rotMat, -aimUD, aimLR, 0);
        Mat33_Mul(&pWeapon->mat, &rotMat, &pWeapon->mat);

        Vec3_MulMat(&pWeapon->norm, &delta, &pWeapon->mat);

        if (pWeapon->miscF + pWeapon->subTimeLastSpawned < time) {
            pWeapon->fireRequest = 1;
        } else {
            pWeapon->fireRequest = 0;
        }

        if (pWeapon->fireRequest == 1) {
            sWeaponSub *pSub;

            if (!pWeapon->pWeaponSubStart) {
                pWeapon->pWeaponSubStart = WeaponSubAdd(NULL, pRes->coreData.pSubRes, pWeapon, pRes->gunOffset, time);
                UASSERT(4748, pWeapon->pWeaponSubStart);
                pWeapon->pWeaponSubStart->misc = 0;

                pSub = WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[1], time);
                pSub->misc = 0;
            } else {
                pSub = WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon, pRes->gunOffset, time);
                UASSERT(4758, pSub);
                pSub->misc = 0;

                pSub = WeaponSubAdd(pWeapon->pWeaponSubEnd, pRes->coreData.pSubRes, pWeapon, &pRes->gunOffset[1], time);
                pSub->misc = 0;

                XG4DemoSoundPlayTurretFire(&pSub->pos);
            }

            if (!pWeapon->pVeffect[0]) {
                pWeapon->pVeffect[0] =
                        VeffectAdd((u32) pWeapon->pVeffectRes[0]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[0]->offset, &pWeapon->norm, 1, &pWeapon->pVeffect, 0);
                pWeapon->pVeffect[1] =
                        VeffectAdd((u32) pWeapon->pVeffectRes[1]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[1]->offset, &pWeapon->norm, 1, &pWeapon->pVeffect[1], 0);
            }

            pWeapon->subTimeLastSpawned = time;
        }
    }

    WeaponSubControl(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponTerminateLev_Gunturret
================
*/
void WeaponTerminateLev_Gunturret(sWeapon *pWeapon, f32 time)
{
    s32 ct;

    for (ct = 0; ct < 12; ct++) {
        if (pWeapon->pVeffect[ct]) {
            VeffectRemove(pWeapon->pVeffect[ct]);
        }
    }

    WeaponSubControlHandover(pWeapon->pWeaponSubStart, time);
}

/*
================
WeaponLev_GunturretAim
================
*/
s32 WeaponLev_GunturretAim(sWeapon *pWeapon, sWeaponResLev_Gunturret *pRes, s16 *pAimUD, s16 *pAimLR)
{
    u32 ct;
    sVec3 bikeDelta;
    sMat33 invMat;
    f32 dist;
    s32 bestTarget = -1;

    Mat33_CopyInverse(&invMat, &pWeapon->mat);

    if (pWeapon->target != -1) {
        sVec3 midPos;
        sVec3 offset;
        sCycle *pTarget;

        pTarget = CycleGetCycle(pWeapon->target);

        UASSERT(4828, pTarget);

        if (pTarget->status.alive) {
            pWeapon->target = -1;
            pWeapon->misc = 0;

            return -1;
        }

        Vec3_Copy(&midPos, &pWeapon->pos);
        Vec3_Copy(&offset, pRes->gunOffset);
        offset.x = 0.0f;
        offset.z = 0.0f;
        Vec3_MulMat(&offset, &offset, &invMat);
        Vec3_Add(&midPos, &midPos, &offset);

        Vec3_Sub(&bikeDelta, &gCycleVar.cycle[pWeapon->target].pos, &midPos);
        dist = Vec3_Len(&bikeDelta);

        if (dist > pRes->aimDist) {
            pWeapon->target = -1;
            pWeapon->misc = 0;

            return -1;
        }

        Vec3_MulMat(&bikeDelta, &bikeDelta, &invMat);
        *pAimLR = Math_ArcTan(bikeDelta.x / bikeDelta.z);

        if (bikeDelta.z < 0.0f) {
            if (pWeapon->miscF2 < 0.0f) {
                s16 tempLR = -0x8000 - *pAimLR;

                *pAimLR = -tempLR;
            } else {
                s16 tempLR = *pAimLR - 0x8000;

                *pAimLR = tempLR;
            }
        }

        if (pWeapon->miscF2 > 0.0f) {
            if (*pAimLR > pWeapon->miscF2) {
                pWeapon->target = -1;
                pWeapon->misc = 0;

                return -1;
            }
        } else {
            if (*pAimLR < pWeapon->miscF2) {
                pWeapon->target = -1;
                pWeapon->misc = 0;

                return -1;
            }
        }

        dist = Math_Sqrt(bikeDelta.x * bikeDelta.x + bikeDelta.z * bikeDelta.z);
        *pAimUD = Math_ArcTan(bikeDelta.y / dist);

        pWeapon->doubleHit = *pAimLR;

        return pWeapon->target;
    }

    for (ct = 0; ct < gPlayerVar.numPlayers; ct++) {
        sCycle *pTarget = CycleGetCycle(ct);

        UASSERT(4939, pTarget);

        if (pTarget->status.alive) {
            continue;
        }

        Vec3_Sub(&bikeDelta, &pTarget->pos, &pWeapon->pos);
        dist = Vec3_Len(&bikeDelta);

        if (dist < pRes->aimDist) {
            s16 angle;

            Vec3_MulMat(&bikeDelta, &bikeDelta, &invMat);
            angle = Math_ArcTan(bikeDelta.x / bikeDelta.z);

            if (bikeDelta.z < 0.0f && angle < 0x8000 - pRes->aimAngle) {
                continue;
            }

            if ((angle < 0 ? -angle : angle) < pRes->aimAngle) {
                pWeapon->target = ct;
                pWeapon->misc = 1;

                dist = Math_Sqrt(bikeDelta.x * bikeDelta.x + bikeDelta.z * bikeDelta.z);
                *pAimUD = Math_ArcTan(bikeDelta.y / dist);
                *pAimLR = angle;

                return ct;
            }
        }
    }

    return -1;
}

/*
================
WeaponLev_InstanceInit
================
*/
void WeaponLev_InstanceInit(sWeaponLev_InstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sWeaponLev_Instance *pInstance = pInstanceDesc->pWeaponLev_Instances;

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            pInstance->pWeapon = WeaponAdd(pInstance->weaponType, 0.0f, NULL, ct);

            pInstance++;
        }
    }
}

/*
================
WeaponLev_InstanceTerm
================
*/
void WeaponLev_InstanceTerm(sWeaponLev_InstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sWeaponLev_Instance *pInstance = pInstanceDesc->pWeaponLev_Instances;

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            if (pInstance->pWeapon) {
                WeaponRemove(&pInstance->pWeapon, 0.0f);
            }
            pInstance++;
        }
    }
}

/*
================
WeaponLev_Init
================
*/
void WeaponLev_Init(sWeaponLev_InstanceHeader *pInstances)
{
    sWeaponClass *pWeaponVars = &gWeaponVar;

    pWeaponVars->pInstances = pInstances;

    WeaponLev_InstanceInit(pInstances);
}

/*
================
WeaponLev_Term
================
*/
void WeaponLev_Term(sWeaponLev_InstanceHeader *pInstances)
{
    WeaponLev_InstanceTerm(pInstances);
}

/*
================
WeaponSpawnVeffect
================
*/
void WeaponSpawnVeffect(sWeapon *pWeapon, f32 time)
{
    sWeaponResGeneric *pRes = pWeapon->pRes;
    s32 ct;
    s32 whichSlot;

    whichSlot = 0;

    if (pRes->coreData.pVeffectRes) {
        for (ct = 0; ct < pRes->coreData.pVeffectRes->num; ct++) {
            if (pWeapon->pVeffectRes[ct]->whenSpawned == 0) {
                UASSERT(5088, !pWeapon->pVeffect[whichSlot]);

                pWeapon->pVeffect[whichSlot] =
                        VeffectAdd((u32) pWeapon->pVeffectRes[ct]->pVeffectRes, pWeapon,
                        &pWeapon->pVeffectRes[ct]->offset, &pWeapon->norm, 1, &pWeapon->pVeffect[whichSlot], 0);
                whichSlot++;
            }
        }
    }
}

/*
================
WeaponAim
================
*/
s32 WeaponAim(sWeapon *pWeapon, f32 time)
{
    sVec3 norm1;
    sVec3 norm2 = { 0.0f, 0.0f, 1.0f };
    s32 bestDist;
    f32 bestAngle;
    s32 target;
    sCycle *pMe;

    bestDist = -1;
    bestAngle = -1.0f;
    target = -1;

    pMe = CycleGetCycle(pWeapon->owner);

    UASSERT(5118, pWeapon->pLockonParam);

    Vec3_MulMat(&norm1, &norm2, &pWeapon->mat);

    UASSERT(5122, pMe);

    return 0;
}

/*
================
WeaponLifetimeTest
================
*/
s32 WeaponLifetimeTest(sWeapon *pWeapon, f32 time)
{
    if (time > pWeapon->timeWhenEnds) {
        WeaponRemove(pWeapon->pHeld, time);
        return 1;
    }
    return 0;
}

/*
================
WeaponBuildMat
================
*/
void WeaponBuildMat(sMat33 *pMat, sVec3 *pNorm)
{
    sVec3 world;
    sVec3 basisX;
    sVec3 basisY;

    UASSERT(5259, DEBUGValidateVec3(pNorm));
    UASSERT(5260, DEBUGValidateMat33(pMat));
    Vec3_Normalise(pNorm);
    Vec3_Set(&world, 1.0f, 0.0f, 0.0f);

    if (!(fabs((double) Vec3_Dot(&world, pNorm)) <= 0.999f)) {
        Vec3_Set(&world, 0.0f, 1.0f, 0.0f);
        Vec3_Cross(&basisX, pNorm, &world);
        Vec3_Cross(&basisY, pNorm, &basisX);
    } else {
        Vec3_Cross(&basisY, pNorm, &world);
        Vec3_Cross(&basisX, pNorm, &basisY);
    }

    Mat33_SetWithBasisVectors(pMat, &basisX, &basisY, pNorm);
}

/*
================
WeaponOcol
================
*/
s32 WeaponOcol(sWeapon *pWeapon, sVec3 *pColPoi, sVec3 *pColNorm, s32 *pColMtl)
{
    bool pCol = false;
    sVec3 colPoi;
    sVec3 colNorm;
    s32 colMtl;

    pCol = XG4ColRayCast(&pWeapon->posOld, &pWeapon->pos, &colPoi, &colNorm, &colMtl);

    if (pCol) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
WeaponReflectRayPoly
================
*/
void WeaponReflectRayPoly(sVec3 *pV, sVec3 *pN)
{
    f32 d1 = Vec3_Dot(pV, pN);
    f32 d2 = Vec3_Dot(pN, pN);
    f32 ratio = d1 / d2;
    sVec3 result = *pN;

    Vec3_Scale(&result, ratio);
    Vec3_Scale(&result, 2.0f);
    Vec3_SubEq(pV, &result);
}

/*
================
WeaponDebug
================
*/
void WeaponDebug(sWeaponHeld *pHeld, f32 time)
{
    s32 cx;
    s32 cy;

    if (pHeld) {
        if (pHeld->type == 17) {
            sVec3 thick = { 0.05f, 0.05f, 0.05f };

            if (pHeld->pWeapon) {
                WeaponDebugDrawLine(&pHeld->pWeapon->pos, &pHeld->pWeapon->velLocal, &thick, 0xFFFFFFFF);
            }
        }
    }

    ConSetFont(gFontVar.pResidentFonts->ppFontList[2]);
    FontSetWidthScale(0.52f);
    FontSetColour(0xFFD0D0FF);
    FontSetHorizSpacing(0);
    cx = 0;
    cy = 5;
    ConPrintf(cx, cy++, false, "NUM WEAPONS %d, AMMO LEFT %d", gWeaponVar.weaponCount,
            gCycleVar.cycle[0].status.weaponEnergy);
    {
        u32 ct;

        for (ct = 0; ct < gCycleVar.numCycles; ct++) {
            if (ct == 4) {
                break;
            }
            ConPrintf(ct * 22 + cx, cy, false, "%d shld=%d body=%d", ct, gCycleVar.cycle[ct].status.shieldEnergy,
                    gCycleVar.cycle[ct].status.bodyEnergy);
        }
    }
    cx = 2;
    cy++;
    {
        sCycle *pCycle;
        sItems *pItems;

        pCycle = CycleGetCycle(0);
        pItems = &pCycle->items;
        if (pItems->invincible != 0.0f || pItems->speedIncrease || pItems->fullShield) {
            cy++;
            if (pItems->invincible != 0.0f) {
                ConPrintf(cx, cy, false, "INVINCIBLE %.2f", time - pItems->invincibleTime);
            }
            if (pItems->speedIncrease) {
                ConPrintf(cx + 20, cy, false, "SPEEDUP %.2f", time - pItems->speedIncreaseTime);
            }
            if (pItems->fullShield) {
                ConPrintf(cx + 40, cy, false, "FULLSHIELD");
            }
        }
    }

    if (!pHeld) {
        return;
    }

    cy++;
    switch (pHeld->type) {
    case 0:
        ConPrintf(cx, cy, false, "CANNON1");
        break;
    case 1:
        ConPrintf(cx, cy, false, "CANNON2");
        break;
    case 2:
        ConPrintf(cx, cy, false, "CANNON3");
        break;
    case 3:
        ConPrintf(cx, cy, false, "ROCKET1");
        break;
    case 4:
        ConPrintf(cx, cy, false, "ROCKET2");
        break;
    case 5:
        ConPrintf(cx, cy, false, "ROCKET3");
        break;
    case 6:
        ConPrintf(cx, cy, false, "BOMB1");
        break;
    case 7:
        ConPrintf(cx, cy, false, "BOMB2");
        break;
    case 8:
        ConPrintf(cx, cy, false, "BOMB3");
        break;
    case 9:
        ConPrintf(cx, cy, false, "ELECTRICAL1");
        break;
    case 10:
        ConPrintf(cx, cy, false, "ELECTRICAL2");
        break;
    case 11:
        ConPrintf(cx, cy, false, "ELECTRICAL3");
        break;
    case 12:
        ConPrintf(cx, cy, false, "ENERGY1");
        break;
    case 13:
        ConPrintf(cx, cy, false, "ENERGY2");
        break;
    case 14:
        ConPrintf(cx, cy, false, "ENERGY3");
        break;
    case 15:
        ConPrintf(cx, cy, false, "DEATHSTRIKE");
        break;
    case 16:
        ConPrintf(cx, cy, false, "ROBOHUNTER");
        break;
    case 17:
        ConPrintf(cx, cy, false, "LEECH");
        break;
    case 18:
        ConPrintf(cx, cy, false, "RAPIER");
        break;
    case 19:
        ConPrintf(cx, cy, false, "SMOKEBURST");
        break;
    case 20:
        ConPrintf(cx, cy, false, "MINES");
        break;
    }

    if (pHeld->doubleHit != 0.0f) {
        ConPrintf(cx + 20, cy, false, "DOUBLEHIT");
    }
    if (pHeld->quad != 0.0f) {
        ConPrintf(cx + 40, cy, false, "QUAD");
    }

    cy++;

    if (gCycleVar.cycle[0].items.pSecondary) {
        if (gCycleVar.cycle[0].items.pSecondary->pWeapon) {
            if (gCycleVar.cycle[0].items.pSecondary->pWeapon->type == 15) {
                s32 *pTargetList = (s32 *) gCycleVar.cycle[0].items.pSecondary->pWeapon->pWeaponSubEnd;
                s32 *pTargetListCount = pTargetList;
                s32 *pTargetListTemp;
                s32 ct;

                cy++;

                if (pTargetList) {
                    pTargetListTemp = &pTargetList[gCycleVar.cycle[0].items.pSecondary->pWeapon->misc2] + 1;
                    ConPrintf(2, cy, false, "CUR DEATH %d   LIST ", *pTargetListTemp);

                    pTargetListTemp = &pTargetList[1];
                    for (ct = 0; ct < *pTargetListCount; ct++) {
                        ConPrintf(ct * 2 + 22, cy, false, "%d ", *pTargetListTemp);
                        pTargetListTemp++;
                    }
                }
            }
        }
    }

    if (pHeld->pWeapon) {
        if (pHeld->mode == 1) {
            sCycle *pOwner = CycleGetCycle(pHeld->pWeapon->owner);
            s32 ct;

            if (pOwner->weaponInfo.canFire) {
                for (ct = 0; ct < 6; ct++) {
                    switch (pOwner->weaponInfo.lockOnHim[ct].type) {
                    case 0:
                        ConPrintf(ct * 5, cy, false, "%d DEF  ", ct);
                        break;
                    case 1:
                        ConPrintf(ct * 5, cy, false, "%d OFF  ", ct);
                        break;
                    case 2:
                        ConPrintf(ct * 5, cy, false, "%d BIK  ", ct);
                        break;
                    }
                }
            }
        } else {
            if (pHeld->mode == 2) {
                if (pHeld->pWeapon->misc == 0) {
                    s32 timeDiff = (int) (pHeld->pWeapon->timeWhenEnds - time);

                    ConPrintf(cx, cy, false, "CHARGING UP %d", timeDiff);
                }
                if (pHeld->pWeapon->misc == 1) {
                    ConPrintf(cx, cy, false, "CHARGING UP - READY");
                }
            } else {
                ConPrintf(cx, cy, false, "ACTIVE - FIRED");
            }
        }
        cy++;
    }
}

/*
================
WeaponDebugDisplay
================
*/
void WeaponDebugDisplay(sWeapon *pWeapon)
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

    Vec3_MulMat(dir, dir, &pWeapon->mat);
    Vec3_MulMat(&dir[1], &dir[1], &pWeapon->mat);
    Vec3_MulMat(&dir[2], &dir[2], &pWeapon->mat);

    Vec3_Add(dir, dir, &pWeapon->pos);
    Vec3_Add(&dir[1], &dir[1], &pWeapon->pos);
    Vec3_Add(&dir[2], &dir[2], &pWeapon->pos);

    XBegin(X_LINES);
    XColor(64, 64, 255, 255);
    XVertex(pWeapon->pos.x, pWeapon->pos.y, pWeapon->pos.z);
    XVertex(dir[0].x, dir[0].y, dir[0].z);

    XColor(255, 64, 255, 255);
    XVertex(pWeapon->pos.x, pWeapon->pos.y, pWeapon->pos.z);
    XVertex(dir[1].x, dir[1].y, dir[1].z);

    XColor(64, 255, 64, 255);
    XVertex(pWeapon->pos.x, pWeapon->pos.y, pWeapon->pos.z);
    XVertex(dir[2].x, dir[2].y, dir[2].z);
    XEnd();
}

/*
================
WeaponDebugDrawLine
================
*/
void WeaponDebugDrawLine(sVec3 *pStart, sVec3 *pEnd, sVec3 *line_thickness, u32 color)
{
    sVec3 vlist[4];

    vlist[0].x = pStart->x - line_thickness->x;
    vlist[0].y = pStart->y - line_thickness->y;
    vlist[0].z = pStart->z - line_thickness->z;

    vlist[1].x = pStart->x + line_thickness->x;
    vlist[1].y = pStart->y + line_thickness->y;
    vlist[1].z = pStart->z + line_thickness->z;

    vlist[2].x = pEnd->x - line_thickness->x;
    vlist[2].y = pEnd->y - line_thickness->y;
    vlist[2].z = pEnd->z - line_thickness->z;

    vlist[3].x = pEnd->x + line_thickness->x;
    vlist[3].y = pEnd->y + line_thickness->y;
    vlist[3].z = pEnd->z + line_thickness->z;

    WeaponDebugDrawStrip(vlist, color, 0);
}

/*
================
WeaponDebugDrawStrip
================
*/
void WeaponDebugDrawStrip(sVec3 *vertsList, s32 color, u8 flag)
{
    s32 RGBA[4];

    RGBA[0] = color;
    RGBA[1] = color;
    RGBA[2] = color;
    RGBA[3] = color;

    XDisable(X_BLEND);
    XEnable(X_DEPTH_TEST);

    XBegin(X_TRIANGLE_STRIP);

    XEnable(X_CLIPPING);

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XVertexPointer((f32 *) vertsList, 12);
    XColorPointer((u8 *) RGBA, 4);

    XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

    XVertexPointer(NULL, 0);
    XColorPointer(NULL, 0);

    if (flag) {
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDisable(X_CLIPPING);

    XEnd();
}

/*
================
WeaponCycleColTemp
================
*/
sCycle *WeaponCycleColTemp(sVec3 *pPos, s32 owner)
{
    u32 ct;
    sVec3 delta;
    f32 dist;
    sCycle *pTestCycle;
    sVec3 centrePos = { 0.0f, 0.6f, 0.0f };

    for (ct = 0; ct < gCycleVar.numCycles; ct++) {
        if (owner == ct) {
            continue;
        }

        pTestCycle = CycleGetCycle(ct);

        if (pTestCycle->status.alive) {
            continue;
        }

        Vec3_MulMat(&centrePos, &centrePos, &pTestCycle->mat);
        Vec3_Add(&centrePos, &centrePos, &pTestCycle->pos);

        Vec3_Sub(&delta, &centrePos, pPos);
        dist = Vec3_Len(&delta);

        if (dist < 1.0f) {
            return pTestCycle;
        }

        Vec3_Set(&centrePos, 0.0f, 0.6f, 0.0f);
    }

    return NULL;
}

/*
================
WeaponInstanceColTemp
================
*/
sWeaponLev_Instance *WeaponInstanceColTemp(sVec3 *pPos)
{
    s32 ct;
    sVec3 delta;
    f32 dist;
    sWeaponLev_Instance *pInstance;

    if (gLevelVar.pLevelRes->pWeaponInstances) {
        pInstance = gLevelVar.pLevelRes->pWeaponInstances->pWeaponLev_Instances;
        for (ct = 0; ct < gLevelVar.pLevelRes->pWeaponInstances->numInstances; ct++) {
            if (pInstance->pWeapon) {
                Vec3_Sub(&delta, &pInstance->pWeapon->pos, pPos);
                dist = Vec3_Len(&delta);

                if (dist < 1.5f) {
                    return pInstance;
                }
            }
            pInstance++;
        }
    }

    return NULL;
}

sWeaponClass gWeaponVar;

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;
