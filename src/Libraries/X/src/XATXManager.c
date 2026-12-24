// XATXManager.c -- animated textures: which picture of one is shown now

#include "common.h"
#include "maths/inc/vecmat.h"

u32 gDebugATXDelay = 100;

/*
================
ATXManager_CheckXTX
================
*/
sXTexture *ATXManager_CheckXTX(sXTexture *pTex)
{
    u32 *pTemp = NULL;

    if (!pTex) {
        return NULL;
    }

    pTemp = (u32 *) pTex;
    if (*pTemp == 0xF1D06110) {
        pTex = ATXManager_UpdateATX((sATX *) pTex);
    } else {
        if (*pTemp == 0x7A9ACD10) {
            pTex = ATXManager_UpdateDTX((sDTX *) pTex);
        }
    }

    return pTex;
}

/*
================
ATXManager_UpdateDTX
================
*/
sXTexture *ATXManager_UpdateDTX(sDTX *pDTX)
{
    UASSERT(121, 1==0);
    return NULL;
}

/*
================
ATXManager_UpdateATX
================
*/
sXTexture *ATXManager_UpdateATX(sATX *pATX)
{
    u64 currtime;    // BUG: never set; the assert below stops before it is used
    sATXManagerClass *pATXMan = &gATXManagerClass;

    UASSERT(138, pATXMan!=NULL);
    UASSERT(139, pATX!=NULL);

    UASSERT(147, 1==0);

    if (pATX->UID == 0) {
        if (currtime > pATX->LastTime + gDebugATXDelay) {
            pATX->LastTime = currtime;
            pATX->CurrentFrame++;
            if (pATX->NumFrames) {
                pATX->CurrentFrame %= pATX->NumFrames;
            } else {
                pATX->CurrentFrame = 0;
            }
        }

        return pATX->ppFrames[pATX->pFrameSeq[pATX->CurrentFrame].FrameIndex];
    } else {
        UASSERT(196, pATX->UID<=MAX_CONTROL_ATXS);
        UASSERT(197, pATXMan->CurrentFrame[pATX->UID]<=pATX->NumFrames);

        if (pATXMan->NumFrames[pATX->UID] == 0) {
            pATXMan->NumFrames[pATX->UID] = pATX->NumFrames;
        }

        return pATX->ppFrames[pATX->pFrameSeq[pATXMan->CurrentFrame[pATX->UID]].FrameIndex];
    }

    return NULL;
}

/*
================
X_ATXInit
================
*/
void X_ATXInit(void)
{
    s32 i = 0;
    sATXManagerClass *pATXMan = &gATXManagerClass;

    UASSERT(229, pATXMan!=NULL);

    for (i = 0; i < 255; i++) {
        pATXMan->CurrentFrame[i] = 0;
        pATXMan->flags[i] = 0;
        pATXMan->LastTime[i] = 0;
        pATXMan->NumFrames[i] = 0;
    }
}

/*
================
X_ATXPlay
================
*/
void X_ATXPlay(s32 UID)
{
    UASSERT(248, UID<=MAX_CONTROL_ATXS);
}

/*
================
X_ATXStop
================
*/
void X_ATXStop(s32 UID)
{
    UASSERT(260, UID<=MAX_CONTROL_ATXS);
}

/*
================
X_ATXSetup
================
*/
void X_ATXSetup(s32 UID, u32 flags)
{
    UASSERT(272, UID<=MAX_CONTROL_ATXS);
}

/*
================
X_ATXSetToFrame
================
*/
void X_ATXSetToFrame(s32 UID, u32 framenum)
{
    sATXManagerClass *pATXMan = &gATXManagerClass;

    UASSERT(289, UID<=MAX_CONTROL_ATXS);
    UASSERT(290, pATXMan!=NULL);

    if (pATXMan->NumFrames[UID]) {
        UASSERT(295, framenum<=pATXMan->NumFrames[UID]);
    }

    pATXMan->CurrentFrame[UID] = framenum;
}

/*
================
X_ATXProcess
================
*/
void X_ATXProcess(u64 time)
{
}
