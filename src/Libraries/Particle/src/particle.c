// particle.c -- particle systems: emits, moves, collides, colours and draws the particles of every kind of system

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"

static f32 ParticleSystemGetRampValue(f32 time, sParticleSystemRamp *pRamp, s32 type);
static void ParticleSystemInitGeneric(sParticleSystem *pSystem, u32 number);
static void ParticleSystemUpdateGeneric(sParticleSystem *pSystem, f32 timeDelta);
static void ParticleSystemRenderGeneric(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderStrips(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderBanners(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderShock(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderPoint(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderLine(sParticleSystem *pSystem, sMat43 *pViewMat);
static void ParticleSystemRenderXMD(sParticleSystem *pSystem, sMat43 *pViewMat);
static inline f32 ParticleSystemRandom(f32 min, f32 max);

f32 gBBf = 0.1f;

s32 gRot = 0;

f32 gz = 0.0f;

f32 gz2 = 0.0f;

f32 gAll = 0.0f;

f32 gwidthMod = 1.0f;

f32 gheightMod = 1.0f;

f32 gKill = 1.0f;

s32 gfn = 0;

f32 gPos = 1.0f;

s32 gAngg = 0;

/*
================
PSDConstructDaemon
================
*/
void *PSDConstructDaemon(void *pResource)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;

    UASSERT(162, pPSysClass->PSD.numSystems < PSYS_PSD_MAX);

    pPSysClass->PSD.pSystemDescs[pPSysClass->PSD.numSystems] = pResource;

    pPSysClass->PSD.numSystems++;

    return pResource;
}

/*
================
ParticleSystemInit
================
*/
void ParticleSystemInit(void)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    s32 angle;

    pPSysClass->pFirst = NULL;
    pPSysClass->nextUniqueId = 0;
    pPSysClass->numActiveSystems = 0;
    pPSysClass->numActiveSystemsReal = 0;

    pPSysClass->numSystemsRendered = 0;
    pPSysClass->numSystemsRejected = 0;

    for (angle = 0; angle < 1024; angle++) {
        pPSysClass->rotateTable[angle].x = sinf(angle * 0.00613592f);
        pPSysClass->rotateTable[angle].y = cosf(angle * 0.00613592f);
    }

    Vec3_Set(&pPSysClass->extents, 1.8f, 1.0f, 500.0f);
}

/*
================
ParticleSystemLevelInit
================
*/
void ParticleSystemLevelInit(sParticleSystemInstanceHeader *pInstances, sMat33 *pCameraMat, sVec3 *pCameraPos)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;

    pPSysClass->pInstances = pInstances;

    pPSysClass->pCameraMat = pCameraMat;
    pPSysClass->pCameraPos = pCameraPos;

    ParticleSystemInstanceInit(pInstances);
}

/*
================
ParticleSystemLevelTerm
================
*/
void ParticleSystemLevelTerm(sParticleSystemInstanceHeader *pInstances)
{
    ParticleSystemInstanceTerm(pInstances);

    ParticleSystemTerm();
}

/*
================
ParticleSystemTerm
================
*/
void ParticleSystemTerm(void)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem;
    sParticleSystem *pNext;

    pSystem = pPSysClass->pFirst;

    while (pSystem) {
        pNext = pSystem->pNext;

        if (!pSystem->pParentParticle) {
            pPSysClass->numActiveSystemsReal--;
        }

        MemDEBUGBlockFree((memHandle *) &pSystem, __FILE__, 267);

        pPSysClass->numActiveSystems--;

        pSystem = pNext;
    }

    UASSERT(275, !pPSysClass->numActiveSystems);
    UASSERT(276, !pPSysClass->numActiveSystemsReal);

    pPSysClass->pFirst = NULL;
}

#define PARTICLE_TYPE_XMD 7    // the name is in an assert's text

/*
================
ParticleSystemAdd
================
*/
sParticleSystem *ParticleSystemAdd(sParticleSystemDesc *pDesc, sVec3 *pPos, s32 maxParticles, sVec3 *pNormal,
        f32 energy, sParticleSystemEmitter *pEmitter, void *pOriginator, s32 flags)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem = NULL;
    u32 particlesOffset;
    u32 xyzOffset;
    u32 uvOffset;
    u32 RGBOffset;
    u32 edgeListOffset;
    u32 dataSize;
    s8 *pEdges;
    sVec2 *pUVs;
    s32 i;
    sVec3 basis;
    s32 widthTex;
    s32 heightTex;

    UASSERT(325, pDesc);

    if (maxParticles == 0) {
        maxParticles = pDesc->maxParticles;
    }

    maxParticles = maxParticles < 0 ? -maxParticles : maxParticles;

    particlesOffset = 560;

    if (pDesc->pTexture || pDesc->genericType == 4 || pDesc->genericType == 5) {
        UASSERT(341, !pDesc->pXMD);
        xyzOffset = (maxParticles * 304 + particlesOffset + 15) & 0xFFFFFFF0;

        if (pDesc->animFlags & 1) {
            uvOffset = (maxParticles * 96 + xyzOffset + 15) & 0xFFFFFFF0;
        } else {
            uvOffset = (maxParticles * 48 + xyzOffset + 15) & 0xFFFFFFF0;
        }

        RGBOffset = (maxParticles * 32 + uvOffset + 15) & 0xFFFFFFF0;
        edgeListOffset = (maxParticles * 16 + RGBOffset + 15) & 0xFFFFFFF0;
        dataSize = (maxParticles * 4 + edgeListOffset + 15) & 0xFFFFFFF0;

        if (!MemDEBUGBlockAllocLo((memHandle *) &pSystem, dataSize, "X:/Dev/Libraries/Particle/src/particle.c", 359)) {
            UASSERT(362, 0);
        }

        pSystem->pParticles = (sParticle *) ((int) pSystem + particlesOffset);
        pSystem->pXYZs = (sVec3 *) ((int) pSystem + xyzOffset);
        pSystem->pUVs = (sVec2 *) ((int) pSystem + uvOffset);
        pSystem->pRGBAs = (u32 *) ((int) pSystem + RGBOffset);
        pSystem->pEdges = (s8 *) ((int) pSystem + edgeListOffset);
    }
    if (pDesc->pXMD) {
        UASSERT(374, pDesc->genericType == PARTICLE_TYPE_XMD);
        UASSERT(375, !pDesc->pTexture);

        xyzOffset = (maxParticles * 304 + particlesOffset + 15) & 0xFFFFFFF0;

        if (!MemDEBUGBlockAllocLo((memHandle *) &pSystem, xyzOffset, "X:/Dev/Libraries/Particle/src/particle.c", 379)) {
            UASSERT(382, 0);
        }
        pSystem->pParticles = (sParticle *) ((int) pSystem + particlesOffset);
    }

    pSystem->numberAlive = 0;
    pSystem->maxParticles = maxParticles;
    pSystem->pDesc = pDesc;
    pSystem->uniqueId = pPSysClass->nextUniqueId++;
    pSystem->timeSinceStart = 0.0f;
    pSystem->particlesSinceStart = 0;
    pSystem->alive = 1;
    pSystem->speedScale = Vec3_Len(pNormal);
    pSystem->moveWithEmitter = pDesc->moveWithEmitter;
    pSystem->hasChild = 0;
    pSystem->decayedChild = 0;
    pSystem->stripParticle = 0;
    pSystem->stripControl = 0;
    pSystem->bannerControl = 0;
    pSystem->energyScale = 1.0f;
    pSystem->optimiseStep = 1.0f;
    pSystem->timeLastEmitted = 0.0f;
    pSystem->render = 1;
    pSystem->distanceReject = 0.0f;
    pSystem->flags = flags;
    pSystem->velocityRampScale = 1.0f;
    pSystem->lifePointRender = 2.0f;
    pSystem->suspendLifepoint = 0.0f;
    pSystem->suspendVelocity = 0.0f;
    pSystem->suspendFlags = 0;
    pSystem->sizeScale = 1.0f;

    pSystem->renderElsewhere = 0;
    pSystem->renderBias = 0;
    pSystem->renderWorld = 0;

    if (energy != 0.0f) {
        pSystem->maxRampVel = ParticleGetMaxRampVal(pSystem->pDesc->pInitialSpeedRamp, 1);
        pSystem->parentEnergy = energy;
        pSystem->emitTime = ABS(pDesc->emitTime);
        pSystem->decayedChild = 1;
    } else {
        pSystem->maxRampVel = 0.0f;
        pSystem->parentEnergy = 0.0f;
        pSystem->emitTime = pDesc->emitTime;
        pSystem->decayedChild = 0;
    }

    pSystem->pOriginator = pOriginator;

    pSystem->emitterRate = pSystem->pDesc->emitterRate;
    pSystem->lastEmitted = 0.0f;
    pSystem->pEmitterData = NULL;

    pSystem->pParentParticle = NULL;

    if (pEmitter) {
        pSystem->emitterData.pPos = pEmitter->pPos;
        pSystem->emitterData.pNormal = pEmitter->pNormal;
        pSystem->emitterData.pMat = pEmitter->pMat;
        pSystem->emitterData.pOldPos = pEmitter->pOldPos;

        if (pDesc->moveWithEmitter) {
            Vec3_MulMat(&pSystem->posOffset, pPos, pEmitter->pMat);
            Vec3_Add(&pSystem->emitterPos, &pSystem->posOffset, pEmitter->pPos);
        } else {
            Vec3_Copy(&pSystem->emitterPos, pPos);
        }
        Vec3_Copy(&pSystem->oldEmitPosSpawn, pEmitter->pPos);
    } else {
        Vec3_Copy(&pSystem->emitterPos, pPos);
        Vec3_Copy(&pSystem->oldEmitPosSpawn, pPos);
    }

    Vec3_Copy(&pSystem->normal, pNormal);
    Vec3_Copy(&pSystem->normalOld, pNormal);
    ParticleSystemBuildMat(&pSystem->mat, &pSystem->normal);

    Vec3_Copy(&pSystem->force, &pDesc->force);
    Vec3_Copy(&pSystem->force2, &pDesc->force2);

    Vec3_Set(&pSystem->emitterDiff, 0.0f, 0.0f, 0.0f);

    pSystem->zClip = (int) pPSysClass->extents.z;

    if (pDesc->forceWiggleRate != 0.0f) {
        ParticleSystemWiggleInit(&pSystem->forceWiggle, &pSystem->force, pDesc->forceWiggleSize, 0);
    }
    if (pDesc->emitterWiggleRate != 0.0f) {
        ParticleSystemWiggleInit(&pSystem->emitterWiggle, &pSystem->normal, pDesc->emitterWiggleSize, 1);
    }

    if (pDesc->velocityShape == PARTICLE_SYSTEM_VELOCITY_CONE) {
        pSystem->radius = tanf(pDesc->velocityShapeData1 * DEG2RAD(1.0f));
    } else {
        pSystem->radius = 0.0f;
    }

    Vec3_Normalise(&pSystem->normal);
    Vec3_Set(&basis, 1.0f, 0.0f, 0.0f);
    if (fabsf(Vec3_Dot(&basis, &pSystem->normal)) > 0.999f) {
        Vec3_Set(&basis, 0.0f, 1.0f, 0.0f);
    }
    Vec3_Cross(&pSystem->v2, &pSystem->normal, &basis);
    Vec3_Cross(&pSystem->v1, &pSystem->normal, &pSystem->v2);
    {
        sVec3 delta;

        Vec3_Sub(&delta, &pSystem->emitterPos, gPSysClass.pCameraPos);
        pSystem->camDist = Vec3_Len(&delta);

        if (!pPSysClass->pFirst) {
            pSystem->pNext = NULL;
            pSystem->pPrev = NULL;
            pPSysClass->pFirst = pSystem;
        } else {
            sParticleSystem *pTest = pPSysClass->pFirst;
            sParticleSystem *pTest2;
            s32 inserted;

            inserted = 0;

            while (pTest && inserted == 0) {
                if (pSystem->camDist > pTest->camDist) {
                    inserted = 1;
                    pTest2 = pTest->pPrev;

                    if (!pTest2) {
                        pPSysClass->pFirst = pSystem;
                        pSystem->pPrev = NULL;
                        pTest->pPrev = pSystem;
                        pSystem->pNext = pTest;
                    } else {
                        pSystem->pPrev = pTest2;
                        pSystem->pNext = pTest;
                        pTest2->pNext = pSystem;
                        pTest->pPrev = pSystem;
                    }
                }
                pTest2 = pTest;
                pTest = pTest->pNext;
            }

            if (inserted == 0) {
                pTest2->pNext = pSystem;
                pSystem->pNext = NULL;
                pSystem->pPrev = pTest2;
            }
        }
    }

    if (pDesc->genericType == 6) {
        f32 sdiv = sqrt(pDesc->animFrames);
        s32 ssdiv = (int) sdiv;

        if (ssdiv < sdiv) {
            pSystem->animSubDiv = ssdiv + 1;
        } else {
            pSystem->animSubDiv = ssdiv;
        }
        pSystem->animSubStep = 1.0f / pSystem->animSubDiv;
        pSystem->animFrameRate = pDesc->animRate;
    }

    if (pDesc->pTexture) {
        widthTex = XTextureGetWidth(pDesc->pTexture);
        heightTex = XTextureGetHeight(pDesc->pTexture);
        if (widthTex != heightTex) {
            pSystem->widthTexMod = widthTex / heightTex;
            pSystem->heightTexMod = heightTex / widthTex;
            if (pSystem->widthTexMod == 0) {
                pSystem->widthTexMod = 1;
            }
            if (pSystem->heightTexMod == 0) {
                pSystem->heightTexMod = 1;
            }
        } else {
            if (pDesc->pScaleWidthRamp || pDesc->pScaleHeightRamp) {
                pSystem->widthTexMod = 1;
                pSystem->heightTexMod = 1;
            } else {
                pSystem->widthTexMod = 0;
                pSystem->heightTexMod = 0;
            }
        }

        pEdges = pSystem->pEdges;
        pUVs = pSystem->pUVs;
        for (i = 0; i < maxParticles; i++) {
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
        }
    }

    for (i = 0; i < maxParticles; i++) {
        pSystem->pParticles[i].alive = 0;

        pSystem->pParticles[i].lifePoint = 0.0f;

        pSystem->pParticles[i].scaleWidth = 1.0f;
        pSystem->pParticles[i].scaleHeight = 1.0f;
    }

    if (pSystem->emitTime == 0.0f) {
        ParticleSystemInitGeneric(pSystem,
                pSystem->emitterRate > 0.0f ? (unsigned int) pSystem->emitterRate
                : (unsigned int) -pSystem->emitterRate);
    }

    if (pDesc->miscFlags & 4 & 0xFFFF) {
        ParticleSystemSetParticlePos(pSystem, 1.0f, 0);
    }

    pPSysClass->numActiveSystems++;
    pPSysClass->numActiveSystemsReal++;

    return pSystem;
}

