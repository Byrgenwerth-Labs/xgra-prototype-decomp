// Anim_obj.c -- animated objects: loads one, builds its parts and draws them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "anim_internal_ps2.h"

sAnimObjClass gAnimObjVar;

/*
================
AnimObjInit
================
*/
void AnimObjInit(void)
{
    sAnimObjClass *pAnimObjVar = &gAnimObjVar;

    pAnimObjVar->pAnimOutput = (sAnimOutput *) 0x70000000;
    memset(pAnimObjVar->pAnimOutput, 0, sizeof(*pAnimObjVar->pAnimOutput));

    pAnimObjVar->dbgFlags.bBaseSkel = 0;
    pAnimObjVar->dbgFlags.bBaseSkin = 0;
    pAnimObjVar->dbgFlags.bSkel = 0;
    pAnimObjVar->dbgFlags.bSkin = 1;
}

/*
================
AnimObjTerm
================
*/
void AnimObjTerm(void)
{
    sAnimObjClass *pAnimObjVar = &gAnimObjVar;
}

/*
================
AnimObjRender
================
*/
void AnimObjRender(sAnimData *pAnimData, sAnimCtrl *pAnimCtrl, sVec3 *pPos, sMat33 *pMat, tTime t,
        sAnimMod *pAnimMod)
{
    sAnimObjClass *pAnimObjVar = &gAnimObjVar;
    s32 sk;

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    AnimOutputFrame(pAnimObjVar->pAnimOutput, pAnimCtrl, t, pPos, pMat, pAnimMod);

    if (pAnimData->type == ANIM_OBJ_SKIN) {
        if (pAnimObjVar->dbgFlags.bSkin) {
            for (sk = 0; sk < pAnimData->pSkins->numSkins; sk++) {
                AnimRender(pAnimData->pSkins->pAnimSkin[sk], pAnimObjVar->pAnimOutput, NULL);
            }
        }
        return;
    }
    if (pAnimData->type == ANIM_OBJ_RIGID) {
        s32 nodeIdx;
        sMat44 *pMat;
        sAnimSkel *pSkel;

        pSkel = pAnimData->pAnimSkel;

        XMatrixMode(X_MODEL);
        XPushMatrix();

        for (nodeIdx = 0; nodeIdx < pAnimObjVar->pAnimOutput->numNodes; nodeIdx++) {
            pMat = &pAnimObjVar->pAnimOutput->aMat[nodeIdx];

            XLoadIdentity();
            XMultMatrix44(pMat);
            XRenderObject((sXMD *) pAnimData->pSkins->pAnimSkin[nodeIdx]);
        }

        XPopMatrix();
    }
}

/*
================
AnimObjRenderXG
================
*/
void AnimObjRenderXG(sAnimData *pAnimData, sAnimCtrl *pAnimCtrl, sVec3 *pPos, sMat33 *pMat, tTime t,
        sAnimMod *pAnimMod)
{
    sAnimObjClass *pAnimObjVar = &gAnimObjVar;
    s32 sk;

    AnimOutputFrame(pAnimObjVar->pAnimOutput, pAnimCtrl, t, pPos, pMat, pAnimMod);

    if (pAnimData->type == ANIM_OBJ_SKIN) {
        if (pAnimObjVar->dbgFlags.bSkin) {
            for (sk = 0; sk < pAnimData->pSkins->numSkins; sk++) {
                AnimRender(pAnimData->pSkins->pAnimSkin[sk], pAnimObjVar->pAnimOutput, NULL);
            }
        }
        return;
    }
    if (pAnimData->type == ANIM_OBJ_RIGID) {
        s32 nodeIdx;
        sMat44 *pMat;
        sAnimSkel *pSkel;

        pSkel = pAnimData->pAnimSkel;

        XMatrixMode(X_MODEL);

        for (nodeIdx = 0; nodeIdx < pAnimObjVar->pAnimOutput->numNodes; nodeIdx++) {
            XPushMatrix();

            pMat = &pAnimObjVar->pAnimOutput->aMat[nodeIdx];

            XMultMatrix44(pMat);
            XRenderObject((sXMD *) pAnimData->pSkins->pAnimSkin[nodeIdx]);

            XPopMatrix();
        }
    }
}
