// DebugInfo.c -- the debug displays: frame rate, camera, memory, splines, shadows and the variables that can be edited

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"
#include "maths/inc/mathtrig.h"

static void DebugVarProcess(void);

static int numSphereTriVerts;
static sVec3 *SphereTriVert;
static int numSphereLineVerts;
static sVec3 *SphereLineVert;
static char szDebugKbdOwnerId[32];
static char *pVarEditLabel;
static char *pVarEditStringPtr;
static bool *pVarEditCompleteFlag;
static char varEditBuffer[256];
static char varEditOldFocus[64];
static int varEditLabelSize;
static int varEditSize;
static int varEditPosX;
static int varEditPosY;
static int varEditCurPos;
static sVarInfo *pVarListItems;
static int varListItemCount;
static int varListSelected;
static int varListLabelWidth;
static char varListEditBuffer[16];
static char szVarListCaption[32];
static bool bVarListEditDone;

static bool gDebugDrawSafeFrame = false;

/*
================
DebugInfoInit
================
*/
void DebugInfoInit(void)
{
    PeditInit();
}

/*
================
Debug2DLine
================
*/
void Debug2DLine(float x1, float y1, float z1, float x2, float y2, float z2, u8 r, u8 g, u8 b)
{
    float dx;
    float dy;

    dx = x2 - x1;
    dy = y2 - y1;
    if (fabsf(dx) > fabsf(dy)) {
        dx = 0.0f;
        dy = 0.5f;
    } else {
        dx = 0.5f;
        dy = 0.0f;
    }

    XColor(r, g, b, 255);
    XVertex(x1 + dx, y1 + dy, z1);
    XColor(r, g, b, 255);
    XVertex(x1 - dx, y1 - dy, z1);
    XColor(r, g, b, 255);
    XVertex(x2 + dx, y2 + dy, z2);

    XColor(r, g, b, 255);
    XVertex(x2 + dx, y2 + dy, z2);
    XColor(r, g, b, 255);
    XVertex(x2 - dx, y2 - dy, z2);
    XColor(r, g, b, 255);
    XVertex(x1 - dx, y1 - dy, z1);
}

/*
================
DebugEnter2DMode
================
*/
float DebugEnter2DMode(void)
{
    float pixelZ;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pixelZ = XGetInteger(X_INTEGER_HEIGHT) / 2 / tanf(XGetFloat(X_FLOAT_FOV) / 2.0f * ONE_DEGREE);
    return pixelZ;
}