/*
================
ParticleSystemRemove
================
*/
void ParticleSystemRemove(u32 id, s32 inform)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem;

    pSystem = pPSysClass->pFirst;
    while (pSystem && pSystem->uniqueId != id) {
        pSystem = pSystem->pNext;
    }

    if (!pSystem) {
        return;
    }

    if (pPSysClass->pFirst == pSystem) {
        pPSysClass->pFirst = pSystem->pNext;
    }

    if (pSystem->pPrev) {
        pSystem->pPrev->pNext = pSystem->pNext;
    }
    if (pSystem->pNext) {
        pSystem->pNext->pPrev = pSystem->pPrev;
    }

    pPSysClass->numActiveSystems--;
    UASSERT(744, pPSysClass->numActiveSystems >= 0);

    if (!pSystem->pParentParticle) {
        pPSysClass->numActiveSystemsReal--;
        UASSERT(749, pPSysClass->numActiveSystemsReal >= 0);
    }

    if (inform) {
        if (pSystem->pOriginator && !(pSystem->flags & 4)) {
            s32 addr = (s32) pSystem->pOriginator;
            s32 **pAddr = (s32 **) addr;

            *pAddr = NULL;
        }
    }

    if (pSystem->hasChild) {
        s32 ct;
        s32 ct2;

        for (ct = 0; ct < pSystem->maxParticles; ct++) {
            for (ct2 = 0; ct2 < pSystem->pDesc->pChildList->numChildren; ct2++) {
                if (pSystem->pParticles[ct].alive && pSystem->pParticles[ct].pChild[ct2]) {
                    if (pSystem->pParticles[ct].pChildDesc[ct2]->diesWithParent == 0.0f) {
                        ParticleSystemRemove(pSystem->pParticles[ct].pChild[ct2]->uniqueId, 0);
                    } else {
                        pSystem->pParticles[ct].pChild[ct2]->emitTime =
                                pSystem->pParticles[ct].pChild[ct2]->timeSinceStart
                                + pSystem->pParticles[ct].pChildDesc[ct2]->diesWithParent;

                        pSystem->pParticles[ct].pChild[ct2]->moveWithEmitter = 0;
                    }
                    pSystem->pParticles[ct].pChild[ct2] = NULL;
                }
            }
        }
    }

    MemDEBUGBlockFree((memHandle *) &pSystem, "X:/Dev/Libraries/Particle/src/particle.c", 814);
}

/*
================
ParticleSystemStop
================
*/
void ParticleSystemStop(sParticleSystem *pSystem, s32 type, s32 cancelMove)
{
    UASSERT(825, pSystem);

    if (type) {
        pSystem->alive = 2;

        if (cancelMove) {
            pSystem->moveWithEmitter = 0;
            pSystem->flags |= 4;
        }

        return;
    }

    ParticleSystemRemove(pSystem->uniqueId, 1);
}

/*
================
ParticleSystemUpdate
================
*/
void ParticleSystemUpdate(f32 timeDelta)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem;
    sParticleSystem *pNext;

    pPSysClass->timeDelta = timeDelta;

    pSystem = pPSysClass->pFirst;
    while (pSystem) {
        if (!(pSystem->flags & 2)) {
            ParticleSystemUpdateGeneric(pSystem, timeDelta * pSystem->optimiseStep);
        }

        pNext = pSystem->pNext;

        if (pSystem->alive == 0) {
            if (pSystem->pParentParticle) {
                ParticleSystemRemove(pSystem->uniqueId, 0);
            } else {
                ParticleSystemRemove(pSystem->uniqueId, 1);
            }
        }

        pSystem = pNext;
    }
}

/*
================
ParticleSystemUpdateUser
================
*/
void ParticleSystemUpdateUser(sParticleSystem *pSystem, f32 timeDelta)
{
    UASSERT(915, pSystem);

    ParticleSystemUpdateGeneric(pSystem, timeDelta * pSystem->optimiseStep);

    if (pSystem->alive == 0) {
        if (pSystem->pParentParticle) {
            ParticleSystemRemove(pSystem->uniqueId, 0);
        } else {
            ParticleSystemRemove(pSystem->uniqueId, 1);
        }
    }
}

/*
================
ParticleSystemRender
================
*/
void ParticleSystemRender(void)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    sParticleSystem *pSystem;
    sMat43 viewMat;

    pPSysClass->numSystemsRejected = 0;
    pPSysClass->numSystemsRendered = 0;

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);
    XPushMatrix();
    XLoadIdentity();

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    XAlphaFunc(X_COMP_ALWAYS, 2);

    pSystem = pPSysClass->pFirst;
    while (pSystem) {
        pDesc = pSystem->pDesc;

        if (pSystem->renderElsewhere) {
            pSystem = pSystem->pNext;
            continue;
        }

        switch (pDesc->genericType) {
        case 0:
        case 6:
            ParticleSystemRenderGeneric(pSystem, &viewMat);
            break;
        case 1:
            ParticleSystemRenderStrips(pSystem, &viewMat);
            break;
        case 2:
            ParticleSystemRenderShock(pSystem, &viewMat);
            break;
        case 3:
            ParticleSystemRenderBanners(pSystem, &viewMat);
            break;
        case 4:
            ParticleSystemRenderPoint(pSystem, &viewMat);
            break;
        case 5:
            ParticleSystemRenderLine(pSystem, &viewMat);
            break;
        case 7:
            break;
        default:
            UASSERT(1022, 0);
        }
        pSystem = pSystem->pNext;
    }
    XMatrixMode(X_VIEW);
    XPopMatrix();
    XMatrixMode(X_MODEL);
    XPopMatrix();

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);
    XPushMatrix();

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pSystem = pPSysClass->pFirst;
    while (pSystem) {
        pDesc = pSystem->pDesc;

        switch (pDesc->genericType) {
        case 7:
            ParticleSystemRenderXMD(pSystem, &viewMat);
            break;
        default:
            break;
        }

        pSystem->emitterDiff.x = 0.0f;
        pSystem->emitterDiff.y = 0.0f;
        pSystem->emitterDiff.z = 0.0f;

        pSystem = pSystem->pNext;
    }

    XMatrixMode(X_VIEW);
    XPopMatrix();
    XMatrixMode(X_MODEL);
    XPopMatrix();
}

/*
================
ParticleSystemRenderIndividual
================
*/
void ParticleSystemRenderIndividual(sParticleSystem *pSystem)
{
    sMat43 viewMat;

    UASSERT(1100, pSystem->renderElsewhere);

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);

    XAlphaFunc(X_COMP_ALWAYS, 2);

    if (pSystem->pDesc->genericType == 7) {
        XPushMatrix();

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XLoadIdentity();

        ParticleSystemRenderXMD(pSystem, &viewMat);
    } else {
        XPushMatrix();
        XLoadIdentity();

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XLoadIdentity();

        switch (pSystem->pDesc->genericType) {
        case 0:
        case 6:
            ParticleSystemRenderGeneric(pSystem, &viewMat);
            break;
        case 1:
            ParticleSystemRenderStrips(pSystem, &viewMat);
            break;
        case 2:
            ParticleSystemRenderShock(pSystem, &viewMat);
            break;
        case 3:
            ParticleSystemRenderBanners(pSystem, &viewMat);
            break;
        case 4:
            ParticleSystemRenderPoint(pSystem, &viewMat);
            break;
        case 5:
            ParticleSystemRenderLine(pSystem, &viewMat);
            break;
        case 7:
            UASSERT(1159, 0);
            break;
        default:
            UASSERT(1163, 0);
        }
    }
    XMatrixMode(X_VIEW);
    XPopMatrix();
    XMatrixMode(X_MODEL);
    XPopMatrix();
}

/*
================
ParticleSystemUpdateEmitter
================
*/
void ParticleSystemUpdateEmitter(sParticleSystem *pSystem, sParticleSystemEmitter *pEmit)
{
    pSystem->pEmitterData = pEmit;
    UASSERT(1181, pEmit);
}

/*
================
ParticleSystemUpdateEmitterRate
================
*/
void ParticleSystemUpdateEmitterRate(sParticleSystem *pSystem, f32 rateScale)
{
    f32 newRate = pSystem->pDesc->emitterRate * rateScale;

    if (newRate != pSystem->emitterRate) {
        pSystem->emitterRate = newRate;
    }
}

/*
================
ParticleSystemUpdateForce
================
*/
void ParticleSystemUpdateForce(sParticleSystem *pSystem, sVec3 *pForce, s32 whichforce)
{
    if (whichforce == 0) {
        Vec3_Copy(&pSystem->force, pForce);
    } else {
        Vec3_Copy(&pSystem->force2, pForce);
    }
}

/*
================
ParticleSystemUpdateEmitterLifetime
================
*/
void ParticleSystemUpdateEmitterLifetime(sParticleSystem *pSystem, f32 lifetimeScale)
{
    pSystem->energyScale = lifetimeScale;
}

/*
================
ParticleSystemUpdateVelocityScale
================
*/
void ParticleSystemUpdateVelocityScale(sParticleSystem *pSystem, f32 scale)
{
    pSystem->velocityRampScale = scale;
}

/*
================
ParticleSystemUpdateSizeScale
================
*/
void ParticleSystemUpdateSizeScale(sParticleSystem *pSystem, f32 scale, f32 mode)
{
    if (mode == 2.0f) {
        sParticle *pParticle;
        s32 ct;

        pSystem->sizeScale = scale;

        for (ct = 0; ct < pSystem->maxParticles; ct++) {
            pParticle = &pSystem->pParticles[ct];

            UASSERT(1261, pParticle);
            if (pParticle->alive) {
                pParticle->sizeScale = scale;
            }
        }
    }

    if (mode == 1.0f) {
        pSystem->sizeScale = scale;
    }
}

/*
================
ParticleSystemUpdateEmitterPosition
================
*/
void ParticleSystemUpdateEmitterPosition(sParticleSystem *pSystem, sVec3 *pPosition)
{
    Vec3_Copy(&pSystem->emitterPos, pPosition);

    if (pSystem->pDesc->moveWithEmitter) {
        sVec3 offset;

        Vec3_MulMat(&offset, &pSystem->posOffset, pSystem->emitterData.pMat);
        Vec3_Add(&pSystem->emitterPos, &pSystem->emitterPos, &offset);
    }
}

