// input.h -- reads the buttons and sticks of the players' pads

#ifndef INPUT_H
#define INPUT_H

/*
================
InputPadIsPresent
================
*/
static inline bool InputPadIsPresent(int padNo)
{
    UASSERT(434, padNo<PAD_MAX_PADS);
    return gInputPad[padNo].caps != 0;
}

/*
================
InputPadIsButtonHeld
================
*/
static inline bool InputPadIsButtonHeld(int padNo, eInputPadButton button)
{
    UASSERT(440, padNo<PAD_MAX_PADS);
    UASSERT(441, button<PAD_MAX_BUTTONS);
    return gInputPad[padNo].buttonState[button] != 0;
}

/*
================
InputPadIsButtonHit
================
*/
static inline bool InputPadIsButtonHit(int padNo, eInputPadButton button)
{
    UASSERT(454, padNo<PAD_MAX_PADS);
    UASSERT(455, button<PAD_MAX_BUTTONS);
    if (gInputPad[padNo].buttonHit[button]) {
        return true;
    }
    return false;
}

/*
================
InputPadGetStick1X
================
*/
static inline s8 InputPadGetStick1X(int padNo)
{
    UASSERT(476, padNo<PAD_MAX_PADS);
    return gInputPad[padNo].stick[0][0];
}

/*
================
InputPadGetStick1Y
================
*/
static inline s8 InputPadGetStick1Y(int padNo)
{
    UASSERT(482, padNo<PAD_MAX_PADS);
    return gInputPad[padNo].stick[0][1];
}

/*
================
InputPadGetStick2X
================
*/
static inline s8 InputPadGetStick2X(int padNo)
{
    UASSERT(488, padNo<PAD_MAX_PADS);
    return gInputPad[padNo].stick[1][0];
}

/*
================
InputPadGetStick2Y
================
*/
static inline s8 InputPadGetStick2Y(int padNo)
{
    UASSERT(494, padNo<PAD_MAX_PADS);
    return gInputPad[padNo].stick[1][1];
}

/*
================
InputPadGetStick
================
*/
static inline s8 InputPadGetStick(int padNo, int stick, int axis)
{
    UASSERT(500, padNo<PAD_MAX_PADS);
    UASSERT(501, stick>=0 && stick<=1);
    UASSERT(502, axis>=0 && axis<=1);
    return gInputPad[padNo].stick[stick][axis];
}

/*
================
InputPadGetButtonAnalogue
================
*/
static inline u8 InputPadGetButtonAnalogue(int padNo, eInputPadButton button)
{
    UASSERT(508, padNo<PAD_MAX_PADS);
    UASSERT(509, button<PAD_MAX_BUTTONS);
    return gInputPad[padNo].buttonAnalogue[button];
}

#endif
