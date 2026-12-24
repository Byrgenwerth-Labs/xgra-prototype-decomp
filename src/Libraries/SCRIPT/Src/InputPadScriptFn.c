// InputPadScriptFn.c -- the scripts' functions for the pads

#include "common.h"
#include "input/inc/input.h"

/*
================
InputPadRegisterScripts
================
*/
void InputPadRegisterScripts(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISANYBUTTONHIT, ScriptFnPadIsAnyButtonHit);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISBUTTONHIT, ScriptFnPadIsButtonHit);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISFIREBUTTONHIT, ScriptFnPadIsFireButtonHit);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISSTARTBUTTONHIT, ScriptFnPadIsStartButtonHit);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISBACKBUTTONHIT, ScriptFnPadIsBackButtonHit);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISPRESENT, ScriptFnPadIsPresent);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADCLEARALLHITS, ScriptFnPadClearAllHits);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PADISBUTTONHELD, ScriptFnPadIsButtonHeld);
}

/*
================
ScriptFnPadIsButtonHit
================
*/
s32 ScriptFnPadIsButtonHit(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];
    s32 button = pParams->uParameters.scInt[1];

    UASSERT(101, pParams->numValidParams==2);

    if (button >= 0 && button < 4) {
        return InputPadIsButtonHit(padNo, button) || InputPadIsButtonHit(padNo, button + 4);
    } else {
        return InputPadIsButtonHit(padNo, button);
    }
}

/*
================
ScriptFnPadIsAnyButtonHit
================
*/
s32 ScriptFnPadIsAnyButtonHit(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(118, pParams->numValidParams==1);

    return InputPadIsAnyButtonHit(padNo);
}

/*
================
ScriptFnPadIsFireButtonHit
================
*/
s32 ScriptFnPadIsFireButtonHit(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(127, pParams->numValidParams==1);

    return InputPadIsButtonHit(padNo, PAD_CROSS);
}

/*
================
ScriptFnPadIsStartButtonHit
================
*/
s32 ScriptFnPadIsStartButtonHit(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(136, pParams->numValidParams==1);

    return InputPadIsButtonHit(padNo, PAD_START);
}

/*
================
ScriptFnPadIsBackButtonHit
================
*/
s32 ScriptFnPadIsBackButtonHit(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(145, pParams->numValidParams==1);

    return InputPadIsButtonHit(padNo, PAD_TRIANGLE);
}

/*
================
ScriptFnPadIsPresent
================
*/
s32 ScriptFnPadIsPresent(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(154, pParams->numValidParams==1);

    return InputPadIsPresent(padNo);
}

/*
================
ScriptFnPadIsButtonHeld
================
*/
s32 ScriptFnPadIsButtonHeld(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];
    s32 button = pParams->uParameters.scInt[1];

    UASSERT(164, pParams->numValidParams==2);

    return InputPadIsButtonHeld(padNo, button);
}

/*
================
ScriptFnPadClearAllHits
================
*/
s32 ScriptFnPadClearAllHits(sScriptParameters *pParams)
{
    s32 padNo = pParams->uParameters.scInt[0];

    UASSERT(173, pParams->numValidParams==1);

    return InputPadClearHits(padNo);
}
