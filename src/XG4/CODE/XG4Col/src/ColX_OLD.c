// ColX_OLD.c -- collision with the track: an octree of polygons, and rays and spheres against it

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

sOctree *gpOctTree;
sOTNodeList gSphereNodeList;
sPolyList gSpherePolyList;
sPolyList gSpherePolyList2;
sOTNode gDummyNode;

// -1 in the file stands for no pointer, anything else for an offset
#define POINTER_FIXUP(p, delta) \
    if (*(u32 *) &(p) == 0xFFFFFFFF) { \
        *(s32 *) &(p) = 0; \
    } else { \
        *(s32 *) &(p) += (delta); \
    }

// the child of a node that a position relative to its centre is in
#define OCTANT(x, y, z) (((z) < 0.0f ? 1 : 0) | ((y) < 0.0f ? 2 : 0) | ((x) < 0.0f ? 4 : 0))

/*
================
ColX_PointersFixup
================
*/
void ColX_PointersFixup(sOctree *pOT, s32 delta)
{
    int i;

    POINTER_FIXUP(pOT->pIds, delta);
    POINTER_FIXUP(pOT->pNodes, delta);
    POINTER_FIXUP(pOT->ppNodePointers, delta);
    POINTER_FIXUP(pOT->pPoly, delta);
    POINTER_FIXUP(pOT->pVerts, delta);

    for (i = 0; i < pOT->numNodes; i++) {
        POINTER_FIXUP(pOT->pNodes[i].pParent, delta);
        POINTER_FIXUP(pOT->pNodes[i].ppNode, delta);
    }
    for (i = 0; i < pOT->numPointerNodes; i++) {
        POINTER_FIXUP(pOT->ppNodePointers[i], delta);
    }
}

/*
================
ColX_AllocNodeList
================
*/
void ColX_AllocNodeList(sOTNodeList *pList, u32 num)
{
    pList->num = 0;
    pList->maxNum = num;
    if (!MemDEBUGBlockAllocLo((memHandle *) &pList->ppNode, num * 4, __FILE__, 64)) {
        UASSERT(66, FALSE);
    }
}

/*
================
ColX_FreeNodeList
================
*/
void ColX_FreeNodeList(sOTNodeList *pList)
{
    pList->num = -1;
    pList->maxNum = 0;
    if (pList->ppNode) {
        MemDEBUGBlockFree((memHandle *) &pList->ppNode, __FILE__, 77);
    }
}

/*
================
ColX_ResetNodeList
================
*/
void ColX_ResetNodeList(sOTNodeList *pList)
{
    pList->num = 0;
}

/*
================
ColX_AllocPolyList
================
*/
void ColX_AllocPolyList(sPolyList *pList, u32 num)
{
    pList->num = 0;
    pList->maxNum = num;
    if (!MemDEBUGBlockAllocLo((memHandle *) &pList->ppPoly, num * 4, __FILE__, 93)) {
        UASSERT(95, FALSE);
    }
}

/*
================
ColX_FreePolyList
================
*/
void ColX_FreePolyList(sPolyList *pList)
{
    pList->num = -1;
    pList->maxNum = 0;
    if (pList->ppPoly) {
        MemDEBUGBlockFree((memHandle *) &pList->ppPoly, __FILE__, 106);
    }
}

/*
================
ColX_ResetPolyList
================
*/
void ColX_ResetPolyList(sPolyList *pList)
{
    pList->num = 0;
}

/*
================
ColX_BuildDummyNode
================
*/
void ColX_BuildDummyNode(sOTNode *pDummyNode, sOTNode *pNode, s32 code)
{
    sVec3 nodeDim;

    pDummyNode->ppNode = NULL;
    pDummyNode->data.numIds = 0;

    pDummyNode->pParent = pNode;

    pDummyNode->min = pNode->min;

    switch (code) {
    case 7:
        break;
    case 6:
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 5:
        pDummyNode->min.y = pNode->centre.y;
        break;
    case 4:
        pDummyNode->min.y = pNode->centre.y;
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 3:
        pDummyNode->min.x = pNode->centre.x;
        break;
    case 2:
        pDummyNode->min.x = pNode->centre.x;
        pDummyNode->min.z = pNode->centre.z;
        break;
    case 1:
        pDummyNode->min.x = pNode->centre.x;
        pDummyNode->min.y = pNode->centre.y;
        break;
    case 0:
        pDummyNode->min = pNode->centre;
        break;
    default:
        UASSERT(162, FALSE);
        break;
    }
    Vec3_Sub(&nodeDim, &pNode->max, &pNode->min);
    Vec3_Scale(&nodeDim, 0.5f);
    Vec3_Add(&pDummyNode->max, &pDummyNode->min, &nodeDim);
    Vec3_Scale(&nodeDim, 0.5f);
    Vec3_Add(&pDummyNode->centre, &pDummyNode->min, &nodeDim);
}

/*
================
ColX_FindLeaf
================
*/
sOTNode *ColX_FindLeaf(sVec3 *pPos, sOTNode *pNode)
{
    sVec3 vec;
    s32 code;
    sOTNode *pNextNode;

    do {
        if (pNode->ppNode) {
            Vec3_Sub(&vec, pPos, &pNode->centre);

            code = OCTANT(vec.x, vec.y, vec.z);
            pNextNode = pNode->ppNode[code];

            if (pNextNode) {
                pNode = pNextNode;
            } else {
                sOTNode *pDummy = &gDummyNode;

                ColX_BuildDummyNode(pDummy, pNode, code);
                return pDummy;
            }
        } else {
            return pNode;
        }
    } while (1);
}