/*
================
ParticleSystemUpdateEmitterNormal
================
*/
void ParticleSystemUpdateEmitterNormal(sParticleSystem *pSystem, sVec3 *pNormal)
{
    sVec3 basis;

    Vec3_Copy(&pSystem->normalOld, &pSystem->normal);

    Vec3_Copy(&pSystem->normal, pNormal);

    Vec3_Normalise(&pSystem->normal);
    Vec3_Set(&basis, 1.0f, 0.0f, 0.0f);
    if (fabsf(Vec3_Dot(&basis, &pSystem->normal)) > 0.999f) {
        Vec3_Set(&basis, 0.0f, 1.0f, 0.0f);
    }
    Vec3_Cross(&pSystem->v2, &pSystem->normal, &basis);
    Vec3_Cross(&pSystem->v1, &pSystem->normal, &pSystem->v2);

    ParticleSystemBuildMat(&pSystem->mat, &pSystem->normal);
}

/*
================
ParticleSystemParticleAlloc
================
*/
static sParticle *ParticleSystemParticleAlloc(sParticleSystem *pSystem)
{
    sParticleSystemDesc *pDesc;
    sParticle *pParticle;
    s32 i;

    pDesc = pSystem->pDesc;

    if (pSystem->flags & 1) {
        sVec3 diff;
        f32 len;

        Vec3_Sub(&diff, &pSystem->emitterPos, gPSysClass.pCameraPos);
        len = Vec3_Len(&diff);
        if (len > 50.0f) {
            pSystem->distanceReject += 1.0f - 50.0f / len;

            if (pSystem->distanceReject >= 1.0f) {
                pSystem->distanceReject -= 1.0f;
                return NULL;
            }
        }
    }

    if (pDesc->genericType != 1 && pDesc->genericType != 3) {
        for (i = 0; i < pSystem->maxParticles; i++) {
            if (pSystem->pParticles[i].alive == 0) {
                pParticle = &pSystem->pParticles[i];
                pParticle->alive = 1;
                pParticle->misc = -1;

                pParticle->pChild[0] = NULL;
                pParticle->pChild[1] = NULL;
                pParticle->pChild[2] = NULL;
                pParticle->pChild[3] = NULL;

                pSystem->numberAlive++;

                if (pDesc->localColours > 0.0f) {
                    pParticle->localColour.x = ParticleSystemRandom(fabsf(pDesc->localColours), 255.0f);
                    pParticle->localColour.y = ParticleSystemRandom(fabsf(pDesc->localColours), 255.0f);
                    pParticle->localColour.z = ParticleSystemRandom(fabsf(pDesc->localColours), 255.0f);
                } else {
                    if (pDesc->localColours < 0.0f) {
                        pParticle->localColour.x = ParticleSystemRandom(fabsf(pDesc->localColours), 255.0f);
                    }
                }
                pSystem->stripParticle = i;
                pParticle->num = pSystem->stripParticle;

                pParticle->pEmitterData = pSystem->pEmitterData;

                ParticleColourIndex(pParticle, pDesc, pSystem);

                Vec3_Copy(&pParticle->worldPosition, &pSystem->emitterPos);

                return pParticle;
            }
        }
    } else {
        if (pDesc->genericType == 3 && pSystem->pParticles[pSystem->stripParticle].alive) {
            return NULL;
        }
        UASSERT(1436, !pSystem->pParticles[pSystem->stripParticle].alive);

        pParticle = &pSystem->pParticles[pSystem->stripParticle];
        pParticle->alive = 1;
        pParticle->misc = -1;

        pParticle->num = pSystem->stripParticle;

        pParticle->pChild[0] = NULL;
        pParticle->pChild[1] = NULL;
        pParticle->pChild[2] = NULL;
        pParticle->pChild[3] = NULL;

        Mat33_Copy(&pParticle->mat, pSystem->emitterData.pMat);

        pSystem->numberAlive++;

        pSystem->stripParticle++;
        if (pSystem->stripParticle == pSystem->maxParticles) {
            pSystem->stripParticle = 0;
        }

        pSystem->bannerControl++;
        if (pSystem->bannerControl >= pSystem->maxParticles) {
            pSystem->bannerControl = 0;
        }

        pParticle->pEmitterData = pSystem->pEmitterData;

        ParticleColourIndex(pParticle, pDesc, pSystem);

        return pParticle;
    }

    return NULL;
}

/*
================
ParticleColourIndex
================
*/
void ParticleColourIndex(sParticle *pParticle, sParticleSystemDesc *pDesc, sParticleSystem *pSystem)
{
    if (pDesc->pColourIndex) {
        u16 *pIndex;
        u16 index;
        s32 addr;
        u8 *pActualValue;

        pIndex = (u16 *) pDesc->pColourIndex;

        index = *pIndex;
        index = pSystem->particlesSinceStart % index;

        addr = (int) ((u8 *) pDesc->pColourIndex + (index + 2));
        pActualValue = (u8 *) addr;

        pParticle->colourIndexMod = *pActualValue / 255.0f;
    } else {
        pParticle->colourIndexMod = 1.0f;
    }
}

/*
================
ParticleSystemParticleFree
================
*/
static void ParticleSystemParticleFree(sParticleSystem *pSystem, sParticle *pParticle)
{
    if (pParticle->alive == 0) {
        return;
    }

    pParticle->alive = 0;

    if (pSystem->pDesc->genericType == 1 || pSystem->pDesc->genericType == 3) {
        if (pParticle->misc != -1) {
            sParticle *pNextMaster;

            pNextMaster = &pSystem->pParticles[pParticle->misc];

            pNextMaster->misc = pParticle->misc + 1;

            if (pNextMaster->misc == pSystem->maxParticles) {
                pNextMaster->misc = 0;
            }

            pSystem->stripControl = pParticle->misc;
        }
    }

    pSystem->numberAlive--;
}

/*
================
ParticleSystemRandomVelocity
================
*/
static void ParticleSystemRandomVelocity(sParticleSystemDesc *pDesc, sParticleSystem *pSystem,
        sParticle *pParticle)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    f32 theta;
    f32 r;
    f32 x;
    f32 y;
    f32 z;
    s32 angle;

    if (pSystem->moveWithEmitter == 4) {
        Vec3_Set(&pParticle->velocity, 0.0f, 0.0f, 0.0f);
    } else {
        switch (pDesc->velocityShape) {
        case PARTICLE_SYSTEM_VELOCITY_SPHERE:
        case PARTICLE_SYSTEM_VELOCITY_SPHERE_NR:
            if (pDesc->velocityShape == PARTICLE_SYSTEM_VELOCITY_SPHERE) {
                x = ParticleSystemRandom(-1.0f, 1.0f);
                y = ParticleSystemRandom(-1.0f, 1.0f);
                z = ParticleSystemRandom(-1.0f, 1.0f);
            } else {
                s32 step;
                f32 yVel;

                step = pParticle->num * 1024 / pSystem->pDesc->totalParticles;
                x = -gPSysClass.rotateTable[step].y;
                z = gPSysClass.rotateTable[step].x;

                step = (int) (pSystem->pDesc->velocityMisc - 1.0f) / 2;

                if (pSystem->pDesc->velocityMisc < 0.0f) {
                    y = ParticleSystemRandom(-1.0f, 1.0f);
                } else {
                    yVel = pParticle->num % (int) pSystem->pDesc->velocityMisc;

                    if (step > yVel) {
                        yVel = -(1.0f - yVel / step);
                    } else {
                        yVel = (yVel - step) / step;
                    }
                    y = yVel;
                }
            }

            Vec3_Set(&pParticle->velocity, x, y, z);
            Vec3_Normalise(&pParticle->velocity);
            Vec3_Scale(&pParticle->velocity,
                    ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pInitialSpeedRamp, 1));
            Vec3_Scale(&pParticle->velocity, pSystem->speedScale);
            break;
        case PARTICLE_SYSTEM_VELOCITY_HEMISPHERE:
        case PARTICLE_SYSTEM_VELOCITY_HEMISPHERE_NR:
            if (pDesc->velocityShape == PARTICLE_SYSTEM_VELOCITY_HEMISPHERE) {
                x = ParticleSystemRandom(-1.0f, 1.0f);
                y = ParticleSystemRandom(0.0f, 1.0f);
                z = ParticleSystemRandom(-1.0f, 1.0f);
            } else {
                s32 step;
                f32 yVel;
                f32 numInStep;

                step = pParticle->num * 1024 / pSystem->pDesc->totalParticles;
                x = -gPSysClass.rotateTable[step].y;
                z = gPSysClass.rotateTable[step].x;

                if (pSystem->pDesc->velocityMisc < 0.0f) {
                    y = ParticleSystemRandom(0.0f, 1.0f);
                } else {
                    yVel = pParticle->num % (int) pSystem->pDesc->velocityMisc;
                    yVel /= pSystem->pDesc->velocityMisc - 1.0f;
                    y = yVel;
                }
                numInStep = pSystem->pDesc->totalParticles / pSystem->pDesc->velocityMisc;
            }

            Vec3_Set(&pParticle->velocity, pSystem->normal.x * y + pSystem->v1.x * x + pSystem->v2.x * z,
                    pSystem->normal.y * y + pSystem->v1.y * x + pSystem->v2.y * z,
                    pSystem->normal.z * y + pSystem->v1.z * x + pSystem->v2.z * z);

            Vec3_Normalise(&pParticle->velocity);

            Vec3_Scale(&pParticle->velocity,
                    ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pInitialSpeedRamp, 1));
            Vec3_Scale(&pParticle->velocity, pSystem->speedScale);
            break;
        case PARTICLE_SYSTEM_VELOCITY_CONE:
        case PARTICLE_SYSTEM_VELOCITY_CONE_NR:
            theta = ParticleSystemRandom(0.0f, 1023.0f);
            angle = (int) theta;
            angle &= 0xFFFF;

            r = ParticleSystemRandom(0.0f, pSystem->radius);

            x = r * pPSysClass->rotateTable[angle].y;
            y = r * pPSysClass->rotateTable[angle].x;

            Vec3_Set(&pParticle->velocity, pSystem->normal.x + pSystem->v1.x * x + pSystem->v2.x * y,
                    pSystem->normal.y + pSystem->v1.y * x + pSystem->v2.y * y,
                    pSystem->normal.z + pSystem->v1.z * x + pSystem->v2.z * y);

            Vec3_Normalise(&pParticle->velocity);

            if (pSystem->decayedChild) {
                f32 rampScale =
                        ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pInitialSpeedRamp, 1);

                rampScale /= pSystem->maxRampVel;
                Vec3_Scale(&pParticle->velocity, rampScale * pSystem->speedScale);
            } else {
                Vec3_Scale(&pParticle->velocity,
                        ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pInitialSpeedRamp, 1));
                Vec3_Scale(&pParticle->velocity, pSystem->speedScale);
            }
            break;
        default:
            UASSERT(1724, 0);
        }
    }
}

/*
================
ParticleSystemRandomPosition
================
*/
static void ParticleSystemRandomPosition(sParticleSystemDesc *pDesc, sParticleSystem *pSystem, sParticle *pParticle)
{
    sVec3 random;

    if (pSystem->moveWithEmitter == 2) {
        ParticleSystemUpdateEmitterPosition(pSystem, pSystem->emitterData.pPos);
    }

    if (pSystem->moveWithEmitter == 4) {
        UASSERT(1742, pParticle->pEmitterData);
        Vec3_Copy(&pParticle->position, pParticle->pEmitterData->pPos);
        Vec3_Copy(&pParticle->basePos, &pParticle->position);
        Vec3_Copy(&pParticle->oldPosition, &pParticle->position);
    } else {
        switch (pDesc->emitterType) {
        case PARTICLE_SYSTEM_EMITTER_POINT:
            if (pSystem->moveWithEmitter != 1 && pSystem->moveWithEmitter != 3) {
                Vec3_Copy(&pParticle->position, &pSystem->emitterPos);
            } else {
                Vec3_Set(&pParticle->position, 0.0f, 0.0f, 0.0f);
            }

            Vec3_Copy(&pParticle->basePos, &pSystem->emitterPos);
            break;
        case PARTICLE_SYSTEM_EMITTER_BOX:
            Vec3_Set(&random, ParticleSystemRandom(-pDesc->emitterShapeVector.x, pDesc->emitterShapeVector.x),
                    ParticleSystemRandom(-pDesc->emitterShapeVector.y, pDesc->emitterShapeVector.y),
                    ParticleSystemRandom(-pDesc->emitterShapeVector.z, pDesc->emitterShapeVector.z));

            if (pSystem->moveWithEmitter != 1 && pSystem->moveWithEmitter != 3) {
                Vec3_Add(&pParticle->position, &random, &pSystem->emitterPos);
            } else {
                Vec3_Copy(&pParticle->position, &random);
            }

            Vec3_Copy(&pParticle->basePos, &pSystem->emitterPos);
            break;
        case PARTICLE_SYSTEM_EMITTER_SPHERE:
            Vec3_Set(&random, ParticleSystemRandom(-1.0f, 1.0f), ParticleSystemRandom(-1.0f, 1.0f),
                    ParticleSystemRandom(-1.0f, 1.0f));

            Vec3_Normalise(&random);
            if (pDesc->emitterShapeData1 == pDesc->emitterShapeData2) {
                Vec3_Scale(&random, pDesc->emitterShapeData1);
            } else {
                Vec3_Scale(&random, pDesc->emitterShapeData2 + ParticleSystemRandom(0.0f, 1.0f)
                        * (pDesc->emitterShapeData1 - pDesc->emitterShapeData2));
            }
            if (pSystem->moveWithEmitter != 1 && pSystem->moveWithEmitter != 3) {
                Vec3_Add(&pParticle->position, &random, &pSystem->emitterPos);
            } else {
                Vec3_Copy(&pParticle->position, &random);
            }
            Vec3_Copy(&pParticle->basePos, &pSystem->emitterPos);
            break;
        case PARTICLE_SYSTEM_EMITTER_CAMERA:
        case PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD:
            {
                f32 yPosBottom = pDesc->emitterShapeData2 - pDesc->emitterShapeVector.y;
                f32 yPosTop = pDesc->emitterShapeData2 + pDesc->emitterShapeVector.y;

                Vec3_Set(&pParticle->position,
                        ParticleSystemRandom(-pDesc->emitterShapeVector.x, pDesc->emitterShapeVector.x),
                        ParticleSystemRandom(yPosBottom, yPosTop),
                        ParticleSystemRandom(pDesc->emitterShapeData1, pDesc->emitterShapeVector.z));

                if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD) {
                    // nothing under this test in the release
                }
            }

            break;
        default:
            UASSERT(1840, 0);
            break;
        }

        if (pSystem->pDesc->genericType == 3) {
            sMat33 tempMat;
            sVec3 offset = (sVec3) { 0.0f, 0.0f, pParticle->num };

            ParticleSystemBuildMat(&tempMat, &pSystem->normal);

            Vec3_MulMat(&offset, &offset, &tempMat);
            Vec3_Add(&pParticle->position, &pParticle->position, &offset);
        }

        Vec3_Copy(&pParticle->oldPosition, &pParticle->position);
    }
}

