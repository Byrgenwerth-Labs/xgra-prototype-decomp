// veffect.c -- visual effects: explosions, trails, beams, flares and glows, each kind with its setup, update and drawing

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "XG4Camera.h"
#include "maths/inc/plane.h"
#include "XAI.H"
#include "utility.h"
#include "veffect.h"

f32 gScaleX = 1.0f;

f32 gScaleY = 1.0f;

u32 gColour = 0xFF0000;

/*
================
VeffectInit
================
*/
void VeffectInit(void)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;

    if (!MemFragPoolDEBUGCreate(&pVeffectVar->pPool, 10, 480, 452, 0, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 205)) {
        UASSERT(207, 0);
    }

    if (!MemFragPoolDEBUGCreate(&pVeffectVar->pPoolSprite, 10, 480, 104, 0, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
            214)) {
        UASSERT(216, 0);
    }
}

/*
================
VeffectAdd
================
*/
sVeffect *VeffectAdd(u32 veffect, void *pParent, sVec3 *pPos, sVec3 *pNormal, s32 parentType, void *pOriginator,
        s32 flags)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;
    sVeffect *pVeffect;
    sVeffectRes *pVeffectRes;
    s32 ct;
    sVeffectParticleSystem *pPS;

    if (veffect < 50) {
        pVeffectRes = pVeffectVar->pVeffectResList->pVeffectRes[veffect];
    } else {
        pVeffectRes = (sVeffectRes *) veffect;
    }

    pVeffect = MemFragDEBUGCreate(pVeffectVar->pPool, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 248);

    UASSERT(250, pVeffect);

    pVeffect->flags = flags;
    pVeffect->pEdges = NULL;

    switch (pVeffectRes->type) {
    case 4:
    case 15:
        VeffectPolySetup(pVeffect, pVeffectRes->numTextures, 4, pVeffectRes->pMiscInfo);
        break;
    case 12:
        VeffectPolySetup(pVeffect, 1, 4, pVeffectRes->pMiscInfo);
        break;
    case 5:
        {
            sVeffectSpriteChain *pChainRes = pVeffectRes->pMiscInfo;
            sVeffectSpriteChainRun *pSpriteRun;

            VeffectPolySetup(pVeffect, pChainRes->num, 5, pVeffectRes->pMiscInfo);
            pVeffect->spriteTime = pChainRes->segmentAddLifetime;

            pSpriteRun = pVeffect->pMiscPtr;
            pSpriteRun->timeWhenStarted = 0.0f;
            break;
        }
    case 6:
    case 13:
    case 14:
        VeffectPolySetup(pVeffect, pVeffectRes->misc, pVeffectRes->type, pVeffectRes->pMiscInfo);
        break;
    case 7:
        VeffectPolySetup(pVeffect, pVeffectRes->numTextures, 4, pVeffectRes->pMiscInfo);
        break;
    case 8:
        {
            sVeffectEngineCones *pMultiRes = pVeffectRes->pMiscInfo;

            VeffectPolySetup(pVeffect, pMultiRes->numSprites, 6, pVeffectRes->pMiscInfo);
            break;
        }
    case 22:
        {
            sVeffectRocketTrail *pRocketTrailRes = pVeffectRes->pMiscInfo;

            VeffectPolySetup(pVeffect, pRocketTrailRes->maxNodeCount, 22, pVeffectRes->pMiscInfo);
            break;
        }
    case 16:
    case 17:
    case 18:
        break;
    }

    pVeffect->numParticles = pVeffectRes->numParticleSystems;
    for (ct = 0; ct < pVeffect->numParticles; ct++) {
        if (ct == 0) {
            pPS = pVeffectRes->pParticleSystem;
        }
        pVeffect->pParticleSysDef[ct] = pPS;
        pPS++;
    }

    pVeffect->numTextures = pVeffectRes->numTextures;
    pVeffect->pXTX[0] = NULL;
    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        pVeffect->pXTX[ct] = pVeffectRes->pXTX[ct];
    }

    pVeffect->pMiscInfo = pVeffectRes->pMiscInfo;

    pVeffect->type = pVeffectRes->type;
    pVeffect->currentTime = 0.0f;
    pVeffect->totalTime = 0.0f;
    pVeffect->lifetime = pVeffectRes->lifetime;
    pVeffect->repeater = pVeffectRes->repeater;
    pVeffect->miscTime = 0.0f;
    pVeffect->colourScale = 0xFFFFFFFF;
    pVeffect->colourOverride = 0;

    if (flags & 0x100) {
        pVeffect->renderWorld = 0;
    } else {
        pVeffect->renderWorld = 1;
    }

    if (pVeffectRes->misc & 1) {
        pVeffect->align = 1;
    } else {
        pVeffect->align = 0;
    }

    pVeffect->pParent = pParent;
    pVeffect->parentType = parentType;

    if (pVeffect->pParent) {
        pVeffect->parentMatrix = 1;
    } else {
        pVeffect->parentMatrix = 0;
    }

    if (!pVeffectVar->pVeffectList) {
        pVeffectVar->pVeffectList = pVeffect;
        pVeffectVar->pVeffectList->pNext = NULL;
        pVeffectVar->pVeffectList->pPrev = NULL;
        pVeffectVar->pVeffectCur = pVeffectVar->pVeffectList;
    } else {
        sVeffect *pTemp = pVeffectVar->pVeffectCur;

        UASSERT(400, pTemp);
        UASSERT(401, !pTemp->pNext);

        pVeffectVar->pVeffectCur->pNext = pVeffect;
        pVeffect->pPrev = pTemp;
        pVeffect->pNext = NULL;
        pVeffectVar->pVeffectCur = pVeffect;
    }
    pVeffect->drawOrder = pVeffectRes->drawOrder;
    pVeffect->stopMode = 0;

    Vec3_Copy(&pVeffect->norm, pNormal);
    ParticleSystemBuildMat(&pVeffect->mat, pNormal);

    if (pParent) {
        sVec3 posOffset;

        if (pPos) {
            if (pVeffect->align == 1) {
                Vec3_Copy(&posOffset, pPos);
            } else {
                Vec3_MulMat(&posOffset, pPos, &pVeffect->mat);
            }
            Vec3_Copy(&pVeffect->posOffset, pPos);
        } else {
            if (pVeffect->align == 1) {
                Vec3_Copy(&posOffset, &pVeffectRes->posOffset);
            } else {
                Vec3_MulMat(&posOffset, &pVeffectRes->posOffset, &pVeffect->mat);
            }
            Vec3_Copy(&pVeffect->posOffset, &pVeffectRes->posOffset);
        }

        switch (parentType) {
        case 2:
            {
                sWeaponSub *pSub = pParent;

                Vec3_Add(&pVeffect->pos, &pSub->pos, &posOffset);
                Vec3_Copy(&pVeffect->parentPosOld, &pSub->pos);
                break;
            }
        case 1:
            {
                sWeapon *pWeapon = pParent;

                Vec3_Add(&pVeffect->pos, &pWeapon->pos, &posOffset);
                Vec3_Copy(&pVeffect->parentPosOld, &pWeapon->pos);
                break;
            }
        case 5:
            {
                sXG4Camera *pCamera = pParent;

                Vec3_Add(&pVeffect->pos, (sVec3 *) pCamera, &posOffset);
                Vec3_Copy(&pVeffect->parentPosOld, (sVec3 *) pCamera);
                break;
            }
        case 0:
            {
                sCycle *pCycle = pParent;

                Vec3_Add(&pVeffect->pos, &pCycle->pos, &posOffset);
                Vec3_Copy(&pVeffect->parentPosOld, &pCycle->pos);
                break;
            }
        case 6:
            {
                sXMDSplineAnim *pAnim = pParent;

                Vec3_Add(&pVeffect->pos, &pAnim->pSplineAnim->pos, &posOffset);
                Vec3_Copy(&pVeffect->parentPosOld, &pAnim->pSplineAnim->pos);
                break;
            }
        default:
            Vec3_Add(&pVeffect->pos, pParent, &posOffset);
            Vec3_Copy(&pVeffect->parentPosOld, pParent);
            break;
        }
    } else {
        if (pPos) {
            Vec3_Copy(&pVeffect->pos, pPos);
        } else {
            UASSERT(508, 0);
            Vec3_Copy(&pVeffect->pos, &pVeffectRes->posOffset);
        }
    }
    Vec3_Copy(&pVeffect->posOld, &pVeffect->pos);

    for (ct = 0; ct < pVeffect->numParticles; ct++) {
        pVeffect->commenced[ct] = 0;
        if (pVeffect->pParticleSysDef[ct]->timeCommences == 0.0f) {
            VeffectSpawnParticleSystem(pVeffect, ct);
        } else {
            pVeffect->pPsys[ct] = NULL;
        }
    }

    pVeffect->pOriginator = pOriginator;

    if (pVeffect->type == 4) {
        sVeffectSprite *pS = pVeffect->pMiscInfo;

        pVeffect->misc = pS->initialAngle;
    } else {
        if (pVeffect->type == 13 || pVeffect->type == 14) {
            pVeffect->misc = pVeffectRes->misc;
        } else {
            pVeffect->misc = 0.0f;
        }
    }
    pVeffect->misc2 = 0.0f;

    pVeffectVar->count++;

    UASSERT(550, pVeffectVar->count < VEFFECT_POOL_MAX);

    return pVeffect;
}

/*
================
VeffectRemove
================
*/
s32 VeffectRemove(sVeffect *pVeffect)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;

    VeffectStop(pVeffect, 0);

    return 0;
}

/*
================
VeffectTerm
================
*/
void VeffectTerm(void)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;
    sVeffect *pVeffect = pVeffectVar->pVeffectList;
    sVeffect *pVeffectNext;

    while (pVeffect) {
        pVeffectNext = pVeffect->pNext;
        VeffectStop(pVeffect, 0);
        pVeffect = pVeffectNext;
    }

    pVeffectVar->pVeffectList = NULL;
}

/*
================
VeffectUpdate
================
*/
void VeffectUpdate(f32 timeDelta)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;
    sVeffect *pVeffect = pVeffectVar->pVeffectList;
    s32 ct;
    sVec3 norm;

    while (pVeffect) {
        Vec3_Copy(&pVeffect->posOld, &pVeffect->pos);

        if (pVeffect->repeater != 0.0f) {
            if (pVeffect->currentTime > pVeffect->repeater) {
                for (ct = 0; ct < pVeffect->numParticles; ct++) {
                    pVeffect->commenced[ct] = 0;
                    pVeffect->pPsys[ct] = NULL;
                    pVeffect->currentTime = 0.0f;
                }
            }
        }

        if (pVeffect->pParent) {
            sVec3 *pParentPos;
            sVec3 delta;

            switch (pVeffect->parentType) {
            case 2:
                {
                    sWeaponSub *pWeaponSub;

                    pWeaponSub = pVeffect->pParent;
                    pParentPos = &pWeaponSub->pos;

                    if (pVeffect->parentMatrix) {
                        Vec3_Sub(&delta, pParentPos, &pVeffect->parentPosOld);

                        if (Vec3_Len(&delta) != 0.0f) {
                            Vec3_Copy(&pVeffect->norm, &delta);
                            Vec3_Normalise(&pVeffect->norm);
                            ParticleSystemBuildMat(&pVeffect->mat, &pVeffect->norm);
                        }
                    }
                }
                break;
            case 1:
                {
                    sWeapon *pWeapon;

                    pWeapon = pVeffect->pParent;
                    pParentPos = &pWeapon->pos;

                    if (pVeffect->parentMatrix) {
                        Mat33_Copy(&pVeffect->mat, &pWeapon->mat);
                    }
                }
                break;
            case 0:
                {
                    sCycle *pCycle;

                    pCycle = pVeffect->pParent;
                    pParentPos = &pCycle->pos;

                    if (pVeffect->parentMatrix) {
                        sVec3 nm = { 0.0f, 0.0f, 1.0f };

                        Mat33_Copy(&pVeffect->mat, &pCycle->mat);
                        Vec3_MulMat(&pVeffect->norm, &nm, &pCycle->mat);
                    }
                }

                break;
            case 6:
                {
                    sXMDSplineAnim *pAnim;

                    pAnim = pVeffect->pParent;
                    pParentPos = &pAnim->pSplineAnim->pos;

                    if (pVeffect->parentMatrix) {
                        sVec3 nm = { 0.0f, 0.0f, 1.0f };
                        sMat33 tempMat;

                        tempMat.Xx = pAnim->pMat->Xx;
                        tempMat.Xy = pAnim->pMat->Xy;
                        tempMat.Xz = pAnim->pMat->Xz;

                        tempMat.Yx = pAnim->pMat->Yx;
                        tempMat.Yy = pAnim->pMat->Yy;
                        tempMat.Yz = pAnim->pMat->Yz;

                        tempMat.Zx = pAnim->pMat->Zx;
                        tempMat.Zy = pAnim->pMat->Zy;
                        tempMat.Zz = pAnim->pMat->Zz;

                        Mat33_Copy(&pVeffect->mat, &tempMat);
                        Vec3_MulMat(&pVeffect->norm, &nm, &tempMat);
                    }
                }

                break;
            case 5:
                {
                    sXG4Camera *pCamera;

                    pCamera = pVeffect->pParent;
                    pParentPos = (sVec3 *) pCamera;

                    if (pVeffect->parentMatrix) {
                        Mat33_Copy(&pVeffect->mat, &pCamera->mat);
                    }
                }
                break;
            case 4:
                pParentPos = pVeffect->pParent;

                if (pVeffect->parentMatrix) {
                    Vec3_Sub(&delta, pParentPos, &pVeffect->parentPosOld);

                    if (Vec3_Len(&delta) != 0.0f) {
                        Vec3_Copy(&pVeffect->norm, &delta);
                        Vec3_Normalise(&pVeffect->norm);
                        ParticleSystemBuildMat(&pVeffect->mat, &pVeffect->norm);
                    }
                }
                break;
            }
            {
                sVec3 posOffset;

                Vec3_Copy(&pVeffect->pos, pParentPos);

                if (pVeffect->align == 0) {
                    Vec3_MulMat(&posOffset, &pVeffect->posOffset, &pVeffect->mat);
                    Vec3_Add(&pVeffect->pos, &pVeffect->pos, &posOffset);
                } else {
                    Vec3_Add(&pVeffect->pos, &pVeffect->pos, &pVeffect->posOffset);
                }

                Vec3_Copy(&pVeffect->parentPosOld, pParentPos);
            }
        }

        for (ct = 0; ct < pVeffect->numParticles; ct++) {
            if (pVeffect->pPsys[ct] && pVeffect->pPsys[ct]->alive != 2) {
                if (pVeffect->pParticleSysDef[ct]->inheritNormal) {
                    Vec3_MulMat(&norm, &pVeffect->pParticleSysDef[ct]->normal, &pVeffect->mat);
                    ParticleSystemUpdateEmitterNormal(pVeffect->pPsys[ct], &norm);
                } else {
                    sVec3 particleNormal;

                    Vec3_MulMat(&particleNormal, &pVeffect->pParticleSysDef[ct]->normal, &pVeffect->mat);
                    ParticleSystemUpdateEmitterNormal(pVeffect->pPsys[ct], &particleNormal);
                }

                continue;
            }

            if (pVeffect->commenced[ct] == 0 && pVeffect->currentTime > pVeffect->pParticleSysDef[ct]->timeCommences) {
                VeffectSpawnParticleSystem(pVeffect, ct);
            }
        }

        if (pVeffect->lifetime > 0.0f) {
            if (pVeffect->totalTime > pVeffect->lifetime) {
                sVeffect *pRemoveMe;

                pRemoveMe = pVeffect;
                pVeffect = pVeffect->pNext;
                VeffectRemove(pRemoveMe);
                continue;
            }
        }

        if (pVeffect->type) {
            switch (pVeffect->type) {
            case 22:
                VeffectTypeSpecialRocketTrailUpdate(pVeffect, timeDelta);
                break;
            case 3:
                VeffectTypeRainSnow(pVeffect);
                break;
            case 5:
                VeffectTypeSpriteChainUpdate(pVeffect, timeDelta);
                break;
            case 6:
                VeffectTypeSpriteMultiUpdate(pVeffect, timeDelta);
                break;
            case 12:
                VeffectTypeSpriteAnimUpdate(pVeffect, timeDelta);
                break;

                break;
            }
        }

        pVeffect->currentTime += timeDelta;
        pVeffect->totalTime += timeDelta;

        pVeffect = pVeffect->pNext;
    }
}

/*
================
VeffectRenderSub
================
*/
void VeffectRenderSub(sVeffect *pVeffect, s32 depth, sMat43 *pViewMat)
{
    switch (pVeffect->type) {
    case 7:
        UASSERT(905, pVeffect->pEdges);
        VeffectTypeSprite_EngineGlows(pVeffect, pViewMat);
        break;
    case 8:
        UASSERT(910, pVeffect->pEdges);
        VeffectTypeSprite_EngineCones(pVeffect, pViewMat);
        break;
    case 13:
    case 14:
        UASSERT(916, pVeffect->pEdges);
        VeffectTypeSprite_EngineTrails(pVeffect, pViewMat);
        break;
    case 4:
        UASSERT(920, pVeffect->pEdges);
        VeffectTypeSprite(pVeffect, pViewMat);
        break;
    case 5:
        UASSERT(924, pVeffect->pEdges);
        VeffectTypeSpriteChain(pVeffect, pViewMat);
        break;
    case 15:
        UASSERT(928, pVeffect->pEdges);
        VeffectTypeGlowSprite(pVeffect, pViewMat);
        break;
    case 6:
        UASSERT(932, pVeffect->pEdges);
        VeffectTypeSpriteMulti(pVeffect, pViewMat);
        break;
    case 12:
        UASSERT(936, pVeffect->pEdges);
        VeffectTypeSpriteAnim(pVeffect, pViewMat);
        break;
    case 16:
        VeffectTypeLaserBeam(pVeffect, pViewMat);
        break;
    case 18:
        VeffectTypeElectricArc(pVeffect, pViewMat);
        break;
    case 17:
        VeffectType3DGlow(pVeffect, pViewMat);
        break;
    case 20:
        UASSERT(955, pVeffect->pEdges);

        break;
    case 22:
        VeffectTypeSpecialRocketTrail(pVeffect, pViewMat);
        break;
    }
}

/*
================
VeffectRenderSubWorld
================
*/
void VeffectRenderSubWorld(sVeffect *pVeffect)
{
    sMat43 viewMat;
    s32 ct;

    if (pVeffect->drawOrder == 0) {
        for (ct = 0; ct < pVeffect->numParticles; ct++) {
            if (pVeffect->pPsys[ct]) {
                ParticleSystemRenderIndividual(pVeffect->pPsys[ct]);
                pVeffect->pPsys[ct]->renderWorld = 1;
            }
        }
    }

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);

    XAlphaFunc(X_COMP_ALWAYS, 2);

    switch (pVeffect->type) {
    case 7:
        UASSERT(1000, pVeffect->pEdges);
        VeffectTypeSprite_EngineGlows(pVeffect, &viewMat);
        break;
    case 8:
        UASSERT(1005, pVeffect->pEdges);
        VeffectTypeSprite_EngineCones(pVeffect, &viewMat);
        break;
    case 13:
    case 14:
        UASSERT(1011, pVeffect->pEdges);
        VeffectTypeSprite_EngineTrails(pVeffect, &viewMat);
        break;
    case 4:
        UASSERT(1015, pVeffect->pEdges);
        VeffectTypeSprite(pVeffect, &viewMat);
        break;
    case 5:
        UASSERT(1019, pVeffect->pEdges);
        VeffectTypeSpriteChain(pVeffect, &viewMat);
        break;
    case 15:
        UASSERT(1023, pVeffect->pEdges);
        VeffectTypeGlowSprite(pVeffect, &viewMat);
        break;
    case 6:
        UASSERT(1027, pVeffect->pEdges);
        VeffectTypeSpriteMulti(pVeffect, &viewMat);
        break;
    case 12:
        UASSERT(1031, pVeffect->pEdges);
        VeffectTypeSpriteAnim(pVeffect, &viewMat);
        break;
    case 16:
        VeffectTypeLaserBeam(pVeffect, &viewMat);
        break;
    case 18:
        VeffectTypeElectricArc(pVeffect, &viewMat);
        break;
    case 17:
        VeffectType3DGlow(pVeffect, &viewMat);
        break;
    case 20:
        UASSERT(1049, pVeffect->pEdges);

        break;
    case 22:
        VeffectTypeSpecialRocketTrail(pVeffect, &viewMat);
        break;
    }

    if (pVeffect->drawOrder == 1) {
        for (ct = 0; ct < pVeffect->numParticles; ct++) {
            if (pVeffect->pPsys[ct]) {
                ParticleSystemRenderIndividual(pVeffect->pPsys[ct]);
                pVeffect->pPsys[ct]->renderWorld = 1;
            }
        }
    }
}

/*
================
VeffectRenderAll
================
*/
void VeffectRenderAll(void)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;
    sVeffect *pVeffect = pVeffectVar->pVeffectList;
    sMat43 viewMat;

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);

    XAlphaFunc(X_COMP_ALWAYS, 2);

    pVeffect = pVeffectVar->pVeffectList;

    while (pVeffect) {
        if (pVeffect->renderWorld == 0) {
            VeffectRenderSub(pVeffect, 0, &viewMat);
        }
        pVeffect = pVeffect->pNext;
    }
}

/*
================
VeffectRenderParticleSystems
================
*/
void VeffectRenderParticleSystems(void)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem;

    pSystem = pPSysClass->pFirst;
    while (pSystem) {
        if (pSystem->renderElsewhere && pSystem->renderWorld == 0) {
            UASSERT(1132, DEBUGValidateVec3(&pSystem->emitterPos));
            WorldRenderInsertSortObject(pSystem, ParticleSystemRenderIndividual, &pSystem->emitterPos);
        } else {
            if (pSystem->renderWorld == 0) {
                // nothing under this test in the release
            }
        }

        pSystem->renderWorld = 0;
        pSystem = pSystem->pNext;
    }
}

