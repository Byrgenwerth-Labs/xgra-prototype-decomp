// pickup.c -- energy orbs and weapon portals on the track

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

/*
================
PickupInit
================
*/
void PickupInit(void)
{
    if (!gLevelVar.pLevelRes->pPickupResources) {
        gPickupVar.pOrbEntryList = NULL;
        gPickupVar.pPortalEntryList = NULL;
    } else {
        gPickupVar.pPickupOrbs = gLevelVar.pLevelRes->pPickupResources->pPickupOrbs;
        gPickupVar.pPickupPortals = gLevelVar.pLevelRes->pPickupResources->pPickupPortals;

        Mat33_SetIdentity(&gPickupVar.RotateMatrix);
        gPickupVar.counter = 0;
        gPickupVar.angle = 0.0f;

        if (gPickupVar.pPickupOrbs) {
            gPickupVar.pOrbEntryList = (sPickupCommonEntry *) (gPickupVar.pPickupOrbs + 1);
        } else {
            gPickupVar.pOrbEntryList = NULL;
        }

        if (gPickupVar.pPickupPortals) {
            gPickupVar.pPortalEntryList = (sPickupCommonEntry *) (gPickupVar.pPickupPortals + 1);
        } else {
            gPickupVar.pPortalEntryList = NULL;
        }

        gPickupVar.ppXMDList = (sXMD **) (gLevelVar.pLevelRes->pPickupResources + 1);
    }
}

/*
================
PickupTerm
================
*/
void PickupTerm(void)
{
}

/*
================
PickupFindNearest
================
*/
int PickupFindNearest(sCycle *pCycle, enum ePickupTypes type, f32 minDist)
{
    sPickupCommonEntry *pPickupEntry;
    int found = -1;
    int count;
    sVec3 *pPos;

    pPos = &pCycle->pos;

    if (!gPickupVar.pOrbEntryList && type == PICKUP_TYPE_ORB) {
        return found;
    }

    if (!gPickupVar.pPortalEntryList && type == PICKUP_TYPE_PORTAL) {
        return found;
    }

    switch (type) {
    case PICKUP_TYPE_ORB:
        count = gPickupVar.pPickupOrbs->pickupCount;
        pPickupEntry = gPickupVar.pOrbEntryList;
        break;
    case PICKUP_TYPE_PORTAL:
        count = gPickupVar.pPickupPortals->pickupCount;
        pPickupEntry = gPickupVar.pPortalEntryList;
        break;
    default:
        UASSERT(217, 1==0);
    }
    {
        int i;
        f32 dist1Sq;
        f32 dist2Sq;
        f32 dist;
        int nearest;

        dist1Sq = FLT_MAX;

        nearest = -1;
        for (i = 0; i < count; i++) {
            sVec3 distVec;

            switch (type) {
            case PICKUP_TYPE_ORB:
                if (!(pPickupEntry[i].flags & 1)) {
                    continue;
                }
                break;
            case PICKUP_TYPE_PORTAL:
                if (gAIVar.raceAIBikeDetails[pCycle->cycleNo].lastPortalDetected == i) {
                    continue;
                }
                break;
            }
            Vec3_Sub(&distVec, pPos, &pPickupEntry[i].pos);

            dist2Sq = Vec3_LenSquared(&distVec);

            if (dist2Sq < dist1Sq) {
                dist1Sq = dist2Sq;
                nearest = i;
            }
        }
        if (nearest != -1) {
            dist = Math_Sqrt(dist1Sq);

            if (dist < minDist) {
                found = nearest;
            }
        }
    }
    return found;
}

/*
================
PickupProcess
================
*/
int PickupProcess(sCycle *pCycle, enum ePickupTypes type)
{
    int nearest = -1;

    switch (type) {
    case PICKUP_TYPE_ORB:
        if (gPickupVar.pPickupOrbs) {
            nearest = PickupFindNearest(pCycle, type, 5.0f);
        }
        break;
    case PICKUP_TYPE_PORTAL:
        if (gPickupVar.pPickupPortals) {
            nearest = PickupFindNearest(pCycle, type, 5.0f);
        }
        break;
    default:
        UASSERT(285, 1==0);
    }
    return nearest;
}