/*
================
ParticleSystemGetRampValue
================
*/
static f32 ParticleSystemGetRampValue(f32 time, sParticleSystemRamp *pRamp, s32 type)
{
    s32 entry;
    f32 value;
    f32 delta;
    f32 offset;

    if (!pRamp) {
        switch (type) {
        case 1:
        case 2:
        case 4:
        case 7:
            value = 1.0f;
            break;
        case 3:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
            value = 0.0f;
            break;
        default:
            UASSERT(1894, 0);
        }
        return value;
    }

    UASSERT(1900, pRamp->entries >= 1);
    UASSERT(1901, pRamp->pEntries[0].time == 0.0f);

    if (pRamp->entries == 1) {
        return pRamp->pEntries[0].value;
    }

    UASSERT(1910, pRamp->pEntries[pRamp->entries -1].time == 1.0f);

    entry = 0;
    while (pRamp->entries - 1 > entry) {
        if (time <= pRamp->pEntries[entry + 1].time) {
            delta = pRamp->pEntries[entry + 1].time - pRamp->pEntries[entry].time;
            offset = time - pRamp->pEntries[entry].time;
            value = offset / delta;
            value = (pRamp->pEntries[entry + 1].value - pRamp->pEntries[entry].value) * value
                    + pRamp->pEntries[entry].value;
            return value;
        }

        entry++;
    }

    return pRamp->pEntries[pRamp->entries - 1].value;
}

/*
================
ParticleSystemGetRampColour
================
*/
static void ParticleSystemGetRampColour(f32 time, sParticleSystemColourRamp *pRamp, sVec4 *pResult)
{
    s32 entry;
    f32 value;
    f32 delta;
    f32 offset;

    UASSERT(1946, pRamp->entries >= 1);
    UASSERT(1947, pRamp->pEntries[0].time == 0.0f);

    if (pRamp->entries == 1) {
        pResult->x = pRamp->pEntries[0].colour.x;
        pResult->y = pRamp->pEntries[0].colour.y;
        pResult->z = pRamp->pEntries[0].colour.z;
        pResult->w = pRamp->pEntries[0].colour.w;
    } else {
        UASSERT(1962, pRamp->pEntries[pRamp->entries -1].time == 1.0f);
        entry = 0;
        while (pRamp->entries - 1 > entry) {
            if (time <= pRamp->pEntries[entry + 1].time) {
                delta = pRamp->pEntries[entry + 1].time - pRamp->pEntries[entry].time;
                offset = time - pRamp->pEntries[entry].time;
                value = offset / delta;
                pResult->x = (pRamp->pEntries[entry + 1].colour.x - pRamp->pEntries[entry].colour.x) * value
                        + pRamp->pEntries[entry].colour.x;
                pResult->y = (pRamp->pEntries[entry + 1].colour.y - pRamp->pEntries[entry].colour.y) * value
                        + pRamp->pEntries[entry].colour.y;
                pResult->z = (pRamp->pEntries[entry + 1].colour.z - pRamp->pEntries[entry].colour.z) * value
                        + pRamp->pEntries[entry].colour.z;
                pResult->w = (pRamp->pEntries[entry + 1].colour.w - pRamp->pEntries[entry].colour.w) * value
                        + pRamp->pEntries[entry].colour.w;
                return;
            }

            entry++;
        }

        pResult->x = pRamp->pEntries[pRamp->entries - 1].colour.x;
        pResult->y = pRamp->pEntries[pRamp->entries - 1].colour.y;
        pResult->z = pRamp->pEntries[pRamp->entries - 1].colour.z;
        pResult->w = pRamp->pEntries[pRamp->entries - 1].colour.w;
    }
}

/*
================
ParticleSystemSetParticlePos
================
*/
void ParticleSystemSetParticlePos(sParticleSystem *pSystem, f32 scale, s32 mode)
{
    s32 totalParticles;
    s32 ct = 0;
    f32 lifepointSc = 0.0f;
    s32 iterations = 0;
    s32 totalSteps;
    f32 timeDelta;

    if (gPSysClass.timeDelta == 0.0f) {
        timeDelta = 0.017f;
    } else {
        timeDelta = gPSysClass.timeDelta;
    }

    while (ct == 0) {
        lifepointSc += pSystem->emitterRate * timeDelta;
        ct = lifepointSc;
        iterations++;
    }

    totalSteps = (ParticleGetMaxRampVal(pSystem->pDesc->pInitialEnergyRamp, 4) / timeDelta);

    UASSERT(2027, iterations);

    if (mode == 0) {
        totalParticles = totalSteps / iterations;
        ParticleSystemInitGeneric(pSystem, totalParticles);
    } else {
        totalParticles = pSystem->numberAlive;
    }

    lifepointSc = scale / totalParticles;

    for (ct = 0; ct < totalParticles; ct++) {
        sParticle *pParticle = &pSystem->pParticles[ct];
        sVec3 totalOffset;

        if (mode == 1) {
            ParticleSystemRandomVelocity(pSystem->pDesc, pSystem, pParticle);
        }

        pParticle->lifePoint = scale - ct * lifepointSc;
        pParticle->energy *= scale - pParticle->lifePoint;

        Vec3_ScaleCopy(&totalOffset, &pParticle->velocity, totalSteps * timeDelta * pParticle->lifePoint);

        Vec3_Add(&pParticle->position, &pParticle->position, &totalOffset);
    }
}

/*
================
ParticleSystemInitGeneric
================
*/
static void ParticleSystemInitGeneric(sParticleSystem *pSystem, u32 number)
{
    sParticleSystemDesc *pDesc;
    sParticle *pParticle;
    u32 i;
    f32 forceStrength;
    s32 newParticles = 0;

    pDesc = pSystem->pDesc;

    if (pSystem->alive == 2) {
        return;
    }

    forceStrength = Vec3_Len(&pSystem->force) * ParticleSystemGetRampValue(0.0f, pDesc->pLocalForceRamp, 6);

    for (i = 0; i < number; i++) {
        pParticle = ParticleSystemParticleAlloc(pSystem);

        if (pParticle) {
            ParticleSystemRandomVelocity(pDesc, pSystem, pParticle);
            ParticleSystemRandomPosition(pDesc, pSystem, pParticle);

            pParticle->offsetPos.x = 0.0f;
            pParticle->offsetPos.y = 0.0f;
            pParticle->offsetPos.z = 0.0f;

            pParticle->size = ParticleSystemGetRampValue(0.0f, pDesc->pSizeRamp, 2);

            pParticle->initialSize = ParticleSystemRandom(1.0f, pDesc->initialSize);
            pParticle->size *= pParticle->initialSize;

            if (pDesc->genericType == 6) {
                pParticle->size /= pSystem->animSubDiv;
            }

            pParticle->sizeScale = pSystem->sizeScale;
            pParticle->size *= pSystem->sizeScale;

            pParticle->energy =
                    ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pInitialEnergyRamp, 4);

            pParticle->energy *= pSystem->energyScale;

            if (pSystem->parentEnergy != 0.0f) {
                pParticle->energy *= pSystem->parentEnergy;
            }
            pParticle->initialEnergy = pParticle->energy;

            if (pDesc->angle == PARTICLE_SYSTEM_ANGLE_RANDOM) {
                pParticle->angle = ParticleSystemRandom(0.0f, 1023.0f);
            } else if (pDesc->angle == PARTICLE_SYSTEM_ANGLE_FIXED) {
                pParticle->angle = pDesc->initialAngle;
            } else {
                pParticle->angle = 0.0f;
            }

            pParticle->rotationSpeed =
                    ParticleSystemGetRampValue(ParticleSystemRandom(0.0f, 1.0f), pDesc->pRotationSpeedRamp, 3);

            pParticle->childSystemId[0] = 0;
            pParticle->childSystemId[1] = 0;
            pParticle->childSystemId[2] = 0;
            pParticle->childSystemId[3] = 0;

            pParticle->pTexture = pDesc->pTexture;

            if (pDesc->pXMD) {
                u32 addr;

                addr = ParticleSystemRandom(0.0f, pDesc->pXMD->num);

                UASSERT(2161, addr < PARTICLE_XMD_MAX);
                pParticle->pXMD = pDesc->pXMD->pXMD[addr];
            }

            if (pDesc->genericType == 1 && pSystem->particlesSinceStart == 0) {
                pSystem->pParticles->misc = 1;
            }

            if (pDesc->genericType == 3 && pSystem->particlesSinceStart == 0) {
                pSystem->pParticles->misc = 1;
            }

            if (pDesc->animFlags & 2) {
                pParticle->animFrameNum = 0;
                pParticle->animFrameNumPrev = 0;
            }

            if (pDesc->animFlags & 4) {
                pParticle->animFrameNum = pDesc->animFrames - 1;
                pParticle->animFrameNumPrev = pDesc->animFrames - 1;
            }
            pParticle->animFrameTime = 0.0f;

            switch (pDesc->localForceType) {
            case 0:
                pParticle->localForceType = 0;
                break;
            case 1:
                if (ParticleSystemRandom(0.0f, 100.0f) <= pDesc->localForce) {
                    f32 maxVal = ParticleGetMaxRampVal(pDesc->pLocalForceRamp, 6);

                    pParticle->localForce.x = ParticleSystemRandom(-maxVal, maxVal);
                    pParticle->localForce.y = ParticleSystemRandom(-maxVal, maxVal);
                    pParticle->localForce.z = ParticleSystemRandom(-maxVal, maxVal);
                    pParticle->localForceType = 1;
                } else {
                    pParticle->localForceType = 0;
                }
                break;
            case 2:
            case 3:
                if (ParticleSystemRandom(0.0f, 100.0f) <= pDesc->localForce) {
                    pParticle->localForce.x = 0.0f;
                    pParticle->localForce.y = ParticleSystemGetRampValue(0.0f, pDesc->pLocalForceRamp, 6);
                    pParticle->localForce.z = pDesc->localForceMisc;
                    pParticle->localForceType = pDesc->localForceType;
                } else {
                    pParticle->localForceType = 0;
                }
                break;
            case 4:
                if (ParticleSystemRandom(0.0f, 100.0f) <= pDesc->localForce) {
                    f32 maxVal = ParticleGetMaxRampVal(pDesc->pLocalForceRamp, 6);

                    UASSERT(2232, pDesc->localForceMisc < 1023);
                    UASSERT(2233, pDesc->localForceMisc >= 0);

                    pParticle->localForce.x = -maxVal * gPSysClass.rotateTable[pDesc->localForceMisc].y;
                    pParticle->localForce.y = maxVal * gPSysClass.rotateTable[pDesc->localForceMisc].x;
                    pParticle->localForce.z = 0.0f;
                    pParticle->localForceType = 1;
                }
                break;
            }

            newParticles++;

            if (pDesc->genericType == 1 && pSystem->particlesSinceStart == 0) {
                pSystem->pParticles->misc = 1;
            }

            continue;
        }

        break;
    }

    pSystem->particlesSinceStart += newParticles;
    pSystem->timeLastEmitted = pSystem->timeSinceStart;
}