/*
================
DebugExit2DMode
================
*/
void DebugExit2DMode(void)
{
    XMatrixMode(X_MODEL);
    XPopMatrix();
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

/*
================
DebugOutlineRect
================
*/
void DebugOutlineRect(float x1, float y1, float x2, float y2, u8 r, u8 g, u8 b, u8 a)
{
    sXSprite spr;

    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    XSetTexture(0, NULL);

    memset(&spr, 0, sizeof(spr));
    spr.r = r;
    spr.g = g;
    spr.b = b;
    spr.a = a;
    spr.pos[0].z = 1.0f;
    spr.pos[1].z = 1.0f;
    spr.pos[2].z = 1.0f;
    spr.pos[3].z = 1.0f;

    spr.pos[0].x = x1;
    spr.pos[0].y = y1;
    spr.pos[1].x = x2;
    spr.pos[1].y = y1;
    spr.pos[2].x = x1;
    spr.pos[2].y = y1 + 1.0f;
    spr.pos[3].x = x2;
    spr.pos[3].y = y1 + 1.0f;
    XSprite(&spr);
    spr.pos[0].y = y2;
    spr.pos[1].y = y2;
    spr.pos[2].y = y2 + 1.0f;
    spr.pos[3].y = y2 + 1.0f;
    XSprite(&spr);
    spr.pos[0].x = x1;
    spr.pos[0].y = y1;
    spr.pos[1].x = x1;
    spr.pos[1].y = y2;
    spr.pos[2].x = x1 + 1.0f;
    spr.pos[2].y = y1;
    spr.pos[3].x = x1 + 1.0f;
    spr.pos[3].y = y2;
    XSprite(&spr);
    spr.pos[0].x = x2;
    spr.pos[1].x = x2;
    spr.pos[2].x = x2 + 1.0f;
    spr.pos[3].x = x2 + 1.0f;
    XSprite(&spr);
}

/*
================
DebugSolidRect
================
*/
void DebugSolidRect(float x1, float y1, float x2, float y2, u8 r, u8 g, u8 b, u8 a)
{
    sXSprite spr;

    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    XSetTexture(0, NULL);

    memset(&spr, 0, sizeof(spr));
    spr.r = r;
    spr.g = g;
    spr.b = b;
    spr.a = a;
    spr.pos[0].z = 1.0f;
    spr.pos[1].z = 1.0f;
    spr.pos[2].z = 1.0f;
    spr.pos[3].z = 1.0f;

    spr.pos[0].x = x1;
    spr.pos[0].y = y1;
    spr.pos[1].x = x1;
    spr.pos[1].y = y2;
    spr.pos[2].x = x2;
    spr.pos[2].y = y2;
    spr.pos[3].x = x2;
    spr.pos[3].y = y1;
    XSprite(&spr);
}

/*
================
DebugDrawSafeFrame
================
*/
void DebugDrawSafeFrame(void)
{
    float w;
    float h;
    float dx;
    float dy;

    w = XGetInteger(X_INTEGER_WIDTH);
    h = XGetInteger(X_INTEGER_HEIGHT);

    dx = w * 0.05f / 2.0f;
    dy = h * 0.15f / 2.0f;
    DebugOutlineRect(dx, dy, w - dx, h - dy, 16, 16, 128, 255);

    dx = w * 0.15f / 2.0f;
    dy = h * 0.15f / 2.0f;
    DebugOutlineRect(dx, dy, w - dx, h - dy, 16, 128, 16, 255);

    dx = w * 0.05f / 2.0f;
    dy = h * 0.05f / 2.0f;
    DebugOutlineRect(dx, dy, w - dx, h - dy, 128, 16, 16, 255);
}

/*
================
DebugDrawWeaponSub
================
*/
void DebugDrawWeaponSub(void)
{
}

/*
================
DebugShadowDraw
================
*/
void DebugShadowDraw(sXTexture *pTexture)
{
    sXSprite sprite;
    f32 z = 0.0f;

    UASSERT(388, pTexture!=NULL);

    sprite.a = 128;
    sprite.r = 255;
    sprite.g = 255;
    sprite.b = 255;

    sprite.pos[0].x = 50.0f;
    sprite.pos[0].y = 50.0f;
    sprite.pos[0].z = z;

    sprite.pos[1].x = 178.0f;
    sprite.pos[1].y = 50.0f;
    sprite.pos[1].z = z;

    sprite.pos[2].x = 178.0f;
    sprite.pos[2].y = 178.0f;
    sprite.pos[2].z = z;

    sprite.pos[3].x = 50.0f;
    sprite.pos[3].y = 178.0f;
    sprite.pos[3].z = z;

    sprite.texture[0].x = 0.0f;
    sprite.texture[0].y = 0.0f;

    sprite.texture[1].x = 1.0f;
    sprite.texture[1].y = 0.0f;

    sprite.texture[2].x = 1.0f;
    sprite.texture[2].y = 1.0f;

    sprite.texture[3].x = 0.0f;
    sprite.texture[3].y = 1.0f;

    XSetTexture(0, pTexture);

    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XDisable(X_LIGHTING);
    XDisable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XBlendFunc(2, X_BLEND_NONE);
    XBlendFunc(3, X_BLEND_NONE);
    XDisable(X_DEPTH_TEST);
    XDepthMask(0);
    XTexClamp(X_CLAMP_CLAMP);
    XSprite(&sprite);

    XEnable(X_DEPTH_TEST);
    XDepthMask(1);
}

/*
================
DebugInfoRender
================
*/
void DebugInfoRender(void)
{
    WorldObjAnimDebugTestRender();
    CameraDebugDisplay();
    XAIDebugDisplay();
    CycleDebugInfo();
    PlayerDebugInfo();
    PhysicsDebugInfo();
    DisplayAcclaimLogo();
    ControlsDebugInfo();
    PeditDisplay();

    DebugHudRender();

    if (gHUDTester.bShowHUD == true) {
        RenderHUDTester();
    }

    if (gDebugDrawSafeFrame) {
        DebugDrawSafeFrame();
    }

    DebugVarProcess();

    if (gWorldShadow.bShowShadowTexture) {
        if (gWorldShadow.viewtexturenum < 0) {
            gWorldShadow.viewtexturenum = 0;
        }
        if (gWorldShadow.viewtexturenum >= 5) {
            gWorldShadow.viewtexturenum = 4;
        }
        DebugShadowDraw(gWorldShadow.Shadows[gWorldShadow.viewtexturenum].pShadowTexture);
    }
}

/*
================
DebugGetCamModeName
================
*/
char *DebugGetCamModeName(int player)
{
    switch (gXG4CameraVar.XG4Camera[0].cameraMode) {
    case XG4CAMERA_MODE_FREECAM:
        return "FREECAM";
    case XG4CAMERA_MODE_FREECAM2:
        return "FREECAM2";
    case XG4CAMERA_MODE_RACE:
        return "RACE";
    case XG4CAMERA_MODE_FOLLOW_BIKE:
        return "BIKE";
    case XG4CAMERA_MODE_TRACK_VIEW:
        return "VIEW";
    case XG4CAMERA_MODE_INTRO:
        return "INTRO";
    case XG4CAMERA_MODE_PAN:
        return "PAN";
    }
    return "UNKNOWN";
}

/*
================
DebugHudRender
================
*/
void DebugHudRender(void)
{
    sPlayer *pPlayer;
    sCycle *pCycle;
    int playerNo;

    playerNo = 0;
    pPlayer = PlayerGetPlayer(playerNo);
    pCycle = CycleGetCycle(pPlayer->cycleNo);

    XSetTexture(0, NULL);
    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(0.5f);
    FontSetColour(0xFF80FFFF);
    FontSetHorizSpacing(-4);

    ConPrintf(4, 28, false, "Speed   % 4.0fMPH  Shield  % 4.0f     Ammo    % 4.0f", pCycle->physics.speed * 225.0f, 0,
            0);
    ConPrintf(4, 29, false, "CamMode %s", DebugGetCamModeName(0));
}

/*
================
DebugMakeBoxVerts
================
*/
void DebugMakeBoxVerts(sVec3 *vert, float width, float height, float length, sVec3 *pPos, sMat33 *pMat)
{
    int i;

    width /= 2.0f;
    height /= 2.0f;
    length /= 2.0f;
    for (i = 0; i < 8; i++) {
        vert[i].x = !(i & 1) ? -width : width;
        vert[i].y = !(i & 2) ? -height : height;
        vert[i].z = !(i & 4) ? -length : length;
        if (pMat) {
            Vec3_MulMat(&vert[i], &vert[i], pMat);
        }
        if (pPos) {
            Vec3_Add(&vert[i], &vert[i], pPos);
        }
    }
}

/*
================
DebugDrawBoxVerts
================
*/
void DebugDrawBoxVerts(sVec3 *vert, u8 r, u8 g, u8 b)
{
    static const char table[24] = { 0, 1, 1, 3, 3, 2, 2, 0, 0, 4, 1, 5, 2, 6, 3, 7, 4, 5, 5, 7, 7, 6, 6, 4 };
    int i;
    int idx;

    for (i = 0; i < 24U; i++) {
        XBegin(X_LINES);
        idx = table[i];
        XColor(r, g, b, 255);
        XVertex(vert[idx].x, vert[idx].y, vert[idx].z);
        idx = table[++i];
        XColor(r, g, b, 255);
        XVertex(vert[idx].x, vert[idx].y, vert[idx].z);
        XEnd();
    }
}

/*
================
DebugDrawBox
================
*/
void DebugDrawBox(float w, float h, float l, sVec3 *pPos, sMat33 *pMat, u8 r, u8 g, u8 b)
{
    sVec3 vert[8];

    DebugMakeBoxVerts(vert, w, h, l, pPos, pMat);
    DebugDrawBoxVerts(vert, r, g, b);
}

/*
================
BuildSphere
================
*/
static void BuildSphere(int level)
{
    int XP = 0;
    int XM = 1;
    int YP = 2;
    int YM = 3;
    int ZP = 4;
    int ZM = 5;
    sVec3 *pSphereVert;
    int (*pSphereTriIdx)[3];
    int numSphereTriangles;
    int numSphereVerts;
    int i;
    int j;
    int k;

    numSphereTriangles = 8;
    numSphereVerts = 6;
    for (i = 0; i < level; i++) {
        numSphereVerts += numSphereTriangles * 3;
        numSphereTriangles *= 4;
    }

    numSphereTriVerts = numSphereTriangles * 3;
    numSphereLineVerts = numSphereTriangles * 4;
    MemDEBUGBlockAllocLo((memHandle *) &SphereTriVert, numSphereTriVerts * 12, __FILE__,
            616);
    MemDEBUGBlockAllocLo((memHandle *) &SphereLineVert, numSphereLineVerts * 12, __FILE__,
            617);

    pSphereVert = NULL;
    pSphereTriIdx = NULL;
    MemDEBUGBlockAllocLo((memHandle *) &pSphereVert, numSphereVerts * 12, __FILE__, 622);
    MemDEBUGBlockAllocLo((memHandle *) &pSphereTriIdx, numSphereTriangles * 12, __FILE__,
            623);

    numSphereTriangles = 8;
    numSphereVerts = 6;

    Vec3_Set(&pSphereVert[XP], 1.0f, 0.0f, 0.0f);
    Vec3_Set(&pSphereVert[XM], -1.0f, 0.0f, 0.0f);
    Vec3_Set(&pSphereVert[YP], 0.0f, 1.0f, 0.0f);
    Vec3_Set(&pSphereVert[YM], 0.0f, -1.0f, 0.0f);
    Vec3_Set(&pSphereVert[ZP], 0.0f, 0.0f, 1.0f);
    Vec3_Set(&pSphereVert[ZM], 0.0f, 0.0f, -1.0f);

    (*pSphereTriIdx)[0] = XP;
    (*pSphereTriIdx)[1] = ZP;
    (*pSphereTriIdx)[2] = YP;
    pSphereTriIdx[1][0] = YP;
    pSphereTriIdx[1][1] = ZP;
    pSphereTriIdx[1][2] = XM;
    pSphereTriIdx[2][0] = XM;
    pSphereTriIdx[2][1] = ZP;
    pSphereTriIdx[2][2] = YM;
    pSphereTriIdx[3][0] = YM;
    pSphereTriIdx[3][1] = ZP;
    pSphereTriIdx[3][2] = XP;
    pSphereTriIdx[4][0] = XP;
    pSphereTriIdx[4][1] = YP;
    pSphereTriIdx[4][2] = ZM;
    pSphereTriIdx[5][0] = YP;
    pSphereTriIdx[5][1] = XM;
    pSphereTriIdx[5][2] = ZM;
    pSphereTriIdx[6][0] = XM;
    pSphereTriIdx[6][1] = YM;
    pSphereTriIdx[6][2] = ZM;
    pSphereTriIdx[7][0] = YM;
    pSphereTriIdx[7][1] = XP;
    pSphereTriIdx[7][2] = ZM;

    for (; level > 0; level--) {
        k = numSphereTriangles;
        for (i = 0; i < k; i++) {
            j = numSphereVerts;

            Vec3_Add(&pSphereVert[j], &pSphereVert[pSphereTriIdx[i][0]], &pSphereVert[pSphereTriIdx[i][2]]);
            Vec3_Normalise(&pSphereVert[j]);
            Vec3_Add(&pSphereVert[j + 1], &pSphereVert[pSphereTriIdx[i][0]], &pSphereVert[pSphereTriIdx[i][1]]);
            Vec3_Normalise(&pSphereVert[j + 1]);
            Vec3_Add(&pSphereVert[j + 2], &pSphereVert[pSphereTriIdx[i][1]], &pSphereVert[pSphereTriIdx[i][2]]);
            Vec3_Normalise(&pSphereVert[j + 2]);
            numSphereVerts += 3;

            pSphereTriIdx[numSphereTriangles][0] = j + 1;
            pSphereTriIdx[numSphereTriangles][1] = pSphereTriIdx[i][1];
            pSphereTriIdx[numSphereTriangles][2] = j + 2;

            pSphereTriIdx[numSphereTriangles + 1][0] = j;
            pSphereTriIdx[numSphereTriangles + 1][1] = j + 2;
            pSphereTriIdx[numSphereTriangles + 1][2] = pSphereTriIdx[i][2];

            pSphereTriIdx[numSphereTriangles + 2][0] = j;
            pSphereTriIdx[numSphereTriangles + 2][1] = j + 1;
            pSphereTriIdx[numSphereTriangles + 2][2] = j + 2;

            pSphereTriIdx[i][1] = j + 1;
            pSphereTriIdx[i][2] = j;

            numSphereTriangles += 3;
        }
    }

    for (i = 0; i < numSphereTriangles; i++) {
        SphereTriVert[i * 3] = pSphereVert[pSphereTriIdx[i][0]];
        SphereTriVert[i * 3 + 1] = pSphereVert[pSphereTriIdx[i][1]];
        SphereTriVert[i * 3 + 2] = pSphereVert[pSphereTriIdx[i][2]];
    }
    UASSERT(696, i*3==numSphereTriVerts);

    for (i = 0; i < numSphereTriangles; i++) {
        SphereLineVert[i * 4] = pSphereVert[pSphereTriIdx[i][0]];
        SphereLineVert[i * 4 + 1] = pSphereVert[pSphereTriIdx[i][1]];
        SphereLineVert[i * 4 + 2] = pSphereVert[pSphereTriIdx[i][1]];
        SphereLineVert[i * 4 + 3] = pSphereVert[pSphereTriIdx[i][2]];
    }
    UASSERT(706, i*4==numSphereLineVerts);

    MemDEBUGBlockFree((memHandle *) &pSphereVert, __FILE__, 709);
    MemDEBUGBlockFree((memHandle *) &pSphereTriIdx, __FILE__, 710);
    return;
}

/*
================
DebugDrawSphere
================
*/
void DebugDrawSphere(sVec3 *pPos, float radius, bool bSolid, u8 r, u8 g, u8 b)
{
    u8 colors[4];
    int i;
    int n;

    if (numSphereLineVerts == 0) {
        BuildSphere(2);
    }
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();
    XTranslate(pPos->x, pPos->y, pPos->z);
    XScale(radius, radius, radius);

    colors[0] = 255;
    colors[1] = b;
    colors[2] = g;
    colors[3] = r;

    XColorPointer(colors, 0);
    XTexCoordPointer(0, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    if (bSolid) {
        XVertexPointer((f32 *) SphereTriVert, 12);

        i = 0;
        while (i < numSphereTriVerts) {
            n = MIN(509, numSphereTriVerts - i);
            XDrawArrays(X_TRIANGLES, i, n);
            i += n;
        }
    } else {
        XVertexPointer((f32 *) SphereLineVert, 12);

        i = 0;
        while (i < numSphereLineVerts) {
            n = MIN(510, numSphereLineVerts - i);
            XDrawArrays(X_LINES, i, n);
            i += n;
        }
    }

    XPopMatrix();
}

/*
================
DebugInfoGameTick
================
*/
void DebugInfoGameTick(void)
{
    PeditControl();
}

sXg4Demo *pXg4Demo = NULL;

/*
================
DisplayAcclaimLogo
================
*/
void DisplayAcclaimLogo(void)
{
    sXSprite spr;
    float w;
    float h;

    return;

    if (!pXg4Demo) {
        ResLoad("XG4DEMO.DAT", (void **) &pXg4Demo, 0xFFFFFFFF);
    }

    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XDisable(X_DEPTH_TEST);

    w = 96.0f;
    h = 24.0f;
    spr.pos[0].x = 575.0f - w;
    spr.pos[0].y = 472.0f - h;
    spr.pos[0].z = 0.0f;

    spr.pos[1].x = 575.0f;
    spr.pos[1].y = 472.0f - h;
    spr.pos[1].z = 0.0f;

    spr.pos[3].x = 575.0f - w;
    spr.pos[3].y = 472.0f;
    spr.pos[3].z = 0.0f;

    spr.pos[2].x = 575.0f;
    spr.pos[2].y = 472.0f;
    spr.pos[2].z = 0.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 63.0f;

    spr.texture[1].x = 127.0f;
    spr.texture[1].y = 63.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.texture[2].x = 127.0f;
    spr.texture[2].y = 0.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 1.0f;

    spr.texture[1].x = 1.0f;
    spr.texture[1].y = 1.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.texture[2].x = 1.0f;
    spr.texture[2].y = 0.0f;

    spr.r = 255;
    spr.g = 255;
    spr.b = 255;
    spr.a = 128;

    XSetTexture(0, pXg4Demo->pAcclaimLogo);
    XSprite(&spr);

    w = 376.0f;
    h = 24.0f;
    spr.pos[0].x = 25.0f;
    spr.pos[0].y = 478.0f - h;

    spr.pos[1].x = w + 25.0f;
    spr.pos[1].y = 478.0f - h;

    spr.pos[3].x = 25.0f;
    spr.pos[3].y = 478.0f;

    spr.pos[2].x = w + 25.0f;
    spr.pos[2].y = 478.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 64.0f;

    spr.texture[1].x = 376.0f;
    spr.texture[1].y = 64.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 29.0f;

    spr.texture[2].x = 376.0f;
    spr.texture[2].y = 29.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 1.0f;

    spr.texture[1].x = 1.0f;
    spr.texture[1].y = 1.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.5f;

    spr.texture[2].x = 1.0f;
    spr.texture[2].y = 0.5f;

    spr.a = 255;
    XSetTexture(0, pXg4Demo->pText);
    XSprite(&spr);

    XDisable(X_BLEND);
    XEnable(X_DEPTH_TEST);
}

/*
================
DebugDemoLoadingScreen
================
*/
void DebugDemoLoadingScreen(char *msg)
{
    sXSprite spr;
    float tw;
    float th;

    tw = th = 1.0f;

    tw = 512.0f;
    th = 256.0f;

    XClearColor(0, 0, 0, 0);
    XClear(3);
    XDisable(X_BLEND);
    XDisable(X_DEPTH_TEST);

    memset(&spr, 255, sizeof(spr));

    spr.pos[0].x = 10.0f;
    spr.pos[0].y = 10.0f;
    spr.pos[0].z = 0.0f;
    spr.texture[0].x = 0.0f;
    spr.texture[0].y = th;

    spr.pos[1].x = 630.0f;
    spr.pos[1].y = 10.0f;
    spr.pos[1].z = 0.0f;
    spr.texture[1].x = tw;
    spr.texture[1].y = th;

    spr.pos[3].x = 10.0f;
    spr.pos[3].y = 470.0f;
    spr.pos[3].z = 0.0f;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.pos[2].x = 630.0f;
    spr.pos[2].y = 470.0f;
    spr.pos[2].z = 0.0f;
    spr.texture[2].x = tw;
    spr.texture[2].y = 0.0f;

    spr.r = 255;
    spr.g = 255;
    spr.b = 255;
    spr.a = 255;

    XSetTexture(0, gGameVar.pCoreRes->pDemoLoadingXTX);
    XSprite(&spr);

    if (msg && (GetTimeMS() & 0x200)) {
        FontSetDefaults();
        FontSetResidentFont(1);
        FontSetColour(0xFF3C326B);
        FontPrint(80.0f, 160.0f, true, msg);
    }
}

/*
================
DebugInfoPlaceBike
================
*/
void DebugInfoPlaceBike(sVec3 *pPos, sMat33 *pMat, s32 num)
{
    if (num == 0) {
        pPos->x = 213.0f;
        pPos->y = 20.0f;
        pPos->z = 294.0f;
    } else {
        pPos->x = 213.0f;
        pPos->y = 20.0f;
        pPos->z = 339.0f;
    }
    {
        sMat33 rotMat;

        Mat33_SetRotXYZ(&rotMat, 0, 0x8000, 0);
        Mat33_Mul(pMat, &rotMat, pMat);
    }
}

/*
================
DebugOnScreenMsg
================
*/
void DebugOnScreenMsg(int delay, char *msg)
{
    XClearColor(0, 0, 0, 0);
    XClear(3);
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(1.0f);
    FontSetZoom(1.0f);
    FontSetColour(0xFFFFFFFF);
    FontSetHorizSpacing(-6);
    ConPrint(3, 3, false, msg);
    XSwapBuffers();

    if (delay) {
        PauseMS(delay);
    }
}

/*
================
DebugOnScreenMessage
================
*/
void DebugOnScreenMessage(char *format, ...)
{
    char buf[256];
    va_list args;

    va_start(args, format);
    vsprintf(buf, format, args);

    DebugOnScreenMsg(1200, buf);
}

sVarInfo worldRenderVars[] = {
    { VARTYPE_BOOL, { &gWorldRender.bSkipRender }, "Skip Render" },
    { VARTYPE_BOOL, { &gWorldRender.bSkipRenderUpdate }, "Skip Render Update" },
    { VARTYPE_BOOL, { &gWorldRender.bShowEndFrameInfo }, "ShowEndFrameInfo" },
    { VARTYPE_BOOL, { &gWorldRender.bSkipAlpha }, "Skip Alpha" },
    { VARTYPE_BOOL, { &gWorldRender.bSkipSolid }, "Skip Solid" },
    { VARTYPE_BOOL, { &gDebugDrawSafeFrame }, "Draw Safe Frame" },
    { VARTYPE_BOOL, { &gWorldRender.bShowDebugSplines }, "Show Splines" },
    { VARTYPE_BOOL, { &gWorldRender.bTrackOnly }, "Track Only" },
    { VARTYPE_BOOL, { &gWorldRender.bHideCloth }, "Hide CLoth" },
    { VARTYPE_F32, { &gWorldShadow.DepthOffset }, "ShadowDepthOffset" },
    { VARTYPE_BOOL, { &gWorldShadow.bShowShadowTexture }, "Show Shadow Texture" },
    { VARTYPE_U32, { &gWorldShadow.viewtexturenum }, "Shadow Tex Num" },
    { VARTYPE_F32, { &gWorldShadow.Shadows[0].fov }, "Current FOV" },
    { VARTYPE_BOOL, { &gWorldShadow.bSkipShadows }, "Skip Shadows" },
    { VARTYPE_F32, { &gWorldShadow.shadUVScaler }, "UV SCale" },
    { VARTYPE_U8, { &gWorldShadow.gsa }, "Clear A" },
    { VARTYPE_U8, { &gWorldShadow.gsr }, "Clear R" },
    { VARTYPE_U8, { &gWorldShadow.gsg }, "Clear G" },
    { VARTYPE_U8, { &gWorldShadow.gsb }, "Clear B" }
};

sVarInfo fogVars[] = {
    { VARTYPE_BOOL, { &gWorldRender.bFog }, "Fog enabled" },
    { VARTYPE_F32, { &gWorldRender.fogDensity }, "Density" },
    { VARTYPE_F32, { &gWorldRender.fogStart }, "FogStart" },
    { VARTYPE_F32, { &gWorldRender.fogEnd }, "FogEnd" },
    { VARTYPE_U8, { &gWorldRender.fogRed }, "Red" },
    { VARTYPE_U8, { &gWorldRender.fogGreen }, "Green" },
    { VARTYPE_U8, { &gWorldRender.fogBlue }, "Blue" },
    { VARTYPE_U32, { &gWorldRender.fogType }, "FogType(1-3)" }
};

sVarInfo cameraDebugVars[] = {
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamOffset }, "Cam Offset X" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamOffset.y }, "Cam Offset Y" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamOffset.z }, "Cam Offset Z" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamDir }, "Direction X" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamDir.y }, "Direction Y" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeCamDir.z }, "Direction Z" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeLagCamScaleX }, "Lag Horz" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].bikeLagCamScaleY }, "Lag Vert" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].matrixSlerpRate }, "Lag Orientation" },
    { VARTYPE_F32, { &gXG4CameraVar.XG4Camera[0].fov }, "FOV" },
    { VARTYPE_BOOL, { &gXG4CameraVar.XG4Camera[0].useRenderMat }, "Use Render Matrix" }
};

