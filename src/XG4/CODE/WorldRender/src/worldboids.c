// worldboids.c -- flocks of boids: moves them as a group and draws them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "main/inc/xg4camera.h"
#include "utility/inc/utility.h"
#include "main/inc/xai.h"

/*
================
WorldBoidsInit
================
*/
void WorldBoidsInit(void)
{
    s32 numFlocks = 0;
    s32 numBoids = 0;
    s32 numObstacles = 0;
    sBoidFlock *pFlock = NULL;
    sBoid *pBoid = NULL;
    sBoidObstacle *pBoidObstacle = NULL;

    gBoids.InfluenceRadius = 20.0f;

    gBoids.CollisionFraction = 0.8f;
    gBoids.InvCollisionFraction = 1.0f / (1.0f - gBoids.CollisionFraction);

    gBoids.NormalSpeed = 0.1f;
    gBoids.AngleTweak = 0.02f;
    gBoids.PitchToSpeedRatio = 0.002f;

    gBoids.SeparationScale = 0.05f;
    gBoids.AlignmentScale = 0.1f;
    gBoids.CohesionScale = 1.0f;
    gBoids.MigratoryScale = 0.4f;
    gBoids.ObstacleScale = 1.0f;

    gBoids.bSeparation = false;
    gBoids.bAlignment = false;
    gBoids.bCohesion = false;
    gBoids.bMigratory = false;
    gBoids.bObstacle = false;

    gBoids.NumFlocks = 2;

    for (numFlocks = 0; numFlocks < gBoids.NumFlocks; numFlocks++) {
        pFlock = &gBoids.pFlock[numFlocks];
        UASSERT(115, pFlock!=NULL);

        if (numFlocks == 0) {
            pFlock->goal.x = -920.0f;
            pFlock->goal.y = 766.0f;
            pFlock->goal.z = -1055.0f;
        }

        pFlock->NumBoids = 50;
        pFlock->NumObstacles = 2;

        if (numFlocks == 1) {
            pFlock->goal.x = 280.0f;
            pFlock->goal.y = 126.0f;
            pFlock->goal.z = 310.0f;
        }

        UASSERT(138, pFlock->NumBoids<=MAX_BOIDS_IN_FLOCK);
        for (numBoids = 0; numBoids < pFlock->NumBoids; numBoids++) {
            pBoid = &pFlock->pBoid[numBoids];
            UASSERT(142, pBoid!=NULL);
            memset(pBoid, 0, sizeof(*pBoid));

            Mat44_SetIdentity((sMat44 *) pBoid);

            pBoid->speed = 0.1f;
            pBoid->Pos.x = rand() % 200 + pFlock->goal.x;
            pBoid->Pos.y = rand() % 200 + pFlock->goal.y;
            pBoid->Pos.z = rand() % 200 + pFlock->goal.z;

            pBoid->Dir.x = rand() % 200;
            pBoid->Dir.y = rand() % 200;
            pBoid->Dir.z = rand() % 200;
            Vec3_Normalise(&pBoid->Dir);
        }

        for (numObstacles = 0; numObstacles < pFlock->NumObstacles; numObstacles++) {
            pBoidObstacle = &pFlock->pBoidObstacle[numObstacles];
            UASSERT(162, pBoidObstacle!=NULL);
            pBoidObstacle->radius = rand() % 100 / 100.0f;
            pBoidObstacle->Pos.x = rand() % 250 + pFlock->goal.x;
            pBoidObstacle->Pos.y = rand() % 250 + pFlock->goal.y;
            pBoidObstacle->Pos.z = rand() % 250 + pFlock->goal.z;
        }
    }
}

/*
================
WorldBoidsUpdateAll
================
*/
void WorldBoidsUpdateAll(f32 ElapsedTime)
{
    s32 i;

    for (i = 0; i < gBoids.NumFlocks; i++) {
        WorldBoidsUpdateFlock(&gBoids.pFlock[i], ElapsedTime);
    }
}

