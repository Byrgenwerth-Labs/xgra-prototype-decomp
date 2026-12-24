// XAI.c -- the computer's riders: follow the track's splines, choose lines, boost, overtake and fire

#include "common.h"
#include "utility.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "xai.h"

f32 AIDEBUG_BIKE_SIZE = 1.5f;

f32 gSPLINE_FRAC_SHIFT_NORMAL = 45.0f;

f32 gBIKE_RIDERSTYLE_NORMAL = 100.0f;

f32 gSPLINE_FRAC_SHIFT_FORK = 120.0f;

f32 gBIKE_RIDERSTYLE_FORK = 30.0f;

u32 gAIDEBUG_TIMER[10] = { 0 };

u16 gNumberOfSplines = 0;

sSpline *gSplineList[5] = { NULL };

/*
================
XAIInit
================
*/
void XAIInit(void)
{
    gAIVar.pAINodes = NULL;
    gAIVar.aiGameStatus = 0;

    gAIVar.bAIActive = true;

    Mat33_SetIdentity(&gAIVar.matI);
    gAIVar.pos000.x = 0.0f;
    gAIVar.pos000.y = 0.0f;
    gAIVar.pos000.z = 0.0f;

    gXG4CameraVar.debugFlags.bFollowSplineBikes = false;
}

/*
================
XAITerm
================
*/
void XAITerm(void)
{
}

/*
================
XAIDebugCreateSplinesList
================
*/
void XAIDebugCreateSplinesList(void)
{
    sSpline **pSpline = NULL;
    int i;
    u32 index;
    u8 newSpline;

    for (i = 0; gAIVar.pAINodes->numberOfNodes > i; i++) {
        sAINode *pNode = gAIVar.pAINodes->pAINodeList[i];

        pSpline = (sSpline **) &pNode->pLinkList[pNode->numberOfLinks];

        UASSERT(4306, pSpline);

        index = 0;
        newSpline = 1;

        while (gSplineList[index]) {
            if (gSplineList[index] == *pSpline) {
                newSpline = 0;
                break;
            }
            index++;
        }
        if (newSpline) {
            gSplineList[index] = *pSpline;
            gNumberOfSplines++;
        }
    }
}

/*
================
XAINodeGetSplineAndKnotPointersFromNode
================
*/
void XAINodeGetSplineAndKnotPointersFromNode(void)
{
}

bool gXAI_FIRSTPASS = true;

/*
================
XAIRaceInit
================
*/
void XAIRaceInit(void)
{
    u16 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sRaceInfo *pRaceInfo;    // unused as well

    if (gLevelVar.pLevelRes->pAINodes) {
        if (!(gAIVar.aiGameStatus & 1)) {
            int i;
            sLevel *pLevelRes;
            bool bKeep;

            gAIVar.aiGameStatus |= 1;

            pLevelRes = gLevelVar.pLevelRes;
            gAIVar.pAINodes = pLevelRes->pAINodes;

            gAIVar.aiSecondCount = 0;

            gAIVar.pStartNode = XAINodeGetFlaggedNode(1);
            gAIVar.pEndNode = XAINodeGetFlaggedNode(2);

            UASSERT(4408, gAIVar.pStartNode);

            UASSERT(4410, gAIVar.pEndNode);

            gAIVar.trackLength = gAIVar.pStartNode->distanceToEnd;

            bKeep = gRandomVar.bLock;
            gRandomVar.bLock = true;

            XAIDebugCreateSplinesList();

            for (i = 0; i < CycleGetNumCycles(); i++) {
                f32 fraction;    // unused in the original as well: the debug info and the stack frame have it
                sAIBikeDetails *pBikeDetails;

                pBikeDetails = &gAIVar.raceAIBikeDetails[i];

                if (gXAI_FIRSTPASS == false) {
                    if (i == 1) {
                        gSPLINE_FRAC_SHIFT_NORMAL = pBikeDetails->SplineFracShift1;
                        gSPLINE_FRAC_SHIFT_FORK = pBikeDetails->SplineFracShift2;
                        gBIKE_RIDERSTYLE_NORMAL = pBikeDetails->RiderStyle_Steer1;
                        gBIKE_RIDERSTYLE_FORK = pBikeDetails->RiderStyle_Steer2;
                    }
                }

                XAIClearBikeDetail(&gAIVar.raceAIBikeDetails[i], i);
                XAISetBikeStartData(i);
                XAIRoutePlan(i);
            }

            gXAI_FIRSTPASS = false;

            gXAI_FIRSTPASS = false;

            gAIVar.raceAIBikeDetails[0].bikeFlags = 0;

            gRandomVar.bLock = bKeep;
        }

        XAINodeGetSplineAndKnotPointersFromNode();
    } else {
        // nothing under this test in the release
    }

    XAIInitILTs();
}

/*
================
XAIRaceTerm
================
*/
void XAIRaceTerm(void)
{
    gAIVar.pAINodes = NULL;
}

/*
================
XAI_CollectTurboBoost
================
*/
void XAI_CollectTurboBoost(int cycleNo)
{
    sAIBikeDetails *pBikeDetails = &gAIVar.raceAIBikeDetails[cycleNo];
    int random;

    random = RandomDEBUGGet(__FILE__, 4500);
    pBikeDetails->turboRandomDelay = (random >> 10) & 0xFF;
    pBikeDetails->turboCounter = 255;
}

/*
================
XAI_TurboStart
================
*/
void XAI_TurboStart(int cycleNo)
{
    sAIBikeDetails *pBikeDetails = &gAIVar.raceAIBikeDetails[cycleNo];
    int random;
    f32 fcycle;

    fcycle = cycleNo;

    random = RandomDEBUGGet(__FILE__, 4515);
    pBikeDetails->turboRandomDelay = (random >> 10) & 0xFF;
    pBikeDetails->turboStartFlag = 1;

    pBikeDetails->turboCounter = (255.0f / fcycle * (16.0f - fcycle));
}

f32 XAI_BIKE_TURBO_DECREASE_SPEED = 0.01f;

f32 XAI_BIKE_TURBO_INCREASE_SPEED = 0.1f;

f32 XAI_BIKE_TURBO_OFF_SPEED = 0.00125f;

f32 gXAI_TURBO_BOOST = 0.75f;

f32 gXAI_TURBO_NOBOOST = 0.5f;

/*
================
XAI_UpdateTurboBoost
================
*/
void XAI_UpdateTurboBoost(int cycleNo)
{
    sAIBikeDetails *pBikeDetails = &gAIVar.raceAIBikeDetails[cycleNo];
    f32 targetSpeed;

    if (pBikeDetails->turboRandomDelay) {
        pBikeDetails->turboRandomDelay--;
    } else {
        if (pBikeDetails->turboStartFlag) {
            sCycle *pCycle = CycleGetCycle(cycleNo);

            if (pBikeDetails->turboCounter) {
                pBikeDetails->bikeFlags &= 0xFFFFFFFE;

                pBikeDetails->turboCounter--;

                targetSpeed = pBikeDetails->targetSpeed;

                if (pBikeDetails->currentSpeed + XAI_BIKE_TURBO_INCREASE_SPEED <= targetSpeed) {
                    pBikeDetails->currentSpeed += XAI_BIKE_TURBO_INCREASE_SPEED;
                }
            } else {
                pBikeDetails->turboCounter = 0;

                pCycle->input.thrust = 0;

                targetSpeed = pBikeDetails->targetSpeed * gXAI_TURBO_NOBOOST;

                if (pBikeDetails->currentSpeed - XAI_BIKE_TURBO_DECREASE_SPEED >= targetSpeed) {
                    pBikeDetails->currentSpeed -= XAI_BIKE_TURBO_DECREASE_SPEED;
                } else {
                    pBikeDetails->turboStartFlag = 0;
                    pBikeDetails->bikeFlags = 16;
                }
            }

            return;
            return;
        }
    }
}

int gSTARTTIME_SCALER = 10;

f32 MIN_ACCELERATION = 0.001f;

s8 XAI_DEBUG_STEER = 0;

f32 XAI_DEBUG_THRUST = 127.0f;

/*
================
XAIPlayerUpdateAIInput
================
*/
void XAIPlayerUpdateAIInput(sPlayer *pPlayer)
{
    sCycle *pCycle;
    sAIBikeDetails *pBikeDetails = &gAIVar.raceAIBikeDetails[pPlayer->cycleNo];
    f32 targetSpeed;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    pCycle = CycleGetCycle(pPlayer->cycleNo);

    if (gAIDEBUG_BreakPoint) {
        return;
    }

    if (pCycle->physics.controlMode == PHYSICS_CONTROL_OFF) {
        if (pPlayer->cycleNo == 0) {
            if (pBikeDetails->currentSpeed + XAI_BIKE_TURBO_OFF_SPEED <= pBikeDetails->targetSpeed) {
                pBikeDetails->currentSpeed += XAI_BIKE_TURBO_OFF_SPEED;
            }
            return;
        }
        {
            f32 accel;

            accel = 2.0f - pPlayer->cycleNo * 2.0f / 4.0f;

            accel *= XAI_BIKE_TURBO_OFF_SPEED;

            if (accel < MIN_ACCELERATION) {
                accel = MIN_ACCELERATION;
            }
            if (pBikeDetails->currentSpeed + accel <= pBikeDetails->targetSpeed) {
                pBikeDetails->currentSpeed += accel;
            }
        }
        return;
    }
}

/*
================
XAIGameloopUpdate
================
*/
void XAIGameloopUpdate(u32 timeDeltaUS)
{
    if (gAIVar.pAINodes) {
        switch (gGameVar.gameState) {
        case GAME_STATE_RACE:
            {
                int i;

                for (i = 0; i < (int) CycleGetNumCycles(); i++) {
                    sCycle *pCycle;

                    pCycle = CycleGetCycle(i);

                    switch (pCycle->pPlayer->inputType) {
                    case PLAYER_HUMAN:
                    case PLAYER_AI:
                        break;
                        break;
                    default:
                        UASSERT(4741, 1==0);
                    }
                    XAIUpdateRacePos();
                }
                return;
            }
        }
        UASSERT(4751, 1==0);
        return;
    }
}

/*
================
XAIGetGridPos
================
*/
sVec3 *XAIGetGridPos(int gridPos)
{
    sStartPos *pStartPos;
    sStartPosEntry *pStartPosEntry;

    pStartPos = gLevelVar.pLevelRes->pStartPos;

    if (pStartPos) {
        pStartPosEntry = (sStartPosEntry *) (pStartPos + 1);

        return &pStartPosEntry[gridPos].pos;
    } else {
        return &gAIVar.pos000;
    }
}

