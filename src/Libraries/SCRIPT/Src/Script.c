// Script.c -- the script interpreter: evaluates expressions and calls the game's functions

#include "common.h"
#include "input/inc/input.h"

static s32 ScriptNOP(void);
static s32 ScriptGoto(void);
static s32 ScriptGosub(void);
static s32 ScriptResume(void);
static s32 ScriptIf(void);
static s32 ScriptElse(void);
static s32 ScriptWhile(void);
static s32 ScriptEndWhile(void);
static s32 ScriptUntil(void);
static s32 ScriptSwitch(void);
static s32 ScriptEndSwitch(void);
static s32 ScriptCase(void);
static s32 ScriptDefault(void);
static s32 ScriptBreak(void);
static s32 ScriptSet(void);
static s32 ScriptEnd(void);
static s32 ScriptCallInteger(void);
static s32 ScriptEvalIntegerExpression(void);
static f32 ScriptEvalFloatExpression(void);
static void ScriptPackageParameters(sScript *pCalledScript, sScript *pParameters, u8 *pOutput);
static void ScriptCopybackParameters(sScript *pOldScript, u8 *pInput);

u8 gScriptNumParams[6] = { 0, 0, 0, 1, 2 };
sScriptCommand gScriptCommand[21] = {
    { ScriptNOP },
    { ScriptNOP },
    { ScriptEnd },
    { ScriptIf },
    { ScriptElse },
    { ScriptNOP },
    { ScriptSwitch },
    { ScriptEndSwitch },
    { ScriptCase },
    { ScriptDefault },
    { ScriptBreak },
    { ScriptWhile },
    { ScriptEndWhile },
    { ScriptNOP },
    { ScriptUntil },
    { ScriptGoto },
    { ScriptGosub },
    { NULL },
    { ScriptResume },
    { ScriptCallInteger },
    { ScriptSet }
};
sScriptFnResHeader *gpScriptFnResHeader = NULL;
sScriptClass gScriptVar;

/*
================
ScriptInit
================
*/
void ScriptInit(int initVersion)
{
    sScriptClass *pScriptVars = &gScriptVar;

    switch (initVersion) {
    case 1:
        ResLoad("Script.TPC", (void **) &pScriptVars->pScriptFnResHeader, 0);
        break;
    case 2:
        ResLoad("Script.TPR", (void **) &pScriptVars->pScriptFnResHeader, 0);
        gpScriptFnResHeader = pScriptVars->pScriptFnResHeader;
        break;
    case 3:
        break;
    default:
        UASSERT(181, 1==0);
        break;
    }

    pScriptVars->pGameVars = gpScriptFnResHeader->pGameVars;

    memset(pScriptVars->pGameVars, 0, gpScriptFnResHeader->numberOfGameVars * 4);
}

/*
================
ScriptLevelInit
================
*/
void ScriptLevelInit(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    pScriptVars->pLevelVars = gpScriptFnResHeader->pLevelVars;

    memset(pScriptVars->pLevelVars, 0, gpScriptFnResHeader->numberOfLevelVars * 4);

    if (!MemFragPoolDEBUGCreate((sMemFragPool **) pScriptVars, 10, 50, 52, 0, "X:/Dev/Libraries/SCRIPT/Src/Script.C",
            210)) {
        UASSERT(213, 0);
    }
}

/*
================
ScriptLevelTerm
================
*/
void ScriptLevelTerm(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    if (pScriptVars->pPool) {
        MemFragPoolDEBUGDelete((sMemFragPool **) pScriptVars, "X:/Dev/Libraries/SCRIPT/Src/Script.C", 225);
    }
}

/*
================
ScriptTerm
================
*/
void ScriptTerm(void)
{
    sScriptClass *pScriptVars = &gScriptVar;

    if (pScriptVars->pScriptFnResHeader) {
        ResFree((void **) &pScriptVars->pScriptFnResHeader);
    }

    if (pScriptVars->pScriptFnResHeader) {
        ResFree((void **) &pScriptVars->pScriptFnResHeader);
    }
}

/*
================
ScriptExecute
================
*/
void ScriptExecute(sScriptInstance *pScriptInst, sScript *pScript)
{
    sScriptExecution *pScriptExec = &pScriptInst->execution;
    eScriptCommand command;
    sScriptClass *pScriptVars;
    sScriptStack *pStack;

    pScriptVars = &gScriptVar;

    pStack = MemFragDEBUGCreate(pScriptVars->pPool, "X:/Dev/Libraries/SCRIPT/Src/Script.C", 405);

    memset(pStack, 0, 52);

    pScriptExec->bComplete = false;
    pScriptExec->pScript = &pScript[1];
    pScriptExec->pStack = (u8 *) pStack;

    pStack->pPrevParams = NULL;
    pStack->pPrevScript = NULL;
    pStack->pPrevStack = NULL;

    pScriptVars->pInstance = pScriptInst;
    pScriptVars->pExecution = pScriptExec;
    pScriptVars->pParameters = NULL;

    do {
        command = *pScriptExec->pScript;

        UASSERT(436, command < SCRIPT_MAX_COMMANDS);

        UASSERT(445, gScriptCommand[command].pFunction != NULL);

        gScriptCommand[command].pFunction();
    } while (pScriptExec->bComplete == false);
}