sVarInfo bikeLodDebugVars[] = {
    { VARTYPE_F32, { &gBikeHighDis }, "HighDist" },
    { VARTYPE_F32, { &gBikeMedDis }, "MediumDist" },
    { VARTYPE_F32, { &gBikeLowDis }, "OffDist" },
    { VARTYPE_BOOL, { &gBikeShowLODInfo }, "ShowLODInfo" },
    { VARTYPE_F32, { &gBikeBounceMag }, "BounceAmplitude" },
    { VARTYPE_F32, { &gBikeBounceMagAdd }, "OscOffset" },
    { VARTYPE_F32, { &gBikeMaxPitch }, "BikeMaxPitch" },
    { VARTYPE_F32, { &gBikeWheelieMaxSpeedMPH }, "MaxWheelieMPH" },
    { VARTYPE_F32, { &gBikeMaxWheelieAngle }, "MaxWheelieAngle" },
    { VARTYPE_F32, { &gBikeWheelieRiseRate }, "WheelieRiseRate" },
    { VARTYPE_F32, { &gBikeWheelieFallRate }, "WheelieFallRate" },
    { VARTYPE_F32, { &gBikeBlurWheelMPH }, "BikeBlurMPH" },
    { VARTYPE_U32, { &gBikeTeamLivery }, "Bike Team" },
    { VARTYPE_U32, { &gBikeTier }, "Bike Tier" },
    { VARTYPE_U32, { &gBikeModel }, "Bike Model" }
};