/*
================
XAIBike_CalcTrackNormal
================
*/
void XAIBike_CalcTrackNormal(sAIBikeDetails *pBikeDetails, sVec3 *bikepos)
{
    sVec3 up = { 0 };
    sVec3 poi = { 0 };
    sVec3 rayStart;
    sVec3 rayEnd;
    int mtlId;
    int normalflag;
    f32 normal_scaler;

    normalflag = 1;

    normal_scaler = 10.0f;

    Vec3_Copy(&rayStart, bikepos);
    Vec3_Copy(&rayEnd, bikepos);

    if (Vec3_Len(&pBikeDetails->track_normal) == 0.0f) {
        normalflag = 0;
    }

    if (normalflag) {
        Vec3_Copy(&up, &pBikeDetails->track_normal);

        Vec3_Scale(&up, normal_scaler);

        Vec3_Add(&rayStart, &rayStart, &up);
        Vec3_Sub(&rayEnd, &rayEnd, &up);
    } else {
        rayStart.y += normal_scaler;
        rayEnd.y -= normal_scaler;
    }

    if (XG4ColRayCast(&rayStart, &rayEnd, &poi, &up, &mtlId)) {
        sVec3 vect = { 0 };
        f32 dist;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        Vec3_Copy(&pBikeDetails->track_normal, &up);
    }
}

f32 gXAIDEBUG_LookAheadDistanceScaler = 10.0f;

f32 gXAI_DEBUG_MinAngle = 0.95f;

u8 gBRAKE = 10;

f32 gFORWARD_BRAKE_VECTOR = 20.0f;

/*
================
XAI_Thrust
================
*/
void XAI_Thrust(sCycle *pCycle, f32 target)
{
    if (pCycle->input.thrust == target) {
        return;
    }

    if (target > 127.0f) {
        target = 127.0f;
    }
    if (target < -127.0f) {
        target = -127.0f;
    }
    pCycle->input.thrust = target;
}

/*
================
XAI_Steer
================
*/
void XAI_Steer(sCycle *pCycle, f32 target)
{
    if (pCycle->input.steer == target) {
        return;
    }

    if (target > 127.0f) {
        target = 127.0f;
    }
    if (target < -127.0f) {
        target = -127.0f;
    }
    pCycle->input.steer = target;
}

/*
================
XAI_ReInitSwerve
================
*/
void XAI_ReInitSwerve(sAIBikeDetails *player)
{
    player->AIFlagsTimer = 0;
    player->AIFlags &= 0xFFFFFFFE;

    player->lookAheadSplineOffset = 0.0f;
}

f32 gSWERVE = 2.0f;

u32 gTIME = 20;

/*
================
XAI_BikeManeuver
================
*/
void XAI_BikeManeuver(sAIBikeDetails *pBikeDetails, sVec3 *advancedSplinePos)
{
    if (pBikeDetails->AIFlags & 1) {
        sVec3 v = { 0 };
        sVec3 cross = { 0 };
        sVec3 dirVect = { 0 };
        f32 splineFracShift;

        if (pBikeDetails->pTargetNode->numberOfLinks >= 2) {
            splineFracShift = pBikeDetails->SplineFracShift2 + 1.0f;
        } else {
            splineFracShift = pBikeDetails->SplineFracShift1 + 1.0f;
        }

        SplineAdvancePos(pBikeDetails->pCurrSpline, &dirVect, pBikeDetails->splineFrac, splineFracShift);

        Vec3_Sub(&dirVect, &dirVect, advancedSplinePos);
        Vec3_Cross(&cross, &dirVect, &pBikeDetails->track_normal);
        Vec3_Normalise(&cross);

        Vec3_Scale(&cross, pBikeDetails->lookAheadSplineOffset);

        Vec3_Add(advancedSplinePos, advancedSplinePos, &cross);

        pBikeDetails->AIFlagsTimer++;

        if (pBikeDetails->AIFlagsTimer > gTIME) {
            XAI_ReInitSwerve(pBikeDetails);
        }
    }
}

/*
================
XAI_Check4OtherBikes
================
*/
u8 XAI_Check4OtherBikes(sAIBikeDetails *pBikeDetails)
{
    return 1;
}

/*
================
XAI_CalcTrackDeviation
================
*/
void XAI_CalcTrackDeviation(int cycle, sAIBikeDetails *pBikeDetails, sVec3 *pos3, sVec3 *pos4)
{
    sVec3 up = { 0 };
    sVec3 poi = { 0 };
    sVec3 rayEnd = { 0 };
    sVec3 rayStart = { 0 };
    sVec3 n1 = { 0 };
    sVec3 n2 = { 0 };
    sVec3 pos1;
    sVec3 pos2;
    sVec3 dir1;
    sVec3 dir2;
    int mtlId;
    sCycle *pCycle;
    f32 angle;

    pCycle = CycleGetCycle(cycle);

    SplineAdvancePos(pBikeDetails->pCurrSpline, &pos1, pBikeDetails->splineFrac, 1.0f);
    SplineAdvancePos(pBikeDetails->pCurrSpline, &pos2, pBikeDetails->splineFrac, 2.0f);

    Vec3_Copy(&rayStart, &pos1);
    Vec3_Copy(&rayEnd, &pos1);

    Vec3_Copy(&up, &pBikeDetails->SplineTrackNormal);

    Vec3_Scale(&up, 5.0f);

    Vec3_Add(&rayStart, &rayStart, &up);
    Vec3_Sub(&rayEnd, &rayEnd, &up);

    if (XG4ColRayCast(&rayStart, &rayEnd, &poi, &n1, &mtlId)) {
        Vec3_Copy(&pBikeDetails->SplineTrackNormal, &n1);
    }

    Vec3_Copy(&rayStart, pos3);
    Vec3_Copy(&rayEnd, pos3);

    Vec3_Copy(&up, &pBikeDetails->AdvancedSplineTrackNormal);

    Vec3_Scale(&up, 5.0f);

    Vec3_Add(&rayStart, &rayStart, &up);
    Vec3_Sub(&rayEnd, &rayEnd, &up);

    if (XG4ColRayCast(&rayStart, &rayEnd, &poi, &n2, &mtlId)) {
        // nothing under this test in the release
    }

    Vec3_Copy(&pBikeDetails->AdvancedSplineTrackNormal, &n1);
    Vec3_Copy(&pBikeDetails->AdvancedSplineTrackPos, &poi);

    Vec3_Sub(&dir1, &pos2, &pos1);
    Vec3_Normalise(&dir1);
    Vec3_Sub(&dir2, pos3, pos4);
    Vec3_Normalise(&dir2);

    if (!Vec3_Eq(&n1, &n2)) {
        f32 f = Vec3_Dot(&n1, &dir2);

        Vec3_Scale(&n1, f);
        Vec3_Sub(&dir2, &dir2, &n1);
        Vec3_Normalise(&dir2);
    }

    angle = Vec3_Dot(&dir1, &dir2);

    if (angle < 0.0f) {
        angle = -angle;
    }
    angle = pow(angle, 2.0);

    XAI_Thrust(pCycle, XAI_DEBUG_THRUST * angle);
}

/*
================
XAI_CalcSteeringValue
================
*/
void XAI_CalcSteeringValue(int cycle, sAIBikeDetails *pBikeDetails, sVec3 *bikepos)
{
    sVec3 dir1;
    sVec3 dir2;
    sVec3 cross;
    sCycle *pCycle;
    f32 steerStyle;
    f32 angle;
    f32 dot;
    s8 sign;

    pCycle = CycleGetCycle(cycle);

    steerStyle = pBikeDetails->RiderStyle_Steer1;

    sign = 1;

    if (pBikeDetails->pTargetNode->numberOfLinks >= 2) {
        steerStyle = pBikeDetails->RiderStyle_Steer2;
    }

    Vec3_Copy(&dir1, &pCycle->physics.vel);
    Vec3_Normalise(&dir1);

    Vec3_Sub(&dir2, &pBikeDetails->AdvancedSplineTrackPos, bikepos);
    Vec3_Normalise(&dir2);

    Vec3_Cross(&cross, &dir2, &pBikeDetails->track_normal);
    Vec3_Normalise(&cross);

    dot = Vec3_Dot(&dir1, &cross);

    if (dot > 0.0f) {
        sign = -1;
    }

    if (!Vec3_Eq(&pBikeDetails->track_normal, &pBikeDetails->AdvancedSplineTrackNormal)) {
        sVec3 n1;
        f32 f;

        Vec3_Copy(&n1, &pBikeDetails->track_normal);

        f = Vec3_Dot(&n1, &dir2);

        Vec3_Scale(&n1, f);
        Vec3_Sub(&dir2, &dir2, &n1);
        Vec3_Normalise(&dir2);
    }

    angle = Vec3_Dot(&dir1, &dir2);

    if (angle < 0.0f) {
        angle = -angle;
    }
    angle = 1.0f - angle;

    angle *= steerStyle;

    XAI_Steer(pCycle, sign * 127 * angle);
}

