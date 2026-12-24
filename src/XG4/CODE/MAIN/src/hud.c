// hud.c -- drawing functions of the race's display: graphics, numbers, areas and text

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

sLevelViewer gLevelViewer;
u8 gAIDEBUG_BreakPoint;
s32 gHudCurrWep;
s32 gHudDispWep;

s32 gHudPosition = 1;

s32 gHudSpeed = 785;

u32 gHudTimer = 0;

u32 gHudGameTimeMS = 0;

u8 gHudTransparency = 255;

u8 gHudR = 255;

u8 gHudG = 255;

u8 gHudB = 255;

/*
================
HudTimeToText
================
*/
static void HudTimeToText(char *text, u32 ms)
{
    u32 mins;
    u32 secs;
    u32 huns;

    huns = ms / 10 % 100;
    secs = ms / 1000 % 60;
    mins = ms / 60000;

    sprintf(text, "%02d:%02d:%02d", mins, secs, huns);
}

/*
================
HudSetTransparency
================
*/
void HudSetTransparency(u8 t)
{
    gHudTransparency = t;
}

/*
================
HudSetColor
================
*/
void HudSetColor(u8 r, u8 g, u8 b)
{
    gHudR = r;
    gHudG = g;
    gHudB = b;
}

/*
================
HudGraphic
================
*/
void HudGraphic(int graphicId, int x, int y)
{
    sXSprite spr;
    s32 tw;
    s32 th;

    XSetTexture(0, gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);
    tw = XTextureGetWidth(gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);
    th = XTextureGetHeight(gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);

    spr.pos[0].x = x;
    spr.pos[0].y = y;
    spr.pos[0].z = 1.0f;

    spr.pos[1].x = x + tw;
    spr.pos[1].y = y;
    spr.pos[1].z = 1.0f;

    spr.pos[2].x = x + tw;
    spr.pos[2].y = y + th;
    spr.pos[2].z = 1.0f;

    spr.pos[3].x = x;
    spr.pos[3].y = y + th;
    spr.pos[3].z = 1.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = th + 0.0f;

    spr.texture[1].x = tw + 0.0f;
    spr.texture[1].y = th + 0.0f;

    spr.texture[2].x = tw + 0.0f;
    spr.texture[2].y = 0.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.r = gHudR;
    spr.g = gHudG;
    spr.b = gHudB;
    spr.a = gHudTransparency;

    XSprite(&spr);
}

/*
================
HudGraphic2
================
*/
void HudGraphic2(int graphicId, int x0, int y0, int x1, int y1)
{
    sXSprite spr;
    s32 tw;
    s32 th;

    XSetTexture(0, gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);
    tw = XTextureGetWidth(gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);
    th = XTextureGetHeight(gLevelVar.pLevelRes->pHud->pList->pTextureList[graphicId]);

    spr.pos[0].x = x0;
    spr.pos[0].y = y0;
    spr.pos[0].z = 1.0f;

    spr.pos[1].x = x1;
    spr.pos[1].y = y0;
    spr.pos[1].z = 1.0f;

    spr.pos[2].x = x1;
    spr.pos[2].y = y1;
    spr.pos[2].z = 1.0f;

    spr.pos[3].x = x0;
    spr.pos[3].y = y1;
    spr.pos[3].z = 1.0f;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = th + 0.0f;

    spr.texture[1].x = tw + 0.0f;
    spr.texture[1].y = th + 0.0f;

    spr.texture[2].x = tw + 0.0f;
    spr.texture[2].y = 0.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.r = 255;
    spr.g = 255;
    spr.b = 255;
    spr.a = gHudTransparency;

    XSprite(&spr);
}

/*
================
HudNumBig
================
*/
void HudNumBig(char *pString, f32 x, f32 y)
{
    s32 num;

    y -= 6.0f;

    while (*pString) {
        num = *pString - 48;
        num <<= 1;

        if (*pString != ' ') {
            HudGraphic(num + 1, x, y);
        }

        pString++;
        x += 16.0f;
    }
}

/*
================
HudNumSml
================
*/
void HudNumSml(char *pString, f32 x, f32 y)
{
    s32 num;

    y -= 2.0f;

    while (*pString) {
        if (*pString == '.') {
            num = 105;
        } else {
            num = *pString - 48;
            num <<= 1;
        }

        HudGraphic(num, x, y);

        pString++;
        x += 10.0f;
    }
}

