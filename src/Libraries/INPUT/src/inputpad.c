// inputpad.c -- the parts of the pad library that every platform has

#include "common.h"
#include "input.h"
#include "utility/inc/Utility.h"

sInputPadLibData gInputPadVar = { false, 0, { 0 }, gInputPad, gInputPadEx, false };
sInputPadState gInputPad[PAD_MAX_PADS];
sInputPadStateEx gInputPadEx[PAD_MAX_PADS];

/*
================
InputPadInit
================
*/
bool InputPadInit(u32 unused)
{
    int pad;

    UASSERT(29, !gInputPadVar.bInited);

    gInputPadVar.lastUpdateTimeMS = GetTimeMS();
    memset(gInputPadVar.buttonRepeatTime, 0, sizeof(gInputPadVar.buttonRepeatTime));

    gInputPadVar.bInited = true;

    InputPadInit2();

    for (pad = 0; pad < PAD_MAX_PADS; pad++) {
        InputPadEffectSettings(pad, 255, 255);
    }

    return true;
}

/*
================
InputPadTerm
================
*/
bool InputPadTerm(void)
{
    UASSERT(50, gInputPadVar.bInited);

    InputPadStopAllEffects();

    InputPadTerm2();

    gInputPadVar.bInited = false;

    return true;
}

/*
================
InputPadUpdateState
================
*/
bool InputPadUpdateState(void)
{
    sInputPadStateEx *pPadEx;
    sInputPadState *pPad;
    int pad;
    int stick;
    int value;
    int i;
    int deltaTime;
    int repeatTime;
    int heldTime;

    InputPadClearHitsAllPads();

    for (pad = 0; pad < 4; pad++) {
        memcpy(gInputPadEx[pad].oldButtonState, gInputPad[pad].buttonState, sizeof(gInputPadEx[pad].oldButtonState));

        memset(&gInputPad[pad], 0, 56);
        memset(gInputPad[pad].stick, 0, sizeof(gInputPad[pad].stick));
    }

    InputPadUpdateState2();

    deltaTime = (int) (GetTimeMS() - gInputPadVar.lastUpdateTimeMS) / 10;
    gInputPadVar.lastUpdateTimeMS += deltaTime * 10;

    InputPadUpdateEffects(deltaTime * 10);

    for (pad = 0; pad < 4; pad++) {
        pPad = &gInputPad[pad];
        pPadEx = &gInputPadEx[pad];

        for (stick = 0; stick < 2; stick++) {
            value = pPad->stick[stick][0];
            if (value < -80) {
                pPad->buttonState[stick * 4 + 4] = 1;
            } else if (value >= 81) {
                pPad->buttonState[stick * 4 + 5] = 1;
            }

            value = pPad->stick[stick][1];
            if (value < -80) {
                pPad->buttonState[stick * 4 + 7] = 1;
            } else if (value >= 81) {
                pPad->buttonState[stick * 4 + 6] = 1;
            }
        }

        for (stick = 0; stick < 2; stick++) {
            value = pPad->stick[stick][0];
            if (value < 0) {
                pPad->buttonAnalogue[stick * 4 + 4] = -value * 2 + 1;
            } else if (value > 0) {
                pPad->buttonAnalogue[stick * 4 + 5] = value * 2 + 1;
            }

            value = pPad->stick[stick][1];
            if (value < 0) {
                pPad->buttonAnalogue[stick * 4 + 7] = -value * 2 + 1;
            } else if (value > 0) {
                pPad->buttonAnalogue[stick * 4 + 6] = value * 2 + 1;
            }
        }

        for (i = 0; i < 26; i++) {
            if (pPad->buttonState[i] && pPadEx->oldButtonState[i] == 0) {
                pPad->buttonHit[i] = 1;
            }
            if (pPad->buttonState[i] == 0 && pPadEx->oldButtonState[i]) {
                pPad->buttonRelease[i] = 1;
            }
        }

        for (i = 0; i < 26; i++) {
            repeatTime = gInputPadVar.buttonRepeatTime[i];
            if (repeatTime) {
                if (pPad->buttonState[i]) {
                    heldTime = pPadEx->buttonHeldTime[i] + deltaTime;
                    if (heldTime >= repeatTime) {
                        pPad->buttonHit[i] = 1;
                        pPadEx->buttonHeldTime[i] = 0;
                    } else {
                        pPadEx->buttonHeldTime[i] = heldTime;
                    }
                    continue;
                }

                pPadEx->buttonHeldTime[i] = 0;
            }
        }
    }

    return true;
}