/*
================
XAIGetLookAhead_t_Pos
================
*/
void XAIGetLookAhead_t_Pos(int cycle, sAIBikeDetails *pBikeDetails, sVec3 *bikepos)
{
    sVec3 bikeVelocity;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 advancedSplinePos;
    sVec3 advancedSplinePos2;
    sVec3 bike2target = { 0 };
    sVec3 b;    // unused as well
    sVec3 cross;    // unused as well
    f32 angle;    // unused as well
    f32 dot;    // unused as well
    f32 t;
    f32 y;    // unused as well
    f32 splinefracShift;
    f32 trackvariance;    // unused as well
    s8 sign;
    sCycle *pCycle;

    splinefracShift = pBikeDetails->SplineFracShift1;

    sign = 1;

    if (gGameVar.gameState != GAME_STATE_RACE) {
        return;
    }
    if (gAIDEBUG_BreakPoint) {
        return;
    }

    pCycle = CycleGetCycle(cycle);

    if (pBikeDetails->pTargetNode->numberOfLinks >= 2) {
        splinefracShift = pBikeDetails->SplineFracShift2;
    }

    t = SplineAdvancePos(pBikeDetails->pCurrSpline, &advancedSplinePos, pBikeDetails->splineFrac, splinefracShift);

    SplineAdvancePos(pBikeDetails->pCurrSpline, &advancedSplinePos2, pBikeDetails->splineFrac, splinefracShift + 1.0f);

    if (XAI_Check4OtherBikes(pBikeDetails)) {
        if (pBikeDetails->AIFlags & 1) {
            XAI_BikeManeuver(pBikeDetails, &advancedSplinePos);
        }
    }

    if (pBikeDetails->pTargetNode->numberOfLinks >= 2) {
        if (pBikeDetails->pLookAheadSpline == pBikeDetails->pCurrSpline
                && pBikeDetails->pSplineLastNode != pBikeDetails->pTargetNode) {
            if (t >= pBikeDetails->splineFrac2) {
                sSpline *pSpline;

                pBikeDetails->pSplineLastNode = pBikeDetails->pTargetNode;

                if (!pBikeDetails->plannedRoute[1]) {
                    XAIRoutePlan(cycle);
                }

                pBikeDetails->pSplineTargetNode = pBikeDetails->plannedRoute[1];

                pSpline = XAINodeGetCommonSpline2(pBikeDetails->pSplineLastNode, pBikeDetails->pSplineTargetNode);
                UASSERT(5249, pSpline);

                if (pSpline) {
                    int knot1 = XAIFindNearestSplineKnotToAINode(pSpline, pBikeDetails->pSplineLastNode);
                    int knot2 = XAIFindNearestSplineKnotToAINode(pSpline, pBikeDetails->pSplineTargetNode);
                    f32 splineLength;

                    UASSERT(5260, knot1!=knot2);

                    splineLength = SplineGetLength(pSpline);

                    if (knot1 == 0) {
                        pBikeDetails->LookAheadSplineFrac1 = 0.0f;
                    } else {
                        f32 dist1 = 0.0f;

                        if (knot2 > knot1) {
                            dist1 = knot1 * (pBikeDetails->splineLength / pSpline->numKnots);
                            UASSERT(5277, dist1<+splineLength);
                        } else {
                            f32 linkupDist;

                            linkupDist = SplineGetKnotLength(pSpline, knot1);
                            dist1 = splineLength - linkupDist;
                        }

                        pBikeDetails->LookAheadSplineFrac1 = dist1 / splineLength;

                        UASSERT(5288, pBikeDetails->LookAheadSplineFrac1 <= 1.0f);
                    }
                }

                pBikeDetails->pLookAheadSpline = pSpline;

                Vec3_Copy(&advancedSplinePos, &pBikeDetails->pSplineLastNode->pos);

                if (t > 1.0f) {
                    t -= 1.0f;
                }
            }
        } else {
            if (t >= pBikeDetails->splineFrac2) {
                f32 d = (pBikeDetails->splineFrac2 - pBikeDetails->splineFrac)
                        / (pBikeDetails->splineFrac2 - pBikeDetails->splineFrac1) * pBikeDetails->node2nodeDistance;

                splinefracShift -= d;

                SplineAdvancePos(pBikeDetails->pLookAheadSpline, &advancedSplinePos, pBikeDetails->LookAheadSplineFrac1,
                        splinefracShift);
            }
        }
    } else {
        pBikeDetails->pLookAheadSpline = pBikeDetails->pCurrSpline;
    }

    if (cycle == 1) {
        // nothing under this test in the release
    }

    if (pBikeDetails->AIFlags == 0) {
        XAI_CalcTrackDeviation(cycle, pBikeDetails, &advancedSplinePos, &advancedSplinePos2);
    }
    XAI_CalcSteeringValue(cycle, pBikeDetails, bikepos);

    Vec3_Copy(&pBikeDetails->pos, bikepos);

    if (cycle == 1) {
        // nothing under this test in the release
    }
}

int gAB_counter = 0;

/*
================
XAI_GetNearest_tpos2
================
*/
void XAI_GetNearest_tpos2(sAIBikeDetails *pBikeDetails, sVec3 *bikepos, f32 start_t, f32 end_t)
{
    sVec3 pos1 = { 0 };
    sVec3 pos2 = { 0 };
    sVec3 pos3 = { 0 };
    sVec3 distVec = { 0 };
    sVec3 v = { 0 };
    f32 t1;
    f32 t2;
    f32 t3;
    f32 d1;
    f32 d2;
    f32 d3;
    f32 dist;
    u8 discarded;

    UASSERT(5900, gAB_counter<10);

    t1 = start_t;
    t3 = end_t;

    if (start_t < end_t) {
        t2 = (end_t + start_t) / 2.0f;
    } else {
        t2 = start_t + (1.0f - start_t + end_t) / 2.0f;

        if (t2 >= 1.0f) {
            t2 -= 1.0f;
        }
    }

    UASSERT(5921, pBikeDetails->pCurrSpline->numKnots < 50);

    SplineGetPos(pBikeDetails->pCurrSpline, &pos1, t1);
    SplineGetPos(pBikeDetails->pCurrSpline, &pos2, t2);
    SplineGetPos(pBikeDetails->pCurrSpline, &pos3, t3);

    Vec3_Sub(&distVec, bikepos, &pos1);
    d1 = Vec3_LenSquared(&distVec);

    Vec3_Sub(&distVec, bikepos, &pos2);
    d2 = Vec3_LenSquared(&distVec);

    Vec3_Sub(&distVec, bikepos, &pos3);
    d3 = Vec3_LenSquared(&distVec);

    if (d1 >= d2 && d1 >= d3) {
        Vec3_Sub(&v, &pos2, &pos3);
        start_t = t2;
        end_t = t3;
        discarded = 1;
    } else {
        Vec3_Sub(&v, &pos1, &pos2);
        start_t = t1;
        end_t = t2;
        discarded = 3;
    }

    dist = Vec3_LenSquared(&v);

    if (dist < 1.0f) {
        f32 frac = start_t < end_t ? start_t : end_t;

        if (pBikeDetails->splineFrac <= frac || pBikeDetails->splineFrac - frac < 0.5f) {
            pBikeDetails->splineFracLast = pBikeDetails->splineFrac;
            pBikeDetails->splineFrac = frac;
        }

        printf("gAB_counter = %d\n", gAB_counter);

        gAB_counter = 0;
    } else {
        XAI_GetNearest_tpos2(pBikeDetails, bikepos, start_t, end_t);
    }
}

/*
================
XAIGetStartGrid_t_Pos
================
*/
void XAIGetStartGrid_t_Pos(int cycle, sAIBikeDetails *pBikeDetails, sVec3 *bikepos, f32 start_t, f32 end_t)
{
    sVec3 bike2End = { 0 };
    sVec3 start2End = { 0 };
    f32 a;
    f32 b;
    f32 frac;

    frac = pBikeDetails->splineFrac2 - pBikeDetails->splineFrac1;

    Vec3_Sub(&bike2End, bikepos, &pBikeDetails->pLastNode->pos);
    Vec3_Sub(&start2End, &pBikeDetails->pTargetNode->pos, &pBikeDetails->pLastNode->pos);

    a = Vec3_Len(&bike2End);
    b = Vec3_Len(&start2End);

    frac *= a / b;

    pBikeDetails->splineFrac = frac + start_t;

    if (pBikeDetails->splineFrac > 1.0f) {
        pBikeDetails->splineFrac -= 1.0f;
    }
    pBikeDetails->bikeFlags = 16;

    XAIBike_CalcTrackNormal(pBikeDetails, bikepos);

    Vec3_Copy(&pBikeDetails->SplineTrackNormal, &pBikeDetails->track_normal);
    Vec3_Copy(&pBikeDetails->AdvancedSplineTrackNormal, &pBikeDetails->track_normal);

    XAIGetLookAhead_t_Pos(cycle, pBikeDetails, bikepos);

    Vec3_Copy(&gAIDEBUG_SplinePos[cycle], &pBikeDetails->lookAheadPos);
    Vec3_Copy(&gAIDEBUG_SplineLookAheadPos[cycle], &pBikeDetails->lookAheadSplinePos);
}

u32 gUpdateNearest_t_pos_Counter = 4;

/*
================
XAIGet_t_Pos
================
*/
void XAIGet_t_Pos(int cycle, sAIBikeDetails *pBikeDetails, sVec3 *bikepos, f32 start_t, f32 end_t)
{
    sCycle *pCycle = CycleGetCycle(cycle);

    pBikeDetails->bikeFlags = 16;

    XAI_GetNearest_tpos2(pBikeDetails, bikepos, start_t, end_t);

    if (pBikeDetails->splineFrac > pBikeDetails->splineFrac2) {
        sSpline *pSpline;

        pBikeDetails->pLastNode = pBikeDetails->pTargetNode;

        pBikeDetails->pTargetNode = XAIGetNextTargetNode(cycle);

        XAIRouteTraverse(cycle);

        pSpline = XAINodeGetCommonSpline(pBikeDetails->pLastNode, pBikeDetails->pTargetNode, pBikeDetails);
        UASSERT(6161, pSpline);

        pBikeDetails->pCurrSpline = pSpline;

        Vec3_Copy(&pBikeDetails->lookAheadPos, &pBikeDetails->pLastNode->pos);

        if (pBikeDetails->splineFrac > 1.0f) {
            pBikeDetails->splineFrac -= 1.0f;
        }

        if (pSpline != pBikeDetails->pLastSpline) {
            pBikeDetails->splineFrac = pBikeDetails->splineFrac1;

            SplineGetPos(pSpline, &pBikeDetails->lookAheadPos, pBikeDetails->splineFrac1);
        }

        XAIBikeSplineRecalc(cycle, false, pSpline != pBikeDetails->pLastSpline);

        if (pBikeDetails->pLastNode == gAIVar.pEndNode) {
            pBikeDetails->lapNo++;
        }

        XAINodeHandle(cycle, pBikeDetails->pTargetNode);
    } else {
        SplineGetPos(pBikeDetails->pCurrSpline, &pBikeDetails->lookAheadPos, pBikeDetails->splineFrac);
    }

    XAIBike_CalcTrackNormal(pBikeDetails, bikepos);

    XAIGetLookAhead_t_Pos(cycle, pBikeDetails, bikepos);

    Vec3_Copy(&gAIDEBUG_SplinePos[cycle], &pBikeDetails->lookAheadPos);
    Vec3_Copy(&gAIDEBUG_SplineLookAheadPos[cycle], &pBikeDetails->lookAheadSplinePos);
}

/*
================
XAIGetGridMat
================
*/
void XAIGetGridMat(int gridPos, sMat33 *pMat)
{
    sStartPos *pStartPos;
    sStartPosEntry *pStartPosEntry;

    pStartPos = gLevelVar.pLevelRes->pStartPos;

    if (pStartPos) {
        pStartPosEntry = (sStartPosEntry *) (pStartPos + 1);

        Mat33_SetRotXYZFloat(pMat, pStartPosEntry[gridPos].rot.x,
                pStartPosEntry[gridPos].rot.y + 3.1415926f, pStartPosEntry[gridPos].rot.z);
    } else {
        *pMat = gAIVar.matI;
    }
}

/*
================
XAIBikeSplineRecalc
================
*/
void XAIBikeSplineRecalc(int cycle, bool bLookAhead, bool GetCommonSpline)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];
    {
        f32 frac1;
        f32 frac2;
        sMat33 mat;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        sVec3 distances;    // unused as well
        f32 startPosDistance;    // unused as well
        sAINode *pLastNode;
        sAINode *pTargetNode;
        sVec3 *pPos;
        sSpline *pSpline;

        if (bLookAhead) {
            UASSERT(6251, 1==0);
        } else {
            pLastNode = pBikeDetails->pLastNode;
            pTargetNode = pBikeDetails->pTargetNode;
            pPos = &pBikeDetails->pos;
        }

        if (GetCommonSpline) {
            pSpline = XAINodeGetCommonSpline(pLastNode, pTargetNode, pBikeDetails);
            UASSERT(6267, pSpline);
            pBikeDetails->pCurrSpline = pSpline;
        } else {
            pSpline = pBikeDetails->pCurrSpline;
        }

        if (pSpline != pBikeDetails->pLastSpline) {
            XAIGetSplineFractions(pSpline, pBikeDetails, &frac1, &frac2);
            pBikeDetails->pLastSpline = pSpline;
        }
    }
}

