// worldrender.c -- draws the world: chooses the visible objects and their level of detail, and sorts those with alpha

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "main/inc/xg4camera.h"
#include "utility/inc/utility.h"

s32 ginvisnodes = 0;

s32 gvisnodes = 0;

s32 gparvisnodes = 0;

s32 gendnodeshit = 0;

char *gpWorldRenderStartTypeString = "WorldRenderStart";

char *gpWorldRenderEndTypeString = "WorldRenderEnd";

/*
================
WorldRenderGameTerm
================
*/
void WorldRenderGameTerm(void)
{
}

/*
================
WorldRenderLevelInit
================
*/
void WorldRenderLevelInit(tTime time)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;

    pWorldRender->pStartTypeString = gpWorldRenderStartTypeString;
    pWorldRender->pEndTypeString = gpWorldRenderEndTypeString;

    pWorldRender->SelectionSet = 0;
    pWorldRender->bShowEndFrameInfo = 0;

    pWorldRender->fogDensity = 0.65f;
    pWorldRender->fogStart = 50.0f;
    pWorldRender->fogEnd = 1500.0f;

    pWorldRender->fogRed = 162;
    pWorldRender->fogGreen = 104;
    pWorldRender->fogBlue = 120;
    pWorldRender->fogType = X_FOGTYPE_LINEAR;
    pWorldRender->bFog = true;
    pWorldRender->bTrackOnly = 0;

    WorldSortInit(pWorldRender->SortBuffer);
    WorldSortSetup(pWorldRender->SortBuffer);
    pWorldRender->pWLDAlpha = NULL;
    pWorldRender->pWLDSolid = NULL;
    pWorldRender->pSortedAlpha = NULL;
    pWorldRender->pDYNAlpha = NULL;
    pWorldRender->pDYNSolid = NULL;

    WorldSplineAnimInit(time);
}

/*
================
WorldRenderLevelTerm
================
*/
void WorldRenderLevelTerm(void)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;

    WorldSortTerm();
}

/*
================
WorldRenderUpdate
================
*/
void WorldRenderUpdate(sGameClass *pGameVar)
{
    if (pGameVar->gameState != GAME_STATE_LEVEL_TERM) {
        return;
    }

    WorldRenderLevelTerm();
    return;
}

/*
================
WorldRenderRender
================
*/
void WorldRenderRender(sGameClass *pGameVar, sWorldRenderWorld *pWorld)
{
    switch (pGameVar->gameState) {
    case GAME_STATE_RACEINTRO_LOADLEVEL:
    case GAME_STATE_RACE:
        WorldRenderProcess(pWorld);
        break;
    }
}

/*
================
WorldRenderProcess
================
*/
void WorldRenderProcess(sWorldRenderWorld *pWorld)
{
    u32 i;
    sVec2 topleft;
    sVec2 widthheight;
    sCycle *pCycle = NULL;
    sGameCameraRect *pOnScreen = NULL;
    sWorldRenderClass *pWorldRender = &gWorldRender;
    static bool WORLDNULL = false;
    f32 distance;

    distance = 0.0f;

    UASSERT(305, pWorldRender->pStartTypeString == WORLDRENDER_START_TYPE_STRING);
    UASSERT(306, pWorldRender->pEndTypeString == WORLDRENDER_END_TYPE_STRING);

    UpdateFPS();

    if (!pWorld) {
        if (WORLDNULL == false) {
            DebugPrintf(0xDFFFFFFF, "\nNo World Found!!!!");
            WORLDNULL = true;
        }
        return;
    }

    UASSERT(324, pWorld!=NULL);

    if (pWorldRender->bFog == true) {
        XFog(pWorldRender->fogType, pWorldRender->fogDensity, pWorldRender->fogStart, pWorldRender->fogEnd,
                pWorldRender->fogRed, pWorldRender->fogGreen, pWorldRender->fogBlue);
        XEnable(X_FOG);
    } else {
        XDisable(X_FOG);
    }

    WorldSplineAnimRenderProcess();

    for (i = 0; i < CycleGetNumCycles(); i++) {
        pCycle = CycleGetCycle(i);
        UASSERT(346, DEBUGValidateCycle(pCycle));
        WorldSortAddNonSortEntry(pCycle, CycleRenderBike, &pWorldRender->pDYNSolid, NULL);
    }

    if (pWorldRender->bHideCloth == 0) {
        // nothing under this test in the release
    }

    for (i = 0; i < 8; i++) {
        if (CameraActive(i) == true) {
            topleft.x = gCameraVar.gameCamera[i].rect.x;
            topleft.y = gCameraVar.gameCamera[i].rect.y;
            widthheight.x = gCameraVar.gameCamera[i].rect.width;
            widthheight.y = gCameraVar.gameCamera[i].rect.height;

            WorldSortResetList(pWorldRender->pWLDAlpha);
            WorldSortResetList(pWorldRender->pWLDSolid);
            WorldSortResetList(pWorldRender->pSortedAlpha);
            pWorldRender->pWLDAlpha = NULL;
            pWorldRender->pWLDSolid = NULL;
            pWorldRender->pSortedAlpha = NULL;

            WorldRenderView(pWorld, XG4CameraGetMatrix(i), XG4CameraGetPos(i), XG4CameraGetFOV(i),
                    XG4CameraGetAspectRatio(i), &topleft, &widthheight, i);
        }
    }

    WorldSortReset(pWorldRender->SortBuffer, pWorldRender->SortListPosition + 1);
    pWorldRender->pWLDAlpha = NULL;
    pWorldRender->pWLDSolid = NULL;
    pWorldRender->pSortedAlpha = NULL;
    pWorldRender->pDYNAlpha = NULL;
    pWorldRender->pDYNSolid = NULL;
    XDrawOffset(0, 0);

    if (pWorldRender->bShowEndFrameInfo == 1) {
        PrintEndofFrameInfo(pWorld, NULL, NULL);
    }

    UASSERT(416, pWorldRender->pStartTypeString == WORLDRENDER_START_TYPE_STRING);
    UASSERT(417, pWorldRender->pEndTypeString == WORLDRENDER_END_TYPE_STRING);
}