/*
================
VeffectRender
================
*/
void VeffectRender(void)
{
    sVeffectClass *pVeffectVar = &gVeffectVar;
    sVeffect *pVeffect = pVeffectVar->pVeffectList;

    while (pVeffect) {
        if (pVeffect->renderWorld) {
            WorldRenderInsertSortObject(pVeffect, VeffectRenderSubWorld, &pVeffect->pos);
        } else {
            // nothing under this test in the release
        }

        pVeffect = pVeffect->pNext;
    }
}

/*
================
VeffectStop
================
*/
void VeffectStop(sVeffect *pVeffect, s32 mode)
{
    s32 ct;
    sVeffect *pTemp;
    s32 curMoved = 0;

    if (pVeffect->stopMode == 0) {
        for (ct = 0; ct < pVeffect->numParticles; ct++) {
            if (pVeffect->pPsys[ct]) {
                pVeffect->pPsys[ct]->renderWorld = 0;
                ParticleSystemStop(pVeffect->pPsys[ct], pVeffect->pParticleSysDef[ct]->decay, 1);
                pVeffect->pPsys[ct] = NULL;
            }
        }

        if (pVeffect->pPrev) {
            pTemp = pVeffect->pPrev;
            pTemp->pNext = pVeffect->pNext;
        }
        if (pVeffect->pNext) {
            pTemp = pVeffect->pNext;
            pTemp->pPrev = pVeffect->pPrev;
        }

        if (gVeffectVar.pVeffectCur == pVeffect) {
            pTemp = pVeffect->pNext;
            while (pTemp) {
                gVeffectVar.pVeffectCur = pTemp;
                curMoved = 1;
                pTemp = pVeffect->pNext;
            }

            if (curMoved == 0) {
                gVeffectVar.pVeffectCur = pVeffect->pPrev;

                if (!gVeffectVar.pVeffectCur) {
                    gVeffectVar.pVeffectList = NULL;
                }
            }
        }

        if (pVeffect == gVeffectVar.pVeffectList) {
            gVeffectVar.pVeffectList = pVeffect->pNext;
        }

        if (pVeffect->pOriginator) {
            s32 addr = (s32) pVeffect->pOriginator;
            s32 **pAddr = (s32 **) addr;

            *pAddr = NULL;
        }

        switch (pVeffect->type) {
        case 22:
            MemDEBUGBlockFree(&pVeffect->pRunTime, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 1251);
            break;
        case 4:
        case 7:
        case 12:
        case 15:
            if (pVeffect->numTextures >= 2) {
                MemDEBUGBlockFree((memHandle *) &pVeffect->pEdges, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 1261);
            } else {
                MemFragDEBUGDelete(gVeffectVar.pPoolSprite, pVeffect->pEdges, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
                        1265);
            }
            break;
        case 5:
        case 6:
        case 8:
            MemDEBUGBlockFree((memHandle *) &pVeffect->pEdges, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 1274);
            break;
        case 13:
        case 14:
            if (pVeffect->pUVs) {
                MemDEBUGBlockFree((memHandle *) &pVeffect->pUVs, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 1282);
            }
            break;
        }

        MemFragDEBUGDelete(gVeffectVar.pPool, pVeffect, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 1288);

        gVeffectVar.count--;

        UASSERT(1292, gVeffectVar.count >= 0);

        pVeffect = NULL;
    }
}

/*
================
VeffectSpawnParticleSystem
================
*/
void VeffectSpawnParticleSystem(sVeffect *pVeffect, s32 ct)
{
    sVec3 particleNormal;
    sParticleSystemEmitter emit;
    sVec3 particlePos;
    sMat33 mat;

    emit.pMat = &pVeffect->mat;
    emit.pNormal = &pVeffect->norm;
    emit.pPos = &pVeffect->pos;
    emit.pOldPos = &pVeffect->posOld;

    Vec3_MulMat(&particleNormal, &pVeffect->pParticleSysDef[ct]->normal, &pVeffect->mat);

    ParticleSystemBuildMat(&mat, &particleNormal);
    Vec3_MulMat(&particlePos, &pVeffect->pParticleSysDef[ct]->posOffset, &mat);

    if (pVeffect->pParticleSysDef[ct]->pDesc->moveWithEmitter == 0) {
        Vec3_Add(&particlePos, &particlePos, &pVeffect->pos);
    }

    if (pVeffect->pParticleSysDef[ct]->pDesc->emitterType >= PARTICLE_SYSTEM_EMITTER_CAMERA) {
        sXG4Camera *pCamera = pVeffect->pParent;

        pVeffect->pPsys[ct] =
                ParticleSystemAdd(pVeffect->pParticleSysDef[ct]->pDesc, (sVec3 *) pCamera,
                pVeffect->pParticleSysDef[ct]->maxParticles, &particleNormal, 0.0f, &emit, &pVeffect->pPsys[ct],
                pVeffect->flags);
    } else {
        pVeffect->pPsys[ct] =
                ParticleSystemAdd(pVeffect->pParticleSysDef[ct]->pDesc, &particlePos,
                pVeffect->pParticleSysDef[ct]->maxParticles, &particleNormal, 0.0f, &emit, &pVeffect->pPsys[ct],
                pVeffect->flags);
    }

    if (pVeffect->pPsys[ct]) {
        pVeffect->pPsys[ct]->renderElsewhere = pVeffect->renderWorld;
        pVeffect->pPsys[ct]->renderBias = ct;
    }

    pVeffect->commenced[ct] = 1;
}

/*
================
VeffectMatrixBuild
================
*/
void VeffectMatrixBuild(sVeffect *pVeffect, sVec3 *pNormal)
{
    sVec3 world;
    sVec3 basisX;
    sVec3 basisY;

    Vec3_Normalise(pNormal);
    Vec3_Set(&world, 1.0f, 0.0f, 0.0f);

    if (!(fabs((double) Vec3_Dot(&world, pNormal)) <= 0.999f)) {
        Vec3_Set(&world, 0.0f, 1.0f, 0.0f);
        Vec3_Cross(&basisX, pNormal, &world);
        Vec3_Cross(&basisY, pNormal, &basisX);
    } else {
        Vec3_Cross(&basisY, pNormal, &world);
        Vec3_Cross(&basisX, pNormal, &basisY);
    }

    Mat33_SetWithBasisVectors(&pVeffect->mat, &basisX, &basisY, pNormal);
}

/*
================
VeffectOffsetModify
================
*/
void VeffectOffsetModify(sVeffect *pVeffect, sVec3 *pPos, s32 component)
{
    sVec3 offset;

    UASSERT(1443, component < (pVeffect->numParticles + pVeffect->numTextures));

    if (component < pVeffect->numParticles) {
        UASSERT(1448, pVeffect->pPsys[component]);

        ParticleSystemUpdateEmitterPosition(pVeffect->pPsys[component], pPos);
    } else {
        Vec3_MulMat(&offset, pPos, &pVeffect->mat);
    }
}

/*
================
VeffectInstanceInit
================
*/
void VeffectInstanceInit(sVeffectInstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sVeffectInstance *pInstance = pInstanceDesc->pVeffectInstances[0];

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            pInstance->pVeffect =
                    VeffectAdd((u32) pInstance->pVeffectRes, NULL, &pInstance->pos, &pInstance->norm, 4,
                    &pInstance->pVeffect, 0);

            pInstance++;
        }
    }
}

/*
================
VeffectInstanceTerm
================
*/
void VeffectInstanceTerm(sVeffectInstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sVeffectInstance *pInstance = pInstanceDesc->pVeffectInstances[0];

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            if (pInstance->pVeffect) {
                VeffectStop(pInstance->pVeffect, 0);
            }
            pInstance++;
        }
    }
}

/*
================
VeffectLevelInit
================
*/
void VeffectLevelInit(sVeffectInstanceHeader *pInstances)
{
    sVeffectClass *pVeffectVars = &gVeffectVar;

    pVeffectVars->pInstances = pInstances;

    VeffectInstanceInit(pInstances);
}

/*
================
VeffectLevelTerm
================
*/
void VeffectLevelTerm(sVeffectInstanceHeader *pInstances)
{
    VeffectInstanceTerm(pInstances);
}

/*
================
VeffectTypeLensflare
================
*/
void VeffectTypeLensflare(sVeffect *pVeffect)
{
    sVeffectLensflare *pFlareInfo;
    sVeffectLensflareTex *pTexInfo;
    sVec4 lightPos = { 0 };
    sVec4 endPos;
    sVec3 finalPos;
    sVec3 rgbaMod;
    f32 dist;
    sXSprite spr;
    sXTexture *pTexture;
    f32 posX;
    f32 posY;
    s32 ct;
    f32 wd;
    f32 ht;
    sMat44 viewMat;
    sMat44 projMat;
    sMat44 finalMat;

    lightPos.w = 1.0f;

    Vec3_Copy((sVec3 *) &lightPos, &pVeffect->pos);

    pFlareInfo = pVeffect->pMiscInfo;
    pTexInfo = &pFlareInfo->texInfo;

    XMatrixMode(X_VIEW);
    XGetMatrix44(&viewMat);

    XMatrixMode(X_PROJECTION);
    XGetMatrix44(&projMat);

    Mat44_Mul(&finalMat, &viewMat, &projMat);

    Vec4_MulMat(&endPos, &lightPos, &finalMat);

    if (endPos.w != 0.0f) {
        finalPos.x = endPos.x / endPos.w;
        finalPos.y = endPos.y / endPos.w;
        finalPos.z = endPos.z / endPos.w;
    } else {
        finalPos.x = endPos.x;
        finalPos.y = endPos.y;
        finalPos.z = endPos.z;
    }

    if (endPos.w <= 0.0f) {
        return;
    }

    finalPos.z = 0.0f;

    dist = Vec3_Len(&finalPos);

    if (dist > 1.0f) {
        return;
    }

    Vec3_Normalise(&finalPos);

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 0.0f;
    spr.texture[1].x = 1.0f;
    spr.texture[1].y = 0.0f;
    spr.texture[2].x = 1.0f;
    spr.texture[2].y = 1.0f;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 1.0f;

    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);

    XDepthMask(0);

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        pTexture = pVeffect->pXTX[ct];

        UASSERT(1651, pTexture);
        XSetTexture(0, pTexture);

        posX = finalPos.x * 320.0f * dist + 320.0f;
        posY = 240.0f - finalPos.y * 240.0f * dist;

        posX -= dist * 320.0f * finalPos.x * pTexInfo->scale;
        posY += dist * 240.0f * finalPos.y * pTexInfo->scale;

        spr.r = (u8) (pTexInfo->rgba.x - dist * pTexInfo->rgba.x);
        spr.g = (u8) (pTexInfo->rgba.y - dist * pTexInfo->rgba.y);
        spr.b = (u8) (pTexInfo->rgba.z - dist * pTexInfo->rgba.z);
        spr.a = 0;

        if (pTexInfo->rotate != 0.0f) {
            s32 angle = (int) (512.0f - pTexInfo->rotate * dist);
            f32 sd;
            f32 cd;

            sd = -gPSysClass.rotateTable[angle].y;
            cd = gPSysClass.rotateTable[angle].x;
            wd = XTextureGetWidth(pTexture) * cd + XTextureGetHeight(pTexture) * sd;
            ht = XTextureGetHeight(pTexture) * cd - XTextureGetWidth(pTexture) * sd;
            wd /= 2.0f;
            ht /= 2.0f;
        } else {
            wd = XTextureGetWidth(pTexture) * pTexInfo->size * 0.5f;
            ht = XTextureGetHeight(pTexture) * pTexInfo->size * 0.5f;
        }

        if (pTexInfo->scaleOverZ != 0.0f) {
            if (endPos.w < ABS(pTexInfo->scaleOverZ)) {
                wd *= 1.0f - endPos.w / ABS(pTexInfo->scaleOverZ);
                ht *= 1.0f - endPos.w / ABS(pTexInfo->scaleOverZ);
            } else {
                return;
            }
        }

        if (pFlareInfo->fadeOverTime != 0.0f) {
            if (pVeffect->totalTime < pFlareInfo->fadeOverTime) {
                rgbaMod.x = spr.r * pVeffect->totalTime / pFlareInfo->fadeOverTime;
                rgbaMod.y = spr.g * pVeffect->totalTime / pFlareInfo->fadeOverTime;
                rgbaMod.z = spr.b * pVeffect->totalTime / pFlareInfo->fadeOverTime;

                spr.r -= (u8) rgbaMod.x;
                spr.g -= (u8) rgbaMod.y;
                spr.b -= (u8) rgbaMod.z;
            } else {
                return;
            }
        }

        if (pFlareInfo->fadeOverZ != 0.0f) {
            if (endPos.w < pFlareInfo->fadeOverZ) {
                rgbaMod.x = spr.r * endPos.w / pFlareInfo->fadeOverZ;
                rgbaMod.y = spr.g * endPos.w / pFlareInfo->fadeOverZ;
                rgbaMod.z = spr.b * endPos.w / pFlareInfo->fadeOverZ;

                spr.r -= (u8) rgbaMod.x;
                spr.g -= (u8) rgbaMod.y;
                spr.b -= (u8) rgbaMod.z;
            } else {
                return;
            }
        }

        spr.pos[0].x = posX - wd;
        spr.pos[0].y = posY + ht;
        spr.pos[0].z = 0.9999f;
        spr.pos[1].x = posX - ht;
        spr.pos[1].y = posY - wd;
        spr.pos[1].z = 0.9999f;
        spr.pos[2].x = posX + wd;
        spr.pos[2].y = posY - ht;
        spr.pos[2].z = 0.9999f;
        spr.pos[3].x = posX + ht;
        spr.pos[3].y = posY + wd;
        spr.pos[3].z = 0.9999f;

        XSprite(&spr);
        pTexInfo++;
    }

    if (pFlareInfo->whiteOut != 0.0f) {
        XSetTexture(0, NULL);

        rgbaMod.x = 255.0f - dist * 255.0f / 0.3f;
        rgbaMod.y = 255.0f - dist * 255.0f / 0.3f;
        rgbaMod.z = 255.0f - dist * 255.0f / 0.3f;

        spr.a = 0;

        if (rgbaMod.x >= 0.0f && rgbaMod.y >= 0.0f && rgbaMod.z >= 0.0f) {
            spr.r = (u8) rgbaMod.x;
            spr.g = (u8) rgbaMod.y;
            spr.b = (u8) rgbaMod.z;
            spr.a = 0;

            if (pFlareInfo->fadeOverTime != 0.0f) {
                if (pVeffect->totalTime < pFlareInfo->fadeOverTime) {
                    rgbaMod.x = spr.r * pVeffect->totalTime / pFlareInfo->fadeOverTime;
                    rgbaMod.y = spr.g * pVeffect->totalTime / pFlareInfo->fadeOverTime;
                    rgbaMod.z = spr.b * pVeffect->totalTime / pFlareInfo->fadeOverTime;

                    spr.r -= (u8) rgbaMod.x;
                    spr.g -= (u8) rgbaMod.y;
                    spr.b -= (u8) rgbaMod.z;
                }
            }

            if (pFlareInfo->fadeOverZ != 0.0f) {
                if (endPos.w < pFlareInfo->fadeOverZ) {
                    rgbaMod.x = spr.r * endPos.w / pFlareInfo->fadeOverZ;
                    rgbaMod.y = spr.g * endPos.w / pFlareInfo->fadeOverZ;
                    rgbaMod.z = spr.b * endPos.w / pFlareInfo->fadeOverZ;

                    spr.r -= (u8) rgbaMod.x;
                    spr.g -= (u8) rgbaMod.y;
                    spr.b -= (u8) rgbaMod.z;
                }
            }

            spr.r *= (u8) pFlareInfo->whiteOut;
            spr.g *= (u8) pFlareInfo->whiteOut;
            spr.b *= (u8) pFlareInfo->whiteOut;

            spr.pos[0].x = 0.0f;
            spr.pos[0].y = 0.0f;
            spr.pos[0].z = 0.9999f;
            spr.pos[1].x = 640.0f;
            spr.pos[1].y = 0.0f;
            spr.pos[1].z = 0.9999f;
            spr.pos[2].x = 640.0f;
            spr.pos[2].y = 480.0f;
            spr.pos[2].z = 0.9999f;
            spr.pos[3].x = 0.0f;
            spr.pos[3].y = 480.0f;
            spr.pos[3].z = 0.9999f;
            XSprite(&spr);
        }
    }

    XDisable(X_BLEND);
}

/*
================
VeffectTypeGlow
================
*/
void VeffectTypeGlow(sVeffect *pVeffect)
{
    sVeffectGlow *pGlowInfo;
    sVeffectGlowTex *pTexInfo;
    sVec4 lightPos = { 0 };
    sVec4 endPos;
    sVec3 finalPos;
    sVec3 rgbaMod;
    f32 dist;
    sXSprite spr;
    sXTexture *pTexture;
    f32 posX;
    f32 posY;
    s32 ct;
    f32 wd;
    f32 ht;
    sMat44 viewMat;
    sMat44 projMat;
    sMat44 finalMat;

    lightPos.w = 1.0f;

    Vec3_Copy((sVec3 *) &lightPos, &pVeffect->pos);

    pGlowInfo = pVeffect->pMiscInfo;
    pTexInfo = &pGlowInfo->texInfo;

    XMatrixMode(X_VIEW);
    XGetMatrix44(&viewMat);

    XMatrixMode(X_PROJECTION);
    XGetMatrix44(&projMat);

    Mat44_Mul(&finalMat, &viewMat, &projMat);

    Vec4_MulMat(&endPos, &lightPos, &finalMat);

    finalPos.x = endPos.x / endPos.w;
    finalPos.y = endPos.y / endPos.w;
    finalPos.z = endPos.z / endPos.w;

    if (endPos.z <= 0.0f) {
        return;
    }

    finalPos.z = 0.0f;

    dist = Vec3_Len(&finalPos);

    if (dist > 1.2f) {
        return;
    }

    Vec3_Normalise(&finalPos);

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 0.0f;
    spr.texture[1].x = 1.0f;
    spr.texture[1].y = 0.0f;
    spr.texture[2].x = 1.0f;
    spr.texture[2].y = 1.0f;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 1.0f;

    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        pTexture = pVeffect->pXTX[ct];

        UASSERT(1937, pTexture);

        XSetTexture(0, NULL);

        posX = finalPos.x * 320.0f * dist + 320.0f;
        posY = 240.0f - finalPos.y * 240.0f * dist;

        spr.r = (u8) pTexInfo->rgba.x;
        spr.g = (u8) pTexInfo->rgba.y;
        spr.b = (u8) pTexInfo->rgba.z;
        spr.a = 0;

        if (pTexInfo->dotpVisible != 2.0f) {
            sVec3 camNorm = { 0.0f, 0.0f, 1.0f };
            f32 dotp;

            Vec3_MulMat(&camNorm, &camNorm, CameraGetMatrix(0));

            dotp = Vec3_Dot(&pVeffect->norm, &camNorm);

            if (pTexInfo->fadeInOut != 0.0f) {
                f32 fadeRange = pTexInfo->dotpVisible - pTexInfo->fadeInOut;

                if (dotp < pTexInfo->fadeInOut && dotp > pTexInfo->dotpVisible) {
                    f32 sf = (dotp - pTexInfo->fadeInOut) / fadeRange;

                    spr.r *= (u8) sf;
                    spr.g *= (u8) sf;
                    spr.b *= (u8) sf;
                }
                if (dotp > pTexInfo->fadeInOut) {
                    return;
                }
            } else {
                if (dotp > pTexInfo->dotpVisible) {
                    return;
                }
            }
        }

        if (pTexInfo->rotate != 0.0f) {
            s32 angle = (int) (512.0f - pTexInfo->rotate * dist);
            f32 sd;
            f32 cd;

            sd = -gPSysClass.rotateTable[angle].y;
            cd = gPSysClass.rotateTable[angle].x;
            wd = XTextureGetWidth(pTexture) * cd + XTextureGetHeight(pTexture) * sd;
            ht = XTextureGetHeight(pTexture) * cd - XTextureGetWidth(pTexture) * sd;
            wd /= 2.0f;
            ht /= 2.0f;
        } else {
            wd = XTextureGetWidth(pTexture) * pTexInfo->size * 0.5f;
            ht = XTextureGetHeight(pTexture) * pTexInfo->size * 0.5f;
        }

        if (pTexInfo->scaleOverZ != 0.0f) {
            if (endPos.w < ABS(pTexInfo->scaleOverZ)) {
                wd *= 1.0f - endPos.w / ABS(pTexInfo->scaleOverZ);
                ht *= 1.0f - endPos.w / ABS(pTexInfo->scaleOverZ);
            } else {
                return;
            }
        }

        if (pGlowInfo->fadeOverTime != 0.0f) {
            if (pVeffect->totalTime < pGlowInfo->fadeOverTime) {
                rgbaMod.x = spr.r * pVeffect->totalTime / pGlowInfo->fadeOverTime;
                rgbaMod.y = spr.g * pVeffect->totalTime / pGlowInfo->fadeOverTime;
                rgbaMod.z = spr.b * pVeffect->totalTime / pGlowInfo->fadeOverTime;

                spr.r -= (u8) rgbaMod.x;
                spr.g -= (u8) rgbaMod.y;
                spr.b -= (u8) rgbaMod.z;
            } else {
                return;
            }
        }

        if (pGlowInfo->fadeOverZ != 0.0f) {
            if (endPos.w < pGlowInfo->fadeOverZ) {
                rgbaMod.x = spr.r * endPos.w / pGlowInfo->fadeOverZ;
                rgbaMod.y = spr.g * endPos.w / pGlowInfo->fadeOverZ;
                rgbaMod.z = spr.b * endPos.w / pGlowInfo->fadeOverZ;

                spr.r -= (u8) rgbaMod.x;
                spr.g -= (u8) rgbaMod.y;
                spr.b -= (u8) rgbaMod.z;
            } else {
                return;
            }
        }

        spr.pos[0].x = posX - wd;
        spr.pos[0].y = posY + ht;
        spr.pos[0].z = 0.2f;
        spr.pos[1].x = posX - ht;
        spr.pos[1].y = posY - wd;
        spr.pos[1].z = 0.2f;
        spr.pos[2].x = posX + wd;
        spr.pos[2].y = posY - ht;
        spr.pos[2].z = 0.2f;
        spr.pos[3].x = posX + ht;
        spr.pos[3].y = posY + wd;
        spr.pos[3].z = 0.2f;

        XSprite(&spr);
        pTexInfo++;
    }

    XDisable(X_BLEND);
}

