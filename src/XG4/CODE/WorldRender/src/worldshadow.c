// worldshadow.c -- the cycles' shadows: draws one into a texture and projects it on the track's polygons

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "main/inc/xg4camera.h"
#include "utility/inc/utility.h"
#include "main/inc/xai.h"

char *gpShadowStartTypeString = "ShadowStart";

char *gpShadowEndTypeString = "ShadowEnd";

/*
================
DEBUGValidateShadow
================
*/
u32 DEBUGValidateShadow(sShadow *pShadow)
{
    sWorldShadow *pShad = &gWorldShadow;

    UASSERT(100, pShad->pStartTypeString == SHADOW_START_TYPE_STRING);
    UASSERT(101, pShad->pEndTypeString == SHADOW_END_TYPE_STRING);

    UASSERT(104, pShadow->pStartTypeString == SHADOW_START_TYPE_STRING);
    UASSERT(105, pShadow->pEndTypeString == SHADOW_END_TYPE_STRING);

    UASSERT(107, pShadow!=NULL);
    UASSERT(108, pShadow->pColourList!=NULL);
    UASSERT(109, pShadow->pShadowTexture!=NULL);
    UASSERT(110, pShadow->pUVList!=NULL);
    UASSERT(111, pShadow->pVertexList!=NULL);

    UASSERT(113, DEBUGValidatef32(pShadow->fov));
    UASSERT(114, DEBUGValidateVec3(&pShadow->Pos));
    UASSERT(115, DEBUGValidateMat44(&pShadow->TexMat));
    UASSERT(116, DEBUGValidatef32(pShadow->dist));

    return 1;
}

/*
================
WorldShadowGameInit
================
*/
void WorldShadowGameInit(void)
{
}

/*
================
WorldShadowGameTerm
================
*/
void WorldShadowGameTerm(void)
{
}

/*
================
WorldShadowLevelInit
================
*/
void WorldShadowLevelInit(void)
{
    sWorldShadow *pShad = &gWorldShadow;
    s32 i = 0;

    for (i = 0; i < 5; i++) {
        XCreateTexture(&pShad->Shadows[i].pShadowTexture, 128, 128, X_TEXTURE_HARDWARE_TARGET);
        UASSERT(162, pShad->Shadows[i].pShadowTexture!=NULL);

        MemDEBUGBlockAllocLo((memHandle *) &pShad->Shadows[i].pVertexList, 36000,
                __FILE__, 164);
        UASSERT(165, pShad->Shadows[i].pVertexList!=NULL);

        MemDEBUGBlockAllocLo((memHandle *) &pShad->Shadows[i].pColourList, 12000,
                __FILE__, 167);
        UASSERT(168, pShad->Shadows[i].pColourList!=NULL);

        MemDEBUGBlockAllocLo((memHandle *) &pShad->Shadows[i].pUVList, 24000,
                __FILE__, 170);
        UASSERT(171, pShad->Shadows[i].pUVList!=NULL);

        pShad->Shadows[i].fov = 2.11f;
        pShad->Shadows[i].numVerts = 0;

        pShad->Shadows[i].pStartTypeString = gpShadowStartTypeString;
        pShad->Shadows[i].pEndTypeString = gpShadowEndTypeString;
    }

    pShad->pStartTypeString = gpShadowStartTypeString;
    pShad->pEndTypeString = gpShadowEndTypeString;

    pShad->numShadows = 0;
    pShad->DepthOffset = -1000.0f;
    pShad->shadUVScaler = 0.282f;

    pShad->gxx = 60.0f;
    pShad->gxy = 60.0f;
    pShad->gxz = 60.0f;

    pShad->gsa = 255;
    pShad->gsr = 0;
    pShad->gsg = 0;
    pShad->gsb = 0;
}

/*
================
WorldShadowLevelTerm
================
*/
void WorldShadowLevelTerm(void)
{
    sWorldShadow *pShad = &gWorldShadow;
    s32 i = 0;

    for (i = 0; i < 5; i++) {
        XDeleteTexture(&pShad->Shadows[i].pShadowTexture);

        if (pShad->Shadows[i].pVertexList) {
            MemDEBUGBlockFree((memHandle *) &pShad->Shadows[i].pVertexList,
                    __FILE__, 220);
        }

        if (pShad->Shadows[i].pColourList) {
            MemDEBUGBlockFree((memHandle *) &pShad->Shadows[i].pColourList,
                    __FILE__, 225);
        }

        if (pShad->Shadows[i].pUVList) {
            MemDEBUGBlockFree((memHandle *) &pShad->Shadows[i].pUVList, __FILE__,
                    230);
        }
    }
}