/*
================
ScriptNOP
================
*/
static s32 ScriptNOP(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    return 0;
}

/*
================
ScriptGoto
================
*/
static s32 ScriptGoto(void)
{
    sScript *pGotoScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);

    pGotoScript = *(sScript **) pScriptExec->pScript;

    UASSERT(603, SCRIPT_ALIGNED_32BIT(pGotoScript));

    ScriptPackageParameters(pGotoScript, &pScriptExec->pScript[4], &pScriptExec->pStack[12]);

    pScriptExec->pScript = pGotoScript;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript + 1];

    return 0;
}

/*
================
ScriptGosub
================
*/
static s32 ScriptGosub(void)
{
    sScript *pGosubScript;
    sScriptStack *pStack;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);

    pGosubScript = *(sScript **) pScriptExec->pScript;

    UASSERT(680, SCRIPT_ALIGNED_32BIT(pGosubScript));

    pStack = MemFragDEBUGCreate(pScriptVars->pPool, "X:/Dev/Libraries/SCRIPT/Src/Script.C", 684);
    if (!pStack) {
        UASSERT(688, 0);

        return 0;
    }

    pStack->pPrevStack = (struct _sScriptStack *) pScriptExec->pStack;
    pStack->pPrevParams = pScriptExec->pScript;

    ScriptPackageParameters(pGosubScript, &pScriptExec->pScript[4], (u8 *) (pStack + 1));

    pStack->pPrevScript = pScriptExec->pScript;

    pScriptExec->pScript = pGosubScript;
    pScriptExec->pStack = (u8 *) pStack;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript + 1];

    return 0;
}

/*
================
ScriptResume
================
*/
static s32 ScriptResume(void)
{
    UASSERT(820, 0);

    return 0;
}

/*
================
ScriptIf
================
*/
static s32 ScriptIf(void)
{
    int result;
    sScript *pElseScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pElseScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pElseScript;
    }

    return 0;
}

/*
================
ScriptElse
================
*/
static s32 ScriptElse(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript = &pScriptExec->pScript[pScriptExec->pScript[1] + 1];

    return 0;
}

/*
================
ScriptWhile
================
*/
static s32 ScriptWhile(void)
{
    int result;
    sScript *pEndWhileScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pEndWhileScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pEndWhileScript;
    }

    return 0;
}

/*
================
ScriptEndWhile
================
*/
static s32 ScriptEndWhile(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript -= (pScriptExec->pScript[1] - 1);

    return 0;
}

/*
================
ScriptUntil
================
*/
static s32 ScriptUntil(void)
{
    int result;
    sScript *pRepeatScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pRepeatScript = pScriptExec->pScript - pScriptExec->pScript[1];

    pScriptExec->pScript += 2;

    result = ScriptEvalIntegerExpression();

    if (result == 0) {
        pScriptExec->pScript = pRepeatScript;
    }

    return 0;
}

/*
================
ScriptSwitch
================
*/
static s32 ScriptSwitch(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptVars->switchResult = ScriptEvalIntegerExpression();

    return 0;
}

/*
================
ScriptEndSwitch
================
*/
static s32 ScriptEndSwitch(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    return 0;
}

/*
================
ScriptCase
================
*/
static s32 ScriptCase(void)
{
    sScript *pCaseScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pCaseScript = &pScriptExec->pScript[pScriptExec->pScript[1]] + 1;

    pScriptExec->pScript += 2;

    if (pScriptVars->switchResult != ScriptEvalIntegerExpression()) {
        pScriptExec->pScript = pCaseScript;
    }

    return 0;
}

/*
================
ScriptDefault
================
*/
static s32 ScriptDefault(void)
{
    sScript *pDefaultScript;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    UASSERT(1151, 0);

    pDefaultScript = &pScriptExec->pScript[pScriptExec->pScript[1]];

    pScriptExec->pScript += 2;

    return 0;
}

/*
================
ScriptBreak
================
*/
static s32 ScriptBreak(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;

    pScriptExec = pScriptVars->pExecution;

    pScriptExec->pScript++;

    pScriptExec->pScript = &pScriptExec->pScript[*pScriptExec->pScript];

    return 0;
}