/*
================
ColX_IsPositionInWorld
================
*/
bool ColX_IsPositionInWorld(sVec3 *pPos)
{
    sOTNode *pNode = gpOctTree->pNodes;

    return !(!(pPos->x >= pNode->min.x) || !(pPos->x <= pNode->max.x) || !(pPos->y >= pNode->min.y)
            || !(pPos->y <= pNode->max.y) || !(pPos->z >= pNode->min.z) || !(pPos->z <= pNode->max.z));
}

/*
================
ColX_RayTraverseToNextOTNode
================
*/
sOTNode *ColX_RayTraverseToNextOTNode(sP2Ray *pRay, sOTNode *pNode, s32 clipPlaneCode)
{
    f32 neg = -1.0f;
    f32 pos = 1.0f;
    s32 code;
    sOTNode *pNewNode;

    UASSERT(235, ColX_IsPositionInWorld(&pRay->s));

    do {
        if (pNode->pParent) {
            pNode = pNode->pParent;

            UASSERT(247, pNode->data.numIds == 0);
            UASSERT(248, pNode->ppNode);

            switch (clipPlaneCode) {
            case 0:
                if (fabsf(pNode->centre.x - pRay->s.x) < 0.1f) {
                    f32 y;
                    f32 z;

                    y = pRay->s.y - pNode->centre.y;
                    z = pRay->s.z - pNode->centre.z;
                    code = OCTANT(neg, y, z);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 1:
                if (fabsf(pNode->centre.x - pRay->s.x) < 0.1f) {
                    f32 y;
                    f32 z;

                    y = pRay->s.y - pNode->centre.y;
                    z = pRay->s.z - pNode->centre.z;
                    code = OCTANT(pos, y, z);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 4:
                if (fabsf(pNode->centre.y - pRay->s.y) < 0.1f) {
                    f32 x;
                    f32 z;

                    x = pRay->s.x - pNode->centre.x;
                    z = pRay->s.z - pNode->centre.z;
                    code = OCTANT(x, neg, z);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 5:
                if (fabsf(pNode->centre.y - pRay->s.y) < 0.1f) {
                    f32 x;
                    f32 z;

                    x = pRay->s.x - pNode->centre.x;
                    z = pRay->s.z - pNode->centre.z;
                    code = OCTANT(x, pos, z);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 2:
                if (fabsf(pNode->centre.z - pRay->s.z) < 0.1f) {
                    f32 x;
                    f32 y;

                    x = pRay->s.x - pNode->centre.x;
                    y = pRay->s.y - pNode->centre.y;
                    code = OCTANT(x, y, neg);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            case 3:
                if (fabsf(pNode->centre.z - pRay->s.z) < 0.1f) {
                    f32 x;
                    f32 y;

                    x = pRay->s.x - pNode->centre.x;
                    y = pRay->s.y - pNode->centre.y;
                    code = OCTANT(x, y, pos);
                    pNewNode = pNode->ppNode[code];
                    if (!pNewNode) {
                        ColX_BuildDummyNode(&gDummyNode, pNode, code);
                        return &gDummyNode;
                    } else {
                        return pNewNode;
                    }
                }
                break;
            default:
                UASSERT(362, FALSE);
                break;
            }
        } else {
            return pNode;
        }
    } while (1);
}

/*
================
ColX_RayBuildExtents
================
*/
void ColX_RayBuildExtents(sP2Ray *pRay)
{
    if (pRay->s.x < pRay->e.x) {
        pRay->min.x = pRay->s.x;
        pRay->max.x = pRay->e.x;
    } else {
        pRay->min.x = pRay->e.x;
        pRay->max.x = pRay->s.x;
    }

    if (pRay->s.y < pRay->e.y) {
        pRay->min.y = pRay->s.y;
        pRay->max.y = pRay->e.y;
    } else {
        pRay->min.y = pRay->e.y;
        pRay->max.y = pRay->s.y;
    }

    if (pRay->s.z < pRay->e.z) {
        pRay->min.z = pRay->s.z;
        pRay->max.z = pRay->e.z;
    } else {
        pRay->min.z = pRay->e.z;
        pRay->max.z = pRay->s.z;
    }
}

/*
================
ColX_ClipRayToNode
================
*/
int ColX_ClipRayToNode(sP2Ray *pRay, sOTNode *pNode)
{
    int clipCode = -1;
    f32 scale;

    UASSERT(419, pRay);
    UASSERT(420, pNode);

    if (pRay->e.x < pNode->min.x && pRay->s.x > pNode->min.x) {
        UASSERT(428, pRay->dir.x);
        scale = (pRay->s.x - pNode->min.x) / fabsf(pRay->dir.x);
        Vec3_Scale(&pRay->dir, scale);
        UASSERT(431, scale);

        pRay->e.x = pNode->min.x;
        pRay->e.y = pRay->s.y + pRay->dir.y;
        pRay->e.z = pRay->s.z + pRay->dir.z;

        clipCode = 0;
    } else {
        if (pRay->e.x > pNode->max.x && pRay->s.x < pNode->max.x) {
            UASSERT(443, pRay->dir.x);
            scale = (pNode->max.x - pRay->s.x) / fabsf(pRay->dir.x);
            Vec3_Scale(&pRay->dir, scale);
            UASSERT(446, scale);

            pRay->e.x = pNode->max.x;
            pRay->e.y = pRay->s.y + pRay->dir.y;
            pRay->e.z = pRay->s.z + pRay->dir.z;

            clipCode = 1;
        }
    }

    if (pRay->e.z < pNode->min.z && pRay->s.z > pNode->min.z) {
        UASSERT(459, pRay->dir.z);

        scale = (pRay->s.z - pNode->min.z) / fabsf(pRay->dir.z);
        Vec3_Scale(&pRay->dir, scale);
        UASSERT(463, scale);

        pRay->e.z = pNode->min.z;
        pRay->e.y = pRay->s.y + pRay->dir.y;
        pRay->e.x = pRay->s.x + pRay->dir.x;

        clipCode = 2;
    } else {
        if (pRay->e.z > pNode->max.z && pRay->s.z < pNode->max.z) {
            UASSERT(474, pRay->dir.z);

            scale = (pNode->max.z - pRay->s.z) / fabsf(pRay->dir.z);
            Vec3_Scale(&pRay->dir, scale);
            UASSERT(478, scale);

            pRay->e.z = pNode->max.z;
            pRay->e.y = pRay->s.y + pRay->dir.y;
            pRay->e.x = pRay->s.x + pRay->dir.x;

            clipCode = 3;
        }
    }

    if (pRay->e.y < pNode->min.y && pRay->s.y > pNode->min.y) {
        UASSERT(492, pRay->dir.y);
        scale = (pRay->s.y - pNode->min.y) / fabsf(pRay->dir.y);
        Vec3_Scale(&pRay->dir, scale);
        UASSERT(495, scale);

        pRay->e.y = pNode->min.y;
        pRay->e.z = pRay->s.z + pRay->dir.z;
        pRay->e.x = pRay->s.x + pRay->dir.x;

        clipCode = 4;
    } else {
        if (pRay->e.y > pNode->max.y && pRay->s.y < pNode->max.y) {
            UASSERT(507, pRay->dir.y);
            scale = (pNode->max.y - pRay->s.y) / fabsf(pRay->dir.y);
            Vec3_Scale(&pRay->dir, scale);
            UASSERT(510, scale);

            pRay->e.y = pNode->max.y;
            pRay->e.z = pRay->s.z + pRay->dir.z;
            pRay->e.x = pRay->s.x + pRay->dir.x;

            clipCode = 5;
        }
    }

    ColX_RayBuildExtents(pRay);

    return clipCode;
}

/*
================
ColX_PolyIsQuad
================
*/
bool ColX_PolyIsQuad(sP2Poly *pP)
{
    return pP->vId[3] != pP->vId[0];
}

/*
================
ColX_PointInPoly
================
*/
bool ColX_PointInPoly(sVec3 *pP, sP2Poly *pPoly)
{
    sVec3 *pVerts = gpOctTree->pVerts;
    sVec3 *pV[4] = {
        &pVerts[pPoly->vId[0]], &pVerts[pPoly->vId[1]], &pVerts[pPoly->vId[2]], &pVerts[pPoly->vId[3]]
    };

    switch (pPoly->ma) {
    case 0:
        if ((pP->x - pV[0]->x) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->x - pV[0]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->x - pV[1]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->x - pV[2]->x) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->x - pV[3]->x) < 0.0f;
        }
        break;
    case 1:
        if ((pP->x - pV[0]->x) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->x - pV[0]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->x - pV[1]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->x - pV[2]->x) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->x - pV[3]->x) > 0.0f;
        }
        break;
    case 2:
        if ((pP->y - pV[0]->y) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->y - pV[0]->y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[1]->y) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->y - pV[1]->y) < 0.0f) {
            return false;
        }
        if ((pP->y - pV[2]->y) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->y - pV[2]->y) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->y - pV[3]->y) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->y - pV[3]->y) > 0.0f;
        }
        break;
    case 3:
        if ((pP->y - pV[0]->y) * (pV[1]->z - pV[0]->z) - (pP->z - pV[0]->z) * (pV[1]->y - pV[0]->y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[1]->y) * (pV[2]->z - pV[1]->z) - (pP->z - pV[1]->z) * (pV[2]->y - pV[1]->y) > 0.0f) {
            return false;
        }
        if ((pP->y - pV[2]->y) * (pV[3]->z - pV[2]->z) - (pP->z - pV[2]->z) * (pV[3]->y - pV[2]->y) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->y - pV[3]->y) * (pV[0]->z - pV[3]->z) - (pP->z - pV[3]->z) * (pV[0]->y - pV[3]->y) < 0.0f;
        }
        break;
    case 4:
        if ((pP->x - pV[0]->x) * (pV[1]->y - pV[0]->y) - (pP->y - pV[0]->y) * (pV[1]->x - pV[0]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->y - pV[1]->y) - (pP->y - pV[1]->y) * (pV[2]->x - pV[1]->x) < 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->y - pV[2]->y) - (pP->y - pV[2]->y) * (pV[3]->x - pV[2]->x) < 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->y - pV[3]->y) - (pP->y - pV[3]->y) * (pV[0]->x - pV[3]->x) > 0.0f;
        }
        break;
    case 5:
        if ((pP->x - pV[0]->x) * (pV[1]->y - pV[0]->y) - (pP->y - pV[0]->y) * (pV[1]->x - pV[0]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[1]->x) * (pV[2]->y - pV[1]->y) - (pP->y - pV[1]->y) * (pV[2]->x - pV[1]->x) > 0.0f) {
            return false;
        }
        if ((pP->x - pV[2]->x) * (pV[3]->y - pV[2]->y) - (pP->y - pV[2]->y) * (pV[3]->x - pV[2]->x) > 0.0f) {
            return false;
        }
        if (ColX_PolyIsQuad(pPoly)) {
            return (pP->x - pV[3]->x) * (pV[0]->y - pV[3]->y) - (pP->y - pV[3]->y) * (pV[0]->x - pV[3]->x) < 0.0f;
        }
        break;
    default:
        UASSERT(633, FALSE);
        break;
    }
    return true;
}