sVarInfo aiDebugVars[] = {
    { VARTYPE_F32, { &gAIVar.raceAIBikeDetails[1].SplineFracShift1 }, "LookAheadDistance1 - NORMAL" },
    { VARTYPE_F32, { &gAIVar.raceAIBikeDetails[1].RiderStyle_Steer1 }, "RiderSyle_Steer1   - NORMAL" },
    { VARTYPE_F32, { &gAIVar.raceAIBikeDetails[1].SplineFracShift2 }, "LookAheadDistance2 - FORKED" },
    { VARTYPE_F32, { &gAIVar.raceAIBikeDetails[1].RiderStyle_Steer2 }, "RiderSyle_Steer2   - FORKED" },
    { VARTYPE_U32, { &gAIVar.raceAIBikeDetails[1].AIFlags }, "Force Overtake swerve" },
    { VARTYPE_F32, { &gSWERVE }, "SwerveAngle" },
    { VARTYPE_U32, { &gTIME }, "SwerveTime" }
};

/*
================
DebugOnScreenPrompt
================
*/
char DebugOnScreenPrompt(char *allowedChars, char *format, ...)
{
    char ch;
    char chAllow[16];
    char buf[256];
    va_list args;

    va_start(args, format);
    vsprintf(buf, format, args);

    strncpy(chAllow, allowedChars, 16);
    chAllow[15] = '\0';
    strupr(chAllow);

    for (;;) {
        DebugOnScreenMsg(0, buf);
        InputKeyboardGetAscii(&ch);
        if (ch) {
            ch = toupper(ch);
        }
        if (ch && strchr(chAllow, ch)) {
            break;
        }
    }

    return ch;
}