u16 gXAI_RANDOM_MINRANGE = 100;

u16 gXAI_RANDOM_MAXRANGE = 600;

f32 CYCLE_GLOBAL_SPEED_SCALER = 0.7f;

/*
================
XAISetBikeStartData
================
*/
void XAISetBikeStartData(int cycle)
{
    sAIBikeDetails *pBikeDetails;
    sVec3 *pPos;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    pPos = XAIGetGridPos(cycle);

    if (pPos) {
        f32 distance;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        int random;

        random = (float) RandomDEBUGGetNDRange(900, 1000, __FILE__, 6301);

        pBikeDetails->start_dir_scaler = random / 1000.0f;
        pBikeDetails->start_spline_timer =
                RandomDEBUGGetNDRange(gXAI_RANDOM_MINRANGE, gXAI_RANDOM_MAXRANGE, __FILE__,
                0x18A0);

        gAIVar.raceAIBikeDetails[cycle].currentSpeed = 0.0f;

        Vec3_Copy(&pBikeDetails->pos, pPos);
        Mat33_SetIdentity(&pBikeDetails->mat);
        Vec3_Copy(&pBikeDetails->lastPos, pPos);

        XAIBikeSplineRecalc(cycle, false, true);

        XAIBikeSpeedToSplineFrac(pBikeDetails);

        pBikeDetails->splineFrac = pBikeDetails->splineFrac1;

        pBikeDetails->pLookAheadSpline = pBikeDetails->pCurrSpline;
        pBikeDetails->pSplineLastNode = pBikeDetails->pLastNode;
        pBikeDetails->pSplineTargetNode = pBikeDetails->pTargetNode;

        if (cycle == 1) {
            pBikeDetails->SplineFracShift1 = gSPLINE_FRAC_SHIFT_NORMAL;
            pBikeDetails->SplineFracShift2 = gSPLINE_FRAC_SHIFT_FORK;
            pBikeDetails->RiderStyle_Steer1 = gBIKE_RIDERSTYLE_NORMAL;
            pBikeDetails->RiderStyle_Steer2 = gBIKE_RIDERSTYLE_FORK;
        }

        XAIGetStartGrid_t_Pos(cycle, pBikeDetails, &pBikeDetails->pos, pBikeDetails->splineFrac1,
                pBikeDetails->splineFrac2);

        pBikeDetails->bikeFlags = 16;

        pBikeDetails->AILoseControl = 0;
    }
    {
        f32 frac;

        frac = cycle / 4.0f;

        gAIDEBUG_BikeColour[cycle] = (rand() % 255) | ((rand() % 255) << 8) | ((rand() % 255) << 16) | ~0xFFFFFF;

        pBikeDetails->targetSpeed = frac + 0.75f;
        pBikeDetails->targetSpeed *= CYCLE_GLOBAL_SPEED_SCALER;

        if (cycle == 0) {
            pBikeDetails->targetSpeed = 1.25f;
        }

        pBikeDetails->lookAheadDistance = 0.0f;

        gAIDEBUG_BikeColour[1] = -16776961;
        gAIDEBUG_BikeColour[3] = -65536;
    }
}

/*
================
XAIClearBikeDetail
================
*/
void XAIClearBikeDetail(sAIBikeDetails *pBikeDetails, int cycle)
{
    memset(pBikeDetails, 0, sizeof(*pBikeDetails));

    pBikeDetails->pLastNode = gAIVar.pEndNode;
    pBikeDetails->pTargetNode = gAIVar.pStartNode;

    pBikeDetails->targetSpeed = 0.6f;
    pBikeDetails->currentSpeed = 0.0f;
}

/*
================
XAIFindNearestSplineKnotToAINode
================
*/
s16 XAIFindNearestSplineKnotToAINode(sSpline *pSpline, sAINode *pNode)
{
    int i;
    f32 distance = 3.402823466e+38f;
    s16 foundKnot = -1;

    for (i = 0; pSpline->numKnots > i; i++) {
        sVec3 *pKnotPos;
        sVec3 posToKnotVec;
        f32 vecLenSq;

        pKnotPos = &pSpline->pKnot[i].pos;

        Vec3_Sub(&posToKnotVec, pKnotPos, &pNode->pos);
        vecLenSq = Vec3_LenSquared(&posToKnotVec);
        if (vecLenSq < distance) {
            distance = vecLenSq;
            foundKnot = i;
        }
    }

    UASSERT(6460, foundKnot != -1);

    return foundKnot;
}

/*
================
XAINodeGetCommonSpline2
================
*/
sSpline *XAINodeGetCommonSpline2(sAINode *pNode1, sAINode *pNode2)
{
    sSpline *pSpline = NULL;
    int node1index = 0;
    int node2index = 0;
    sSpline **ppSplineList1;
    sSpline **ppSplineList2;
    bool bFound;

    bFound = false;

    ppSplineList1 = (sSpline **) &pNode1->pLinkList[pNode1->numberOfLinks];
    ppSplineList2 = (sSpline **) &pNode2->pLinkList[pNode2->numberOfLinks];

    while (ppSplineList1[node1index]) {
        node2index = 0;
        while (ppSplineList2[node2index]) {
            if (ppSplineList1[node1index] == ppSplineList2[node2index]) {
                pSpline = ppSplineList1[node1index];
                bFound = true;
                break;
            }
            node2index++;
        }
        if (bFound) {
            break;
        }
        node1index++;
    }

    UASSERT(6498, pSpline);

    return pSpline;
}

/*
================
XAINodeGetCommonSpline
================
*/
sSpline *XAINodeGetCommonSpline(sAINode *pNode1, sAINode *pNode2, sAIBikeDetails *pBikeDetails)
{
    sSpline *pSpline = NULL;
    int node1index = 0;
    int node2index = 0;
    sSpline **ppSplineList1;
    sSpline **ppSplineList2;
    bool bFound;

    bFound = false;

    ppSplineList1 = (sSpline **) &pNode1->pLinkList[pNode1->numberOfLinks];
    ppSplineList2 = (sSpline **) &pNode2->pLinkList[pNode2->numberOfLinks];

    while (ppSplineList1[node1index]) {
        node2index = 0;
        while (ppSplineList2[node2index]) {
            if (ppSplineList1[node1index] == ppSplineList2[node2index]) {
                pSpline = ppSplineList1[node1index];
                bFound = true;
                break;
            }
            node2index++;
        }
        if (bFound) {
            break;
        }
        node1index++;
    }

    if (pSpline) {
        int knot1;
        int knot2;

        pBikeDetails->LastKnotIndex = knot1 = XAIFindNearestSplineKnotToAINode(pSpline, pNode1);
        pBikeDetails->TargetKnotIndex = knot2 = XAIFindNearestSplineKnotToAINode(pSpline, pNode2);

        UASSERT(6547, knot1!=knot2);

        pBikeDetails->node2nodeDistance = SplineGetKnotLength(pSpline, knot1);

        pBikeDetails->splineLength = SplineGetLength(pSpline);

        if (knot1 == 0) {
            pBikeDetails->splineFrac1 = 0.0f;
            pBikeDetails->splineFrac2 = pBikeDetails->node2nodeDistance / pBikeDetails->splineLength;

            UASSERT(6560, pBikeDetails->splineFrac2 <= 1.0f);
        } else {
            f32 dist1 = 0.0f;
            f32 dist2;

            if (knot2 > knot1) {
                dist1 = knot1 * (pBikeDetails->splineLength / pSpline->numKnots);
                dist2 = knot2 * (pBikeDetails->splineLength / pSpline->numKnots);

                UASSERT(6581, dist1<+pBikeDetails->splineLength);
                UASSERT(6582, dist2<=pBikeDetails->splineLength);
            } else {
                f32 linkupDist;

                linkupDist = SplineGetKnotLength(pSpline, knot1);
                dist1 = pBikeDetails->splineLength - linkupDist;
                dist2 = pBikeDetails->splineLength;
            }

            pBikeDetails->splineFrac1 = dist1 / pBikeDetails->splineLength;
            pBikeDetails->splineFrac2 = dist2 / pBikeDetails->splineLength;

            UASSERT(6608, pBikeDetails->splineFrac1 <= 1.0f);
            UASSERT(6609, pBikeDetails->splineFrac2 <= 1.0f);
        }
    }

    return pSpline;
}

/*
================
XAINodeGetSplineDetails
================
*/
void XAINodeGetSplineDetails(sAIBikeDetails *pBikeDetails)
{
    sSpline *pSpline = pBikeDetails->pCurrSpline;
    bool bFound;

    bFound = false;

    if (pSpline) {
        s16 knot1;
        s16 knot2;

        knot1 = XAIFindNearestSplineKnotToAINode(pSpline, pBikeDetails->pLastNode);
        knot2 = XAIFindNearestSplineKnotToAINode(pSpline, pBikeDetails->pTargetNode);

        if (pBikeDetails->LastKnotIndex != knot1 || pBikeDetails->TargetKnotIndex != knot2) {
            u32 starttime = GetTimeUS();
            u8 bollocks = 0;

            pBikeDetails->LastKnotIndex = knot1;
            pBikeDetails->TargetKnotIndex = knot2;

            pBikeDetails->node2nodeDistance = SplineGetKnotLength(pSpline, knot1);

            pBikeDetails->splineLength = SplineGetLength(pSpline);

            if (knot1 == 0) {
                pBikeDetails->splineFrac1 = 0.0f;
                pBikeDetails->splineFrac2 = pBikeDetails->node2nodeDistance / pBikeDetails->splineLength;

                UASSERT(6654, pBikeDetails->splineFrac2 <= 1.0f);
            } else {
                f32 dist1 = 0.0f;
                f32 dist2;

                if (knot2 > knot1) {
                    int i;

                    for (i = 0; knot1 > i; i++) {
                        dist1 += SplineGetKnotLength(pSpline, i);
                    }
                    dist2 = dist1 + SplineGetKnotLength(pSpline, knot1);
                } else {
                    f32 linkupDist;

                    linkupDist = SplineGetKnotLength(pSpline, knot1);
                    dist1 = pBikeDetails->splineLength - linkupDist;
                    dist2 = pBikeDetails->splineLength;
                }

                pBikeDetails->splineFrac1 = dist1 / pBikeDetails->splineLength;
                pBikeDetails->splineFrac2 = dist2 / pBikeDetails->splineLength;

                UASSERT(6684, pBikeDetails->splineFrac1 <= 1.0f);
                UASSERT(6685, pBikeDetails->splineFrac2 <= 1.0f);
            }

            starttime = GetTimeUS() - starttime;

            bollocks = 1;
        }
    }
}

