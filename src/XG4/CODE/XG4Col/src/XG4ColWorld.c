// XG4ColWorld.c -- the game's side of the track collision: ray, sphere and sweep tests, and a display of the polygons

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

/*
================
XG4ColBCRInit
================
*/
void *XG4ColBCRInit(void *pBCR)
{
    gpOctTree = pBCR;
    if (!gpOctTree) {
        return NULL;
    }
    ColX_PointersFixup(gpOctTree, (int) pBCR + 40);
    return pBCR;
}

/*
================
XG4ColLevelInit
================
*/
bool XG4ColLevelInit(void)
{
    ColX_AllocNodeList(&gSphereNodeList, 128);
    ColX_AllocPolyList(&gSpherePolyList, 1024);
    ColX_AllocPolyList(&gSpherePolyList2, 1024);
    return true;
}

/*
================
XG4ColLevelTerm
================
*/
bool XG4ColLevelTerm(void)
{
    ColX_FreePolyList(&gSpherePolyList2);
    ColX_FreePolyList(&gSpherePolyList);
    ColX_FreeNodeList(&gSphereNodeList);
    return true;
}

/*
================
XG4ColRayCast
================
*/
bool XG4ColRayCast(sVec3 *pRayStart, sVec3 *pRayEnd, sVec3 *pPoi, sVec3 *pNorm, int *pMtlId)
{
    static int recursion = 0;
    sP2Poly *poly;
    sP2Ray ray;

    if (!gpOctTree) {
        return false;
    }
    if (recursion >= 9) {
        recursion--;
        return false;
    }

    recursion++;

    ray.s = *pRayStart;
    ray.e = *pRayEnd;

    poly = ColX_FoolProofRayCast(&ray, gpOctTree->pNodes);

    if (poly) {
        sVec3 shorterEnd;
        bool b;

        Vec3_Sub(&shorterEnd, &ray.e, pRayStart);
        Vec3_Scale(&shorterEnd, 0.98f);
        Vec3_AddEq(&shorterEnd, pRayStart);

        b = XG4ColRayCast(pRayStart, &shorterEnd, pPoi, pNorm, pMtlId);
        if (b) {
            recursion--;
            return true;
        }

        if (pPoi) {
            *pPoi = ray.e;
        }
        if (pNorm) {
            *pNorm = poly->n;
        }
        if (pMtlId) {
            *pMtlId = poly->mat;
        }
    } else {
        if (pMtlId) {
            *pMtlId = 0;
        }
    }
    recursion--;
    return poly != NULL;
}

/*
================
XG4ColSphereTest
================
*/
float XG4ColSphereTest(sVec3 *pPos, float radius, sVec3 *pNorm, int *pMtlId)
{
    sVec3 min;
    sVec3 max;
    float t;
    sP2Poly *pPoly;

    if (!gpOctTree) {
        return 0.0f;
    }

    min.x = pPos->x - radius;
    min.y = pPos->y - radius;
    min.z = pPos->z - radius;
    max.x = pPos->x + radius;
    max.y = pPos->y + radius;
    max.z = pPos->z + radius;

    ColX_BuildApproxResidentPolys(&gSpherePolyList, &gSphereNodeList, &min, &max, gpOctTree->pNodes);

    t = ColX_SphereTestWithPolyList(pPos, radius, &gSpherePolyList, &pPoly);
    if (t > 0.0f) {
        if (pMtlId) {
            *pMtlId = pPoly->mat;
        }
        if (pNorm) {
            *pNorm = pPoly->n;
        }
        return t;
    }
    return 0.0f;
}

/*
================
XG4ColSphereCast
================
*/
float XG4ColSphereCast(sXG4ColSphere *pSphere, sVec3 *pNorm, int *pMtlId)
{
    sP2Sphere sphere;
    sVec3 min;
    sVec3 max;
    float t;
    sP2Poly *pPoly;

    if (!gpOctTree) {
        return 0.0f;
    }

    min.x = pSphere->pos.x < pSphere->pos.x + pSphere->vel.x ? pSphere->pos.x - pSphere->radius
            : pSphere->pos.x + pSphere->vel.x - pSphere->radius;
    min.y = pSphere->pos.y < pSphere->pos.y + pSphere->vel.y ? pSphere->pos.y - pSphere->radius
            : pSphere->pos.y + pSphere->vel.y - pSphere->radius;
    min.z = pSphere->pos.z < pSphere->pos.z + pSphere->vel.z ? pSphere->pos.z - pSphere->radius
            : pSphere->pos.z + pSphere->vel.z - pSphere->radius;
    max.x = pSphere->pos.x > pSphere->pos.x + pSphere->vel.x ? pSphere->pos.x + pSphere->radius
            : pSphere->pos.x + pSphere->vel.x + pSphere->radius;
    max.y = pSphere->pos.y > pSphere->pos.y + pSphere->vel.y ? pSphere->pos.y + pSphere->radius
            : pSphere->pos.y + pSphere->vel.y + pSphere->radius;
    max.z = pSphere->pos.z > pSphere->pos.z + pSphere->vel.z ? pSphere->pos.z + pSphere->radius
            : pSphere->pos.z + pSphere->vel.z + pSphere->radius;

    ColX_BuildApproxResidentPolys(&gSpherePolyList, &gSphereNodeList, &min, &max, gpOctTree->pNodes);

    sphere.p = pSphere->pos;
    sphere.v = pSphere->vel;
    sphere.r = pSphere->radius;

    if (ColX_SphereCastWithPolyList(&sphere, &gSpherePolyList, &t, &pPoly)) {
        if (pMtlId) {
            *pMtlId = pPoly->mat;
        }
        if (pNorm) {
            *pNorm = pPoly->n;
        }
        UASSERT(204, t>=0.0f);
        return t;
    }
    if (pMtlId) {
        *pMtlId = 0;
    }
    return -1.0f;
}