f32 offsetX = 0.5f;

f32 offsetY = 0.5f;

f32 gw = 128.0f;

f32 gh = 128.0f;

f32 gs = 1.0f;

u8 qwertyuiop = 26;

/*
================
ShadowGetPolysCalcUVsandCull
================
*/
void ShadowGetPolysCalcUVsandCull(sP2Poly *pPoly, sShadow *pShadow)
{
    sVec3 *pVertList;
    sVec3 v[4];
    s32 i;
    s32 n;
    sVec3 temp;
    s32 index;
    sVec2 tcull0;
    sVec2 tcull1;
    sWorldShadow *pShad;

    pShad = &gWorldShadow;

    UASSERT(329, DEBUGValidateShadow(pShadow));

    pShadow->r = qwertyuiop;
    pShadow->g = qwertyuiop;
    pShadow->b = qwertyuiop;
    pShadow->a = qwertyuiop;

    pVertList = gpOctTree->pVerts;

    UASSERT(339, pVertList!=NULL);

    n = pPoly->vId[0] == pPoly->vId[3] ? 3 : 4;
    for (i = 0; i < n; i++) {
        v[i] = pVertList[pPoly->vId[i]];
    }

    for (i = 0; i < 3; i++) {
        UASSERT(349, DEBUGValidateVec3(&v[i]));

        index = pShadow->numVerts;
        pShadow->pVertexList[index].x = v[i].x;
        pShadow->pVertexList[index].y = v[i].y;
        pShadow->pVertexList[index].z = v[i].z;

        Vec3_MulMat44(&temp, &pShadow->pVertexList[index], &pShadow->TexMat);
        Vec3_Scale(&temp, pShad->shadUVScaler);

        pShadow->pUVList[index].x = temp.x + offsetX;
        pShadow->pUVList[index].y = 1.0f - (temp.y + offsetY);
        pShadow->pUVList[index].z = temp.z;

        pShadow->pUVList[index].x *= gw;
        pShadow->pUVList[index].y *= gh;

        pShadow->pColourList[index] = (pShadow->r << 24) + (pShadow->g << 16) + (pShadow->b << 8) + pShadow->a;

        pShadow->numVerts++;

        UASSERT(374, pShadow->numVerts<=SHADOW_MAX_VERTS);
    }

    if (pShadow->pUVList[index].x > gw && pShadow->pUVList[index - 1].x > gw
            && pShadow->pUVList[index - 2].x > gw) {
        goto cull0;
    }
    if (pShadow->pUVList[index].y > gh && pShadow->pUVList[index - 1].y > gh
            && pShadow->pUVList[index - 2].y > gh) {
        goto cull0;
    }
    if (pShadow->pUVList[index].x < 0.0f && pShadow->pUVList[index - 1].x < 0.0f
            && pShadow->pUVList[index - 2].x < 0.0f) {
        goto cull0;
    }
    if (pShadow->pUVList[index].y < 0.0f && pShadow->pUVList[index - 1].y < 0.0f
            && pShadow->pUVList[index - 2].y < 0.0f) {
        goto cull0;
    }
    Vec2_Sub(&tcull0, (sVec2 *) &pShadow->pUVList[index - 1], (sVec2 *) &pShadow->pUVList[index - 2]);
    Vec2_Sub(&tcull1, (sVec2 *) &pShadow->pUVList[index], (sVec2 *) &pShadow->pUVList[index - 2]);
    if (Vec2_Cross(&tcull0, &tcull1) <= 0.0f) {
    cull0:
        pShadow->numVerts -= 3;
    }

    if (n == 4) {
        UASSERT(397, DEBUGValidateVec3(&v[0]));
        UASSERT(398, DEBUGValidateVec3(&v[2]));
        UASSERT(399, DEBUGValidateVec3(&v[3]));

        index = pShadow->numVerts;
        pShadow->pVertexList[index].x = v[0].x;
        pShadow->pVertexList[index].y = v[0].y;
        pShadow->pVertexList[index].z = v[0].z;

        Vec3_MulMat44(&temp, &pShadow->pVertexList[index], &pShadow->TexMat);
        Vec3_Scale(&temp, pShad->shadUVScaler);

        pShadow->pUVList[index].x = temp.x + offsetX;
        pShadow->pUVList[index].y = 1.0f - (temp.y + offsetY);
        pShadow->pUVList[index].z = temp.z;

        pShadow->pUVList[index].x *= gw;
        pShadow->pUVList[index].y *= gh;

        pShadow->pColourList[index] = (pShadow->r << 24) + (pShadow->g << 16) + (pShadow->b << 8) + pShadow->a;

        UASSERT(422, pShadow->numVerts<=SHADOW_MAX_VERTS);
        pShadow->numVerts++;

        index = pShadow->numVerts;
        pShadow->pVertexList[index].x = v[2].x;
        pShadow->pVertexList[index].y = v[2].y;
        pShadow->pVertexList[index].z = v[2].z;

        Vec3_MulMat44(&temp, &pShadow->pVertexList[index], &pShadow->TexMat);
        Vec3_Scale(&temp, pShad->shadUVScaler);

        pShadow->pUVList[index].x = temp.x + offsetX;
        pShadow->pUVList[index].y = 1.0f - (temp.y + offsetY);
        pShadow->pUVList[index].z = temp.z;

        pShadow->pUVList[index].x *= gw;
        pShadow->pUVList[index].y *= gh;

        pShadow->pColourList[index] = (pShadow->r << 24) + (pShadow->g << 16) + (pShadow->b << 8) + pShadow->a;

        UASSERT(446, pShadow->numVerts<=SHADOW_MAX_VERTS);
        pShadow->numVerts++;

        index = pShadow->numVerts;
        pShadow->pVertexList[index].x = v[3].x;
        pShadow->pVertexList[index].y = v[3].y;
        pShadow->pVertexList[index].z = v[3].z;

        Vec3_MulMat44(&temp, &pShadow->pVertexList[index], &pShadow->TexMat);
        Vec3_Scale(&temp, pShad->shadUVScaler);

        pShadow->pUVList[index].x = temp.x + offsetX;
        pShadow->pUVList[index].y = 1.0f - (temp.y + offsetY);
        pShadow->pUVList[index].z = temp.z;

        pShadow->pUVList[index].x *= gw;
        pShadow->pUVList[index].y *= gh;

        pShadow->pColourList[index] = (pShadow->r << 24) + (pShadow->g << 16) + (pShadow->b << 8) + pShadow->a;

        UASSERT(470, pShadow->numVerts<=SHADOW_MAX_VERTS);
        pShadow->numVerts++;

        if (pShadow->pUVList[index].x > gw && pShadow->pUVList[index - 1].x > gw
                && pShadow->pUVList[index - 2].x > gw) {
            goto cull1;
        }
        if (pShadow->pUVList[index].y > gh && pShadow->pUVList[index - 1].y > gh
                && pShadow->pUVList[index - 2].y > gh) {
            goto cull1;
        }
        if (pShadow->pUVList[index].x < 0.0f && pShadow->pUVList[index - 1].x < 0.0f
                && pShadow->pUVList[index - 2].x < 0.0f) {
            goto cull1;
        }
        if (pShadow->pUVList[index].y < 0.0f && pShadow->pUVList[index - 1].y < 0.0f
                && pShadow->pUVList[index - 2].y < 0.0f) {
            goto cull1;
        }
        Vec2_Sub(&tcull0, (sVec2 *) &pShadow->pUVList[index - 1], (sVec2 *) &pShadow->pUVList[index - 2]);
        Vec2_Sub(&tcull1, (sVec2 *) &pShadow->pUVList[index], (sVec2 *) &pShadow->pUVList[index - 2]);
        if (Vec2_Cross(&tcull0, &tcull1) <= 0.0f) {
        cull1:
            pShadow->numVerts -= 3;
        }
    }
}

