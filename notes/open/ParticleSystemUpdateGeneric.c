// ParticleSystemUpdateGeneric.c -- open. It belongs in Libraries/Particle/src/particle.c
//
// Differs: 16 of 1544 instructions: the frame is 16 bytes larger, and newLc lies 16 bytes higher. Everything else is the same.
// Tried: newLc in the block before and in this one. Probably a temporary that no variable of the debug info shows, as in ParticleSystemRenderGeneric.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"

/*
================
ParticleSystemUpdateGeneric
================
*/
static void ParticleSystemUpdateGeneric(sParticleSystem *pSystem, f32 timeDelta)
{
    sParticleSystemDesc *pDesc;
    sParticle *pParticle;
    s32 i;
    s32 done;
    sVec3 velocity;
    sVec3 force;
    s32 particles;
    f32 maxTime;
    f32 resistance;
    sVec4 colour;
    s32 numAlive;
    sParticleChildDesc *pChildDesc;
    s32 spawnNow;
    s32 spawnNum;
    s32 finishedEmitting;
    sVec3 force2;
    sMat33 rotMat;
    sVec3 pOff;
    sMat33 invRotMat;

    pChildDesc = NULL;
    spawnNow = 0;
    spawnNum = 0;
    finishedEmitting = 0;

    pDesc = pSystem->pDesc;

    pSystem->timeSinceStart += timeDelta;

    if (pSystem->emitTime < 0.0f) {
        maxTime = pSystem->timeSinceStart;
    } else {
        if (pSystem->timeSinceStart < pSystem->emitTime) {
            maxTime = pSystem->timeSinceStart;
        } else {
            finishedEmitting = 1;
            maxTime = pSystem->emitTime;
        }
    }

    if (pDesc->totalParticles) {
        if (pSystem->particlesSinceStart >= pDesc->totalParticles) {
            finishedEmitting = 1;
            pSystem->alive = 2;
        }
    }

    if (finishedEmitting == 0) {
        if (pDesc->moveWithEmitter == 4) {
            if (pSystem->pEmitterData) {
                ParticleSystemInitGeneric(pSystem, 1);
                pSystem->lastEmitted = timeDelta;
                pSystem->pEmitterData = NULL;
            }
        } else {
            if (pSystem->emitterRate >= 0.0f) {
                particles = (int) ((pSystem->timeSinceStart - pSystem->timeLastEmitted) * pSystem->emitterRate);

                if (particles > 0) {
                    ParticleSystemInitGeneric(pSystem, particles);
                }
            } else {
                if (pSystem->lastEmitted > ABS(pSystem->emitterRate)) {
                    ParticleSystemInitGeneric(pSystem, 1);
                    pSystem->lastEmitted = 0.0f;
                }
                pSystem->lastEmitted += timeDelta;
            }
        }
    }

    if (pSystem->moveWithEmitter == 1 || pSystem->moveWithEmitter == 3 || pSystem->moveWithEmitter == 4) {
        ParticleSystemUpdateEmitterPosition(pSystem, pSystem->emitterData.pPos);
    }

    if (pDesc->clampToNormal != 0.0f) {
        ParticleSystemBuildMat(&rotMat, &pSystem->normalOld);

        Mat33_CopyTransp(&invRotMat, &rotMat);
    }

    Vec3_Copy(&force, &pSystem->force);
    ParticleSystemWiggleCalc(&pSystem->forceWiggle, pDesc->forceWiggleRate, pDesc->forceWiggleSize, &force, NULL,
            timeDelta);
    Vec3_Scale(&force, timeDelta);

    if (ParticleSystemWiggleCalc(&pSystem->emitterWiggle, pDesc->emitterWiggleRate, pDesc->emitterWiggleSize,
            &pSystem->normal, pSystem, timeDelta)) {
        ParticleSystemBuildMat(&pSystem->mat, &pSystem->normal);
    }

    numAlive = pSystem->numberAlive;

    if (numAlive == 0 && pSystem->alive == 2) {
        ParticleSystemRemove(pSystem->uniqueId, 1);
    } else {
        i = 0;
        for (done = 0; i < pSystem->maxParticles && done < numAlive; i++) {
            pParticle = &pSystem->pParticles[i];

            if (pParticle->alive) {
                if (pDesc->genericType == 6) {
                    pParticle->animFrameTime += timeDelta;
                    if (pParticle->animFrameTime > pSystem->animFrameRate) {
                        pParticle->animFrameTime = 0.0f;
                        pParticle->animFrameNumPrev = pParticle->animFrameNum;

                        if (pDesc->animFlags & 4) {
                            pParticle->animFrameNum--;
                            if (pParticle->animFrameNum < 0) {
                                pParticle->animFrameNum = pDesc->animFrames - 1;
                            }
                        }
                        if (pDesc->animFlags & 2) {
                            pParticle->animFrameNum++;
                            if (pParticle->animFrameNum >= pDesc->animFrames) {
                                pParticle->animFrameNum = 0;
                            }
                        }
                        if (pDesc->animFlags & 8) {
                            pParticle->animFrameNum = (int) ParticleSystemRandom(0.0f, pDesc->animFrames - 1.0f);
                        }
                    }
                }

                if (pDesc->clampToNormal != 0.0f) {
                    Vec3_MulMat(&pOff, &pParticle->position, &invRotMat);

                    Vec3_MulMat(&pParticle->position, &pOff, &pSystem->mat);

                    Vec3_MulMat(&pOff, &pParticle->velocity, &invRotMat);
                    Vec3_MulMat(&pParticle->velocity, &pOff, &pSystem->mat);
                }

                if (!(pSystem->suspendFlags & 1)) {
                    if (pSystem->suspendFlags & 4) {
                        pParticle->energy -= timeDelta * pSystem->suspendLifepoint;
                    } else {
                        pParticle->energy -= timeDelta;
                    }

                    pParticle->lifePoint = 1.0f - pParticle->energy / pParticle->initialEnergy;
                }

                if (pSystem->suspendFlags & 2) {
                    pParticle->lifePoint = 1.0f - pParticle->lifePoint;
                }

                if (pDesc->pseudoCollision != 0.0f) {
                    if (pParticle->lifePoint > pDesc->pseudoCollision && pParticle->misc) {
                        f32 sd;
                        f32 cd;
                        f32 len;
                        s32 ran;

                        ran = (int) ParticleSystemRandom(0.0f, 1023.0f);
                        sd = -gPSysClass.rotateTable[ran].y;
                        cd = gPSysClass.rotateTable[ran].x;

                        len = Vec3_Len(&pParticle->velocity);

                        if (len != 0.0f) {
                            Vec3_NormCopy(&pParticle->normal, &pParticle->velocity);
                            ParticleSystemBuildMat(&pParticle->mat, &pParticle->normal);

                            pParticle->velocity.x = sd * len;
                            pParticle->velocity.z = -(len * pDesc->elasticity);
                            pParticle->velocity.y = cd * len;

                            Vec3_MulMat(&pParticle->velocity, &pParticle->velocity, &pParticle->mat);
                        }

                        pParticle->misc = 0;
                    }
                }

                if (pParticle->energy < 0.0f) {
                    ParticleChildRemove(pSystem, pParticle);

                    ParticleSystemParticleFree(pSystem, pParticle);
                } else {
                    if (pParticle->localForceType == 2) {
                        f32 sd;
                        f32 cd;
                        sVec3 normVel;
                        sMat33 matt;

                        pParticle->localForce.y =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pLocalForceRamp, 6);

                        Vec3_Sub(&pParticle->position, &pParticle->position, &pParticle->offsetPos);

                        sd = -gPSysClass.rotateTable[(int) pParticle->localForce.x].y;
                        cd = gPSysClass.rotateTable[(int) pParticle->localForce.x].x;

                        pParticle->localForce.x += pDesc->localForceMisc;

                        if (pParticle->localForce.x > 1023.0f) {
                            pParticle->localForce.x -= 1024.0f;
                        }
                        if (pParticle->localForce.x < 0.0f) {
                            pParticle->localForce.x += 1024.0f;
                        }

                        Vec3_NormCopy(&normVel, &pParticle->velocity);
                        ParticleSystemBuildMat(&matt, &normVel);

                        normVel.x = cd * pParticle->localForce.y;
                        normVel.y = sd * pParticle->localForce.y;
                        normVel.z = 0.0f;

                        Vec3_MulMat(&normVel, &normVel, &matt);
                        Vec3_Copy(&pParticle->offsetPos, &normVel);
                        Vec3_Add(&pParticle->position, &pParticle->position, &pParticle->offsetPos);
                    } else {
                        if (pParticle->localForceType == 3) {
                            sVec3 normVel;
                            sVec3 localForce;
                            sMat33 matt;

                            localForce.x =
                                    ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pLocalForceRamp, 6);
                            localForce.y = 0.0f;
                            localForce.z = 0.0f;

                            Vec3_NormCopy(&normVel, &pParticle->velocity);
                            ParticleSystemBuildMat(&matt, &normVel);

                            Vec3_MulMat(&localForce, &localForce, &matt);
                            Vec3_Add(&pParticle->velocity, &pParticle->velocity, &localForce);
                        } else {
                            if (pParticle->localForceType == 1 || pParticle->localForceType == 4) {
                                sVec3 newForce;

                                Vec3_Copy(&newForce, &pParticle->localForce);
                                Vec3_Scale(&newForce,
                                        ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pLocalForceRamp,
                                        6));

                                Vec3_Add(&pParticle->velocity, &pParticle->velocity, &pParticle->localForce);
                            }
                        }
                    }
                    if (pParticle->pEmitterData) {
                        Vec3_Copy(&pParticle->position, pParticle->pEmitterData->pPos);
                    }

                    Vec3_Copy(&pParticle->oldPosition, &pParticle->position);
                    Vec3_Copy(&velocity, &pParticle->velocity);

                    if (pDesc->pVelocityRamp) {
                        Vec3_Scale(&velocity, ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pVelocityRamp,
                                7));
                        Vec3_Scale(&velocity, pSystem->velocityRampScale);
                    }

                    if (pSystem->suspendVelocity != 0.0f) {
                        velocity.x *= 1.0f - pSystem->suspendVelocity;
                        velocity.y *= 1.0f - pSystem->suspendVelocity;
                        velocity.z *= 1.0f - pSystem->suspendVelocity;
                    }

                    Vec3_Scale(&velocity, timeDelta);
                    Vec3_Add(&pParticle->position, &pParticle->oldPosition, &velocity);

                    if (pParticle->pEmitterData) {
                        Vec3_Copy(&pParticle->position, pParticle->pEmitterData->pPos);
                    }

                    resistance = pDesc->resistance;
                    resistance *= timeDelta;
                    resistance = 1.0f - resistance;
                    Vec3_Scale(&pParticle->velocity, resistance);

                    Vec3_Add(&pParticle->velocity, &pParticle->velocity, &force);

                    if (pDesc->pForce2Ramp) {
                        Vec3_Copy(&force2, &pSystem->force2);
                        Vec3_Scale(&force2, ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pForce2Ramp,
                                5));
                        Vec3_Add(&pParticle->velocity, &pParticle->velocity, &force2);
                    }

                    pParticle->size = ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pSizeRamp, 2);
                    pParticle->size *= pParticle->initialSize;

                    if (pDesc->genericType == 6) {
                        pParticle->size /= pSystem->animSubDiv;
                    }
                    pParticle->size *= pParticle->sizeScale;

                    if (pDesc->pScaleWidthRamp) {
                        pParticle->scaleWidth =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pScaleWidthRamp, 2);
                    }
                    if (pDesc->pScaleHeightRamp) {
                        pParticle->scaleHeight =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pScaleHeightRamp, 2);
                    }

                    ParticleSystemGetRampColour(pParticle->lifePoint, pDesc->pColourRamp, &colour);

                    if (pDesc->localColours != 0.0f && pDesc->genericType != 5) {
                        pParticle->localColourTime += timeDelta;
                        if (pParticle->localColourTime > pDesc->localColoursTime) {
                            sVec3 newLc;
                            f32 steps;

                            pParticle->localColourTime -= pDesc->localColoursTime;
                            newLc.x = ParticleSystemRandom(pDesc->localColours, 255.0f);
                            newLc.y = ParticleSystemRandom(pDesc->localColours, 255.0f);
                            newLc.z = ParticleSystemRandom(pDesc->localColours, 255.0f);

                            Vec3_Sub(&pParticle->localColourMod, &newLc, &pParticle->localColour);

                            steps = (pDesc->localColoursTime - pParticle->localColourTime) / timeDelta;

                            pParticle->localColourMod.x /= steps;
                            pParticle->localColourMod.y /= steps;
                            pParticle->localColourMod.z /= steps;
                        }

                        if (pDesc->localColours > 0.0f) {
                            Vec3_Add(&pParticle->localColour, &pParticle->localColour, &pParticle->localColourMod);

                            if (pParticle->localColour.x > 255.0f) {
                                pParticle->localColour.x = 255.0f;
                            }
                            if (pParticle->localColour.y > 255.0f) {
                                pParticle->localColour.y = 255.0f;
                            }
                            if (pParticle->localColour.z > 255.0f) {
                                pParticle->localColour.z = 255.0f;
                            }
                            if (pParticle->localColour.x < 0.0f) {
                                pParticle->localColour.x = 0.0f;
                            }
                            if (pParticle->localColour.y < 0.0f) {
                                pParticle->localColour.y = 0.0f;
                            }
                            if (pParticle->localColour.z < 0.0f) {
                                pParticle->localColour.z = 0.0f;
                            }

                            colour.x *= pParticle->localColour.x / 255.0f;
                            colour.y *= pParticle->localColour.y / 255.0f;
                            colour.z *= pParticle->localColour.z / 255.0f;
                        } else {
                            colour.x *= pParticle->localColour.x / 255.0f;
                            colour.y *= pParticle->localColour.x / 255.0f;
                            colour.z *= pParticle->localColour.x / 255.0f;
                        }
                    }

                    if (pDesc->pColourIndex) {
                        colour.x *= pParticle->colourIndexMod;
                        colour.y *= pParticle->colourIndexMod;
                        colour.z *= pParticle->colourIndexMod;
                    }

                    if (pDesc->blendFunc == X_BLEND_ADDITIVE || pDesc->blendFunc == X_BLEND_SUBTRACTIVE
                            || pDesc->blendFunc == X_BLEND_DSTALPHACHANNEL) {
                        f32 alpha = colour.w * 255.0f;

                        pParticle->colour = (unsigned int) (colour.x * alpha)
                                | ((unsigned int) (colour.y * alpha) << 8)
                                | ((unsigned int) (colour.z * alpha) << 16) | ((unsigned int) alpha << 24);
                    } else {
                        pParticle->colour = (unsigned int) (colour.x * 255.0f)
                                | ((unsigned int) (colour.y * 255.0f) << 8)
                                | ((unsigned int) (colour.z * 255.0f) << 16)
                                | ((unsigned int) (colour.w * 255.0f) << 24);
                    }

                    if (pDesc->angle == PARTICLE_SYSTEM_ANGLE_ROTATE) {
                        pParticle->rotationSpeed =
                                ParticleSystemGetRampValue(pParticle->lifePoint, pDesc->pRotationSpeedRamp, 3);
                    }

                    pParticle->angle += pParticle->rotationSpeed * timeDelta;
                    if (pParticle->angle >= 1023.0f) {
                        pParticle->angle -= 1023.0f;
                    } else if (pParticle->angle < 0.0f) {
                        pParticle->angle += 1023.0f;
                    }
                    ParticleChildSpawn(pSystem, pParticle);
                }

                done++;
            }
        }

        if (pSystem->moveWithEmitter == 1 || pSystem->moveWithEmitter == 3) {
            Vec3_Sub(&pSystem->emitterDiff, pSystem->emitterData.pPos, pSystem->emitterData.pOldPos);
        }

        if (pSystem->suspendFlags & 2) {
            pSystem->suspendFlags &= ~2;
        }

        if (pSystem->emitTime >= 0.0f) {
            if (pSystem->numberAlive <= 0 && pSystem->timeSinceStart > pSystem->emitTime) {
                pSystem->alive = 0;
            }
        }
    }
}