/*
================
XAIGetSplineFractions
================
*/
void XAIGetSplineFractions(sSpline *pSpline, sAIBikeDetails *pBikeDetails, f32 *pFrac1, f32 *pFrac2)
{
    f32 splineLength;
    int i;
    f32 firstKnot = 0.0f;
    f32 secondKnot;
    bool bFound;
    sAINode *pNode1;
    sAINode *pNode2;

    bFound = false;

    pNode1 = pBikeDetails->pLastNode;
    pNode2 = pBikeDetails->pTargetNode;

    splineLength = SplineGetLength(pSpline);

    for (i = 0; pSpline->numKnots > i; i++) {
        sSplineKnot *pKnot;

        pKnot = &pSpline->pKnot[i];

        if (Vec3_AlmostEq(&pNode1->pos, (sVec3 *) pKnot, 0.9f)) {
            *pFrac1 = firstKnot / splineLength;

            secondKnot = firstKnot + pBikeDetails->node2nodeDistance;
            *pFrac2 = secondKnot / splineLength;

            bFound = true;
            break;
        } else {
            firstKnot += SplineGetKnotLength(pSpline, i);
        }
    }
}

/*
================
XAIGetNextTargetNode
================
*/
sAINode *XAIGetNextTargetNode(int cycle)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    if (!pBikeDetails->plannedRoute[1]) {
        XAIRoutePlan(cycle);
    }

    return pBikeDetails->plannedRoute[1];
}

/*
================
XAIBikeSpeedToSplineFrac
================
*/
void XAIBikeSpeedToSplineFrac(sAIBikeDetails *pBikeDetails)
{
    sVec3 *pLastPos;
    sVec3 *pCurrentPos;
    sVec3 tempVec;
    f32 dist;

    pLastPos = &pBikeDetails->lastPos;
    pCurrentPos = &pBikeDetails->pos;
    Vec3_Sub(&tempVec, &pBikeDetails->lastPos, &pBikeDetails->pos);
    dist = Vec3_Len(&tempVec);

    if (dist > 0.0f) {
        f32 lastFrac;

        lastFrac = pBikeDetails->splineFrac;

        if (lastFrac <= 0.0f) {
            lastFrac = 0.001f;
        }
        pBikeDetails->splineFrac += lastFrac * pBikeDetails->targetSpeed / dist;
    } else {
        pBikeDetails->splineFrac += 0.001f;
    }

    if (pBikeDetails->splineFrac < 0.001f) {
        pBikeDetails->splineFrac += 0.001f;
    }
}

/*
================
XAI_Debug_UpdateBlob
================
*/
void XAI_Debug_UpdateBlob(sVec3 *pSplinePos, s32 color, f32 size, u8 flag)
{
    sVec3 v[4] = {
        { -size, -size, 0.0f },
        { -size, size, 0.0f },
        { size, -size, 0.0f },
        { size, size, 0.0f }
    };

    Vec3_Add(v, v, pSplinePos);
    Vec3_Add(&v[1], &v[1], pSplinePos);
    Vec3_Add(&v[2], &v[2], pSplinePos);
    Vec3_Add(&v[3], &v[3], pSplinePos);

    XAIDebug_PS2DrawStrip(v, color, flag);
}

/*
================
XAIBikeJustPassedNode
================
*/
void XAIBikeJustPassedNode(int cycle, sAIBikeDetails *pBikeDetails, f32 *pSplineFrac)
{
    sSpline *pSpline = pBikeDetails->pCurrSpline;
    sVec3 *pos = &pBikeDetails->pos;
    f32 targetFraction;
    f32 numKnots;
    f32 splineFrac;
    u8 flag;
    u32 starttime;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u8 bollocks;

    numKnots = pBikeDetails->pCurrSpline->numKnots;

    splineFrac = pBikeDetails->splineFrac;

    flag = 0;

    bollocks = 0;

    if (pBikeDetails->bikeFlags & 0x10) {
        pos = &pBikeDetails->lookAheadPos;
        splineFrac = pBikeDetails->splineFrac;
    }

    if (pBikeDetails->pCurrSpline->flags) {
        if (pBikeDetails->TargetKnotIndex < pBikeDetails->LastKnotIndex) {
            if (1.0f / numKnots > splineFrac) {
                flag = 1;
            }
        } else {
            targetFraction = (float) pBikeDetails->TargetKnotIndex / pSpline->numKnots;
            if (splineFrac > targetFraction) {
                flag = 1;
            }
        }
    } else {
        targetFraction = (float) pBikeDetails->TargetKnotIndex / (pSpline->numKnots - 1);

        if (targetFraction >= 1.0f) {
            if (1.0f / numKnots > splineFrac) {
                flag = 1;
            }
        } else {
            if (splineFrac > targetFraction) {
                flag = 1;
            }
        }
    }
    if (flag) {
        pBikeDetails->pLastNode = pBikeDetails->pTargetNode;

        pBikeDetails->pTargetNode = XAIGetNextTargetNode(cycle);

        XAIRouteTraverse(cycle);

        pSpline = XAINodeGetCommonSpline(pBikeDetails->pLastNode, pBikeDetails->pTargetNode, pBikeDetails);
        UASSERT(6881, pSpline);

        pBikeDetails->pCurrSpline = pSpline;

        if (pSpline != pBikeDetails->pLastSpline) {
            *pSplineFrac = pBikeDetails->splineFrac1;

            SplineGetPos(pSpline, pos, pBikeDetails->splineFrac1);
        }

        XAIBikeSplineRecalc(cycle, false, pSpline != pBikeDetails->pLastSpline);

        XAINodeHandle(cycle, pBikeDetails->pTargetNode);

        bollocks = 1;
    }
}

/*
================
SplineUpdateSplineFrac
================
*/
void SplineUpdateSplineFrac(sAIBikeDetails *pBikeDetails, f32 *splineFrac)
{
    f32 sectionFrac;
    f32 sectionSplineFrac;

    sectionFrac = pBikeDetails->currentSpeed / pBikeDetails->node2nodeDistance;

    sectionSplineFrac = pBikeDetails->splineFrac2 - pBikeDetails->splineFrac1;
    pBikeDetails->splineFracSpeed = sectionFrac * sectionSplineFrac;

    if (pBikeDetails->splineFracSpeed <= 0.0f) {
        pBikeDetails->splineFracSpeed = 0.0001f;
    }
    *splineFrac += pBikeDetails->splineFracSpeed;

    if (*splineFrac > 1.0f) {
        *splineFrac -= 1.0f;
    }
}

/*
================
XAIBikeUpdateBikeMatrix
================
*/
void XAIBikeUpdateBikeMatrix(int cycle, sAIBikeDetails *pBikeDetails)
{
    sVec3 up;
    sVec3 forward;
    sVec3 side;
    sVec3 rayStart;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sVec3 rayEnd;    // unused as well
    sVec3 poi;    // unused as well
    f32 upScale;    // unused as well
    int mtlId;    // unused as well
    f32 dotResult;
    u8 hit;

    hit = 0;

    if (Vec3_Eq(&pBikeDetails->pos, &pBikeDetails->lastPos)) {
        Mat33_SetIdentity(&pBikeDetails->mat);
    } else {
        if (Vec3_Len(&pBikeDetails->track_normal) == 0.0f) {
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
        } else {
            up.x = pBikeDetails->track_normal.x;
            up.y = pBikeDetails->track_normal.y;
            up.z = pBikeDetails->track_normal.z;

            Vec3_Normalise(&pBikeDetails->track_normal);
        }

        Vec3_Sub(&forward, &pBikeDetails->pos, &pBikeDetails->lastPos);
        Vec3_Normalise(&forward);
        dotResult = Vec3_Dot(&forward, &up);
        if (ABS(dotResult) > 0.99f) {
            Vec3_Set(&forward, up.x, up.z, up.y);
        }

        UASSERT(7032, Vec3_Len(&forward) > 0.0f);
        Vec3_Cross(&side, &forward, &up);
        Vec3_Normalise(&side);
        UASSERT(7035, Vec3_Len(&side) > 0.0f);
        Vec3_Cross(&forward, &up, &side);
        UASSERT(7037, Vec3_Len(&up) > 0.0f);

        Mat33_SetFromVec3(&pBikeDetails->mat, &side, &up, &forward);
    }
}

/*
================
XAIBike_CalcTrackPos
================
*/
void XAIBike_CalcTrackPos(sAIBikeDetails *pBikeDetails, u8 normalflag)
{
    sVec3 up = { 0 };
    sVec3 poi = { 0 };
    sVec3 rayStart;
    sVec3 rayEnd;
    int mtlId;
    f32 normal_scaler;

    normal_scaler = 10.0f;

    Vec3_Copy(&rayStart, &pBikeDetails->pos);
    Vec3_Copy(&rayEnd, &pBikeDetails->pos);

    if (normalflag) {
        if (Vec3_Len(&pBikeDetails->track_normal) == 0.0f) {
            normalflag = 0;
        }
    }

    if (normalflag) {
        Vec3_Copy(&up, &pBikeDetails->track_normal);

        Vec3_Scale(&up, normal_scaler);

        Vec3_Add(&rayStart, &pBikeDetails->pos, &up);
        Vec3_Sub(&rayEnd, &pBikeDetails->pos, &up);
    } else {
        rayStart.y += normal_scaler;
        rayEnd.y -= normal_scaler;
    }

    if (XG4ColRayCast(&rayStart, &rayEnd, &poi, &up, &mtlId)) {
        sVec3 vect = { 0 };
        f32 dist;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        Vec3_Copy(&pBikeDetails->track_normal, &up);

        Vec3_Copy(&pBikeDetails->pos, &poi);
    } else {
        testStart = rayStart;
        testEnd = rayEnd;
    }
}

