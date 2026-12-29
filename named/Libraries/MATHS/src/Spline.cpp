#line 1 "X:/Dev/Libraries/MATHS/src/Spline.cpp"
// Spline.cpp -- evaluates a spline one cubic segment at a time.

#include "inc/vecmat.h"
#include "inc/bezier.h"
#include "inc/spline.h"

/*
================
SplineGetPos

Evaluates the position without requesting a tangent.
================
*/
bool SplineGetPos(sSpline *pSpline, sVec3 *pPosOut, float t)
{
    return SplineGetPosVel(pSpline, pPosOut, NULL, t);
}

/*
================
SplineGetPosVel

Converts t to a segment and a local parameter, then evaluates either or both outputs.
================
*/
bool SplineGetPosVel(sSpline *pSpline, sVec3 *pPosOut, sVec3 *pVelOut, float t)
{
    sVec3 curve[4];
    int knotA, knotB, knotRange;

    if (!pSpline || (!pPosOut && !pVelOut) || pSpline->numKnots < 2) {
        UASSERT(31, 0);
        return false;
    }

    knotRange = pSpline->numKnots - 1;
    if (pSpline->flags & SPLINE_CLOSED) {
        knotRange++;
        t -= floorf(t);
    }
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    t *= knotRange;
    knotA = (int) t;
    t -= knotA;
    knotB = knotA + 1;
    if (knotB == pSpline->numKnots) {
        knotB = 0;
    }

    curve[0] = pSpline->pKnot[knotA].pos;
    curve[1] = pSpline->pKnot[knotA].out;
    curve[2] = pSpline->pKnot[knotB].in;
    curve[3] = pSpline->pKnot[knotB].pos;

    if (pVelOut) {
        BCGetVertexVel(curve, pVelOut, t);
    }
    if (pPosOut) {
        BCGetVertex(curve, pPosOut, t);
    }
    return true;
}

/*
================
SplineAdvancePos

Estimates a parameter step from the tangent length and samples the new position.
================
*/
float SplineAdvancePos(sSpline *pSpline, sVec3 *pPosOut, float t, float distance)
{
    int knotRange;  // Set but never read in this version.
    sVec3 vel;
    float v, dt;

    SplineGetPosVel(pSpline, NULL, &vel, t);
    v = Vec3_Len(&vel);

    knotRange = pSpline->numKnots - 1;
    if (pSpline->flags & SPLINE_CLOSED) {
        dt = distance / (pSpline->numKnots * v);
    } else {
        dt = distance / (pSpline->numKnots * v - 1.0f);
    }

    t += dt;
    SplineGetPos(pSpline, pPosOut, t);
    return t;
}

/*
================
SplineGetKnotLength

Measures the cubic segment starting at knotA, wrapping on closed splines.
================
*/
float SplineGetKnotLength(sSpline *pSpline, int knotA)
{
    sVec3 curve[4];
    int knotB;

    knotB = knotA + 1;
    if ((pSpline->flags & SPLINE_CLOSED) && knotB == pSpline->numKnots) {
        knotB = 0;
    }
    if (knotB >= pSpline->numKnots) {
        return 0.0f;
    }

    curve[0] = pSpline->pKnot[knotA].pos;
    curve[1] = pSpline->pKnot[knotA].out;
    curve[2] = pSpline->pKnot[knotB].in;
    curve[3] = pSpline->pKnot[knotB].pos;

    return BCGetLength(curve);
}

/*
================
SplineGetLength

Sums the segment lengths and saves the result with a checksum of the spline data.
================
*/
float SplineGetLength(sSpline *pSpline)
{
    int knotNo, numKnots;
    float f;
    int __N_O_T_E__Temporary_SpeedUp_Hack_for_XG4__;  // Unused local in the original.
    static u32 lastCheckSum;
    static float lastResult;
    u32 checkSum;
    int i;

    checkSum = 0xBAD0BEEF;
    checkSum ^= (u32) pSpline;
    checkSum ^= pSpline->flags;
    checkSum ^= pSpline->numKnots;
    for (i = 0; i < pSpline->numKnots; i++) {
        // Include the bits of each coordinate in the checksum.
        checkSum ^= *(u32 *) &pSpline->pKnot[i].in.x;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].in.y;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].in.z;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].out.x;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].out.y;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].out.z;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].pos.x;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].pos.y;
        checkSum ^= *(u32 *) &pSpline->pKnot[i].pos.z;
    }
    if (lastCheckSum == checkSum) {
        return lastResult;
    }

    numKnots = pSpline->numKnots;
    if ((pSpline->flags & SPLINE_CLOSED) == 0) {
        numKnots--;
    }

    f = 0.0f;
    for (knotNo = 0; knotNo < numKnots; knotNo++) {
        f += SplineGetKnotLength(pSpline, knotNo);
    }

    lastCheckSum = checkSum;
    lastResult = f;
    return f;
}

