// vpt.c -- the lights and signs along the track that always face the camera

#include "common.h"
#include "maths/inc/vecmat.h"

sVptClass gVptVar;

/*
================
VptInstancesTerm
================
*/
void VptInstancesTerm(sVptInstanceHeader *pRes)
{
    sVptClass *pVptVar = &gVptVar;
    s32 ct;

    for (ct = 0; ct < pVptVar->numLists; ct++) {
        MemDEBUGBlockFree((memHandle *) &pVptVar->vptList[ct], __FILE__, 283);
        pVptVar->vptList[ct].pUVs = NULL;
        pVptVar->vptList[ct].pRGBAs = NULL;
        pVptVar->vptList[ct].pXYZs = NULL;
        pVptVar->vptList[ct].ppInstances = NULL;
        pVptVar->vptList[ct].pTime = NULL;
        pVptVar->vptList[ct].pState = NULL;
        pVptVar->vptList[ct].pColour = NULL;
        pVptVar->numTextures[ct] = 0;
    }
    pVptVar->numLists = 0;
}

/*
================
VptRenderAll
================
*/
void VptRenderAll(void)
{
    sVptClass *pVptVar = &gVptVar;
    sVpt *pVpt = NULL;
    sVptInstance *pVptInstance;
    sVptInstance **ppVptInstance;
    sVec3 *pXYZs;
    s32 *pRGBAs;
    s32 *pState;
    s32 *pColour;
    sVec3 vector;
    sVec2 originOffset = { 2.0f, 2.0f };
    s32 ct;
    s32 ct2;
    sMat43 viewMat;

    if (pVptVar->numLists == 0) {
        return;
    }

    XMatrixMode(X_VIEW);
    XGetMatrix43(&viewMat);
    XPushMatrix();
    XLoadIdentity();

    XAlphaFunc(X_COMP_ALWAYS, 2);

    XDisable(X_LIGHTING);
    XDepthMask(0);
    XDisable(X_CULL_FACE);

    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_BLEND);

    XEnable(X_CLIPPING);

    for (ct = 0; ct < pVptVar->numLists; ct++) {
        ppVptInstance = pVptVar->vptList[ct].ppInstances;
        pVptInstance = *ppVptInstance;
        pState = pVptVar->vptList[ct].pState;
        pColour = (s32 *) pVptVar->vptList[ct].pColour;

        XSetTexture(0, pVptInstance->pXTX);

        pXYZs = pVptVar->vptList[ct].pXYZs;
        pRGBAs = (s32 *) pVptVar->vptList[ct].pRGBAs;

        for (ct2 = 0; ct2 < pVptVar->numTextures[ct]; ct2++) {
            if (*pState == 0) {
                ppVptInstance++;
                pVptInstance = *ppVptInstance;
                pState++;
                pColour++;

                pXYZs += 4;

                *pRGBAs++ = 0;
                *pRGBAs++ = 0;
                *pRGBAs++ = 0;
                *pRGBAs++ = 0;
            } else {
                Vec3_MulMat43(&vector, (sVec3 *) pVptInstance, &viewMat);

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

                *pRGBAs++ = *pColour;
                *pRGBAs++ = *pColour;
                *pRGBAs++ = *pColour;
                *pRGBAs++ = *pColour;

                ppVptInstance++;
                pVptInstance = *ppVptInstance;
                pState++;
                pColour++;
            }
        }

        XVertexPointer((f32 *) pVptVar->vptList[ct].pXYZs, 12);
        XColorPointer((u8 *) pVptVar->vptList[ct].pRGBAs, 4);
        XTexCoordPointer(0, (f32 *) pVptVar->vptList[ct].pUVs, 8);
        XEdgeFlagPointer(pVptVar->vptList[ct].pEdges, 1);

        XDrawArrays(X_TRIANGLE_STRIP, 0, pVptVar->numTextures[ct] * 4);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
        XEdgeFlagPointer(NULL, 0);
    }

    XEnable(X_CULL_FACE);
    XDepthMask(1);

    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
VptControlAll
================
*/
void VptControlAll(f32 time)
{
    sVptClass *pVptVar = &gVptVar;
    sVpt *pVpt = NULL;
    sVptInstance *pVptInstance;
    sVptInstance **ppVptInstance;
    f32 *pTime;
    s32 *pState;
    s32 *pColour;
    s32 ct;
    s32 ct2;

    if (time > pVptVar->sequenceTime) {
        pVptVar->sequenceTime = time + 200.0f;

        for (ct = 0; pVptVar->numSequences > ct; ct++) {
            pVptVar->sequenceCurrent[ct]++;

            if (pVptVar->sequenceCurrent[ct] >= pVptVar->sequenceNumber[ct]) {
                pVptVar->sequenceCurrent[ct] = 0;
            }
        }
    }

    for (ct = 0; ct < pVptVar->numLists; ct++) {
        ppVptInstance = pVptVar->vptList[ct].ppInstances;
        pVptInstance = *ppVptInstance;
        pTime = pVptVar->vptList[ct].pTime;
        pState = pVptVar->vptList[ct].pState;
        pColour = (s32 *) pVptVar->vptList[ct].pColour;

        for (ct2 = 0; ct2 < pVptVar->numTextures[ct]; ct2++) {
            if (pVptInstance->type == 1) {
                if (time > *pTime) {
                    if (*pState == 1) {
                        *pState = 0;
                    } else {
                        *pState = 1;
                    }
                    *pTime = time + 500.0f;
                }
            }

            if (pVptInstance->type == 3) {
                if (*pState == 2) {
                    if (time > *pTime) {
                        *pState = 3;
                        *pTime += 250.0f;
                    } else {
                        f32 timeDiff;
                        f32 colDiff;
                        u8 r;
                        u8 g;
                        u8 b;

                        timeDiff = 750.0f - (*pTime - time);
                        colDiff = timeDiff / 750.0f;
                        r = (pVptInstance->r * colDiff);
                        g = (pVptInstance->g * colDiff);
                        b = (pVptInstance->b * colDiff);

                        *pColour = r + (g << 8) + (b << 16) - 0x1000000;
                    }
                } else {
                    if (*pState == 3) {
                        if (time > *pTime) {
                            *pState = 2;
                            *pTime += 750.0f;
                        } else {
                            f32 timeDiff;
                            f32 colDiff;
                            u8 r;
                            u8 g;
                            u8 b;

                            timeDiff = *pTime - time;
                            colDiff = timeDiff / 250.0f;
                            r = (pVptInstance->r * colDiff);
                            g = (pVptInstance->g * colDiff);
                            b = (pVptInstance->b * colDiff);

                            *pColour = r + (g << 8) + (b << 16) - 0x1000000;
                        }
                    }
                }
            }

            if (pVptInstance->type == 2) {
                if (pVptVar->sequenceCurrent[pVptInstance->sequenceNumber] == pVptInstance->sequenceElement) {
                    *pState = 1;
                } else {
                    *pState = 0;
                }
            }

            ppVptInstance++;
            pVptInstance = *ppVptInstance;

            pTime++;
            pState++;
            pColour++;
        }
    }
}