/*
================
XAIBikeSplineUpdateCommonLookAhead
================
*/
void XAIBikeSplineUpdateCommonLookAhead(int cycle, sAIBikeDetails *pBikeDetails, sAINode *pLastNode,
        sAINode *pTargetNode, f32 distance)
{
    sVec3 splinePos;
    sVec3 currentVecToNode;    // unused in the original as well: the debug info and the stack frame have it
    sSpline *pSpline = pBikeDetails->pCurrSpline;
    sVec3 splineBikePos = { 0 };
    sVec3 up;    // unused as well
    sVec3 forward;    // unused as well
    sVec3 side;    // unused as well
    sVec3 rayStart;    // unused as well
    sVec3 rayEnd;    // unused as well
    f32 upScale;    // unused as well
    f32 BikeSplineFrac;    // unused as well
    sVec3 poi;    // unused as well
    int mtlId;    // unused as well
    bool justPassedNode;
    u32 knotIndex;    // unused as well
    u32 starttime;    // unused as well

    justPassedNode = false;

    if (pBikeDetails->bikeFlags & 8) {
        pBikeDetails->lookAheadDistance = 0.0f;

        pBikeDetails->bikeFlags &= 0xFFFFFFF7;
        pBikeDetails->bikeFlags |= 0x10;
    }

    if (pBikeDetails->lookAheadDistance != distance) {
        f32 dist;
        f32 oldDist;

        oldDist = pBikeDetails->lookAheadDistance;

        if (pBikeDetails->bikeFlags & 0x40) {
            pBikeDetails->lookAheadDistance += distance * 0.025f;
            if (pBikeDetails->lookAheadDistance >= distance) {
                pBikeDetails->lookAheadDistance = distance;
                pBikeDetails->bikeFlags &= 0xFFFFFFBF;
            }
        } else {
            pBikeDetails->lookAheadDistance = distance;
        }

        dist = pBikeDetails->lookAheadDistance - oldDist;
    }

    pBikeDetails->splineFrac =
            SplineAdvancePos(pSpline, &pBikeDetails->lookAheadLastPos, pBikeDetails->splineFrac,
            pBikeDetails->currentSpeed / 120.0f);

    SplineUpdateSplineFrac(pBikeDetails, &pBikeDetails->splineFrac);

    SplineGetPos(pSpline, &splinePos, pBikeDetails->splineFrac);

    if (!Vec3_Eq(&pBikeDetails->lookAheadPos, &splinePos)) {
        Vec3_Copy(&pBikeDetails->lookAheadLastPos, &pBikeDetails->lookAheadPos);
    }
    Vec3_Copy(&pBikeDetails->lookAheadPos, &splinePos);

    if (pBikeDetails->bikeFlags == 1) {
        Vec3_Copy(&pBikeDetails->lookAheadLastPos, &pBikeDetails->lookAheadPos);

        pBikeDetails->bikeFlags |= 2;
    } else {
        XAIBikeJustPassedNode(cycle, pBikeDetails, &pBikeDetails->splineFrac);

        if (pBikeDetails->bikeFlags & 2) {
            sVec3 lookVect = { 0 };
            sVec3 travelDist = { 0 };

            Vec3_Sub(&travelDist, &pBikeDetails->lookAheadPos, &pBikeDetails->lookAheadLastPos);

            Vec3_Scale(&travelDist, pBikeDetails->start_dir_scaler);

            Vec3_Add(&pBikeDetails->pos, &pBikeDetails->pos, &travelDist);
        }
        {
            sVec3 lookVect = { 0 };

            Vec3_Sub(&lookVect, &pBikeDetails->pos, &pBikeDetails->lookAheadPos);

            Vec3_Normalise(&lookVect);

            Vec3_Scale(&lookVect, pBikeDetails->lookAheadDistance);
            Vec3_Copy(&pBikeDetails->lastPos, &pBikeDetails->pos);
            Vec3_Add(&pBikeDetails->pos, &pBikeDetails->lookAheadPos, &lookVect);
        }

        XAIBikeUpdateBikeMatrix(cycle, pBikeDetails);
    }
}

/*
================
XAIBikeSplineUpdateCommon
================
*/
void XAIBikeSplineUpdateCommon(int cycle, sAIBikeDetails *pBikeDetails, sAINode *pLastNode, sAINode *pTargetNode,
        f32 distance)
{
    sVec3 splinePos;
    sVec3 currentVecToNode;    // unused in the original as well: the debug info and the stack frame have it
    sSpline *pSpline;
    sVec3 up;    // unused as well
    sVec3 forward;    // unused as well
    sVec3 side;    // unused as well
    sVec3 rayStart;    // unused as well
    sVec3 rayEnd;    // unused as well
    f32 upScale;    // unused as well
    sVec3 poi;    // unused as well
    int mtlId;    // unused as well
    f32 dist;
    bool justPassedNode;
    bool bollocks;
    u32 knotIndex;    // unused as well

    pSpline = pBikeDetails->pCurrSpline;

    justPassedNode = false;
    bollocks = false;

    if (gAIDEBUG_BreakPoint) {
        return;
    }

    if (distance > 0.0f) {
        XAIBikeSplineUpdateCommonLookAhead(cycle, pBikeDetails, pLastNode, pTargetNode, distance);

        bollocks = true;
        return;
    } else {
        pBikeDetails->bikeFlags = 8;
    }

    dist = pBikeDetails->currentSpeed / 120.0f;

    pBikeDetails->splineFrac = SplineAdvancePos(pSpline, &pBikeDetails->lastPos, pBikeDetails->splineFrac, dist);

    SplineUpdateSplineFrac(pBikeDetails, &pBikeDetails->splineFrac);

    SplineGetPos(pSpline, &splinePos, pBikeDetails->splineFrac);

    if (!Vec3_Eq(&pBikeDetails->pos, &splinePos)) {
        Vec3_Copy(&pBikeDetails->lastPos, &pBikeDetails->pos);
    }
    Vec3_Copy(&pBikeDetails->pos, &splinePos);

    XAIBikeJustPassedNode(cycle, pBikeDetails, &pBikeDetails->splineFrac);

    XAIBikeUpdateBikeMatrix(cycle, pBikeDetails);

    bollocks = true;
}

/*
================
XAIBikePosSplineUpdate
================
*/
void XAIBikePosSplineUpdate(int cycle, sAIBikeDetails *pBikeDetails)
{
    if (pBikeDetails->bikeFlags & 0x40) {
        XAIBikeLookAheadSplineUpdate(cycle, pBikeDetails);
    } else {
        XAIBikeSplineUpdateCommon(cycle, pBikeDetails, pBikeDetails->pLastNode, pBikeDetails->pTargetNode, 0.0f);
    }
}

/*
================
XAIBikeLookAheadSplineUpdate
================
*/
void XAIBikeLookAheadSplineUpdate(int cycle, sAIBikeDetails *pBikeDetails)
{
    f32 distance;
    f32 minLookAhead = 1.0f;

    if (pBikeDetails->bikeFlags & 0x20) {
        distance = pBikeDetails->lookAheadDistance * 0.95f;
        if (distance <= minLookAhead) {
            if (pBikeDetails->bikeFlags != 8) {
                pBikeDetails->pos = pBikeDetails->lookAheadPos;
                pBikeDetails->lastPos = pBikeDetails->lookAheadLastPos;
            }
            distance = 0.0f;
        }
    } else {
        if (pBikeDetails->bikeFlags == 1) {
            sVec3 vec;

            Vec3_Sub(&vec, &pBikeDetails->pos, &gAIVar.pStartNode->pos);
            pBikeDetails->lookAheadDistance = Vec3_Len(&vec);

            distance = pBikeDetails->lookAheadDistance;
        } else {
            if (pBikeDetails->bikeFlags & 1) {
                pBikeDetails->start_spline_timer--;

                if (pBikeDetails->start_spline_timer == 0) {
                    pBikeDetails->bikeFlags = 16;
                    pBikeDetails->AILoseControl = 1;
                }

                distance = pBikeDetails->lookAheadDistance;
            } else {
                if (pBikeDetails->bikeFlags == 8) {
                    distance = 0.0f;
                } else {
                    distance = minLookAhead + pBikeDetails->targetSpeed * 20.0f;
                }
            }
        }
    }
    XAIBikeSplineUpdateCommon(cycle, pBikeDetails, pBikeDetails->pLastNode, pBikeDetails->pTargetNode, distance);
}

/*
================
XAIBikeSplineUpdate
================
*/
void XAIBikeSplineUpdate(int cycle)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    if (pBikeDetails->AILoseControl) {
        if (pBikeDetails->bikeFlags & 0x10) {
            pBikeDetails->bikeFlags |= 0x20;
        }
    } else {
        if (pBikeDetails->bikeFlags & 8) {
            pBikeDetails->bikeFlags |= 0x40;
        }
    }

    if (pBikeDetails->bikeFlags & 1) {
        XAIBikeLookAheadSplineUpdate(cycle, pBikeDetails);
    } else {
        if (pBikeDetails->bikeFlags & 8) {
            XAIBikePosSplineUpdate(cycle, pBikeDetails);
        } else {
            if (pBikeDetails->bikeFlags & 0x10) {
                XAIBikeLookAheadSplineUpdate(cycle, pBikeDetails);
            }
        }
    }
}

/*
================
XAIUpdateRacePos
================
*/
void XAIUpdateRacePos(void)
{
    int i;
    int j;
    int racePos;

    racePos = 1;

    for (i = 0; i < CycleGetNumCycles(); i++) {
        sAIBikeDetails *pBikeDetails;
        sSpline *pSpline;

        pBikeDetails = &gAIVar.raceAIBikeDetails[i];

        UASSERT(7494, pBikeDetails);

        pSpline = pBikeDetails->pCurrSpline;

        XAI_InitStartWeapons(CycleGetCycle(i));
        {
            f32 frac1;
            f32 frac2;
            f32 distFromLastNode;

            frac1 = (float) pBikeDetails->LastKnotIndex / pSpline->numKnots;
            frac2 = (float) pBikeDetails->TargetKnotIndex / pSpline->numKnots;

            if (frac2 == 0.0f) {
                frac2 = 1.0f;
            }

            distFromLastNode = (pBikeDetails->splineFrac - frac1) * pBikeDetails->node2nodeDistance / (frac2 - frac1);

            pBikeDetails->distanceLeft = pBikeDetails->pLastNode->distanceToEnd - distFromLastNode;
        }

        pBikeDetails->racePosInternal = -1;
    }

    for (j = 0; j < 4; j++) {
        f32 distanceLeft = 3.402823466e+38f;
        int nextCycle = -1;

        for (i = 0; i < 4; i++) {
            sAIBikeDetails *pBikeDetails;

            pBikeDetails = &gAIVar.raceAIBikeDetails[i];

            if (pBikeDetails->racePosInternal == -1) {
                f32 thisDistanceLeft = 3.402823466e+38f;

                if (pBikeDetails->pLastNode) {
                    thisDistanceLeft = pBikeDetails->lapNo * gAIVar.trackLength + pBikeDetails->distanceLeft;
                }

                if (thisDistanceLeft < distanceLeft) {
                    distanceLeft = thisDistanceLeft;
                    nextCycle = i;
                }
            }
        }

        if (nextCycle == -1) {
            break;
        } else {
            gAIVar.raceAIBikeDetails[nextCycle].racePosInternal = j + 1;
        }
    }
}