/*
================
WorldBoidsUpdateFlock
================
*/
void WorldBoidsUpdateFlock(sBoidFlock *pFlock, f32 ElapsedTime)
{
    int i;
    int j;
    static f32 chuff = 0.0f;
    sVec3 Diff;
    sVec3 temp;
    sVec3 force;
    sVec3 offset;
    sVec3 delta;
    f32 dist;
    f32 ObRadius;
    f32 Mag;
    f32 dot;
    sMat44 matTrans;
    sMat44 rotmat;
    sMat33 matTemp2;

    UASSERT(210, pFlock!=NULL);

    if (gBoids.bActivateBoids == 0) {
        return;
    }

    for (i = 0; i < pFlock->NumBoids; i++) {
        for (j = i + 1; j < pFlock->NumBoids; j++) {
            Diff.x = pFlock->pBoid[i].Pos.x - pFlock->pBoid[j].Pos.x;
            Diff.y = pFlock->pBoid[i].Pos.y - pFlock->pBoid[j].Pos.y;
            Diff.z = pFlock->pBoid[i].Pos.z - pFlock->pBoid[j].Pos.z;

            dist = Vec3_Len(&Diff);

            gBoids.DistLookUp[i][j] = gBoids.DistLookUp[j][i] = dist;
        }

        gBoids.DistLookUp[i][j] = 0.0f;

        pFlock->pBoid[i].SeparationForce.x = 0.0f;
        pFlock->pBoid[i].SeparationForce.y = 0.0f;
        pFlock->pBoid[i].SeparationForce.z = 0.0f;
        pFlock->pBoid[i].AlignmentForce.x = 0.0f;
        pFlock->pBoid[i].AlignmentForce.y = 0.0f;
        pFlock->pBoid[i].AlignmentForce.z = 0.0f;

        pFlock->pBoid[i].CohesionForce.x = 0.0f;
        pFlock->pBoid[i].CohesionForce.y = 0.0f;
        pFlock->pBoid[i].CohesionForce.z = 0.0f;

        pFlock->pBoid[i].MigratoryForce.x = 0.0f;
        pFlock->pBoid[i].MigratoryForce.y = 0.0f;
        pFlock->pBoid[i].MigratoryForce.z = 0.0f;

        pFlock->pBoid[i].ObstacleForce.x = 0.0f;
        pFlock->pBoid[i].ObstacleForce.y = 0.0f;
        pFlock->pBoid[i].ObstacleForce.z = 0.0f;

        pFlock->pBoid[i].NumNeighbors = 0;
    }

    for (i = 0; i < pFlock->NumBoids; i++) {
        for (j = i + 1; j < pFlock->NumBoids; j++) {
            Diff.x = pFlock->pBoid[i].Pos.x - pFlock->pBoid[j].Pos.x;
            Diff.y = pFlock->pBoid[i].Pos.y - pFlock->pBoid[j].Pos.y;
            Diff.z = pFlock->pBoid[i].Pos.z - pFlock->pBoid[j].Pos.z;

            dist = Vec3_Len(&Diff);

            if (dist < gBoids.InfluenceRadius) {
                temp.x = Diff.x / (dist * dist);
                temp.y = Diff.y / (dist * dist);
                temp.z = Diff.z / (dist * dist);
                Vec3_AddEq(&pFlock->pBoid[i].SeparationForce, &temp);
                Vec3_SubEq(&pFlock->pBoid[j].SeparationForce, &temp);

                temp.x = pFlock->pBoid[j].Dir.x / dist;
                temp.y = pFlock->pBoid[j].Dir.y / dist;
                temp.z = pFlock->pBoid[j].Dir.z / dist;
                Vec3_AddEq(&pFlock->pBoid[i].AlignmentForce, &temp);

                temp.x = pFlock->pBoid[i].Dir.x / dist;
                temp.y = pFlock->pBoid[i].Dir.y / dist;
                temp.z = pFlock->pBoid[i].Dir.z / dist;
                Vec3_AddEq(&pFlock->pBoid[j].AlignmentForce, &temp);

                Vec3_AddEq(&pFlock->pBoid[i].CohesionForce, &pFlock->pBoid[j].Pos);
                Vec3_AddEq(&pFlock->pBoid[j].CohesionForce, &pFlock->pBoid[i].Pos);

                pFlock->pBoid[i].NumNeighbors++;
                pFlock->pBoid[j].NumNeighbors++;
            }
        }

        for (j = 0; j < pFlock->NumObstacles; j++) {
            if (gBoids.bShowDebugBoids) {
                DebugDrawSphere(&pFlock->pBoidObstacle[j].Pos, pFlock->pBoidObstacle[j].radius * 25.0f, false, 255, 0,
                        0);
            }

            Diff.x = pFlock->pBoid[i].Pos.x - pFlock->pBoidObstacle[j].Pos.x;
            Diff.y = pFlock->pBoid[i].Pos.y - pFlock->pBoidObstacle[j].Pos.y;
            Diff.z = pFlock->pBoid[i].Pos.z - pFlock->pBoidObstacle[j].Pos.z;

            ObRadius = pFlock->pBoidObstacle[j].radius * 1.5f;

            if (Vec3_Dot(&Diff, &pFlock->pBoid[i].Dir) > 0.0f) {
                continue;
            }
            dist = Vec3_Len(&Diff) - ObRadius;

            if (dist < gBoids.InfluenceRadius) {
                Diff.x /= dist;
                Diff.y /= dist;
                Diff.z /= dist;

                dist -= ObRadius;
                if (dist < 0.01f) {
                    dist = 0.01f;
                }

                Vec3_AddEq(&pFlock->pBoid[i].ObstacleForce, &Diff);
            }
        }

        if (pFlock->pBoid[i].NumNeighbors) {
            pFlock->pBoid[i].CohesionForce.x /= pFlock->pBoid[i].NumNeighbors;
            pFlock->pBoid[i].CohesionForce.y /= pFlock->pBoid[i].NumNeighbors;
            pFlock->pBoid[i].CohesionForce.z /= pFlock->pBoid[i].NumNeighbors;

            Diff.x = pFlock->pBoid[i].CohesionForce.x - pFlock->pBoid[i].Pos.x;
            Diff.y = pFlock->pBoid[i].CohesionForce.y - pFlock->pBoid[i].Pos.y;
            Diff.z = pFlock->pBoid[i].CohesionForce.z - pFlock->pBoid[i].Pos.z;
            Mag = Vec3_Len(&Diff);

            if (Mag > 0.0f) {
                pFlock->pBoid[i].CohesionForce.x = Diff.x / Mag;
                pFlock->pBoid[i].CohesionForce.y = Diff.y / Mag;
                pFlock->pBoid[i].CohesionForce.z = Diff.z / Mag;
            } else {
                Vec3_Zero(&pFlock->pBoid[i].CohesionForce);
            }
        }

        if (pFlock->pBoid[i].NumNeighbors) {
            pFlock->pBoid[i].AlignmentForce.x /= pFlock->pBoid[i].NumNeighbors;
            pFlock->pBoid[i].AlignmentForce.y /= pFlock->pBoid[i].NumNeighbors;
            pFlock->pBoid[i].AlignmentForce.z /= pFlock->pBoid[i].NumNeighbors;

            Mag = Vec3_Len(&pFlock->pBoid[i].AlignmentForce);

            if (Mag > 0.0f) {
                pFlock->pBoid[i].AlignmentForce.x /= Mag;
                pFlock->pBoid[i].AlignmentForce.y /= Mag;
                pFlock->pBoid[i].AlignmentForce.z /= Mag;

                Diff.x = pFlock->pBoid[i].AlignmentForce.x - pFlock->pBoid[i].Dir.x;
                Diff.y = pFlock->pBoid[i].AlignmentForce.y - pFlock->pBoid[i].Dir.y;
                Diff.z = pFlock->pBoid[i].AlignmentForce.z - pFlock->pBoid[i].Dir.z;

                pFlock->pBoid[i].AlignmentForce.x = Diff.x / Mag;
                pFlock->pBoid[i].AlignmentForce.y = Diff.y / Mag;
                pFlock->pBoid[i].AlignmentForce.z = Diff.z / Mag;
            }
        }

        pFlock->pBoid[i].MigratoryForce.x = pFlock->goal.x - pFlock->pBoid[i].Pos.x;
        pFlock->pBoid[i].MigratoryForce.y = pFlock->goal.y - pFlock->pBoid[i].Pos.y;
        pFlock->pBoid[i].MigratoryForce.z = pFlock->goal.z - pFlock->pBoid[i].Pos.z;
        Vec3_Normalise(&pFlock->pBoid[i].MigratoryForce);
    }

    for (i = 0; i < pFlock->NumBoids; i++) {
        Vec3_Zero(&force);
        if (gBoids.bObstacle == false) {
            Vec3_AddEq(&force, &pFlock->pBoid[i].ObstacleForce);
        }
        if (gBoids.bSeparation == false) {
            Vec3_AddEq(&force, &pFlock->pBoid[i].SeparationForce);
        }
        if (gBoids.bCohesion == false) {
            Vec3_AddEq(&force, &pFlock->pBoid[i].CohesionForce);
        }
        if (gBoids.bMigratory == false) {
            Vec3_AddEq(&force, &pFlock->pBoid[i].MigratoryForce);
        }
        if (gBoids.bAlignment == false) {
            temp.x = pFlock->pBoid[i].AlignmentForce.x * gBoids.AlignmentScale;
            temp.y = pFlock->pBoid[i].AlignmentForce.y * gBoids.AlignmentScale;
            temp.z = pFlock->pBoid[i].AlignmentForce.z * gBoids.AlignmentScale;
            Vec3_AddEq(&force, &temp);
        }

        Mag = Vec3_Len(&force);
        if (Mag > 1.0f) {
            force.x /= Mag;
            force.y /= Mag;
            force.z /= Mag;
        }

        if (force.y > 0.01f) {
            pFlock->pBoid[i].pitch += gBoids.AngleTweak;
            if (pFlock->pBoid[i].pitch > 0.8f) {
                pFlock->pBoid[i].pitch = 0.8f;
            }
        } else if (force.y < -0.01f) {
            pFlock->pBoid[i].pitch -= gBoids.AngleTweak;
            if (pFlock->pBoid[i].pitch < -0.8f) {
                pFlock->pBoid[i].pitch = -0.8f;
            }
        } else {
            pFlock->pBoid[i].pitch *= 0.98f;
        }

        pFlock->pBoid[i].speed -= pFlock->pBoid[i].pitch * gBoids.PitchToSpeedRatio;

        pFlock->pBoid[i].speed = (pFlock->pBoid[i].speed - gBoids.NormalSpeed) * 0.99f + gBoids.NormalSpeed;

        if (pFlock->pBoid[i].speed < gBoids.NormalSpeed / 2.0f) {
            pFlock->pBoid[i].speed = gBoids.NormalSpeed / 2.0f;
        }
        if (pFlock->pBoid[i].speed > gBoids.NormalSpeed * 5.0f) {
            pFlock->pBoid[i].speed = gBoids.NormalSpeed * 5.0f;
        }

        offset.x = force.x;
        offset.y = force.y;
        offset.z = force.z;

        offset.y = 0.0f;

        delta.x = pFlock->pBoid[i].Dir.x;
        delta.y = pFlock->pBoid[i].Dir.y;
        delta.z = pFlock->pBoid[i].Dir.z;

        if (Vec3_Len(&offset) > 0.0f) {
            Vec3_Normalise(&offset);
        }

        dot = Vec3_Dot(&offset, &delta);

        if (dot > 0.7f) {
            dot -= 0.7f;
            pFlock->pBoid[i].speed += dot * 0.005f;
        }

        Vec3_Cross(&offset, &offset, &delta);

        dot = (1.0f - dot) / 2.0f * 0.07f;
        if (offset.y > 0.05f) {
            pFlock->pBoid[i].dyaw = (pFlock->pBoid[i].dyaw * 19.0f + dot) * 0.05f;
        } else {
            if (offset.y < -0.05f) {
                pFlock->pBoid[i].dyaw = (pFlock->pBoid[i].dyaw * 19.0f - dot) * 0.05f;
            } else {
                pFlock->pBoid[i].dyaw *= 0.98f;
            }
        }
        pFlock->pBoid[i].yaw += pFlock->pBoid[i].dyaw;
        pFlock->pBoid[i].roll = -pFlock->pBoid[i].dyaw * 20.0f;

        matTrans.Xx = 1.0f;
        matTrans.Yx = 0.0f;
        matTrans.Zx = 0.0f;
        matTrans.Wx = pFlock->pBoid[i].Pos.x;
        matTrans.Xy = 0.0f;
        matTrans.Yy = 1.0f;
        matTrans.Zy = 0.0f;
        matTrans.Wy = pFlock->pBoid[i].Pos.y;
        matTrans.Xz = 0.0f;
        matTrans.Yz = 0.0f;
        matTrans.Zz = 1.0f;
        matTrans.Wz = pFlock->pBoid[i].Pos.x;
        matTrans.Xw = 0.0f;
        matTrans.Yw = 0.0f;
        matTrans.Zw = 0.0f;
        matTrans.Ww = 1.0f;

        Mat33_SetRotYXZFloat(&matTemp2, pFlock->pBoid[i].pitch, pFlock->pBoid[i].yaw, pFlock->pBoid[i].roll);

        Mat44_SetIdentity(&rotmat);
        Mat44_SetFromMat33(&rotmat, &matTemp2);

        Mat44_Mul(&pFlock->pBoid[i].Mat, &rotmat, &matTrans);

        pFlock->pBoid[i].Dir.x = pFlock->pBoid[i].Mat.Zx;
        pFlock->pBoid[i].Dir.y = pFlock->pBoid[i].Mat.Zy;
        pFlock->pBoid[i].Dir.z = pFlock->pBoid[i].Mat.Zz;

        pFlock->pBoid[i].Pos.x += pFlock->pBoid[i].Dir.x * pFlock->pBoid[i].speed * 100.0f * ElapsedTime;
        pFlock->pBoid[i].Pos.y += pFlock->pBoid[i].Dir.y * pFlock->pBoid[i].speed * 100.0f * ElapsedTime;
        pFlock->pBoid[i].Pos.z += pFlock->pBoid[i].Dir.z * pFlock->pBoid[i].speed * 100.0f * ElapsedTime;

        if (gBoids.bShowDebugBoids) {
            DebugDrawSphere(&pFlock->pBoid[i].Pos, 4.0f, false, 255, 255, 255);
        }

        WorldRenderInsertNonSortObject(&pFlock->pBoid[i], RenderBoid);
    }

    if (gBoids.bShowDebugBoids) {
        DebugDrawSphere(&pFlock->goal, 4.0f, false, 255, 0, 0);
    }
}

/*
================
RenderBoid
================
*/
void RenderBoid(sBoid *pBoid)
{
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();
    XTranslate(pBoid->Pos.x, pBoid->Pos.y, pBoid->Pos.z);

    XRenderObject(*gLevelVar.pLevelRes->pSplineAnims->pSplineAnims->ppXMDs);
    XPopMatrix();
}

/*
================
WorldBoidsRenderProcess
================
*/
void WorldBoidsRenderProcess(void)
{
}

/*
================
WorldBoidsTerm
================
*/
void WorldBoidsTerm(void)
{
}

sLevelViewer gLevelViewer;

sBoidWorld gBoids;

u8 gAIDEBUG_BreakPoint;