/*
================
WorldRenderView
================
*/
void WorldRenderView(sWorldRenderWorld *pWorld, sMat33 *pMat, sVec3 *pPos, f32 fov, f32 aspect, sVec2 *pTopLeft,
        sVec2 *pBottomRight, s32 camera_num)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    sMat33 transpMat;
    s32 c;

    UASSERT(435, pWorldRender->pStartTypeString == WORLDRENDER_START_TYPE_STRING);
    UASSERT(436, pWorldRender->pEndTypeString == WORLDRENDER_END_TYPE_STRING);

    UASSERT(438, pWorld!=NULL);
    UASSERT(439, pMat!=NULL);
    UASSERT(440, pPos!=NULL);
    UASSERT(441, pTopLeft!=NULL);
    UASSERT(442, pBottomRight!=NULL);

    UASSERT(445, DEBUGValidateVec3(pPos));
    UASSERT(446, DEBUGValidateMat33(pMat));

    XEnable(X_DEPTH_TEST);
    XDepthMask(1);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XBlendFunc(2, X_BLEND_NONE);
    XBlendFunc(3, X_BLEND_NONE);
    XDisable(X_BLEND);
    XEnable(X_ALPHA_TEST);
    XEnable(X_CLIPPING);
    XDisable(X_LIGHTING);
    XCullFace(X_CULL_DONTCARE);
    XAlphaFunc(X_COMP_GEQUAL, 2);

    XProjection(fov, aspect, pWorldRender->znear, pWorldRender->zfar);

    Mat33_Copy(&transpMat, pMat);
    Mat33_Transpose(&transpMat);

    XMatrixMode(X_VIEW);
    XLoadMatrix33(pMat);
    XTranslate(-pPos->x, -pPos->y, -pPos->z);

    XDrawOffset(pTopLeft->x, pTopLeft->y);

    WorldCullVisibilitySetupAABBClippingPlanes(&transpMat, pPos);

    ginvisnodes = 0;
    gvisnodes = 0;
    gparvisnodes = 0;
    gendnodeshit = 0;
    c = 0;
    while (pWorld->ppNode[c]) {
        RenderAABBHierachy(pWorld->ppNode[c], 1);
        c++;
    }

    pWorldRender->pCameraPos = pPos;

    if (pWorldRender->bSkipRenderUpdate == 0) {
        if (pWorldRender->bSkipRender == 0) {
            if (pWorldRender->bSkipSolid == 0) {
                WorldSortRenderList(pWorldRender->pWLDSolid);
                WorldSortRenderList(pWorldRender->pDYNSolid);
            }

            WorldShadowRenderShadows();

            if (pWorldRender->bSkipAlpha == 0) {
                WorldRenderSortAlpha(pWorldRender->pWLDAlpha, &pWorldRender->pSortedAlpha);
                WorldRenderSortAlpha(pWorldRender->pDYNAlpha, &pWorldRender->pSortedAlpha);

                pWorldRender->numalphadrawn = WorldSortRenderList(pWorldRender->pSortedAlpha);
            }
        }
    }

    UASSERT(521, pWorldRender->pStartTypeString == WORLDRENDER_START_TYPE_STRING);
    UASSERT(522, pWorldRender->pEndTypeString == WORLDRENDER_END_TYPE_STRING);
}