/*
================
ColX_RayPolyEndShorten
================
*/
bool ColX_RayPolyEndShorten(sP2Ray *pRay, sP2Poly *pPoly)
{
    f32 s = Vec3_Dot(&pRay->dir, &pPoly->n);

    if (s >= 0.0f) {
        return false;
    }
    {
        sVec3 *pV;
        f32 t;

        pV = &gpOctTree->pVerts[pPoly->vId[0]];

        t = (pV->x - pRay->s.x) * pPoly->n.x + (pV->y - pRay->s.y) * pPoly->n.y + (pV->z - pRay->s.z) * pPoly->n.z;

        if (t > 0.0f || t <= s) {
            return false;
        }

        UASSERT(665, s);
        t /= s;
        {
            sVec3 poi;

            poi.x = pRay->dir.x * t + pRay->s.x;
            poi.y = pRay->dir.y * t + pRay->s.y;
            poi.z = pRay->dir.z * t + pRay->s.z;

            if (ColX_PointInPoly(&poi, pPoly)) {
                pRay->e = poi;
                return true;
            } else {
                return false;
            }
        }
    }
}

static bool gYQuickOut = true;

/*
================
ColX_RayCollideWithNodePolys
================
*/
sP2Poly *ColX_RayCollideWithNodePolys(sP2Ray *pRay, sOTNode *pNode, s32 *pId, sP2Poly *pPolyPool)
{
    f32 v1x;
    f32 v1y;
    f32 v1z;
    f32 v2x;
    f32 v2z;
    s32 iv1x;
    s32 iv1y;
    s32 iv1z;
    s32 iv2x;
    s32 iv2z;
    sVec3 rayMin;
    sVec3 rayMax;
    s32 i;
    sP2Poly *pPoly;

    rayMin = pRay->min;
    rayMax = pRay->max;
    i = pNode->data.numIds;

    pId = &pId[pNode->data.offset];

    while (i-- != 0) {
        pPoly = &pPolyPool[*pId++];
        UASSERT(710, pPoly);

        v1x = pPoly->min.x - rayMax.x;
        v1y = pPoly->min.y - rayMax.y;
        v1z = pPoly->min.z - rayMax.z;
        v2x = rayMin.x - pPoly->max.x;
        v2z = rayMin.z - pPoly->max.z;

        if (rayMin.y > pPoly->max.y) {
            if (gYQuickOut) {
                break;
            }
        }
        iv1x = *(s32 *) &v1x;
        iv1y = *(s32 *) &v1y;
        iv1z = *(s32 *) &v1z;
        iv2x = *(s32 *) &v2x;
        iv2z = *(s32 *) &v2z;

        if (iv1x & 0x80000000 & iv1y & iv1z & iv2x & iv2z) {
            if (ColX_RayPolyEndShorten(pRay, pPoly)) {
                return pPoly;
            }
        }
    }

    return NULL;
}