/*
================
HudArea
================
*/
void HudArea(f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3, f32 z)
{
    sXSprite spr;

    XSetTexture(0, NULL);

    spr.pos[0].x = x0;
    spr.pos[0].y = y0;
    spr.pos[0].z = z;

    spr.pos[1].x = x1;
    spr.pos[1].y = y1;
    spr.pos[1].z = z;

    spr.pos[2].x = x2;
    spr.pos[2].y = y2;
    spr.pos[2].z = z;

    spr.pos[3].x = x3;
    spr.pos[3].y = y3;
    spr.pos[3].z = z;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 1.0f;

    spr.texture[1].x = 1.0f;
    spr.texture[1].y = 1.0f;

    spr.texture[2].x = 1.0f;
    spr.texture[2].y = 0.0f;

    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    spr.r = 255;
    spr.g = 255;
    spr.b = 255;
    spr.a = 0;

    XSprite(&spr);
}

/*
================
HudText
================
*/
void HudText(s32 x, s32 y, char *string)
{
}

/*
================
HudInit
================
*/
void HudInit(void)
{
}

/*
================
HudTerm
================
*/
void HudTerm(void)
{
}

/*
================
HudWeapon
================
*/
void HudWeapon(s32 num, s32 state, s32 gfxBase, s32 gfxStill)
{
    f32 x0;
    f32 y0;
    s32 gfxId;

    if (num == gHudCurrWep) {
        state = 1;
    } else {
        state = 2;
    }

    x0 = num * 32.0f + 40.0f;
    y0 = 16.0f;

    if (state == 2) {
        HudSetTransparency(128);
    } else {
        HudSetTransparency(255);
    }

    if (gHudCurrWep == num) {
        state = 1;
    }

    if (state == 1) {
        gfxId = gfxBase;
    } else {
        gfxId = gfxStill;
    }

    HudGraphic2(gfxId, x0, y0, (x0 + 32.0f), (y0 + 32.0f));
}

/*
================
HudUpdate
================
*/
void HudUpdate(sGameClass *pGameVar)
{
    gHudTimer += pGameVar->numFramesElapsed;
    gHudGameTimeMS = (pGameVar->gameTime / 1000);
}

/*
================
HudRender
================
*/
void HudRender(void)
{
    f32 revs = 0.5f;
    f32 shieldEnergy = 0.5f;
    f32 bodyEnergy = 0.5f;
    f32 weaponEnergy = 0.5f;
    sCycle *pCycle;
    s32 lap;
    u32 time;
    char text[20];

    if (!gLevelVar.pLevelRes->pHud) {
        return;
    }

    HudSetColor(255, 255, 255);

    pCycle = CycleGetCycle(0);
    gHudSpeed = (pCycle->physics.speed * 225.0f);
    revs = 1.0f - pCycle->physics.thrust;

    weaponEnergy = pCycle->status.weaponEnergy / pCycle->status.weaponMax;
    shieldEnergy = pCycle->status.shieldEnergy / pCycle->status.shieldMax;
    bodyEnergy = pCycle->status.bodyEnergy / pCycle->status.bodyMax;

    gHudCurrWep = pCycle->items.points - 1;

    gHudDispWep = gHudCurrWep - 5;
    if (gHudDispWep < 0) {
        gHudDispWep = 0;
    }

    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);

    XTexClamp(X_CLAMP_CLAMP);

    XDisable(X_DEPTH_TEST);

    HudWeapon(0, 1, 69, 82);
    HudWeapon(1, 2, 310, 321);
    HudWeapon(2, 0, 281, 294);
    HudWeapon(3, 2, 238, 250);
    HudWeapon(4, 2, 345, 357);
    HudWeapon(5, 2, 174, 186);
    HudWeapon(6, 2, 55, 68);
    HudWeapon(7, 2, 267, 280);
    HudWeapon(8, 2, 121, 134);
    HudWeapon(9, 2, 204, 216);
    HudWeapon(10, 2, 138, 149);
    HudWeapon(11, 2, 20, 32);
    HudWeapon(12, 2, 296, 308);
    HudWeapon(13, 2, 107, 120);
    HudWeapon(14, 2, 152, 165);
    HudWeapon(15, 2, 224, 237);
    HudWeapon(16, 2, 91, 103);

    XDisable(X_BLEND);

    XTexClamp(X_CLAMP_REPEAT);

    XEnable(X_DEPTH_TEST);

    ConSetFont(*gFontVar.pResidentFonts->ppFontList);
    FontSetWidthScale(0.416f);
    FontSetZoom(1.2f);
    FontSetHorizSpacing(-3);
    FontSetColour(0xFFD0D0FF);

    lap = pCycle->raceInfo.lap;
    ConPrintf(3, 6, false, "Lap: %d", lap);

    time = gHudGameTimeMS;
    if (lap >= 2) {
        time -= pCycle->raceInfo.lapTimes[lap - 1].splitTime[0];
    }
    HudTimeToText(text, time);
    ConPrintf(3, 7, false, "Time: %s", text);
}
