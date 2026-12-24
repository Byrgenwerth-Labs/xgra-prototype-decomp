// worldsplineanim.c -- objects that move along a spline

#include "common.h"
#include "utility/inc/utility.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "main/inc/xg4camera.h"
#include "main/inc/xai.h"

/*
================
DebugSplineAnimRender
================
*/
void DebugSplineAnimRender(sSpline *pSpline, f32 res, u8 r, u8 g, u8 b, u8 a)
{
    f32 i;
    sVec3 newpos;

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    XBegin(X_LINES);
    for (i = res; i <= 1.0f; i += res) {
        SplineGetPos(pSpline, &newpos, i);
        XColor(r, g, b, a);
        XVertex(newpos.x, newpos.y, newpos.z);
        SplineGetPos(pSpline, &newpos, i + res);
        XColor(r, g, b, a);
        XVertex(newpos.x, newpos.y, newpos.z);
    }

    XEnd();
}

/*
================
WorldSplineAnimInit
================
*/
void WorldSplineAnimInit(u64 time)
{
    s32 i = 0;
    s32 ct;
    f32 splineLen;
    f32 speed;
    u64 duration;
    sSplineAnimResource *pAnims;

    pAnims = gLevelVar.pLevelRes->pSplineAnims;
    if (!pAnims) {
        return;
    }

    do {
        MemDEBUGBlockAllocLo((memHandle *) &pAnims->pSplineAnims[i], 120,
                "X:/Dev/XG4/CODE/WorldRender/src/worldsplineanim.c", 123);
        UASSERT(124, pAnims->pSplineAnims[i].pSplineAnim!=NULL);
        memset(pAnims->pSplineAnims[i].pSplineAnim, 0, sizeof(*pAnims->pSplineAnims[i].pSplineAnim));
        pAnims->pSplineAnims[i].pMat = &pAnims->pSplineAnims[i].pSplineAnim->mat;

        WorldSplineAnimSetup(pAnims->pSplineAnims[i].pSplineAnim);

        duration = (u64) pAnims->pSplineAnims[i].Duration * 1000000;

        speed = 30.0f;
        splineLen = SplineGetLength(pAnims->pSplineAnims[i].pSpline);
        duration = (splineLen * 1000000.0f / speed);

        WorldSplineAnimPlay(pAnims->pSplineAnims[i].pSplineAnim, pAnims->pSplineAnims[i].pSpline,
                pAnims->pSplineAnims[i].StartPercentage, duration, time);

        for (ct = 0; ct < 4; ct++) {
            if (pAnims->pSplineAnims[i].pVeffectRes[ct]) {
                sVec3 normTemp = { 0.0f, 0.0f, 1.0f };
                sVec3 offsetTemp = { 0 };

                pAnims->pSplineAnims[i].pVeffect[ct] =
                        VeffectAdd((u32) pAnims->pSplineAnims[i].pVeffectRes[ct], &pAnims->pSplineAnims[i], &offsetTemp,
                        &normTemp, 6, &pAnims->pSplineAnims[i].pVeffect[ct], 0);
            }
        }

        if (i & 1) {
            pAnims->pSplineAnims[i].pSplineAnim->glowColor.r = 1.0f;
        } else {
            pAnims->pSplineAnims[i].pSplineAnim->glowColor.g = 1.0f;
        }

        i++;
    } while (pAnims->pSplineAnims[i].pSpline);
}

/*
================
WorldSplineAnimUpdateProcess
================
*/
void WorldSplineAnimUpdateProcess(sGameClass *pGameVar)
{
    s32 i = 0;
    sSplineAnimResource *pAnims = NULL;

    switch (pGameVar->gameState) {
    case GAME_STATE_RACE:
        break;
    default:
        return;
    }

    pAnims = gLevelVar.pLevelRes->pSplineAnims;

    if (!pAnims) {
        return;
    }

    do {
        WorldSplineAnimUpdate(pAnims->pSplineAnims[i].pSplineAnim, pGameVar->gameTime);
        i++;
    } while (pAnims->pSplineAnims[i].pSpline);
}