/*
================
ColX_FoolProofRayCast
================
*/
sP2Poly *ColX_FoolProofRayCast(sP2Ray *pRay, sOTNode *pNode)
{
    sVec3 rayRealEnd = pRay->e;
    s32 clipPlaneCode;
    sP2Poly *pPolyCollided;
    sOctree *pOT;
    s32 *pId;
    sP2Poly *pPolyPool;

    pPolyCollided = NULL;
    pOT = gpOctTree;
    pId = pOT->pIds;
    pPolyPool = pOT->pPoly;

    do {
        pNode = ColX_FindLeaf((sVec3 *) pRay, pNode);
        UASSERT(776, pNode->ppNode == NULL);

        if (!ColX_IsPositionInWorld((sVec3 *) pRay)) {
            return NULL;
        }

        Vec3_Sub(&pRay->dir, &pRay->e, (sVec3 *) pRay);

        clipPlaneCode = ColX_ClipRayToNode(pRay, pNode);

        pPolyCollided = ColX_RayCollideWithNodePolys(pRay, pNode, pId, pPolyPool);
        if (pPolyCollided) {
            return pPolyCollided;
        } else {
            if (clipPlaneCode >= 0) {
                if (ColX_IsPositionInWorld(&pRay->e)) {
                    pRay->s = pRay->e;
                    pRay->e = rayRealEnd;
                    pNode = ColX_RayTraverseToNextOTNode(pRay, pNode, clipPlaneCode);
                } else {
                    return NULL;
                }
            } else {
                return NULL;
            }
        }
    } while (1);
}