/*
================
ParticleChildSpawn
================
*/
void ParticleChildSpawn(sParticleSystem *pSystem, sParticle *pParticle)
{
    s32 ct2;
    sParticleChildDesc *pChildDesc;

    if (pSystem->pDesc->pChildList) {
        if (pParticle->pChild[0] || pParticle->pChild[1] || pParticle->pChild[2] || pParticle->pChild[3]) {
            Vec3_NormCopy(&pParticle->normal, &pParticle->velocity);
            ParticleSystemBuildMat(&pParticle->mat, &pParticle->normal);
        }

        for (ct2 = 0; ct2 < pSystem->pDesc->pChildList->numChildren; ct2++) {
            if (pSystem->pDesc->pChildList && !pParticle->pChild[ct2]) {
                pChildDesc = &pSystem->pDesc->pChildList->children[ct2];

                if (pChildDesc->timeWhenSpawns >= 0.0f) {
                    if (pParticle->lifePoint > pChildDesc->timeWhenSpawns) {
                        if (ParticleSystemRandom(0.0f, 100.0f) <= pChildDesc->percentage
                                && pParticle->childSystemId[ct2] != -1) {
                            if (pChildDesc->pDesc->moveWithEmitter) {
                                sParticleSystemEmitter emit;
                                sVec3 offset = { 0 };

                                Vec3_NormCopy(&pParticle->normal, &pParticle->velocity);
                                ParticleSystemBuildMat(&pParticle->mat, &pParticle->normal);

                                emit.pMat = &pParticle->mat;
                                emit.pNormal = &pParticle->normal;
                                emit.pPos = &pParticle->worldPosition;
                                emit.pOldPos = &pParticle->oldPosition;

                                pParticle->pChild[ct2] =
                                        ParticleSystemAdd(pChildDesc->pDesc, &offset, pChildDesc->maxParticles,
                                        &pSystem->normal, 1.0f, &emit, pParticle, pSystem->flags);
                                pParticle->pChild[ct2]->pParentParticle = pParticle;
                                pParticle->pChild[ct2]->zClip = pSystem->zClip;
                                pParticle->pChild[ct2]->renderWorld = pSystem->renderWorld;
                                pParticle->pChild[ct2]->renderElsewhere = pSystem->renderWorld;
                                gPSysClass.numActiveSystemsReal--;
                                pSystem->hasChild = 1;
                            } else {
                                pParticle->pChild[ct2] =
                                        ParticleSystemAdd(pChildDesc->pDesc, &pParticle->position,
                                        pChildDesc->maxParticles, &pSystem->normal, 1.0f, NULL, pParticle,
                                        pSystem->flags);
                                pParticle->pChild[ct2]->pParentParticle = pParticle;
                                pParticle->pChild[ct2]->renderWorld = pSystem->renderWorld;
                                pParticle->pChild[ct2]->renderElsewhere = pSystem->renderWorld;
                                gPSysClass.numActiveSystemsReal--;
                                pSystem->hasChild = 1;
                            }
                        } else {
                            pParticle->childSystemId[ct2] = -1;
                        }

                        pParticle->pChildDesc[ct2] = pChildDesc;
                    }
                }
                pChildDesc++;
            }
        }
    }
}

/*
================
ParticleChildRemove
================
*/
void ParticleChildRemove(sParticleSystem *pSystem, sParticle *pParticle)
{
    s32 ct2;

    if (pSystem->hasChild) {
        UASSERT(3098, pSystem->pDesc->pChildList);

        for (ct2 = 0; ct2 < pSystem->pDesc->pChildList->numChildren; ct2++) {
            if (pParticle->pChild[ct2]) {
                if (pParticle->pChildDesc[ct2]->diesWithParent == 0.0f) {
                    ParticleSystemRemove(pParticle->pChild[ct2]->uniqueId, 0);
                } else {
                    pParticle->pChild[ct2]->emitTime = pParticle->pChild[ct2]->timeSinceStart
                            + pParticle->pChildDesc[ct2]->diesWithParent;

                    pParticle->pChild[ct2]->moveWithEmitter = 0;
                }
            }

            pParticle->pChild[ct2] = NULL;
        }
    }
}

/*
================
ParticleSystemRenderStrips
================
*/
static void ParticleSystemRenderStrips(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    s32 toggle;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;
    toggle = 0;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    XDisable(X_LIGHTING);

    XDepthMask(0);
    XBlendFunc(0, pDesc->blendFunc);
    XEnable(X_BLEND);

    if (!(pDesc->miscFlags & 1)) {
        XDisable(X_CULL_FACE);
    }

    XSetTexture(0, pDesc->pTexture);
    XEnable(X_TEXTURE_PASS_0);

    XSetTexture(0, pDesc->pTexture);

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;

    ParticleSystemRenderStripLoop(pSystem, pSystem->stripControl, pSystem->maxParticles, pViewMat, 0);

    ParticleSystemRenderStripLoop(pSystem, 0, pSystem->stripControl, pViewMat, 1);

    pSystem->pXYZs = pXYZ;
    pSystem->pRGBAs = pRGBA;

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pSystem->render) {
            XDrawArrays(X_TRIANGLE_STRIP, 0, pSystem->numberAlive * 4);
        }
        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);

    if (!(pDesc->miscFlags & 1)) {
        XEnable(X_CULL_FACE);
    }

    XDisable(X_BLEND);
    XDisable(X_TEXTURE_PASS_0);
}

/*
================
ParticleSystemRenderStripLoop
================
*/
void ParticleSystemRenderStripLoop(sParticleSystem *pSystem, s32 start, s32 end, sMat43 *pViewMat, s32 which)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    s32 i;
    s32 done = 0;
    sVec3 vector[4];
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    sParticle *pParticle;
    s32 angle;
    f32 sd;
    f32 cd;
    sVec2 originOffset;
    sVec3 *pTempXYZ;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;

    for (i = start; i < end; i++) {
        pParticle = &pSystem->pParticles[i];

        if (pParticle->alive) {
            {
                sVec3 tempVec;

                angle = (int) pParticle->angle;

                UASSERT(4423, angle >= 0 && angle < 1024);
                sd = -pPSysClass->rotateTable[angle].y;
                cd = pPSysClass->rotateTable[angle].x;

                originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                originOffset.y = pParticle->size * sd + pParticle->size * cd;

                tempVec.z = 0.0f;
                tempVec.y = 0.0f;

                if (i == pSystem->stripControl && which == 0) {
                    tempVec.x = -originOffset.x;
                    tempVec.y = 0.0f;
                    tempVec.z = originOffset.y;
                    Vec3_MulMat(vector, &tempVec, &pParticle->mat);

                    tempVec.x = -originOffset.y;
                    tempVec.y = 0.0f;
                    tempVec.z = -originOffset.x;
                    Vec3_MulMat(&vector[1], &tempVec, &pParticle->mat);

                    Vec3_Add(vector, vector, &pParticle->position);
                    Vec3_Add(&vector[1], &vector[1], &pParticle->position);

                    Vec3_MulMat43(vector, vector, pViewMat);
                    Vec3_MulMat43(&vector[1], &vector[1], pViewMat);
                }

                tempVec.x = originOffset.y;
                tempVec.y = 0.0f;
                tempVec.z = originOffset.x;
                Vec3_MulMat(&vector[2], &tempVec, &pParticle->mat);

                tempVec.x = originOffset.x;
                tempVec.y = 0.0f;
                tempVec.z = -originOffset.y;
                Vec3_MulMat(&vector[3], &tempVec, &pParticle->mat);

                Vec3_Add(&vector[2], &vector[2], &pParticle->position);
                Vec3_Add(&vector[3], &vector[3], &pParticle->position);

                Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
                Vec3_MulMat43(&vector[3], &vector[3], pViewMat);
            }

            if (i == pSystem->stripControl && which == 0) {
                pXYZ->x = vector[0].x;
                pXYZ->y = vector[0].y;
                pXYZ->z = vector[0].z;
                pXYZ++;

                pXYZ->x = vector[1].x;
                pXYZ->y = vector[1].y;
                pXYZ->z = vector[1].z;
                pXYZ++;

                pXYZ->x = vector[2].x;
                pXYZ->y = vector[2].y;
                pXYZ->z = vector[2].z;
                pXYZ++;

                pXYZ->x = vector[3].x;
                pXYZ->y = vector[3].y;
                pXYZ->z = vector[3].z;
                pXYZ++;

                ParticleSystemUpdateExtents(pSystem, vector);
                ParticleSystemUpdateExtents(pSystem, &vector[1]);
                ParticleSystemUpdateExtents(pSystem, &vector[2]);
                ParticleSystemUpdateExtents(pSystem, &vector[3]);

                *pRGBA++ = 0;
                *pRGBA++ = 0;
                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
            } else {
                u32 *pRGBAPrev = pRGBA - 2;

                pTempXYZ = pXYZ - 2;

                pXYZ->x = pTempXYZ->x;
                pXYZ->y = pTempXYZ->y;
                pXYZ->z = pTempXYZ->z;
                pXYZ++;
                pTempXYZ++;

                pXYZ->x = pTempXYZ->x;
                pXYZ->y = pTempXYZ->y;
                pXYZ->z = pTempXYZ->z;
                pXYZ++;

                pXYZ->x = vector[2].x;
                pXYZ->y = vector[2].y;
                pXYZ->z = vector[2].z;
                pXYZ++;

                pXYZ->x = vector[3].x;
                pXYZ->y = vector[3].y;
                pXYZ->z = vector[3].z;
                pXYZ++;

                ParticleSystemUpdateExtents(pSystem, &vector[2]);
                ParticleSystemUpdateExtents(pSystem, &vector[3]);

                *pRGBA++ = *pRGBAPrev;
                pRGBAPrev++;
                *pRGBA++ = *pRGBAPrev;

                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
            }

            done++;
        }
    }

    if (which == 0) {
        pSystem->pXYZs = pXYZ;
        pSystem->pRGBAs = pRGBA;
    }
}

/*
================
ParticleSystemRenderBanners
================
*/
static void ParticleSystemRenderBanners(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    s32 toggle;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;
    toggle = 0;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    XDisable(X_LIGHTING);

    XDepthMask(0);
    XBlendFunc(0, pDesc->blendFunc);
    XEnable(X_BLEND);

    if (!(pDesc->miscFlags & 1)) {
        XDisable(X_CULL_FACE);
    }

    XSetTexture(0, pDesc->pTexture);
    XEnable(X_TEXTURE_PASS_0);

    XSetTexture(0, pDesc->pTexture);

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;

    ParticleSystemRenderBannerLoop(pSystem, pSystem->stripControl, pSystem->maxParticles, pViewMat, 0);

    ParticleSystemRenderBannerLoop(pSystem, 0, pSystem->stripControl, pViewMat, 1);

    pSystem->pXYZs = pXYZ;
    pSystem->pRGBAs = pRGBA;

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pSystem->render) {
            XDrawArrays(X_TRIANGLE_STRIP, 0, pSystem->numberAlive * 4);
        }

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);

    if (!(pDesc->miscFlags & 1)) {
        XEnable(X_CULL_FACE);
    }

    XDisable(X_BLEND);
}