/*
================
VeffectTypeGlowSprite
================
*/
void VeffectTypeGlowSprite(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectLightsSprite *pLightsSpriteInfo;
    sVeffectLightsSpriteTex *pLightsSpriteTexInfo;
    sVec4 lightPos = { 0 };
    sVec3 rgbaMod;
    f32 dist;
    sXTexture *pTexture;
    s32 ct;
    f32 wd;
    f32 ht;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    f32 sd;
    f32 cd;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;
    sVec3 vector;
    f32 sizeX;
    f32 sizeY;
    u32 colour;

    lightPos.w = 1.0f;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    sizeX = 1.0f;
    sizeY = 1.0f;

    pLightsSpriteInfo = pVeffect->pMiscInfo;
    pLightsSpriteTexInfo = &pLightsSpriteInfo->texInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();

    XEnable(X_BLEND);
    XBlendFunc(0, pLightsSpriteTexInfo->blend);
    XEnable(X_CLIPPING);
    XDepthMask(0);

    Vec3_Sub(&vector, &pVeffect->pos, CameraGetPos(0));
    dist = Vec3_Len(&vector);

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        pTexture = pVeffect->pXTX[ct];

        UASSERT(2129, pTexture);
        XSetTexture(0, pTexture);

        r = (int) pLightsSpriteTexInfo->rgba.x;
        g = (int) pLightsSpriteTexInfo->rgba.y;
        b = (int) pLightsSpriteTexInfo->rgba.z;
        a = (int) pLightsSpriteTexInfo->rgba.w;

        if (pLightsSpriteTexInfo->dotpVisible != 2.0f) {
            sVec3 camNorm = { 0.0f, 0.0f, 1.0f };
            f32 dotp;

            Vec3_MulMat(&camNorm, &camNorm, CameraGetMatrix(0));

            dotp = Vec3_Dot(&pVeffect->norm, &camNorm);

            if (pLightsSpriteTexInfo->fadeInOut != 0.0f) {
                f32 fadeRange = pLightsSpriteTexInfo->dotpVisible - pLightsSpriteTexInfo->fadeInOut;

                if (dotp > pLightsSpriteTexInfo->fadeInOut && dotp < pLightsSpriteTexInfo->dotpVisible) {
                    f32 sf;

                    sf = (ABS(dotp) - ABS(pLightsSpriteTexInfo->dotpVisible)) / fadeRange;
                    r = (int) (r * sf);
                    g = (int) (g * sf);
                    b = (int) (b * sf);
                }
                if (dotp > pLightsSpriteTexInfo->dotpVisible) {
                    continue;
                }
            } else {
                if (dotp > pLightsSpriteTexInfo->dotpVisible) {
                    continue;
                }
            }
        }

        if (pLightsSpriteTexInfo->rotate != 0.0f) {
            s32 angle = (int) (512.0f - pLightsSpriteTexInfo->rotate * dist);
            f32 sd;
            f32 cd;

            sd = -gPSysClass.rotateTable[angle].y;
            cd = gPSysClass.rotateTable[angle].x;
            wd = XTextureGetWidth(pTexture) * cd + XTextureGetHeight(pTexture) * sd;
            ht = XTextureGetHeight(pTexture) * cd - XTextureGetWidth(pTexture) * sd;
            wd /= 2.0f;
            ht /= 2.0f;
        } else {
            cd = 1.0f;
            sd = 0.0f;
            wd = XTextureGetWidth(pTexture) * pLightsSpriteTexInfo->size * 0.5f;
            ht = XTextureGetHeight(pTexture) * pLightsSpriteTexInfo->size * 0.5f;
        }

        if (pLightsSpriteTexInfo->scaleOverZ != 0.0f) {
            if (dist < ABS(pLightsSpriteTexInfo->scaleOverZ)) {
                wd *= 1.0f - dist / ABS(pLightsSpriteTexInfo->scaleOverZ);
                ht *= 1.0f - dist / ABS(pLightsSpriteTexInfo->scaleOverZ);
            } else {
                continue;
            }
        }

        if (pLightsSpriteInfo->fadeOverTime != 0.0f) {
            if (pVeffect->totalTime < pLightsSpriteInfo->fadeOverTime) {
                rgbaMod.x = r * pVeffect->totalTime / pLightsSpriteInfo->fadeOverTime;
                rgbaMod.y = g * pVeffect->totalTime / pLightsSpriteInfo->fadeOverTime;
                rgbaMod.z = b * pVeffect->totalTime / pLightsSpriteInfo->fadeOverTime;

                r -= (u8) rgbaMod.x;
                g -= (u8) rgbaMod.y;
                b -= (u8) rgbaMod.z;
            } else {
                continue;
            }
        }

        if (pLightsSpriteInfo->fadeOverZ != 0.0f) {
            if (dist < pLightsSpriteInfo->fadeOverZ) {
                rgbaMod.x = r * dist / pLightsSpriteInfo->fadeOverZ;
                rgbaMod.y = g * dist / pLightsSpriteInfo->fadeOverZ;
                rgbaMod.z = b * dist / pLightsSpriteInfo->fadeOverZ;

                r -= (u8) rgbaMod.x;
                g -= (u8) rgbaMod.y;
                b -= (u8) rgbaMod.z;
            } else {
                continue;
            }
        }

        if (pLightsSpriteTexInfo->blend == 4) {
            f32 alpha = a / 255.0f;

            colour = (unsigned int) (r * alpha) | ((unsigned int) (g * alpha) << 8) | ((unsigned int) (b * alpha) << 16)
                    | (a << 24);
        } else {
            colour = r | (g << 8) | (b << 16) | (a << 24);
        }

        Vec3_MulMat43(&vector, &pVeffect->pos, pViewMat);

        pXYZs->x = pLightsSpriteTexInfo->size * cd + vector.x + -pLightsSpriteTexInfo->size * -sd;
        pXYZs->y = pLightsSpriteTexInfo->size * sd + vector.y + -pLightsSpriteTexInfo->size * cd;
        pXYZs->z = vector.z;
        pXYZs++;
        pXYZs->x = -pLightsSpriteTexInfo->size * cd + vector.x + -pLightsSpriteTexInfo->size * -sd;
        pXYZs->y = -pLightsSpriteTexInfo->size * sd + vector.y + -pLightsSpriteTexInfo->size * cd;
        pXYZs->z = vector.z;
        pXYZs++;
        pXYZs->x = pLightsSpriteTexInfo->size * cd + vector.x + pLightsSpriteTexInfo->size * -sd;
        pXYZs->y = pLightsSpriteTexInfo->size * sd + vector.y + pLightsSpriteTexInfo->size * cd;
        pXYZs->z = vector.z;
        pXYZs++;
        pXYZs->x = -pLightsSpriteTexInfo->size * cd + vector.x + pLightsSpriteTexInfo->size * -sd;
        pXYZs->y = -pLightsSpriteTexInfo->size * sd + vector.y + pLightsSpriteTexInfo->size * cd;
        pXYZs->z = vector.z;
        pXYZs++;

        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;

        pLightsSpriteTexInfo++;

        XVertexPointer((f32 *) pVeffect->pXYZs, 12);
        XColorPointer((u8 *) pVeffect->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pVeffect->pUVs, 8);
        XEdgeFlagPointer(pVeffect->pEdges, 1);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);

        pXYZs = pVeffect->pXYZs;
        pRGBAs = (s32 *) pVeffect->pRGBAs;
    }

    XDepthMask(1);
    XDisable(X_CLIPPING);
    XDisable(X_BLEND);

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

f32 AB_UVscaler = 33.3f;

f32 AB_MAX_U = 33.3f;

/*
================
VeffectUpdateEngineTrail_UVs
================
*/
void VeffectUpdateEngineTrail_UVs(sVeffect *pVeffect, s32 numPolys)
{
    u8 i;
    f32 u;
    f32 u_step = AB_UVscaler / numPolys;

    pVeffect->pUVs->x = 1.0f;
    pVeffect->pUVs->y = 0.0f;

    i = 1;
    for (u = 1.0f; i < numPolys; i++) {
        if (!(i & 1 & 0xFF)) {
            u -= u_step;
        }
        pVeffect->pUVs[i].x = u;
        pVeffect->pUVs[i].y = pVeffect->pUVs[i - 1].y == 1.0f ? 0.0f : 1.0f;
    }
}

/*
================
VeffectInitEngineTrails
================
*/
void VeffectInitEngineTrails(sVeffect *pVeffect)
{
    sVeffectSprite *pSpriteInfo = pVeffect->pMiscInfo;
    sMat33 mat;
    sVec3 offset;
    sVec3 *pXYZs;
    s32 ET_VERTS;
    f32 ET_HALF_VERTS;
    f32 x;
    f32 x_step;
    u8 i;

    pXYZs = pVeffect->pXYZs;

    ET_VERTS = (int) pVeffect->misc;
    ET_HALF_VERTS = ET_VERTS / 2.0f;

    x_step = 1.0f / ET_HALF_VERTS;

    ParticleSystemBuildMat(&mat, &pSpriteInfo->norm);

    Mat33_Mul(&mat, &mat, &pVeffect->mat);

    Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);

    pXYZs->x = 1.0f;
    pXYZs->y = 0.0f;
    pXYZs->z = 0.0f;

    i = 1;
    for (x = 1.0f; i < ET_VERTS; i++) {
        if (!(i & 1 & 0xFF)) {
            x -= x_step;
        }

        pXYZs[i].x = pXYZs[i - 1].x < 0.0f ? x : -x;
        pXYZs[i].y = pXYZs->y;
        pXYZs[i].z = pXYZs->z;
    }

    i = 0;
    for (x = 1.0f; i < ET_VERTS; i++) {
        pXYZs[i].x *= pSpriteInfo->sizeEnd.x;

        Vec3_MulMat(&pXYZs[i], &pXYZs[i], &mat);

        Vec3_Add(&pXYZs[i], &pXYZs[i], &pVeffect->pos);
    }
}

f32 AB_STARTING_SIZE = 0.0f;

f32 gSPEED_SCALER = 0.25f;

f32 AB_InitialAngle = 0.0f;

/*
================
VeffectTypeSprite_EngineTrails
================
*/
void VeffectTypeSprite_EngineTrails(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSprite *pSpriteInfo = pVeffect->pMiscInfo;
    sMat33 mat;
    sVec3 *pTempXYZs;
    u8 *pTempEdges;
    sVec2 *pTempUVs;
    s32 *pTempRGBAs;
    f32 currentSpeed;
    f32 cappedSpeed;
    sPlayer *pPlayer;
    sCycle *pCycle;

    pTempXYZs = pVeffect->pXYZs;
    pTempEdges = (u8 *) pVeffect->pEdges;
    pTempUVs = pVeffect->pUVs;
    pTempRGBAs = (s32 *) pVeffect->pRGBAs;

    pCycle = pVeffect->pParent;

    if (gAIDEBUG_BreakPoint) {
        return;
    }
    currentSpeed = gAIVar.raceAIBikeDetails[pCycle->cycleNo].currentSpeed;

    pPlayer = PlayerGetPlayer(pCycle->cycleNo);

    pSpriteInfo->rotate += 1.0f;

    if (pCycle->physics.controlMode == PHYSICS_CONTROL_ON) {
        currentSpeed = pCycle->physics.speed;
    }

    if (currentSpeed < AB_MinSpeed) {
        VeffectInitEngineTrails(pVeffect);
    } else {
        cappedSpeed = currentSpeed > 1.0f ? 1.0f : currentSpeed;

        XMatrixMode(X_VIEW);
        XPushMatrix();
        XLoadIdentity();

        XDisable(X_LIGHTING);
        XDepthMask(0);
        XDisable(X_CULL_FACE);
        XEnable(X_BLEND);

        XSetTexture(0, NULL);
        XBlendFunc(0, pSpriteInfo->blendFunc);

        if (pVeffect && pVeffect->misc != 0.0f) {
            sVec4 tempColour;
            sVec3 offset;
            sVec3 *pXYZs;
            sVec2 *pUVs;
            s32 *pRGBAs;
            s32 ET_VERTS;
            f32 ET_HALF_VERTS;
            sVec3 tempXYZs[64];
            sVec3 dir;
            f32 x;
            f32 x_step;
            f32 distance;
            f32 angle1;
            f32 angle2;
            f32 ResAngle;
            u8 *pEdges;
            u8 i;

            pXYZs = pVeffect->pXYZs;
            pUVs = pVeffect->pUVs;
            pRGBAs = (s32 *) pVeffect->pRGBAs;

            ET_VERTS = (int) pVeffect->misc;
            ET_HALF_VERTS = ET_VERTS / 2.0f;

            x_step = 1.0f / ET_HALF_VERTS;
            distance = 0.0f;

            pEdges = (u8 *) pVeffect->pEdges;

            ParticleSystemBuildMat(&mat, &pSpriteInfo->norm);

            Mat33_Mul(&mat, &mat, &pVeffect->mat);

            Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);

            tempColour.x = pSpriteInfo->RGBA1.x;
            tempColour.y = pSpriteInfo->RGBA1.y;
            tempColour.z = pSpriteInfo->RGBA1.z;
            tempColour.w = pSpriteInfo->RGBA1.w * cappedSpeed;

            ResAngle = pSpriteInfo->initialAngle;
            angle1 = ResAngle / 360.0f * 1024.0f;
            angle2 = (ResAngle + 180.0f) / 360.0f * 1024.0f;

            if (angle1 > 1024.0f) {
                angle1 -= 1024.0f;
            }
            if (angle2 > 1024.0f) {
                angle2 -= 1024.0f;
            }

            for (i = 0; i < ET_VERTS - 2; i++) {
                tempXYZs[i + 2] = pXYZs[i];
            }

            tempXYZs[0].x = gPSysClass.rotateTable[(unsigned int) angle1].x;
            tempXYZs[0].y = gPSysClass.rotateTable[(unsigned int) angle1].y;
            tempXYZs[0].z = 0.0f;

            tempXYZs[1].x = gPSysClass.rotateTable[(unsigned int) angle2].x;
            tempXYZs[1].y = gPSysClass.rotateTable[(unsigned int) angle2].y;
            tempXYZs[1].z = 0.0f;

            tempXYZs[0].x *= pSpriteInfo->sizeEnd.x + AB_STARTING_SIZE;
            tempXYZs[1].x *= pSpriteInfo->sizeEnd.x + AB_STARTING_SIZE;

            tempXYZs[0].y *= pSpriteInfo->sizeEnd.x + AB_STARTING_SIZE;
            tempXYZs[1].y *= pSpriteInfo->sizeEnd.x + AB_STARTING_SIZE;

            tempXYZs[0].x *= cappedSpeed + gSPEED_SCALER;
            tempXYZs[0].y *= cappedSpeed + gSPEED_SCALER;

            tempXYZs[0].x *= cappedSpeed + gSPEED_SCALER;
            tempXYZs[0].y *= cappedSpeed + gSPEED_SCALER;

            Vec3_MulMat(tempXYZs, tempXYZs, &mat);
            Vec3_MulMat(&tempXYZs[1], &tempXYZs[1], &mat);

            Vec3_Add(tempXYZs, tempXYZs, &pVeffect->pos);
            Vec3_Add(&tempXYZs[1], &tempXYZs[1], &pVeffect->pos);

            Vec3_Add(tempXYZs, tempXYZs, &offset);
            Vec3_Add(&tempXYZs[1], &tempXYZs[1], &offset);

            for (i = 0; i < ET_VERTS; i++) {
                pXYZs[i] = tempXYZs[i];
            }

            Vec3_Sub(&dir, pXYZs, &pXYZs[2]);

            distance = Vec3_Len(&dir);

            i = 0;
            for (x = 1.0f; i < ET_VERTS; i++) {
                Vec3_MulMat43(&tempXYZs[i], &pXYZs[i], pViewMat);

                if (!(i & 1 & 0xFF)) {
                    x += 1.0f;
                }

                pUVs[i].x += distance / AB_UVscaler;

                tempColour.w -= tempColour.w / ET_HALF_VERTS * x;

                pRGBAs[i] = (unsigned int) tempColour.x | ((unsigned int) tempColour.y << 8)
                        | ((unsigned int) tempColour.z << 16) | ((unsigned int) tempColour.w << 24);
            }

            if (pUVs->x >= AB_MAX_U) {
                for (i = 0; i < ET_VERTS; i++) {
                    pUVs[i].x -= AB_MAX_U;
                }
            }

            XSetTexture(0, pVeffect->pXTX[0]);

            XEnable(X_CLIPPING);

            XVertexPointer(&tempXYZs[0].x, 12);
            XColorPointer((u8 *) pRGBAs, 4);
            XTexCoordPointer(0, (f32 *) pVeffect->pUVs, 8);
            XEdgeFlagPointer(pVeffect->pEdges, 1);

            XDrawArrays(X_TRIANGLE_STRIP, 0, ET_VERTS);

            XVertexPointer(NULL, 0);
            XColorPointer(NULL, 0);
            XTexCoordPointer(0, NULL, 0);
            XEdgeFlagPointer(NULL, 0);

            XDisable(X_CLIPPING);
            XDepthMask(0);
        }
        XMatrixMode(X_VIEW);
        XPopMatrix();
    }
}

f32 AB_FINAL_SCALER = 1.2f;

f32 AB_FINAL_SCALER2 = 0.5f;

f32 BOLOOCKS[6] = { 0.0f };

f32 AB_SCALE_THE_SCALER_DOT_COM = 0.75f;

/*
================
MATH_LookAtPoint
================
*/
void MATH_LookAtPoint(sMat33 *mat, sVec3 dir)
{
    sVec3 x;
    sVec3 y;
    f32 AXIAL_DEGENERACY_THRESHOLD = 0.8f;

    Vec3_Normalise(&dir);

    if (!(fabs(dir.y) <= AXIAL_DEGENERACY_THRESHOLD)) {
        x.x = 1.0f;
        x.y = 0.0f;
        x.z = 0.0f;
        Vec3_Cross(&y, &dir, &x);
        Vec3_Cross(&x, &dir, &y);
    } else {
        y.x = 0.0f;
        y.y = 1.0f;
        y.z = 0.0f;

        Vec3_Cross(&x, &y, &dir);
        Vec3_Cross(&y, &dir, &x);
    }

    x.x = -x.x;
    x.y = -x.y;
    x.z = -x.z;

    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;

    Mat33_SetIdentity(mat);

    mat->Xx = x.x;
    mat->Xy = x.y;
    mat->Xz = x.z;

    mat->Yx = y.x;
    mat->Yy = y.y;
    mat->Yz = y.z;

    mat->Zx = dir.x;
    mat->Zy = dir.y;
    mat->Zz = dir.z;
}

