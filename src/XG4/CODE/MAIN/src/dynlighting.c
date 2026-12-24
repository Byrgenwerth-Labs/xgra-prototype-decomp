// dynlighting.c -- dynamic lights: chooses those that count most at a position

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

s32 gLightingFirstAvail = 0;

s32 gLightingDynLightsSort = 1;

/*
================
DynLightingSortFunc
================
*/
static int DynLightingSortFunc(void *arg1, void *arg2)
{
    sLightingSortLight *p1 = arg1;
    sLightingSortLight *p2 = arg2;

    return (p2->sortVal - p1->sortVal);
}

/*
================
DynLightingSelectLights
================
*/
s32 DynLightingSelectLights(sVec3 *pPos, sLightingData *pData)
{
    sLightingOctreeNode *pNode;
    sLightingOctree *pOctree;
    sVec3 min;
    sVec3 max;
    sVec3 mid;
    sLightingLight *pLight;
    s32 i;
    s32 numSortableLights;
    sLightingSortLight *pSortLight;

    pData->numLights = 0;

    pOctree = gLevelVar.pLevelRes->pLights;
    if (!pOctree) {
        return 0;
    }

    if (pPos->x < pOctree->min.x || pPos->x > pOctree->max.x) {
        return 0;
    }
    if (pPos->y < pOctree->min.y || pPos->y > pOctree->max.y) {
        return 0;
    }
    if (pPos->z < pOctree->min.z || pPos->z > pOctree->max.z) {
        return 0;
    }

    Vec3_Copy(&min, (sVec3 *) pOctree);
    Vec3_Copy(&max, &pOctree->max);
    pNode = pOctree->pRoot;

    while (pNode->numlights == -1) {
        mid.x = (min.x + max.x) * 0.5f;
        mid.y = (min.y + max.y) * 0.5f;
        mid.z = (min.z + max.z) * 0.5f;

        if (pPos->z <= mid.z) {
            if (pPos->y <= mid.y) {
                if (pPos->x <= mid.x) {
                    max.x = mid.x;
                    max.y = mid.y;
                    max.z = mid.z;
                    pNode = pNode->pChildren[0];
                } else {
                    min.x = mid.x;
                    max.y = mid.y;
                    max.z = mid.z;
                    pNode = pNode->pChildren[1];
                }
            } else {
                if (pPos->x <= mid.x) {
                    max.x = mid.x;
                    min.y = mid.y;
                    max.z = mid.z;
                    pNode = pNode->pChildren[2];
                } else {
                    min.x = mid.x;
                    min.y = mid.y;
                    max.z = mid.z;
                    pNode = pNode->pChildren[3];
                }
            }
        } else {
            if (pPos->y <= mid.y) {
                if (pPos->x <= mid.x) {
                    max.x = mid.x;
                    max.y = mid.y;
                    min.z = mid.z;
                    pNode = pNode->pChildren[4];
                } else {
                    min.x = mid.x;
                    max.y = mid.y;
                    min.z = mid.z;
                    pNode = pNode->pChildren[5];
                }
            } else {
                if (pPos->x <= mid.x) {
                    max.x = mid.x;
                    min.y = mid.y;
                    min.z = mid.z;
                    pNode = pNode->pChildren[6];
                } else {
                    min.x = mid.x;
                    min.y = mid.y;
                    min.z = mid.z;
                    pNode = pNode->pChildren[7];
                }
            }
        }
    }

    if (pNode->numlights == 0) {
        return 0;
    }

    UASSERT(245, pNode->numlights <= LIGHTING_MAX_LIGHTS_IN_NODE);

    pSortLight = gLightingSortList;
    numSortableLights = 0;
    for (i = 0; i < pNode->numlights; i++) {
        pLight = &pOctree->pLightList[pNode->lightIndices[i]];
        pSortLight->pLight = pLight;

        pSortLight->intensity = Vec3_Distance(pPos, (sVec3 *) pLight) * 0.5f;
        if (pSortLight->intensity > pLight->radius) {
            pSortLight->intensity = 0.0f;
        } else {
            pSortLight->intensity = (pLight->radius - pSortLight->intensity) / pLight->radius;
            pSortLight->sortVal = pSortLight->intensity * pLight->color.r + pLight->color.g + pLight->color.b;

            pSortLight++;
            numSortableLights++;
        }
    }

    if (numSortableLights == 0) {
        return 0;
    }

    if (numSortableLights >= 2) {
        qsort(gLightingSortList, numSortableLights, 12, DynLightingSortFunc);
    }

    pData->numLights = MIN(3, numSortableLights);
    for (i = 0; i < 3 && i < numSortableLights; i++) {
        Vec3_Sub(&pData->lights[i].direction, pPos, (sVec3 *) gLightingSortList[i].pLight);

        pData->lights[i].position.x = gLightingSortList[i].pLight->position.x;
        pData->lights[i].position.y = gLightingSortList[i].pLight->position.y;
        pData->lights[i].position.z = gLightingSortList[i].pLight->position.z;

        pData->lights[i].color.r = gLightingSortList[i].pLight->color.r * gLightingSortList[i].intensity > 1.0f
                ? 1.0f : gLightingSortList[i].pLight->color.r * gLightingSortList[i].intensity;
        pData->lights[i].color.g = gLightingSortList[i].pLight->color.g * gLightingSortList[i].intensity > 1.0f
                ? 1.0f : gLightingSortList[i].pLight->color.g * gLightingSortList[i].intensity;
        pData->lights[i].color.b = gLightingSortList[i].pLight->color.b * gLightingSortList[i].intensity > 1.0f
                ? 1.0f : gLightingSortList[i].pLight->color.b * gLightingSortList[i].intensity;
    }

    return pData->numLights;
}