/*
================
ColX_RayPoly
================
*/
bool ColX_RayPoly(sP2Ray *pRay, sP2Poly *pPoly, sVec3 *pPoi)
{
    float t;
    sVec3 *pV = &gpOctTree->pVerts[pPoly->vId[0]];
    f32 s = Vec3_Dot(&pRay->dir, &pPoly->n);

    if (s >= 0.0f) {
        return false;
    }

    t = (pV->x - pRay->s.x) * pPoly->n.x + (pV->y - pRay->s.y) * pPoly->n.y + (pV->z - pRay->s.z) * pPoly->n.z;

    if (t > 0.0f || t <= s) {
        return false;
    }

    UASSERT(842, s);
    t /= s;
    pPoi->x = pRay->dir.x * t + pRay->s.x;
    pPoi->y = pRay->dir.y * t + pRay->s.y;
    pPoi->z = pRay->dir.z * t + pRay->s.z;

    return ColX_PointInPoly(pPoi, pPoly);
}

/*
================
ColX_AddToResidentNodes
================
*/
void ColX_AddToResidentNodes(sOTNode *pN, sOTNodeList *pList)
{
    pList->ppNode[pList->num++] = pN;
    UASSERT(855, pList->num<pList->maxNum);
}

/*
================
ColX_EquateOutCodeToNodeCode
================
*/
void ColX_EquateOutCodeToNodeCode(s32 code, s32 *codes)
{
    switch (code) {
    case 0:
        *codes = 0;
        codes[1] = 1;
        codes[2] = 2;
        codes[3] = 3;
        codes[4] = 4;
        codes[5] = 5;
        codes[6] = 6;
        codes[7] = 7;
        break;
    case 2:
        *codes = 4;
        codes[1] = 5;
        codes[2] = 6;
        codes[3] = 7;
        break;
    case 1:
        *codes = 0;
        codes[1] = 1;
        codes[2] = 2;
        codes[3] = 3;
        break;
    case 8:
        *codes = 2;
        codes[1] = 3;
        codes[2] = 6;
        codes[3] = 7;
        break;
    case 4:
        *codes = 0;
        codes[1] = 1;
        codes[2] = 4;
        codes[3] = 5;
        break;
    case 32:
        *codes = 1;
        codes[1] = 3;
        codes[2] = 5;
        codes[3] = 7;
        break;
    case 16:
        *codes = 0;
        codes[1] = 2;
        codes[2] = 4;
        codes[3] = 6;
        break;
    case 33:
        *codes = 1;
        codes[1] = 3;
        break;
    case 40:
        *codes = 3;
        codes[1] = 7;
        break;
    case 17:
        *codes = 0;
        codes[1] = 2;
        break;
    case 18:
        *codes = 4;
        codes[1] = 6;
        break;
    case 20:
        *codes = 0;
        codes[1] = 4;
        break;
    case 24:
        *codes = 2;
        codes[1] = 6;
        break;
    case 6:
        *codes = 4;
        codes[1] = 5;
        break;
    case 10:
        *codes = 6;
        codes[1] = 7;
        break;
    case 5:
        *codes = 0;
        codes[1] = 1;
        break;
    case 36:
        *codes = 1;
        codes[1] = 5;
        break;
    case 34:
        *codes = 5;
        codes[1] = 7;
        break;
    case 9:
        *codes = 2;
        codes[1] = 3;
        break;
    case 42:
        *codes = 7;
        break;
    case 26:
        *codes = 6;
        break;
    case 38:
        *codes = 5;
        break;
    case 22:
        *codes = 4;
        break;
    case 41:
        *codes = 3;
        break;
    case 25:
        *codes = 2;
        break;
    case 37:
        *codes = 1;
        break;
    case 21:
        *codes = 0;
        break;
    default:
        UASSERT(978, FALSE);
        break;
    }
}

/*
================
ColX_BuildResidentNodesDefinatelyInside
================
*/
static inline void ColX_BuildResidentNodesDefinatelyInside(sOTNode *pNode, sVec3 *pMin, sVec3 *pMax, sOTNodeList *pList)
{
    s32 code;
    s32 numCodes;
    s32 codes[8];

    UASSERT(991, pMin->x <= pNode->max.x);
    UASSERT(992, pMin->y <= pNode->max.y);
    UASSERT(993, pMin->z <= pNode->max.z);
    UASSERT(994, pMax->x >= pNode->min.x);
    UASSERT(995, pMax->y >= pNode->min.y);
    UASSERT(996, pMax->z >= pNode->min.z);

    if (!pNode->ppNode) {
        UASSERT(1000, pNode->data.numIds);
        ColX_AddToResidentNodes(pNode, pList);
    } else {
        if (pNode->centre.x >= pMax->x) {
            code = 2;
            numCodes = 4;
        } else if (pNode->centre.x <= pMin->x) {
            code = 1;
            numCodes = 4;
        } else {
            code = 0;
            numCodes = 8;
        }
        if (pNode->centre.y >= pMax->y) {
            code |= 8;
            numCodes >>= 1;
        } else if (pNode->centre.y <= pMin->y) {
            code |= 4;
            numCodes >>= 1;
        }
        if (pNode->centre.z >= pMax->z) {
            code |= 0x20;
            numCodes >>= 1;
        } else if (pNode->centre.z <= pMin->z) {
            code |= 0x10;
            numCodes >>= 1;
        }
        ColX_EquateOutCodeToNodeCode(code, codes);
        {
            sOTNode *pN;

            do {
                if ((pN = pNode->ppNode[codes[--numCodes]]) != NULL) {
                    ColX_BuildResidentNodesDefinatelyInside(pN, pMin, pMax, pList);
                }
            } while (numCodes);
        }
    }
}