/*
================
ScriptSet
================
*/
static s32 ScriptSet(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;
    u8 argType;
    u8 argument;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    argType = pScriptExec->pScript[1];
    argument = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    if (argType & 0x80) {
        switch (argType & 0xCU) {
        case 0:
            switch (argType & 0x30U) {
            case 32:
                UASSERT(1234, argument < gpScriptFnResHeader->numberOfLevelVars);

                pScriptVars->pLevelVars[argument].scInt = ScriptEvalIntegerExpression();
                break;
            case 48:
                UASSERT(1245, argument < gpScriptFnResHeader->numberOfLevelVars);

                pScriptVars->pLevelVars[argument].scFloat = ScriptEvalFloatExpression();
                break;
            }

            break;
        case 4:
            switch (argType & 0x30U) {
            case 32:
                UASSERT(1264, argument < gpScriptFnResHeader->numberOfGameVars);

                pScriptVars->pGameVars[argument].scInt = ScriptEvalIntegerExpression();
                break;
            case 48:
                UASSERT(1274, argument < gpScriptFnResHeader->numberOfGameVars);

                pScriptVars->pGameVars[argument].scFloat = ScriptEvalFloatExpression();
                break;
            }
            break;
        case 8:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 *pVar;

                    UASSERT(1293, argument < pScriptInst->numObjectVars * 4);

                    pVar = (s32 *) &pScriptInst->pObjectVars[argument];

                    UASSERT(1300, SCRIPT_ALIGNED_32BIT(pVar));

                    *pVar = ScriptEvalIntegerExpression();
                    break;
                }
            case 48:
                {
                    f32 *pVar;

                    UASSERT(1314, argument < pScriptInst->numObjectVars * 4);

                    pVar = (f32 *) &pScriptInst->pObjectVars[argument];

                    UASSERT(1321, SCRIPT_ALIGNED_32BIT(pVar));

                    *pVar = ScriptEvalFloatExpression();
                    break;
                }
            }

            break;
        case 12:
            switch (argType & 0x30U) {
            case 32:
                UASSERT(1340, argument < (SCRIPT_MAX_STACK_SIZE - 3));

                UASSERT(1343, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument]));

                *(int *) &pScriptExec->pStack[argument] = ScriptEvalIntegerExpression();
                break;
            case 48:
                UASSERT(1353, argument < (SCRIPT_MAX_STACK_SIZE - 3));

                UASSERT(1356, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument]));

                *(float *) &pScriptExec->pStack[argument] = ScriptEvalFloatExpression();
                break;
            }
            break;
        }
    } else {
        UASSERT(1368, 0);
    }

    return 0;
}

/*
================
ScriptEnd
================
*/
static s32 ScriptEnd(void)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptExecution *pScriptExec;
    sScriptStack *pStack;

    pScriptExec = pScriptVars->pExecution;

    pStack = (sScriptStack *) pScriptExec->pStack;

    if (!pStack->pPrevStack) {
        pScriptExec->bComplete = true;

        pScriptExec->pScript = NULL;
    } else {
        pScriptExec->pStack = (u8 *) pStack->pPrevStack;

        ScriptCopybackParameters(pStack->pPrevParams, (u8 *) (pStack + 1));

        pScriptExec->pScript = pStack->pPrevScript;
    }

    MemFragDEBUGDelete(pScriptVars->pPool, pStack, "X:/Dev/Libraries/SCRIPT/Src/Script.C", 1419);

    return 0;
}

/*
================
ScriptCallInteger
================
*/
static s32 ScriptCallInteger(void)
{
    u32 i;
    u32 numArguments;
    u32 functionNumber;
    s32 retVal;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;
    sScriptFnResDefinition *pScriptResFunc;
    sScriptParameters parameters;
    sScriptParameters *pScriptParams;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptParams = &parameters;

    functionNumber = pScriptExec->pScript[1];
    numArguments = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    UASSERT(1466, functionNumber < gpScriptFnResHeader->numberOfFunctions);

    pScriptResFunc = &gpScriptFnResHeader->pScriptFnResDefinitions[functionNumber];

    UASSERT(1471, numArguments == pScriptResFunc->numArguments);

    pScriptParams->numValidParams = numArguments;

    for (i = 0; i < numArguments; i++) {
        if (pScriptResFunc->varType[i] == 1) {
            pScriptParams->uParameters.scInt[i] = ScriptEvalIntegerExpression();
        } else {
            pScriptParams->uParameters.scFloat[i] = ScriptEvalFloatExpression();
        }
    }

    if (pScriptResFunc->pFunctionCode) {
        retVal = pScriptResFunc->pFunctionCode(pScriptParams);
    } else {
        if (gMemVar.pReportFunc) {
            if (pScriptResFunc->retType < 255U) {
                char msg[512];

                sprintf(msg, "!ERROR!: Script function %d is not registered!", functionNumber);
                gMemVar.pReportFunc(msg);

                pScriptResFunc->retType = 255;
            }
        } else {
            UASSERT(1512, pScriptResFunc->pFunctionCode != NULL);
        }
    }

    return retVal;
}