/*
================
InputPadSetAutoRepeat
================
*/
bool InputPadSetAutoRepeat(eInputPadButton button, int repeatRateMS)
{
    UASSERT(179, gInputPadVar.bInited);
    UASSERT(180, button<PAD_MAX_BUTTONS);
    UASSERT(181, repeatRateMS<255*10);

    gInputPadVar.buttonRepeatTime[button] = (unsigned char) repeatRateMS / 10;

    return true;
}

/*
================
InputPadSetDirectionAutoRepeat
================
*/
bool InputPadSetDirectionAutoRepeat(int repeatRateMS)
{
    eInputPadButton button;
    int repeatRateHS;

    UASSERT(193, gInputPadVar.bInited);
    UASSERT(194, repeatRateMS<255*10);

    repeatRateHS = repeatRateMS / 10;
    for (button = PAD_DPAD_LEFT; button < PAD_CROSS; button++) {
        gInputPadVar.buttonRepeatTime[button] = repeatRateHS;
    }

    return true;
}

/*
================
InputPadSetAllAutoRepeat
================
*/
bool InputPadSetAllAutoRepeat(int repeatRateMS)
{
    eInputPadButton button;
    int repeatRateHS;

    UASSERT(210, gInputPadVar.bInited);
    UASSERT(211, repeatRateMS<255*10);

    repeatRateHS = repeatRateMS / 10;
    for (button = PAD_DPAD_LEFT; button < PAD_MAX_BUTTONS; button++) {
        gInputPadVar.buttonRepeatTime[button] = repeatRateHS;
    }

    return true;
}

/*
================
InputPadClearHitsAllPads
================
*/
bool InputPadClearHitsAllPads(void)
{
    int padNo;

    for (padNo = 0; padNo < PAD_MAX_PADS; padNo++) {
        InputPadClearHits(padNo);
    }
    return true;
}

/*
================
InputPadClearHits
================
*/
bool InputPadClearHits(int padNo)
{
    UASSERT(237, gInputPadVar.bInited);
    UASSERT(238, padNo<PAD_MAX_PADS);

    memset(gInputPad[padNo].buttonHit, 0, sizeof(gInputPad[padNo].buttonHit));

    memset(gInputPad[padNo].buttonRelease, 0, sizeof(gInputPad[padNo].buttonRelease));

    memset(gInputPadEx[padNo].buttonHeldTime, 0, sizeof(gInputPadEx[padNo].buttonHeldTime));

    return true;
}

/*
================
InputPadIsAnyButtonHit
================
*/
bool InputPadIsAnyButtonHit(int padNo)
{
    int i;

    UASSERT(256, gInputPadVar.bInited);
    UASSERT(257, padNo<PAD_MAX_PADS);

    for (i = 0; i < PAD_MAX_BUTTONS; i++) {
        if (gInputPad[padNo].buttonHit[i]) {
            return true;
        }
    }

    return false;
}

/*
================
InputPadIsAnyButtonHeld
================
*/
bool InputPadIsAnyButtonHeld(int padNo)
{
    int i;

    UASSERT(277, gInputPadVar.bInited);
    UASSERT(278, padNo<PAD_MAX_PADS);

    for (i = 0; i < PAD_MAX_BUTTONS; i++) {
        if (gInputPad[padNo].buttonState[i]) {
            return true;
        }
    }

    return false;
}

/*
================
InputPadFakeButtonHit
================
*/
void InputPadFakeButtonHit(int padNo, eInputPadButton button)
{
    UASSERT(297, gInputPadVar.bInited);
    UASSERT(298, padNo<PAD_MAX_PADS);

    gInputPad[padNo].buttonHit[button] = 1;
}

/*
================
InputPadGetButtonName
================
*/
char *InputPadGetButtonName(eInputPadButton button)
{
    char *szButtonNames[PAD_MAX_BUTTONS] = {
        "LEFT", "RIGHT", "UP", "DOWN", "LEFT1", "RIGHT1", "UP1", "DOWN1", "LEFT2", "RIGHT2", "UP2", "DOWN2",
        "CROSS", "SQUARE", "CIRCLE", "TRIANGLE", "FIRE5", "F6", "L1", "R1", "L2", "R2", "L3", "R3", "START",
        "CTRL2"
    };

    UASSERT(326, button<PAD_MAX_BUTTONS);

    return szButtonNames[button];
}