/*
================
WorldShadowFindShadowedPolys
================
*/
void WorldShadowFindShadowedPolys(sShadow *pShadow)
{
    sVec3 *pVertList;
    sP2Poly *pPoly;
    int polyNo;
    int numPolys;
    sOTNode *pNode;
    s32 *pPolyId;

    UASSERT(514, DEBUGValidateShadow(pShadow));

    memset(pShadow->pVertexList, 0, 36000);
    memset(pShadow->pColourList, 0, 12000);
    memset(pShadow->pUVList, 0, 24000);

    pShadow->numVerts = 0;

    if (!gpOctTree) {
        return;
    }
    pVertList = gpOctTree->pVerts;
    numPolys = gpOctTree->numPolys;

    pNode = ColX_FindLeaf(&pShadow->Pos, gpOctTree->pNodes);

    if (pNode) {
        numPolys = pNode->data.numIds;
        pPolyId = &gpOctTree->pIds[pNode->data.offset];

        for (polyNo = 0; polyNo < numPolys; polyNo++) {
            pPoly = &gpOctTree->pPoly[pPolyId[polyNo]];
            ShadowGetPolysCalcUVsandCull(pPoly, pShadow);
        }
    }
}

/*
================
WorldShadowRenderShadows
================
*/
void WorldShadowRenderShadows(void)
{
    int i;
    sWorldShadow *pShad = &gWorldShadow;

    for (i = 0; i < pShad->numShadows; i++) {
        WorldShadowRenderShadowCallBack(&pShad->Shadows[i]);
    }

    pShad->numShadows = 0;
}

