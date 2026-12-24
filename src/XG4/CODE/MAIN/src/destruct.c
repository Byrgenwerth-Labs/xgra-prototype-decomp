// destruct.c -- objects of the track that can be shot to pieces

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

u32 gpooo = 0;

u32 gDShowDest = 0;

/*
================
DestructDestroyPipe
================
*/
s32 DestructDestroyPipe(u32 time, sDestructEntry *pEntry, s32 which)
{
    sVec3 Pos;

    UASSERT(100, pEntry!=NULL);

    if (pEntry->LastTime + pEntry->delay > time) {
        return 0;
    }

    pEntry->AlterTime = time;
    pEntry->Current++;
    pEntry->LastTime = time;

    if (pEntry->Current >= 4) {
        pEntry->Current = 3;
        return 1;
    }

    Pos.x = pEntry->pIns->mat.Wx;
    Pos.y = pEntry->pIns->mat.Wy;
    Pos.z = pEntry->pIns->mat.Wz;
    XG4DemoSoundPlayExplosion(&Pos);

    if (pEntry->pVeffectRes[pEntry->Current]) {
        sVec3 normTemp = { 0.0f, -1.0f, 0.0f };
        sVec3 offsetTemp = { 0 };

        pEntry->pVeffect[pEntry->Current] =
                VeffectAdd((u32) pEntry->pVeffectRes[pEntry->Current], &pEntry->pIns->mat.Wx, &offsetTemp, &normTemp, 4,
                &pEntry->pVeffect[pEntry->Current], 0);
    }

    return 0;
}

/*
================
DestructProcess
================
*/
void DestructProcess(u32 time)
{
    sDestructEntry *pEntry = NULL;
    sCycle *pCycle = NULL;
    f32 distance = 0.0f;
    u32 i;
    sVec3 *pPos;
    static bool bFirst = true;

    pPos = NULL;

    if (!gLevelVar.pLevelRes->pDestruct) {
        return;
    }
    if (bFirst == true) {
        gLevelVar.pLevelRes->pDestruct->LastTime = time;
        for (i = 0; i < gLevelVar.pLevelRes->pDestruct->numObjects; i++) {
            gLevelVar.pLevelRes->pDestruct->pEntrys[i].AlterTime = time;
            gLevelVar.pLevelRes->pDestruct->pEntrys[i].LastTime = 0;
        }
        bFirst = false;
    } else {
        for (i = 0; i < gLevelVar.pLevelRes->pDestruct->numObjects; i++) {
            pEntry = &gLevelVar.pLevelRes->pDestruct->pEntrys[i];

            if (gDestructVar.desFlags[i] == true) {
                if (DestructDestroyPipe(time, pEntry, i)) {
                    gDestructVar.desFlags[i] = 2;
                }
            }
        }
    }
}

/*
================
DestructRender
================
*/
void DestructRender(sGameClass *pGameVar)
{
    sDestructInstance *pIns = NULL;
    u32 i;

    if (!gLevelVar.pLevelRes->pDestruct) {
        return;
    }
    UASSERT(227, pGameVar!=NULL);

        switch (pGameVar->gameState) {
    case GAME_STATE_RACEINTRO_LOADLEVEL:
    case GAME_STATE_RACE:
        for (i = 0; i < gLevelVar.pLevelRes->pDestruct->numObjects; i++) {
            WorldRenderInsertNonSortObject(&gLevelVar.pLevelRes->pDestruct->pEntrys[i], DestructRenderObject);
        }
        break;
    }
}

