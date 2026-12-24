// vcontrol.c -- objects of a level that a function controls, such as meteors

#include "common.h"
#include "maths/inc/vecmat.h"
#include "xg4camera.h"
#include "utility.h"

/*
================
VControlAdd
================
*/
sVControl *VControlAdd(sVControlRes *pRes, f32 time)
{
    sVControl *pVControl = NULL;

    MemDEBUGBlockAllocLo((memHandle *) &pVControl, 40, "X:/Dev/XG4/CODE/MAIN/src/vcontrol.c", 194);

    UASSERT(196, pVControl);

    VControlListInsert(pVControl);

    pVControl->pRes = pRes;
    pVControl->type = pRes->type;

    VControlAllocateFunctions(pVControl);

    pVControl->pSetupFn(pVControl, time);

    return pVControl;
}

/*
================
VControlRemove
================
*/
void VControlRemove(sVControl *pVControl, f32 time)
{
    if (!pVControl) {
        return;
    }

    pVControl->pTerminateFn(pVControl, time);

    VControlListRemove(pVControl);
}

/*
================
VControlListInsert
================
*/
void VControlListInsert(sVControl *pVControl)
{
    sVControlClass *pVControlVars = &gVControlVar;

    if (!pVControlVars->pVControlListStart) {
        pVControlVars->pVControlListStart = pVControl;
        pVControlVars->pVControlListEnd = pVControl;
        pVControl->pNext = NULL;
        pVControl->pPrev = NULL;
    } else {
        UASSERT(247, pVControlVars->pVControlListEnd);

        pVControlVars->pVControlListEnd->pNext = pVControl;

        pVControl->pPrev = pVControlVars->pVControlListEnd;

        pVControlVars->pVControlListEnd = pVControl;
        pVControl->pNext = NULL;
    }

    pVControlVars->count++;
}

/*
================
VControlListRemove
================
*/
void VControlListRemove(sVControl *pVControl)
{
    sVControlClass *pVControlVars = &gVControlVar;

    UASSERT(271, pVControlVars->pVControlListStart);

    if (!pVControlVars->pVControlListStart->pNext && !pVControlVars->pVControlListStart->pPrev) {
        UASSERT(275, !pVControlVars->pVControlListStart->pNext);
        UASSERT(276, !pVControlVars->pVControlListStart->pPrev);

        pVControlVars->pVControlListStart = NULL;
        pVControlVars->pVControlListEnd = NULL;
    } else {
        if (pVControl->pNext) {
            if (pVControl->pPrev) {
                pVControl->pPrev->pNext = pVControl->pNext;
                pVControl->pNext->pPrev = pVControl->pPrev;
            } else {
                pVControl->pNext->pPrev = NULL;
                pVControlVars->pVControlListStart = pVControl->pNext;
            }
        } else {
            UASSERT(302, pVControl->pPrev);

            pVControl->pPrev->pNext = NULL;
            pVControlVars->pVControlListEnd = pVControl->pPrev;
        }
    }

    pVControlVars->count--;

    UASSERT(311, pVControlVars->count >= 0);
}

/*
================
VControlAllocateFunctions
================
*/
void VControlAllocateFunctions(sVControl *pVControl)
{
    switch (pVControl->type) {
    case 0:
        pVControl->pSetupFn = VControlSetupMeteors;
        pVControl->pControlFn = VControlMeteors;
        pVControl->pTerminateFn = VControlTerminateMeteors;
        break;
    default:
        UASSERT(332, 0);
        break;
    }
}

/*
================
VControlInstancesInit
================
*/
void VControlInstancesInit(sVControlInstanceHeader *pInstanceDesc, f32 time)
{
    s32 ct;

    gVControlVar.time = 0.0f;
    gVControlVar.pVControlListStart = NULL;
    gVControlVar.pVControlListEnd = NULL;

    if (pInstanceDesc) {
        sVControlRes *pRes = pInstanceDesc->pVControlInstances;

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            pRes->runtimeHandle = (s32) VControlAdd(pRes, time);
            pRes++;
        }
    }
}

/*
================
VControlInstancesTerm
================
*/
void VControlInstancesTerm(sVControlInstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sVControlRes *pRes = pInstanceDesc->pVControlInstances;

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            VControlRemove((sVControl *) pRes->runtimeHandle, 0.0f);
            pRes++;
        }
    }
}

/*
================
VControlUpdate
================
*/
void VControlUpdate(f32 time)
{
    sVControlClass *pVControlVars = &gVControlVar;
    sVControl *pVControl;

    pVControl = gVControlVar.pVControlListStart;

    while (pVControl) {
        pVControl->pControlFn(pVControl, time);
        pVControl = pVControl->pNext;
    }
}

/*
================
VControlSetupMeteors
================
*/
void VControlSetupMeteors(sVControl *pVControl, f32 time)
{
    sVControlMeteorRes *pMeteorRes = pVControl->pRes->pMiscInfo;
    sVControlMeteor *pMeteor;
    sVControlMeteorResSub *pMeteorResSub;
    s32 ct;

    pVControl->pRuntime = NULL;

    MemDEBUGBlockAllocLo(&pVControl->pRuntime, pMeteorRes->numInstances * 56, __FILE__,
            434);
    UASSERT(435, pVControl->pRuntime);

    pMeteor = pVControl->pRuntime;
    pMeteorResSub = pMeteorRes->pInstance;

    for (ct = 0; ct < pMeteorRes->numInstances; ct++) {
        pMeteor->type = 0;

        Vec3_Copy(&pMeteor->pos, (sVec3 *) pMeteorResSub);
        Vec3_Sub(&pMeteor->norm, &pMeteorResSub->end, (sVec3 *) pMeteorResSub);
        {
            f32 length;

            length = Vec3_Len(&pMeteor->norm);
        }

        Vec3_Normalise(&pMeteor->norm);
        pMeteor->pVeffect[0] = NULL;
        pMeteor->pVeffect[1] = NULL;
        pMeteor->pVeffect[2] = NULL;
        pMeteor->status = -1;
        pMeteor->spawnDelay = time + RandomDEBUGGetNDRange(0, 10000, __FILE__, 460);
        pMeteor->spawnStatus = 0;

        pMeteorResSub++;
        pMeteor++;
    }
}