/*
================
ScriptCallFloat
================
*/
static f32 ScriptCallFloat(void)
{
    u32 i;
    u32 numArguments;
    u32 functionNumber;
    f32 retVal;
    sScriptClass *pScriptVars;
    sScriptExecution *pScriptExec;
    sScriptFnResDefinition *pScriptResFunc;
    sScriptParameters parameters;
    sScriptParameters *pScriptParams;

    pScriptVars = &gScriptVar;

    pScriptExec = pScriptVars->pExecution;

    pScriptParams = &parameters;

    functionNumber = pScriptExec->pScript[1];
    numArguments = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    UASSERT(1562, functionNumber < gpScriptFnResHeader->numberOfFunctions);

    pScriptResFunc = &gpScriptFnResHeader->pScriptFnResDefinitions[functionNumber];

    UASSERT(1567, numArguments == pScriptResFunc->numArguments);

    pScriptParams->numValidParams = numArguments;

    for (i = 0; i < numArguments; i++) {
        if (pScriptResFunc->varType[i] == 1) {
            pScriptParams->uParameters.scInt[i] = ScriptEvalIntegerExpression();
        } else {
            pScriptParams->uParameters.scFloat[i] = ScriptEvalFloatExpression();
        }
    }

    UASSERT(1585, pScriptResFunc->pFunctionCode != NULL);

    i = pScriptResFunc->pFunctionCode(pScriptParams);
    retVal = *(float *) &i;

    return retVal;
}

/*
================
ScriptEvalIntegerExpression
================
*/
static s32 ScriptEvalIntegerExpression(void)
{
    u8 argType;
    u8 argument0;
    u8 argument1;
    sScriptClass *pScriptVars;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    argType = *pScriptExec->pScript;
    argument0 = pScriptExec->pScript[1];
    argument1 = pScriptExec->pScript[2];

    pScriptExec->pScript++;

    switch (argType & 0xC0U) {
    case 64:
        switch (argType & 0x30U) {
        case 0:
            pScriptExec->pScript++;
            return argument0;
        case 16:
            {
                u16 argument;

                pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 1) & 0xFFFFFFFE);
                argument = *(u16 *) pScriptExec->pScript;
                pScriptExec->pScript += 2;
                return argument;
            }
        case 32:
            {
                s32 argument;

                pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
                argument = *(s32 *) pScriptExec->pScript;
                pScriptExec->pScript += 4;
                return argument;
            }
        case 48:
            {
                f32 argument;

                pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
                argument = *(f32 *) pScriptExec->pScript;
                pScriptExec->pScript += 4;
                return (int) argument;
            }
        }
        UASSERT(1670, 1==0);

        break;
    case 128:
    case 192:
        switch (argType & 0xCU) {
        case 0:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pLevelVars[argument0].scInt;

                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pLevelVars[argument0].scFloat;
                    return (int) temp;
                }
            }
            break;
        case 4:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pGameVars[argument0].scInt;
                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pGameVars[argument0].scFloat;

                    return (int) temp;
                }
            }
            break;
        case 8:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 *pVar;

                    UASSERT(1749, argument0 < pScriptInst->numObjectVars * 4);

                    pVar = (s32 *) &pScriptInst->pObjectVars[argument0];

                    UASSERT(1756, SCRIPT_ALIGNED_32BIT(pVar));

                    pScriptExec->pScript++;

                    return *pVar;
                }
            case 48:
                {
                    f32 *pVar;

                    UASSERT(1771, argument0 < pScriptInst->numObjectVars * 4);

                    pVar = (f32 *) &pScriptInst->pObjectVars[argument0];

                    UASSERT(1778, SCRIPT_ALIGNED_32BIT(pVar));

                    pScriptExec->pScript++;

                    return (int) *pVar;
                }
            }
            break;
        case 12:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    UASSERT(1801, argument0 < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(1804, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument0]));

                    pScriptExec->pScript++;

                    temp = *(s32 *) &pScriptExec->pStack[argument0];

                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    UASSERT(1822, argument0 < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(1825, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument0]));

                    pScriptExec->pScript++;

                    temp = *(f32 *) &pScriptExec->pStack[argument0];

                    return (int) temp;
                }
            }
            break;
        }
        break;
    case 0:
        {
            s32 op0;
            s32 op1;

            switch (argType) {
            case 0:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 + op1;
            case 1:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 - op1;
            case 2:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 * op1;
            case 3:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 / op1;
            case 4:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 % op1;
            case 5:
                op0 = ScriptEvalIntegerExpression();
                return op0 + 1;
            case 6:
                op0 = ScriptEvalIntegerExpression();
                return op0 - 1;
            case 7:
                op0 = ScriptEvalIntegerExpression();
                return op0;
            case 8:
                op0 = ScriptEvalIntegerExpression();
                return -op0;
            case 9:
                op0 = ScriptEvalIntegerExpression();
                return ~op0;
            case 10:
                op0 = ScriptEvalIntegerExpression();
                return op0 == 0;
            case 11:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 | op1;
            case 12:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 & op1;
            case 13:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 ^ op1;
            case 14:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 << op1;
            case 15:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 >> op1;
            case 16:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 || op1;
            case 17:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return !(op0 == 0 || op1 == 0);
            case 18:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 > op1;
            case 19:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 >= op1;
            case 20:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 == op1;
            case 21:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 != op1;
            case 22:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 < op1;
            case 23:
                op0 = ScriptEvalIntegerExpression();
                op1 = ScriptEvalIntegerExpression();
                return op0 <= op1;
            case 24:
                pScriptExec->pScript--;
                return ScriptCallInteger();
            default:
                UASSERT(1979, 0);
                break;
            }
        }

        break;

        break;
    }

    return 0;
}

