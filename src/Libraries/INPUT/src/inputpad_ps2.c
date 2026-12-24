// inputpad_ps2.c -- the pads: reads sticks and buttons and drives the vibration motors (PS2)

#include "common.h"
#include "input.h"

static void PadEffectAbrasion(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PadEffectScrape(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PadEffectFiring1(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PadEffectImpact(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PadEffectCollision(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PadEffectNop(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time);
static void PS2UpdateRumbleEffects(void);
static bool InputPadStateMachine(int pad);
static int RequestAnalogueMode(int pad, int slot);
static int RequestRumbleMode(int pad, int slot);
static int RequestPressureMode(int pad, int slot);
static inline s8 Scale127(int value, int scale256);

static u8 gPadActAlign[6] = { 0, 1, 255, 255, 255, 255 };
static sRumbleInfo gPadRumble[2];
static u32 gPadCaps[2];
static int gPadState[2];
static u8 gPadActBuffer[2][6];
static u_long128 gPadDmaBuffer1[16];
static u_long128 gPadDmaBuffer2[16];

/*
================
InputPadInit2
================
*/
bool InputPadInit2(void)
{
    int result;

    memset(gPadActBuffer, 0, sizeof(gPadActBuffer));

    result = scePadInit(0);
    UASSERT(54, result);

    result = scePadPortOpen(0, 0, gPadDmaBuffer1);
    UASSERT(57, result);

    result = scePadPortOpen(1, 0, gPadDmaBuffer2);
    UASSERT(60, result);

    LogitechSupportInit();

    return true;
}

/*
================
InputPadTerm2
================
*/
bool InputPadTerm2(void)
{
    LogitechSupportTerm();

    scePadPortClose(0, 0);
    scePadPortClose(1, 0);
    scePadEnd();

    return true;
}

/*
================
InputPadUpdateState2
================
*/
bool InputPadUpdateState2(void)
{
    static const u8 ps2ButtonOrder[16] = { 25, 22, 23, 24, 2, 1, 3, 0, 20, 21, 18, 19, 15, 14, 12, 13 };
    static const u8 ps2PressureOrder[12] = { 1, 0, 2, 3, 15, 14, 12, 13, 18, 19, 20, 21 };
    u16 pressedBits;
    sPs2PadData *pPs2Pad;
    sInputPadState *pOurPad;
    int padNo;
    int result;
    int i;
    int index;
    int pressure;
    int x;
    int y;

    for (padNo = 0; padNo < 2; padNo++) {
        pOurPad = &gInputPad[padNo];
        pPs2Pad = (sPs2PadData *) (padNo == 0 ? gPadDmaBuffer1 : gPadDmaBuffer2);

        result = InputPadStateMachine(padNo);

        if (result == 0) {
            pOurPad->caps = 0;
        } else {
            pOurPad->caps = gPadCaps[padNo];

            result = scePadRead(padNo, 0, (unsigned char *) pPs2Pad);
            if (result == 0) {
                memset(pPs2Pad, 0, 4);
                pPs2Pad->releasedButtons = -1;
            }

            pressedBits = ~pPs2Pad->releasedButtons;

            for (i = 0; i < 16; i++) {
                index = ps2ButtonOrder[i];
                if ((pressedBits >> i) & 1) {
                    pOurPad->buttonState[index] = 1;
                }
            }

            if (pOurPad->caps & 8) {
                for (i = 0; i < 12; i++) {
                    index = ps2PressureOrder[i];
                    pressure = pPs2Pad->pressure[i];

                    pOurPad->buttonAnalogue[index] = pressure;
                    if (pressure >= 200) {
                        pOurPad->buttonState[index] |= 2;
                    }
                }
            }

            if (pOurPad->caps & 2) {
                x = pPs2Pad->stick1X - 127;
                y = 128 - pPs2Pad->stick1Y;
                if (x > 0) {
                    x--;
                }
                if (y > 0) {
                    y--;
                }
                pOurPad->stick[0][0] = Scale127(x, 280);
                pOurPad->stick[0][1] = Scale127(y, 280);

                x = pPs2Pad->stick2X - 127;
                y = 128 - pPs2Pad->stick2Y;
                if (x > 0) {
                    x--;
                }
                if (y > 0) {
                    y--;
                }
                pOurPad->stick[1][0] = Scale127(x, 280);
                pOurPad->stick[1][1] = Scale127(y, 280);
            }
        }
    }

    PS2UpdateRumbleEffects();

    LogitechUpdateState();

    return true;
}

/*
================
InputPadStopAllEffects2
================
*/
bool InputPadStopAllEffects2(void)
{
    int pad;

    for (pad = 0; pad < 2; pad++) {
        gPadActBuffer[pad][0] = 0;
        gPadActBuffer[pad][1] = 0;
        scePadSetActDirect(pad, 0, gPadActBuffer[pad]);
    }

    LogitechStopAllEffects();

    return true;
}

/*
================
PadEffectAbrasion
================
*/
static void PadEffectAbrasion(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
    int i = (pEffect->intensity >> 1);

    if (pEffect->playtime && pEffect->playtime < 1000) {
        pRumbler->small += (1000 - pEffect->playtime) * i / 1000;
    }
}

/*
================
PadEffectScrape
================
*/
static void PadEffectScrape(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
    int i = (pEffect->intensity >> 1);

    if (pEffect->playtime && pEffect->playtime < 1000) {
        pRumbler->small += (1000 - pEffect->playtime) * i / 1000;
        pRumbler->large += (1000 - pEffect->playtime) * i / 1000;
    }
}

/*
================
PadEffectFiring1
================
*/
static void PadEffectFiring1(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
    int i = (pEffect->intensity >> 1) & 0xFF;

    if (pEffect->playtime == 0 && pRumbler->firingStartTime) {
        pRumbler->firingStartTime = 0;
    } else {
        if (pEffect->playtime == 1 && pRumbler->firingStartTime == 0) {
            pRumbler->firingStartTime = time;
        } else {
            if (pEffect->playtime && pEffect->playtime < 500U) {
                time = abs(pRumbler->firingStartTime - time);
                if (((time / 50) & 3) == 3) {
                    pRumbler->small += i;
                }
            }
        }
    }
}

/*
================
PadEffectImpact
================
*/
static void PadEffectImpact(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
    int i = pEffect->intensity;

    if (pEffect->playtime && pEffect->playtime < 500) {
        pRumbler->large += (500 - pEffect->playtime) * i / 500;
        pRumbler->small += (500 - pEffect->playtime) * i / 500;
    }
}

/*
================
PadEffectCollision
================
*/
static void PadEffectCollision(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
    int i = pEffect->intensity;

    if (pEffect->playtime == 0 && pRumbler->collisionStartTime) {
        pRumbler->collisionStartTime = 0;
    } else {
        if (pEffect->playtime == 1 && pRumbler->collisionStartTime == 0) {
            pRumbler->collisionStartTime = time;
        } else {
            if (pEffect->playtime && pEffect->playtime < 1000U) {
                time = abs(pRumbler->collisionStartTime - time);
                if (((time / 100) & 3) != 3) {
                    pRumbler->large += i;
                    pRumbler->small += i / 2;
                } else {
                    pRumbler->small += i;
                }
            }
        }
    }
}

/*
================
PadEffectNop
================
*/
static void PadEffectNop(sRumbleInfo *pRumbler, sInputPadEffectInfo *pEffect, int time)
{
}

static struct { eInputPadEffect effect; void (*func)(); } EffectList[] = {
    { PAD_EFFECT_ABRASION, PadEffectAbrasion },
    { PAD_EFFECT_SCRAPE, PadEffectScrape },
    { PAD_EFFECT_FIRING1, PadEffectFiring1 },
    { PAD_EFFECT_NOCENTERING, PadEffectNop },
    { PAD_EFFECT_OFFSETCENTER, PadEffectNop },
    { PAD_EFFECT_IMPACT, PadEffectImpact },
    { PAD_EFFECT_COLLISION, PadEffectCollision }
};

/*
================
PS2UpdateRumbleEffects
================
*/
static void PS2UpdateRumbleEffects(void)
{
    static s16 accumulator[2];
    sRumbleInfo *pRumblerInfo;
    sInputPadStateEx *pPadEx;
    int time;
    int padNo;
    int i;
    int large;
    int small;

    time = gInputPadVar.lastUpdateTimeMS;

    for (padNo = 0; padNo < 2; padNo++) {
        pRumblerInfo = &gPadRumble[padNo];

        pRumblerInfo->large = 0;
        pRumblerInfo->small = 0;

        pPadEx = &gInputPadEx[padNo];
        if (pPadEx->bRumble) {
            for (i = 0; i < 7; i++) {
                EffectList[i].func(pRumblerInfo, &pPadEx->effectState[EffectList[i].effect], time);
            }
        }
    }

    for (padNo = 0; padNo < 2; padNo++) {
        large = gPadRumble[padNo].large;
        large = MAX(0, MIN(255, large));

        small = gPadRumble[padNo].small;
        small = MAX(0, MIN(255, small));

        gPadActBuffer[padNo][1] = large;

        accumulator[padNo] += small;
        if (accumulator[padNo] >= 255) {
            accumulator[padNo] -= 255;
            gPadActBuffer[padNo][0] = 255;
        } else {
            gPadActBuffer[padNo][0] = 0;
        }

        scePadSetActDirect(padNo, 0, gPadActBuffer[padNo]);
    }
}

/*
================
InputPadStateMachine
================
*/
static bool InputPadStateMachine(int pad)
{
    int slot = 0;
    sInputPadState *pOurPad;
    eScePadState padstate;
    int type;
    int result;

    UASSERT(418, pad<2);
    pOurPad = &gInputPad[pad];

    padstate = scePadGetState(pad, slot);
    if (padstate == _scePadStateDiscon) {
        gPadState[pad] = 0;
        gPadActBuffer[pad][0] = 0;
        gPadActBuffer[pad][1] = 0;
        gPadCaps[pad] = 0;
    }

    switch (gPadState[pad]) {
    case 0:
        if (padstate == _scePadStateStable || padstate == _scePadStateFindCTP1) {
            type = scePadInfoMode(pad, slot, 2, 0);
            if (type == 0) {
                type = scePadInfoMode(pad, slot, 1, 0);
            }
            switch (type) {
            case 4:
                gPadState[pad] = RequestAnalogueMode(pad, 0);
                gPadCaps[pad] |= 1;
                break;
            case 7:
                gPadState[pad] = RequestRumbleMode(pad, 0);
                gPadCaps[pad] |= 3;
                break;
            default:
                gPadState[pad] = 0;
                gPadCaps[pad] = 0;
                break;
            }
        }
        break;
    case 1:
        gPadState[pad] = RequestAnalogueMode(pad, 0);
        break;
    case 2:
        result = scePadGetReqState(pad, 0);
        if (result == 1) {
            gPadState[pad] = RequestAnalogueMode(pad, 0);
        } else {
            if (result == 0) {
                gPadCaps[pad] |= 2;
                UASSERT(489, scePadInfoMode(pad,slot,InfoModeCurExID,0)==PS2_TYPE_ANALOGUE);

                gPadState[pad] = RequestRumbleMode(pad, 0);
            }
        }
        break;
    case 3:
        gPadState[pad] = RequestRumbleMode(pad, 0);
        break;
    case 4:
        result = scePadGetReqState(pad, 0);
        if (result == 1) {
            gPadState[pad] = RequestRumbleMode(pad, 0);
        } else {
            if (result == 0) {
                gPadCaps[pad] |= 0x10;

                gPadState[pad] = RequestPressureMode(pad, 0);
            }
        }
        break;
    case 5:
        gPadState[pad] = RequestPressureMode(pad, 0);
        break;
    case 6:
        result = scePadGetReqState(pad, 0);
        if (result == 1) {
            gPadState[pad] = RequestPressureMode(pad, 0);
        } else {
            if (result == 0) {
                gPadCaps[pad] |= 8;

                gPadState[pad] = 7;
            }
        }
        break;
    case 7:
        gPadState[pad] = 8;
        // fall through
    case 8:
        return true;
    }
    return false;
}

/*
================
RequestAnalogueMode
================
*/
static int RequestAnalogueMode(int pad, int slot)
{
    if (!scePadInfoMode(pad, slot, 4, -1)) {
        return 7;
    }

    if (scePadSetMainMode(pad, slot, 1, 3)) {
        return 2;
    }

    return 1;
}

/*
================
RequestRumbleMode
================
*/
static int RequestRumbleMode(int pad, int slot)
{
    if (!scePadInfoAct(pad, slot, -1, 0)) {
        return 5;
    }

    if (scePadSetActAlign(pad, slot, gPadActAlign) == 1) {
        return 4;
    }

    return 3;
}

/*
================
RequestPressureMode
================
*/
static int RequestPressureMode(int pad, int slot)
{
    if (scePadInfoPressMode(pad, slot) != 1) {
        return 7;
    }

    if (scePadEnterPressMode(pad, slot) == 1) {
        return 6;
    }

    return 5;
}

/*
================
Scale127
================
*/
static inline s8 Scale127(int value, int scale256)
{
    value = value * scale256 / 256;

    if (value > 127) {
        return 127;
    }
    if (value < -127) {
        return -127;
    }
    return value;
}