/*
================
DynLightingReset
================
*/
void DynLightingReset(void)
{
    memset(gLightingDynamicLights, 0, sizeof(gLightingDynamicLights));

    gLightingFirstAvail = 0;
}

/*
================
DynLightingFrameUpdate
================
*/
void DynLightingFrameUpdate(void)
{
    s32 i;

    gLightingFirstAvail = 100;
    for (i = 0; i < 100; i++) {
        if (gLightingDynamicLights[i].energy > 0.0f) {
            gLightingDynamicLights[i].energy -= 0.2f;
            if (gLightingDynamicLights[i].energy < 0.0f) {
                gLightingDynamicLights[i].energy = 0.0f;
            }
        }

        if (gLightingDynamicLights[i].energy == 0.0f && i < gLightingFirstAvail) {
            gLightingFirstAvail = i;
        }
    }

    gLightingDynLightsSort = 1;
}

/*
================
DynLightingSetDynamicLight
================
*/
void DynLightingSetDynamicLight(u32 unique, sVec3 *pPos, f32 radius, f32 r, f32 g, f32 b)
{
    sLightingDynamicLight *pLight;
    s32 i;

    pLight = NULL;
    for (i = 0; i < 100; i++) {
        if (gLightingDynamicLights[i].uniqueVal == unique) {
            pLight = &gLightingDynamicLights[i];
            break;
        }
    }

    if (!pLight) {
        UASSERT(364, gLightingFirstAvail < LIGHTING_MAX_DYNAMIC_LIGHTS);
        pLight = &gLightingDynamicLights[gLightingFirstAvail];

        pLight->uniqueVal = unique;

        for (i = gLightingFirstAvail + 1; i < 100; i++) {
            if (gLightingDynamicLights[i].energy == 0.0f) {
                gLightingFirstAvail = i;
                break;
            }
        }
    }

    pLight->energy = 1.0f;
    Vec3_Copy(&pLight->pos, pPos);
    pLight->color.r = r;
    pLight->color.g = g;
    pLight->color.b = b;
    pLight->radius = radius;
}

/*
================
DynLightingSortDynFunc
================
*/
static int DynLightingSortDynFunc(void *arg1, void *arg2)
{
    sLightingDynamicLight *p1 = arg1;
    sLightingDynamicLight *p2 = arg2;

    return (p2->energy - p1->energy);
}

/*
================
DynLightingSelectDynLights
================
*/
s32 DynLightingSelectDynLights(sVec3 *pMin, sVec3 *pMax, sLightingDynData *pData)
{
    sLightingDynamicLight *pLight;
    s32 i;

    if (gLightingDynLightsSort == 1) {
        qsort(gLightingDynamicLights, 100, 36, DynLightingSortDynFunc);
        gLightingDynLightsSort = 0;
    }

    pData->numLights = 0;

    pLight = gLightingDynamicLights;
    for (i = 0; i < 100; i++, pLight++) {
        if (pLight->energy == 0.0f) {
            break;
        }
        if (pLight->pos.x < pMin->x - pLight->radius || pLight->pos.x > pMax->x + pLight->radius) {
            continue;
        }
        if (pLight->pos.y < pMin->y - pLight->radius || pLight->pos.y > pMax->y + pLight->radius) {
            continue;
        }
        if (pLight->pos.z < pMin->z - pLight->radius || pLight->pos.z > pMax->z + pLight->radius) {
            continue;
        }

        Vec3_Copy(&pData->lights[pData->numLights].position, &pLight->pos);
        pData->lights[pData->numLights].color.r = pLight->color.r;
        pData->lights[pData->numLights].color.g = pLight->color.g;
        pData->lights[pData->numLights].color.b = pLight->color.b;
        pData->lights[pData->numLights].radius = pLight->radius;

        pData->numLights++;
        if (pData->numLights >= 4) {
            return pData->numLights;
        }
    }
    return pData->numLights;
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sLightingSortLight gLightingSortList[100];

sLightingDynamicLight gLightingDynamicLights[100];