/*
================
ScriptEvalFloatExpression
================
*/
static f32 ScriptEvalFloatExpression(void)
{
    u8 argType;
    u8 argument0;
    u8 argument1;
    sScriptClass *pScriptVars;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    argType = *pScriptExec->pScript;
    argument0 = pScriptExec->pScript[1];
    argument1 = pScriptExec->pScript[2];

    pScriptExec->pScript++;

    switch (argType & 0xC0U) {
    case 64:
        switch (argType & 0x30U) {
        case 32:
            {
                s32 argument;

                pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
                argument = *(s32 *) pScriptExec->pScript;
                pScriptExec->pScript += 4;
                return argument;
            }
        case 48:
            {
                f32 argument;

                pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
                argument = *(f32 *) pScriptExec->pScript;
                pScriptExec->pScript += 4;
                return argument;
            }
        }
        UASSERT(2059, 1==0);

        break;
    case 128:
    case 192:
        switch (argType & 0xCU) {
        case 0:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pLevelVars[argument0].scInt;

                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pLevelVars[argument0].scFloat;
                    return temp;
                }
            }
            break;
        case 4:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pGameVars[argument0].scInt;

                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    pScriptExec->pScript++;
                    temp = pScriptVars->pGameVars[argument0].scFloat;

                    return temp;
                }
            }
            break;
        case 8:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 *pVar;

                    UASSERT(2139, argument0 < pScriptInst->numObjectVars * 4);

                    pVar = (s32 *) &pScriptInst->pObjectVars[argument0];

                    UASSERT(2146, SCRIPT_ALIGNED_32BIT(pVar));

                    pScriptExec->pScript++;

                    return *pVar;
                }
            case 48:
                {
                    f32 *pVar;

                    UASSERT(2161, argument0 < pScriptInst->numObjectVars * 4);

                    pVar = (f32 *) &pScriptInst->pObjectVars[argument0];

                    UASSERT(2168, SCRIPT_ALIGNED_32BIT(pVar));

                    pScriptExec->pScript++;

                    return *pVar;
                }
            }
            break;
        case 12:
            switch (argType & 0x30U) {
            case 32:
                {
                    s32 temp;

                    UASSERT(2190, argument0 < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(2193, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument0]));

                    pScriptExec->pScript++;

                    temp = *(s32 *) &pScriptExec->pStack[argument0];

                    return temp;
                }
            case 48:
                {
                    f32 temp;

                    UASSERT(2210, argument0 < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(2213, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[argument0]));

                    pScriptExec->pScript++;

                    temp = *(f32 *) &pScriptExec->pStack[argument0];

                    return temp;
                }
            }
            break;
        }
        break;
    case 0:
        {
            f32 op0;
            f32 op1;

            switch (argType) {
            case 0:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 + op1;
            case 1:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 - op1;
            case 2:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 * op1;
            case 3:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 / op1;
            case 4:
                UASSERT(2259, 0);
                break;
            case 5:
                op0 = ScriptEvalFloatExpression();
                return op0 + 1.0f;
            case 6:
                op0 = ScriptEvalFloatExpression();
                return op0 - 1.0f;
            case 7:
                op0 = ScriptEvalFloatExpression();
                return op0;
            case 8:
                op0 = ScriptEvalFloatExpression();
                return -op0;
            case 9:
                UASSERT(2283, 0);
                break;
            case 10:
                UASSERT(2288, 0);
                break;
            case 11:
                UASSERT(2293, 0);
                break;
            case 12:
                UASSERT(2298, 0);
                break;
            case 13:
                UASSERT(2303, 0);
                break;
            case 14:
                UASSERT(2308, 0);
                break;
            case 15:
                UASSERT(2313, 0);
                break;
            case 16:
                UASSERT(2319, 0);
                break;
            case 17:
                UASSERT(2324, 0);
                break;
            case 18:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 > op1 ? 1.0f : 0.0f;
            case 19:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 >= op1 ? 1.0f : 0.0f;
            case 20:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 == op1 ? 1.0f : 0.0f;
            case 21:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 != op1 ? 1.0f : 0.0f;
            case 22:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 < op1 ? 1.0f : 0.0f;
            case 23:
                op0 = ScriptEvalFloatExpression();
                op1 = ScriptEvalFloatExpression();
                return op0 <= op1 ? 1.0f : 0.0f;
            case 24:
                pScriptExec->pScript--;
                return ScriptCallFloat();
            default:
                UASSERT(2368, 0);

                break;
            }
        }
        break;

        break;
    }

    return 0.0f;
}

