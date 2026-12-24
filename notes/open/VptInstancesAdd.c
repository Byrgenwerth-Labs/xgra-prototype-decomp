// VptInstancesAdd.c -- open. It belongs in XG4/CODE/MAIN/src/vpt.c
//
// Differs: 4 of 732 instructions. pColour++ at line 250 goes through the pointer's address (addiu v0,fp,80; lw v1,0(v0)); here it is loaded directly.
// Tried: *pColour++ in the statement before; ++, += 1, a cast on the left side (u32 *, int, char *), *&pColour. All give the direct load.

#include "common.h"
#include "maths/inc/vecmat.h"

/*
================
VptInstancesAdd
================
*/
void VptInstancesAdd(sVptInstanceHeader *pRes)
{
    sVptClass *pVptVar = &gVptVar;
    sVpt *pVpt = NULL;
    sVptInstance *pInstance;
    sXTexture *pXTXCurrent[5];
    s32 currentList;
    s32 texturesTotal;
    s32 ct;
    s32 ct2;
    u8 *pEdges;
    sVec2 *pUVs;
    f32 *pTime;
    s32 *pState;
    s32 *pColour;
    sVptInstance **ppVptInstance;

    currentList = 0;
    texturesTotal = 0;

    if (!pRes) {
        pVptVar->numLists = 0;
    } else {
        pInstance = &pRes->instances;

        UASSERT(117, pInstance);
        pXTXCurrent[0] = pInstance->pXTX;
        pXTXCurrent[1] = NULL;
        pXTXCurrent[2] = NULL;
        pXTXCurrent[3] = NULL;
        pXTXCurrent[4] = NULL;

        pVptVar->numLists = 1;

        for (ct2 = 0; ct2 < 12; ct2++) {
            pVptVar->sequenceNumber[ct2] = 0;
            pVptVar->sequenceCurrent[ct2] = 0;
        }
        pVptVar->sequenceTime = 200.0f;
        pVptVar->numSequences = 0;

        for (ct2 = 0; ct2 < 4; ct2++) {
            for (ct = 0; ct < pRes->num; ct++) {
                if (pXTXCurrent[currentList] == pInstance->pXTX) {
                    pVptVar->numTextures[currentList]++;
                    texturesTotal++;
                } else {
                    if (!pXTXCurrent[currentList + 1]) {
                        if (pInstance->pXTX == pXTXCurrent[0] || pInstance->pXTX == pXTXCurrent[1]
                                || pInstance->pXTX == pXTXCurrent[2] || pInstance->pXTX == pXTXCurrent[3]) {
                            // nothing under this test in the release
                        } else {
                            pXTXCurrent[currentList + 1] = pInstance->pXTX;
                            pVptVar->numLists++;

                            UASSERT(162, pVptVar->numLists <= VPT_MAX_TEXTURES);
                        }
                    }
                }

                if (pInstance->type == 2) {
                    if ((unsigned int) pInstance->sequenceElement >= pVptVar->sequenceNumber[pInstance->sequenceNumber]) {
                        pVptVar->sequenceNumber[pInstance->sequenceNumber] = pInstance->sequenceElement + 1;
                    }

                    if ((unsigned int) pInstance->sequenceNumber >= pVptVar->numSequences) {
                        pVptVar->numSequences++;
                        UASSERT(179, pVptVar->numSequences < VPT_SEQUENCES_MAX);
                    }
                }

                pInstance++;
            }
            currentList++;
            pInstance = &pRes->instances;

            UASSERT(188, texturesTotal <= pRes->num);

            if (texturesTotal == pRes->num) {
                break;
            }
        }

        for (ct = 0; ct < pVptVar->numLists; ct++) {
            MemDEBUGBlockAllocLo((memHandle *) &pVptVar->vptList[ct], pVptVar->numTextures[ct] * 116,
                    __FILE__, 200);

            UASSERT(202, pVptVar->vptList[ct].pEdges);

            pVptVar->vptList[ct].pUVs = (sVec2 *) &pVptVar->vptList[ct].pEdges[pVptVar->numTextures[ct] * 4];
            pVptVar->vptList[ct].pRGBAs = (u32 *) &pVptVar->vptList[ct].pUVs[pVptVar->numTextures[ct] * 4];
            pVptVar->vptList[ct].pXYZs = (sVec3 *) &pVptVar->vptList[ct].pRGBAs[pVptVar->numTextures[ct] * 4];
            pVptVar->vptList[ct].ppInstances =
                    (sVptInstance **) &pVptVar->vptList[ct].pXYZs[pVptVar->numTextures[ct] * 4];
            pVptVar->vptList[ct].pTime = (f32 *) &pVptVar->vptList[ct].ppInstances[pVptVar->numTextures[ct]];
            pVptVar->vptList[ct].pState = (s32 *) &pVptVar->vptList[ct].pTime[pVptVar->numTextures[ct]];
            pVptVar->vptList[ct].pColour = (u32 *) &pVptVar->vptList[ct].pState[pVptVar->numTextures[ct]];

            pEdges = (u8 *) pVptVar->vptList[ct].pEdges;
            pUVs = pVptVar->vptList[ct].pUVs;
            pTime = pVptVar->vptList[ct].pTime;
            pState = pVptVar->vptList[ct].pState;
            pColour = (s32 *) pVptVar->vptList[ct].pColour;
            ppVptInstance = pVptVar->vptList[ct].ppInstances;
            for (ct2 = 0; ct2 < pVptVar->numTextures[ct]; ct2++) {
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

            pInstance = &pRes->instances;

            for (ct2 = 0; ct2 < pRes->num; ct2++) {
                if (pXTXCurrent[ct] == pInstance->pXTX) {
                    *ppVptInstance = pInstance;
                    ppVptInstance++;

                    *pColour = pInstance->r + (pInstance->g << 8) + (pInstance->b << 16) - 0x1000000;
                    pColour++;
                    *pState = 0;
                    *pTime = 0.0f;
                    if (pInstance->type == 0) {
                        *pState = 1;
                    }
                    if (pInstance->type == 3) {
                        *pState = 2;
                        *pTime = 750.0f;
                    }
                    pState++;
                    pTime++;
                }

                pInstance++;
            }
        }
    }
}