/*
================
WorldRenderSortAlpha
================
*/
void WorldRenderSortAlpha(sSortEntry *pUnSorted, sSortEntry **ppSorted)
{
    f32 distance = 0.0f;
    sWorldRenderClass *pWorldRender = &gWorldRender;
    sSortEntry *pNext;

    if (!pUnSorted) {
        return;
    }
    UASSERT(544, pUnSorted->pPrev==NULL);

    while (pUnSorted) {
        pNext = pUnSorted->pNext;

        UASSERT(551, DEBUGValidateVec3(pUnSorted->pPos));

        distance = Vec3_Distance(pWorldRender->pCameraPos, pUnSorted->pPos);

        UASSERT(557, DEBUGValidatef32(distance));

        WorldSortAddEntry(pUnSorted->pObject, pUnSorted->pRenderFunction, ppSorted, distance);

        pUnSorted = pNext;
    }
}

/*
================
WLDConstructDaemon
================
*/
void *WLDConstructDaemon(void *pResource)
{
    static s32 wldflag = 0;
    sWorldRenderWorld *pWLD;
    sWorldRenderClass *pWorldRender;

    pWLD = NULL;
    pWorldRender = &gWorldRender;

    pWLD = pResource;

    UASSERT(609, pWLD!=NULL);

    if (wldflag == 0) {
        DebugPrintf(0xDFFFFFFF, "\n Entering WLD Construct Daemon");
        wldflag = 1;
    } else {
        DebugPrintf(0xDFFFFFFF, ".\n");
    }

    UASSERT(623, pWLD!=NULL);

    return pWLD;
}

/*
================
UpdateFPS
================
*/
void UpdateFPS(void)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    static u64 actualfps = 0;
    static u64 fps = 0;
    static bool bfirst = false;

    if (bfirst == false) {
        bfirst = true;
        pWorldRender->starttime = GetTimeMS();
    }

    if (GetTimeMS() - pWorldRender->starttime >= 1000) {
        pWorldRender->fps = fps;
        fps = 0;
        pWorldRender->starttime = GetTimeMS();
    } else {
        fps++;
    }
}

f32 gTrackHighDis = 250.0f;

f32 gTrackMedDis = 500.0f;

f32 gTrackLowDis = 3500.0f;

/*
================
RenderSolidXMDObject
================
*/
void RenderSolidXMDObject(sWorldRenderObject *pObj)
{
    s32 i;
    sVec3 pos;
    f32 distance;
    sWorldRenderClass *pWorldRender;

    pWorldRender = &gWorldRender;

    UASSERT(686, pObj != NULL);

    if (pObj->flags & 0x400) {
        XEnable(X_CLIPPING);
    } else {
        XDisable(X_CLIPPING);
    }

    pObj->flags &= 0xFFFFFBFF;

    XDepthOffset(0.0f);

    if (pWorldRender->bTrackOnly == 1 && !(pObj->flags & 2)) {
        return;
    }

    UASSERT(710, DEBUGValidateMat44(&pObj->matrix));

    pos.x = pObj->matrix.Wx;
    pos.y = pObj->matrix.Wy;
    pos.z = pObj->matrix.Wz;

    UASSERT(716, DEBUGValidateVec3(&pos));

    distance = Vec3_Distance(gWorldRender.pCameraPos, &pos);

    XDisable(X_LIGHTING);

    if ((pObj->flags & 1) && gWorldRender.bFog == true) {
        XEnable(X_FOG);
    } else {
        XDisable(X_FOG);
    }

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    i = 0;
    if (pObj->pLODObject->NumLODLevels == 1) {
        i = 0;
    } else {
        if (distance >= gTrackLowDis) {
            i = 0;
        }
        if (distance <= gTrackLowDis) {
            i = 0;
        }
        if (distance <= gTrackMedDis) {
            i = 1;
        }
        if (distance <= gTrackHighDis) {
            i = 2;
        }
    }
    XRenderObject(pObj->pLODObject->pLODData[i].pObject);
}

/*
================
RenderAlphaXMDObject
================
*/
void RenderAlphaXMDObject(sWorldRenderObject *pObj)
{
    s32 i;
    sWorldRenderClass *pWorldRender = &gWorldRender;
    f32 distance;
    sVec3 pos;

    UASSERT(821, pObj != NULL);

    if (pObj->flags & 0x400) {
        XEnable(X_CLIPPING);
    } else {
        XDisable(X_CLIPPING);
    }

    pObj->flags &= 0xFFFFFBFF;

    if (pWorldRender->bTrackOnly == 1 && !(pObj->flags & 2)) {
        return;
    }

    XDisable(X_LIGHTING);
    XDepthOffset(0.0f);

    UASSERT(847, DEBUGValidateMat44(&pObj->matrix));

    pos.x = pObj->matrix.Wx;
    pos.y = pObj->matrix.Wy;
    pos.z = pObj->matrix.Wz;
    distance = Vec3_Distance(gWorldRender.pCameraPos, &pos);

    UASSERT(854, DEBUGValidatef32(distance));

    if ((pObj->flags & 1) && gWorldRender.bFog == true) {
        XEnable(X_FOG);
    } else {
        XDisable(X_FOG);
    }

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    i = 0;
    if (pObj->pLODObject->NumLODLevels == 1) {
        i = 0;
    } else {
        if (distance >= gTrackLowDis) {
            i = 0;
        }
        if (distance <= gTrackLowDis) {
            i = 0;
        }
        if (distance <= gTrackMedDis) {
            i = 1;
        }
        if (distance <= gTrackHighDis) {
            i = 2;
        }
    }
    XRenderObject(pObj->pLODObject->pLODData[i].pObject);
}