/*
================
DestructRenderObject
================
*/
void DestructRenderObject(sDestructEntry *pEntry)
{
    s32 current;
    u32 i;
    sVec3 Pos;

    UASSERT(268, pEntry!=NULL);

    if (gDShowDest == 1) {
        for (i = 0; i < gLevelVar.pLevelRes->pDestruct->numObjects; i++) {
            Pos.x = gLevelVar.pLevelRes->pDestruct->pEntrys[i].pIns->mat.Wx;
            Pos.y = gLevelVar.pLevelRes->pDestruct->pEntrys[i].pIns->mat.Wy;
            Pos.z = gLevelVar.pLevelRes->pDestruct->pEntrys[i].pIns->mat.Wz;

            if (gDestructVar.desFlags[i] == true) {
                DebugDrawSphere(&Pos, 5.0f, false, 0, 255, 0);
                DebugDrawSphere(&Pos, 90.0f, false, 255, 0, 0);
                DebugDrawSphere(&Pos, 170.0f, false, 255, 0, 0);
                gDestructVar.desFlags[i] = false;
            } else {
                DebugDrawSphere(&Pos, 5.0f, false, 255, 0, 0);
                DebugDrawSphere(&Pos, 90.0f, false, 0, 0, 255);
                DebugDrawSphere(&Pos, 170.0f, false, 0, 255, 0);
            }
        }
    }

    Pos.x = pEntry->pIns->mat.Wx;
    Pos.y = pEntry->pIns->mat.Wy;
    Pos.z = pEntry->pIns->mat.Wz;

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();
    XTranslate(Pos.x, Pos.y, Pos.z);

    current = pEntry->Current;

    XEnable(X_CLIPPING);
    XRenderObject(pEntry->pObj[current]);

    XPopMatrix();
}

/*
================
DestructInit
================
*/
void DestructInit(void)
{
    s32 ct;

    for (ct = 0; ct < 200; ct++) {
        gDestructVar.desFlags[ct] = false;
    }
}

/*
================
DestructTerm
================
*/
void DestructTerm(void)
{
}

/*
================
DestructLevelInit
================
*/
void DestructLevelInit(void)
{
    u32 ct;
    s32 ct2;
    sDestructEntry *pEntry = NULL;

    if (!gLevelVar.pLevelRes->pDestruct) {
        return;
    }

    for (ct = 0; ct < gLevelVar.pLevelRes->pDestruct->numObjects; ct++) {
        pEntry = &gLevelVar.pLevelRes->pDestruct->pEntrys[ct];

        for (ct2 = 0; ct2 < 4; ct2++) {
            pEntry->pVeffect[ct2] = NULL;
        }

        pEntry->Current = 0;
        pEntry->LastTime = 0;
        gDestructVar.desFlags[ct] = false;
    }
}

/*
================
DestructLevelTerm
================
*/
void DestructLevelTerm(void)
{
    u32 ct;
    s32 ct2;
    sDestructEntry *pEntry = NULL;

    if (!gLevelVar.pLevelRes->pDestruct) {
        return;
    }

    for (ct = 0; ct < gLevelVar.pLevelRes->pDestruct->numObjects; ct++) {
        pEntry = &gLevelVar.pLevelRes->pDestruct->pEntrys[ct];

        for (ct2 = 0; ct2 < 4; ct2++) {
            if (pEntry->pVeffect[ct2]) {
                VeffectStop(pEntry->pVeffect[ct2], 0);
                pEntry->pVeffect[ct2] = NULL;
            }
        }
    }
}

/*
================
DestructColTemp
================
*/
s32 DestructColTemp(sVec3 *pPos)
{
    u32 ct;
    sVec3 desPos;
    sVec3 delta;
    f32 dist;
    sDestructEntry *pEntry = NULL;

    for (ct = 0; ct < gLevelVar.pLevelRes->pDestruct->numObjects; ct++) {
        pEntry = &gLevelVar.pLevelRes->pDestruct->pEntrys[ct];

        if (gDestructVar.desFlags[ct] == false) {
            desPos.x = pEntry->pIns->mat.Wx;
            desPos.y = pEntry->pIns->mat.Wy;
            desPos.z = pEntry->pIns->mat.Wz;

            Vec3_Sub(&delta, &desPos, pPos);
            dist = Vec3_Len(&delta);

            if (dist < 2.0f) {
                gDestructVar.desFlags[ct] = true;
                return 1;
            }
            continue;
        }

        continue;
    }

    return 0;
}

sLevelViewer gLevelViewer;

sDestructClass gDestructVar;

u8 gAIDEBUG_BreakPoint;
