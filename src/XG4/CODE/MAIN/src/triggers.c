// triggers.c -- nothing of its own: only what its headers bring

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

sLevelViewer gLevelViewer;
u8 gAIDEBUG_BreakPoint;

/*
================
TriggerRayTest
================
*/
void TriggerRayTest(sTriggerTestResult *pRes, sIGETrigger *pTrigger, sVec3 *start, sVec3 *end)
{
    sColOBB obb;
    sColRay ray;

    switch (pTrigger->data & 0xF) {
    case 0:
    case 1:
        break;

        break;
    case 2:
        memcpy(&obb.axes, &pTrigger->mat, sizeof(obb.axes));
        memcpy(&obb.h, &pTrigger->extents, sizeof(obb.h));
        obb.h.z = 0.001f;
        Vec3_Copy(&obb.pos, (sVec3 *) &pTrigger->mat.Wx);

        Vec3_Copy(&ray.o, start);
        Vec3_Sub(&ray.n, end, start);
        if (Vec3_LenAcc(&ray.n) == 0.0f) {
            pRes->intersect = false;
            return;
        }
        pRes->intersect = Col_RayOBBIntersect(&ray, &obb, &pRes->tValue);
        break;
    default:
        UASSERT(109, 0);
    }
}