/*
================
VeffectTypeSprite_EngineCones
================
*/
void VeffectTypeSprite_EngineCones(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectEngineCones *pSpriteInfo;
    f32 cd;
    f32 sd;
    f32 lifePoint;
    u32 colour;
    sVec4 tempColour;
    f32 size;
    s32 ct;
    s32 counter;
    s16 widthMod;
    s16 heightMod;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;
    sVec3 *pTempXYZs;
    u8 *pTempEdges;
    sVec2 *pTempUVs;
    s32 *pTempRGBAs;
    f32 AB_MIN_SCALE;
    f32 currentSpeed;
    f32 cappedSpeed;
    sPlayer *pPlayer;
    sCycle *pCycle;

    widthMod = 0;
    heightMod = 0;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    pTempXYZs = pVeffect->pXYZs;
    pTempEdges = (u8 *) pVeffect->pEdges;
    pTempUVs = pVeffect->pUVs;
    pTempRGBAs = (s32 *) pVeffect->pRGBAs;

    AB_MIN_SCALE = 0.8f;

    pCycle = pVeffect->pParent;

    if (gAIVar.raceAIBikeDetails[pCycle->cycleNo].bikeFlags & 1) {
        return;
    }

    if (gAIDEBUG_BreakPoint) {
        return;
    }

    currentSpeed = gAIVar.raceAIBikeDetails[pCycle->cycleNo].currentSpeed;

    pPlayer = PlayerGetPlayer(pCycle->cycleNo);

    if (pCycle->physics.controlMode == PHYSICS_CONTROL_ON) {
        currentSpeed = pCycle->physics.speed;
    }

    if (currentSpeed < AB_MinSpeed) {
        return;
    }

    cappedSpeed = currentSpeed > 1.0f ? 1.0f : currentSpeed;

    AB_MIN_SCALE *= currentSpeed;

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();

    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);
    XEnable(X_BLEND);

    lifePoint = pVeffect->totalTime / ABS(pVeffect->lifetime);
    if (lifePoint < 0.0f) {
        lifePoint = 0.0f;
    }
    if (lifePoint > 1.0f) {
        lifePoint = 1.0f;
    }

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        sVec3 offset;
        sCycle *pCycle;
        s32 width;
        s32 height;

        pCycle = pVeffect->pParent;

        width = XTextureGetWidth(pVeffect->pXTX[ct]);
        height = XTextureGetHeight(pVeffect->pXTX[ct]);
        widthMod = width / height;
        heightMod = height / width;
        if (widthMod == 0) {
            widthMod = 1;
        }
        if (heightMod == 0) {
            heightMod = 1;
        }
        XBlendFunc(0, pSpriteInfo->blendFunc);

        XSetTexture(0, pVeffect->pXTX[ct]);

        for (counter = 0; counter < pSpriteInfo->numSprites; counter++) {
            pVeffect->misc = pSpriteInfo->initialAngle;

            UASSERT(2896, pVeffect->misc >= 0.0f && pVeffect->misc < 1024.0f);
            sd = gPSysClass.rotateTable[(unsigned int) pVeffect->misc].x;
            cd = gPSysClass.rotateTable[(unsigned int) pVeffect->misc].y;

            size = pSpriteInfo->sizeStart.x * (1.0f - lifePoint) + pSpriteInfo->sizeEnd.x * lifePoint
                    * AB_FINAL_SCALER2;
            size *= MAX(pSpriteInfo->scale[counter], AB_MIN_SCALE);

            if (pSpriteInfo->align == 0) {
                sVec3 trailDir;
                sVec3 conePos;
                sVec3 trailPos;
                f32 coneLengthOffset;
                sVec3 vector[4];
                sVec3 tempVec;
                sMat33 matt;
                sVeffect *pTrail;

                pTrail = pCycle->veffectInfo.pEngineTrailRight[0];

                ParticleSystemBuildMat(&matt, &pSpriteInfo->norm);

                Mat33_Mul(&matt, &matt, &pVeffect->mat);

                Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);

                tempVec.z = 0.0f;

                Vec3_Add(&conePos, &offset, &pVeffect->pos);

                Vec3_Sub(&trailPos, &pTrail->pXYZs[1], pTrail->pXYZs);
                Vec3_Scale(&trailPos, 0.5f);
                Vec3_Add(&trailPos, &trailPos, pTrail->pXYZs);

                Vec3_Sub(&trailDir, &pTrail->pXYZs[2], pTrail->pXYZs);
                Vec3_Normalise(&trailDir);

                coneLengthOffset = (1.0f - pSpriteInfo->scale[counter]) * cappedSpeed;

                Vec3_Scale(&trailDir, coneLengthOffset * pSpriteInfo->sizeEnd.y);
                Vec3_Add(&conePos, &conePos, &trailDir);

                tempVec.x = size * cd * widthMod + -size * -sd * heightMod;
                tempVec.y = size * sd * widthMod + -size * cd * heightMod;
                Vec3_MulMat(vector, &tempVec, &matt);

                tempVec.x = -size * cd * widthMod + -size * -sd * heightMod;
                tempVec.y = -size * sd * widthMod + -size * cd * heightMod;
                Vec3_MulMat(&vector[1], &tempVec, &matt);

                tempVec.x = size * cd * widthMod + -sd * size * heightMod;
                tempVec.y = size * sd * widthMod + size * cd * heightMod;
                Vec3_MulMat(&vector[2], &tempVec, &matt);

                tempVec.x = -size * cd * widthMod + -sd * size * heightMod;
                tempVec.y = -size * sd * widthMod + size * cd * heightMod;
                Vec3_MulMat(&vector[3], &tempVec, &matt);

                Vec3_Add(vector, vector, &conePos);
                Vec3_Add(&vector[1], &vector[1], &conePos);
                Vec3_Add(&vector[2], &vector[2], &conePos);
                Vec3_Add(&vector[3], &vector[3], &conePos);

                Vec3_MulMat43(vector, vector, pViewMat);
                Vec3_MulMat43(&vector[1], &vector[1], pViewMat);
                Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
                Vec3_MulMat43(&vector[3], &vector[3], pViewMat);

                pXYZs->x = vector[0].x;
                pXYZs->y = vector[0].y;
                pXYZs->z = vector[0].z;
                pXYZs++;

                pXYZs->x = vector[1].x;
                pXYZs->y = vector[1].y;
                pXYZs->z = vector[1].z;
                pXYZs++;

                pXYZs->x = vector[2].x;
                pXYZs->y = vector[2].y;
                pXYZs->z = vector[2].z;
                pXYZs++;

                pXYZs->x = vector[3].x;
                pXYZs->y = vector[3].y;
                pXYZs->z = vector[3].z;
                pXYZs++;

                tempColour.x = pSpriteInfo->RGBA1.x;
                tempColour.y = pSpriteInfo->RGBA1.y;
                tempColour.z = pSpriteInfo->RGBA1.z;
                tempColour.w = pSpriteInfo->RGBA1.w * cappedSpeed;

                tempColour.w *= (1.0f - coneLengthOffset) * AB_SCALE_THE_SCALER_DOT_COM;

                colour = (unsigned int) tempColour.x | ((unsigned int) tempColour.y << 8)
                        | ((unsigned int) tempColour.z << 16) | ((unsigned int) tempColour.w << 24);
            }

            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
        }

        XEnable(X_CLIPPING);

        XVertexPointer((f32 *) pTempXYZs, 12);
        XColorPointer((u8 *) pTempRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pTempUVs, 8);
        XEdgeFlagPointer((s8 *) pTempEdges, 1);

        XDrawArrays(X_TRIANGLE_STRIP, 0, pSpriteInfo->numSprites * 4);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);

        XDisable(X_CLIPPING);
    }

    XEnable(X_CULL_FACE);
    XDepthMask(1);
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSprite_EngineGlows
================
*/
void VeffectTypeSprite_EngineGlows(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSprite *pSpriteInfo;
    f32 cd;
    f32 sd;
    f32 lifePoint;
    u32 colour;
    sVec4 tempColour;
    f32 size;
    s32 ct;
    s16 widthMod;
    s16 heightMod;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;
    sVec3 *pTempXYZs;
    u8 *pTempEdges;
    sVec2 *pTempUVs;
    s32 *pTempRGBAs;
    f32 currentSpeed;
    sPlayer *pPlayer;
    sCycle *pCycle;

    widthMod = 0;
    heightMod = 0;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    pTempXYZs = pVeffect->pXYZs;
    pTempEdges = (u8 *) pVeffect->pEdges;
    pTempUVs = pVeffect->pUVs;
    pTempRGBAs = (s32 *) pVeffect->pRGBAs;

    pCycle = pVeffect->pParent;

    if (gAIVar.raceAIBikeDetails[pCycle->cycleNo].bikeFlags & 1) {
        return;
    }

    if (gAIDEBUG_BreakPoint) {
        return;
    }
    currentSpeed = gAIVar.raceAIBikeDetails[pCycle->cycleNo].currentSpeed;

    pPlayer = PlayerGetPlayer(pCycle->cycleNo);

    if (pCycle->physics.controlMode == PHYSICS_CONTROL_ON) {
        currentSpeed = pCycle->physics.speed;
    }

    if (currentSpeed < AB_MinSpeed) {
        return;
    }

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);
    XEnable(X_BLEND);

    lifePoint = pVeffect->totalTime / ABS(pVeffect->lifetime);
    if (lifePoint < 0.0f) {
        lifePoint = 0.0f;
    }
    if (lifePoint > 1.0f) {
        lifePoint = 1.0f;
    }

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        sVec3 offset;
        sCycle *pCycle;
        s32 width;
        s32 height;

        pCycle = pVeffect->pParent;

        width = XTextureGetWidth(pVeffect->pXTX[ct]);
        height = XTextureGetHeight(pVeffect->pXTX[ct]);
        widthMod = width / height;
        heightMod = height / width;
        if (widthMod == 0) {
            widthMod = 1;
        }
        if (heightMod == 0) {
            heightMod = 1;
        }
        XBlendFunc(0, pSpriteInfo->blendFunc);

        XSetTexture(0, pVeffect->pXTX[ct]);

        tempColour.x = pSpriteInfo->RGBA1.x;
        tempColour.y = pSpriteInfo->RGBA1.y;
        tempColour.z = pSpriteInfo->RGBA1.z;
        tempColour.w = pSpriteInfo->RGBA1.w * currentSpeed;

        colour = (unsigned int) tempColour.x | ((unsigned int) tempColour.y << 8) | ((unsigned int) tempColour.z << 16)
                | ((unsigned int) tempColour.w << 24);

        pVeffect->misc = pSpriteInfo->initialAngle;

        UASSERT(3192, pVeffect->misc >= 0.0f && pVeffect->misc < 1024.0f);
        sd = gPSysClass.rotateTable[(unsigned int) pVeffect->misc].x;
        cd = gPSysClass.rotateTable[(unsigned int) pVeffect->misc].y;

        size = pSpriteInfo->sizeStart.x * (1.0f - lifePoint) + pSpriteInfo->sizeEnd.x * lifePoint * pVeffect->scale;

        if (pSpriteInfo->align == 0) {
            sVec3 glowPos;
            sVec3 vector[4];
            sVec3 tempVec;
            sMat33 matt;
            sVeffect *pTrail;

            pTrail = pCycle->veffectInfo.pEngineTrailRight[0];

            ParticleSystemBuildMat(&matt, &pSpriteInfo->norm);

            Mat33_Mul(&matt, &matt, &pVeffect->mat);

            Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);

            tempVec.z = 0.0f;

            Vec3_Add(&glowPos, &offset, &pVeffect->pos);

            tempVec.x = size * cd * widthMod + -size * -sd * heightMod;
            tempVec.y = size * sd * widthMod + -size * cd * heightMod;
            Vec3_MulMat(vector, &tempVec, &matt);

            tempVec.x = -size * cd * widthMod + -size * -sd * heightMod;
            tempVec.y = -size * sd * widthMod + -size * cd * heightMod;
            Vec3_MulMat(&vector[1], &tempVec, &matt);

            tempVec.x = size * cd * widthMod + -sd * size * heightMod;
            tempVec.y = size * sd * widthMod + size * cd * heightMod;
            Vec3_MulMat(&vector[2], &tempVec, &matt);

            tempVec.x = -size * cd * widthMod + -sd * size * heightMod;
            tempVec.y = -size * sd * widthMod + size * cd * heightMod;
            Vec3_MulMat(&vector[3], &tempVec, &matt);

            Vec3_Add(vector, vector, &glowPos);
            Vec3_Add(&vector[1], &vector[1], &glowPos);
            Vec3_Add(&vector[2], &vector[2], &glowPos);
            Vec3_Add(&vector[3], &vector[3], &glowPos);

            Vec3_MulMat43(vector, vector, pViewMat);
            Vec3_MulMat43(&vector[1], &vector[1], pViewMat);
            Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
            Vec3_MulMat43(&vector[3], &vector[3], pViewMat);

            pXYZs->x = vector[0].x;
            pXYZs->y = vector[0].y;
            pXYZs->z = vector[0].z;
            pXYZs++;

            pXYZs->x = vector[1].x;
            pXYZs->y = vector[1].y;
            pXYZs->z = vector[1].z;
            pXYZs++;

            pXYZs->x = vector[2].x;
            pXYZs->y = vector[2].y;
            pXYZs->z = vector[2].z;
            pXYZs++;

            pXYZs->x = vector[3].x;
            pXYZs->y = vector[3].y;
            pXYZs->z = vector[3].z;
            pXYZs++;
        }

        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;

        XEnable(X_CLIPPING);

        XVertexPointer((f32 *) pTempXYZs, 12);
        XColorPointer((u8 *) pTempRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pTempUVs, 8);
        XEdgeFlagPointer((s8 *) pTempEdges, 1);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);

        XDisable(X_CLIPPING);

        pTempXYZs += 4;
        pTempRGBAs += 4;
        pTempUVs += 4;
        pTempEdges += 4;
    }

    XEnable(X_CULL_FACE);
    XDepthMask(1);
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSprite
================
*/
void VeffectTypeSprite(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSprite *pSpriteInfo;
    f32 cd;
    f32 sd;
    sVec3 vector;
    u32 colour;
    f32 lifePoint;
    sVec4 tempColour;
    f32 sizeX;
    f32 sizeY;
    s32 ct;
    s16 widthMod;
    s16 heightMod;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;
    sVec3 *pTempXYZs;
    u8 *pTempEdges;
    sVec2 *pTempUVs;
    s32 *pTempRGBAs;
    s32 *pMisc;

    widthMod = 0;
    heightMod = 0;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    pTempXYZs = pVeffect->pXYZs;
    pTempEdges = (u8 *) pVeffect->pEdges;
    pTempUVs = pVeffect->pUVs;
    pTempRGBAs = (s32 *) pVeffect->pRGBAs;
    pMisc = pVeffect->pRunTime;

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);
    XEnable(X_BLEND);

    XSetTexture(0, NULL);

    for (ct = 0; ct < pVeffect->numTextures; ct++) {
        sVec3 offset;
        s32 width;
        s32 height;

        width = XTextureGetWidth(pVeffect->pXTX[ct]);
        height = XTextureGetHeight(pVeffect->pXTX[ct]);
        widthMod = width / height;
        heightMod = height / width;
        if (widthMod == 0) {
            widthMod = 1;
        }
        if (heightMod == 0) {
            heightMod = 1;
        }
        XBlendFunc(0, pSpriteInfo->blendFunc);

        XSetTexture(0, pVeffect->pXTX[ct]);

        lifePoint = pVeffect->totalTime / ABS(pVeffect->lifetime);
        if (lifePoint < 0.0f) {
            lifePoint = 0.0f;
        }
        if (lifePoint > 1.0f) {
            lifePoint = 1.0f;
        }

        tempColour.x = pSpriteInfo->RGBA1.x * (1.0f - lifePoint) + pSpriteInfo->RGBA2.x * lifePoint;
        tempColour.y = pSpriteInfo->RGBA1.y * (1.0f - lifePoint) + pSpriteInfo->RGBA2.y * lifePoint;
        tempColour.z = pSpriteInfo->RGBA1.z * (1.0f - lifePoint) + pSpriteInfo->RGBA2.z * lifePoint;
        tempColour.w = pSpriteInfo->RGBA1.w * (1.0f - lifePoint) + pSpriteInfo->RGBA2.w * lifePoint;

        if (pSpriteInfo->blendFunc == X_BLEND_ADDITIVE) {
            f32 alpha = tempColour.w / 255.0f;

            colour = (unsigned int) (tempColour.x * alpha) | ((unsigned int) (tempColour.y * alpha) << 8)
                    | ((unsigned int) (tempColour.z * alpha) << 16) | ((unsigned int) tempColour.w << 24);
        } else {
            colour = (unsigned int) tempColour.x | ((unsigned int) tempColour.y << 8)
                    | ((unsigned int) tempColour.z << 16) | ((unsigned int) tempColour.w << 24);
        }

        if (pSpriteInfo->rotate == 0.0f) {
            *pMisc = pSpriteInfo->initialAngle;
        } else {
            *pMisc += (int) pSpriteInfo->rotate;
            if (*pMisc < 0) {
                *pMisc = (1024.0f - (*pMisc < 0 ? -*pMisc : *pMisc));
            }
            if (*pMisc > 1023.0f) {
                *pMisc -= 1023;
            }
        }

        UASSERT(3439, *pMisc >= 0.0f && *pMisc < 1024.0f);
        sd = gPSysClass.rotateTable[*pMisc].x;
        cd = gPSysClass.rotateTable[*pMisc].y;

        if (lifePoint >= pSpriteInfo->sizeEndPoint) {
            sizeX = pSpriteInfo->sizeEnd.x;
            sizeY = pSpriteInfo->sizeEnd.y;
        } else {
            sizeX = pSpriteInfo->sizeStart.x * (pSpriteInfo->sizeEndPoint - lifePoint) + pSpriteInfo->sizeEnd.x
                    * lifePoint;
            sizeY = pSpriteInfo->sizeStart.y * (pSpriteInfo->sizeEndPoint - lifePoint) + pSpriteInfo->sizeEnd.y
                    * lifePoint;
        }

        if (pSpriteInfo->align == 0) {
            sVec3 vect[4];
            sVec3 tempVec;
            sMat33 matt;

            ParticleSystemBuildMat(&matt, &pSpriteInfo->norm);

            Mat33_Mul(&matt, &matt, &pVeffect->mat);

            Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);

            tempVec.z = 0.0f;
            tempVec.y = 0.0f;

            tempVec.x = sizeX * cd * widthMod + -sizeY * -sd * heightMod;
            tempVec.y = sizeX * sd * widthMod + -sizeY * cd * heightMod;
            Vec3_MulMat(vect, &tempVec, &matt);

            tempVec.x = -sizeX * cd * widthMod + -sizeY * -sd * heightMod;
            tempVec.y = -sizeX * sd * widthMod + -sizeY * cd * heightMod;
            Vec3_MulMat(&vect[1], &tempVec, &matt);

            Vec3_Add(vect, vect, &pVeffect->pos);
            Vec3_Add(&vect[1], &vect[1], &pVeffect->pos);

            Vec3_Add(vect, vect, &offset);
            Vec3_Add(&vect[1], &vect[1], &offset);

            Vec3_MulMat43(vect, vect, pViewMat);
            Vec3_MulMat43(&vect[1], &vect[1], pViewMat);

            tempVec.x = sizeX * cd * widthMod + -sd * sizeY * heightMod;
            tempVec.y = sizeX * sd * widthMod + sizeY * cd * heightMod;
            Vec3_MulMat(&vect[2], &tempVec, &matt);

            tempVec.x = -sizeX * cd * widthMod + -sd * sizeY * heightMod;
            tempVec.y = -sizeX * sd * widthMod + sizeY * cd * heightMod;
            Vec3_MulMat(&vect[3], &tempVec, &matt);

            Vec3_Add(&vect[2], &vect[2], &pVeffect->pos);
            Vec3_Add(&vect[3], &vect[3], &pVeffect->pos);

            Vec3_Add(&vect[2], &vect[2], &offset);
            Vec3_Add(&vect[3], &vect[3], &offset);

            Vec3_MulMat43(&vect[2], &vect[2], pViewMat);
            Vec3_MulMat43(&vect[3], &vect[3], pViewMat);

            pXYZs->x = vect[0].x;
            pXYZs->y = vect[0].y;
            pXYZs->z = vect[0].z;
            pXYZs++;

            pXYZs->x = vect[1].x;
            pXYZs->y = vect[1].y;
            pXYZs->z = vect[1].z;
            pXYZs++;

            pXYZs->x = vect[2].x;
            pXYZs->y = vect[2].y;
            pXYZs->z = vect[2].z;
            pXYZs++;

            pXYZs->x = vect[3].x;
            pXYZs->y = vect[3].y;
            pXYZs->z = vect[3].z;
            pXYZs++;
        } else {
            Vec3_MulMat(&offset, &pSpriteInfo->offset, &pVeffect->mat);
            Vec3_Add(&vector, &pVeffect->pos, &offset);
            Vec3_MulMat43(&vector, &vector, pViewMat);

            pXYZs->x = sizeX * cd * widthMod + vector.x + -sizeY * -sd * heightMod;
            pXYZs->y = sizeX * sd * widthMod + vector.y + -sizeY * cd * heightMod;
            pXYZs->z = vector.z;
            pXYZs++;
            pXYZs->x = -sizeX * cd * widthMod + vector.x + -sizeY * -sd * heightMod;
            pXYZs->y = -sizeX * sd * widthMod + vector.y + -sizeY * cd * heightMod;
            pXYZs->z = vector.z;
            pXYZs++;
            pXYZs->x = sizeX * cd * widthMod + vector.x + -sd * sizeY * heightMod;
            pXYZs->y = sizeX * sd * widthMod + vector.y + sizeY * cd * heightMod;
            pXYZs->z = vector.z;
            pXYZs++;
            pXYZs->x = -sizeX * cd * widthMod + vector.x + -sd * sizeY * heightMod;
            pXYZs->y = -sizeX * sd * widthMod + vector.y + sizeY * cd * heightMod;
            pXYZs->z = vector.z;
            pXYZs++;
        }

        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;

        XEnable(X_CLIPPING);

        XVertexPointer((f32 *) pTempXYZs, 12);
        XColorPointer((u8 *) pTempRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pTempUVs, 8);
        XEdgeFlagPointer((s8 *) pTempEdges, 1);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);

        XDisable(X_CLIPPING);

        pTempXYZs += 4;
        pTempRGBAs += 4;
        pTempUVs += 4;
        pTempEdges += 4;
        pMisc++;

        pSpriteInfo = (sVeffectSprite *) (pVeffect->pMiscInfo + (ct + 1) * 96);
    }

    XEnable(X_CULL_FACE);
    XDepthMask(1);
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSpriteChain
================
*/
void VeffectTypeSpriteChain(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSpriteChain *pSpriteInfo;
    f32 cd;
    f32 sd;
    sVec3 originOffset;
    sVec3 vector;
    u32 colour;
    f32 lifePoint;
    sVec4 tempColour;
    s32 ct;
    sVec3 curPos;
    sVec3 curPosStep;
    f32 spriteLen;
    sVeffectSpriteChainRun *pSpriteRun;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;
    pSpriteRun = pVeffect->pMiscPtr;

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);

    XBlendFunc(0, pSpriteInfo->blendFunc);
    XEnable(X_BLEND);

    XSetTexture(0, pVeffect->pXTX[0]);

    if (pSpriteInfo->lifetime <= 0.0f) {
        if (pSpriteInfo->blendFunc == X_BLEND_ADDITIVE) {
            f32 alpha = pSpriteInfo->RGBA1.w / 255.0f;

            colour = (unsigned int) (pSpriteInfo->RGBA1.x * alpha)
                    | ((unsigned int) (pSpriteInfo->RGBA1.y * alpha) << 8)
                    | ((unsigned int) (pSpriteInfo->RGBA1.z * alpha) << 16)
                    | ((unsigned int) pSpriteInfo->RGBA1.w << 24);
        } else {
            colour = (unsigned int) pSpriteInfo->RGBA1.x | ((unsigned int) pSpriteInfo->RGBA1.y << 8)
                    | ((unsigned int) pSpriteInfo->RGBA1.z << 16) | ((unsigned int) pSpriteInfo->RGBA1.w << 24);
        }
    }

    if (pVeffect->colourScale) {
        colour &= pVeffect->colourScale;
    }
    if (pVeffect->colourOverride) {
        colour = pVeffect->colourOverride;
    }

    sd = gPSysClass.rotateTable[0].x;
    cd = gPSysClass.rotateTable[0].y;

    originOffset.x = cd - sd;
    originOffset.y = sd + cd;

    if (pSpriteInfo->type == 0) {
        f32 stepScal;
        sVec3 normalised;

        pVeffect->misc2 = pSpriteInfo->num;

        stepScal = 1.0f / pSpriteInfo->num;
        Vec3_Sub(&curPosStep, &pVeffect->posTarget, &pVeffect->pos);
        Vec3_Scale(&curPosStep, stepScal);
        spriteLen = Vec3_Len(&curPosStep);

        Vec3_NormCopy(&normalised, &curPosStep);
        ParticleSystemBuildMat(&pVeffect->mat, &normalised);
    }

    for (ct = 0; ct < pVeffect->misc2; ct++) {
        if (pSpriteInfo->lifetime > 0.0f) {
            lifePoint = (pVeffect->currentTime - pSpriteRun->timeWhenStarted) / pSpriteRun->lifetime;
            if (lifePoint < 0.0f) {
                lifePoint = 0.0f;
            }
            if (lifePoint > 1.0f) {
                lifePoint = 1.0f;
            }
            tempColour.x = pSpriteInfo->RGBA1.x * (1.0f - lifePoint) + pSpriteInfo->RGBA2.x * lifePoint;
            tempColour.y = pSpriteInfo->RGBA1.y * (1.0f - lifePoint) + pSpriteInfo->RGBA2.y * lifePoint;
            tempColour.z = pSpriteInfo->RGBA1.z * (1.0f - lifePoint) + pSpriteInfo->RGBA2.z * lifePoint;
            tempColour.w = pSpriteInfo->RGBA1.w * (1.0f - lifePoint) + pSpriteInfo->RGBA2.w * lifePoint;

            if (pSpriteInfo->blendFunc == X_BLEND_ADDITIVE) {
                f32 alpha = tempColour.w / 255.0f;

                colour = (unsigned int) (tempColour.x * alpha) | ((unsigned int) (tempColour.y * alpha) << 8)
                        | ((unsigned int) (tempColour.z * alpha) << 16) | ((unsigned int) tempColour.w << 24);
            } else {
                colour = (unsigned int) tempColour.x | ((unsigned int) tempColour.y << 8)
                        | ((unsigned int) tempColour.z << 16) | ((unsigned int) tempColour.w << 24);
            }
        }

        if (pVeffect->colourScale) {
            colour &= pVeffect->colourScale;
        }
        if (pVeffect->colourOverride) {
            colour = pVeffect->colourOverride;
        }

        if (pSpriteInfo->align == 0) {
            sVec3 vector[4];
            sVec3 tempVec;
            sMat33 matt;
            sMat33 mattLocal;

            Vec3_MulMat(&tempVec, &pSpriteInfo->norm, &pVeffect->mat);

            ParticleSystemBuildMat(&mattLocal, &pSpriteInfo->norm);

            Mat33_Mul(&matt, &mattLocal, &pVeffect->mat);

            if (ct == 0) {
                tempVec.z = 0.0f;
                tempVec.x = -originOffset.y * pSpriteInfo->width;
                tempVec.y = 0.0f;
                Vec3_MulMat(&vector[2], &tempVec, &matt);

                tempVec.x = originOffset.x * pSpriteInfo->width;
                tempVec.y = 0.0f;
                Vec3_MulMat(&vector[3], &tempVec, &matt);

                Vec3_Copy(&curPos, &pVeffect->pos);

                Vec3_Add(&vector[2], &vector[2], &curPos);
                Vec3_Add(&vector[3], &vector[3], &curPos);

                Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
                Vec3_MulMat43(&vector[3], &vector[3], pViewMat);
            } else {
                if (pSpriteInfo->type == 0) {
                    if (ct == pSpriteInfo->num - 1) {
                        Vec3_Copy(&curPos, &pVeffect->posTarget);
                    } else {
                        Vec3_Add(&curPos, &curPos, &curPosStep);
                    }
                } else {
                    Vec3_Copy(&curPos, (sVec3 *) pSpriteRun);
                }
            }

            if (pSpriteInfo->type == 0) {
                tempVec.z = 0.0f;
                tempVec.y = 0.0f;
                tempVec.x = -originOffset.x * pSpriteInfo->width;

                if (ct == pSpriteInfo->num - 1) {
                    tempVec.y = 0.0f;
                } else {
                    tempVec.y = originOffset.y * spriteLen;
                    Vec3_Add(&tempVec, &tempVec, &pSpriteRun->wobble);
                }
                Vec3_MulMat(vector, &tempVec, &matt);

                tempVec.x = originOffset.y * pSpriteInfo->width;
                if (ct == pSpriteInfo->num - 1) {
                    tempVec.y = 0.0f;
                } else {
                    tempVec.y = originOffset.x * spriteLen;
                    Vec3_Add(&tempVec, &tempVec, &pSpriteRun->wobble);
                }
                Vec3_MulMat(&vector[1], &tempVec, &matt);
            } else {
                tempVec.z = 0.0f;
                tempVec.y = 0.0f;
                tempVec.x = -originOffset.x * pSpriteInfo->width;
                Vec3_MulMat(vector, &tempVec, &matt);

                tempVec.x = originOffset.y * pSpriteInfo->width;
                Vec3_MulMat(&vector[1], &tempVec, &matt);

                if (ct == 0) {
                    Vec3_Copy(&curPos, (sVec3 *) pSpriteRun);
                }
            }

            Vec3_Add(vector, vector, &curPos);
            Vec3_Add(&vector[1], &vector[1], &curPos);

            Vec3_MulMat43(vector, vector, pViewMat);
            Vec3_MulMat43(&vector[1], &vector[1], pViewMat);

            if (ct == 0) {
                pXYZs->x = vector[0].x;
                pXYZs->y = vector[0].y;
                pXYZs->z = vector[0].z;
                pXYZs++;

                pXYZs->x = vector[1].x;
                pXYZs->y = vector[1].y;
                pXYZs->z = vector[1].z;
                pXYZs++;

                pXYZs->x = vector[2].x;
                pXYZs->y = vector[2].y;
                pXYZs->z = vector[2].z;
                pXYZs++;

                pXYZs->x = vector[3].x;
                pXYZs->y = vector[3].y;
                pXYZs->z = vector[3].z;
                pXYZs++;

                *pRGBAs++ = colour;
                *pRGBAs++ = colour;
                *pRGBAs++ = colour;
                *pRGBAs++ = colour;
            } else {
                sVec3 *pTempXYZ = pXYZs - 4;
                u32 *pRGBAPrev = (u32 *) (pRGBAs - 4);

                pXYZs->x = vector[0].x;
                pXYZs->y = vector[0].y;
                pXYZs->z = vector[0].z;
                pXYZs++;

                pXYZs->x = vector[1].x;
                pXYZs->y = vector[1].y;
                pXYZs->z = vector[1].z;
                pXYZs++;

                pXYZs->x = pTempXYZ->x;
                pXYZs->y = pTempXYZ->y;
                pXYZs->z = pTempXYZ->z;
                pXYZs++;
                pTempXYZ++;

                pXYZs->x = pTempXYZ->x;
                pXYZs->y = pTempXYZ->y;
                pXYZs->z = pTempXYZ->z;
                pXYZs++;

                *pRGBAs++ = colour;
                *pRGBAs++ = colour;

                *pRGBAs++ = *pRGBAPrev;
                pRGBAPrev++;
                *pRGBAs++ = *pRGBAPrev;
            }
            {
                f32 scrollFac;

                scrollFac = 0.0f;
            }
        } else {
            Vec3_MulMat43(&vector, &pVeffect->pos, pViewMat);

            pXYZs->x = vector.x - originOffset.x;
            pXYZs->y = vector.y + originOffset.y;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x - originOffset.y;
            pXYZs->y = vector.y - originOffset.x;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x + originOffset.y;
            pXYZs->y = vector.y + originOffset.x;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x + originOffset.x;
            pXYZs->y = vector.y - originOffset.y;
            pXYZs->z = vector.z;
            pXYZs++;

            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
            *pRGBAs++ = colour;
        }

        pSpriteRun++;
    }

    pVeffect->misc = 0.0f;

    XEnable(X_CLIPPING);

    XVertexPointer((f32 *) pVeffect->pXYZs, 12);
    XColorPointer((u8 *) pVeffect->pRGBAs, 4);
    XTexCoordPointer(0, (f32 *) pVeffect->pUVs, 8);
    XEdgeFlagPointer(pVeffect->pEdges, 1);

    XDrawArrays(X_TRIANGLE_STRIP, 0, (int) (pVeffect->misc2 * 4.0f));

    XVertexPointer(NULL, 0);
    XColorPointer(NULL, 0);
    XTexCoordPointer(0, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    XDisable(X_CLIPPING);
    XEnable(X_CULL_FACE);
    XDepthMask(1);

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSpriteChainUpdate
================
*/
void VeffectTypeSpriteChainUpdate(sVeffect *pVeffect, f32 timeDelta)
{
    sVeffectSpriteChain *pSpriteInfo;
    s32 ct;
    sVeffectSpriteChainRun *pSpriteRun;

    pSpriteRun = pVeffect->pMiscPtr;
    pSpriteInfo = pVeffect->pMiscInfo;

    if (pSpriteInfo->randomFacRat != 0.0f) {
        if (pVeffect->totalTime > pVeffect->miscTime) {
            pVeffect->miscTime = pVeffect->totalTime + pSpriteInfo->randomFacRat;

            for (ct = 0; ct < pSpriteInfo->num; ct++) {
                pSpriteRun->wobble.x = VeffectRandom(-pSpriteInfo->randomFac.x, pSpriteInfo->randomFac.x);
                pSpriteRun->wobble.y = VeffectRandom(-pSpriteInfo->randomFac.y, pSpriteInfo->randomFac.y);
                pSpriteRun->wobble.z = VeffectRandom(-pSpriteInfo->randomFac.z, pSpriteInfo->randomFac.z);

                pSpriteRun++;
            }
        }
    }

    if (pVeffect->spriteTime != 0.0f) {
        if (pVeffect->stopMode == 2) {
            if (pVeffect->totalTime > pVeffect->spriteTime) {
                pVeffect->spriteTime = pVeffect->totalTime + pSpriteInfo->segmentAddLifetime * pVeffect->misc2;
                pVeffect->stopMode = 3;
            }
        }
        if (pVeffect->stopMode == 3) {
            if (pVeffect->totalTime > pVeffect->spriteTime) {
                pVeffect->stopMode = 0;
                VeffectRemove(pVeffect);
                return;
            }
        }

        if (pVeffect->totalTime > pVeffect->spriteTime) {
            pSpriteRun = pVeffect->pMiscPtr;
            pVeffect->spriteTime = pVeffect->totalTime + pSpriteInfo->segmentAddLifetime;

            pVeffect->misc2++;

            if (pVeffect->misc2 > pSpriteInfo->num) {
                s32 offset;
                memHandle *pBlockStart;
                memHandle *pBlockDest;

                pBlockStart = (memHandle *) (pSpriteRun + 1);
                pBlockDest = (memHandle *) pSpriteRun;

                pVeffect->misc2 = pSpriteInfo->num;

                Vec3_Copy(&pVeffect->pos, (sVec3 *) pSpriteRun);

                offset = (int) ((pVeffect->misc2 - 1.0f) * 36.0f);
                pSpriteRun = (sVeffectSpriteChainRun *) ((int) pVeffect->pMiscPtr + offset);

                pSpriteRun->timeWhenStarted = pVeffect->currentTime;
                pSpriteRun->lifetime = pSpriteInfo->lifetime;

                MemDEBUGBlockMove32(pBlockDest, pBlockStart, (pSpriteInfo->num - 1) * 36,
                        "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 4568);
            } else {
                s32 offset;
                sVeffectSpriteChainRun *pSpriteRunPrev;

                offset = (int) ((pVeffect->misc2 - 2.0f) * 36.0f);
                pSpriteRunPrev = (sVeffectSpriteChainRun *) ((int) pVeffect->pMiscPtr + offset);
                pSpriteRun = &pSpriteRunPrev[1];

                Vec3_Copy((sVec3 *) pSpriteRun, (sVec3 *) pSpriteRunPrev);

                pSpriteRun->timeWhenStarted = pVeffect->currentTime;
                pSpriteRun->lifetime = pSpriteInfo->lifetime;
            }
        }
    }
}

/*
================
VeffectSpriteUVScroll
================
*/
void VeffectSpriteUVScroll(sVec2 *pUVs, sVec2 *pScroll, s32 polyNum)
{
    sVec2 *pTempUVs = pUVs;

    if (polyNum == 0) {
        if (pScroll->y != 0.0f) {
            pTempUVs->y += pScroll->y;
            if (pTempUVs->y < 0.0f) {
                pTempUVs->y = 1.0f;
            }
            if (pTempUVs->y > 1.0f) {
                pTempUVs->y = 0.0f;
            }
            pTempUVs++;
            pTempUVs->y += pScroll->y;
            if (pTempUVs->y < 0.0f) {
                pTempUVs->y = 1.0f;
            }
            if (pTempUVs->y > 1.0f) {
                pTempUVs->y = 0.0f;
            }
            pTempUVs++;
            pTempUVs->y += pScroll->y;
            if (pTempUVs->y < 0.0f) {
                pTempUVs->y = 1.0f;
            }
            if (pTempUVs->y > 1.0f) {
                pTempUVs->y = 0.0f;
            }
            pTempUVs++;
            pTempUVs->y += pScroll->y;
            if (pTempUVs->y < 0.0f) {
                pTempUVs->y = 1.0f;
            }
            if (pTempUVs->y > 1.0f) {
                pTempUVs->y = 0.0f;
            }
            pTempUVs++;
        }
        if (pScroll->x != 0.0f) {
            pTempUVs = pUVs;
            pTempUVs->x += pScroll->x;
            if (pTempUVs->x < 0.0f) {
                pTempUVs->x = 1.0f;
            }
            if (pTempUVs->x > 1.0f) {
                pTempUVs->x = 0.0f;
            }
            pTempUVs++;
            pTempUVs->x += pScroll->x;
            if (pTempUVs->x < 0.0f) {
                pTempUVs->x = 1.0f;
            }
            if (pTempUVs->x > 1.0f) {
                pTempUVs->x = 0.0f;
            }
            pTempUVs++;
            pTempUVs->x += pScroll->x;
            if (pTempUVs->x < 0.0f) {
                pTempUVs->x = 1.0f;
            }
            if (pTempUVs->x > 1.0f) {
                pTempUVs->x = 0.0f;
            }
            pTempUVs++;
            pTempUVs->x += pScroll->x;
            if (pTempUVs->x < 0.0f) {
                pTempUVs->x = 1.0f;
            }
            if (pTempUVs->x > 1.0f) {
                pTempUVs->x = 0.0f;
            }
            pTempUVs++;
        }
        return;
    }

    if (pScroll->y != 0.0f) {
        pTempUVs->y += pScroll->y;
        if (pTempUVs->y < 0.0f) {
            pTempUVs->y = 1.0f;
        }
        if (pTempUVs->y > 1.0f) {
            pTempUVs->y = 0.0f;
        }
        pTempUVs++;
        pTempUVs->y += pScroll->y;
        if (pTempUVs->y < 0.0f) {
            pTempUVs->y = 1.0f;
        }
        if (pTempUVs->y > 1.0f) {
            pTempUVs->y = 0.0f;
        }
        pTempUVs++;
    }
    if (pScroll->x != 0.0f) {
        pTempUVs = pUVs;
        pTempUVs->x += pScroll->x;
        if (pTempUVs->x < 0.0f) {
            pTempUVs->x = 1.0f;
        }
        if (pTempUVs->x > 1.0f) {
            pTempUVs->x = 0.0f;
        }
        pTempUVs++;
        pTempUVs->x += pScroll->x;
        if (pTempUVs->x < 0.0f) {
            pTempUVs->x = 1.0f;
        }
        if (pTempUVs->x > 1.0f) {
            pTempUVs->x = 0.0f;
        }
        pTempUVs++;
    }
}

/*
================
VeffectTypeSpriteMulti
================
*/
void VeffectTypeSpriteMulti(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSpriteMulti *pSpriteInfo;
    f32 cd;
    f32 sd;
    sVec3 originOffset;
    sVec3 vector;
    u32 colour;
    f32 lifePoint;
    sVec4 tempColour;
    s32 ct;
    f32 sizeX;
    f32 sizeY;
    sVec3 *pDistort;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;

    pDistort = pVeffect->pMiscPtr;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    if (pVeffect->misc != 0.0f) {
        // nothing under this test in the release
    }

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();

    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);

    XBlendFunc(0, pSpriteInfo->sprite.blendFunc);
    XEnable(X_BLEND);

    XSetTexture(0, pVeffect->pXTX[0]);

    lifePoint = pVeffect->totalTime / ABS(pVeffect->lifetime);
    if (lifePoint < 0.0f) {
        lifePoint = 0.0f;
    }
    if (lifePoint > 1.0f) {
        lifePoint = 1.0f;
    }
    tempColour.x = pSpriteInfo->sprite.RGBA1.x * (1.0f - lifePoint) + pSpriteInfo->sprite.RGBA2.x * lifePoint;
    tempColour.y = pSpriteInfo->sprite.RGBA1.y * (1.0f - lifePoint) + pSpriteInfo->sprite.RGBA2.y * lifePoint;
    tempColour.z = pSpriteInfo->sprite.RGBA1.z * (1.0f - lifePoint) + pSpriteInfo->sprite.RGBA2.z * lifePoint;
    tempColour.w = pSpriteInfo->sprite.RGBA1.w * (1.0f - lifePoint) + pSpriteInfo->sprite.RGBA2.w * lifePoint;

    if (pSpriteInfo->sprite.blendFunc == X_BLEND_ADDITIVE) {
        f32 alpha;

        alpha = tempColour.w / 255.0f;
        colour = (unsigned int) tempColour.w | ((unsigned int) (tempColour.z * alpha) << 8)
                | ((unsigned int) (tempColour.y * alpha) << 16) | ((unsigned int) (tempColour.x * alpha) << 24);
    } else {
        colour = (unsigned int) tempColour.w | ((unsigned int) tempColour.z << 8) | ((unsigned int) tempColour.y << 16)
                | ((unsigned int) tempColour.x << 24);
    }

    sizeX = pSpriteInfo->sprite.sizeStart.x * (1.0f - lifePoint) + pSpriteInfo->sprite.sizeEnd.x * lifePoint;
    sizeY = pSpriteInfo->sprite.sizeStart.y * (1.0f - lifePoint) + pSpriteInfo->sprite.sizeEnd.y * lifePoint;

    for (ct = 0; ct < pSpriteInfo->numSprites; ct++) {
        s32 rotate;

        rotate = ct * pSpriteInfo->rotateOffset;
        sd = gPSysClass.rotateTable[rotate].x;
        cd = gPSysClass.rotateTable[rotate].y;

        originOffset.x = cd * sizeX + -sd * sizeX;
        originOffset.y = sd * sizeY + cd * sizeY;

        if (pSpriteInfo->sprite.align == 0) {
            sVec3 vector[4];
            sVec3 tempVec;
            sMat33 matt;
            sVec3 stv = { 0 };

            ParticleSystemBuildMat(&matt, &pSpriteInfo->sprite.norm);

            Mat33_Mul(&matt, &matt, &pVeffect->mat);

            tempVec.z = 0.0f;
            tempVec.y = 0.0f;

            tempVec.x = -originOffset.x;
            tempVec.y = originOffset.y;
            Vec3_MulMat(vector, &tempVec, &matt);

            tempVec.x = -originOffset.y;
            tempVec.y = -originOffset.x;
            Vec3_MulMat(&vector[1], &tempVec, &matt);

            stv.x = cd * sizeX;
            stv.y = -sd * sizeY;

            Vec3_Add(vector, vector, &pVeffect->pos);
            Vec3_Add(&vector[1], &vector[1], &pVeffect->pos);

            Vec3_Add(vector, vector, &stv);
            Vec3_Add(&vector[1], &vector[1], &stv);

            Vec3_MulMat43(vector, vector, pViewMat);
            Vec3_MulMat43(&vector[1], &vector[1], pViewMat);

            tempVec.x = originOffset.y * pDistort->x;
            tempVec.y = originOffset.x * pDistort->y;
            Vec3_MulMat(&vector[2], &tempVec, &matt);

            tempVec.x = originOffset.x * (1.0f - (pDistort->x - 1.0f));
            tempVec.y = -originOffset.y * (1.0f - (pDistort->y - 1.0f));
            Vec3_MulMat(&vector[3], &tempVec, &matt);

            Vec3_Add(&vector[2], &vector[2], &pVeffect->pos);
            Vec3_Add(&vector[3], &vector[3], &pVeffect->pos);

            Vec3_Add(&vector[2], &vector[2], &stv);
            Vec3_Add(&vector[3], &vector[3], &stv);

            Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
            Vec3_MulMat43(&vector[3], &vector[3], pViewMat);

            pXYZs->x = vector[0].x;
            pXYZs->y = vector[0].y;
            pXYZs->z = vector[0].z;
            pXYZs++;

            pXYZs->x = vector[1].x;
            pXYZs->y = vector[1].y;
            pXYZs->z = vector[1].z;
            pXYZs++;

            pXYZs->x = vector[2].x;
            pXYZs->y = vector[2].y;
            pXYZs->z = vector[2].z;
            pXYZs++;

            pXYZs->x = vector[3].x;
            pXYZs->y = vector[3].y;
            pXYZs->z = vector[3].z;
            pXYZs++;
        } else {
            Vec3_MulMat43(&vector, &pVeffect->pos, pViewMat);

            pXYZs->x = vector.x - originOffset.x;
            pXYZs->y = vector.y + originOffset.y;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x - originOffset.y;
            pXYZs->y = vector.y - originOffset.x;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x + originOffset.y;
            pXYZs->y = vector.y + originOffset.x;
            pXYZs->z = vector.z;
            pXYZs++;

            pXYZs->x = vector.x + originOffset.x;
            pXYZs->y = vector.y - originOffset.y;
            pXYZs->z = vector.z;
            pXYZs++;
        }

        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;
        *pRGBAs++ = colour;

        pDistort++;
    }

    pVeffect->misc = 0.0f;

    XEnable(X_CLIPPING);

    XVertexPointer((f32 *) pVeffect->pXYZs, 12);
    XColorPointer((u8 *) pVeffect->pRGBAs, 4);
    XTexCoordPointer(0, (f32 *) pVeffect->pUVs, 8);
    XEdgeFlagPointer(pVeffect->pEdges, 1);

    XDrawArrays(X_TRIANGLE_STRIP, 0, pSpriteInfo->numSprites * 4);

    XVertexPointer(NULL, 0);
    XColorPointer(NULL, 0);
    XTexCoordPointer(0, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    XDisable(X_CLIPPING);
    XEnable(X_CULL_FACE);
    XDepthMask(1);
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSpriteMultiUpdate
================
*/
void VeffectTypeSpriteMultiUpdate(sVeffect *pVeffect, f32 timeDelta)
{
    sVeffectSpriteMulti *pSpriteMulti = pVeffect->pMiscInfo;
    sVec3 *pDistort = pVeffect->pMiscPtr;
    s32 ct;
    f32 distortRangeX;
    f32 distortRangeY;

    distortRangeX = 1.0f - pSpriteMulti->distort.x;
    distortRangeY = 1.0f - pSpriteMulti->distort.y;

    if (pVeffect->currentTime > pVeffect->miscTime) {
        pVeffect->miscTime = pVeffect->currentTime + pSpriteMulti->flickerRate;
        if (pVeffect->misc != 0.0f) {
            pVeffect->misc = 0.0f;
        } else {
            pVeffect->misc = 1.0f;
        }
    }

    for (ct = 0; ct < pSpriteMulti->numSprites; ct++) {
        if (pVeffect->currentTime > pDistort->z) {
            pDistort->z = pVeffect->spriteTime + pSpriteMulti->distort.z;

            if (distortRangeX > 0.0f) {
                pDistort->x = VeffectRandom(1.0f, distortRangeX);
            } else {
                pDistort->x = VeffectRandom(1.0f, 1.0f - distortRangeX);
            }

            pDistort->y = VeffectRandom(distortRangeY, -distortRangeY) + 1.0f;
        }

        pDistort++;
    }
}

/*
================
VeffectTypeSpriteAnim
================
*/
void VeffectTypeSpriteAnim(sVeffect *pVeffect, sMat43 *pViewMat)
{
    sVeffectSpriteAnim *pSpriteInfo;
    f32 cd;
    f32 sd;
    sVec3 originOffset;
    u32 colour;
    f32 lifePoint;
    sVec4 tempColour;
    f32 sizeX;
    f32 sizeY;
    sVec3 vector[4];
    sVec3 tempVec;
    sMat33 matt;
    sVec3 *pXYZs;
    u8 *pEdges;
    sVec2 *pUVs;
    s32 *pRGBAs;

    pXYZs = pVeffect->pXYZs;
    pEdges = (u8 *) pVeffect->pEdges;
    pUVs = pVeffect->pUVs;
    pRGBAs = (s32 *) pVeffect->pRGBAs;

    pSpriteInfo = pVeffect->pMiscInfo;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);

    XBlendFunc(0, pSpriteInfo->blendFunc);
    XEnable(X_BLEND);

    UASSERT(5003, pVeffect->misc < pSpriteInfo->numFrames);

    XSetTexture(0, pVeffect->pXTX[(int) pVeffect->misc]);

    lifePoint = pVeffect->totalTime / ABS(pVeffect->lifetime);
    if (lifePoint < 0.0f) {
        lifePoint = 0.0f;
    }
    if (lifePoint > 1.0f) {
        lifePoint = 1.0f;
    }
    tempColour.x = pSpriteInfo->RGBA1.x * (1.0f - lifePoint) + pSpriteInfo->RGBA2.x * lifePoint;
    tempColour.y = pSpriteInfo->RGBA1.y * (1.0f - lifePoint) + pSpriteInfo->RGBA2.y * lifePoint;
    tempColour.z = pSpriteInfo->RGBA1.z * (1.0f - lifePoint) + pSpriteInfo->RGBA2.z * lifePoint;
    tempColour.w = pSpriteInfo->RGBA1.w * (1.0f - lifePoint) + pSpriteInfo->RGBA2.w * lifePoint;

    if (pSpriteInfo->blendFunc == X_BLEND_ADDITIVE) {
        f32 alpha;

        alpha = tempColour.w / 255.0f;
        colour = (unsigned int) tempColour.w | ((unsigned int) (tempColour.z * alpha) << 8)
                | ((unsigned int) (tempColour.y * alpha) << 16) | ((unsigned int) (tempColour.x * alpha) << 24);
    } else {
        colour = (unsigned int) tempColour.w | ((unsigned int) tempColour.z << 8) | ((unsigned int) tempColour.y << 16)
                | ((unsigned int) tempColour.x << 24);
    }

    sizeX = pSpriteInfo->sizeStart.x * (1.0f - lifePoint) + pSpriteInfo->sizeEnd.x * lifePoint;
    sizeY = pSpriteInfo->sizeStart.y * (1.0f - lifePoint) + pSpriteInfo->sizeEnd.y * lifePoint;

    sd = gPSysClass.rotateTable[pSpriteInfo->initialAngle].x;
    cd = gPSysClass.rotateTable[pSpriteInfo->initialAngle].y;

    originOffset.x = cd * sizeX + -sd * sizeX;
    originOffset.y = sd * sizeY + cd * sizeY;

    if (pSpriteInfo->align == 0) {
        ParticleSystemBuildMat(&matt, &pSpriteInfo->norm);

        Mat33_Mul(&matt, &matt, &pVeffect->mat);

        tempVec.z = 0.0f;
        tempVec.y = 0.0f;

        tempVec.x = -originOffset.x;
        tempVec.y = originOffset.y;
        Vec3_MulMat(vector, &tempVec, &matt);

        tempVec.x = -originOffset.y;
        tempVec.y = -originOffset.x;
        Vec3_MulMat(&vector[1], &tempVec, &matt);

        Vec3_Add(vector, vector, &pVeffect->pos);
        Vec3_Add(&vector[1], &vector[1], &pVeffect->pos);

        Vec3_MulMat43(vector, vector, pViewMat);
        Vec3_MulMat43(&vector[1], &vector[1], pViewMat);

        tempVec.x = originOffset.y;
        tempVec.y = originOffset.x;
        Vec3_MulMat(&vector[2], &tempVec, &matt);

        tempVec.x = originOffset.x;
        tempVec.y = -originOffset.y;
        Vec3_MulMat(&vector[3], &tempVec, &matt);

        Vec3_Add(&vector[2], &vector[2], &pVeffect->pos);
        Vec3_Add(&vector[3], &vector[3], &pVeffect->pos);

        Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
        Vec3_MulMat43(&vector[3], &vector[3], pViewMat);

        pXYZs->x = vector[0].x;
        pXYZs->y = vector[0].y;
        pXYZs->z = vector[0].z;
        pXYZs++;

        pXYZs->x = vector[1].x;
        pXYZs->y = vector[1].y;
        pXYZs->z = vector[1].z;
        pXYZs++;

        pXYZs->x = vector[2].x;
        pXYZs->y = vector[2].y;
        pXYZs->z = vector[2].z;
        pXYZs++;

        pXYZs->x = vector[3].x;
        pXYZs->y = vector[3].y;
        pXYZs->z = vector[3].z;
        pXYZs++;
    } else {
        Vec3_MulMat43(vector, &pVeffect->pos, pViewMat);

        pXYZs->x = vector[0].x - originOffset.x;
        pXYZs->y = vector[0].y + originOffset.y;
        pXYZs->z = vector[0].z;
        pXYZs++;

        pXYZs->x = vector[0].x - originOffset.y;
        pXYZs->y = vector[0].y - originOffset.x;
        pXYZs->z = vector[0].z;
        pXYZs++;

        pXYZs->x = vector[0].x + originOffset.y;
        pXYZs->y = vector[0].y + originOffset.x;
        pXYZs->z = vector[0].z;
        pXYZs++;

        pXYZs->x = vector[0].x + originOffset.x;
        pXYZs->y = vector[0].y - originOffset.y;
        pXYZs->z = vector[0].z;
        pXYZs++;
    }

    *pRGBAs++ = colour;
    *pRGBAs++ = colour;
    *pRGBAs++ = colour;
    *pRGBAs++ = colour;

    XEnable(X_CLIPPING);

    XVertexPointer((f32 *) pVeffect->pXYZs, 12);
    XColorPointer((u8 *) pVeffect->pRGBAs, 4);
    XTexCoordPointer(0, (f32 *) pVeffect->pUVs, 8);
    XEdgeFlagPointer(pVeffect->pEdges, 1);

    XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

    XVertexPointer(NULL, 0);
    XColorPointer(NULL, 0);
    XTexCoordPointer(0, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    XDisable(X_CLIPPING);
    XEnable(X_CULL_FACE);
    XDepthMask(1);
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VeffectTypeSpriteAnimUpdate
================
*/
void VeffectTypeSpriteAnimUpdate(sVeffect *pVeffect, f32 timeDelta)
{
    sVeffectSpriteAnim *pSpriteAnim = pVeffect->pMiscInfo;

    if (pVeffect->currentTime > pVeffect->miscTime) {
        pVeffect->miscTime = pVeffect->currentTime + pSpriteAnim->timeBetweenFrames;

        if (pSpriteAnim->mode == 1) {
            if (pVeffect->misc2 == 0.0f) {
                pVeffect->misc++;
                if (pVeffect->misc == pSpriteAnim->numFrames) {
                    pVeffect->misc--;
                    pVeffect->misc2 = 1.0f;
                }
            } else {
                pVeffect->misc--;
                if (pVeffect->misc < 0.0f) {
                    pVeffect->misc = 0.0f;
                    pVeffect->misc2 = 0.0f;
                }
            }
        }

        if (pSpriteAnim->mode == 0) {
            pVeffect->misc++;
            if (pVeffect->misc == pSpriteAnim->numFrames) {
                pVeffect->misc = 0.0f;
            }
        }
    }
}

/*
================
VeffectBikeExplosion
================
*/
void VeffectBikeExplosion(void *pParent, f32 time, s32 mode)
{
    sCycle *pCycle = pParent;
    s32 ct;
    sVeffectBikeExplosion *pExpl = &pCycle->status.explosion;
    sVec3 bikeNormal = { 0.0f, 1.0f, 0.0f };

    if (!pCycle->pCycleResVeffect->pExplosion) {
        pCycle->status.alive = 2;
    } else {
        Vec3_MulMat(&bikeNormal, &bikeNormal, &pCycle->mat);

        if (mode == 0) {
            sCycleVR2 *pCycleVR2 = &pCycle->pCycleResVeffect->pExplosion->vr;

            pExpl->bikeTime = time;
            pExpl->pBikeExplosion =
                    VeffectAdd((u32) pCycleVR2->pVeffect, &pCycle->pos, (sVec3 *) pCycleVR2, &bikeNormal, 4,
                    &pExpl->pBikeExplosion, 0);

            pExpl->bikeSubStart[0] = 250.0f;
            pExpl->bikeSubStart[1] = 650.0f;
            pExpl->bikeSubStart[2] = 1250.0f;
            pExpl->bikeSubStart[3] = 450.0f;
            pExpl->bikeSubStart[4] = 2250.0f;
            pExpl->bikeSubStart[5] = 2850.0f;

            for (ct = 0; ct < 6; ct++) {
                pExpl->pBikeSubExplosion[ct] = NULL;
                pExpl->pBikeSubExplosionSmoke[ct] = NULL;
                pExpl->bikeSubMode[ct] = 0;
                Vec3_Copy(&pExpl->bikeSubPos[ct], &pCycle->pos);
            }

            pExpl->active = 1;
        } else {
            if (pExpl->active) {
                sCycleVR2 *pCycleVR2 = (sCycleVR2 *) (pCycle->pCycleResVeffect->pExplosion + 1);

                for (ct = 0; ct < 6; ct++) {
                    if (pExpl->bikeSubStart[ct] + pExpl->bikeTime < time && pExpl->bikeSubMode[ct] == 0) {
                        sVec3 offset = { 0 };

                        pExpl->pBikeSubExplosion[ct] =
                                VeffectAdd((u32) pCycleVR2->pVeffect, &pExpl->bikeSubPos[ct], &offset, &bikeNormal, 4,
                                NULL, 0);
                        pExpl->bikeSubMode[ct] = 1;

                        if (ct % 2) {
                            pExpl->bikeSubAcc[ct].x = VeffectRandom(0.0f, 1.25f);
                        } else {
                            pExpl->bikeSubAcc[ct].x = VeffectRandom(-1.25f, 0.0f);
                        }
                        pExpl->bikeSubAcc[ct].y = VeffectRandom(0.3f, 1.2f);
                        pExpl->bikeSubAcc[ct].z = VeffectRandom(-1.25f, 1.25f);

                        Vec3_Scale(&pExpl->bikeSubAcc[ct], 0.5f);
                    }
                }

                for (ct = 0; ct < 6; ct++) {
                    if (pExpl->bikeSubMode[ct] == 1) {
                        sVec3 grav = { 0.0f, -0.01f, 0.0f };

                        Vec3_Add(&pExpl->bikeSubAcc[ct], &pExpl->bikeSubAcc[ct], &grav);

                        Vec3_Add(&pExpl->bikeSubPos[ct], &pExpl->bikeSubPos[ct], &pExpl->bikeSubAcc[ct]);
                        Vec3_Scale(&pExpl->bikeSubAcc[ct], 0.96f);

                        if (pExpl->bikeSubPos[ct].y < pCycle->pos.y) {
                            pExpl->bikeSubPos[ct].y = pCycle->pos.y;
                            pExpl->bikeSubAcc[ct].y = -pExpl->bikeSubAcc[ct].y;

                            if (ABS(pExpl->bikeSubAcc[ct].y) < 0.01f) {
                                Vec3_Set(&pExpl->bikeSubAcc[ct], 0.0f, 0.0f, 0.0f);

                                if (pExpl->pBikeSubExplosion[ct]) {
                                    VeffectStop(pExpl->pBikeSubExplosion[ct], 0);
                                    pExpl->pBikeSubExplosion[ct] = NULL;
                                    pExpl->bikeSubMode[ct] = 2;
                                }
                            }
                        }
                    }
                }
            }

            if (!pExpl->pBikeExplosion) {
                for (ct = 0; ct < 6; ct++) {
                    if (pExpl->pBikeSubExplosion[ct]) {
                        VeffectStop(pExpl->pBikeSubExplosion[ct], 0);
                        pExpl->pBikeSubExplosion[ct] = NULL;
                    }
                    if (pExpl->pBikeSubExplosionSmoke[ct]) {
                        VeffectStop(pExpl->pBikeSubExplosionSmoke[ct], 0);
                        pExpl->pBikeSubExplosionSmoke[ct] = NULL;
                        pExpl->bikeSubMode[ct] = 0;
                    }
                }
                pExpl->active = 0;
                pCycle->status.alive = 2;
            }
        }
    }
}

/*
================
VeffectTypeRainSnow
================
*/
void VeffectTypeRainSnow(sVeffect *pVeffect)
{
    sVec3 camDir = { 0.0f, 0.0f, 1.0f };
    sVec3 wld = { 0.0f, 0.0f, 1.0f };
    f32 dp;
    f32 rate;
    f32 dplr;

    Vec3_MulMat(&camDir, &camDir, CameraGetMatrix(0));

    dp = Vec3_Dot(&camDir, &pVeffect->norm);

    rate = (1.0f - dp) / 2.0f;
    ParticleSystemUpdateEmitterRate(pVeffect->pPsys[0], rate);

    camDir.x = 0.0f;
    camDir.y = 0.0f;
    camDir.z = 1.0f;
    Vec3_MulMat(&camDir, &camDir, CameraGetMatrix(0));
    dplr = Vec3_Dot(&camDir, &wld);

    rate = pVeffect->misc - dplr;
    rate *= 256.0f;

    Vec3_Copy(&wld, &pVeffect->pPsys[0]->pDesc->force);
    Vec3_Scale(&wld, dp > 0.0f ? 1.0f - dp : dp + 1.0f);

    camDir.x = rate;
    camDir.y = 0.0f;
    camDir.z = 0.0f;
    Vec3_Add(&wld, &wld, &camDir);

    pVeffect->misc = dplr;

    ParticleSystemUpdateForce(pVeffect->pPsys[0], &wld, 0);
}

/*
================
VeffectUpdateParams
================
*/
void VeffectUpdateParams(sVeffect *pVeffect, s32 whichComponent, f32 value, s32 flags)
{
    if (flags & 1) {
        if (pVeffect->pParticleSysDef[whichComponent]->emitterControl & 1) {
            ParticleSystemUpdateEmitterRate(pVeffect->pPsys[whichComponent], value);
        }
    }

    if (flags & 2) {
        if (pVeffect->pParticleSysDef[whichComponent]->emitterControl & 2) {
            ParticleSystemUpdateEmitterLifetime(pVeffect->pPsys[whichComponent], value);
        }
    }

    if (flags & 4) {
        if (pVeffect->pParticleSysDef[whichComponent]->emitterControl & 4) {
            ParticleSystemUpdateVelocityScale(pVeffect->pPsys[whichComponent], value);
        }
    }

    if (flags & 8) {
        if (pVeffect->pParticleSysDef[whichComponent]->emitterControl & 8) {
            ParticleSystemUpdateSizeScale(pVeffect->pPsys[whichComponent], value, 2.0f);
        }
    }
    if (flags & 0x10) {
        if (pVeffect->pParticleSysDef[whichComponent]->emitterControl & 0x10) {
            ParticleSystemUpdateSizeScale(pVeffect->pPsys[whichComponent], value, 1.0f);
        }
    }
}

/*
================
VeffectPolySetup
================
*/
void VeffectPolySetup(sVeffect *pVeffect, s32 numPolys, s32 type, void *ptr)
{
    s8 *pEdges;
    sVec2 *pUVs;

    switch (type) {
    case 22:
        {
            sRocketTrailRT *rocketTrailRT = NULL;
            u32 size = numPolys * 28 + 8;

            pVeffect->pRunTime = NULL;
            if (!MemDEBUGBlockAllocLo(&pVeffect->pRunTime, size, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 5495)) {
                UASSERT(5498, 0);
            }
            memset(pVeffect->pRunTime, 0, size);
            rocketTrailRT = pVeffect->pRunTime;
            rocketTrailRT->nodeCount = 0;
            rocketTrailRT->nodes = (sRocketTrailNodeRT *) ((int) pVeffect->pRunTime + 8);
            break;
        }
    case 13:
    case 14:
        {
            s32 sizeUVs = numPolys * 8;
            s32 sizeRGBAs = numPolys * 4;
            s32 sizeXYZs = numPolys * 12;
            s32 sizeEdges = numPolys;
            s32 size;

            size = sizeUVs + sizeRGBAs + sizeXYZs + sizeEdges;

            pVeffect->pUVs = NULL;

            if (!MemDEBUGBlockAllocLo((memHandle *) &pVeffect->pUVs, size, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
                    5520)) {
                UASSERT(5523, 0);
            }
            memset(pVeffect->pUVs, 0, size);
            pVeffect->pRGBAs = (u32 *) &pVeffect->pUVs[numPolys];
            pVeffect->pXYZs = (sVec3 *) &pVeffect->pRGBAs[numPolys];
            pVeffect->pEdges = (s8 *) &pVeffect->pXYZs[numPolys];

            if (!pVeffect->pRGBAs) {
                UASSERT(5532, 0);
            }

            VeffectUpdateEngineTrail_UVs(pVeffect, numPolys);
            break;
        }
    case 4:
    case 12:
    case 15:
        {
            s32 ct;
            s32 *pMisc;

            if (numPolys == 1) {
                pVeffect->pEdges =
                        MemFragDEBUGCreate(gVeffectVar.pPoolSprite, "X:/Dev/XG4/CODE/MAIN/src/veffect.c", 5550);
                pVeffect->pUVs = (sVec2 *) (pVeffect->pEdges + 4);
                pVeffect->pRGBAs = (u32 *) (pVeffect->pUVs + 4);
                pVeffect->pXYZs = (sVec3 *) (pVeffect->pRGBAs + 4);
                pVeffect->pRunTime = pVeffect->pXYZs + 4;
            } else {
                s32 size = numPolys * 116;

                if (!MemDEBUGBlockAllocLo((memHandle *) &pVeffect->pEdges, size, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
                        5561)) {
                    UASSERT(5564, 0);
                }
                pVeffect->pUVs = (sVec2 *) &pVeffect->pEdges[numPolys * 4];
                pVeffect->pRGBAs = (u32 *) &pVeffect->pUVs[numPolys * 4];
                pVeffect->pXYZs = (sVec3 *) &pVeffect->pRGBAs[numPolys * 4];
                pVeffect->pRunTime = &pVeffect->pXYZs[numPolys * 4];
            }

            if (!pVeffect->pEdges) {
                UASSERT(5578, 0);
            }

            pEdges = pVeffect->pEdges;
            pUVs = pVeffect->pUVs;
            pMisc = pVeffect->pRunTime;

            for (ct = 0; ct < numPolys; ct++) {
                *pEdges++ = 1;
                *pEdges++ = 0;
                *pEdges++ = 0;
                *pEdges++ = 0;

                pUVs->x = 0.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 0.0f;
                pUVs->y = 1.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 1.0f;
                pUVs++;

                *pMisc++ = 0;
            }
        }
        break;
    case 6:
        {
            s32 ct;
            s32 size;
            sVec3 *pDistort;

            size = numPolys * 116;

            if (!MemDEBUGBlockAllocLo((memHandle *) &pVeffect->pEdges, size, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
                    5611)) {
                UASSERT(5614, 0);
            }
            pVeffect->pMiscPtr = &pVeffect->pEdges[numPolys * 104];
            pDistort = pVeffect->pMiscPtr;

            pVeffect->pUVs = (sVec2 *) &pVeffect->pEdges[numPolys * 4];
            pVeffect->pRGBAs = (u32 *) &pVeffect->pUVs[numPolys * 4];
            pVeffect->pXYZs = (sVec3 *) &pVeffect->pRGBAs[numPolys * 4];
            pVeffect->pRunTime = &pVeffect->pXYZs[numPolys * 4];

            pEdges = pVeffect->pEdges;
            pUVs = pVeffect->pUVs;

            for (ct = 0; ct < numPolys; ct++) {
                *pEdges++ = 1;
                *pEdges++ = 0;
                *pEdges++ = 0;
                *pEdges++ = 0;

                pUVs->x = 0.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 0.0f;
                pUVs->y = 1.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 1.0f;
                pUVs++;

                pDistort->x = 1.0f;
                pDistort->y = 1.0f;
                pDistort->z = 0.0f;
                pDistort++;
            }
        }
        break;
    default:
        {
            s32 ct;
            sVeffectSpriteChainRun *pSpriteRun;
            s32 size;

            size = numPolys * 140;

            if (!MemDEBUGBlockAllocLo((memHandle *) &pVeffect->pEdges, size, "X:/Dev/XG4/CODE/MAIN/src/veffect.c",
                    5758)) {
                UASSERT(5761, 0);
            }

            pVeffect->pMiscPtr = &pVeffect->pEdges[numPolys * 104];
            pSpriteRun = pVeffect->pMiscPtr;

            pVeffect->pUVs = (sVec2 *) &pVeffect->pEdges[numPolys * 4];
            pVeffect->pRGBAs = (u32 *) &pVeffect->pUVs[numPolys * 4];
            pVeffect->pXYZs = (sVec3 *) &pVeffect->pRGBAs[numPolys * 4];

            pEdges = pVeffect->pEdges;
            pUVs = pVeffect->pUVs;

            for (ct = 0; ct < numPolys; ct++) {
                *pEdges++ = 1;
                *pEdges++ = 0;
                *pEdges++ = 0;
                *pEdges++ = 0;

                pUVs->x = 0.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 0.0f;
                pUVs++;
                pUVs->x = 0.0f;
                pUVs->y = 1.0f;
                pUVs++;
                pUVs->x = 1.0f;
                pUVs->y = 1.0f;
                pUVs++;

                if (ct == 0) {
                    sVeffectSpriteChain *pSpriteInfo = ptr;

                    pSpriteRun->active = 1;
                    pSpriteRun->lifetime = pSpriteInfo->lifetime;
                } else {
                    pSpriteRun->active = 0;
                    pSpriteRun->lifetime = 0.0f;
                }

                pSpriteRun->position.x = 0.0f;
                pSpriteRun->position.y = 0.0f;
                pSpriteRun->position.z = 0.0f;
                pSpriteRun->wobble.x = 0.0f;
                pSpriteRun->wobble.y = 0.0f;
                pSpriteRun->wobble.z = 0.0f;
                pSpriteRun++;
            }
        }

        break;
    }
}

/*
================
VeffectNormalArrow
================
*/
void VeffectNormalArrow(sMat33 *pMat, sVec3 *pPos)
{
    sVec3 arrow[3];
    s32 r;
    s32 b;

    arrow[0].x = 0.0f;
    arrow[0].y = 0.0f;
    arrow[0].z = 6.4f;

    arrow[1].x = -1.6f;
    arrow[1].y = 0.0f;
    arrow[1].z = 4.8f;

    arrow[2].x = 1.6f;
    arrow[2].y = 0.0f;
    arrow[2].z = 4.8f;

    r = 64;
    b = 255;

    Vec3_MulMat(arrow, arrow, pMat);
    Vec3_MulMat(&arrow[1], &arrow[1], pMat);
    Vec3_MulMat(&arrow[2], &arrow[2], pMat);

    Vec3_Add(arrow, arrow, pPos);
    Vec3_Add(&arrow[1], &arrow[1], pPos);
    Vec3_Add(&arrow[2], &arrow[2], pPos);

    XBegin(X_LINES);
    XColor((unsigned char) r, 64, (unsigned char) b, 255);
    XVertex(pPos->x, pPos->y, pPos->z);
    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);

    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);
    XVertex(arrow[1].x, arrow[1].y, arrow[1].z);

    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);
    XVertex(arrow[2].x, arrow[2].y, arrow[2].z);
    XEnd();
}

/*
================
PointToLineDistance
================
*/
f32 PointToLineDistance(sVec3 *pvPoint, sVec3 *pvLinePoint, sVec3 *pvLineDirection)
{
    sVec3 vSightLine;
    sVec3 vDistance;

    Vec3_Sub(&vSightLine, pvPoint, pvLinePoint);
    Vec3_Cross(&vDistance, &vSightLine, pvLineDirection);

    return Vec3_Len(&vDistance);
}

/*
================
CheatCylinderRadius
================
*/
void CheatCylinderRadius(sVec3 *pvCameraPos, sVec3 *pvCylinderAxisPoint, sVec3 *pvCylinderAxisDirection,
        f32 cylinderRadius, sVec3 *pvRadius)
{
    sVec3 vSightLine;

    Vec3_Sub(&vSightLine, pvCameraPos, pvCylinderAxisPoint);
    Vec3_Cross(pvRadius, pvCylinderAxisDirection, &vSightLine);

    if (Vec3_LenSquared(pvRadius) > 0.000797f) {
        f32 distanceViewerToAxis;
        f32 distanceViewerToCylinderSq;

        Vec3_Normalise(pvRadius);

        distanceViewerToAxis = PointToLineDistance(pvCameraPos, pvCylinderAxisPoint, pvCylinderAxisDirection);

        distanceViewerToCylinderSq = Math_Sqr(distanceViewerToAxis) - Math_Sqr(cylinderRadius);
        if (distanceViewerToCylinderSq > 0.000797f) {
            Vec3_Scale(pvRadius, distanceViewerToAxis * cylinderRadius / sqrtf(distanceViewerToCylinderSq));
        } else {
            Vec3_Zero(pvRadius);
        }
        return;
    }

    Vec3_Zero(pvRadius);
}

/*
================
HzRotatedRadius
================
*/
void HzRotatedRadius(sVec3 *pvAxis, f32 angle, sVec3 *pvRadius)
{
    f32 angSin = sinf(angle);
    f32 angCos = cosf(angle);

    if (pvAxis->y < 0.999203f) {
        sVec3 vXR;
        sVec3 vYR;

        vXR.x = -pvAxis->z;
        vXR.y = 0.0f;
        vXR.z = pvAxis->x;
        Vec3_NormaliseAcc(&vXR);
        Vec3_Cross(&vYR, &vXR, pvAxis);

        pvRadius->x = angCos * vXR.x + angSin * vYR.x;
        pvRadius->y = angCos * vXR.y + angSin * vYR.y;
        pvRadius->z = angCos * vXR.z + angSin * vYR.z;
    } else {
        pvRadius->x = angCos;
        pvRadius->y = 0.0f;
        pvRadius->z = angSin;
    }
}

/*
================
MidPointFractalize
================
*/
int MidPointFractalize(f32 *destSamples, f32 *sourceSamples, int nSourceSamples, f32 noiseAmplitude, f32 fractalFactor,
        int nIterations)
{
    int ct = 0;

    for (ct = nSourceSamples - 1; ct > 0; ct--) {
        destSamples[ct * 2 - 1] = (sourceSamples[ct] + sourceSamples[ct - 1]) * 0.5f
                + VeffectRandom(-noiseAmplitude, noiseAmplitude);
        destSamples[ct * 2] = sourceSamples[ct] + VeffectRandom(-noiseAmplitude, noiseAmplitude);
    }

    destSamples[nSourceSamples * 2 - 1] = (*sourceSamples + sourceSamples[nSourceSamples - 1]) * 0.5f
            + VeffectRandom(-noiseAmplitude, noiseAmplitude);
    *destSamples = *sourceSamples + VeffectRandom(-noiseAmplitude, noiseAmplitude);

    if (nIterations == 1) {
        return nSourceSamples * 2;
    } else {
        return MidPointFractalize(destSamples, destSamples, nSourceSamples * 2, fractalFactor * noiseAmplitude,
                fractalFactor, nIterations - 1);
    }
}

/*
================
VeffectTypeLaserBeam
================
*/
void VeffectTypeLaserBeam(sVeffect *pVeffect, sMat43 *pViewMat)
{
    int ct;
    sVec3 vCameraPos;
    sVec3 vSightLine;
    sVec3 vBeamDirection;
    sVec3 vBeamRadius;
    f32 frameDisplacement;
    f32 t[4];
    f32 minT;
    u8 r[4];
    u8 g[4];
    u8 b[4];
    sVeffectLaserBeam *pLB;

    pLB = pVeffect->pMiscInfo;

    Vec3_Copy(&vCameraPos, CameraGetPos(0));

    frameDisplacement = Vec3_Distance(&pVeffect->pos, &pVeffect->posOld);

    Vec3_Sub(&vBeamDirection, &pVeffect->pos, &pVeffect->posOld);
    Vec3_Normalise(&vBeamDirection);

    Vec3_Sub(&vSightLine, &vCameraPos, &pVeffect->pos);

    CheatCylinderRadius(&vCameraPos, &pVeffect->pos, &vBeamDirection, pLB->beamRadius, &vBeamRadius);

    t[0] = -frameDisplacement - pLB->beamLength;
    t[3] = 0.0f;

    if (pLB->beamLength > frameDisplacement) {
        t[1] = -pLB->beamLength;
        t[2] = -frameDisplacement;

        r[0] = 0;
        r[1] = r[2] = pLB->r;
        r[3] = 0;

        g[0] = 0;
        g[1] = g[2] = pLB->g;
        g[3] = 0;

        b[0] = 0;
        b[1] = b[2] = pLB->b;
        b[3] = 0;
    } else {
        f32 blurAttenuation = pLB->beamLength / frameDisplacement;

        t[1] = -frameDisplacement;
        t[2] = -pLB->beamLength;

        r[0] = 0;
        r[1] = r[2] = pLB->r * blurAttenuation;
        r[3] = 0;

        g[0] = 0;
        g[1] = g[2] = pLB->g * blurAttenuation;
        g[3] = 0;

        b[0] = 0;
        b[1] = b[2] = pLB->b * blurAttenuation;
        b[3] = 0;
    }

    if (pVeffect->pParent && pVeffect->parentType == 2 && *(int *) pVeffect->pParent) {
        minT = Vec3_Dot((sVec3 *) (*(int *) pVeffect->pParent + 116), &vBeamDirection)
                - Vec3_Dot(&pVeffect->pos, &vBeamDirection);
    } else {
        minT = *(f32 *) "\377\377\177\377";
    }

    t[0] = t[0] > minT ? t[0] : minT;
    t[1] = minT + 1.0f < t[1] ? t[1] : minT + 1.0f;
    t[2] = minT + 2.0f < t[2] ? t[2] : minT + 2.0f;
    t[3] = minT + 3.0f < t[3] ? t[3] : minT + 3.0f;

    XDepthMask(0);
    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);
    XSetTexture(0, pVeffect->pXTX[0]);

    XBegin(X_TRIANGLE_STRIP);

    for (ct = 0; ct < 4; ct++) {
        XColor(r[ct], g[ct], b[ct], 255);
        XTexCoord(0, t[ct], 0.0f);
        XVertex(pVeffect->pos.x + t[ct] * vBeamDirection.x - vBeamRadius.x,
                pVeffect->pos.y + t[ct] * vBeamDirection.y - vBeamRadius.y,
                pVeffect->pos.z + t[ct] * vBeamDirection.z - vBeamRadius.z);

        XTexCoord(0, t[ct], 1.0f);

        XVertex(pVeffect->pos.x + t[ct] * vBeamDirection.x + vBeamRadius.x,
                pVeffect->pos.y + t[ct] * vBeamDirection.y + vBeamRadius.y,
                pVeffect->pos.z + t[ct] * vBeamDirection.z + vBeamRadius.z);
    }

    XEnd();
    return;
}