/*
================
LevelViewerResetCameratoOrigin
================
*/
void LevelViewerResetCameratoOrigin(void)
{
    sVec3 newpos;

    newpos.x = 0.0f;
    newpos.y = 0.0f;
    newpos.z = 0.0f;
    XG4CameraSetPos(0, &newpos);
}

/*
================
LevelViewerCameraSpeed
================
*/
void LevelViewerCameraSpeed(void)
{
    if (gLevelViewer.bMovementSpeedSlow == 1) {
        XG4CameraSetFreecamScale(XG4CAMERA_FREECAM_SCALE_SMALL);
    } else {
        XG4CameraSetFreecamScale(XG4CAMERA_FREECAM_SCALE_NORMAL);
    }
}

/*
================
LevelViewerLoad
================
*/
void LevelViewerLoad(void)
{
    s32 i;
    char checkfilename[255];
    sLevelList gPAULSLevelList[40] = {
        { "level0.lvl", 0 },
        { "level1.lvl", 0 },
        { "level2.lvl", 0 },
        { "level3.lvl", 0 },
        { "level4.lvl", 0 },
        { "level5.lvl", 0 },
        { "level6.lvl", 0 },
        { "level7.lvl", 0 },
        { "level8.lvl", 0 },
        { "level9.lvl", 0 },
        { "cycle0.lvl", 0 },
        { "cycle1.lvl", 0 },
        { "cycle2.lvl", 0 },
        { "cycle3.lvl", 0 },
        { "cycle4.lvl", 0 },
        { "cycle5.lvl", 0 },
        { "cycle6.lvl", 0 },
        { "cycle7.lvl", 0 },
        { "cycle8.lvl", 0 },
        { "cycle9.lvl", 0 },
        { "character0.lvl", 0 },
        { "character1.lvl", 0 },
        { "character2.lvl", 0 },
        { "character3.lvl", 0 },
        { "character4.lvl", 0 },
        { "character5.lvl", 0 },
        { "character6.lvl", 0 },
        { "character7.lvl", 0 },
        { "character8.lvl", 0 },
        { "character9.lvl", 0 },
        { "misc0.lvl", 0 },
        { "misc1.lvl", 0 },
        { "misc2.lvl", 0 },
        { "misc3.lvl", 0 },
        { "misc4.lvl", 0 },
        { "misc5.lvl", 0 },
        { "misc6.lvl", 0 },
        { "misc7.lvl", 0 },
        { "misc8.lvl", 0 },
        { "misc9.lvl", 0 }
    };

    sprintf(checkfilename, "X:\\dvdroot\\%s.lvl\\rbb\\ps2\\%s.rbb", gLevelViewer.level, gLevelViewer.level);

    XClear(3);
    DebugOnScreenMessage("Attemping to Load %s.lvl", gLevelViewer.level);
    XSwapBuffers();

    FMCloseAll();

    if (FMExists(checkfilename) == true) {
        GameChangeState(GAME_STATE_LEVEL_TERM);
        gLevelViewer.bLoad = true;

        for (i = 0; i < 40; i++) {
            gGameVar.raceInfo.levelNo = i;
            if (!strncmp(gLevelViewer.level, gPAULSLevelList[i].pFilename, strlen(gPAULSLevelList[i].pFilename) - 4)) {
                break;
            }
        }

        return;
    }

    XClear(3);
    DebugOnScreenMessage("Error Loading %s!", gLevelViewer.level);
    XSwapBuffers();
}