/*
================
SplineGetKnotNoFromPos

Finds the nearest knot by squared distance, returning zero for an empty spline.
================
*/
s32 SplineGetKnotNoFromPos(sSpline *pSpline, sVec3 *pPosIn)
{
    sSplineKnot *pKnot;
    int knotNo, numKnots, knotAt = -1;
    float closest;
    float x = pPosIn->x;
    float y = pPosIn->y;
    float z = pPosIn->z;

    numKnots = pSpline->numKnots;
    pKnot = pSpline->pKnot;

    for (knotNo = 0; knotNo < numKnots; knotNo++) {
        float xd = pKnot->pos.x - x;
        float yd = pKnot->pos.y - y;
        float zd = pKnot->pos.z - z;
        float dist = xd * xd + yd * yd + zd * zd;

        if (knotAt == -1 || dist < closest) {
            knotAt = knotNo;
            closest = dist;
        }
        pKnot++;
    }

    if (knotAt == -1) {
        return 0;
    }
    return knotAt;
}

/*
================
SplinePosAt

Estimates the spline parameter from the nearest knot and its neighbors.
When requested, also returns the distance to that knot.
================
*/
f32 SplinePosAt(sSpline *pSpline, sVec3 *pPosIn, f32 *pDist)
{
    float t = 0.0f;
    float xd, yd, zd;
    float x = pPosIn->x;
    float y = pPosIn->y;
    float z = pPosIn->z;
    float dist_knot, dist_prev, dist_next;
    s32 knotNo = SplineGetKnotNoFromPos(pSpline, pPosIn);
    sSplineKnot *pKnot = pSpline->pKnot + knotNo;
    sSplineKnot *pKnotPrev, *pKnotNext;
    int numKnots = pSpline->numKnots;

    if (pSpline->flags & SPLINE_CLOSED) {
        pKnotPrev = knotNo > 0 ? pKnot - 1 : &pSpline->pKnot[numKnots] - 1;
        pKnotNext = knotNo < numKnots - 1 ? pKnot + 1 : pSpline->pKnot;
        numKnots++;
    } else {
        pKnotPrev = knotNo > 0 ? pKnot - 1 : NULL;
        pKnotNext = knotNo < numKnots - 1 ? pKnot + 1 : NULL;
    }

    if (!pKnotPrev && !pKnotNext && !pDist) {
        return (float) knotNo / (numKnots - 1);
    }

    xd = pKnot->pos.x - x;
    yd = pKnot->pos.y - y;
    zd = pKnot->pos.z - z;
    dist_knot = sqrtf(xd * xd + yd * yd + zd * zd);

    if (pDist) {
        *pDist = dist_knot;
    }
    if (!pKnotPrev && !pKnotNext) {
        return (float) knotNo / (numKnots - 1);
    }

    if (pKnotPrev) {
        xd = pKnotPrev->pos.x - x;
        yd = pKnotPrev->pos.y - y;
        zd = pKnotPrev->pos.z - z;
        dist_prev = sqrtf(xd * xd + yd * yd + zd * zd);
    }
    if (pKnotNext) {
        xd = pKnotNext->pos.x - x;
        yd = pKnotNext->pos.y - y;
        zd = pKnotNext->pos.z - z;
        dist_next = sqrtf(xd * xd + yd * yd + zd * zd);
    }

    if (!pKnotPrev) {
        xd = pKnotNext->pos.x - pKnot->pos.x;
        yd = pKnotNext->pos.y - pKnot->pos.y;
        zd = pKnotNext->pos.z - pKnot->pos.z;
        if (dist_next * dist_next > xd * xd + yd * yd + zd * zd) {
            return 0.0f;
        }
    }
    if (!pKnotNext) {
        xd = pKnotPrev->pos.x - pKnot->pos.x;
        yd = pKnotPrev->pos.y - pKnot->pos.y;
        zd = pKnotPrev->pos.z - pKnot->pos.z;
        if (dist_prev * dist_prev > xd * xd + yd * yd + zd * zd) {
            return 1.0f;
        }
    }

    // BUG: At the last knot of an open spline, dist_next can be uninitialized.
    if (!pKnotPrev || dist_next < dist_prev) {
        t = knotNo + dist_knot / (dist_knot + dist_next);
    } else {
        t = knotNo - dist_knot / (dist_knot + dist_prev);
    }

    t /= numKnots - 1;
    if (pSpline->flags & SPLINE_CLOSED) {
        if (t < 0.0f) {
            t += 1.0f;
        } else if (t > 1.0f) {
            t -= 1.0f;
        }
    } else {
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
    }
    return t;
}
