// ParticleSystemRenderGeneric.c -- open. It belongs in Libraries/Particle/src/particle.c
//
// Differs: 26 of 1343 instructions: the frame is 16 bytes larger, and tileOffset lies 16 bytes higher (it does not share the place of diffPos). Everything else is the same.
// Tried: the blocks of the debug info as they are. Probably a temporary that no variable shows, as in ParticleSystemUpdateGeneric.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"

/*
================
ParticleSystemRenderGeneric
================
*/
static void ParticleSystemRenderGeneric(sParticleSystem *pSystem, sMat43 *pViewMat)
{
    sParticleSystemClass *pPSysClass = &gPSysClass;
    sParticleSystemDesc *pDesc;
    s32 i;
    s32 done;
    sVec3 vector;
    sVec3 *pXYZ;
    u32 *pRGBA;
    sVec2 *pUVs;
    sVec2 *pBlendUVs;
    sVec2 *pBlendUVs2;
    sParticle *pParticle;
    s32 angle;
    f32 sd;
    f32 cd;
    sVec3 velocity;
    sVec2 originOffset;
    sMat33 rotMat;
    s32 pointOptimise;
    s32 scaled;
    s32 ct;
    s32 iterations;
    s32 disconEnd;
    s32 disconStart;

    done = 0;

    pXYZ = pSystem->pXYZs;
    pRGBA = pSystem->pRGBAs;
    pUVs = pSystem->pUVs;
    pBlendUVs = pSystem->pUVs;

    pointOptimise = 0;
    scaled = 0;

    iterations = 1;
    disconEnd = -1;
    disconStart = 0;

    if (pSystem->numberAlive <= 0) {
        return;
    }
    pDesc = pSystem->pDesc;

    pBlendUVs = &pBlendUVs[pDesc->maxParticles * 8];
    pBlendUVs2 = pBlendUVs;

    if (pDesc->pScaleWidthRamp || pDesc->pScaleHeightRamp || pSystem->widthTexMod) {
        scaled = 1;
    }

    XDisable(X_LIGHTING);
    XEnable(X_CLIPPING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);
    XBlendFunc(0, pDesc->blendFunc);

    XSetTexture(0, pDesc->pTexture);

    XEnable(X_TEXTURE_PASS_0);

    if (pDesc->animFlags & 1) {
        XEnable(X_TEXTURE_PASS_1);
        XBlendFunc(1, X_BLEND_DSTALPHACHANNEL);
        XSetTexture(1, pDesc->pTexture);
    }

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

                Vec3_Copy(&pParticle->oldWorldPosition, &pParticle->worldPosition);

                if (pSystem->moveWithEmitter == 1) {
                    Vec3_Add(&vector, &pParticle->position, pSystem->emitterData.pPos);
                    Vec3_Copy(&pParticle->worldPosition, &vector);
                    Vec3_MulMat43(&vector, &vector, pViewMat);
                } else {
                    if (pSystem->moveWithEmitter == 3) {
                        f32 scaleFac =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pFollowEmitterRamp, 8);
                        sVec3 diffPos;

                        Vec3_ScaleCopy(&diffPos, &pSystem->emitterDiff, scaleFac);

                        Vec3_Add(&pParticle->basePos, &pParticle->basePos, &diffPos);

                        Vec3_Add(&vector, &pParticle->position, &pParticle->basePos);

                        Vec3_Add(&vector, &vector, &diffPos);

                        Vec3_Copy(&pParticle->worldPosition, &vector);
                        Vec3_MulMat43(&vector, &vector, pViewMat);
                    } else {
                        if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA) {
                            Vec3_MulMat(&vector, &pParticle->position, pPSysClass->pCameraMat);
                            Vec3_Add(&vector, &vector, pPSysClass->pCameraPos);

                            Vec3_Copy(&pParticle->worldPosition, &vector);
                            Vec3_MulMat43(&vector, &vector, pViewMat);
                        } else {
                            if (pDesc->emitterType == PARTICLE_SYSTEM_EMITTER_CAMERA_WORLD) {
                                Vec3_MulMat(&vector, &pParticle->position, pPSysClass->pCameraMat);
                                Vec3_Add(&vector, &vector, pPSysClass->pCameraPos);

                                vector.y = pParticle->position.y + pPSysClass->pCameraPos->y;

                                Vec3_Copy(&pParticle->worldPosition, &vector);
                                Vec3_MulMat43(&vector, &vector, pViewMat);
                            } else {
                                Vec3_Copy(&pParticle->worldPosition, &vector);
                                Vec3_MulMat43(&vector, &pParticle->position, pViewMat);
                            }
                        }
                    }
                }
                ParticleSystemUpdateExtents(pSystem, &vector);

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
                    UASSERT(3431, angle >= 0 && angle < 1024);
                    sd = pPSysClass->rotateTable[angle].x;
                    cd = pPSysClass->rotateTable[angle].y;

                    if (scaled) {
                        pXYZ->x = pParticle->size * cd * pParticle->scaleWidth * pSystem->widthTexMod + vector.x
                                + -pParticle->size * pParticle->scaleHeight * -sd * pSystem->heightTexMod;
                        pXYZ->y = pParticle->size * sd * pParticle->scaleWidth * pSystem->widthTexMod + vector.y
                                + -pParticle->size * cd * pParticle->scaleHeight * pSystem->heightTexMod;
                        pXYZ->z = vector.z;
                        pXYZ++;
                        pXYZ->x = -pParticle->size * cd * pParticle->scaleWidth * pSystem->widthTexMod + vector.x
                                + -pParticle->size * pParticle->scaleHeight * -sd * pSystem->heightTexMod;
                        pXYZ->y = -pParticle->size * sd * pParticle->scaleWidth * pSystem->widthTexMod + vector.y
                                + -pParticle->size * cd * pParticle->scaleHeight * pSystem->heightTexMod;
                        pXYZ->z = vector.z;
                        pXYZ++;
                        pXYZ->x = pParticle->size * cd * pParticle->scaleWidth * pSystem->widthTexMod + vector.x
                                + pParticle->size * pParticle->scaleHeight * -sd * pSystem->heightTexMod;
                        pXYZ->y = pParticle->size * sd * pParticle->scaleWidth * pSystem->widthTexMod + vector.y
                                + pParticle->size * cd * pParticle->scaleHeight * pSystem->heightTexMod;
                        pXYZ->z = vector.z;
                        pXYZ++;
                        pXYZ->x = -pParticle->size * cd * pParticle->scaleWidth * pSystem->widthTexMod + vector.x
                                + pParticle->size * pParticle->scaleHeight * -sd * pSystem->heightTexMod;
                        pXYZ->y = -pParticle->size * sd * pParticle->scaleWidth * pSystem->widthTexMod + vector.y
                                + pParticle->size * cd * pParticle->scaleHeight * pSystem->heightTexMod;
                        pXYZ->z = vector.z;
                        pXYZ++;
                    } else {
                        originOffset.x = pParticle->size * cd + pParticle->size * -sd;
                        originOffset.y = pParticle->size * sd + pParticle->size * cd;

                        originOffset.x *= gwidthMod;
                        originOffset.y *= gheightMod;
                    }
                }

                if (scaled == 0) {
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
                }

                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;
                *pRGBA++ = pParticle->colour;

                if (pDesc->genericType == 6) {
                    s32 tileTemp;
                    sVec2 tileOffset;

                    tileTemp = pParticle->animFrameNum / pSystem->animSubDiv;
                    tileOffset.y = 1.0f - pSystem->animSubStep - pSystem->animSubStep * tileTemp;
                    tileTemp = pParticle->animFrameNum % pSystem->animSubDiv;
                    tileOffset.x = pSystem->animSubStep * tileTemp;

                    pUVs->x = tileOffset.x;
                    pUVs->y = tileOffset.y;
                    pUVs++;

                    pUVs->x = tileOffset.x + pSystem->animSubStep;
                    pUVs->y = tileOffset.y;
                    pUVs++;

                    pUVs->x = tileOffset.x;
                    pUVs->y = tileOffset.y + pSystem->animSubStep;
                    pUVs++;

                    pUVs->x = tileOffset.x + pSystem->animSubStep;
                    pUVs->y = tileOffset.y + pSystem->animSubStep;
                    pUVs++;

                    if (pDesc->animFlags & 1) {
                        tileTemp = pParticle->animFrameNumPrev / pSystem->animSubDiv;
                        tileOffset.y = 1.0f - pSystem->animSubStep - pSystem->animSubStep * tileTemp;
                        tileTemp = pParticle->animFrameNumPrev % pSystem->animSubDiv;
                        tileOffset.x = pSystem->animSubStep * tileTemp;

                        pBlendUVs->x = tileOffset.x;
                        pBlendUVs->y = tileOffset.y;
                        pBlendUVs++;

                        pBlendUVs->x = tileOffset.x + pSystem->animSubStep;
                        pBlendUVs->y = tileOffset.y;
                        pBlendUVs++;

                        pBlendUVs->x = tileOffset.x;
                        pBlendUVs->y = tileOffset.y + pSystem->animSubStep;
                        pBlendUVs++;

                        pBlendUVs->x = tileOffset.x + pSystem->animSubStep;
                        pBlendUVs->y = tileOffset.y + pSystem->animSubStep;
                        pBlendUVs++;
                    }
                }

                done++;
            }
        }

        disconEnd = disconStart;
        disconStart = 0;
    }

    if (ParticleSystemTestExtents(pSystem)) {
        XVertexPointer((f32 *) pSystem->pXYZs, 12);
        XColorPointer((u8 *) pSystem->pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pSystem->pUVs, 8);
        XEdgeFlagPointer(pSystem->pEdges, 1);

        if (pDesc->animFlags & 1) {
            XTexCoordPointer(1, (f32 *) pBlendUVs2, 8);
        }

        if (pSystem->render) {
            XDrawArrays(X_TRIANGLE_STRIP, 0, done * 4);
        }

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        if (pDesc->animFlags & 1) {
            XTexCoordPointer(1, NULL, 0);
        }
        XEdgeFlagPointer(NULL, 0);
    }

    XDepthMask(1);
    XDisable(X_CLIPPING);
    XDisable(X_BLEND);

    if (pDesc->animFlags & 1) {
        XDisable(X_TEXTURE_PASS_1);
        XDisable(X_TEXTURE_PASS_0);
    }
}