/*
================
ColX_BuildResidentNodes
================
*/
void ColX_BuildResidentNodes(sOTNode *pNode, sVec3 *pMin, sVec3 *pMax, sOTNodeList *pList)
{
    s32 code;
    s32 numCodes;
    s32 codes[8];

    if (pMin->x > pNode->max.x) {
        return;
    }
    if (pMin->y > pNode->max.y) {
        return;
    }
    if (pMin->z > pNode->max.z) {
        return;
    }
    if (pMax->x < pNode->min.x) {
        return;
    }
    if (pMax->y < pNode->min.y) {
        return;
    }
    if (pMax->z < pNode->min.z) {
        return;
    }

    if (!pNode->ppNode) {
        UASSERT(1056, pNode->data.numIds);
        ColX_AddToResidentNodes(pNode, pList);
    } else {
        if (pNode->centre.x >= pMax->x) {
            code = 2;
            numCodes = 4;
        } else if (pNode->centre.x <= pMin->x) {
            code = 1;
            numCodes = 4;
        } else {
            code = 0;
            numCodes = 8;
        }
        if (pNode->centre.y >= pMax->y) {
            code |= 8;
            numCodes >>= 1;
        } else if (pNode->centre.y <= pMin->y) {
            code |= 4;
            numCodes >>= 1;
        }
        if (pNode->centre.z >= pMax->z) {
            code |= 0x20;
            numCodes >>= 1;
        } else if (pNode->centre.z <= pMin->z) {
            code |= 0x10;
            numCodes >>= 1;
        }
        ColX_EquateOutCodeToNodeCode(code, codes);

        do {
            sOTNode *pN = pNode->ppNode[codes[--numCodes]];

            if (pN) {
                ColX_BuildResidentNodesDefinatelyInside(pN, pMin, pMax, pList);
            }
        } while (numCodes);
    }
}

/*
================
ColX_ExtentsOverlap
================
*/
bool ColX_ExtentsOverlap(sVec3 *pMinA, sVec3 *pMaxA, sVec3 *pMinB, sVec3 *pMaxB)
{
    return !(!(pMaxA->x >= pMinB->x) || !(pMaxA->y >= pMinB->y) || !(pMaxA->z >= pMinB->z) || !(pMinA->x <= pMaxB->x)
            || !(pMinA->y <= pMaxB->y) || !(pMinA->z <= pMaxB->z));
}

/*
================
ColX_BuildApproxResidentPolysFromList
================
*/
s32 ColX_BuildApproxResidentPolysFromList(sPolyList *pPolyListSrc, sPolyList *pPolyListDst, sVec3 *pMin, sVec3 *pMax)
{
    s32 numPolysSrc = pPolyListSrc->num;
    sP2Poly **ppPolyPoolSrc = pPolyListSrc->ppPoly;
    sP2Poly **ppPolyPoolDst = pPolyListDst->ppPoly;
    sP2Poly *pP;

    ColX_ResetPolyList(pPolyListDst);

    while (numPolysSrc-- != 0) {
        pP = ppPolyPoolSrc[numPolysSrc];
        UASSERT(1108, pP);

        if (ColX_ExtentsOverlap((sVec3 *) pP, &pP->max, pMin, pMax)) {
            ppPolyPoolDst[pPolyListDst->num++] = pP;
            UASSERT(1113, pPolyListDst->num<=pPolyListDst->maxNum);
        }
    }

    return pPolyListDst->num;
}

/*
================
ColX_BuildApproxResidentPolys
================
*/
s32 ColX_BuildApproxResidentPolys(sPolyList *pPolyList, sOTNodeList *pNodeList, sVec3 *pMin, sVec3 *pMax,
        sOTNode *pNode)
{
    sOctree *pOT = gpOctTree;
    sP2Poly *pPolys = pOT->pPoly;
    s32 *pIdsRoot = pOT->pIds;
    sOTNode **ppNode = gSphereNodeList.ppNode;
    sVec3 min = *pMin;
    sVec3 max = *pMax;
    s32 i;
    sVec3 v1;
    sVec3 v2;
    sOTNode *pNode2;
    s32 *pIds;
    s32 j;
    sP2Poly *pP;

    ColX_ResetNodeList(pNodeList);
    ColX_BuildResidentNodes(pNode, pMin, pMax, pNodeList);

    ColX_ResetPolyList(pPolyList);

    i = pNodeList->num;

    while (i-- != 0) {
        pNode2 = ppNode[i];
        pIds = &pIdsRoot[pNode2->data.offset];
        j = pNode2->data.numIds;

        while (j-- != 0) {
            pP = &pPolys[*pIds++];
            UASSERT(1157, pP);

            v1.x = pP->min.x - max.x;
            v1.y = pP->min.y - max.y;
            v1.z = pP->min.z - max.z;
            v2.x = min.x - pP->max.x;
            v2.z = min.z - pP->max.z;

            if (min.y > pP->max.y) {
                break;
            }

            if (*(s32 *) &v1.x & 0x80000000 & *(s32 *) &v1.y & *(s32 *) &v1.z & *(s32 *) &v2.x & *(s32 *) &v2.z) {
                pPolyList->ppPoly[pPolyList->num++] = pP;
                UASSERT(1180, pPolyList->num<=pPolyList->maxNum);
            }
        }
    }

    return pPolyList->num;
}

/*
================
ColX_PointDistanceToPlane
================
*/
f32 ColX_PointDistanceToPlane(sVec3 *pPoint, sP2Poly *pPoly)
{
    return Vec3_Dot(&pPoly->n, pPoint) + pPoly->d;
}