/*
================
RenderHUDTester
================
*/
void RenderHUDTester(void)
{
    sXSprite spr;

    if (gHUDTester.pHUD) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XDisable(X_DEPTH_TEST);

        spr.pos[0].x = 0.0f;
        spr.pos[0].y = 16.0f;
        spr.pos[0].z = 0.0f;

        spr.pos[1].x = 640.0f;
        spr.pos[1].y = 16.0f;
        spr.pos[1].z = 0.0f;

        spr.pos[3].x = 0.0f;
        spr.pos[3].y = 480.0f;
        spr.pos[3].z = 0.0f;

        spr.pos[2].x = 640.0f;
        spr.pos[2].y = 480.0f;
        spr.pos[2].z = 0.0f;

        spr.texture[0].x = 0.0f;
        spr.texture[0].y = 1.0f;

        spr.texture[1].x = 0.625f;
        spr.texture[1].y = 1.0f;

        spr.texture[3].x = 0.0f;
        spr.texture[3].y = 0.0f;

        spr.texture[2].x = 0.625f;
        spr.texture[2].y = 0.0f;

        spr.r = 255;
        spr.g = 255;
        spr.b = 255;
        spr.a = 255;

        XSetTexture(0, *gHUDTester.pHUD);
        XSprite(&spr);

        XDisable(X_BLEND);
        XEnable(X_DEPTH_TEST);
    }
}

/*
================
HUDTesterViewerLoad
================
*/
void HUDTesterViewerLoad(void)
{
    if (gHUDTester.pHUD) {
        ResFree((void **) &gHUDTester);
    }

    if (!gHUDTester.pHUD) {
        ResLoad(gHUDTester.filename, (void **) &gHUDTester, 0xFFFFFFFF);
    }
}

sVarInfo LevelViewerDebugVars[] = {
    { VARTYPE_FUNC, { LevelViewerResetCameratoOrigin }, "Centre Camera" },
    { VARTYPE_BOOL, { &gLevelViewer.bMovementSpeedSlow }, "Move Slow" },
    { VARTYPE_FUNC, { LevelViewerCameraSpeed }, "Update Camera Speed" },
    { VARTYPE_STRING, { &gLevelViewer.level }, "Filename" },
    { VARTYPE_FUNC, { LevelViewerLoad }, "- LOAD -" }
};

sVarInfo HUDTesterDebugVars[] = {
    { VARTYPE_BOOL, { &gHUDTester.bShowHUD }, "Display HUD Test" },
    { VARTYPE_STRING, { &gHUDTester.filename }, "Filename" },
    { VARTYPE_FUNC, { HUDTesterViewerLoad }, "- LOAD -" }
};

/*
================
DebugVarProcess
================
*/
static void DebugVarProcess(void)
{
    u8 keyCode;

    DebugKbdGetKeystroke(NULL, &keyCode, NULL, NULL);
    if (keyCode == 118) {
        DebugVarList(cameraDebugVars, 11, "Camera Params");
    }
    if (keyCode == 119) {
        DebugVarList(bikeLodDebugVars, 15, "Bike LOD Params");
    }
    if (keyCode == 120) {
        DebugVarList(controlsDebugVars, controlsNumDebugVars, "Input Curve Control");
    } else {
        if (keyCode == 121) {
            DebugVarList(fogVars, 8, "Fog Vars");
        } else {
            if (keyCode == 122) {
                DebugVarList(worldRenderVars, 19, "World Render Vars");
            } else {
                if (keyCode == 123) {
                    PhysicsStartEditor();
                } else {
                    if (keyCode == 117) {
                        DebugVarList(LevelViewerDebugVars, 5, "Level Viewer");
                    } else {
                        if (keyCode == 116) {
                            DebugVarList(HUDTesterDebugVars, 3, "HUD Viewer");
                        } else {
                            if (keyCode == 115) {
                                DebugVarList(aiDebugVars, 7, "AI Viewer");
                            }
                        }
                    }
                }
            }
        }
    }
    DebugVarRender();
}

/*
================
DebugKbdSetFocus
================
*/
bool DebugKbdSetFocus(char *szId)
{
    if (!szId) {
        szId = "";
    }
    strncpy(szDebugKbdOwnerId, szId, 32);
    szDebugKbdOwnerId[31] = '\0';
    return true;
}

/*
================
DebugKbdGetFocus
================
*/
char *DebugKbdGetFocus(void)
{
    return szDebugKbdOwnerId;
}

/*
================
DebugKbdGetAscii
================
*/
bool DebugKbdGetAscii(char *szCallerId, char *pAscii)
{
    u8 flags;
    u8 keyCode;
    char ch;
    bool result;

    if (!szCallerId) {
        szCallerId = "";
    }
    if (strcmp(szCallerId, szDebugKbdOwnerId)) {
        return false;
    }

    do {
        result = InputKeyboardGetKeystroke(&keyCode, &ch, &flags);
        if (result) {
            if (keyCode >= 96 && keyCode < 106) {
                ch = keyCode - 48;
            } else if (keyCode == 110) {
                ch = '.';
            }
            if (ch > 0) {
                *pAscii = ch;
                return true;
            }
        }
    } while (result);

    *pAscii = '\0';
    return false;
}

/*
================
DebugKbdGetKeystroke
================
*/
bool DebugKbdGetKeystroke(char *szCallerId, u8 *pKeyCode, char *pAscii, u8 *pFlags)
{
    u8 keyCode;
    char ch;

    if (!szCallerId) {
        szCallerId = "";
    }
    if (strcmp(szCallerId, szDebugKbdOwnerId)) {
        return false;
    }
    if (!pKeyCode) {
        pKeyCode = &keyCode;
    }
    if (!pAscii) {
        pAscii = &ch;
    }
    if (!InputKeyboardGetKeystroke(pKeyCode, pAscii, pFlags)) {
        return false;
    }

    if (*pKeyCode >= 96 && *pKeyCode < 106) {
        *pAscii = *pKeyCode - 48;
    } else if (*pKeyCode == 110) {
        *pAscii = '.';
    }
    return true;
}

/*
================
DebugVarFormat
================
*/
static int DebugVarFormat(sVarInfo *pVarInfo, char *buf)
{
    if (pVarInfo->pVoid) {
        switch (pVarInfo->type) {
        case VARTYPE_U8:
            return sprintf(buf, "%u", *(unsigned char *) pVarInfo->pVoid);
        case VARTYPE_U16:
            return sprintf(buf, "%u", *(unsigned short *) pVarInfo->pVoid);
        case VARTYPE_U32:
            return sprintf(buf, "%u", *(int *) pVarInfo->pVoid);
        case VARTYPE_S8:
            return sprintf(buf, "%i", *(char *) pVarInfo->pVoid);
        case VARTYPE_S16:
            return sprintf(buf, "%i", *(short *) pVarInfo->pVoid);
        case VARTYPE_S32:
            return sprintf(buf, "%i", *(int *) pVarInfo->pVoid);
        case VARTYPE_F32:
            return sprintf(buf, "%g", *(float *) pVarInfo->pVoid);
        case VARTYPE_BOOL:
            return sprintf(buf, "%s", *(int *) pVarInfo->pVoid ? "true" : "false");
        case VARTYPE_STRING:
            return sprintf(buf, "%s", pVarInfo->pVoid);
        case VARTYPE_FUNC:
            return sprintf(buf, "");
        }
    }
    return sprintf(buf, "");
}

