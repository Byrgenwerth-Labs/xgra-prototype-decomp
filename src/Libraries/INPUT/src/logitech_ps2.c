// logitech_ps2.c -- Logitech's USB steering wheels: finds them, reads them and plays the force feedback (PS2)

#include "common.h"
#include "input.h"

static bool LogitechStopDeviceEffects(int devNo, bool bDelete);
static bool LogitechDeviceDetect(void);
static bool LogitechInitDevice(sLGDevice *pLGDevice);
static void PadEffectAbrasion(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectScrape(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectImpact(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectCollision(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectFiring1(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectNoCenter(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static void PadEffectOffsetCenter(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time);
static bool LogitechUpdateEffects(void);
static bool PlaySpringForce(sLGDevice *pLGDevice, int magnitude, int offset);
static bool PlayConstantForce(sLGDevice *pLGDevice, int magnitude, int direction, int time);
static bool PlaySquareForce(sLGDevice *pLGDevice, int magnitude, int direction, int time, int period);

static sLGDevice lgDevice[2];
static bool bLGSupport;

/*
================
LogitechSupportInit
================
*/
bool LogitechSupportInit(void)
{
    if (sceSifSearchModuleByName("LgDev_tb_rb_Driver") >= 0) {
        UASSERT(116, sceSifSearchModuleByName("USB_driver")>=0);

        lgDevInit();
        bLGSupport = true;
        memset(lgDevice, 0, sizeof(lgDevice));
        lgDevice[0].handle = -1;
        lgDevice[1].handle = -1;
        return true;
    }
    bLGSupport = false;

    printf("InputPadInit2() \"LGDev.IRX\" not detected - Logitech device support disabled.\n");

    return false;
}

/*
================
LogitechSupportTerm
================
*/
bool LogitechSupportTerm(void)
{
    int result;
    int devNo;

    for (devNo = 0; devNo < 2; devNo++) {
        if (lgDevice[devNo].handle != -1) {
            LogitechStopDeviceEffects(devNo, true);
            result = lgDevClose(lgDevice[devNo].handle);
            UASSERT(142, result==LG_SUCCESS);
        }
        memset(&lgDevice[devNo], 0, sizeof(lgDevice[devNo]));
        lgDevice[devNo].handle = -1;
    }
    bLGSupport = false;

    return true;
}

/*
================
LogitechUpdateState
================
*/
bool LogitechUpdateState(void)
{
    static const u8 lgPs2ButtonOrder[10] = { 12, 13, 14, 15, 24, 25, 18, 19, 20, 21 };
    static u8 lgJoyButtonOrder[7] = { 12, 13, 14, 15, 16, 17, 18 };
    static u8 lgGTButtonOrder[8] = { 22, 23, 18, 19, 20, 21, 24, 25 };
    lgDevPosition *pLGPad;
    sInputPadState *pPad;
    eInputPadButton index;
    int devNo;
    int result;
    unsigned int pressedBits;
    unsigned char pov;
    int i;
    int x;
    int y;

    if (bLGSupport == false) {
        return true;
    }
    LogitechDeviceDetect();

    for (devNo = 0; devNo < 2; devNo++) {
        pPad = &gInputPad[devNo + 2];

        pLGPad = &lgDevice[devNo].data;

        result = -1;
        if (lgDevice[devNo].type == 17 || lgDevice[devNo].type == 18 || lgDevice[devNo].type == '!'
                || lgDevice[devNo].type == '"') {
            result = lgDevRead(lgDevice[devNo].handle, 1, pLGPad);
        }

        if (result == 0 && pLGPad->Status != 255) {
            pPad->caps = 35;
            if (lgDevice[devNo].type == 17) {
                pPad->caps |= 0x40;
            } else if (lgDevice[devNo].type == 18) {
                pPad->caps |= 0xC0;
            } else if (lgDevice[devNo].type == '!') {
                pPad->caps |= 0x100;
            } else if (lgDevice[devNo].type == '"') {
                pPad->caps |= 0x300;
            }

            pov = pLGPad->POV0;
            if (pov != 255) {
                if (pov < 2 || pov >= 7) {
                    pPad->buttonState[2] = 1;
                }
                if (pov >= 3 && pov < 6) {
                    pPad->buttonState[3] = 1;
                }
                if (pov && pov < 4) {
                    pPad->buttonState[1] = 1;
                }
                if (pov >= 5 && pov < 8) {
                    pPad->buttonState[0] = 1;
                }
            }

            x = pLGPad->X1 - 127;
            y = 128 - pLGPad->Y1;
            if (x > 0) {
                x--;
            }
            if (y > 0) {
                y--;
            }
            pPad->stick[0][0] = x;

            if (x < -80) {
                pPad->buttonState[4] = 1;
            } else if (x >= 81) {
                pPad->buttonState[5] = 1;
            }
            pPad->stick[0][1] = y;
            if (y < -80) {
                pPad->buttonState[7] = 1;
            } else if (y >= 81) {
                pPad->buttonState[6] = 1;
            }

            pressedBits = pLGPad->Buttons;
            for (i = 0; i < 10U; i++) {
                index = lgPs2ButtonOrder[i];
                if ((pressedBits >> (i + 16)) & 1) {
                    pPad->buttonState[index] = 1;
                }
            }
            if (pPad->caps & 0x40) {
                x = pLGPad->Brake - 127;
                y = pLGPad->Accelerator - 127;
                if (x > 0) {
                    x--;
                }
                if (y > 0) {
                    y--;
                }
                pPad->stick[1][0] = x;
                pPad->stick[1][1] = y;

                for (i = 0; i < 8U; i++) {
                    index = lgGTButtonOrder[i];
                    if ((pressedBits >> i) & 1) {
                        pPad->buttonState[index] = 1;
                    }
                }
            } else {
                if (pPad->caps & 0x100) {
                    x = pLGPad->Twist - 127;
                    y = pLGPad->Throttle - 127;
                    if (x > 0) {
                        x--;
                    }
                    if (y > 0) {
                        y--;
                    }
                    pPad->stick[1][0] = x;
                    pPad->stick[1][1] = y;

                    for (i = 0; i < 7U; i++) {
                        index = lgJoyButtonOrder[i];
                        if ((pressedBits >> i) & 1) {
                            pPad->buttonState[index] = 1;
                        }
                    }
                }
            }
            continue;
        }

        pPad->caps = 0;
    }

    LogitechUpdateEffects();

    return true;
}

/*
================
LogitechStopAllEffects
================
*/
bool LogitechStopAllEffects(void)
{
    int devNo;

    if (bLGSupport == false) {
        return false;
    }
    for (devNo = 0; devNo < 2; devNo++) {
        LogitechStopDeviceEffects(devNo, false);
    }

    return true;
}

/*
================
LogitechStopDeviceEffects
================
*/
static bool LogitechStopDeviceEffects(int devNo, bool bDelete)
{
    int result;

    UASSERT(315, bLGSupport);

    if (lgDevice[devNo].ffConstantId) {
        result = lgDevStopForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffConstantId);
        UASSERT(320, result==LG_SUCCESS);
    }
    if (lgDevice[devNo].ffSquareId) {
        result = lgDevStopForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffSquareId);
        UASSERT(325, result==LG_SUCCESS);
    }

    if (bDelete) {
        if (lgDevice[devNo].ffSpringId) {
            result = lgDevStopForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffSpringId);
            UASSERT(334, result==LG_SUCCESS);
        }

        if (lgDevice[devNo].ffSpringId) {
            result = lgDevDestroyForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffSpringId);
            UASSERT(341, result==LG_SUCCESS);
        }
        if (lgDevice[devNo].ffSpringId) {
            result = lgDevDestroyForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffSpringId);
            UASSERT(346, result==LG_SUCCESS);
        }
        if (lgDevice[devNo].ffSquareId) {
            result = lgDevDestroyForceEffect(lgDevice[devNo].handle, lgDevice[devNo].ffSquareId);
            UASSERT(351, result==LG_SUCCESS);
        }

        lgDevice[devNo].ffSpringId = 0;
        lgDevice[devNo].ffConstantId = 0;
        lgDevice[devNo].ffSquareId = 0;
    }
    return true;
}

/*
================
GetUSBPortId
================
*/
static u32 GetUSBPortId(unsigned char *Topology)
{
    unsigned int dn = 0;
    int i;

    for (i = 0; i < 8; i++) {
        dn <<= 4;
        dn |= Topology[7 - i] & 0xF;
    }
    return dn;
}

/*
================
LogitechDeviceDetect
================
*/
static bool LogitechDeviceDetect(void)
{
    static bool bAsyncEnumHintInProgress;
    static int enumHint;
    lgDevDeviceDesc desc;
    int devNo;
    int result;
    u32 portId;
    int i;

    if (bAsyncEnumHintInProgress && !lgDevASync(1)) {
        if (enumHint == 1) {
            for (devNo = 0; devNo < 2; devNo++) {
                lgDevice[devNo].type = 0;
            }

            for (i = 0; i < 2; i++) {
                result = lgDevEnumerate(i, &desc);
                if (result) {
                    break;
                }
                portId = GetUSBPortId(desc.Topology);

                if (portId == lgDevice[0].portId) {
                    devNo = 0;
                } else if (portId == lgDevice[1].portId) {
                    devNo = 1;
                } else if (lgDevice[portId & 2 ? 1 : 0].portId == 0) {
                    devNo = ((int) portId >> 1) & 1;
                } else if (lgDevice[0].portId == 0) {
                    devNo = 0;
                } else if (lgDevice[1].portId == 0) {
                    devNo = 1;
                } else {
                    UASSERT(405, 0);
                }

                lgDevice[devNo].type = desc.DevClass;
                lgDevice[devNo].portId = GetUSBPortId(desc.Topology);

                if (lgDevice[devNo].handle != -1 && desc.ExistingHandle == lgDevice[devNo].handle) {
                    continue;
                }

                if (lgDevice[devNo].handle != -1) {
                    LogitechStopDeviceEffects(devNo, true);
                    result = lgDevClose(lgDevice[devNo].handle);
                    UASSERT(419, result==LG_SUCCESS);
                    lgDevice[devNo].handle = -1;
                }

                result = lgDevOpen(i, &lgDevice[devNo].handle);
                UASSERT(425, result==LG_SUCCESS || result==LGERR_DEVICE_LOST);
                if (result == -2147483642) {
                    lgDevice[devNo].type = 0;
                } else {
                    LogitechInitDevice(&lgDevice[devNo]);
                }
            }

            for (devNo = 0; devNo < 2; devNo++) {
                if (lgDevice[devNo].type) {
                    continue;
                }
                if (lgDevice[devNo].handle != -1) {
                    result = lgDevClose(lgDevice[devNo].handle);
                    UASSERT(443, result==LG_SUCCESS);
                }

                memset(&lgDevice[devNo], 0, sizeof(lgDevice[devNo]));
                lgDevice[devNo].handle = -1;
            }
        }
        bAsyncEnumHintInProgress = false;
    } else {
        if (bAsyncEnumHintInProgress == false) {
            UASSERT(455, lgDevASync(LGASYNC_MODE_NOWAIT)==0);
            lgDevASync(0);

            result = lgDevAEnumHint(&enumHint);
            UASSERT(460, result==0);
            bAsyncEnumHintInProgress = true;
        }
    }
    return true;
}

/*
================
LogitechInitDevice
================
*/
static bool LogitechInitDevice(sLGDevice *pLGDevice)
{
    int result;

    result = lgDevSetDeviceProperty(pLGDevice->handle, 2, NULL);
    UASSERT(472, result==LG_SUCCESS);

    result = lgDevSetDeviceProperty(pLGDevice->handle, 3, (void *) 0xFF);
    UASSERT(476, result==LG_SUCCESS);

    UASSERT(479, pLGDevice->ffConstantId==LG_NEW_EFFECTID);
    UASSERT(480, pLGDevice->ffSpringId==LG_NEW_EFFECTID);
    UASSERT(481, pLGDevice->ffSquareId==LG_NEW_EFFECTID);
    PlaySpringForce(pLGDevice, 200, 0);

    return true;
}

/*
================
PadEffectAbrasion
================
*/
static void PadEffectAbrasion(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    int direction;
    int intensity;

    if (pEffect->playtime == 1) {
        direction = 90;
        intensity = ((unsigned int) pEffect->intensity / 5) & 0xFF;

        if (abs(time - pLGDev->abrasionStartTime) >= 121) {
            PlaySquareForce(pLGDev, intensity, direction, 250, 30);
            pLGDev->abrasionStartTime = time;
        }
    }
}

/*
================
PadEffectScrape
================
*/
static void PadEffectScrape(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    int direction;
    int intensity;

    if (pEffect->playtime == 1) {
        direction = 90;
        intensity = pEffect->intensity / 2;

        if (abs(time - pLGDev->scrapeStartTime) >= 121) {
            PlaySquareForce(pLGDev, intensity, direction, 250, 30);
            pLGDev->scrapeStartTime = time;
        }
    }
}

/*
================
PadEffectImpact
================
*/
static void PadEffectImpact(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    int direction;
    int intensity;

    if (pEffect->playtime == 1) {
        if (pEffect->direction < 0) {
            direction = 270;
        } else {
            direction = 90;
        }

        if ((pEffect->direction < 0 ? -pEffect->direction : pEffect->direction) < 20) {
            intensity = (pEffect->intensity >> 1);
        } else {
            intensity = pEffect->intensity;
        }
        PlayConstantForce(pLGDev, intensity, direction, 100);
    }
}

/*
================
PadEffectCollision
================
*/
static void PadEffectCollision(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    if (pEffect->playtime == 1) {
        if (abs(time - pLGDev->collsionStartTime) >= 121) {
            pLGDev->collsionState = 0;
            if (pEffect->direction < 0) {
                pLGDev->collsionDirection = 270;
            } else {
                pLGDev->collsionDirection = 90;
            }
            PlaySquareForce(pLGDev, pEffect->intensity * 3 / 4, pLGDev->collsionDirection, 500, 30);
            pLGDev->collsionStartTime = time;

            PlayConstantForce(pLGDev, pEffect->intensity, pLGDev->collsionDirection, 200);
        }
        return;
    }
    if (pLGDev->collsionState == 0 && pEffect->playtime >= 251U) {
        if (pLGDev->collsionDirection == 90) {
            pLGDev->collsionDirection = 270;
        } else {
            pLGDev->collsionDirection = 90;
        }
        PlayConstantForce(pLGDev, pEffect->intensity, pLGDev->collsionDirection, 200);
        pLGDev->collsionState = 1;
    } else {
        if (pLGDev->collsionState == 1 && pEffect->playtime >= 501U) {
            if (pLGDev->collsionDirection == 90) {
                pLGDev->collsionDirection = 270;
            } else {
                pLGDev->collsionDirection = 90;
            }
            PlayConstantForce(pLGDev, pEffect->intensity * 3 / 4, pLGDev->collsionDirection, 200);

            PlaySquareForce(pLGDev, pEffect->intensity / 2, pLGDev->collsionDirection, 500, 40);
            pLGDev->collsionState = 2;
        } else {
            if (pLGDev->collsionState == 2 && pEffect->playtime >= 751U) {
                // nothing under this test in the release
            }
        }
    }
}

/*
================
PadEffectFiring1
================
*/
static void PadEffectFiring1(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    int direction;
    int intensity;

    if (pEffect->playtime == 1) {
        direction = 90;
        intensity = ((unsigned int) pEffect->intensity / 3) & 0xFF;

        if (abs(time - pLGDev->firingStartTime) >= 121) {
            PlaySquareForce(pLGDev, intensity, direction, 250, 100);
            pLGDev->firingStartTime = time;
        }
    }
}

/*
================
PadEffectNoCenter
================
*/
static void PadEffectNoCenter(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
    int padNo;

    padNo = pLGDev == lgDevice ? 2 : 3;

    if (pEffect->playtime == 1) {
        pLGDev->centeringStopped = true;
        PlaySpringForce(pLGDev, 0, 0);
    } else {
        if (pLGDev->centeringStopped && (pEffect->playtime == 0 || pEffect->playtime >= 1001)) {
            PlaySpringForce(pLGDev, gInputPadEx[padNo].centeringForce, 0);
            pLGDev->centeringOldForce = gInputPadEx[padNo].centeringForce;
            pLGDev->centeringStopped = false;
        } else {
            if (pLGDev->centeringOldForce != gInputPadEx[padNo].centeringForce) {
                PlaySpringForce(pLGDev, gInputPadEx[padNo].centeringForce, 0);
                pLGDev->centeringOldForce = gInputPadEx[padNo].centeringForce;
            }
        }
    }
}

/*
================
PadEffectOffsetCenter
================
*/
static void PadEffectOffsetCenter(sLGDevice *pLGDev, sInputPadEffectInfo *pEffect, int time)
{
}

static struct { eInputPadEffect effect; void (*func)(); } EffectList[] = {
    { PAD_EFFECT_ABRASION, PadEffectAbrasion },
    { PAD_EFFECT_SCRAPE, PadEffectScrape },
    { PAD_EFFECT_FIRING1, PadEffectFiring1 },
    { PAD_EFFECT_NOCENTERING, PadEffectNoCenter },
    { PAD_EFFECT_OFFSETCENTER, PadEffectOffsetCenter },
    { PAD_EFFECT_IMPACT, PadEffectImpact },
    { PAD_EFFECT_COLLISION, PadEffectCollision }
};

/*
================
LogitechUpdateEffects
================
*/
static bool LogitechUpdateEffects(void)
{
    sInputPadStateEx *pPadEx;
    sLGDevice *pLGDev;
    int time;
    int devNo;
    int i;

    UASSERT(681, 1 /* a test that is always true: its text is not in the executable */);

    time = gInputPadVar.lastUpdateTimeMS;

    for (devNo = 0; devNo < 2; devNo++) {
        pLGDev = &lgDevice[devNo];

        pPadEx = &gInputPadEx[devNo + 2];

        if (pLGDev->type == 0) {
            continue;
        }

        if (pPadEx->bRumble) {
            for (i = 0; i < 7; i++) {
                EffectList[i].func(pLGDev, &pPadEx->effectState[EffectList[i].effect], time);
            }
            continue;
        }

        LogitechStopDeviceEffects(devNo, false);
    }

    return true;
}

/*
================
PlaySpringForce
================
*/
static bool PlaySpringForce(sLGDevice *pLGDevice, int magnitude, int offset)
{
    lgDevForceEffect forceeffect;
    int result;

    forceeffect.Type = 7;
    forceeffect.Duration = 0xFFFFFFFF;
    forceeffect.StartDelay = 0;
    forceeffect.p.condition[0].Offset = offset;
    forceeffect.p.condition[0].Deadband = 5;
    forceeffect.p.condition[0].SaturationNeg = magnitude;

    forceeffect.p.condition[0].SaturationPos = forceeffect.p.condition[0].SaturationNeg;

    forceeffect.p.condition[0].CoefficientNeg = 255;

    forceeffect.p.condition[0].CoefficientPos = forceeffect.p.condition[0].CoefficientNeg;

    forceeffect.p.condition[1] = forceeffect.p.condition[0];

    result = lgDevSetForceEffect(pLGDevice->handle, &pLGDevice->ffSpringId, &forceeffect);
    UASSERT(743, result==LG_SUCCESS);

    result = lgDevStartForceEffect(pLGDevice->handle, pLGDevice->ffSpringId);
    UASSERT(747, result==LG_SUCCESS);

    return true;
}

/*
================
PlayConstantForce
================
*/
static bool PlayConstantForce(sLGDevice *pLGDevice, int magnitude, int direction, int time)
{
    lgDevForceEffect forceeffect;
    int result;

    forceeffect.Type = 0;
    forceeffect.Duration = time;
    forceeffect.StartDelay = 0;
    forceeffect.p.constant.Magnitude = magnitude;
    forceeffect.p.constant.Direction = direction;

    forceeffect.p.constant.envelope.AttackTime = 0;
    forceeffect.p.constant.envelope.AttackLevel = 0;

    forceeffect.p.constant.envelope.FadeTime = 70;
    forceeffect.p.constant.envelope.FadeLevel = 0;

    result = lgDevSetForceEffect(pLGDevice->handle, &pLGDevice->ffConstantId, &forceeffect);
    UASSERT(778, result==LG_SUCCESS);

    result = lgDevStartForceEffect(pLGDevice->handle, pLGDevice->ffConstantId);
    UASSERT(782, result==LG_SUCCESS);

    return true;
}

/*
================
PlaySquareForce
================
*/
static bool PlaySquareForce(sLGDevice *pLGDevice, int magnitude, int direction, int time, int period)
{
    lgDevForceEffect forceeffect;
    int result;

    forceeffect.Type = 3;
    forceeffect.Duration = time;
    forceeffect.StartDelay = 0;
    forceeffect.p.constant.Magnitude = magnitude;
    forceeffect.p.constant.Direction = direction;
    forceeffect.p.constant.envelope.AttackTime = period;
    forceeffect.p.constant.envelope.AttackLevel = 0;
    forceeffect.p.constant.envelope.FadeTime = 0;

    forceeffect.p.constant.envelope.FadeLevel = 0;
    forceeffect.p.periodic.envelope.AttackLevel = 0;

    forceeffect.p.periodic.envelope.FadeTime = 400;
    forceeffect.p.periodic.envelope.FadeLevel = 0;

    result = lgDevSetForceEffect(pLGDevice->handle, &pLGDevice->ffSquareId, &forceeffect);
    UASSERT(816, result==LG_SUCCESS);

    result = lgDevStartForceEffect(pLGDevice->handle, pLGDevice->ffSquareId);
    UASSERT(820, result==LG_SUCCESS);

    return true;
}