/*
================
XAICountBikesAheadOfBike
================
*/
int XAICountBikesAheadOfBike(int cycle, f32 *pDistance)
{
    int nextCycle;
    u8 *nearestBikeFront;

    nearestBikeFront = &gAIVar.raceAIBikeDetails[cycle].nearestBikeFront;

    *pDistance = 3.402823466e+38f;

    *nearestBikeFront = cycle;

    for (nextCycle = 0; nextCycle < 4; nextCycle++) {
        if (cycle != nextCycle) {
            if (gAIVar.raceAIBikeDetails[nextCycle].distanceLeft < gAIVar.raceAIBikeDetails[cycle].distanceLeft) {
                f32 dist = gAIVar.raceAIBikeDetails[cycle].distanceLeft
                        - gAIVar.raceAIBikeDetails[nextCycle].distanceLeft;

                if (dist < *pDistance) {
                    *pDistance = dist;
                    *nearestBikeFront = nextCycle;
                }
            }
        }
    }

    if (*nearestBikeFront == cycle) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
XAICalcBike2BikeSqDistances
================
*/
void XAICalcBike2BikeSqDistances(void)
{
    int i;
    int j;
    sVec3 delta;
    int numCycles;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    f32 sqdistance;
    f32 F32_HALF_MAX = *(f32 *) "\377\377\377~";

    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            Vec3_Sub(&delta, &gAIVar.raceAIBikeDetails[i].pos, &gAIVar.raceAIBikeDetails[j].pos);
            sqdistance = Vec3_LenSquared(&delta);

            UASSERT(7753, F32_HALF_MAX > sqdistance);

            gAIVar.raceAIBikeDetails[i].bike2bikeSqDist[j] = sqdistance;
            gAIVar.raceAIBikeDetails[j].bike2bikeSqDist[i] = sqdistance;
        }
    }
}

f32 gMAX_TARGETABLE_DISTANCE = 36000.0f;

/*
================
XAI_CalcClosestPotentialTarget
================
*/
int XAI_CalcClosestPotentialTarget(int cycle, f32 *TargetList)
{
    f32 closestBike = 3.402823466e+38f;
    int i;
    int index;

    index = -1;

    for (i = 0; i < 4; i++) {
        if (i == cycle) {
            continue;
        }

        if (TargetList[i] < closestBike) {
            closestBike = TargetList[i];
            index = i;
        }
    }

    return index;
}

f32 gAI_LookaheadSCALER = 0.1f;

/*
================
XAI_WeaponsAlignBikeToTarget
================
*/
void XAI_WeaponsAlignBikeToTarget(sCycle *pCycle, sCycle *pTargetCycle)
{
    sAIBikeDetails *player = &gAIVar.raceAIBikeDetails[pCycle->cycleNo];
    sAIBikeDetails *target = &gAIVar.raceAIBikeDetails[pTargetCycle->cycleNo];
    sAINode *node;
    int i;
    bool route;

    node = target->pTargetNode;

    route = false;

    for (i = 0; i < 4; i++) {
        if (node == player->plannedRoute[i]) {
            route = true;
        }
    }
    if (route == false) {
        player->AIFlagsTimer = gTIME;
    } else {
        if (player->pTargetNode->numberOfLinks == 1) {
            if (!(player->AIFlags & 1)) {
                sVec3 a;
                sVec3 b;
                sVec3 c;
                sVec3 p;
                sVec3 q;
                sVec3 n;
                sVec3 dir1;
                sVec3 dir2;
                sVec3 cross;
                sVec3 offset;
                f32 dot;
                f32 sign;

                sign = 1.0f;

                player->AIFlags |= 1;

                Vec3_Copy(&a, &player->pos);
                Vec3_Copy(&b, &player->AdvancedSplineTrackPos);
                Vec3_Copy(&c, &target->pos);

                Vec3_Sub(&n, &c, &a);
                Vec3_Norm(&n);
                Vec3_Sub(&p, &b, &a);
                Vec3_Norm(&p);
                dot = Vec3_Dot(&n, &p);

                Vec3_Scale(&n, dot);
                Vec3_Add(&q, &a, &n);

                Vec3_Sub(&offset, &q, &b);

                player->lookAheadSplineOffset = Vec3_Len(&offset);

                Vec3_NormCopy(&dir1, &pCycle->physics.vel);

                Vec3_Sub(&dir2, &c, &a);
                Vec3_Normalise(&dir2);

                Vec3_Cross(&cross, &dir2, &player->track_normal);
                Vec3_Normalise(&cross);

                dot = Vec3_Dot(&dir1, &cross);

                if (dot > 0.0f) {
                    sign = -1.0f;
                }
                player->lookAheadSplineOffset *= gAI_LookaheadSCALER;

                player->lookAheadSplineOffset *= sign;
            }

            return;
        }

        player->AIFlagsTimer = gTIME;
    }
}

/*
================
XAI_DodgyLoadWeaponRoutine
================
*/
void XAI_DodgyLoadWeaponRoutine(sCycle *pCycle, s32 weapon)
{
    if (pCycle->pPlayer->playerType == PLAYER_AI) {
        pCycle->items.next = weapon;
        pCycle->items.points = 1;
        ItemsAdd(&pCycle->items, pCycle->cycleNo, 1, 0.0f);
    }
}

/*
================
XAI_InitStartWeapons
================
*/
void XAI_InitStartWeapons(sCycle *pCycle)
{
    XAI_DodgyLoadWeaponRoutine(pCycle, 3);
}

f32 gXAI_RADIUS = 0.999f;

f32 gXAI_LOCKON_RADIUS = 0.95f;

/*
================
XAIWeaponAim
================
*/
s32 XAIWeaponAim(sCycle *pCycle, int target, f32 *targetList)
{
    sAIBikeDetails *player = &gAIVar.raceAIBikeDetails[pCycle->cycleNo];

    if (targetList[target] > gMAX_TARGETABLE_DISTANCE) {
        return 100;
    } else {
        sCycle *pTargetCycle = CycleGetCycle(target);
        sVec3 norm1;
        sVec3 norm2 = { 0.0f, 0.0f, 1.0f };
        f32 radius = gXAI_RADIUS;
        sVec3 delta;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        f32 dot;

        Vec3_Sub(&norm1, &pTargetCycle->pos, &pCycle->pos);
        Vec3_Normalise(&norm1);

        Vec3_NormCopy(&norm2, &pCycle->physics.vel);

        dot = Vec3_Dot(&norm1, &norm2);

        if (dot < 0.0f) {
            return 100;
        }

        if (dot < radius) {
            if (dot > gXAI_LOCKON_RADIUS) {
                XAI_WeaponsAlignBikeToTarget(pCycle, pTargetCycle);
            }
            return 100;
        }
    }

    XAI_ReInitSwerve(player);
    XAI_DodgyLoadWeaponRoutine(pCycle, 3);

    return 1;
}

/*
================
XAIBikeWeaponTarget
================
*/
s32 XAIBikeWeaponTarget(int cycle)
{
    sCycle *pCycle = CycleGetCycle(cycle);
    sAIBikeDetails *pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];
    f32 TargetList[4];
    int i;
    int target;
    sAIBikeDetails *targetBike;    // unused in the original as well: the debug info and the stack frame have it

    target = 0;

    if (gCycleVar.cycle[cycle].pPlayer->playerType == PLAYER_HUMAN) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        TargetList[i] = pBikeDetails->bike2bikeSqDist[i];
    }

    while (target != -1) {
        target = XAI_CalcClosestPotentialTarget(cycle, TargetList);

        if (target != -1) {
            return XAIWeaponAim(pCycle, target, TargetList);
        }
    }

    return 0;
}

/*
================
XAINodeCountBranches
================
*/
int XAINodeCountBranches(sAINode *pThisNode, int direction)
{
    int i;
    int count = 0;

    UASSERT(8101, direction != 0);

    if (!(pThisNode->flags & 0x100)) {
        if (direction > 0) {
            count = pThisNode->numberOfLinks;
        } else {
            sAINodes *pAINodes;

            pAINodes = gAIVar.pAINodes;

            if (pAINodes) {
                for (i = 0; pAINodes->numberOfNodes > i; i++) {
                    sAINode *pAINode;
                    u32 j;

                    pAINode = pAINodes->pAINodeList[i];
                    for (j = 0; j < pAINode->numberOfLinks; j++) {
                        if (pAINode->pLinkList[j] == pThisNode) {
                            count++;
                            break;
                        }
                    }
                }
            }
        }
    }

    return count;
}

/*
================
XAIRouteDecideBranchRandom
================
*/
sAINode *XAIRouteDecideBranchRandom(int cycle, sAINode *pBranchNode, int branchCount)
{
    sAINode *pTargetNode = NULL;
    u16 rangedRandom;

    UASSERT(8143, branchCount > 1);

    rangedRandom = RandomDEBUGGetRange(0, branchCount - 1, __FILE__, 8145);

    pTargetNode = pBranchNode->pLinkList[rangedRandom];

    return pTargetNode;
}

/*
================
XAIRouteDecideBranchIQLow
================
*/
sAINode *XAIRouteDecideBranchIQLow(int cycle, sAINode *pBranchNode, int branchCount)
{
    f32 branchDecide[10];
    sAINode *pTargetNode = NULL;
    int i;
    bool bDone;

    bDone = false;

    UASSERT(8180, branchCount > 1);

    UASSERT(8183, branchCount < AI_MAX_AINODE_BRANCHES);

    for (i = 0; i < branchCount; i++) {
        branchDecide[i] = 1.0f;

        if (pBranchNode->pLinkList[i]->flags & 0x40) {
            int alwaysTakeRanges[] = { 100, 99, 98, 97, 80, 79, 78, 77, 60, 59, 58, 57, 40, 39, 38, 37 };
            int *pAlwaysTakeRanges;
            int engine;
            int random;

            engine = 0;

            pAlwaysTakeRanges = alwaysTakeRanges;

            random = RandomDEBUGGetRange(0, 99, __FILE__, 0x200C);
            if (random < pAlwaysTakeRanges[engine]) {
                pTargetNode = pBranchNode->pLinkList[i];
                bDone = true;
                break;
            }
        }
    }

    if (bDone == false) {
        // nothing under this test in the release
    }

    UASSERT(8278, pTargetNode);

    return pTargetNode;
}

/*
================
XAIRouteDecideBranchIQMedium
================
*/
sAINode *XAIRouteDecideBranchIQMedium(int cycle, sAINode *pBranchNode, int branchCount)
{
    sAINode *pTargetNode = NULL;
    bool bDone;

    bDone = false;

    UASSERT(8302, pTargetNode);

    return pTargetNode;
}

/*
================
XAIRouteDecideBranch
================
*/
sAINode *XAIRouteDecideBranch(int cycle, sAINode *pBranchNode, int branchCount)
{
    sAINode *pTargetNode = NULL;

    UASSERT(8311, branchCount > 0);

    if (branchCount == 1) {
        pTargetNode = pBranchNode->pLinkList[0];
    } else {
        pTargetNode = XAIRouteDecideBranchRandom(cycle, pBranchNode, branchCount);
    }

    return pTargetNode;
}

/*
================
XAIRouteTraverse
================
*/
void XAIRouteTraverse(int cycle)
{
    int i;

    for (i = 0; i < 9; i++) {
        gAIVar.raceAIBikeDetails[cycle].plannedRoute[i] = gAIVar.raceAIBikeDetails[cycle].plannedRoute[i + 1];
    }
}