/*
================
ColX_RayPolyPOP
================
*/
s32 ColX_RayPolyPOP(sP2Ray *pR, sP2Poly *pP, sVec3 *pPoi, f32 *t)
{
    sVec3 *pV = &gpOctTree->pVerts[pP->vId[0]];
    f32 s = Vec3_Dot(&pR->dir, &pP->n);
    f32 t2;

    if (s >= 0.0f) {
        return 0;
    }

    t2 = (pV->x - pR->s.x) * pP->n.x + (pV->y - pR->s.y) * pP->n.y + (pV->z - pR->s.z) * pP->n.z;

    if (t2 > 0.0f || t2 <= s) {
        return 0;
    }

    UASSERT(1208, s);
    t2 /= s;
    UASSERT(1210, t2>=0.0f);
    pPoi->x = pR->dir.x * t2 + pR->s.x;
    pPoi->y = pR->dir.y * t2 + pR->s.y;
    pPoi->z = pR->dir.z * t2 + pR->s.z;

    if (ColX_PointInPoly(pPoi, pP)) {
        *t = t2;
        return 1;
    }

    return 2;
}

/*
================
ColX_ClosestPointOnLine
================
*/
void ColX_ClosestPointOnLine(sVec3 *pP, sVec3 *pS, sVec3 *pE, sVec3 *pClosest)
{
    sVec3 c;
    sVec3 d;
    f32 t;
    f32 l;

    Vec3_Sub(&c, pP, pS);
    Vec3_Sub(&d, pE, pS);
    l = Vec3_Len(&d);
    Vec3_Scale(&d, 1.0f / l);

    t = Vec3_Dot(&d, &c);

    if (t < 0.0f) {
        *pClosest = *pS;
    } else {
        if (t > l) {
            *pClosest = *pE;
        } else {
            Vec3_Scale(&d, t);
            Vec3_Add(pClosest, pS, &d);
        }
    }
}

/*
================
ColX_Closest4
================
*/
void ColX_Closest4(sVec3 *pP, sVec3 *pSource, sVec3 *pClosest)
{
    sVec3 t;
    f32 len;
    f32 cLen;
    s32 closest = 0;

    Vec3_Sub(&t, pSource, pP);
    cLen = Vec3_LenSquared(&t);

    Vec3_Sub(&t, pSource, &pP[1]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 1;
    }

    Vec3_Sub(&t, pSource, &pP[2]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 2;
    }

    Vec3_Sub(&t, pSource, &pP[3]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 3;
    }

    *pClosest = pP[closest];
}

/*
================
ColX_Closest3
================
*/
void ColX_Closest3(sVec3 *pP, sVec3 *pSource, sVec3 *pClosest)
{
    sVec3 t;
    f32 len;
    f32 cLen;
    s32 closest = 0;

    Vec3_Sub(&t, pSource, pP);
    cLen = Vec3_LenSquared(&t);

    Vec3_Sub(&t, pSource, &pP[1]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 1;
    }

    Vec3_Sub(&t, pSource, &pP[2]);
    len = Vec3_LenSquared(&t);
    if (len < cLen) {
        cLen = len;
        closest = 2;
    }

    *pClosest = pP[closest];
}

/*
================
ColX_SphereSphereCollide
================
*/
bool ColX_SphereSphereCollide(sP2Sphere *pA, sP2Sphere *pB, f32 *t)
{
    sVec3 d;
    f32 rS = pA->r + pB->r;
    sVec3 velA;
    f32 dist;
    f32 rDiff;
    f32 rA;
    f32 rB;
    f32 t2;

    rS *= rS;

    Vec3_Sub(&d, (sVec3 *) pA, (sVec3 *) pB);

    dist = Vec3_Dot(&d, &d);
    rDiff = dist - rS;

    if (rDiff < 0.0f) {
        *t = 0.0f;
        return true;
    }

    Vec3_Sub(&velA, &pA->v, &pB->v);

    if (velA.x == 0.0f && velA.y == 0.0f && velA.z == 0.0f) {
        return false;
    }

    rA = Vec3_Dot(&velA, &velA);
    rB = Vec3_Dot(&velA, &d) * -2.0f;

    d.x = rB * rB - rA * 4.0f * rDiff;
    if (d.x < 0.0f) {
        return false;
    }
    d.x = Math_Sqrt(d.x);

    rA = 0.5f / rA;
    t2 = (rB + d.x) * rA;
    rA *= rB - d.x;

    if (t2 > 0.0f && t2 <= 1.0f) {
        if (rA > 0.0f && rA <= t2) {
            *t = rA;
            return 2;
        } else {
            *t = t2;
            return 2;
        }
    } else {
        if (rA > 0.0f && rA <= 1.0f) {
            *t = rA;
            return 2;
        }
    }
    return false;
}