/*
================
PrintEndofFrameInfo
================
*/
void PrintEndofFrameInfo(sWorldRenderWorld *pWorld, sMat33 *pMat, sVec3 *pPos)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    s32 x;
    s32 y;

    x = 1;
    y = 4;

    FontSetDefaults();
    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(0.75f);
    ConPrintf(x, y, true, "Frame : %d   FPS : %d", XGetInteger(X_INTEGER_FRAME_NUMBER), pWorldRender->fps);
    ConPrintf(x, y + 1, true, "vis nodes : %d", gvisnodes);
    ConPrintf(x, y + 2, true, "invis nodes : %d", ginvisnodes);
    ConPrintf(x, y + 3, true, "parvis nodes : %d", gparvisnodes);
    ConPrintf(x, y + 4, true, "end nodes hit : %d", gendnodeshit);

    if (XGetInteger(X_INTEGER_FRAME_NUMBER) % 30 != 0) {
        if (pWorldRender->fps < 40) {
            // nothing under this test in the release
        }
    }
}

/*
================
WorldRenderInsertNonSortObject
================
*/
void WorldRenderInsertNonSortObject(void *pObj, void *pFunc)
{
    UASSERT(971, pObj!=NULL);
    UASSERT(972, pFunc!=NULL);

    WorldSortAddNonSortEntry(pObj, pFunc, &gWorldRender.pDYNSolid, NULL);
}

/*
================
WorldRenderInsertSortObject
================
*/
void WorldRenderInsertSortObject(void *pObj, void *pFunc, sVec3 *pPos)
{
    UASSERT(980, pObj!=NULL);
    UASSERT(981, pFunc!=NULL);
    UASSERT(982, DEBUGValidateVec3(pPos));

    WorldSortAddNonSortEntry(pObj, pFunc, &gWorldRender.pDYNAlpha, pPos);
}

/*
================
RenderAABBHierachy
================
*/
void RenderAABBHierachy(sWorldRenderObject *pNode, u32 bVisCheck)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    s32 c;
    s32 visresult;

    UASSERT(1000, DebugIsValidPtr(pNode)!=FALSE);

    if (bVisCheck) {
        visresult = WorldCullVisibilityAABB(&pNode->aabbMin, &pNode->aabbMax);

        if (visresult == 2) {
            pNode->flags |= 0x400;
            gparvisnodes++;
        } else {
            if (visresult == 1) {
                bVisCheck = 0;

                gvisnodes++;
            } else {
                ginvisnodes++;
                return;
            }
        }
    }

    if (pNode->flags & 4) {
        WorldSortAddNonSortEntry(pNode, RenderAlphaXMDObject, &pWorldRender->pWLDAlpha, (sVec3 *) &pNode->matrix.Wx);
    } else {
        WorldSortAddNonSortEntry(pNode, RenderSolidXMDObject, &pWorldRender->pWLDSolid, NULL);
    }

    c = 0;
    while (pNode->pChild[c]) {
        UASSERT(1040, DebugIsValidPtr(pNode->pChild[c])!=FALSE);
        RenderAABBHierachy(pNode->pChild[c], bVisCheck);
        c++;
    }
    gendnodeshit++;
    return;
}

/*
================
DEBUGValidatef32
================
*/
u32 DEBUGValidatef32(f32 val)
{
    return 1;
}

/*
================
DEBUGValidateVec3
================
*/
u32 DEBUGValidateVec3(sVec3 *pVec)
{
    return 1;
}

/*
================
DEBUGValidateMat44
================
*/
u32 DEBUGValidateMat44(sMat44 *pMat)
{
    return 1;
}

/*
================
DEBUGValidateMat33
================
*/
u32 DEBUGValidateMat33(sMat33 *pMat)
{
    return 1;
}

/*
================
DEBUGValidatePlane
================
*/
u32 DEBUGValidatePlane(sPlane *pPlane)
{
    return 1;
}

sLevelViewer gLevelViewer;

sWorldRenderClass gWorldRender;

sWorldRenderPlanes gWorldPlanes;