/*
================
WorldSplineAnimRenderProcess
================
*/
void WorldSplineAnimRenderProcess(void)
{
    s32 i = 0;
    s32 c = 0;
    sSplineAnimResource *pAnims = gLevelVar.pLevelRes->pSplineAnims;
    sXMDSplineAnim *pCurrAnim = NULL;

    if (!pAnims) {
        return;
    }

    do {
        pCurrAnim = &pAnims->pSplineAnims[i];
        UASSERT(232, pCurrAnim->pSpline!=NULL);

        if (gWorldRender.bShowDebugSplines == 1) {
            DebugSplineAnimRender(pCurrAnim->pSpline, 0.005f, 255, 0, 0, 255);

            for (c = 0; pCurrAnim->pSpline->numKnots > c; c++) {
                DebugDrawSphere(&pCurrAnim->pSpline->pKnot[c].pos, 1.0f, false, 255, 255, 255);
            }

            DebugDrawSphere(&pCurrAnim->pSplineAnim->pos, 10.0f, false, rand() % 255, 255, 0);
        }

        WorldRenderInsertNonSortObject(pCurrAnim, XMDSplineAnimRender);

        i++;
    } while (pAnims->pSplineAnims[i].pSpline);
}

/*
================
XMDSplineAnimRender
================
*/
void XMDSplineAnimRender(sXMDSplineAnim *pCurrAnim)
{
    sLightingData lightData;
    s32 i;
    s32 c = 0;

    UASSERT(267, pCurrAnim!=NULL);

    if (!*pCurrAnim->ppXMDs) {
        float axisLength = 20.0f;
        sVec3 *pPos;
        sMat33 *pMat;

        pPos = &pCurrAnim->pSplineAnim->pos;
        pMat = &pCurrAnim->pSplineAnim->mat;

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XLoadIdentity();

        XBegin(X_LINES);

        XColor(255, 128, 128, 255);
        XVertex(pPos->x, pPos->y, pPos->z);
        XColor(255, 0, 0, 255);
        XVertex(pPos->x + pMat->Xx * axisLength, pPos->y + pMat->Xy * axisLength, pPos->z + pMat->Xz * axisLength);

        XColor(128, 255, 128, 255);
        XVertex(pPos->x, pPos->y, pPos->z);
        XColor(0, 200, 0, 255);
        XVertex(pPos->x + pMat->Yx * axisLength, pPos->y + pMat->Yy * axisLength, pPos->z + pMat->Yz * axisLength);

        XColor(128, 128, 255, 255);
        XVertex(pPos->x, pPos->y, pPos->z);
        XColor(0, 0, 255, 255);
        XVertex(pPos->x + pMat->Zx * axisLength, pPos->y + pMat->Zy * axisLength, pPos->z + pMat->Zz * axisLength);
        XEnd();

        XPopMatrix();

        DebugDrawSphere(&pCurrAnim->pSplineAnim->pos, 3.0f, false, 128, 64, 64);
    }

    DynLightingSetDynamicLight((u32) pCurrAnim, &pCurrAnim->pSplineAnim->pos, 80.0f,
            pCurrAnim->pSplineAnim->glowColor.r, pCurrAnim->pSplineAnim->glowColor.g,
            pCurrAnim->pSplineAnim->glowColor.b);

    DynLightingSelectLights(&pCurrAnim->pSplineAnim->pos, &lightData);
    XEnable(X_LIGHTING);
    XDisable(X_LIGHT_0);
    XDisable(X_LIGHT_1);
    XDisable(X_LIGHT_2);
    XLightingMode(X_LIGHT_DIRECTIONAL);
    XLight(X_LIGHT0, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    XLight(X_LIGHT1, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    XLight(X_LIGHT2, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);
    XLight(X_LIGHT3, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0);

    XEnable(X_CLIPPING);

    for (i = 0; i < lightData.numLights; i++) {
        XEnable(i + 21);
        XLight(i + 1, 10000.0f, lightData.lights[i].direction.x, lightData.lights[i].direction.y,
                lightData.lights[i].direction.z, (lightData.lights[i].color.r * 255.0f),
                (lightData.lights[i].color.g * 255.0f), (lightData.lights[i].color.b * 255.0f));
    }

    XLight(X_LIGHT_AMBIENT, 10000.0f, 1.0f, 1.0f, 1.0f, 60, 60, 60);

    UASSERT(346, DEBUGValidateVec3(&pCurrAnim->pSplineAnim->pos));
    UASSERT(347, DEBUGValidateMat33(&pCurrAnim->pSplineAnim->mat));

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();
    XTranslate(pCurrAnim->pSplineAnim->pos.x, pCurrAnim->pSplineAnim->pos.y, pCurrAnim->pSplineAnim->pos.z);
    XMultMatrix33(&pCurrAnim->pSplineAnim->mat);

    c = 0;

    while (pCurrAnim->ppXMDs[c]) {
        XRenderObject(pCurrAnim->ppXMDs[c]);
        c++;
    }

    XPopMatrix();
    XDisable(X_LIGHTING);
}

/*
================
WorldSplineAnimTerm
================
*/
void WorldSplineAnimTerm(void)
{
    s32 i = 0;
    s32 ct;
    sSplineAnimResource *pAnims;

    pAnims = gLevelVar.pLevelRes->pSplineAnims;
    if (!pAnims) {
        return;
    }

    do {
        for (ct = 0; ct < 4; ct++) {
            if (pAnims->pSplineAnims[i].pVeffect[ct]) {
                VeffectRemove(pAnims->pSplineAnims[i].pVeffect[ct]);
            }
        }

        MemDEBUGBlockFree((memHandle *) &pAnims->pSplineAnims[i], __FILE__,
                395);

        i++;
    } while (pAnims->pSplineAnims[i].pSpline);
}

/*
================
WorldSplineAnimUpdate
================
*/
bool WorldSplineAnimUpdate(sSplineAnim *pSplineAnim, u64 gameTime)
{
    sSpline *pSpline;
    sXMDSplineAnim *pXMDSplineAnim;
    u64 elapsedTime;
    sVec3 forwards;
    sVec3 right;
    sVec3 upwards;
    float t;
    int i;

    UASSERT(421, pSplineAnim);
    UASSERT(422, pSplineAnim->pSpline);

    pSpline = pSplineAnim->pSpline;

    UASSERT(426, pSplineAnim);
    UASSERT(427, 1 /* a test that is always true: its text is not in the executable */);

    if (pSpline) {
        if (pSplineAnim->flags & 1) {
            elapsedTime = gameTime - pSplineAnim->startTime;
            UASSERT(438, 1 /* a test that is always true: its text is not in the executable */);

            t = pSplineAnim->percent + (float) elapsedTime / pSplineAnim->duration;

            t -= floorf(t);

            SplineGetPosVel(pSpline, &pSplineAnim->pos, &pSplineAnim->vel, t);

            pXMDSplineAnim = gLevelVar.pLevelRes->pSplineAnims->pSplineAnims;
            for (i = 0; pXMDSplineAnim[i].pSpline; i++) {
                if (pXMDSplineAnim[i].pSplineAnim == pSplineAnim) {
                    break;
                }
            }
            if (pXMDSplineAnim[i].pSpline && pXMDSplineAnim[i].type == 2) {
                Vec3_Set(&upwards, 0.0f, 1.0f, 0.0f);
                Vec3_Copy(&forwards, &pSplineAnim->vel);
                Vec3_Normalise(&forwards);
                Vec3_Cross(&right, &forwards, &upwards);
                Vec3_Normalise(&right);
                Vec3_Cross(&forwards, &upwards, &right);
                Vec3_Normalise(&forwards);

                UASSERT(468, DEBUGValidateVec3(&right));
                UASSERT(469, DEBUGValidateVec3(&upwards));
                UASSERT(470, DEBUGValidateVec3(&forwards));
            } else {
                Vec3_Copy(&forwards, &pSplineAnim->vel);
                Vec3_Normalise(&forwards);
                Vec3_Set(&upwards, 0.0f, 1.0f, 0.0f);
                Vec3_Cross(&right, &forwards, &upwards);
                Vec3_Normalise(&right);
                Vec3_Cross(&upwards, &right, &forwards);
                Vec3_Normalise(&upwards);

                UASSERT(484, DEBUGValidateVec3(&right));
                UASSERT(485, DEBUGValidateVec3(&upwards));
                UASSERT(486, DEBUGValidateVec3(&forwards));
            }

            *(sVec3 *) &pSplineAnim->mat = right;
            *(sVec3 *) &pSplineAnim->mat.Yx = upwards;
            *(sVec3 *) &pSplineAnim->mat.Zx = forwards;

            UASSERT(493, DEBUGValidateMat33(&pSplineAnim->mat));

            return true;
        }
    }

    return false;
}

/*
================
WorldSplineAnimSetup
================
*/
void WorldSplineAnimSetup(sSplineAnim *pSplineAnim)
{
    UASSERT(510, pSplineAnim!=NULL);
    memset(pSplineAnim, 0, sizeof(*pSplineAnim));
    Mat33_SetIdentity(&pSplineAnim->mat);
}

/*
================
WorldSplineAnimPause
================
*/
void WorldSplineAnimPause(sSplineAnim *pSplineAnim, u64 time)
{
    UASSERT(525, pSplineAnim!=NULL);
    UASSERT(526, !(pSplineAnim->flags & SPLINE_ANIM_FLAGS_PAUSED));

    WorldSplineAnimUpdate(pSplineAnim, time);

    pSplineAnim->flags |= 2;
    pSplineAnim->flags &= 0xFFFFFFFE;
    pSplineAnim->pauseTime = time;
}

/*
================
WorldSplineAnimResume
================
*/
void WorldSplineAnimResume(sSplineAnim *pSplineAnim, u64 time)
{
    UASSERT(544, pSplineAnim!=NULL);
    UASSERT(545, (pSplineAnim->flags & SPLINE_ANIM_FLAGS_PAUSED));

    pSplineAnim->startTime += time - pSplineAnim->pauseTime;

    pSplineAnim->flags |= 1;
    pSplineAnim->flags &= 0xFFFFFFFD;
}

/*
================
WorldSplineAnimPlay
================
*/
void WorldSplineAnimPlay(sSplineAnim *pSplineAnim, sSpline *pSpline, f32 percent, u64 duration, u64 time)
{
    UASSERT(563, pSplineAnim!=NULL);
    UASSERT(564, pSpline!=NULL);
    UASSERT(565, percent >= 0.0f);
    UASSERT(566, percent <= 1.0f);
    UASSERT(567, 1 /* a test that is always true: its text is not in the executable */);

    pSplineAnim->flags = 1;
    pSplineAnim->pSpline = pSpline;
    pSplineAnim->percent = percent;

    pSplineAnim->startTime = time;
    pSplineAnim->pauseTime = 0;
    pSplineAnim->duration = duration;
}

/*
================
WorldSplineAnimStop
================
*/
void WorldSplineAnimStop(sSplineAnim *pSplineAnim, u64 time)
{
    UASSERT(588, pSplineAnim!=NULL);
    UASSERT(589, 1 /* a test that is always true: its text is not in the executable */);

    WorldSplineAnimUpdate(pSplineAnim, time);

    pSplineAnim->flags = 0;
    pSplineAnim->pSpline = NULL;
    pSplineAnim->percent = 0.0f;

    pSplineAnim->startTime = 0;
    pSplineAnim->pauseTime = 0;
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;
