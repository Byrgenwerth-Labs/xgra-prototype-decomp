// plane.c -- makes a plane from a normal and a distance, a point, or a triangle

#include "common.h"
#include "vecmat.h"

/*
================
PlaneSet
================
*/
void PlaneSet(sPlane *pPlane, sVec3 *pNormal, f32 dist)
{
    Vec3_Copy((sVec3 *) pPlane, pNormal);
    pPlane->d = dist;
}

/*
================
PlanePointSet
================
*/
void PlanePointSet(sPlane *pPlane, sVec3 *pNormal, sVec3 *pPoint)
{
    Vec3_Copy((sVec3 *) pPlane, pNormal);
    pPlane->d = -Vec3_Dot(pNormal, pPoint);
}

/*
================
PlaneTriSet
================
*/
void PlaneTriSet(sPlane *pPlane, sVec3 *pP1, sVec3 *pP2, sVec3 *pP3)
{
    sVec3 v0;
    sVec3 v1;

    Vec3_Sub(&v0, pP2, pP1);
    Vec3_Sub(&v1, pP3, pP1);
    Vec3_Cross((sVec3 *) pPlane, &v0, &v1);
    Vec3_Normalise((sVec3 *) pPlane);
    pPlane->d = -Vec3_Dot((sVec3 *) pPlane, pP1);
}