/*
================
PickupProcessAll
================
*/
void PickupProcessAll(u32 time)
{
    sPickupCommonEntry *pPickupEntry;
    u32 i;
    u32 timeMs;

    if (!gLevelVar.pLevelRes->pPickupResources) {
        return;
    }

    timeMs = time / 1000;

    pPickupEntry = gPickupVar.pOrbEntryList;

    gPickupVar.counter++;
    if (gPickupVar.counter >= 2) {
        gPickupVar.counter = 0;
        gPickupVar.angle += 600.0f;
        Mat33_SetRotY(&gPickupVar.RotateMatrix, gPickupVar.angle);
    }

    for (i = 0; i < gPlayerVar.numPlayers; i++) {
        sCycle *pCycle;
        int nearestOrb;
        int nearestPortal;

        pCycle = CycleGetCycle(i);

        nearestOrb = PickupProcess(pCycle, PICKUP_TYPE_ORB);
        nearestPortal = PickupProcess(pCycle, PICKUP_TYPE_PORTAL);

        if (nearestOrb != -1) {
            pPickupEntry[nearestOrb].flags &= 0xFE;
            pPickupEntry[nearestOrb].respawnTime = timeMs + 3000;
        }

        if (nearestPortal != -1) {
            ItemsCycleUpdate(&pCycle->items, i, 1, timeMs);

            gAIVar.raceAIBikeDetails[pCycle->cycleNo].lastPortalDetectTime = timeMs + 3000;
            gAIVar.raceAIBikeDetails[pCycle->cycleNo].lastPortalDetected = nearestPortal;

            if (i == 0) {
                XG4DemoSoundPlayPortal(&pCycle->pos);
            }
        }

        if (gAIVar.raceAIBikeDetails[pCycle->cycleNo].lastPortalDetectTime < timeMs) {
            gAIVar.raceAIBikeDetails[pCycle->cycleNo].lastPortalDetected = 255;
        }
    }

    if (gPickupVar.pPickupOrbs) {
        for (i = 0; i < gPickupVar.pPickupOrbs->pickupCount; i++) {
            if (!(pPickupEntry[i].flags & 1 & 0xFF)) {
                if (pPickupEntry[i].respawnTime < timeMs) {
                    pPickupEntry[i].flags |= 1;
                }
            }
        }
    }
}

/*
================
PickupDisplay
================
*/
static void PickupDisplay(sPickupCommonEntry *pPickupEntry)
{
    sXMD *pXMD = NULL;
    sVec3 *pPos;
    sMat33 *pRot;
    s32 visresult;
    sVec3 min;
    sVec3 max;

    pRot = &pPickupEntry->rot;
    pPos = &pPickupEntry->pos;

    min.x = pPos->x - 0.4f;
    min.y = pPos->y - 0.0f;
    min.z = pPos->z - 0.4f;
    max.x = pPos->x + 0.4f;
    max.y = pPos->y + 0.4f;
    max.z = pPos->z + 0.4f;

    pXMD = gPickupVar.ppXMDList[0];
    if (pXMD) {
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

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XLoadIdentity();
        XTranslate(pPos->x, pPos->y, pPos->z);
        XMultMatrix33(pRot);
        XMultMatrix33(&gPickupVar.RotateMatrix);

        XRenderObject(pXMD);

        XPopMatrix();
    }
}

/*
================
PickupDisplayAll
================
*/
void PickupDisplayAll(void)
{
    if (!gLevelVar.pLevelRes->pPickupResources) {
        return;
    }

    if (gPickupVar.pPickupOrbs) {
        int i;

        for (i = 0; i < gPickupVar.pPickupOrbs->pickupCount; i++) {
            WorldRenderInsertNonSortObject(&gPickupVar.pOrbEntryList[i], PickupDisplay);
        }
    }

    if (gPickupVar.pPickupPortals) {
        int i;

        for (i = 0; i < gPickupVar.pPickupPortals->pickupCount; i++) {
            WorldRenderInsertNonSortObject(&gPickupVar.pPortalEntryList[i], PickupDisplay);
        }
    }
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sPickupClass gPickupVar;