/*
================
ParticleSystemRenderBannerLoop
================
*/
void ParticleSystemRenderBannerLoop(sParticleSystem *pSystem, s32 start, s32 end, sMat43 *pViewMat, s32 which)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    s32 i;
    s32 done = 0;
    sVec3 vector[4];
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    sParticle *pParticle;
    s32 angle;
    f32 sd;
    f32 cd;
    sVec2 originOffset;
    sVec3 *pTempXYZ;
    sMat33 tempMat;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;

    ParticleSystemBuildMat(&tempMat, &pSystem->normal);

    for (i = start; i < end; i++) {
        pParticle = &pSystem->pParticles[i];

        if (pParticle->alive) {
            {
                sVec3 tempVec;

                angle = (int) pParticle->angle;

                UASSERT(4733, angle >= 0 && angle < 1024);
                sd = -pPSysClass->rotateTable[angle].y;
                cd = pPSysClass->rotateTable[angle].x;

                tempVec.z = 0.0f;
                tempVec.y = 0.0f;

                if (which && i == 0) {
                    originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                    originOffset.y = pParticle->size * sd + pParticle->size * cd;

                    tempVec.x = -originOffset.x;
                    tempVec.z = originOffset.y;
                    Vec3_MulMat(vector, &tempVec, &tempMat);

                    tempVec.x = -originOffset.y;
                    tempVec.z = -originOffset.x;
                    Vec3_MulMat(&vector[1], &tempVec, &tempMat);

                    Vec3_Add(vector, vector, &pParticle->position);
                    Vec3_Add(&vector[1], &vector[1], &pParticle->position);

                    Vec3_MulMat43(vector, vector, pViewMat);
                    Vec3_MulMat43(&vector[1], &vector[1], pViewMat);
                }

                originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                originOffset.y = pParticle->size * sd + pParticle->size * cd;

                tempVec.x = originOffset.y;
                tempVec.z = originOffset.x;
                Vec3_MulMat(&vector[2], &tempVec, &tempMat);

                tempVec.x = originOffset.x;
                tempVec.z = -originOffset.y;
                Vec3_MulMat(&vector[3], &tempVec, &tempMat);

                Vec3_Add(&vector[2], &vector[2], &pParticle->position);
                Vec3_Add(&vector[3], &vector[3], &pParticle->position);

                Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
                Vec3_MulMat43(&vector[3], &vector[3], pViewMat);
            }

            if (which && i == 0) {
                pXYZ->x = vector[0].x;
                pXYZ->y = vector[0].y;
                pXYZ->z = vector[0].z;
                pXYZ++;

                pXYZ->x = vector[1].x;
                pXYZ->y = vector[1].y;
                pXYZ->z = vector[1].z;
                pXYZ++;

                pXYZ->x = vector[2].x;
                pXYZ->y = vector[2].y;
                pXYZ->z = vector[2].z;
                pXYZ++;

                pXYZ->x = vector[3].x;
                pXYZ->y = vector[3].y;
                pXYZ->z = vector[3].z;
                pXYZ++;

                ParticleSystemUpdateExtents(pSystem, vector);
                ParticleSystemUpdateExtents(pSystem, &vector[1]);
                ParticleSystemUpdateExtents(pSystem, &vector[2]);
                ParticleSystemUpdateExtents(pSystem, &vector[3]);
            } else {
                pTempXYZ = pXYZ - 2;

                pXYZ->x = pTempXYZ->x;
                pXYZ->y = pTempXYZ->y;
                pXYZ->z = pTempXYZ->z;
                pXYZ++;
                pTempXYZ++;

                pXYZ->x = pTempXYZ->x;
                pXYZ->y = pTempXYZ->y;
                pXYZ->z = pTempXYZ->z;
                pXYZ++;

                pXYZ->x = vector[2].x;
                pXYZ->y = vector[2].y;
                pXYZ->z = vector[2].z;
                pXYZ++;

                pXYZ->x = vector[3].x;
                pXYZ->y = vector[3].y;
                pXYZ->z = vector[3].z;

                ParticleSystemUpdateExtents(pSystem, &vector[2]);
                ParticleSystemUpdateExtents(pSystem, &vector[3]);

                pXYZ++;
            }

            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;

            done++;
        }
    }

    if (which == 0) {
        pSystem->pXYZs = pXYZ;
        pSystem->pRGBAs = pRGBA;
    }
}

/*
================
ParticleSystemRenderShock
================
*/
static void ParticleSystemRenderShock(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    s32 i;
    s32 done;
    sVec3 vector[4];
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    sParticle *pParticle;
    s32 angle;
    f32 sd;
    f32 cd;
    sVec2 originOffset;
    sMat33 rotMat;
    sMat33 mat;

    done = 0;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    XDisable(X_LIGHTING);

    XDepthMask(0);

    if (!(pDesc->miscFlags & 1)) {
        XDisable(X_CULL_FACE);
    }

    XBlendFunc(0, pDesc->blendFunc);
    XEnable(X_BLEND);
    XSetTexture(0, pDesc->pTexture);
    XEnable(X_TEXTURE_PASS_0);

    XSetTexture(0, pDesc->pTexture);

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    ParticleSystemBuildMat(&mat, &pSystem->normal);

    rotMat.Xx = pViewMat->Xx;
    rotMat.Xy = pViewMat->Xy;
    rotMat.Xz = pViewMat->Xz;
    rotMat.Yx = pViewMat->Yx;
    rotMat.Yy = pViewMat->Yy;
    rotMat.Xz = pViewMat->Yz;
    rotMat.Zx = pViewMat->Zx;
    rotMat.Zy = pViewMat->Zy;
    rotMat.Xz = pViewMat->Zz;

    for (i = 0; i < pSystem->maxParticles; i++) {
        pParticle = &pSystem->pParticles[i];

        if (pParticle->alive) {
            sVec3 tempVec;
            sVec2 *pUVs;

            pUVs = pSystem->pUVs;

            if (pSystem->moveWithEmitter == 1 || pSystem->moveWithEmitter == 3) {
                Vec3_Add(vector, &pParticle->position, pSystem->emitterData.pPos);

                Vec3_MulMat43(vector, vector, pViewMat);
            } else {
                angle = pParticle->angle;
                UASSERT(5005, angle >= 0 && angle < 1024);
                sd = -pPSysClass->rotateTable[angle].y;
                cd = pPSysClass->rotateTable[angle].x;

                originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                originOffset.y = pParticle->size * sd + pParticle->size * cd;
            }

            tempVec.z = 0.0f;
            tempVec.y = 0.0f;

            tempVec.x = -originOffset.x;
            tempVec.y = originOffset.y;
            Vec3_MulMat(vector, &tempVec, &mat);

            tempVec.x = -originOffset.y;
            tempVec.y = -originOffset.x;
            Vec3_MulMat(&vector[1], &tempVec, &mat);

            Vec3_Add(vector, vector, &pParticle->position);
            Vec3_Add(&vector[1], &vector[1], &pParticle->position);

            Vec3_MulMat43(vector, vector, pViewMat);
            Vec3_MulMat43(&vector[1], &vector[1], pViewMat);

            tempVec.x = originOffset.y;
            tempVec.y = originOffset.x;
            Vec3_MulMat(&vector[2], &tempVec, &mat);

            tempVec.x = originOffset.x;
            tempVec.y = -originOffset.y;
            Vec3_MulMat(&vector[3], &tempVec, &mat);

            Vec3_Add(&vector[2], &vector[2], &pParticle->position);
            Vec3_Add(&vector[3], &vector[3], &pParticle->position);

            Vec3_MulMat43(&vector[2], &vector[2], pViewMat);
            Vec3_MulMat43(&vector[3], &vector[3], pViewMat);

            pXYZ->x = vector[0].x;
            pXYZ->y = vector[0].y;
            pXYZ->z = vector[0].z;
            pXYZ++;

            pXYZ->x = vector[1].x;
            pXYZ->y = vector[1].y;
            pXYZ->z = vector[1].z;
            pXYZ++;

            pXYZ->x = vector[2].x;
            pXYZ->y = vector[2].y;
            pXYZ->z = vector[2].z;
            pXYZ++;

            pXYZ->x = vector[3].x;
            pXYZ->y = vector[3].y;
            pXYZ->z = vector[3].z;
            pXYZ++;

            ParticleSystemUpdateExtents(pSystem, vector);
            ParticleSystemUpdateExtents(pSystem, &vector[1]);
            ParticleSystemUpdateExtents(pSystem, &vector[2]);
            ParticleSystemUpdateExtents(pSystem, &vector[3]);

            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;
            *pRGBA++ = pParticle->colour;

            done++;
        }
    }

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pSystem->render) {
            XDrawArrays(X_TRIANGLE_STRIP, 0, pSystem->numberAlive * 4);
        }

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);

    if (!(pDesc->miscFlags & 1)) {
        XEnable(X_CULL_FACE);
    }

    XDisable(X_BLEND);
}

/*
================
ParticleSystemRenderPoint
================
*/
static void ParticleSystemRenderPoint(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    s32 i;
    s32 done;
    sVec3 vector;
    sVec3 *pXYZ;
    u32 *pRGBA;
    sParticle *pParticle;
    s32 angle;
    f32 sd;
    f32 cd;
    sVec3 velocity;
    sVec2 originOffset;
    sMat33 rotMat;
    s32 stride;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    XDisable(X_LIGHTING);

    XDepthMask(0);
    XBlendFunc(0, pDesc->blendFunc);
    XEnable(X_BLEND);

    XSetTexture(0, NULL);
    XDisable(X_TEXTURE_PASS_0);

    i = 0;
    for (done = 0; i < pSystem->maxParticles && done < pSystem->numberAlive; i++) {
        pParticle = &pSystem->pParticles[i];

        if (pParticle->alive) {
            if (pSystem->moveWithEmitter == 1) {
                Vec3_Add(&vector, &pParticle->position, pSystem->emitterData.pPos);
                Vec3_MulMat43(&vector, &vector, pViewMat);
            } else {
                if (pSystem->moveWithEmitter == 3) {
                    f32 scaleFac = ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pFollowEmitterRamp, 8);
                    sVec3 diffPos;

                    Vec3_ScaleCopy(&diffPos, &pSystem->emitterDiff, scaleFac);

                    Vec3_Add(&pParticle->basePos, &pParticle->basePos, &diffPos);

                    Vec3_Add(&vector, &pParticle->position, &pParticle->basePos);

                    Vec3_MulMat43(&vector, &vector, pViewMat);
                } else {
                    if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA) {
                        Vec3_MulMat(&vector, &pParticle->position, pPSysClass->pCameraMat);
                        Vec3_Add(&vector, &vector, pPSysClass->pCameraPos);

                        Vec3_MulMat43(&vector, &vector, pViewMat);
                    } else {
                        if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD) {
                            Vec3_MulMat(&vector, &pParticle->position, pPSysClass->pCameraMat);
                            Vec3_Add(&vector, &vector, pPSysClass->pCameraPos);

                            vector.y = pParticle->position.y + pPSysClass->pCameraPos->y;

                            Vec3_MulMat43(&vector, &vector, pViewMat);
                        } else {
                            Vec3_MulMat43(&vector, &pParticle->position, pViewMat);
                        }
                    }
                }
            }
            if (pParticle->size != 0.0f) {
                if (pDesc->angle == PARTICLE_SYSTEM_ANGLE_MOTION) {
                    Vec3_MulMat43(&velocity, &pParticle->velocity, (sMat43 *) &rotMat);

                    if (velocity.x == 0.0f && velocity.y == 0.0f) {
                        originOffset.x = pParticle->size;
                        originOffset.y = -pParticle->size;
                    } else {
                        velocity.z = 0.0f;
                        Vec3_Normalise(&velocity);
                        Vec3_Scale(&velocity, pParticle->size);
                        originOffset.x = velocity.x + velocity.y;
                        originOffset.y = -(velocity.y - velocity.x);
                    }
                } else {
                    angle = (int) pParticle->angle;
                    UASSERT(5284, angle >= 0 && angle < 1024);
                    sd = -pPSysClass->rotateTable[angle].y;
                    cd = pPSysClass->rotateTable[angle].x;
                    originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                    originOffset.y = pParticle->size * sd + pParticle->size * cd;
                }

                stride = 4;

                pXYZ->x = vector.x - originOffset.x;
                pXYZ->y = vector.y + originOffset.y;
                pXYZ->z = vector.z;
                pXYZ++;

                pXYZ->x = vector.x - originOffset.y;
                pXYZ->y = vector.y - originOffset.x;
                pXYZ->z = vector.z;
                pXYZ++;

                pXYZ->x = vector.x + originOffset.y;
                pXYZ->y = vector.y + originOffset.x;
                pXYZ->z = vector.z;
                pXYZ++;

                pXYZ->x = vector.x + originOffset.x;
                pXYZ->y = vector.y - originOffset.y;
                pXYZ->z = vector.z;
                pXYZ++;

                ParticleSystemUpdateExtents(pSystem, pXYZ - 4);
                ParticleSystemUpdateExtents(pSystem, pXYZ - 3);
                ParticleSystemUpdateExtents(pSystem, pXYZ - 2);
                ParticleSystemUpdateExtents(pSystem, pXYZ - 1);

                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
            } else {
                stride = 1;

                pXYZ->x = vector.x;
                pXYZ->y = vector.y;
                pXYZ->z = vector.z;
                pXYZ++;

                ParticleSystemUpdateExtents(pSystem, pXYZ - 1);

                *pRGBA = pParticle->colour;
                pRGBA++;
            }

            done++;
        }
    }

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pSystem->pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pSystem->render) {
            XDrawArrays(X_POINTS, 0, pSystem->numberAlive * stride);
        }

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);
    XDisable(X_BLEND);
}