/*
================
VeffectType3DGlow
================
*/
void VeffectType3DGlow(sVeffect *pVeffect, sMat43 *pViewMat)
{
    int passCt = 0;
    f32 distanceCam2Pos;
    f32 passDistance;
    f32 passScale;
    sVec3 cameraPos;
    sVec3 pos2CameraDirection;
    sVec3 tXv;
    sVec3 tYv;
    sVec3 tXvS;
    sVec3 tYvS;
    sVec3 dS;
    sVeffect3DGlow *p3DG;

    distanceCam2Pos = 0.0f;
    passDistance = 0.0f;
    passScale = 0.0f;

    p3DG = pVeffect->pMiscInfo;

    Vec3_Copy(&cameraPos, CameraGetPos(0));

    Vec3_Sub(&pos2CameraDirection, &cameraPos, &pVeffect->pos);

    distanceCam2Pos = Vec3_LenAcc(&pos2CameraDirection);

    Vec3_Scale(&pos2CameraDirection, 1.0f / distanceCam2Pos);

    Vec3_Copy(&tYv, &pVeffect->norm);
    Vec3_ScaleAdd(&tYv, &pos2CameraDirection, -Vec3_Dot(&pVeffect->norm, &pos2CameraDirection));

    if (Vec3_Dot(&tYv, &tYv) > 0.0f) {
        Vec3_NormaliseAcc(&tYv);
    } else {
        if (pos2CameraDirection.y < 1.0f) {
            tYv.x = 0.0f;
            tYv.y = pos2CameraDirection.z;
            tYv.z = -pos2CameraDirection.y;
            Vec3_NormaliseAcc(&tYv);
        } else {
            tYv.x = -pos2CameraDirection.z;
            tYv.y = 0.0f;
            tYv.z = pos2CameraDirection.x;
            Vec3_NormaliseAcc(&tYv);
        }
    }
    Vec3_Cross(&tXv, &tYv, &pos2CameraDirection);
    Vec3_NormaliseAcc(&tXv);

    Vec3_Scale(&tXv, p3DG->sizeX);
    Vec3_Scale(&tYv, p3DG->sizeY);

    passDistance = p3DG->sizeX * -2.5f * 0.2f;

    for (passCt = 0; passCt < 5; passCt++) {
        passDistance += p3DG->sizeX * 0.2f;

        XSetTexture(0, pVeffect->pXTX[passCt]);
        XDepthMask(0);
        XBlendFunc(0, X_BLEND_ADDITIVE);
        XEnable(X_BLEND);

        XDisable(X_CULL_FACE);

        XBegin(X_TRIANGLE_STRIP);

        XColor(p3DG->r, p3DG->g, p3DG->b, p3DG->a);

        passScale = 1.0f - passDistance / distanceCam2Pos;
        Vec3_ScaleCopy(&tXvS, &tXv, passScale);
        Vec3_ScaleCopy(&tYvS, &tYv, passScale);
        Vec3_ScaleCopy(&dS, &pos2CameraDirection, -passDistance);

        XTexCoord(0, 0.0f, 0.0f);
        XVertex(pVeffect->pos.x - tXvS.x - tYvS.x + dS.x, pVeffect->pos.y - tXvS.y - tYvS.y + dS.y,
                pVeffect->pos.z - tXvS.z - tYvS.z + dS.z);

        XTexCoord(0, 1.0f, 0.0f);
        XVertex(pVeffect->pos.x + tXvS.x - tYvS.x + dS.x, pVeffect->pos.y + tXvS.y - tYvS.y + dS.y,
                pVeffect->pos.z + tXvS.z - tYvS.z + dS.z);

        XTexCoord(0, 0.0f, 1.0f);
        XVertex(pVeffect->pos.x - tXvS.x + tYvS.x + dS.x, pVeffect->pos.y - tXvS.y + tYvS.y + dS.y,
                pVeffect->pos.z - tXvS.z + tYvS.z + dS.z);

        XTexCoord(0, 1.0f, 1.0f);
        XVertex(pVeffect->pos.x + tXvS.x + tYvS.x + dS.x, pVeffect->pos.y + tXvS.y + tYvS.y + dS.y,
                pVeffect->pos.z + tXvS.z + tYvS.z + dS.z);

        XEdgeFlag(1);

        XEnd();
    }

    return;
}