/*
================
DebugVarSet
================
*/
static bool DebugVarSet(sVarInfo *pVarInfo, char *buf)
{
    unsigned int u;
    float f;
    int i;

    i = 0;
    u = 0;
    f = 0.0f;

    switch (pVarInfo->type) {
    case VARTYPE_U8:
        if (sscanf(buf, "%u", &u)) {
            *(char *) pVarInfo->pVoid = u;
            return true;
        }
        break;
    case VARTYPE_U16:
        if (sscanf(buf, "%u", &u)) {
            *(short *) pVarInfo->pVoid = u;
            return true;
        }
        break;
    case VARTYPE_U32:
        if (sscanf(buf, "%u", &u)) {
            *(int *) pVarInfo->pVoid = u;
            return true;
        }
        break;
    case VARTYPE_S8:
        if (sscanf(buf, "%i", &i)) {
            *(char *) pVarInfo->pVoid = i;
            return true;
        }
        break;
    case VARTYPE_S16:
        if (sscanf(buf, "%i", &i)) {
            *(short *) pVarInfo->pVoid = i;
            return true;
        }
        break;
    case VARTYPE_S32:
        if (sscanf(buf, "%i", &i)) {
            *(int *) pVarInfo->pVoid = i;
            return true;
        }
        break;
    case VARTYPE_F32:
        if (sscanf(buf, "%f", &f)) {
            *(float *) pVarInfo->pVoid = f;
            return true;
        }
        // fall through
    case VARTYPE_BOOL:
        if (!strcasecmp(buf, "ON") || !strcasecmp(buf, "TRUE") || !strcasecmp(buf, "YES") || atoi(buf)) {
            *(int *) pVarInfo->pVoid = 1;
        } else {
            *(int *) pVarInfo->pVoid = 0;
        }
        return true;
    case VARTYPE_STRING:
        strcpy(pVarInfo->pVoid, buf);
        return true;
    }
    return false;
}

/*
================
GetIncAmount
================
*/
static float GetIncAmount(float value)
{
    return pow(10.0, floor(log10(fabs((double) (value / 100.0f)))));
}

/*
================
DebugVarInc
================
*/
void DebugVarInc(sVarInfo *pVarInfo, int inc)
{
    float sign;
    float amount;

    if (inc > 0) {
        sign = 1.0f;
    } else {
        sign = -1.0f;
    }
    switch (pVarInfo->type) {
    case VARTYPE_U8:
        amount = 1.0f;
        *(u8 *) pVarInfo->pVoid += (u8) (sign * amount);
        break;
    case VARTYPE_U16:
        amount = GetIncAmount(*(u16 *) pVarInfo->pVoid);
        amount = amount > 1.0f ? amount : 1.0f;
        *(u16 *) pVarInfo->pVoid += (u16) (sign * amount);
        break;
    case VARTYPE_U32:
        amount = GetIncAmount(*(u32 *) pVarInfo->pVoid);
        amount = amount > 1.0f ? amount : 1.0f;
        *(u32 *) pVarInfo->pVoid += (u32) (sign * amount);
        break;
    case VARTYPE_S8:
        amount = GetIncAmount(*(s8 *) pVarInfo->pVoid);
        amount = amount > 1.0f ? amount : 1.0f;
        *(s8 *) pVarInfo->pVoid += (s8) (sign * amount);
        break;
    case VARTYPE_S16:
        amount = GetIncAmount(*(s16 *) pVarInfo->pVoid);
        amount = amount > 1.0f ? amount : 1.0f;
        *(s16 *) pVarInfo->pVoid += (s16) (sign * amount);
        break;
    case VARTYPE_S32:
        amount = GetIncAmount(*(s32 *) pVarInfo->pVoid);
        amount = amount > 1.0f ? amount : 1.0f;
        *(s32 *) pVarInfo->pVoid += (s32) (sign * amount);
        break;
    case VARTYPE_F32:
        amount = GetIncAmount(*(float *) pVarInfo->pVoid);
        *(float *) pVarInfo->pVoid += sign * amount;
        break;
    case VARTYPE_BOOL:
        *(int *) pVarInfo->pVoid = *(int *) pVarInfo->pVoid == 0;
        break;
    }
}

/*
================
DebugVarEditRender
================
*/
static void DebugVarEditRender(void)
{
    static u32 white = 0xFFFFFFFF;
    static u32 blue = 0xFF0000A0;
    static u32 black = 0xFF000000;
    u8 keyCode;
    u8 flags;
    char ch;

    if (!pVarEditStringPtr) {
        return;
    }

    while (DebugKbdGetKeystroke("VarEdit", &keyCode, &ch, &flags)) {
        switch (keyCode) {
        case 35:
            varEditCurPos = strlen(varEditBuffer);
            break;
        case 36:
            varEditCurPos = 0;
            break;
        case 39:
            if (flags & 1 & 0xFF) {
                varEditCurPos = strlen(varEditBuffer);
            } else if (varEditCurPos < (int) strlen(varEditBuffer)) {
                varEditCurPos++;
            }
            break;
        case 37:
            if (flags & 1 & 0xFF) {
                varEditCurPos = 0;
            } else if (varEditCurPos > 0) {
                varEditCurPos--;
            }
            break;
        case 8:
            if (varEditCurPos > 0) {
                memmove(szDebugKbdOwnerId + varEditCurPos + 31, varEditBuffer + varEditCurPos,
                        strlen(varEditBuffer + varEditCurPos) + 1);
                varEditCurPos--;
            }
            break;
        case 46:
            if (varEditCurPos < (int) strlen(varEditBuffer)) {
                memmove(varEditBuffer + varEditCurPos, varEditBuffer + varEditCurPos + 1,
                        strlen(varEditBuffer + varEditCurPos));
            }
            break;
        case 13:
        case 108:
            strcpy(pVarEditStringPtr, varEditBuffer);
            if (pVarEditCompleteFlag) {
                *pVarEditCompleteFlag = true;
            }
            // fall through
        case 27:
            DebugKbdSetFocus(varEditOldFocus);
            pVarEditLabel = NULL;
            pVarEditStringPtr = NULL;
            varEditBuffer[0] = '\0';
            varEditSize = 0;
            pVarEditCompleteFlag = NULL;
            varEditPosX = 0;
            varEditPosY = 0;
            varEditCurPos = 0;
            break;
        default:
            if (ch && (int) strlen(varEditBuffer) < varEditSize - 1) {
                memmove(varEditBuffer + varEditCurPos + 1, varEditBuffer + varEditCurPos,
                        strlen(varEditBuffer + varEditCurPos) + 1);
                varEditBuffer[varEditCurPos] = ch;
                varEditCurPos++;
            }
            break;
        }
    }
    if (!pVarEditStringPtr) {
        return;
    }

    ConDrawRectEx(varEditPosX, varEditPosY, varEditLabelSize + 1 + varEditSize, 1, blue, 2);
    FontSetColour(white);
    ConPrint(varEditPosX, varEditPosY, false, pVarEditLabel);

    ConDrawRect(varEditPosX + varEditLabelSize + 1, varEditPosY, varEditSize, 1, white);
    FontSetColour(black);
    ConPrint(varEditPosX + varEditLabelSize + 1, varEditPosY, false, varEditBuffer);
    if ((int) ((gGameVar.sysTime / 500000) & 1) != 0) {
        FontSetOffset(-7.0f, 0.0f);
        ConPrint(varEditPosX + varEditLabelSize + 1 + varEditCurPos, varEditPosY, false, "|");
        FontSetOffset(0.0f, 0.0f);
    }
}