/*
================
VControlMeteors
================
*/
void VControlMeteors(sVControl *pVControl, f32 time)
{
    sVControlMeteorRes *pMeteorRes = pVControl->pRes->pMiscInfo;
    sVControlMeteor *pMeteor;
    sVControlMeteorResSub *pMeteorResSub;
    s32 ct;
    sVec3 offset = { 0 };

    pMeteor = pVControl->pRuntime;
    pMeteorResSub = pMeteorRes->pInstance;

    for (ct = 0; ct < pMeteorRes->numInstances; ct++) {
        UASSERT(486, pMeteor);

        if (pMeteor->status == -1) {
            if (VControlMeteorSpawn(pMeteor, time, pMeteorRes->numInstances)) {
                pMeteor->status = 0;

                UASSERT(495, !pMeteor->pVeffect[0]);
                pMeteor->pVeffect[0] =
                        VeffectAdd((u32) *pVControl->pRes->ppVeffectRes, &pMeteor->pos, &offset, &pMeteor->norm, 4,
                        &pMeteor->pVeffect, 4);

                pMeteor->timeStarted = time;

                pMeteor++;
                pMeteorResSub++;
                continue;
            }
        }

        if (pMeteor->status == 0) {
            Vec3_ScaleCopy(&offset, &pMeteor->norm, pMeteorResSub->speed);
            Vec3_Add(&pMeteor->pos, &pMeteor->pos, &offset);

            if (pMeteor->timeStarted + pMeteorResSub->lifetime < time) {
                sVeffectRes *pVeffectRes = pVControl->pRes->ppVeffectRes[1];
                sVec3 norm = { 0.0f, 0.0f, 1.0f };

                pMeteor->status = 2;
                VeffectRemove(pMeteor->pVeffect[0]);

                pMeteor->spawnDelay = time
                        + RandomDEBUGGetNDRange(5000, 15000, __FILE__, 521);

                pMeteor->pVeffect[1] =
                        VeffectAdd((u32) pVeffectRes, &pMeteor->pos, &offset, &norm, 4, &pMeteor->pVeffect[1], 0);

                XG4DemoSoundPlayExplosion(&pMeteor->pos);

                pMeteor->timeStarted = time;
            }
        }

        if (pMeteor->status == 2) {
            if (time > pMeteor->spawnDelay) {
                Vec3_Copy(&pMeteor->pos, (sVec3 *) pMeteorResSub);
                Vec3_Sub(&pMeteor->norm, &pMeteorResSub->end, (sVec3 *) pMeteorResSub);
                Vec3_Normalise(&pMeteor->norm);

                if (pMeteor->pVeffect[0]) {
                    VeffectRemove(pMeteor->pVeffect[0]);
                }
                if (pMeteor->pVeffect[1]) {
                    VeffectRemove(pMeteor->pVeffect[1]);
                }

                pMeteor->pVeffect[0] = NULL;
                pMeteor->pVeffect[1] = NULL;
                pMeteor->pVeffect[2] = NULL;
                pMeteor->status = -1;
                pMeteor->spawnDelay = 0.0f;
                pMeteor->spawnStatus = 0;
            }
        }

        pMeteor++;
        pMeteorResSub++;
    }
}

/*
================
VControlTerminateMeteors
================
*/
void VControlTerminateMeteors(sVControl *pVControl, f32 time)
{
    sVControlMeteorRes *pMeteorRes = pVControl->pRes->pMiscInfo;
    sVControlMeteor *pMeteor;
    sVControlMeteorResSub *pMeteorResSub;
    s32 ct;
    s32 ct2;

    pMeteor = pVControl->pRuntime;
    pMeteorResSub = pMeteorRes->pInstance;

    for (ct = 0; ct < pMeteorRes->numInstances; ct++) {
        for (ct2 = 0; ct2 < 3; ct2++) {
            if (pMeteor->pVeffect[ct2]) {
                VeffectRemove(pMeteor->pVeffect[ct2]);
            }
            pMeteor->pVeffect[ct2] = NULL;
        }

        pMeteor->status = -1;
        pMeteor->spawnDelay = time + RandomDEBUGGetNDRange(3000, 10000, __FILE__, 593);
        pMeteor->spawnStatus = 0;

        pMeteor++;
        pMeteorResSub++;
    }
}

/*
================
VControlMeteorSpawn
================
*/
s32 VControlMeteorSpawn(sVControlMeteor *pMeteor, f32 time, s32 numInstances)
{
    sVec3 delta;
    f32 range;

    Vec3_Sub(&delta, &pMeteor->pos, CameraGetPos(0));
    range = Vec3_Len(&delta);

    if (time > pMeteor->spawnDelay) {
        return 1;
    } else {
        return 0;
    }
}

sVControlClass gVControlVar;