/*
================
ParticleSystemRenderLine
================
*/
static void ParticleSystemRenderLine(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    s32 i;
    s32 done;
    sVec3 vector;
    sVec3 vector2;
    sVec3 *pXYZ;
    u32 *pRGBA;
    sParticle *pParticle;
    sVec2 originOffset;
    s32 stride;
    u32 newColour;
    u32 newColourTemp;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    XDisable(X_LIGHTING);

    XDepthMask(0);
    XBlendFunc(0, pDesc->blendFunc);
    XEnable(X_BLEND);

    XSetTexture(0, NULL);
    XDisable(X_TEXTURE_PASS_0);

    i = 0;
    for (done = 0; i < pSystem->maxParticles && done < pSystem->numberAlive; i++) {
        pParticle = &pSystem->pParticles[i];

        if (pParticle->alive) {
            originOffset.x = 0.0f;
            originOffset.y = 0.0f;

            if (pSystem->moveWithEmitter == 1) {
                Vec3_Add(&vector, &pParticle->position, pSystem->emitterData.pPos);

                Vec3_Sub(&pParticle->normal, &pParticle->position, &pParticle->oldPosition);
                Vec3_Normalise(&pParticle->normal);
                Vec3_ScaleCopy(&vector2, &pParticle->normal, pParticle->size);
                Vec3_Sub(&vector2, &vector, &vector2);

                Vec3_MulMat43(&vector, &vector, pViewMat);
                Vec3_MulMat43(&vector2, &vector2, pViewMat);
            } else {
                if (pSystem->moveWithEmitter == 3) {
                    f32 scaleFac = ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pFollowEmitterRamp, 8);
                    sVec3 diffPos;

                    Vec3_ScaleCopy(&diffPos, &pSystem->emitterDiff, scaleFac);

                    Vec3_Add(&pParticle->basePos, &pParticle->basePos, &diffPos);

                    Vec3_Add(&vector, &pParticle->position, &pParticle->basePos);

                    Vec3_Sub(&pParticle->normal, &pParticle->position, &pParticle->oldPosition);
                    Vec3_Normalise(&pParticle->normal);
                    Vec3_ScaleCopy(&vector2, &pParticle->normal, pParticle->size);
                    Vec3_Sub(&vector2, &vector, &vector2);

                    Vec3_MulMat43(&vector, &vector, pViewMat);
                    Vec3_MulMat43(&vector2, &vector2, pViewMat);
                } else {
                    if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA) {
                        Vec3_MulMat(&vector, &pParticle->position, pPSysClass->pCameraMat);
                        Vec3_Add(&vector, &vector, pPSysClass->pCameraPos);

                        Vec3_MulMat43(&vector, &vector, pViewMat);

                        Vec3_Copy(&vector2, &vector);
                        vector2.y += pParticle->size;
                    } else {
                        if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD) {
                            Vec3_Add(&vector, &pParticle->position, pPSysClass->pCameraPos);
                            vector.x += originOffset.x;
                            vector.y += originOffset.y;

                            Vec3_MulMat43(&vector, &vector, pViewMat);

                            Vec3_Add(&vector2, &pParticle->position, pPSysClass->pCameraPos);
                            vector2.y += pParticle->size;
                            vector2.x -= originOffset.x;
                            vector2.y -= originOffset.y;
                            Vec3_MulMat43(&vector2, &vector2, pViewMat);
                        } else {
                            Vec3_Sub(&pParticle->normal, &pParticle->position, &pParticle->oldPosition);
                            Vec3_Normalise(&pParticle->normal);
                            Vec3_ScaleCopy(&vector2, &pParticle->normal, pParticle->size);
                            Vec3_Add(&vector2, &pParticle->position, &vector2);

                            Vec3_MulMat43(&vector, &pParticle->position, pViewMat);
                            Vec3_MulMat43(&vector2, &vector2, pViewMat);
                        }
                    }
                }
            }
            stride = 2;

            pXYZ->x = vector.x;
            pXYZ->y = vector.y;
            pXYZ->z = vector.z;
            pXYZ++;

            pXYZ->x = vector2.x;
            pXYZ->y = vector2.y;
            pXYZ->z = vector2.z;
            pXYZ++;

            ParticleSystemUpdateExtents(pSystem, pXYZ - 2);
            ParticleSystemUpdateExtents(pSystem, pXYZ - 1);

            if (pDesc->localColours >= 0.0f) {
                *pRGBA = pParticle->colour;
                pRGBA++;

                newColourTemp = (unsigned int) pDesc->localColours;

                newColour = (pParticle->colour & 0xFF) * newColourTemp / 255
                        + ((((pParticle->colour & 0xFF00) >> 8) * newColourTemp / 255) << 8)
                        + ((((pParticle->colour & 0xFF0000) >> 16) * newColourTemp / 255) << 16)
                        + ((((pParticle->colour & ~0xFFFFFF) >> 24) * newColourTemp / 255) << 24);

                *pRGBA = newColour;
                pRGBA++;
            } else {
                newColourTemp = (unsigned int) fabsf(pDesc->localColours);

                newColour = (pParticle->colour & 0xFF) * newColourTemp / 255
                        + ((((pParticle->colour & 0xFF00) >> 8) * newColourTemp / 255) << 8)
                        + ((((pParticle->colour & 0xFF0000) >> 16) * newColourTemp / 255) << 16)
                        + ((((pParticle->colour & ~0xFFFFFF) >> 24) * newColourTemp / 255) << 24);

                *pRGBA = newColour;
                pRGBA++;

                *pRGBA = pParticle->colour;
                pRGBA++;
            }

            done++;
        }
    }

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pSystem->pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pSystem->render) {
            XDrawArrays(X_LINES, 0, pSystem->numberAlive * stride);
        }

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);
    XDisable(X_BLEND);
}

/*
================
ParticleSystemRenderXMD
================
*/
static void ParticleSystemRenderXMD(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    s32 i;
    s32 done;
    sParticle *pParticle;
    f32 sd;
    f32 cd;
    s32 pointOptimise;
    s32 scaled;
    sVec3 particlePos;
    sMat33 rotMat;
    sVec3 rotNorm;
    f32 scaleFac;
    s32 ct;
    s32 iterations;
    s32 disconEnd;
    s32 disconStart;

    done = 0;

    pointOptimise = 0;
    scaled = 0;

    scaleFac = 1.0f;

    iterations = 1;
    disconEnd = -1;
    disconStart = 0;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    UASSERT(5657, pDesc->pXMD);

    Vec3_MulMat43(&pSystem->minExtent, &pSystem->emitterPos, pViewMat);
    Vec3_MulMat43(&pSystem->maxExtent, &pSystem->emitterPos, pViewMat);
    if (pSystem->maxExtent.z != 0.0f) {
        pSystem->maxExtent.x /= pSystem->maxExtent.z;
        pSystem->maxExtent.y /= pSystem->maxExtent.z;
    }
    if (pSystem->minExtent.z != 0.0f) {
        pSystem->minExtent.x /= pSystem->minExtent.z;
        pSystem->minExtent.y /= pSystem->minExtent.z;
    }

    XEnable(X_BLEND);
    XEnable(X_CLIPPING);

    rotMat.Xx = pViewMat->Xx;
    rotMat.Xy = pViewMat->Xy;
    rotMat.Xz = pViewMat->Xz;
    rotMat.Yx = pViewMat->Yx;
    rotMat.Yy = pViewMat->Yy;
    rotMat.Xz = pViewMat->Yz;
    rotMat.Zx = pViewMat->Zx;
    rotMat.Zy = pViewMat->Zy;
    rotMat.Xz = pViewMat->Zz;

    if (pDesc->miscFlags & 2 & 0xFFFF) {
        sParticle *pTest = NULL;

        done = 0;
        for (i = 0; i < pSystem->maxParticles && disconEnd == -1; i++) {
            pParticle = &pSystem->pParticles[i];
            if (pParticle->alive) {
                if (!pTest) {
                    pTest = &pSystem->pParticles[i];
                } else {
                    if (pParticle->lifePoint > pTest->lifePoint) {
                        disconStart = i;
                        disconEnd = pSystem->maxParticles;
                    }
                    pTest = pParticle;
                }
            }
        }

        if (disconEnd == -1) {
            disconStart = 0;
            disconEnd = pSystem->maxParticles;
        }
        iterations = 2;
    } else {
        done = 0;
        disconStart = 0;
        disconEnd = pSystem->maxParticles;
        iterations = 1;
    }

    for (ct = 0; ct < iterations; ct++) {
        for (i = disconStart; i < disconEnd && done < pSystem->numberAlive; i++) {
            pParticle = &pSystem->pParticles[i];

            if (pParticle->alive) {
                if (pParticle->lifePoint > pSystem->lifePointRender) {
                    continue;
                }

                Vec3_MulMat43(&pSystem->minExtent, &pParticle->position, pViewMat);

                if (pSystem->moveWithEmitter == 1) {
                    Vec3_Add(&particlePos, &pParticle->position, pSystem->emitterData.pPos);
                } else {
                    if (pSystem->moveWithEmitter == 3) {
                        f32 scaleFac =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pFollowEmitterRamp, 8);
                        sVec3 diffPos;

                        Vec3_ScaleCopy(&diffPos, &pSystem->emitterDiff, scaleFac);

                        Vec3_Add(&pParticle->basePos, &pParticle->basePos, &diffPos);

                        Vec3_Add(&particlePos, &pParticle->position, &pParticle->basePos);
                    } else {
                        if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA) {
                            UASSERT(5774, 0);
                        } else {
                            if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD) {
                                UASSERT(5779, 0);
                            } else {
                                Vec3_Copy(&particlePos, &pParticle->position);
                            }
                        }
                    }
                }
                Vec3_MulMat43(&rotNorm, &particlePos, pViewMat);
                if (rotNorm.z < 0.0f) {
                    continue;
                }

                if (pDesc->angle == PARTICLE_SYSTEM_ANGLE_MOTION) {
                    Vec3_NormCopy(&pParticle->normal, &pParticle->velocity);
                    ParticleSystemBuildMat(&pParticle->mat, &pParticle->normal);
                } else {
                    s32 angle = (int) pParticle->angle;

                    UASSERT(5809, angle >= 0 && angle < 1024);

                    ParticleSystemBuildMat(&pParticle->mat, &pSystem->normal);
                    sd = gPSysClass.rotateTable[angle].x;
                    cd = gPSysClass.rotateTable[angle].y;
                    rotNorm.x = sd;
                    rotNorm.y = cd;
                    rotNorm.z = 0.0f;
                    ParticleSystemBuildMat(&rotMat, &rotNorm);

                    Mat33_Mul(&pParticle->mat, &pParticle->mat, &rotMat);
                }

                XMatrixMode(X_MODEL);
                XPushMatrix();
                XTranslate(particlePos.x, particlePos.y, particlePos.z);

                XScale(pParticle->size * pParticle->scaleWidth, pParticle->size * pParticle->scaleHeight,
                        pParticle->size);

                XMultMatrix33(&pParticle->mat);
                XRenderObject(pParticle->pXMD);
                XPopMatrix();

                done++;
            }
        }

        disconEnd = disconStart;
        disconStart = 0;
    }

    XDisable(X_BLEND);
    XDisable(X_CLIPPING);
}

/*
================
ParticleGetMaxRampVal
================
*/
f32 ParticleGetMaxRampVal(sParticleSystemRamp *pRamp, s32 type)
{
    s32 ct;
    f32 maxRamp = 0.0f;

    if (!pRamp) {
        f32 value;

        switch (type) {
        case 1:
        case 2:
        case 4:
        case 7:
            value = 1.0f;
            break;
        case 3:
        case 5:
        case 6:
        case 8:
            value = 0.0f;
            break;
        default:
            UASSERT(5894, 0);
        }
        return value;
    }

    for (ct = 0; ct < pRamp->entries; ct++) {
        if (pRamp->pEntries[ct].value > maxRamp) {
            maxRamp = pRamp->pEntries[ct].value;
        }
    }

    return maxRamp;
}

/*
================
ParticleGetMinRampVal
================
*/
f32 ParticleGetMinRampVal(sParticleSystemRamp *pRamp, s32 type)
{
    s32 ct;
    f32 minRamp = 0.0f;

    if (!pRamp) {
        return 1.0f;
    }

    for (ct = 0; ct < pRamp->entries; ct++) {
        if (ct == 0) {
            minRamp = pRamp->pEntries[ct].value;
        } else {
            if (pRamp->pEntries[ct].value < minRamp) {
                minRamp = pRamp->pEntries[ct].value;
            }
        }
    }

    return minRamp;
}

/*
================
ParticleSystemInstanceInit
================
*/
void ParticleSystemInstanceInit(sParticleSystemInstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sParticleSystemInstance *pInstance = pInstanceDesc->pSystemInstances[0];

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            pInstance->pSystem =
                    ParticleSystemAdd(pInstance->pDesc, &pInstance->pos, pInstance->maxParticles, &pInstance->normal,
                    0.0f, NULL, &pInstance->pSystem, 0);

            pInstance++;
        }
    }
}

/*
================
ParticleSystemInstanceTerm
================
*/
void ParticleSystemInstanceTerm(sParticleSystemInstanceHeader *pInstanceDesc)
{
    s32 ct;

    if (pInstanceDesc) {
        sParticleSystemInstance *pInstance = pInstanceDesc->pSystemInstances[0];

        for (ct = 0; ct < pInstanceDesc->numInstances; ct++) {
            if (pInstance->pSystem) {
                ParticleSystemStop(pInstance->pSystem, 0, 0);
            }
            pInstance++;
        }
    }
}