/*
================
XG4ColMultiSphereCast
================
*/
int XG4ColMultiSphereCast(sXG4ColSphere *pSphere, int nSpheres, sVec3 *pNorm, int *pMtlId)
{
    sP2Poly *pPoly;
    sP2Poly *pNearestPoly;
    sVec3 min;
    sVec3 max;
    float t;
    float minT;
    int i;
    int collidingSphere;

    if (!gpOctTree) {
        return -1;
    }

    Vec3_Set(&min, 3.402823466e+38f, 3.402823466e+38f,
            3.402823466e+38f);
    Vec3_Set(&max, -3.402823466e+38f, -3.402823466e+38f,
            -3.402823466e+38f);
    for (i = 0; i < nSpheres; i++) {
        if (pSphere[i].pos.x - pSphere->radius < min.x) {
            min.x = pSphere[i].pos.x - pSphere->radius;
        }
        if (pSphere[i].pos.y - pSphere->radius < min.y) {
            min.y = pSphere[i].pos.y - pSphere->radius;
        }
        if (pSphere[i].pos.z - pSphere->radius < min.z) {
            min.z = pSphere[i].pos.z - pSphere->radius;
        }
        if (pSphere[i].pos.x + pSphere->radius > max.x) {
            max.x = pSphere[i].pos.x + pSphere->radius;
        }
        if (pSphere[i].pos.y + pSphere->radius > max.y) {
            max.y = pSphere[i].pos.y + pSphere->radius;
        }
        if (pSphere[i].pos.z + pSphere->radius > max.z) {
            max.z = pSphere[i].pos.z + pSphere->radius;
        }
    }
    min.x = min.x + pSphere->vel.x > min.x ? min.x : min.x + pSphere->vel.x;
    min.y = min.y + pSphere->vel.y > min.y ? min.y : min.y + pSphere->vel.y;
    min.z = min.z + pSphere->vel.z > min.z ? min.z : min.z + pSphere->vel.z;
    max.x = max.x + pSphere->vel.x < max.x ? max.x : max.x + pSphere->vel.x;
    max.y = max.y + pSphere->vel.y < max.y ? max.y : max.y + pSphere->vel.y;
    max.z = max.z + pSphere->vel.z < max.z ? max.z : max.z + pSphere->vel.z;

    ColX_BuildApproxResidentPolys(&gSpherePolyList, &gSphereNodeList, &min, &max, gpOctTree->pNodes);

    minT = 3.402823466e+38f;
    pNearestPoly = NULL;
    for (i = 0; i < nSpheres; i++) {
        min.x = pSphere[i].pos.x < pSphere[i].pos.x + pSphere->vel.x ? pSphere[i].pos.x - pSphere->radius
                : pSphere[i].pos.x + pSphere->vel.x - pSphere->radius;
        min.y = pSphere[i].pos.y < pSphere[i].pos.y + pSphere->vel.y ? pSphere[i].pos.y - pSphere->radius
                : pSphere[i].pos.y + pSphere->vel.y - pSphere->radius;
        min.z = pSphere[i].pos.z < pSphere[i].pos.z + pSphere->vel.z ? pSphere[i].pos.z - pSphere->radius
                : pSphere[i].pos.z + pSphere->vel.z - pSphere->radius;
        max.x = pSphere[i].pos.x > pSphere[i].pos.x + pSphere->vel.x ? pSphere[i].pos.x + pSphere->radius
                : pSphere[i].pos.x + pSphere->vel.x + pSphere->radius;
        max.y = pSphere[i].pos.y > pSphere[i].pos.y + pSphere->vel.y ? pSphere[i].pos.y + pSphere->radius
                : pSphere[i].pos.y + pSphere->vel.y + pSphere->radius;
        max.z = pSphere[i].pos.z > pSphere[i].pos.z + pSphere->vel.z ? pSphere[i].pos.z + pSphere->radius
                : pSphere[i].pos.z + pSphere->vel.z + pSphere->radius;

        ColX_BuildApproxResidentPolysFromList(&gSpherePolyList, &gSpherePolyList2, &min, &max);
        UASSERT(266, 1 /* a test that is always true: its text is not in the executable */);

        if (ColX_SphereCastWithPolyList((sP2Sphere *) &pSphere[i], &gSpherePolyList2, &t, &pPoly)) {
            if (t < minT) {
                minT = t;
                pNearestPoly = pPoly;
                collidingSphere = i;
            }
        }
    }

    if (!pNearestPoly) {
        if (pMtlId) {
            *pMtlId = 0;
        }
        return -1;
    }

    if (pNorm) {
        *pNorm = pNearestPoly->n;
    }
    if (pMtlId) {
        *pMtlId = pNearestPoly->mat;
    }
    return collidingSphere;
}

