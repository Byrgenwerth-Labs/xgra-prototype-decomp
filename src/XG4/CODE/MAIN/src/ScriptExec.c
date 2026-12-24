// ScriptExec.c -- gives the scripts the game's functions, and runs them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "XG4Camera.h"
#include "input/inc/input.h"

/*
================
ScriptExecRegisterCardSlot
================
*/
void ScriptExecRegisterCardSlot(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETSTATE, ScriptFnCardSlotGetState);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETRESULT, ScriptFnCardSlotGetResult);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTFINDSAVEDGAME, ScriptFnCardSlotFindSavedGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTFORMATCARD, ScriptFnCardSlotFormatCard);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTCHECKFREESPACE, ScriptFnCardSlotCheckFreeSpace);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETSAVEINFO, ScriptFnCardSlotGetSaveInfo);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOAD, ScriptFnCardSlotLoad);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTSAVEGAME, ScriptFnCardSlotSaveGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOADGAME, ScriptFnCardSlotLoadGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTSAVECONFIG, ScriptFnCardSlotSaveConfig);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOADCONFIG, ScriptFnCardSlotLoadConfig);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTRESET, ScriptFnCardSlotReset);
}

/*
================
ScriptExecInit
================
*/
void ScriptExecInit(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CAMERAOFFSETCHANGE, ScriptFnCameraOffsetChange);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CAMERATARGETOFFSETCHANGE, ScriptFnCameraTargetOffsetChange);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CAMERAOFFSETSPEEDCHANGE, ScriptFnCameraOffsetSpeedChange);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDFECKSOUND, ScriptFnSndFeckSound);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_READMEMORYU32, ScriptFnReadMemoryU32);

    ScriptExecRegisterCardSlot();
    FontRegisterScripts();
    InputPadRegisterScripts();
}

/*
================
ScriptExecTerm
================
*/
void ScriptExecTerm(void)
{
}

/*
================
ScriptExecExecuteScript
================
*/
void ScriptExecExecuteScript(sScript *pScript)
{
    if (pScript) {
        sScriptInstance scriptInst;
        sScriptClass *pScriptVars;

        pScriptVars = &gScriptVar;

        scriptInst.numObjectVars = 0;
        scriptInst.pObject = NULL;
        scriptInst.pObjectVars = NULL;

        ScriptExecute(&scriptInst, pScript);
    }
}

/*
================
ScriptFnCameraOffsetChange
================
*/
s32 ScriptFnCameraOffsetChange(sScriptParameters *pParams)
{
    s32 cameraNo;
    sVec3 offset;

    UASSERT(117, pParams->numValidParams == 4);

    cameraNo = pParams->uParameters.scInt[0];
    offset.x = pParams->uParameters.scFloat[1];
    offset.y = pParams->uParameters.scFloat[2];
    offset.z = pParams->uParameters.scFloat[3];

    CameraSetOffsetPos(cameraNo, CAMERA_ELEMENT_CAMERA, &offset);

    return 1;
}

/*
================
ScriptFnCameraTargetOffsetChange
================
*/
s32 ScriptFnCameraTargetOffsetChange(sScriptParameters *pParams)
{
    s32 cameraNo;
    sVec3 offset;

    UASSERT(145, pParams->numValidParams == 4);

    cameraNo = pParams->uParameters.scInt[0];
    offset.x = pParams->uParameters.scFloat[1];
    offset.y = pParams->uParameters.scFloat[2];
    offset.z = pParams->uParameters.scFloat[3];

    CameraSetTargetOffsetPos(cameraNo, CAMERA_ELEMENT_CAMERA, &offset);

    return 1;
}

/*
================
ScriptFnCameraOffsetSpeedChange
================
*/
s32 ScriptFnCameraOffsetSpeedChange(sScriptParameters *pParams)
{
    s32 cameraNo;
    f32 speed;

    UASSERT(173, pParams->numValidParams == 2);

    cameraNo = pParams->uParameters.scInt[0];
    speed = pParams->uParameters.scFloat[1];

    CameraSetOffsetChangeSpeed(cameraNo, CAMERA_ELEMENT_CAMERA, speed);

    return 1;
}