/*
================
ParticleSystemGet
================
*/
sParticleSystem *ParticleSystemGet(s32 uniqueId)
{
    s32 ct;
    sParticleSystem *pSystem = gPSysClass.pFirst;

    for (ct = 0; ct < gPSysClass.numActiveSystems; ct++) {
        if (pSystem->uniqueId == uniqueId) {
            break;
        }
        pSystem = pSystem->pNext;
    }

    UASSERT(6011, pSystem);

    return pSystem;
}

/*
================
ParticleSystemWiggleMat
================
*/
void ParticleSystemWiggleMat(sMat33 *pTempMat, sVec3 *pDirection)
{
    sVec3 dir;
    sVec3 up = { 0.0f, 1.0f, 0.0f };
    sVec3 right;

    Vec3_NormCopy(&dir, pDirection);

    if (fabsf(Vec3_Dot(&up, &dir)) > 0.999f) {
        up.y = 0.0f;
        up.z = 1.0f;
    }

    Vec3_Cross(&right, &dir, &up);

    Vec3_Cross(&up, &right, &dir);

    pTempMat->Xx = right.x;
    pTempMat->Xy = right.y;
    pTempMat->Xz = right.z;

    pTempMat->Yx = up.x;
    pTempMat->Yy = up.y;
    pTempMat->Yz = up.z;

    pTempMat->Zx = dir.x;
    pTempMat->Zy = dir.y;
    pTempMat->Zz = dir.z;
}

/*
================
ParticleSystemWiggleCalc
================
*/
s32 ParticleSystemWiggleCalc(sParticleWiggle *pWiggle, f32 rate, f32 size, sVec3 *pDir, sParticleSystem *pSystem,
        f32 timeDelta)
{
    if (size != 0.0f && rate != 0.0f) {
        {
            sMat33 tempMat2;
            f32 lr;
            f32 ud;
            sVec3 confirm = { 0.0f, 0.0f, 1.0f };

            if (size < 0.0f) {
                sVec3 normm;
                sMat33 matt;

                lr = gPSysClass.rotateTable[(int) pWiggle->wiggleAngle].x;
                ud = gPSysClass.rotateTable[(int) pWiggle->wiggleAngle].y;

                pWiggle->wiggleAngle += rate;
                if (pWiggle->wiggleAngle > 1023.0f) {
                    pWiggle->wiggleAngle -= 1024.0f;
                }

                normm.x = lr;
                normm.y = ud;
                normm.z = 0.0f;
                ParticleSystemBuildMat(&matt, &normm);

                Mat33_Mul(&tempMat2, &matt, (sMat33 *) pWiggle);
            } else {
                if (pWiggle->wiggleTime > rate) {
                    pWiggle->wiggleTime = 0.0f;
                    pWiggle->wiggleSizeOld = pWiggle->wiggleSize;
                    pWiggle->wiggleSize = ParticleSystemRandom(0.0f, size);

                    pWiggle->wiggleAngleOld = pWiggle->wiggleAngle;
                    pWiggle->wiggleAngle = ParticleSystemRandom(0.0f, 1023.0f);
                }
                {
                    s32 sizeDif;
                    s32 angleDif;
                    s32 angle;

                    sizeDif = (int) (pWiggle->wiggleSizeOld - pWiggle->wiggleSize);
                    angleDif = (int) (pWiggle->wiggleAngleOld - pWiggle->wiggleAngle);

                    angle = (int) (pWiggle->wiggleAngleOld - angleDif * pWiggle->wiggleTime / rate);

                    lr = gPSysClass.rotateTable[angle].x
                            * (pWiggle->wiggleSizeOld - sizeDif * pWiggle->wiggleTime / rate);
                    ud = gPSysClass.rotateTable[angle].y
                            * (pWiggle->wiggleSizeOld - sizeDif * pWiggle->wiggleTime / rate);

                    Mat33_SetRotXYZ(&tempMat2, lr, ud, 0);
                    Mat33_Mul(&tempMat2, (sMat33 *) pWiggle, &tempMat2);
                }
            }

            if (pSystem) {
                Vec3_Copy(&pSystem->normalOld, pDir);
            }

            Vec3_MulMat(pDir, &confirm, &tempMat2);

            Vec3_Scale(pDir, pWiggle->len);
            pWiggle->wiggleTime += timeDelta;
        }
        return 1;
    }

    return 0;
}

/*
================
ParticleSystemWiggleInit
================
*/
void ParticleSystemWiggleInit(sParticleWiggle *pWiggle, sVec3 *pVec, f32 size, s32 type)
{
    pWiggle->wiggleAngle = 0.0f;
    pWiggle->wiggleAngleOld = 0.0f;
    pWiggle->wiggleTime = 0.0f;
    pWiggle->wiggleSizeOld = 0.0f;

    pWiggle->type = type;
    pWiggle->len = Vec3_Len(pVec);

    ParticleSystemWiggleMat((sMat33 *) pWiggle, pVec);

    pWiggle->wiggleSize = ParticleSystemRandom(0.0f, size);

    pWiggle->wiggleAngle = ParticleSystemRandom(0.0f, 1023.0f);
}

/*
================
ParticleSystemAdjustRate
================
*/
void ParticleSystemAdjustRate(sParticleSystem *pSystem)
{
    sVec3 norm = { 0.0f, 0.0f, 1.0f };
    sVec3 diff;

    Vec3_MulMat(&norm, &norm, gPSysClass.pCameraMat);

    Vec3_Sub(&diff, &pSystem->emitterPos, gPSysClass.pCameraPos);
    Vec3_Normalise(&diff);

    Vec3_Dot(&norm, &diff);

    pSystem->optimiseStep = 10.0f;
}

/*
================
ParticleSystemTestExtents
================
*/
s32 ParticleSystemTestExtents(sParticleSystem *pSystem)
{
    sParticleSystemClass *pClass = &gPSysClass;

    if (pSystem->maxExtent.z < 0.0f) {
        pClass->numSystemsRejected++;
        return 0;
    }

    if (pSystem->maxExtent.x < -pClass->extents.x) {
        pClass->numSystemsRejected++;
        return 0;
    }

    if (pSystem->minExtent.x > pClass->extents.x) {
        pClass->numSystemsRejected++;
        return 0;
    }

    if (pSystem->minExtent.y > pClass->extents.y) {
        pClass->numSystemsRejected++;
        return 0;
    }

    if (pSystem->maxExtent.y < -pClass->extents.y) {
        pClass->numSystemsRejected++;
        return 0;
    }

    if (0) {
        pClass->numSystemsRejected++;
        return 0;
    }

    pClass->numSystemsRendered++;
    return 1;
}

/*
================
ParticleSystemUpdateExtents
================
*/
void ParticleSystemUpdateExtents(sParticleSystem *pSystem, sVec3 *pVector)
{
    sVec3 testExtent;

    Vec3_Copy(&testExtent, pVector);
    if (pVector->z != 0.0f) {
        testExtent.x = pVector->x / fabsf(pVector->z);
        testExtent.y = pVector->y / fabsf(pVector->z);
    }

    if (testExtent.x > pSystem->maxExtent.x) {
        pSystem->maxExtent.x = testExtent.x;
    }
    if (testExtent.y > pSystem->maxExtent.y) {
        pSystem->maxExtent.y = testExtent.y;
    }
    if (testExtent.z > pSystem->maxExtent.z) {
        pSystem->maxExtent.z = testExtent.z;
    }
    if (testExtent.x < pSystem->minExtent.x) {
        pSystem->minExtent.x = testExtent.x;
    }
    if (testExtent.y < pSystem->minExtent.y) {
        pSystem->minExtent.y = testExtent.y;
    }
    if (testExtent.z < pSystem->minExtent.z) {
        pSystem->minExtent.z = testExtent.z;
    }
}

/*
================
ParticleSystemBuildMat
================
*/
void ParticleSystemBuildMat(sMat33 *pMat, sVec3 *pNorm)
{
    sVec3 world;
    sVec3 basisX;
    sVec3 basisY;

    Vec3_Set(&world, 1.0f, 0.0f, 0.0f);

    if (fabsf(Vec3_Dot(&world, pNorm)) > 0.999f) {
        Vec3_Set(&world, 0.0f, 1.0f, 0.0f);
        Vec3_Cross(&basisX, pNorm, &world);
        Vec3_Cross(&basisY, pNorm, &basisX);
    } else {
        Vec3_Cross(&basisY, pNorm, &world);
        Vec3_Cross(&basisX, pNorm, &basisY);
    }

    Mat33_SetWithBasisVectors(pMat, &basisX, &basisY, pNorm);
}

/*
================
ParticleNormalArrow
================
*/
void ParticleNormalArrow(sMat33 *pMat, sParticle *pParticle)
{
    sVec3 arrow[3];
    s32 r;
    s32 b;

    if (!gPeditVars.pCurEdited) {
        return;
    }

    arrow[0].x = 0.0f;
    arrow[0].y = 0.0f;
    arrow[0].z = 3.2f;

    arrow[1].x = -0.8f;
    arrow[1].y = 0.0f;
    arrow[1].z = 2.4f;

    arrow[2].x = 0.8f;
    arrow[2].y = 0.0f;
    arrow[2].z = 2.4f;

    r = 64;
    b = 255;

    Vec3_MulMat(arrow, arrow, pMat);
    Vec3_MulMat(&arrow[1], &arrow[1], pMat);
    Vec3_MulMat(&arrow[2], &arrow[2], pMat);

    Vec3_Add(arrow, arrow, &pParticle->position);
    Vec3_Add(&arrow[1], &arrow[1], &pParticle->position);
    Vec3_Add(&arrow[2], &arrow[2], &pParticle->position);

    XBegin(X_LINES);
    XColor(r, 64, b, 255);
    XVertex(pParticle->position.x, pParticle->position.y, pParticle->position.z);
    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);

    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);
    XVertex(arrow[1].x, arrow[1].y, arrow[1].z);

    XVertex(arrow[0].x, arrow[0].y, arrow[0].z);
    XVertex(arrow[2].x, arrow[2].y, arrow[2].z);
    XEnd();
}

/*
================
ParticleSystemSort
================
*/
void ParticleSystemSort(void)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystem *pSystem;
    sParticleSystem *pSystemTemp;
    sParticleSystem *pNewList;
    sParticleSystem *pNewListTemp;
    sVec3 delta;
    sParticleSystem *pNewListHead;

    pNewListHead = NULL;

    pSystem = pPSysClass->pFirst;

    if (!pSystem) {
        return;
    }

    while (pSystem) {
        Vec3_Sub(&delta, pPSysClass->pCameraPos, &pSystem->emitterPos);
        pSystem->camDist = Vec3_Len(&delta);
        pSystem = pSystem->pNext;
    }

    pSystem = pPSysClass->pFirst;
    pSystemTemp = pPSysClass->pFirst;
    pNewList = pSystem;
    pNewListTemp = pSystem->pNext;
    pNewListHead = pSystem;
    while (pSystem) {
        while (pNewListTemp) {
            if (pSystem->camDist < pNewListTemp->camDist) {
                pSystemTemp = pSystem;

                if (pSystemTemp->pPrev) {
                    pSystemTemp->pPrev->pNext = pSystemTemp->pNext;
                }
                if (pSystemTemp->pNext) {
                    pSystemTemp->pNext->pPrev = pSystemTemp->pPrev;
                }

                pNewList->pNext = pSystemTemp;
                pSystemTemp->pPrev = pNewList;
                pSystemTemp->pNext = NULL;
                pNewListHead = NULL;
                break;
            }
            pNewListTemp = pNewListTemp->pNext;
        }

        if (pNewListHead) {
            sParticleSystem *pOldHead = pNewList;

            pNewList = pNewListHead;
            pNewListHead->pPrev = NULL;
            pNewListHead->pNext = pOldHead;
            pOldHead->pPrev = pNewListHead;
        }

        pSystem = pSystem->pNext;
        pNewListTemp = pNewList;
        pNewListHead = pNewList;
    }
    pPSysClass->pFirst = pNewListHead;
}

sParticleSystemClass gPSysClass;

sMat33 gMat;

sVec3 gAllPos;

sVec3 gforce;

sVec3 gBuildMat;

/*
================
ParticleSystemRandom
================
*/
static inline f32 ParticleSystemRandom(f32 min, f32 max)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    u32 number;

    pPSysClass->seed = pPSysClass->seed * 1664525 + 1013904223;
    number = pPSysClass->seed ^ (pPSysClass->seed >> 10);
    number &= 0xFFFF;

    return min + (max - min) * (number / 65535.0f);
}