/*
================
DrawWhiteFade
================
*/
void DrawWhiteFade(f32 intensity)
{
    int I = (int) (intensity * 255.0f);

    XMatrixMode(X_VIEW);

    XPushMatrix();
    XLoadIdentity();

    XSetTexture(0, NULL);
    XDepthMask(0);
    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);
    XDisable(X_DEPTH_TEST);

    XDisable(X_CULL_FACE);
    XBegin(X_TRIANGLE_STRIP);

    XColor((unsigned char) I, (unsigned char) I, (unsigned char) I, 255);
    XVertex(-1.0f, -1.0f, 1.0f);

    XVertex(1.0f, -1.0f, 1.0f);

    XVertex(-1.0f, 1.0f, 1.0f);

    XVertex(1.0f, 1.0f, 1.0f);

    XEnd();

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
DrawStripFlare2D
================
*/
void DrawStripFlare2D(sVec2 *nodes, f32 *Is, int nNodes, f32 radius, f32 intensity)
{
    int ct = 0;
    int I = (int) (intensity * 255.0f);
    f32 tmp = 0.0f;
    sVec2 lastRadius;
    sVec2 *pLastNode;
    sVec2 segment;
    sVec2 radiusDif;
    sVec2 radiusVec;
    sVec2 currentNormal;

    pLastNode = NULL;

    XMatrixMode(X_VIEW);

    XPushMatrix();
    XLoadIdentity();

    XDepthMask(0);
    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);
    XDisable(X_DEPTH_TEST);

    XDisable(X_CULL_FACE);
    XBegin(X_TRIANGLE_STRIP);

    XColor((unsigned char) I, (unsigned char) I, (unsigned char) I, 255);

    Vec2_Sub(&currentNormal, &nodes[1], nodes);
    tmp = currentNormal.x;
    currentNormal.x = currentNormal.y;
    currentNormal.y = -tmp;
    Vec2_Normalise(&currentNormal);

    Vec2_Copy(&radiusVec, &currentNormal);
    Vec2_Scale(&radiusVec, radius);

    XColor((*Is * 255.0f), (*Is * 255.0f), (*Is * 255.0f), 255);
    XTexCoord(0, 0.0f, 0.0f);

    XVertex(nodes->x - radiusVec.x + radiusVec.y, nodes->y - radiusVec.y - radiusVec.x, 1.0f);

    XTexCoord(0, 0.0f, 1.0f);

    XVertex(nodes->x + radiusVec.x + radiusVec.y, nodes->y + radiusVec.y - radiusVec.x, 1.0f);

    pLastNode = nodes;
    Vec2_Copy(&lastRadius, &radiusVec);

    for (ct = 0; ct < nNodes - 1; ct++) {
        Vec2_Sub(&segment, &nodes[ct + 1], pLastNode);

        Vec2_Copy(&radiusVec, &currentNormal);
        Vec2_Sub(&currentNormal, &nodes[ct + 1], pLastNode);

        currentNormal.x = segment.y;
        currentNormal.y = -segment.x;

        Vec2_Normalise(&currentNormal);

        Vec2_AddEq(&radiusVec, &currentNormal);
        Vec2_Scale(&radiusVec, radius / Vec2_Dot(&radiusVec, &currentNormal));

        Vec2_Sub(&radiusDif, &lastRadius, &radiusVec);

        if (fabsf(Vec2_Dot(&radiusDif, &segment)) * 2.0f <= Vec2_LenSquared(&segment)) {
            XColor((Is[ct] * 255.0f), (Is[ct] * 255.0f), (Is[ct] * 255.0f), 255);

            XTexCoord(0, 0.5f, 0.0f);

            XVertex(nodes[ct].x - radiusVec.x, nodes[ct].y - radiusVec.y, 1.0f);

            XTexCoord(0, 0.5f, 1.0f);

            XVertex(nodes[ct].x + radiusVec.x, nodes[ct].y + radiusVec.y, 1.0f);

            pLastNode = &nodes[ct + 1];
            Vec2_Copy(&lastRadius, &radiusVec);
        }
    }

    Vec2_Copy(&radiusVec, &currentNormal);
    Vec2_Scale(&radiusVec, radius);

    XColor((Is[ct] * 255.0f), (Is[ct] * 255.0f), (Is[ct] * 255.0f), 255);

    Vec2_Sub(&radiusDif, &lastRadius, &radiusVec);

    if (fabsf(Vec2_Dot(&radiusDif, &segment)) * 2.0f <= Vec2_LenSquared(&segment)) {
        XTexCoord(0, 0.5f, 0.0f);
        XVertex(nodes[ct].x - radiusVec.x, nodes[ct].y - radiusVec.y, 1.0f);

        XTexCoord(0, 0.5f, 1.0f);
        XVertex(nodes[ct].x + radiusVec.x, nodes[ct].y + radiusVec.y, 1.0f);
    } else {
        Vec2_Copy(&radiusVec, &lastRadius);
    }

    XTexCoord(0, 1.0f, 0.0f);

    XVertex(nodes[ct].x - radiusVec.x - radiusVec.y, nodes[ct].y - radiusVec.y + radiusVec.x, 1.0f);

    XTexCoord(0, 1.0f, 1.0f);

    XVertex(nodes[ct].x + radiusVec.x - radiusVec.y, nodes[ct].y + radiusVec.y + radiusVec.x, 1.0f);

    XEnd();

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
DrawStripFlare3D
================
*/
void DrawStripFlare3D(sVec3 *nodes, int nNodes, f32 radius, f32 intensity)
{
    int ct = 0;
    int node2DCount = 0;
    f32 invZ = 1.0f;
    sVec2 nodes2D[512];
    f32 Is[512];
    sMat43 viewMat;
    sVec3 nodeVw;

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);

    for (ct = 0; ct < nNodes; ct++) {
        Vec3_MulMat43(&nodeVw, &nodes[ct], &viewMat);

        if (nodeVw.z > 0.1f) {
            invZ = 1.0f / nodeVw.z;
            nodes2D[node2DCount].x = nodeVw.x * invZ;
            nodes2D[node2DCount].y = nodeVw.y * invZ;
            Is[node2DCount] = invZ * 4.0f > 1.0f ? intensity : intensity * (invZ * 4.0f);
            node2DCount++;
        } else {
            if (node2DCount >= 2) {
                DrawStripFlare2D(nodes2D, Is, node2DCount, radius, intensity);
            }

            node2DCount = 0;
        }
    }

    if (node2DCount >= 2) {
        DrawStripFlare2D(nodes2D, Is, node2DCount, radius, intensity);
    }
}