/*
================
ScriptPackageParameters
================
*/
static void ScriptPackageParameters(sScript *pCalledScript, sScript *pParameters, u8 *pOutput)
{
    sScriptExecution *pScriptExec = gScriptVar.pExecution;
    u8 paramType;
    u8 numParameters;

    numParameters = *pParameters;

    UASSERT(2399, pCalledScript != NULL);

    UASSERT(2402, pParameters != NULL);

    UASSERT(2405, pOutput != NULL);

    UASSERT(2408, numParameters == (*pCalledScript));

    pScriptExec->pScript = &pParameters[1];

    pCalledScript++;

    while (numParameters) {
        paramType = *pCalledScript;

        pCalledScript++;

        switch (paramType & 0x30U) {
        case 32:
            pOutput = (u8 *) ((int) (pOutput + 3) & 0xFFFFFFFC);
            *(int *) pOutput = ScriptEvalIntegerExpression();
            pOutput += 4;
            break;
        case 48:
            pOutput = (u8 *) ((int) (pOutput + 3) & 0xFFFFFFFC);
            *(float *) pOutput = ScriptEvalFloatExpression();
            pOutput += 4;
            break;
        }

        numParameters--;
    }
}

/*
================
ScriptCopybackParameters
================
*/
static void ScriptCopybackParameters(sScript *pOldScript, u8 *pInput)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;
    s32 iValue;
    f32 fValue;
    u8 paramType;
    u8 numParameters;
    sScript *pScript;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    iValue = 0;

    fValue = 0.0f;

    pScript = *(sScript **) pOldScript;
    pOldScript += 4;

    numParameters = *pOldScript;

    UASSERT(2481, numParameters == (*pScript));

    pScript++;
    pOldScript++;

    pScriptExec->pScript = pOldScript;

    while (numParameters) {
        paramType = *pScript;

        pScript++;

        switch (paramType & 0x30U) {
        case 32:
            pInput = (u8 *) ((int) (pInput + 3) & 0xFFFFFFFC);
            iValue = *(s32 *) pInput;
            pInput += 4;
            break;
        case 48:
            pInput = (u8 *) ((int) (pInput + 3) & 0xFFFFFFFC);
            fValue = *(f32 *) pInput;
            pInput += 4;
            break;
        }

        if ((paramType & 0xC0 & 0xFF) != 192) {
            ScriptEvalIntegerExpression();
        } else {
            u8 varType = *pScriptExec->pScript;
            u8 varIndex = pScriptExec->pScript[1];

            pScriptExec->pScript += 2;

            switch (varType & 0xCU) {
            case 0:
                switch (varType & 0x30U) {
                case 32:
                    UASSERT(2548, varIndex < gpScriptFnResHeader->numberOfLevelVars);
                    pScriptVars->pLevelVars[varIndex].scInt = iValue;
                    break;
                case 48:
                    UASSERT(2555, varIndex < gpScriptFnResHeader->numberOfLevelVars);
                    pScriptVars->pLevelVars[varIndex].scFloat = fValue;
                    break;
                }
                break;
            case 4:
                switch (varType & 0x30U) {
                case 32:
                    UASSERT(2568, varIndex < gpScriptFnResHeader->numberOfGameVars);
                    pScriptVars->pGameVars[varIndex].scInt = iValue;
                    break;
                case 48:
                    UASSERT(2576, varIndex < gpScriptFnResHeader->numberOfGameVars);
                    pScriptVars->pGameVars[varIndex].scFloat = fValue;
                    break;
                }
                break;
            case 8:
                switch (varType & 0x30U) {
                case 32:
                    UASSERT(2589, varIndex < ((pScriptInst->numObjectVars * 4) - 3));

                    UASSERT(2592, SCRIPT_ALIGNED_32BIT(&pScriptInst->pObjectVars[varIndex]));

                    *(int *) &pScriptInst->pObjectVars[varIndex] = iValue;
                    break;
                case 48:
                    UASSERT(2601, varIndex < ((pScriptInst->numObjectVars * 4)- 3));

                    UASSERT(2604, SCRIPT_ALIGNED_32BIT(&pScriptInst->pObjectVars[varIndex]));

                    *(float *) &pScriptInst->pObjectVars[varIndex] = fValue;
                    break;
                }
                break;
            case 12:
                switch (varType & 0x30U) {
                case 32:
                    UASSERT(2620, varIndex < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(2623, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[varIndex]));

                    *(int *) &pScriptExec->pStack[varIndex] = iValue;
                    break;
                case 48:
                    UASSERT(2633, varIndex < (SCRIPT_MAX_STACK_SIZE - 3));

                    UASSERT(2636, SCRIPT_ALIGNED_32BIT(&pScriptExec->pStack[varIndex]));

                    *(float *) &pScriptExec->pStack[varIndex] = fValue;
                    break;
                }
                break;
            }
        }
        numParameters--;
    }
}