/*
================
WorldShadowRenderShadowCallBack
================
*/
void WorldShadowRenderShadowCallBack(sShadow *pShadow)
{
    sWorldShadow *pShad = &gWorldShadow;

    UASSERT(612, DEBUGValidateShadow(pShadow));

    WorldShadowFindShadowedPolys(pShadow);

    XEnable(X_CLIPPING);

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    XDepthOffset(pShad->DepthOffset);

    XTexClamp(X_CLAMP_CLAMP);

    XSetTexture(0, pShadow->pShadowTexture);

    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XDisable(X_LIGHTING);
    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_SUBTRACTIVE);
    XBlendFunc(1, X_BLEND_NONE);
    XBlendFunc(2, X_BLEND_NONE);
    XBlendFunc(3, X_BLEND_NONE);

    XDepthMask(0);
    XEnable(X_DEPTH_TEST);

    XVertexPointer((f32 *) pShadow->pVertexList, 12);
    XTexCoordPointer(0, (f32 *) pShadow->pUVList, 12);
    XColorPointer((u8 *) pShadow->pColourList, 4);

    XTexCoordPointer(1, NULL, 0);
    XTexCoordPointer(2, NULL, 0);
    XTexCoordPointer(3, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    XDisable(X_CULL_FACE);

    XDrawArrays(X_TRIANGLES, 0, pShadow->numVerts);

    DebugDrawSphere((sVec3 *) &pShad->gxx, 25.0f, true, rand() % 255, rand() % 255, rand() % 255);

    XMatrixMode(X_MODEL);
    XPopMatrix();

    XDepthOffset(0.0f);
    XEnable(X_DEPTH_TEST);
}

/*
================
WorldShadowDoShadows
================
*/
void WorldShadowDoShadows(void)
{
    sWorldShadow *pShad = &gWorldShadow;
    sVec3 lp;
    int i;
    int n;

    if (gWorldShadow.bSkipShadows) {
        return;
    }
    n = CycleGetNumCycles();

    if (n >= 6) {
        n = 5;
    }
    for (i = 0; i < n; i++) {
        WorldShadowCreateShadow(CycleGetCycle(i), &lp, &pShad->Shadows[i]);
    }
}

/*
================
WorldShadowProcess
================
*/
void WorldShadowProcess(sGameClass *pGameVar)
{
    if (pGameVar->gameState != GAME_STATE_RACE) {
        return;
    }

    WorldShadowDoShadows();
    return;
}

/*
================
WorldShadowCreateShadow
================
*/
void WorldShadowCreateShadow(sCycle *pCycle, sVec3 *pLightPos, sShadow *pShadow)
{
    sWorldShadow *pShad = &gWorldShadow;
    sVec3 *pCyclePos = NULL;
    sLightingData lightData;

    UASSERT(731, DEBUGValidateShadow(pShadow));

    if (pShad->numShadows + 1 >= 6) {
        return;
    }

    pShad->numShadows++;

    UASSERT(741, pShadow!=NULL);
    UASSERT(742, pCycle!=NULL);

    pCyclePos = &pCycle->pos;

    pLightPos->x = pCyclePos->x + pShad->gxx;
    pLightPos->y = pCyclePos->y + pShad->gxy;
    pLightPos->z = pCyclePos->z + pShad->gxz;

    DynLightingSelectLights(pCyclePos, &lightData);

    pShadow->Pos.x = pCyclePos->x;
    pShadow->Pos.y = pCyclePos->y;
    pShadow->Pos.z = pCyclePos->z;

    XSetRenderTarget(pShadow->pShadowTexture, NULL, X_CUBEFACE_XP);
    ShadowClearTexture(pShadow->pShadowTexture);

    ShadowSetMatrices(pLightPos, pCyclePos, pShadow);
    ShadowSetRenderStates();

    CycleRenderShadowBike(pCycle);

    ShadowRestoreRenderStates();
    ShadowRestoreMatrices();
}