/*
================
DrawGlow
================
*/
void DrawGlow(sVec3 *pos, f32 intensity, eZFadeMode intensityFade, f32 size, eZFadeMode sizeFade, sXTexture *texture)
{
    u8 I = 0;
    sMat43 viewMat;
    sVec3 center;

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);
    XPushMatrix();
    XLoadIdentity();

    Vec3_MulMat43(&center, pos, &viewMat);

    if (center.z > 0.0f) {
        switch (intensityFade) {
        case NONE:
            I = intensity * 255.0f > 255.0f ? 255 : (int) (intensity * 255.0f);
            break;
        case INV_Z:
            I = intensity * 255.0f / center.z > 255.0f ? 255 : (int) (intensity * 255.0f / center.z);
            break;
        case INV_SQRT_Z:
            I = intensity * 255.0f / sqrtf(center.z) > 255.0f ? 255 : (int) (intensity * 255.0f / sqrtf(center.z));
            break;
        }

        switch (sizeFade) {
        case NONE:
            break;
        case INV_Z:
            size /= center.z;
            break;
        case INV_SQRT_Z:
            size /= sqrtf(center.z);
            break;
        }

        Vec3_Scale(&center, 1.0f / center.z);

        XSetTexture(0, texture);
        XDepthMask(0);
        XBlendFunc(0, X_BLEND_ADDITIVE);
        XEnable(X_BLEND);
        XDisable(X_DEPTH_TEST);

        XDisable(X_CULL_FACE);
        XBegin(X_TRIANGLE_STRIP);

        XColor(I, I, I, 255);
        XTexCoord(0, 0.0f, 0.0f);
        XVertex(center.x - size, center.y - size, 1.0f);

        XTexCoord(0, 1.0f, 0.0f);
        XVertex(center.x + size, center.y - size, 1.0f);

        XTexCoord(0, 0.0f, 1.0f);
        XVertex(center.x - size, center.y + size, 1.0f);

        XTexCoord(0, 1.0f, 1.0f);
        XVertex(center.x + size, center.y + size, 1.0f);

        XEnd();
    }

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
DrawElectricBolt
================
*/
void DrawElectricBolt(sElectricBoltParameters *pEBP, f32 *displacements, f32 flareIntensity)
{
    int ct = 0;
    int nSegments;
    sVec3 boltDirection;
    sVec3 cameraPos;
    sVec3 pos2Camera;
    sVec3 boltUnitRadius;
    sVec3 boltRadius;
    sVec3 boltStep;
    sVec3 boltRndS;
    int nSprouts;
    sVec3 sproutSource[32];
    sVec3 nodes[512];
    f32 distanceToTarget;
    f32 nodeDisplacement;
    u8 nodeI;
    sVec3 nodePos;
    f32 displacementCorrection;
    f32 intensityCorrection;
    sElectricBoltParameters sproutEBP;

    nSprouts = 0;

    distanceToTarget = 0.0f;

    nodeDisplacement = 0.0f;
    nodeI = 0;

    displacementCorrection = 0.0f;
    intensityCorrection = 0.0f;

    Vec3_Copy(&cameraPos, CameraGetPos(0));

    Vec3_Sub(&boltDirection, &pEBP->target, (sVec3 *) pEBP);
    distanceToTarget = Vec3_Len(&boltDirection);
    Vec3_NormaliseAcc(&boltDirection);

    nSegments = MIN(511, (int) (distanceToTarget / pEBP->segmentLength) + 1);

    if (nSegments <= 0) {
        return;
    }

    Vec3_Sub(&pos2Camera, &cameraPos, (sVec3 *) pEBP);

    CheatCylinderRadius(&cameraPos, (sVec3 *) pEBP, &boltDirection, pEBP->radius, &boltRadius);

    Vec3_Copy(&boltUnitRadius, &boltRadius);
    Vec3_Normalise(&boltUnitRadius);

    Vec3_ScaleCopy(&boltStep, &boltDirection, distanceToTarget / nSegments);

    displacementCorrection = (*displacements - displacements[nSegments]) / nSegments;
    intensityCorrection = (pEBP->endIntensity - pEBP->startIntensity) / nSegments;

    XDepthMask(0);
    XEnable(X_DEPTH_TEST);
    XDisable(X_CULL_FACE);
    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);
    XSetTexture(0, pEBP->pBoltTexture);
    XBegin(X_TRIANGLE_STRIP);

    for (ct = 0; ct < nSegments + 1; ct++) {
        nodeDisplacement = displacements[ct] + ct * displacementCorrection - *displacements;
        nodeI = (int) ((pEBP->startIntensity + ct * intensityCorrection) * 255.0f);

        Vec3_ScaleCopy(&boltRndS, &boltUnitRadius, nodeDisplacement);

        XColor(nodeI, nodeI, nodeI, 255);

        Vec3_Add(&nodePos, (sVec3 *) pEBP, &boltRndS);
        Vec3_ScaleAdd(&nodePos, &boltStep, ct);

        XTexCoord(0, 0.0f, 0.0f);
        XVertex(nodePos.x - boltRadius.x, nodePos.y - boltRadius.y, nodePos.z - boltRadius.z);

        XTexCoord(0, 0.0f, 1.0f);

        XVertex(nodePos.x + boltRadius.x, nodePos.y + boltRadius.y, nodePos.z + boltRadius.z);

        if (nSprouts < pEBP->maxSprouts && VeffectRandom(0.0f, nSegments) < pEBP->maxSprouts) {
            Vec3_Copy(&sproutSource[nSprouts], &nodePos);
            nSprouts++;
        }

        Vec3_Copy(&nodes[ct], &nodePos);
    }

    XEnd();

    if (flareIntensity > 0.01f) {
        XSetTexture(0, pEBP->pGlowTexture);
        DrawStripFlare3D(nodes, nSegments + 1, 0.5f, flareIntensity);
    }

    sproutEBP.radius = pEBP->radius * pEBP->sproutRadiusFactor;
    sproutEBP.segmentLength = pEBP->segmentLength * pEBP->sproutSegmentLengthFactor;
    sproutEBP.startIntensity = pEBP->startIntensity * pEBP->sproutIntensityFactor;
    sproutEBP.endIntensity = pEBP->endIntensity * pEBP->sproutIntensityFactor;

    sproutEBP.maxSprouts = (int) (pEBP->maxSprouts * pEBP->sproutFertilityFactor);
    sproutEBP.sproutsLength = pEBP->sproutsLength * pEBP->sproutLengthFactor;
    sproutEBP.sproutFertilityFactor = pEBP->sproutFertilityFactor;
    sproutEBP.sproutRadiusFactor = pEBP->sproutRadiusFactor;
    sproutEBP.sproutSegmentLengthFactor = pEBP->sproutSegmentLengthFactor;
    sproutEBP.sproutLengthFactor = pEBP->sproutLengthFactor;
    sproutEBP.sproutIntensityFactor = pEBP->sproutIntensityFactor;

    sproutEBP.pBoltTexture = pEBP->pBoltTexture;
    sproutEBP.pGlowTexture = pEBP->pGlowTexture;

    for (ct = 0; ct < nSprouts - 1; ct++) {
        Vec3_Copy(&sproutEBP.source, &sproutSource[ct]);
        Vec3_Copy(&sproutEBP.target, &pEBP->target);

        sproutEBP.target.x += VeffectRandom(-0.5f, 0.5f);
        sproutEBP.target.y += VeffectRandom(-0.5f, 0.5f);
        sproutEBP.target.z += VeffectRandom(-0.5f, 0.5f);

        DrawElectricBolt(&sproutEBP, displacements, 0.0f);
    }
}