/*
================
ColX_ClosestPointOnPoly
================
*/
void ColX_ClosestPointOnPoly(sP2Poly *pP, sVec3 *pClosest, sVec3 *pSource)
{
    sVec3 p[4];
    sVec3 *pVerts = gpOctTree->pVerts;
    sVec3 *pV[4] = {
        &pVerts[pP->vId[0]], &pVerts[pP->vId[1]], &pVerts[pP->vId[2]], &pVerts[pP->vId[3]]
    };

    ColX_ClosestPointOnLine(pSource, pV[1], pV[0], p);
    ColX_ClosestPointOnLine(pSource, pV[2], pV[1], &p[1]);

    if (ColX_PolyIsQuad(pP)) {
        ColX_ClosestPointOnLine(pSource, pV[3], pV[2], &p[2]);
        ColX_ClosestPointOnLine(pSource, pV[0], pV[3], &p[3]);

        ColX_Closest4(p, pSource, pClosest);
    } else {
        ColX_ClosestPointOnLine(pSource, pV[0], pV[2], &p[2]);

        ColX_Closest3(p, pSource, pClosest);
    }
}

/*
================
ColX_RaySphereCollide
================
*/
bool ColX_RaySphereCollide(sP2Ray *pR, sP2Sphere *pS, f32 *pT)
{
    sVec3 dir;
    sVec3 dir2;
    float v;
    float d;
    float len;
    float t;

    Vec3_Sub(&dir, &pR->e, (sVec3 *) pR);
    len = Vec3_Len(&dir);
    if (len == 0.0f) {
        return false;
    }
    Vec3_Scale(&dir, 1.0f / len);

    Vec3_Sub(&dir2, (sVec3 *) pS, (sVec3 *) pR);

    v = Vec3_Dot(&dir2, &dir);

    d = pS->r * pS->r - (Vec3_LenSquared(&dir2) - v * v);
    if (d < 0.0f) {
        return false;
    }

    t = (v - sqrtf(d)) / len;
    if (t < 0.0f) {
        t = 0.0f;
    }
    *pT = t;
    return 2;
}

/*
================
ColX_SpherePolyCollide
================
*/
bool ColX_SpherePolyCollide(sP2Sphere *pS, sP2Poly *pP, f32 *pT)
{
    sVec3 poi;
    sP2Ray r;
    s32 c;
    f32 pdtp = ColX_PointDistanceToPlane((sVec3 *) pS, pP);

    if (-pS->r < pdtp && pdtp < pS->r) {
        if (ColX_PointInPoly((sVec3 *) pS, pP)) {
            *pT = 0.0f;
            return true;
        }

        ColX_ClosestPointOnPoly(pP, &r.s, (sVec3 *) pS);
        Vec3_Sub(&r.e, &r.s, &pS->v);
        if (ColX_RaySphereCollide(&r, pS, pT)) {
            *pT = 0.0f;
            return true;
        } else {
            return false;
        }
    } else {
        r.s.x = pS->p.x - pP->n.x * pS->r;
        r.s.y = pS->p.y - pP->n.y * pS->r;
        r.s.z = pS->p.z - pP->n.z * pS->r;
    }

    Vec3_Add(&r.e, &r.s, &pS->v);
    r.dir = pS->v;

    c = ColX_RayPolyPOP(&r, pP, &poi, pT);

    if (c == 0) {
        return false;
    } else {
        if (c == 1) {
            return true;
        } else {
            UASSERT(1512, c == COLX_PIP_FAILED);

            ColX_ClosestPointOnPoly(pP, &r.s, &poi);
            Vec3_Sub(&r.e, &r.s, &pS->v);
            if (ColX_RaySphereCollide(&r, pS, pT)) {
                return true;
            } else {
                return false;
            }
        }
    }
}

/*
================
ColX_SphereCastWithPolyList
================
*/
bool ColX_SphereCastWithPolyList(sP2Sphere *pS, sPolyList *pList, f32 *pT, sP2Poly **pPoly)
{
    bool bCollided = false;
    float t;
    float origT;
    sVec3 origV;

    origT = 1.0f;
    origV = pS->v;

    while (pList->num-- != 0) {
        sP2Poly *pP = pList->ppPoly[pList->num];

        UASSERT(1541, pP);

        if (ColX_SpherePolyCollide(pS, pP, &t)) {
            *pPoly = pP;

            bCollided = true;

            origT *= t;

            Vec3_Scale(&pS->v, t);
        }
    }

    pS->v = origV;
    *pT = origT;
    return bCollided;
}

/*
================
ColX_SphereTestWithPolyList
================
*/
float ColX_SphereTestWithPolyList(sVec3 *pPos, float radius, sPolyList *pList, sP2Poly **ppPoly)
{
    sVec3 *pVerts = gpOctTree->pVerts;
    float t;
    float f;
    float r2;
    float penetration;
    sVec3 pos;
    int i;
    int n;

    penetration = 0.0f;

    *ppPoly = NULL;
    r2 = radius * radius;
    while (pList->num--) {
        sP2Poly *pP = pList->ppPoly[pList->num];

        UASSERT(1580, pP);

        t = Vec3_Dot(pPos, &pP->n) + pP->d;
        if (t <= -radius || t >= radius) {
            continue;
        }

        if (ColX_PointInPoly(pPos, pP)) {
            t = radius - t;
            if (t > penetration) {
                penetration = t;
                *ppPoly = pP;
            }
            continue;
        }

        n = pP->vId[0] == pP->vId[3] ? 3 : 4;
        for (i = 0; i < n; i++) {
            ColX_ClosestPointOnLine(pPos, &pVerts[pP->vId[i]], &pVerts[pP->vId[(i + 1) % n]], &pos);
            f = Vec3_SquareDistance(&pos, pPos);
            if (f > r2) {
                continue;
            }
            t = radius - sqrtf(f);
            if (t > penetration) {
                penetration = t;
                *ppPoly = pP;
            }
        }
    }
    return penetration;
}