/*
================
XG4ColPolyRender
================
*/
static void XG4ColPolyRender(sP2Poly *pPoly, sVec3 *pCamPos)
{
    static unsigned char red[] = { 0, 32, 0, 255, 255 };
    static unsigned char green[] = { 0, 192, 192, 0, 150 };
    static unsigned char blue[] = { 0, 0, 255, 64, 0 };
    int r;
    int g;
    int b;
    sVec3 *pVertList;
    sVec3 v[4];
    sVec3 p;
    int i;
    int j;
    int n;
    int c;

    pVertList = gpOctTree->pVerts;
    c = pPoly->mat;
    UASSERT(312, c>0 && c<sizeof(red));
    r = red[c];
    g = green[c];
    b = blue[c];

    n = pPoly->vId[0] == pPoly->vId[3] ? 3 : 4;
    for (i = 0; i < n; i++) {
        v[i] = pVertList[pPoly->vId[i]];
    }

    XBegin(X_LINES);

    Vec3_Set(&p, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < n; i++) {
        j = (i + 1) % n;
        XColor((unsigned char) r, (unsigned char) g, (unsigned char) b, 255);
        XVertex(v[i].x, v[i].y, v[i].z);
        XColor((unsigned char) r, (unsigned char) g, (unsigned char) b, 255);
        XVertex(v[j].x, v[j].y, v[j].z);
        Vec3_AddEq(&p, &v[i]);
    }

    if (0) {
        Vec3_Scale(&p, 1.0f / n);
        XColor((unsigned char) r, (unsigned char) g, (unsigned char) b, 255);
        XVertex(p.x, p.y, p.z);
        Vec3_AddEq(&p, &pPoly->n);
        XColor(255, 255, 255, 255);
        XVertex(p.x, p.y, p.z);
    }

    XEnd();

    r = red[c] * 2 / 3;
    g = green[c] * 2 / 3;
    b = blue[c] * 2 / 3;

    XBegin(X_TRIANGLE_STRIP);
    for (i = 0; i < n; i++) {
        if (i == 2 && n == 4) {
            XColor((unsigned char) r, (unsigned char) g, (unsigned char) b, 255);
            XVertex(v[3].x, v[3].y, v[3].z);
        }
        XColor((unsigned char) r, (unsigned char) g, (unsigned char) b, 255);
        XVertex(v[i].x, v[i].y, v[i].z);
    }
    XEnd();
}

/*
================
XG4ColDEBUGDrawColPolys
================
*/
void XG4ColDEBUGDrawColPolys(sVec3 *pPos)
{
    sVec3 *pVertList;
    sVec3 vec;
    sP2Poly *pPoly;
    int polyNo;
    int numPolys;
    sOTNode *pNode;
    s32 *pPolyId;
    float f;

    if (!(gpOctTree && gXG4ColVar.bDebugInfo)) {
        return;
    }
    pVertList = gpOctTree->pVerts;

    if (gXG4ColVar.bDebugRenderAll || gXG4ColVar.bDebugRenderNode == false) {
        numPolys = gpOctTree->numPolys;

        for (polyNo = 0; polyNo < numPolys; polyNo++) {
            pPoly = &gpOctTree->pPoly[polyNo];
            if (gXG4ColVar.bDebugRenderAll == false) {
                Vec3_Sub(&vec, &pVertList[pPoly->vId[0]], pPos);
                f = Vec3_Len(&vec);
                if (f > 1300.0f) {
                    continue;
                }
                if (f > 50.0f) {
                    Vec3_Sub(&vec, &pVertList[pPoly->vId[1]], pPos);
                    if (Vec3_Len(&vec) > 50.0f) {
                        Vec3_Sub(&vec, &pVertList[pPoly->vId[2]], pPos);
                        if (Vec3_Len(&vec) > 50.0f) {
                            continue;
                        }
                    }
                }
            }
            XG4ColPolyRender(pPoly, pPos);
        }
        return;
    }

    pNode = ColX_FindLeaf(pPos, gpOctTree->pNodes);

    if (pNode) {
        numPolys = pNode->data.numIds;
        pPolyId = &gpOctTree->pIds[pNode->data.offset];

        for (polyNo = 0; polyNo < numPolys; polyNo++) {
            pPoly = &gpOctTree->pPoly[pPolyId[polyNo]];
            XG4ColPolyRender(pPoly, pPos);
        }
    }
}

/*
================
XG4ColSphereSpherePredict
================
*/
bool XG4ColSphereSpherePredict(sXG4ColSphere *pSphereA, sXG4ColSphere *pSphereB, float *pT)
{
    return ColX_SphereSphereCollide((sP2Sphere *) pSphereA, (sP2Sphere *) pSphereB, pT);
}

sXG4ColClass gXG4ColVar;
