// PadEffects.c -- force feedback: how strong each effect is on each pad

#include "common.h"
#include "utility/inc/Utility.h"
#include "input.h"

/*
================
InputPadEffectSettings
================
*/
bool InputPadEffectSettings(int padNo, u8 scale, u8 centering)
{
    UASSERT(29, gInputPadVar.bInited);
    UASSERT(30, padNo<PAD_MAX_PADS);

    gInputPadEx[padNo].bRumble = scale != 0;
    gInputPadEx[padNo].scaleForce = scale;
    gInputPadEx[padNo].centeringForce = centering * 204 / 255;

    return false;
}

/*
================
InputPadPlayEffect
================
*/
bool InputPadPlayEffect(int padNo, eInputPadEffect effect, u8 intensity, s8 direction)
{
    sInputPadEffectInfo *pEffect;
    int x;
    int newintensity;

    UASSERT(47, gInputPadVar.bInited);
    UASSERT(48, padNo<PAD_MAX_PADS);
    UASSERT(49, effect<PAD_MAX_EFFECTS);

    pEffect = &gInputPadEx[padNo].effectState[effect];

    if (pEffect->playtime && pEffect->playtime < 200) {
        x = (200 - pEffect->playtime) * 256 / 400;
        if (x < 0) {
            x = 0;
        }
        direction = (direction * (256 - x) + pEffect->direction * x) / 256;
        newintensity = (intensity * (256 - x) + pEffect->intensity * x) / 256;

        if (intensity < newintensity) {
            intensity = newintensity;
        }
    }

    pEffect->playtime = 1;
    pEffect->intensity = intensity;
    pEffect->direction = direction;
    return true;
}

/*
================
InputPadUpdateEffects
================
*/
bool InputPadUpdateEffects(int deltaTimeMS)
{
    sInputPadEffectInfo *pEffect;
    eInputPadEffect effect;
    int padNo;

    for (padNo = 0; padNo < PAD_MAX_PADS; padNo++) {
        for (effect = PAD_EFFECT_ABRASION; effect < PAD_MAX_EFFECTS; effect++) {
            pEffect = &gInputPadEx[padNo].effectState[effect];
            if (pEffect->playtime) {
                pEffect->playtime += deltaTimeMS;
                if (pEffect->playtime >= 2000) {
                    pEffect->playtime = 0;
                }
            }
            if (pEffect->playtime == 0) {
                pEffect->intensity = 0;
                pEffect->direction = 0;
            }
        }
    }

    return true;
}

/*
================
InputPadStopAllEffects
================
*/
bool InputPadStopAllEffects(void)
{
    int padNo;

    UASSERT(125, gInputPadVar.bInited);

    for (padNo = 0; padNo < PAD_MAX_PADS; padNo++) {
        memset(gInputPadEx[padNo].effectState, 0, sizeof(gInputPadEx[padNo].effectState));
    }

    InputPadStopAllEffects2();

    return false;
}