/*
================
ScriptRegisterFnBlock
================
*/
void ScriptRegisterFnBlock(void **ppFunctionCodeList)
{
    ScriptRegisterFnBlockAt(ppFunctionCodeList, 0);
}

/*
================
ScriptRegisterFnBlockAt
================
*/
void ScriptRegisterFnBlockAt(void **ppFunctionCodeList, int start)
{
    int index = 0;

    while (ppFunctionCodeList[index]) {
        ScriptRegisterFn(index + start, ppFunctionCodeList[index]);

        index++;
    }
}

/*
================
ScriptRegisterFn
================
*/
void ScriptRegisterFn(int scriptFunctionIndex, void *pFunctionCode)
{
    UASSERT(2684, gpScriptFnResHeader);
    UASSERT(2685, gpScriptFnResHeader->pScriptFnResDefinitions);

    gpScriptFnResHeader->pScriptFnResDefinitions[scriptFunctionIndex].pFunctionCode = pFunctionCode;
}

/*
================
ScriptTimedFunctionsInit
================
*/
void ScriptTimedFunctionsInit(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        gScriptVar.scriptTimedFnList[i].delayMs = 0;
        gScriptVar.scriptTimedFnList[i].nextMs = 0;
        gScriptVar.scriptTimedFnList[i].pScriptCode = NULL;
    }
}

/*
================
ScriptAddTimedFunction
================
*/
int ScriptAddTimedFunction(u8 *pScriptCode, int delayTime, tTime time)
{
    int id = -1;
    int i;

    for (i = 0; i < 32; i++) {
        if (gScriptVar.scriptTimedFnList[i].delayMs == 0) {
            gScriptVar.scriptTimedFnList[i].delayMs = delayTime;
            gScriptVar.scriptTimedFnList[i].nextMs = time + delayTime;
            gScriptVar.scriptTimedFnList[i].pScriptCode = pScriptCode;
            id = i;
            break;
        }
    }

    UASSERT(2747, id != -1);

    return id;
}

/*
================
ScriptDeleteTimedFunction
================
*/
void ScriptDeleteTimedFunction(u8 *pScriptCode, int id)
{
    if (id >= 0) {
        gScriptVar.scriptTimedFnList[id].delayMs = 0;
        gScriptVar.scriptTimedFnList[id].nextMs = 0;
        gScriptVar.scriptTimedFnList[id].pScriptCode = NULL;
    } else {
        int i;
        int count;

        count = -id;

        for (i = 0; i < 32; i++) {
            if (gScriptVar.scriptTimedFnList[i].pScriptCode == pScriptCode) {
                gScriptVar.scriptTimedFnList[i].delayMs = 0;
                gScriptVar.scriptTimedFnList[i].nextMs = 0;
                gScriptVar.scriptTimedFnList[i].pScriptCode = NULL;
                count--;
                if (count == 0) {
                    break;
                }
            }
        }
    }
}

/*
================
ScriptProcessTimedFunctions
================
*/
void ScriptProcessTimedFunctions(tTime time)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (gScriptVar.scriptTimedFnList[i].pScriptCode) {
            if (time > (int) gScriptVar.scriptTimedFnList[i].nextMs) {
                u8 *pScript = gScriptVar.scriptTimedFnList[i].pScriptCode;
                sScriptInstance scriptInst;
                sScriptClass *pScriptVars;

                pScriptVars = &gScriptVar;

                scriptInst.numObjectVars = 0;
                scriptInst.pObject = NULL;
                scriptInst.pObjectVars = NULL;

                if (!MemFragPoolDEBUGCreate((sMemFragPool **) pScriptVars, 10, 50, 52, 0,
                        "X:/Dev/Libraries/SCRIPT/Src/Script.C", 2812)) {
                    UASSERT(2816, 0);
                }

                ScriptLevelInit();

                ScriptExecute(&scriptInst, pScript);

                if (pScriptVars->pPool) {
                    MemFragPoolDEBUGDelete((sMemFragPool **) pScriptVars, "X:/Dev/Libraries/SCRIPT/Src/Script.C", 2832);
                }

                ScriptLevelTerm();

                gScriptVar.scriptTimedFnList[i].nextMs += gScriptVar.scriptTimedFnList[i].delayMs;
            }
        }
    }
}