/*
================
DebugKbgEmulateVarListKeyStroke
================
*/
static bool DebugKbgEmulateVarListKeyStroke(u8 *pKeyCode, char *pCh, u8 *pFlags)
{
    static u8 emulateOldKey;
    static u32 emulateLastTime;

    *pKeyCode = 0;
    *pCh = '\0';
    *pFlags = 0;

    if (strcmp(DebugKbdGetFocus(), "VarList")) {
        return false;
    }
    if ((int) GetTimeMS() - emulateLastTime >= 251) {
        emulateOldKey = 0;
    }
    if (InputPadIsButtonHeld(1, PAD_STICK1_DOWN) && emulateOldKey != 40) {
        *pKeyCode = 40;
        emulateOldKey = 40;
        emulateLastTime = GetTimeMS();
        return true;
    } else {
        if (InputPadIsButtonHeld(1, PAD_STICK1_UP) && emulateOldKey != 38) {
            *pKeyCode = 38;
            emulateOldKey = 38;
            emulateLastTime = GetTimeMS();
            return true;
        } else {
            if (InputPadIsButtonHeld(1, PAD_SQUARE) && emulateOldKey != 107) {
                *pKeyCode = 107;
                emulateOldKey = 107;
                emulateLastTime = GetTimeMS();
                return true;
            } else {
                if (InputPadIsButtonHeld(1, PAD_CIRCLE) && emulateOldKey != 109) {
                    *pKeyCode = 109;
                    emulateOldKey = 109;
                    emulateLastTime = GetTimeMS();
                    return true;
                } else {
                    if (InputPadIsButtonHeld(1, PAD_TRIANGLE) && emulateOldKey != 27) {
                        *pKeyCode = 27;
                        emulateOldKey = 27;
                        emulateLastTime = GetTimeMS();
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

/*
================
DebugVarListRender
================
*/
static void DebugVarListRender(void)
{
    static u32 cyan = 0xFF80FFFF;
    static u32 white = 0xFFFFFFFF;
    static u32 blue = 0xFF0000A0;
    static u32 grey = 0xFFA0A0A0;
    static u32 black = 0xFF000000;
    char buf[128];
    u8 keyCode;
    u8 flags;
    char ch;
    int i;

    if (varListItemCount == 0) {
        return;
    }

    if (bVarListEditDone) {
        DebugVarSet(varListSelected + pVarListItems, varListEditBuffer);
        bVarListEditDone = false;
        DebugKbdSetFocus("VarList");
    }

    while (DebugKbdGetKeystroke("VarList", &keyCode, &ch, &flags)
            || DebugKbgEmulateVarListKeyStroke(&keyCode, &ch, &flags)) {
        switch (keyCode) {
        case 38:
            if (varListSelected > 0) {
                varListSelected--;
            }
            break;
        case 40:
            if (varListItemCount - 1 > varListSelected) {
                varListSelected++;
            }
            break;
        case 33:
            varListSelected = 0;
            break;
        case 34:
            varListSelected = varListItemCount - 1;
            break;
        case 45:
        case 107:
        case 187:
            DebugVarInc(varListSelected + pVarListItems, 1);
            break;
        case 46:
        case 109:
        case 189:
            DebugVarInc(varListSelected + pVarListItems, -1);
            break;
        case 13:
        case 108:
            if (pVarListItems[varListSelected].type == VARTYPE_FUNC) {
                pVarListItems[varListSelected].pFunc();
            } else {
                DebugVarFormat(varListSelected + pVarListItems, varListEditBuffer);
                DebugVarEdit(3, varListSelected + 3, pVarListItems[varListSelected].label, varListLabelWidth,
                        varListEditBuffer, 16, &bVarListEditDone);
            }
            break;
        case 27:
            DebugKbdSetFocus(NULL);
            pVarListItems = NULL;
            varListItemCount = 0;
            varListSelected = 0;
            break;
        }
    }

    ConDrawRect(3, 2, varListLabelWidth + 17, 1, grey);
    FontSetColour(black);
    ConPrint(3, 2, false, szVarListCaption);

    for (i = 0; i < varListItemCount; i++) {
        DebugVarFormat(i + pVarListItems, buf);
        if (varListSelected == i) {
            ConDrawRect(3, i + 3, varListLabelWidth + 17, 1, blue);
            FontSetColour(white);
            ConPrintf(3, i + 3, false, "%-*s %s", varListLabelWidth, pVarListItems[i].label, buf);
        } else {
            FontSetColour(cyan);
            ConPrintf(3, i + 3, false, "%-*s %s", varListLabelWidth, pVarListItems[i].label, buf);
        }
    }
}

/*
================
DebugVarRender
================
*/
bool DebugVarRender(void)
{
    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);
    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(0.416f);
    FontSetZoom(1.2f);
    FontSetHorizSpacing(-3);

    DebugVarListRender();

    DebugVarEditRender();

    return false;
}

/*
================
DebugVarEdit
================
*/
bool DebugVarEdit(int x, int y, char *pLabel, int labelLen, char *varString, int strSize, bool *pCompleteFlag)
{
    UASSERT(1952, pLabel);
    UASSERT(1953, !pVarEditStringPtr);
    UASSERT(1954, strSize<sizeof(varEditBuffer));
    UASSERT(1955, (int)strlen(varString)<strSize);
    pVarEditLabel = pLabel;
    pVarEditStringPtr = varString;
    strcpy(varEditBuffer, pVarEditStringPtr);
    varEditSize = strSize;
    if (labelLen <= 0) {
        labelLen = strlen(pLabel);
    }
    varEditLabelSize = labelLen;
    pVarEditCompleteFlag = pCompleteFlag;
    varEditPosX = x;
    varEditPosY = y;
    varEditCurPos = strlen(varEditBuffer);
    strcpy(varEditOldFocus, DebugKbdGetFocus());
    DebugKbdSetFocus("VarEdit");
    return true;
}

/*
================
DebugVarList
================
*/
bool DebugVarList(sVarInfo *pVars, int numVars, char *szCaption)
{
    int i;
    int len;

    strncpy(szVarListCaption, szCaption, 32);
    szVarListCaption[31] = '\0';
    pVarListItems = pVars;
    varListItemCount = numVars;
    varListSelected = 0;

    varListLabelWidth = 0;
    for (i = 0; i < varListItemCount; i++) {
        len = strlen(pVarListItems[i].label);
        if (len > varListLabelWidth) {
            varListLabelWidth = len;
        }
    }
    DebugKbdSetFocus("VarList");
    return true;
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sHUDTester gHUDTester;