/*
================
InputKeyboardGetKeyCodeName
================
*/
char *InputKeyboardGetKeyCodeName(u8 keycode)
{
    static char buf[16];

    if ((keycode >= '0' && keycode <= '9') || (keycode >= 'A' && keycode <= 'Z')) {
        sprintf(buf, "KEYCODE_%c", keycode);
        return buf;
    }

    switch (keycode) {
    case 8:
        return "KEYCODE_BACK";
    case 9:
        return "KEYCODE_TAB";
    case 12:
        return "KEYCODE_CLEAR";
    case 13:
        return "KEYCODE_RETURN";
    case 16:
        return "KEYCODE_SHIFT";
    case 17:
        return "KEYCODE_CONTROL";
    case 18:
        return "KEYCODE_MENU";
    case 19:
        return "KEYCODE_PAUSE";
    case 20:
        return "KEYCODE_CAPITAL";
    case 21:
        return "KEYCODE_KANA";
    case 23:
        return "KEYCODE_JUNJA";
    case 24:
        return "KEYCODE_FINAL";
    case 25:
        return "KEYCODE_KANJI";
    case 27:
        return "KEYCODE_ESCAPE";
    case 28:
        return "KEYCODE_CONVERT";
    case 29:
        return "KEYCODE_NONCONVERT";
    case 30:
        return "KEYCODE_ACCEPT";
    case 31:
        return "KEYCODE_MODECHANGE";
    case 32:
        return "KEYCODE_SPACE";
    case 33:
        return "KEYCODE_PRIOR";
    case 34:
        return "KEYCODE_NEXT";
    case 35:
        return "KEYCODE_END";
    case 36:
        return "KEYCODE_HOME";
    case 37:
        return "KEYCODE_LEFT";
    case 38:
        return "KEYCODE_UP";
    case 39:
        return "KEYCODE_RIGHT";
    case 40:
        return "KEYCODE_DOWN";
    case 41:
        return "KEYCODE_SELECT";
    case 42:
        return "KEYCODE_PRINT";
    case 43:
        return "KEYCODE_EXECUTE";
    case 44:
        return "KEYCODE_SNAPSHOT";
    case 45:
        return "KEYCODE_INSERT";
    case 46:
        return "KEYCODE_DELETE";
    case 47:
        return "KEYCODE_HELP";
    case 91:
        return "KEYCODE_LWIN";
    case 92:
        return "KEYCODE_RWIN";
    case 93:
        return "KEYCODE_APPS";
    case 95:
        return "KEYCODE_SLEEP";
    case 96:
        return "KEYCODE_NUMPAD0";
    case 97:
        return "KEYCODE_NUMPAD1";
    case 98:
        return "KEYCODE_NUMPAD2";
    case 99:
        return "KEYCODE_NUMPAD3";
    case 100:
        return "KEYCODE_NUMPAD4";
    case 101:
        return "KEYCODE_NUMPAD5";
    case 102:
        return "KEYCODE_NUMPAD6";
    case 103:
        return "KEYCODE_NUMPAD7";
    case 104:
        return "KEYCODE_NUMPAD8";
    case 105:
        return "KEYCODE_NUMPAD9";
    case 106:
        return "KEYCODE_MULTIPLY";
    case 107:
        return "KEYCODE_ADD";
    case 108:
        return "KEYCODE_SEPARATOR";
    case 109:
        return "KEYCODE_SUBTRACT";
    case 110:
        return "KEYCODE_DECIMAL";
    case 111:
        return "KEYCODE_DIVIDE";
    case 112:
        return "KEYCODE_F1";
    case 113:
        return "KEYCODE_F2";
    case 114:
        return "KEYCODE_F3";
    case 115:
        return "KEYCODE_F4";
    case 116:
        return "KEYCODE_F5";
    case 117:
        return "KEYCODE_F6";
    case 118:
        return "KEYCODE_F7";
    case 119:
        return "KEYCODE_F8";
    case 120:
        return "KEYCODE_F9";
    case 121:
        return "KEYCODE_F10";
    case 122:
        return "KEYCODE_F11";
    case 123:
        return "KEYCODE_F12";
    case 124:
        return "KEYCODE_F13";
    case 125:
        return "KEYCODE_F14";
    case 126:
        return "KEYCODE_F15";
    case 127:
        return "KEYCODE_F16";
    case 128:
        return "KEYCODE_F17";
    case 129:
        return "KEYCODE_F18";
    case 130:
        return "KEYCODE_F19";
    case 131:
        return "KEYCODE_F20";
    case 132:
        return "KEYCODE_F21";
    case 133:
        return "KEYCODE_F22";
    case 134:
        return "KEYCODE_F23";
    case 135:
        return "KEYCODE_F24";
    case 144:
        return "KEYCODE_NUMLOCK";
    case 145:
        return "KEYCODE_SCROLL";
    case 146:
        return "KEYCODE_OEM_FJ_JISHO";
    case 147:
        return "KEYCODE_OEM_FJ_MASSHOU";
    case 148:
        return "KEYCODE_OEM_FJ_TOUROKU";
    case 149:
        return "KEYCODE_OEM_FJ_LOYA";
    case 150:
        return "KEYCODE_OEM_FJ_ROYA";
    case 160:
        return "KEYCODE_LSHIFT";
    case 161:
        return "KEYCODE_RSHIFT";
    case 162:
        return "KEYCODE_LCONTROL";
    case 163:
        return "KEYCODE_RCONTROL";
    case 164:
        return "KEYCODE_LMENU";
    case 165:
        return "KEYCODE_RMENU";
    case 166:
        return "KEYCODE_BROWSER_BACK";
    case 167:
        return "KEYCODE_BROWSER_FORWARD";
    case 168:
        return "KEYCODE_BROWSER_REFRESH";
    case 169:
        return "KEYCODE_BROWSER_STOP";
    case 170:
        return "KEYCODE_BROWSER_SEARCH";
    case 171:
        return "KEYCODE_BROWSER_FAVORITES";
    case 172:
        return "KEYCODE_BROWSER_HOME";
    case 173:
        return "KEYCODE_VOLUME_MUTE";
    case 174:
        return "KEYCODE_VOLUME_DOWN";
    case 175:
        return "KEYCODE_VOLUME_UP";
    case 176:
        return "KEYCODE_MEDIA_NEXT_TRACK";
    case 177:
        return "KEYCODE_MEDIA_PREV_TRACK";
    case 178:
        return "KEYCODE_MEDIA_STOP";
    case 179:
        return "KEYCODE_MEDIA_PLAY_PAUSE";
    case 180:
        return "KEYCODE_LAUNCH_MAIL";
    case 181:
        return "KEYCODE_LAUNCH_MEDIA_SELECT";
    case 182:
        return "KEYCODE_LAUNCH_APP1";
    case 183:
        return "KEYCODE_LAUNCH_APP2";
    case 186:
        return "KEYCODE_OEM_1";
    case 187:
        return "KEYCODE_OEM_PLUS";
    case 188:
        return "KEYCODE_OEM_COMMA";
    case 189:
        return "KEYCODE_OEM_MINUS";
    case 190:
        return "KEYCODE_OEM_PERIOD";
    case 191:
        return "KEYCODE_OEM_2";
    case 192:
        return "KEYCODE_OEM_3";
    case 219:
        return "KEYCODE_OEM_4";
    case 220:
        return "KEYCODE_OEM_5";
    case 221:
        return "KEYCODE_OEM_6";
    case 222:
        return "KEYCODE_OEM_7";
    case 223:
        return "KEYCODE_OEM_8";
    case 225:
        return "KEYCODE_OEM_AX";
    case 226:
        return "KEYCODE_OEM_102";
    case 227:
        return "KEYCODE_ICO_HELP";
    case 228:
        return "KEYCODE_ICO_00";
    case 229:
        return "KEYCODE_PROCESSKEY";
    case 230:
        return "KEYCODE_ICO_CLEAR";
    case 231:
        return "KEYCODE_PACKET";
    }
    sprintf(buf, "KEYCODE_0x%2X", keycode);
    return buf;
}

/*
================
InputKeyboardGetKeyFlagName
================
*/
char *InputKeyboardGetKeyFlagName(u8 flags)
{
    static char buf[64];
    char *ptr;

    ptr = buf;
    *ptr = '\0';
    if (flags & 0x20) {
        ptr += sprintf(ptr, "SCROLLLOCK ");
    }
    if (flags & 8) {
        ptr += sprintf(ptr, "CAPSLOCK ");
    }
    if (flags & 0x10) {
        ptr += sprintf(ptr, "NUMLOCK ");
    }
    if (flags & 2) {
        ptr += sprintf(ptr, "SHIFT ");
    }
    if (flags & 1) {
        ptr += sprintf(ptr, "CTRL ");
    }
    if (flags & 4) {
        ptr += sprintf(ptr, "ALT ");
    }
    return buf;
}