/*
================
ScriptFnDummy
================
*/
void ScriptFnDummy(sScriptParameters *pIgnored)
{
}

/*
================
ScriptGetGameVar
================
*/
u32 ScriptGetGameVar(u32 eScriptGameVar)
{
    sScriptClass *pScriptVars = &gScriptVar;

    UASSERTTEXT(2854, eScriptGameVar < SCRIPT_GAMEVAR_COUNT, "This is _probably_ out of range. Please Check.");

    return pScriptVars->pGameVars[eScriptGameVar].scInt;
}

/*
================
ScriptGetLevelVar
================
*/
u32 ScriptGetLevelVar(u32 eScriptLevelVar)
{
    sScriptClass *pScriptVars = &gScriptVar;

    UASSERTTEXT(2863, eScriptLevelVar < SCRIPT_LEVELVAR_COUNT, "This is _probably_ out of range. Please Check.");

    return pScriptVars->pLevelVars[eScriptLevelVar].scInt;
}

/*
================
ScriptSetGameVar
================
*/
u32 ScriptSetGameVar(u32 eScriptGameVar, u32 value)
{
    sScriptClass *pScriptVars = &gScriptVar;
    u32 previous;

    UASSERTTEXT(2875, eScriptGameVar < SCRIPT_GAMEVAR_COUNT, "This is _probably_ out of range. Please Check.");

    previous = pScriptVars->pGameVars[eScriptGameVar].scInt;
    pScriptVars->pGameVars[eScriptGameVar].scInt = value;
    return previous;
}

/*
================
ScriptSetLevelVar
================
*/
u32 ScriptSetLevelVar(u32 eScriptLevelVar, u32 value)
{
    sScriptClass *pScriptVars = &gScriptVar;
    u32 previous;

    UASSERTTEXT(2887, eScriptLevelVar < SCRIPT_LEVELVAR_COUNT, "This is _probably_ out of range. Please Check.");

    previous = pScriptVars->pLevelVars[eScriptLevelVar].scInt;
    pScriptVars->pLevelVars[eScriptLevelVar].scInt = value;
    return previous;
}

/*
================
ScriptGetGameVarF
================
*/
f32 ScriptGetGameVarF(u32 eScriptGameVar)
{
    sScriptClass *pScriptVars = &gScriptVar;

    UASSERTTEXT(2898, eScriptGameVar < SCRIPT_GAMEVAR_COUNT, "This is _probably_ out of range. Please Check.");

    return pScriptVars->pGameVars[eScriptGameVar].scFloat;
}

/*
================
ScriptGetLevelVarF
================
*/
f32 ScriptGetLevelVarF(u32 eScriptLevelVar)
{
    sScriptClass *pScriptVars = &gScriptVar;

    UASSERTTEXT(2907, eScriptLevelVar < SCRIPT_LEVELVAR_COUNT, "This is _probably_ out of range. Please Check.");

    return pScriptVars->pLevelVars[eScriptLevelVar].scFloat;
}

/*
================
ScriptSetGameVarF
================
*/
f32 ScriptSetGameVarF(u32 eScriptGameVar, f32 value)
{
    sScriptClass *pScriptVars = &gScriptVar;
    f32 previous;

    UASSERTTEXT(2919, eScriptGameVar < SCRIPT_GAMEVAR_COUNT, "This is _probably_ out of range. Please Check.");

    previous = pScriptVars->pGameVars[eScriptGameVar].scFloat;
    pScriptVars->pGameVars[eScriptGameVar].scFloat = value;
    return previous;
}

/*
================
ScriptSetLevelVarF
================
*/
f32 ScriptSetLevelVarF(u32 eScriptLevelVar, f32 value)
{
    sScriptClass *pScriptVars = &gScriptVar;
    f32 previous;

    UASSERTTEXT(2931, eScriptLevelVar < SCRIPT_LEVELVAR_COUNT, "This is _probably_ out of range. Please Check.");

    previous = pScriptVars->pLevelVars[eScriptLevelVar].scFloat;
    pScriptVars->pLevelVars[eScriptLevelVar].scFloat = value;
    return previous;
}

/*
================
ScriptFnReadMemoryU32
================
*/
u32 ScriptFnReadMemoryU32(sScriptParameters *pParams)
{
    sScriptClass *pScriptVars = &gScriptVar;
    u32 *pMemory;
    u32 index;

    pMemory = (u32 *) pParams->uParameters.scInt[0];
    index = pParams->uParameters.scInt[1];

    UASSERT(2946, pParams->numValidParams==2);

    UASSERT(2949, pMemory != NULL);
    UASSERT(2950, (u32)pMemory > 1000);

    return pMemory[index];
}