/*
================
XAIRoutePlan
================
*/
void XAIRoutePlan(int cycle)
{
    sAINode *pTargetNode;
    int branchCount;
    int i;

    pTargetNode = gAIVar.raceAIBikeDetails[cycle].pTargetNode;

    for (i = 0; i < 9; i++) {
        gAIVar.raceAIBikeDetails[cycle].plannedRoute[i] = pTargetNode;

        branchCount = XAINodeCountBranches(pTargetNode, 1);
        if (branchCount == 1) {
            pTargetNode = pTargetNode->pLinkList[0];
        } else {
            pTargetNode = XAIRouteDecideBranch(cycle, pTargetNode, branchCount);
        }
    }

    gAIVar.raceAIBikeDetails[cycle].plannedRoute[9] = NULL;
}

/*
================
XAINodeDetect
================
*/
bool XAINodeDetect(int cycle)
{
    bool bRetVal = false;

    return bRetVal;
}

/*
================
XAINodeHandle
================
*/
void XAINodeHandle(int cycle, sAINode *pNode)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    if (pNode->flags & 1) {
        pBikeDetails->lapNo++;
    }
}

/*
================
XAIGetCycleAngleToTarget
================
*/
void XAIGetCycleAngleToTarget(int cycle, f32 checkDistance)
{
}

/*
================
XAIInitILTs
================
*/
void XAIInitILTs(void)
{
    sAILapTime *pIdealLapTimes;

    pIdealLapTimes = gLevelVar.pLevelRes->pIdealLapTimes;

    if (pIdealLapTimes) {
        int i;

        for (i = 0; i < 4; i++) {
            u32 idealLapTime;
            int iltEntry;
            sAIBikeDetails *pBikeDetails;

            pBikeDetails = &gAIVar.raceAIBikeDetails[i];

            iltEntry = i;

            idealLapTime = (pIdealLapTimes[iltEntry].minutes * 60 + pIdealLapTimes[iltEntry].seconds) * 1000;

            pBikeDetails->idealLapTime = idealLapTime;
        }
    }
}

/*
================
XAIDebugDisplay
================
*/
void XAIDebugDisplay(void)
{
    XAIDebugNodeRenderAll();
}

f32 gAIDEBUG_Y_Adjust = 0.0f;

/*
================
XAIDebug_PS2DrawStrip
================
*/
void XAIDebug_PS2DrawStrip(sVec3 *vertsList, s32 color, u8 flag)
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

    if (flag) {
        // nothing under this test in the release
    }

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
XAIDebug_PS2DrawLine
================
*/
void XAIDebug_PS2DrawLine(sVec3 *startpos, sVec3 *endpos, sVec3 *line_thickness, u32 color)
{
    sVec3 vlist[4];
    s32 RGBA[4];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    vlist[0].x = startpos->x - line_thickness->x;
    vlist[0].y = startpos->y - line_thickness->y;
    vlist[0].z = startpos->z - line_thickness->z;

    vlist[1].x = startpos->x + line_thickness->x;
    vlist[1].y = startpos->y + line_thickness->y;
    vlist[1].z = startpos->z + line_thickness->z;

    vlist[2].x = endpos->x - line_thickness->x;
    vlist[2].y = endpos->y - line_thickness->y;
    vlist[2].z = endpos->z - line_thickness->z;

    vlist[3].x = endpos->x + line_thickness->x;
    vlist[3].y = endpos->y + line_thickness->y;
    vlist[3].z = endpos->z + line_thickness->z;

    XAIDebug_PS2DrawStrip(vlist, color, 0);
}

f32 AIDEBUG_SIZE = 1.0f;

f32 AIDEBUG_THICK = 0.05f;

f32 targetSpeed = 20.0f;

f32 gSplineFrac = 0.0f;

f32 gBlobFrac = 0.0f;

f32 AB_SPLINE_SCALER = 1.0f;

/*
================
XAIDebugNodeRender
================
*/
void XAIDebugNodeRender(sVec3 *pPos, sMat33 *pOrientation, int flag)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sVec3 nodeShape[] = {
        { 0.0f, 0.0f, AIDEBUG_THICK },
        { 0.0f, AIDEBUG_SIZE * 2.0f, -AIDEBUG_THICK },
        { AIDEBUG_THICK, 0.0f, 0.0f },
        { -AIDEBUG_THICK, AIDEBUG_SIZE * 2.0f, 0.0f },
        { -AIDEBUG_SIZE, AIDEBUG_SIZE, AIDEBUG_THICK },
        { AIDEBUG_SIZE, AIDEBUG_SIZE, -AIDEBUG_THICK },
        { -AIDEBUG_SIZE, AIDEBUG_SIZE + AIDEBUG_THICK, 0.0f },
        { AIDEBUG_SIZE, AIDEBUG_SIZE - AIDEBUG_THICK, 0.0f },
        { AIDEBUG_THICK, AIDEBUG_SIZE, -AIDEBUG_SIZE },
        { -AIDEBUG_THICK, AIDEBUG_SIZE, AIDEBUG_SIZE },
        { 0.0f, AIDEBUG_SIZE + AIDEBUG_THICK, -AIDEBUG_SIZE },
        { 0.0f, AIDEBUG_SIZE - AIDEBUG_THICK, AIDEBUG_SIZE }
    };
    s32 colour;
    int lineCount;

    lineCount = 6;

    for (i = 0; i < lineCount; i++) {
        sVec3 vlist[4];
        s32 RGBA[4];    // unused in the original as well: the debug info and the stack frame have it

        vlist[0].x = nodeShape[i * 2].x;
        vlist[0].y = nodeShape[i * 2].y;
        vlist[0].z = nodeShape[i * 2].z;

        Vec3_Add(vlist, vlist, pPos);

        vlist[1].x = nodeShape[i * 2].x;
        vlist[1].y = nodeShape[i * 2 + 1].y;
        vlist[1].z = nodeShape[i * 2].z;

        Vec3_Add(&vlist[1], &vlist[1], pPos);

        vlist[2].x = nodeShape[i * 2 + 1].x;
        vlist[2].y = nodeShape[i * 2].y;
        vlist[2].z = nodeShape[i * 2 + 1].z;

        Vec3_Add(&vlist[2], &vlist[2], pPos);

        vlist[3].x = nodeShape[i * 2 + 1].x;
        vlist[3].y = nodeShape[i * 2 + 1].y;
        vlist[3].z = nodeShape[i * 2 + 1].z;

        Vec3_Add(&vlist[3], &vlist[3], pPos);

        switch (flag) {
        case 0:
            colour = -1;
            break;
        case 1:
            colour = -16776961;
            break;
        default:
            UASSERT(8828, 1==0);
            break;
        }
        XAIDebug_PS2DrawStrip(vlist, colour, 0);
    }
}

/*
================
XAI_RenderSplineAIInfo
================
*/
void XAI_RenderSplineAIInfo(void)
{
    sVec3 line_thickness = { 0.0f, 0.1f, 0.0f };
    sVec3 line_thickness2 = { 0.0f, 0.2f, 0.0f };
    sVec3 dist;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sVec3 splinePos;
    sVec3 splineOldPos = { 0 };
    sVec3 dir = { 0 };
    sVec3 SplineStartPos;
    f32 splineLength;
    f32 splineFrac;

    XAI_Debug_UpdateBlob(&gAIDEBUG_TargetNodePos[1], -65536, 1.75f, 0);
    XAI_Debug_UpdateBlob(&gAIDEBUG_LastNodePos[1], -16711681, 1.75f, 0);

    XAI_Debug_UpdateBlob(&gAIDEBUG_AISplineLookAheadTargetPos[1], -16711681, 0.5f, 0);

    XAIDebug_PS2DrawLine(&gAIDEBUG_AISplineLookAheadTargetPos[1], &gAIDEBUG_BikePos[1], &line_thickness2, 0xFF0000FF);

    XAIDebug_PS2DrawLine(&gAIDEBUG_AISplinePos[1], &gAIDEBUG_AISplineLookAheadTargetPos[1], &line_thickness,
            0xFF00FFFF);

    splineLength = gAIVar.raceAIBikeDetails[1].node2nodeDistance;
    gSplineFrac = gAIVar.raceAIBikeDetails[1].splineFrac1;

    splineFrac = 5.0f / splineLength;

    SplineStartPos.x = gAIDEBUG_LastNodePos[1].x;
    SplineStartPos.y = gAIDEBUG_LastNodePos[1].y;
    SplineStartPos.z = gAIDEBUG_LastNodePos[1].z;

    while (gSplineFrac < 1.0f) {
        gSplineFrac += splineFrac;

        if (gSplineFrac > 1.0f) {
            gSplineFrac = 1.0f;
        }

        SplineGetPos(gAIVar.raceAIBikeDetails[1].pCurrSpline, &splinePos, gSplineFrac);

        XAIDebug_PS2DrawLine(&SplineStartPos, &splinePos, &line_thickness, 0xFFFF5555);

        Vec3_Copy(&SplineStartPos, &splinePos);
    }

    gSplineFrac = 0.0f;
}

/*
================
XAIDebug_PS2SplineRender
================
*/
void XAIDebug_PS2SplineRender(void)
{
    int i = 0;
}

/*
================
XAIDebugNodeRenderAll
================
*/
void XAIDebugNodeRenderAll(void)
{
    sAINodes *pAINodes;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sAINode *pStartNode = NULL;

    pAINodes = gAIVar.pAINodes;

    if (pAINodes) {
        pStartNode = XAINodeGetFlaggedNode(1);

        XAIDebug_PS2SplineRender();
    }
}

/*
================
XAINearestPlayerDistance
================
*/
f32 XAINearestPlayerDistance(int cycle)
{
    return 0.0f;
}

/*
================
XAIPhysicsSplineHandover
================
*/
void XAIPhysicsSplineHandover(int cycle)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    pBikeDetails->pLastSpline = NULL;
}

/*
================
XAIPhysicsCheckSplineHandover
================
*/
void XAIPhysicsCheckSplineHandover(int cycle)
{
    sAIBikeDetails *pBikeDetails;

    pBikeDetails = &gAIVar.raceAIBikeDetails[cycle];

    pBikeDetails->pLastSpline = NULL;
}

/*
================
ScriptFnChangeBikeILT
================
*/
s32 ScriptFnChangeBikeILT(sScriptParameters *pParams)
{
    UASSERT(9205, pParams->numValidParams == 2);

    UASSERT(9207, 1==0);

    return 1;
}

sLevelViewer gLevelViewer;

sAIClass gAIVar;

u8 gAIDEBUG_BreakPoint;

sVec3 gAIDEBUG_SplinePos[4];

sVec3 gAIDEBUG_SplineLookAheadPos[4];

s32 gAIDEBUG_BikeColour[4];

sVec3 gAIDEBUG_TargetNodePos[4];

sVec3 gAIDEBUG_LastNodePos[4];

sVec3 gAIDEBUG_BikePos[4];

sVec3 gAIDEBUG_AISplinePos[4];

sVec3 gAIDEBUG_AISplineLookAheadPos[4];

sVec3 gAIDEBUG_AISplineLookAheadTargetPos[4];

sVec3 gAIDEBUG_RayStart[4];

sVec3 gAIDEBUG_RayEnd[4];