/*
================
VeffectTypeElectricArc
================
*/
void VeffectTypeElectricArc(sVeffect *pVeffect, sMat43 *pViewMat)
{
    int i = 0;
    f32 arcRadius = 0.15f;
    f32 I = 1.0f - pVeffect->currentTime < 0.0f ? 0.0f : 1.0f - pVeffect->currentTime;
    sVec3 arcDirection;
    f32 ttg;
    sVec3 ttgVec;
    static f32 brws0[256];
    static f32 brws[512];
    f32 distanceToTarget;
    sElectricBoltParameters eBP;

    ttg = pVeffect->currentTime + pVeffect->currentTime > 1.0f ? 1.0f : pVeffect->currentTime + pVeffect->currentTime;

    distanceToTarget = 0.0f;

    Vec3_Sub(&ttgVec, &pVeffect->posTarget, &pVeffect->pos);

    Vec3_AddEq(&ttgVec, &pVeffect->pos);

    Vec3_Sub(&arcDirection, &ttgVec, &pVeffect->pos);
    distanceToTarget = Vec3_Len(&arcDirection);
    Vec3_NormaliseAcc(&arcDirection);

    Vec3_Copy(&eBP.source, &pVeffect->pos);
    Vec3_Copy(&eBP.target, &ttgVec);

    eBP.target.y -= 0.5f;
    eBP.radius = 0.2f;
    eBP.segmentLength = 0.0625f;
    eBP.startIntensity = 0.65f;
    eBP.endIntensity = 0.45f;

    eBP.maxSprouts = 5;
    eBP.sproutsLength = 4.0f;
    eBP.sproutFertilityFactor = 0.0f;
    eBP.sproutRadiusFactor = 0.95f;
    eBP.sproutSegmentLengthFactor = 0.75f;
    eBP.sproutLengthFactor = 0.45f;
    eBP.sproutIntensityFactor = 0.5f;
    eBP.pBoltTexture = pVeffect->pXTX[0];
    eBP.pGlowTexture = pVeffect->pXTX[2];

    brws0[0] = brws0[1] = 0.0f;
    MidPointFractalize(brws0, brws0, 2, 0.0f, 0.5f, 3);

    for (i = 0; i < 16; i++) {
        brws0[i] = sinf(i * 0.25f + pVeffect->currentTime * 6.0f + brws0[i]) * 0.75f + brws0[i];
    }

    MidPointFractalize(brws, brws0, 16, 0.03125f, 0.5f, 5);
    DrawElectricBolt(&eBP, brws, 0.65f);

    if (pVeffect->numTextures >= 5) {
        brws0[0] = brws0[1] = 0.0f;
        MidPointFractalize(brws0, brws0, 2, 0.0f, 0.5f, 3);

        for (i = 0; i < 16; i++) {
            brws0[i] = sinf(i * 0.25f + 1.6f + pVeffect->currentTime * 6.0f + brws0[i]) * 0.75f + brws0[i];
        }

        MidPointFractalize(brws, brws0, 16, 0.03125f, 0.5f, 5);

        eBP.segmentLength = 0.0625f;
        eBP.startIntensity = 0.65f;
        eBP.endIntensity = 0.45f;

        eBP.maxSprouts = 0;
        eBP.sproutsLength = 0.0f;
        eBP.sproutFertilityFactor = 0.0f;
        eBP.sproutRadiusFactor = 0.0f;
        eBP.sproutSegmentLengthFactor = 0.0f;
        eBP.sproutLengthFactor = 0.0f;
        eBP.sproutIntensityFactor = 0.0f;
        eBP.pBoltTexture = pVeffect->pXTX[0];
        eBP.pGlowTexture = pVeffect->pXTX[2];
        DrawElectricBolt(&eBP, brws, 0.0f);
    }

    if (pVeffect->misc2 == 0.0f) {
        DrawGlow(&pVeffect->pos, 4.0f, NONE, 0.4f, INV_Z, pVeffect->pXTX[1]);
    }

    DrawGlow(&eBP.target, 0.1f, NONE, 4.0f, INV_Z, pVeffect->pXTX[1]);

    if (ttg < 1.0f) {
        DrawWhiteFade(0.95f - sqrtf(sqrtf(ttg)) * 0.95f);
    }

    return;
}

/*
================
VeffectTypeSpecialRocketTrail
================
*/
void VeffectTypeSpecialRocketTrail(sVeffect *pVeffect, sMat43 *pViewMat)
{
    unsigned int ct = 0;
    sVec3 cameraPos;
    sVec3 radiusVec;
    f32 nodeAge;
    f32 sizeFade;
    f32 alphaFade;
    f32 engineLightI;
    sVeffectRocketTrail *pRTRes;
    sRocketTrailRT *rocketTrailRT;
    f32 invNodeLifeTime;
    sVec3 *pNodePos;

    nodeAge = 0.0f;

    pRTRes = pVeffect->pMiscInfo;

    rocketTrailRT = pVeffect->pRunTime;

    invNodeLifeTime = 1.0f / pRTRes->nodeLifeTime;

    pNodePos = NULL;

    if (rocketTrailRT->nodeCount < 2) {
        return;
    }

    Vec3_Copy(&cameraPos, CameraGetPos(0));

    XDepthMask(0);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);
    XSetTexture(0, pVeffect->pXTX[0]);
    XTexClamp(X_CLAMP_REPEAT);
    XBegin(X_TRIANGLE_STRIP);

    for (ct = 0; ct < rocketTrailRT->nodeCount; ct++) {
        pNodePos = &rocketTrailRT->nodes[ct].pos;

        nodeAge = pVeffect->currentTime - rocketTrailRT->nodes[ct].spawnTime;

        if (nodeAge < pRTRes->nodeLifeTime) {
            sizeFade = nodeAge * invNodeLifeTime;
        } else {
            sizeFade = 1.0f;
        }

        if (pRTRes->type == CYLINDER) {
            CheatCylinderRadius(&cameraPos, pNodePos, &rocketTrailRT->nodes[ct].direction,
                    (pRTRes->endWidth - pRTRes->startWidth) * sizeFade + pRTRes->startWidth, &radiusVec);
        } else {
            HzRotatedRadius(&rocketTrailRT->nodes[ct].direction, rocketTrailRT->nodes[ct].spawnTime * 32.0f,
                    &radiusVec);
            Vec3_Scale(&radiusVec, (pRTRes->endWidth - pRTRes->startWidth) * sizeFade + pRTRes->startWidth);
        }

        alphaFade = 1.125f - sizeFade * 0.125f - sqrtf(sizeFade) > 1.0f ? 1.0f
                : 1.125f - sizeFade * 0.125f - sqrtf(sizeFade);

        engineLightI = pRTRes->engineLight / (nodeAge * nodeAge) > 0.6f ? 0.6f
                : pRTRes->engineLight / (nodeAge * nodeAge);

        XColor((u8) (pRTRes->r * engineLightI) + 100, (u8) (pRTRes->g * engineLightI) + 100,
                (u8) (pRTRes->b * engineLightI) + 100, alphaFade * 255.0f);

        XTexCoord(0, 0.0f, rocketTrailRT->nodes[ct].spawnTime * 4.0f);

        XVertex(pNodePos->x - radiusVec.x, pNodePos->y - radiusVec.y, pNodePos->z - radiusVec.z);

        XTexCoord(0, 1.0f, rocketTrailRT->nodes[ct].spawnTime * 4.0f);

        XVertex(pNodePos->x + radiusVec.x, pNodePos->y + radiusVec.y, pNodePos->z + radiusVec.z);
    }

    XEnd();
    return;
}

/*
================
RocketTrailPurgeOldNodes
================
*/
void RocketTrailPurgeOldNodes(sVeffect *pVeffect)
{
    sVeffectRocketTrail *pRTRes = pVeffect->pMiscInfo;
    sRocketTrailRT *rocketTrailRT = pVeffect->pRunTime;

    while (rocketTrailRT->nodeCount
            && rocketTrailRT->nodes[rocketTrailRT->nodeCount - 1].spawnTime < pVeffect->currentTime - pRTRes->nodeLifeTime) {
        rocketTrailRT->nodeCount--;
    }
}

/*
================
RocketTrailRTAddNode
================
*/
void RocketTrailRTAddNode(sVec3 *pPos, sVec3 *pDirection, f32 spawnTime, sRocketTrailRT *rocketTrailRT,
        u32 maxNodeCount)
{
    int ct = 0;

    if (maxNodeCount <= rocketTrailRT->nodeCount) {
        rocketTrailRT->nodeCount--;
    }

    rocketTrailRT->nodeCount++;
    for (ct = rocketTrailRT->nodeCount - 1; ct > 0; ct--) {
        Vec3_Copy(&rocketTrailRT->nodes[ct].pos, &rocketTrailRT->nodes[ct - 1].pos);
        Vec3_Copy(&rocketTrailRT->nodes[ct].direction, &rocketTrailRT->nodes[ct - 1].direction);
        rocketTrailRT->nodes[ct].spawnTime = rocketTrailRT->nodes[ct - 1].spawnTime;
    }

    Vec3_Copy((sVec3 *) rocketTrailRT->nodes, pPos);
    Vec3_Copy(&rocketTrailRT->nodes->direction, pDirection);
    rocketTrailRT->nodes->spawnTime = spawnTime;
}

/*
================
DirectionCmp
================
*/
int DirectionCmp(sVec3 *pD0, sVec3 *pD1, f32 threshold)
{
    f32 dot = Vec3_Dot(pD0, pD1);
    f32 d02 = Vec3_Dot(pD0, pD0);
    f32 d12 = Vec3_Dot(pD1, pD1);

    return dot * dot >= threshold * threshold * d02 * d12;
}

/*
================
RocketTrailCubicIntrp
================
*/
void RocketTrailCubicIntrp(sVec3 *pPos0, sVec3 *pD0, f32 spawnTime0, sVec3 *pPos1, sVec3 *pD1, f32 spawnTime1,
        sRocketTrailRT *rocketTrailRT, u32 maxNodeCount)
{
    sVec3 mPos;
    sVec3 mD;
    f32 mSpawnTime;

    mPos.x = (pPos0->x + pPos1->x) * 0.5f + (pD0->x - pD1->x) * 0.125f;

    mPos.y = (pPos0->y + pPos1->y) * 0.5f + (pD0->y - pD1->y) * 0.125f;

    mPos.z = (pPos0->z + pPos1->z) * 0.5f + (pD0->z - pD1->z) * 0.125f;

    mD.x = (pPos1->x - pPos0->x) * 1.5f - (pD0->x + pD1->x) * 0.25f;

    mD.y = (pPos1->y - pPos0->y) * 1.5f - (pD0->y + pD1->y) * 0.25f;

    mD.z = (pPos1->z - pPos0->z) * 1.5f - (pD0->z + pD1->z) * 0.25f;

    mSpawnTime = (spawnTime0 + spawnTime1) * 0.5f;

    if (DirectionCmp(pD0, &mD, 0.99f)) {
        sVec3 mDN;

        Vec3_Copy(&mDN, &mD);
        Vec3_Normalise(&mDN);

        RocketTrailRTAddNode(&mPos, &mDN, mSpawnTime, rocketTrailRT, maxNodeCount);
    } else {
        sVec3 D0h;
        sVec3 mDh;

        Vec3_ScaleCopy(&D0h, pD0, 0.5f);
        Vec3_ScaleCopy(&mDh, &mD, 0.5f);

        RocketTrailCubicIntrp(pPos0, &D0h, spawnTime0, &mPos, &mDh, mSpawnTime, rocketTrailRT, maxNodeCount);
    }

    if (DirectionCmp(&mD, pD1, 0.99f)) {
        sVec3 D1N;

        Vec3_Copy(&D1N, pD1);
        Vec3_Normalise(&D1N);

        RocketTrailRTAddNode(pPos1, &D1N, spawnTime1, rocketTrailRT, maxNodeCount);
    } else {
        sVec3 D1h;
        sVec3 mDh;

        Vec3_ScaleCopy(&D1h, pD1, 0.5f);
        Vec3_ScaleCopy(&mDh, &mD, 0.5f);

        RocketTrailCubicIntrp(&mPos, &mDh, mSpawnTime, pPos1, &D1h, spawnTime1, rocketTrailRT, maxNodeCount);
    }
}

/*
================
RocketTrailProcessPosition
================
*/
void RocketTrailProcessPosition(sVec3 *pPos, sVec3 *pDirection, f32 spawnTime, sRocketTrailRT *rocketTrailRT,
        f32 nodeTime, u32 maxNodeCount)
{
    if (rocketTrailRT->nodeCount < 2) {
        RocketTrailRTAddNode(pPos, pDirection, spawnTime, rocketTrailRT, maxNodeCount);
    } else {
        if (DirectionCmp(&rocketTrailRT->nodes->direction, pDirection, 0.99f)) {
            if (spawnTime - rocketTrailRT->nodes->spawnTime < nodeTime) {
                Vec3_Copy((sVec3 *) rocketTrailRT->nodes, pPos);
                Vec3_Copy(&rocketTrailRT->nodes->direction, pDirection);
            } else {
                RocketTrailRTAddNode(pPos, pDirection, spawnTime, rocketTrailRT, maxNodeCount);
            }
            return;
        }

        RocketTrailRTAddNode(pPos, pDirection, spawnTime, rocketTrailRT, maxNodeCount);
    }
}

/*
================
VeffectTypeSpecialRocketTrailUpdate
================
*/
void VeffectTypeSpecialRocketTrailUpdate(sVeffect *pVeffect, f32 timeDelta)
{
    sVeffectRocketTrail *pRTRes = pVeffect->pMiscInfo;
    sRocketTrailRT *rocketTrailRT = pVeffect->pRunTime;

    RocketTrailPurgeOldNodes(pVeffect);

    if (pVeffect->stopMode != 2) {
        if (pRTRes->type == CYLINDER) {
            RocketTrailProcessPosition(&pVeffect->pos, &pVeffect->norm, pVeffect->currentTime, rocketTrailRT, 0.025f,
                    pRTRes->maxNodeCount);
        } else {
            RocketTrailProcessPosition(&pVeffect->pos, &pVeffect->norm, pVeffect->currentTime, rocketTrailRT, 0.01f,
                    pRTRes->maxNodeCount);
        }
    } else {
        if (rocketTrailRT->nodeCount == 0) {
            pVeffect->stopMode = 0;
            VeffectRemove(pVeffect);
        }
    }
    return;
}

sVeffectClass gVeffectVar;

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;