/*
================
ShadowSetRenderStates
================
*/
void ShadowSetRenderStates(void)
{
    XDrawOffset(0, 0);
    XDepthMask(0);
    XDisable(X_DEPTH_TEST);
}

/*
================
ShadowRestoreRenderStates
================
*/
void ShadowRestoreRenderStates(void)
{
    XEnable(X_DEPTH_TEST);
    XDepthMask(1);
    XSetRenderTarget(NULL, NULL, X_CUBEFACE_XP);
}

/*
================
ShadowRestoreMatrices
================
*/
void ShadowRestoreMatrices(void)
{
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
ShadowSetMatrices
================
*/
void ShadowSetMatrices(sVec3 *pLight, sVec3 *pTarget, sShadow *pShadow)
{
    sWorldShadow *pShad = &gWorldShadow;
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;
    sMat33 mat;
    sMat33 M2;
    f32 e;
    f32 a;

    UASSERT(838, DEBUGValidateShadow(pShadow));

    UASSERT(840, pLight!=NULL);
    UASSERT(841, pTarget!=NULL);

    Vec3_Sub(&basisZ, pTarget, pLight);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(&mat, &basisX, &basisY, &basisZ);

    pShadow->dist = Vec3_Distance(pLight, pTarget);

    e = 1.0f / tanf(pShadow->fov / 2.0f);
    a = 1.0f;

    memset(&M2, 0, sizeof(M2));
    M2.Xx = e / 2.0f;
    M2.Xz = 0.5f;
    M2.Yz = 0.5f;
    M2.Yy = e / (a * 2.0f);

    XProjection(pShadow->fov, 1.0f, gWorldRender.znear, gWorldRender.zfar);

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    Mat33_Transpose(&mat);

    XMultMatrix33(&mat);

    UASSERT(902, DEBUGValidateMat33(&mat));

    XTranslate(-pLight->x, -pLight->y, -pLight->z);

    XGetMatrix44(&pShadow->TexMat);
}

/*
================
ShadowClearTexture
================
*/
void ShadowClearTexture(sXTexture *pTexture)
{
    sWorldShadow *pShad = &gWorldShadow;
    sXSprite sprite;
    f32 z;

    z = 0.0f;
    UASSERT(924, pTexture!=NULL);

    sprite.a = pShad->gsa;
    sprite.r = pShad->gsr;
    sprite.g = pShad->gsg;
    sprite.b = pShad->gsb;

    sprite.pos[0].x = 0.0f;
    sprite.pos[0].y = 0.0f;
    sprite.pos[0].z = z;

    sprite.pos[1].x = 128.0f;
    sprite.pos[1].y = 0.0f;
    sprite.pos[1].z = z;

    sprite.pos[2].x = 128.0f;
    sprite.pos[2].y = 128.0f;
    sprite.pos[2].z = z;

    sprite.pos[3].x = 0.0f;
    sprite.pos[3].y = 128.0f;
    sprite.pos[3].z = z;

    sprite.texture[0].x = -0.5f;
    sprite.texture[0].y = -0.5f;

    sprite.texture[1].x = 1.5f;
    sprite.texture[1].y = -0.5f;

    sprite.texture[2].x = 1.5f;
    sprite.texture[2].y = 1.5f;

    sprite.texture[3].x = -0.5f;
    sprite.texture[3].y = 1.5f;

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XDisable(X_LIGHTING);
    XDisable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XBlendFunc(2, X_BLEND_NONE);
    XBlendFunc(3, X_BLEND_NONE);
    XDepthMask(0);
    XDisable(X_DEPTH_TEST);

    XSprite(&sprite);

    XDepthMask(1);
    XEnable(X_DEPTH_TEST);
}

/*
================
WorldShadowRenderShadow
================
*/
void WorldShadowRenderShadow(void)
{
}

/*
================
WorldShadowPreFrameInit
================
*/
void WorldShadowPreFrameInit(void)
{
}

/*
================
WorldShadowPerFrameTerm
================
*/
void WorldShadowPerFrameTerm(void)
{
}

/*
================
WorldShadowUpdate
================
*/
void WorldShadowUpdate(sGameClass *pGameVar)
{
}

sLevelViewer gLevelViewer;

sWorldShadow gWorldShadow;

u8 gAIDEBUG_BreakPoint;
