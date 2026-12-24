// FeckLib.c -- the menu library: runs a menu's layers, objects, options and scripts, and switches between menus

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "utility/inc/Utility.h"

sFeckLibClass gFeckLibVar;

f32 defaultVerts128[8] = { 100.0f, 228.0f, 228.0f, 228.0f, 100.0f, 100.0f, 228.0f, 100.0f };

/*
================
FeckLibTest
================
*/
void FeckLibTest(void)
{
    bool bExit = false;

    do {
        DebugPrintf(4, "Welcome to the Feck Sys Tester...\n\n");

        FeckLibInit();

        FeckLibSetCurrentMenu(FeckLibResGetStartMenuIdx());

        while (bExit == false) {
            InputPadClearHitsAllPads();
            InputPadUpdateState();

            bExit = InputPadIsButtonHit(0, PAD_START);
            FeckLibProcess();
        }

        FeckLibTerm();
    } while (bExit == false);
}

/*
================
FeckLibExecuteScript
================
*/
void FeckLibExecuteScript(sFeckObject *pObj, sScript *pScript)
{
    if (pScript) {
        sScriptInstance scriptInst;
        sScriptClass *pScriptVars;

        pScriptVars = &gScriptVar;

        scriptInst.numObjectVars = 0;
        scriptInst.pObject = NULL;
        scriptInst.pObjectVars = NULL;

        gFeckLibVar.pCurrentObj = pObj;

        ScriptExecute(&scriptInst, pScript);
    }
}

/*
================
FeckLibProcessObjectState
================
*/
void FeckLibProcessObjectState(sFeckObject *pObj)
{
    sFeckLibClass *pG = &gFeckLibVar;

    if (pObj->renderFrac < 1.0f) {
        {
            f32 optionFade = FeckLibResGetOptionFade();

            if (optionFade > 0.0f) {
                pObj->renderFrac += 16.6667f / optionFade;
            } else {
                pObj->renderFrac += 0.08f;
            }

            if (pObj->renderFrac > 1.0f) {
                pObj->renderFrac = 1.0f;
            }
        }
        return;

        pObj->renderFrac = pG->optionFrac > 1.0f ? 1.0f : pG->optionFrac + 0.0f;
    }
}

/*
================
FeckLibProcessObjectScripts
================
*/
void FeckLibProcessObjectScripts(sFeckObject *pObj, eFeckLibScriptEvents event)
{
    if (pObj->events[event].eventEnabled) {
        sScript *pScript = pObj->events[event].script;

        if (pScript) {
            FeckLibExecuteScript(pObj, pScript);
        }
    }
}

/*
================
FeckLibProcessLayer
================
*/
void FeckLibProcessLayer(sFeckObjectLayer *pLayer)
{
}

/*
================
FeckLibProcessObjects
================
*/
void FeckLibProcessObjects(void)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;
    sFeckObjectLayer *pLayerPtr;
    sFeckObject *pObj;
    bool bMenuChanged;

    bMenuChanged = pG->bMenuChanged;

    pG->bMenuChanged = false;

    if (pG->pCurrentMenu) {
        pLayerPtr = (sFeckObjectLayer *) pG->pCurrentMenu->pLayerLst;

        while (pLayerPtr) {
            pG->pCurrentLayer = pLayerPtr;

            FeckLibProcessLayer(pLayerPtr);

            if (bMenuChanged) {
                FeckLibProcessObjectScripts((sFeckObject *) pLayerPtr, FECKLIB_EVENT_PRE_DISPLAY);
            }
            FeckLibProcessObjectScripts((sFeckObject *) pLayerPtr, FECKLIB_EVENT_PER_FRAME_PRE_DISPLAY);

            FeckLibProcessObjectState((sFeckObject *) pLayerPtr);

            pObj = pLayerPtr->pObjectLst;

            while (pObj) {
                pG->pCurrentObj = pObj;

                if (bMenuChanged) {
                    FeckLibProcessObjectScripts(pObj, FECKLIB_EVENT_PRE_DISPLAY);
                }
                FeckLibProcessObjectScripts(pObj, FECKLIB_EVENT_PER_FRAME_PRE_DISPLAY);

                FeckLibProcessObjectState(pObj);
                pObj = pObj->pNext;
            }

            pLayerPtr = (sFeckObjectLayer *) pLayerPtr->objHead.pNext;
        }
    }
}

/*
================
FeckLibProcess
================
*/
void FeckLibProcess(void)
{
    sFeckLibClass *pG = &gFeckLibVar;
    u64 newTime;
    f32 menuFade;
    f32 optionFade;
    static f32 totalTime = 0.0f;
    static f32 maxTotalTime = 0.0f;

    if (pG->bInitialised == false) {
        return;
    }

restart:
    newTime = GetTimeMS();

    menuFade = FeckLibResGetMenuFade();
    if (menuFade > 0.0f) {
        pG->menuFrac += (unsigned int) (int) (newTime - pG->startFrameTime) / menuFade;
    } else {
        pG->menuFrac = 1.0f;
    }
    optionFade = FeckLibResGetOptionFade();
    if (optionFade > 0.0f) {
        pG->optionFrac += (unsigned int) (int) (newTime - pG->startFrameTime) / optionFade;
    } else {
        pG->optionFrac = 1.0f;
    }
    pG->startFrameTime = newTime;

    if (pG->nextMenu != pG->currentMenu) {
        pG->previousMenu = pG->currentMenu;
        pG->currentMenu = pG->nextMenu;

        UASSERT(286, gFeckLibResVar.pFeckProject->pMenuArray[pG->currentMenu]);

        FeckLibSwitchMenuPtr(gFeckLibResVar.pFeckProject->pMenuArray[pG->currentMenu]);
    }

    FeckLibProcessObjects();

    if (pG->nextMenu != pG->currentMenu) {
        goto restart;
    }
    FeckLibInput();
}

/*
================
FeckLibSetStartMenu
================
*/
s32 FeckLibSetStartMenu(s32 startMenuIdx)
{
    sFeckLibClass *pG = &gFeckLibVar;
    s32 oldValue = pG->startMenuIdx;

    pG->startMenuIdx = startMenuIdx;

    return oldValue;
}

/*
================
FeckLibPreInit
================
*/
void FeckLibPreInit(void)
{
    sFeckLibClass *pG = &gFeckLibVar;

    FeckLibSetStartMenu(-1);
}

/*
================
FeckLibInit
================
*/
void FeckLibInit(void)
{
    sFeckLibClass *pG = &gFeckLibVar;

    pG->bInitialised = true;

    PerfMonInit(&pG->perfMon);

    FeckLibInitFrontEnd();

    FeckLibResInit();

    FeckLibInputSetLinkMode(0);

    srand((int) GetCPUTicks());

    FeckRegisterScripts();
}

/*
================
FeckLibTerm
================
*/
void FeckLibTerm(void)
{
    sFeckLibClass *pG = &gFeckLibVar;

    if (pG->bInitialised) {
        FeckLibResTerm();
    }

    pG->pCurrentLayer = NULL;
    pG->pCurrentMenu = NULL;
    pG->pCurrentObj = NULL;

    pG->bInitialised = false;
}

/*
================
FeckLibInitFrontEnd
================
*/
bool FeckLibInitFrontEnd(void)
{
    sFeckLibClass *pG = &gFeckLibVar;

    pG->nextMenu = pG->currentMenu = pG->previousMenu = 0;

    pG->parentMenuTag = 0;

    pG->menuFrac = pG->optionFrac = 1.0f;
    pG->startFrameTime = GetTimeMS();

    pG->bExit = false;

    return true;
}

/*
================
FeckLibFreeFrontEnd
================
*/
void FeckLibFreeFrontEnd(void)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckMenu *pMenu;
    s32 i;

    for (i = 0; i < 512; i++) {
        pMenu = FeckLibGetMenuTag(i);
        if (pMenu) {
            FeckLibFreeMenu(pMenu);
        }
    }
}

/*
================
FeckLibSetCurrentMenu
================
*/
void FeckLibSetCurrentMenu(s32 menuTag)
{
    sFeckLibClass *pG = &gFeckLibVar;

    UASSERT(430, menuTag >= 0);

    if (menuTag == 0) {
        menuTag = 1;
    }
    FeckLibSwitchMenuTag(menuTag);
}

/*
================
FeckLibSetCurrentMenuIdx
================
*/
void FeckLibSetCurrentMenuIdx(s32 menuIdx)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;
    s32 i;
    s32 menuTag;

    menuTag = -1;

    UASSERT(446, menuIdx >= 0);
    UASSERT(447, pRes->pFeckProject);

    for (i = 0; i < 512; i++) {
        if (pRes->pFeckProject->pMenuArray[i]) {
            menuTag++;
        }

        if (menuIdx == menuTag) {
            FeckLibSwitchMenuTag(i);
            break;
        }
    }
}

/*
================
FeckLibMenuCount
================
*/
s32 FeckLibMenuCount(void)
{
    if (gFeckLibResVar.pFeckProject) {
        return gFeckLibResVar.pFeckProject->numMenus;
    } else {
        return 0;
    }
}

/*
================
FeckLibGetObjectIdx
================
*/
sFeckObject *FeckLibGetObjectIdx(sFeckObject *pObjList, s32 idx)
{
    sFeckObject *pObj = pObjList;

    while (pObj && idx-- != 0) {
        pObj = pObj->pNext;
    }

    return pObj;
}

/*
================
FeckLibGetObjectTag
================
*/
sFeckObject *FeckLibGetObjectTag(sFeckObject *pObjList, u32 tag)
{
    sFeckObject *pObj = pObjList;

    while (pObj) {
        if (pObj->tag == tag) {
            return pObj;
        }

        pObj = pObj->pNext;
    }

    return NULL;
}

/*
================
FeckLibGetObjectMenuTag
================
*/
sFeckObject *FeckLibGetObjectMenuTag(sFeckMenu *pMenu, u32 tag)
{
    sFeckObjectLayer *pLayer = (sFeckObjectLayer *) pMenu->pLayerLst;

    while (pLayer) {
        sFeckObject *pObj = pLayer->pObjectLst;

        if (pLayer->objHead.tag == tag) {
            return (sFeckObject *) pLayer;
        }

        while (pObj) {
            if (pObj->tag == tag) {
                return pObj;
            }

            pObj = pObj->pNext;
        }

        pLayer = (sFeckObjectLayer *) pLayer->objHead.pNext;
    }

    return NULL;
}

/*
================
FeckLibGetTexture
================
*/
sFeckTexture *FeckLibGetTexture(sFeckObject *pObj, s32 state)
{
    sFeckTexture *pTexture = NULL;

    if (state == -1) {
        state = (int) pObj->state;
    }
    if (pObj->numStates > state) {
        switch (pObj->type) {
        case FECK_OBJ_TYPE_LAYER:
            {
                sFeckObjectLayer *pL;

                pL = (sFeckObjectLayer *) pObj;
                pTexture = pL->state[state].pTexture;
                break;
            }
        case FECK_OBJ_TYPE_SPRITE:
            {
                sFeckObjectSprite *pS;

                pS = (sFeckObjectSprite *) pObj;
                pTexture = pS->state[state].pTexture;
                break;
            }
        case FECK_OBJ_TYPE_TEXT:
            break;
        case FECK_OBJ_TYPE_ANIM:
        case FECK_OBJ_TYPE_MODEL:
            break;

            break;
        default:
            UASSERT(564, 0);
        }
    }
    return pTexture;
}

/*
================
FeckLibGetVerts
================
*/
sVec2 *FeckLibGetVerts(sFeckObject *pObj, s32 state)
{
    sVec2 *pVerts = NULL;

    if (state == -1) {
        state = pObj->state;
    } else {
        if (state == -2) {
            static sVec2 dstVerts[4];

            FeckLibRenderLERPVerts(dstVerts, FeckLibGetVerts(pObj, pObj->state),
                    FeckLibGetVerts(pObj, pObj->prevState), pObj->renderFrac);

            FeckLibRenderMoveVerts(dstVerts, gFeckLibRenderVar.layerX, gFeckLibRenderVar.layerY);

            return dstVerts;
        }
    }
    if (pObj->numStates <= state) {
        state = 0;
    }
    if (pObj->numStates > state) {
        switch (pObj->type) {
        case FECK_OBJ_TYPE_LAYER:
            {
                sFeckObjectLayer *pL;

                pL = (sFeckObjectLayer *) pObj;
                pVerts = pL->state[state].vert;
                break;
            }
        case FECK_OBJ_TYPE_TEXT:
            {
                sFeckObjectText *pT;

                pT = (sFeckObjectText *) pObj;
                pVerts = pT->state[state].vert;
                break;
            }
        case FECK_OBJ_TYPE_SPRITE:
            {
                sFeckObjectSprite *pS;

                pS = (sFeckObjectSprite *) pObj;
                pVerts = pS->state[state].vert;
                break;
            }
        case FECK_OBJ_TYPE_ANIM:
            {
                sFeckObjectAnim *pA;

                pA = (sFeckObjectAnim *) pObj;
                pVerts = pA->state[state].vert;
                break;
            }
        case FECK_OBJ_TYPE_MODEL:
            {
                sFeckObjectModel *pM;

                pM = (sFeckObjectModel *) pObj;
                pVerts = pM->state[state].vert;
                break;
            }
        default:
            UASSERT(632, 0);
        }
    }
    return pVerts;
}

/*
================
FeckLibNudgeObjectPos
================
*/
void FeckLibNudgeObjectPos(sFeckObject *pObj, f32 x, f32 y)
{
    sVec2 *pV = FeckLibGetVerts(pObj, -1);

    pV->x += x;
    pV->y += y;
    pV[1].x += x;
    pV[1].y += y;
    pV[2].x += x;
    pV[2].y += y;
    pV[3].x += x;
    pV[3].y += y;
}

/*
================
FeckLibSizeOf
================
*/
u32 FeckLibSizeOf(sFeckObject *pObj)
{
    s32 size;

    switch (pObj->type) {
    case FECK_OBJ_TYPE_MODEL:
        size = 1496;
        size -= (16 - pObj->numStates) * 80;
        break;
    case FECK_OBJ_TYPE_ANIM:
        size = 1744;
        size -= (16 - pObj->numStates) * 84;
        break;
    case FECK_OBJ_TYPE_LAYER:
        size = 1960;
        size -= (16 - pObj->numStates) * 40;
        break;
    case FECK_OBJ_TYPE_SPRITE:
        size = 1376;
        size -= (16 - pObj->numStates) * 72;
        break;
    case FECK_OBJ_TYPE_TEXT:
        size = 1004;
        size -= (16 - pObj->numStates) * 48;
        break;
    default:
        UASSERT(699, 0);
        return 1;
    }
    return size;
}

/*
================
FeckLibRotatePoint
================
*/
void FeckLibRotatePoint(f32 *x, f32 *y, f32 aboutX, f32 aboutY, f32 angleDeg)
{
    f32 xtemp;
    f32 ytemp;
    f32 cosz;
    f32 sinz;
    f32 pointX = *x - aboutX;
    f32 pointY = *y - aboutY;

    angleDeg *= ONE_DEGREE;
    cosz = cosf(angleDeg);
    sinz = sinf(angleDeg);

    xtemp = pointX * cosz + pointY * sinz;
    ytemp = pointY * cosz - pointX * sinz;

    xtemp += aboutX;
    ytemp += aboutY;

    *x = xtemp;
    *y = ytemp;
}

/*
================
FeckLibRotateVerts
================
*/
void FeckLibRotateVerts(sVec2 *pVerts, s32 numVerts, f32 aboutX, f32 aboutY, f32 angle)
{
    if (angle != 0.0f) {
        while (--numVerts >= 0) {
            FeckLibRotatePoint(&pVerts[numVerts].x, &pVerts[numVerts].y, aboutX, aboutY, angle);
        }
    }
}

/*
================
FeckLibRotateSpriteVerts
================
*/
void FeckLibRotateSpriteVerts(sFeckObject *pObj, sVec2 *pVerts)
{
    sFeckObjectSprite *pS = (sFeckObjectSprite *) pObj;
    sFeckObjectSpriteState *pSS = &pS->state[(int) pObj->state];

    FeckLibRotateSpriteStateVerts(pSS, pVerts);
}

/*
================
FeckLibRotateSpriteStateVerts
================
*/
void FeckLibRotateSpriteStateVerts(sFeckObjectSpriteState *pSS, sVec2 *pVerts)
{
    f32 x;
    f32 y;

    x = (pVerts[1].x + pVerts->x) / 2.0f;
    y = (pVerts[2].y + pVerts->y) / 2.0f;
    x += pSS->aboutX;
    y += pSS->aboutY;

    FeckLibRotateVerts(pVerts, 4, x, y, pSS->rotAngle);
}

/*
================
FeckLibGetMenuTag
================
*/
sFeckMenu *FeckLibGetMenuTag(u32 menuTag)
{
    return gFeckLibResVar.pFeckProject->pMenuArray[menuTag];
}

/*
================
FeckLibGetMenuIdx
================
*/
sFeckMenu *FeckLibGetMenuIdx(s32 idx)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;
    s32 i;
    s32 menuTag;

    menuTag = -1;

    UASSERT(774, idx >= 0);
    UASSERT(775, pRes->pFeckProject);

    for (i = 0; i < 512; i++) {
        if (pRes->pFeckProject->pMenuArray[i]) {
            menuTag++;
        }

        if (idx == menuTag) {
            return gFeckLibResVar.pFeckProject->pMenuArray[i];
        }
    }

    return NULL;
}

/*
================
FeckLibGetMenuName
================
*/
sFeckMenu *FeckLibGetMenuName(char *pName)
{
    sFeckMenu *pMenu;
    s32 i;

    for (i = 0; i < gFeckLibResVar.pFeckProject->numMenus; i++) {
        pMenu = gFeckLibResVar.pFeckProject->pMenuArray[i];
        if (pMenu && !strcasecmp(pName, pMenu->name)) {
            return pMenu;
        }
    }

    return NULL;
}

/*
================
FeckLibSetDefaultLayer
================
*/
bool FeckLibSetDefaultLayer(sFeckMenu *pMenu)
{
    sFeckObject *pObj;
    bool bDefaultFound = false;

    pObj = pMenu->pLayerLst;
    while (pObj) {
        if (pObj->objectFlags & 0x20) {
            pMenu->pCurrentLayer = (sFeckObjectLayer *) pObj;
            bDefaultFound = true;
            break;
        }
        pObj = pObj->pNext;
    }
    return bDefaultFound;
}

/*
================
FeckLibSwitchMenuPtr
================
*/
bool FeckLibSwitchMenuPtr(sFeckMenu *pMenu)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;

    if (!pMenu) {
        return false;
    } else {
        u32 tag;

        pG->bMenuChanged = true;
        pG->pPrevMenu = pG->pCurrentMenu;
        pG->pCurrentMenu = pMenu;

        pG->menuFrac = 0.0f;
        pG->optionFrac = 1.0f;

        FeckLibSetDefaultLayer(pMenu);

        if (pMenu->pCurrentLayer) {
            if (pMenu->pCurrentLayer->objHead.objectFlags & 0x40) {
                FeckLibSetCurrentOption(pMenu->pCurrentLayer->layerOptions.defaultOption, false);
            } else {
                FeckLibSetCurrentOption(pMenu->pCurrentLayer->layerOptions.currentOption, false);
            }
        }

        if (pMenu->pCurrentLayer
                && (unsigned int) pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions) {
            if ((tag =
                    pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].scriptHighlight) != 0) {
                DebugPrintf(4, "Option Highlight Script Executed\n");
                FeckLibExecuteScript(NULL, (sScript *) tag);
            }
        }

        if (pMenu->menuFlags & 0x80) {
            pG->parentMenuTag = pMenu->menuTag;
        }

        if (pMenu->pFMV) {
            FMVChangeBackground(pMenu->pFMV);
        }

        return true;
    }
}

/*
================
FeckLibGetNextObject
================
*/
sFeckObject *FeckLibGetNextObject(sFeckMenu *pMenu, bool bRestart)
{
    static sFeckObjectLayer *pLayer = NULL;
    static sFeckObject *pObj = NULL;
    static bool bLayer = true;
    sFeckObject *pReturn;

    if (bRestart) {
        pLayer = (sFeckObjectLayer *) pMenu->pLayerLst;
        bLayer = true;

        if (pLayer) {
            pObj = pLayer->pObjectLst;
        }
    }
    if (!pMenu || !pLayer) {
        return NULL;
    }

    if (bLayer == false) {
        if (pObj) {
            pReturn = pObj;
            pObj = pObj->pNext;
            return pReturn;
        }
    }

    bLayer = false;
    pReturn = (sFeckObject *) pLayer;
    if (pLayer) {
        pObj = pLayer->pObjectLst;
        pLayer = (sFeckObjectLayer *) pLayer->objHead.pNext;
    }

    return pReturn;
}

/*
================
FeckLibGetNextMenu
================
*/
sFeckMenu *FeckLibGetNextMenu(bool bRestart)
{
    static u32 startIdx = 0;
    sFeckMenu *pMenu;
    u32 i;

    if (bRestart) {
        startIdx = 0;
    }
    if (!gFeckLibResVar.pFeckProject) {
        return NULL;
    }
    for (i = startIdx; i < gFeckLibResVar.pFeckProject->m_menuCounter; i++) {
        pMenu = gFeckLibResVar.pFeckProject->pMenuArray[i];
        startIdx++;
        if (pMenu) {
            return pMenu;
        }
    }

    return NULL;
}

/*
================
FeckLibSwitchMenu
================
*/
bool FeckLibSwitchMenu(char *pName)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;
    bool bFound = false;
    s32 i;
    sFeckMenu *pMenu;

    for (i = 0; i < 512; i++) {
        pMenu = pRes->pFeckProject->pMenuArray[i];
        if (pMenu) {
            if (!strcasecmp(pName, pMenu->name)) {
                bFound = true;

                pG->nextMenu = pG->previousMenu = pG->currentMenu;
                pG->currentMenu = i;
                break;
            }
        }
    }

    if (bFound) {
        FeckLibSwitchMenuPtr(pMenu);
    }

    return bFound;
}

/*
================
FeckLibSwitchMenuTag
================
*/
sFeckMenu *FeckLibSwitchMenuTag(u32 menuTag)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckLibResClass *pRes = &gFeckLibResVar;
    bool bFound;
    s32 i;
    sFeckMenu *pMenu;
    s32 divertCount;

    divertCount = 0;

divert:
    bFound = false;
    i = menuTag;

    pMenu = pRes->pFeckProject->pMenuArray[i];
    if (pMenu) {
        if (menuTag == pMenu->menuTag) {
            bFound = true;

            if (divertCount == 0) {
                // nothing under this test in the release
            }

            pG->nextMenu = i;
        }
    }

    divertCount++;
    if (divertCount >= 4) {
        // nothing under this test in the release
    } else if (bFound) {
        switch (gFeckLibResVar.pFeckProject->m_platform) {
        case 0:
            if (pMenu->divertPS2 && pMenu->divertPS2 != menuTag) {
                divertCount++;
                menuTag = pMenu->divertPS2;
                goto divert;
            }

            break;
        case 1:
            if (pMenu->divertNGC && pMenu->divertNGC != menuTag) {
                divertCount++;
                menuTag = pMenu->divertNGC;
                goto divert;
            }

            break;
        case 2:
            if (pMenu->divertXBox && pMenu->divertXBox != menuTag) {
                divertCount++;
                menuTag = pMenu->divertXBox;
                goto divert;
            }
            break;
        default:
            UASSERT(1074, 0);
        }
    }

    if (bFound) {
        return pMenu;
    } else {
        return NULL;
    }
}

/*
================
FeckLibSetCurrentOption
================
*/
void FeckLibSetCurrentOption(s32 option, bool bFade)
{
    sFeckLibClass *pG = &gFeckLibVar;
    sFeckMenu *pMenu = gFeckLibVar.pCurrentMenu;
    sFeckOptions *pOptions = &pMenu->pCurrentLayer->layerOptions;
    sFeckOption *pOption;
    s32 i;
    s32 o;
    static s32 recurseCheck = 0;
    static s32 removedDir = -10;

    if (removedDir == -10) {
        if (pOptions->currentOption > option) {
            removedDir = -1;
        } else {
            removedDir = 1;
        }
    }

    if (bFade) {
        if (option != pOptions->currentOption) {
            pG->optionFrac = 0.0f;
        }
    }

    if (pOptions->numOptions <= option) {
        option = 0;
    } else if (option < 0) {
        option = pOptions->numOptions - 1;
    }
    pOption = &pOptions->options[option];

    if (pOption->optionFlags & 2 & 0xFF) {
        if (recurseCheck++ >= 17) {
            option = 50;
            goto setOption;
        }

        FeckLibSetCurrentOption(option + removedDir, bFade);
        return;
    }

setOption:
    removedDir = -10;
    recurseCheck = 0;

    pOptions->currentOption = option;

    if (pOption->deselectedState == pOption->selectedState) {
        for (o = 0; pOption->numObjects > o; o++) {
            if (bFade) {
                FeckLibSetState(pOption->pObject[o],
                        MIN(pOption->selectedState, pOption->pObject[o]->numStates - 1));
            } else {
                FeckLibSetStateNoPrev(pOption->pObject[o],
                        MIN(pOption->selectedState, pOption->pObject[o]->numStates - 1));
            }
        }
        return;
    }

    for (i = 0; pOptions->numOptions > i; i++) {
        pOption = &pOptions->options[i];
        for (o = 0; pOption->numObjects > o; o++) {
            sFeckObject *pObj = pOption->pObject[o];
            bool bGrey;

            bGrey = pOption->optionFlags & 1 & 0xFF;

            if (bGrey) {
                pObj->objectFlags |= 0x800;
            } else {
                pObj->objectFlags &= 0xFFFFF7FF;
            }
            if (option == i) {
                if (bGrey && pObj->numStates >= 3U && pOption->selectedState == 1
                        && pOption->deselectedState == 0) {
                    if (0) {
                        pObj->objectFlags |= 0x800;
                    } else {
                        pObj->objectFlags &= 0xFFFFF7FF;
                    }
                    if (bFade) {
                        FeckLibSetState(pObj, 2.0f);
                    } else {
                        FeckLibSetStateNoPrev(pObj, 2.0f);
                    }
                } else if (bFade) {
                    FeckLibSetState(pObj, pOption->selectedState);
                } else {
                    FeckLibSetStateNoPrev(pObj, pOption->selectedState);
                }
                continue;
            }

            if (bGrey && pObj->numStates >= 3U && pOption->selectedState == 1 && pOption->deselectedState == 0) {
                if (bFade) {
                    FeckLibSetState(pObj, 2.0f);
                } else {
                    FeckLibSetStateNoPrev(pObj, 2.0f);
                }
                continue;
            }
            if (bFade) {
                FeckLibSetState(pObj, pOption->deselectedState);
            } else {
                FeckLibSetStateNoPrev(pObj, pOption->deselectedState);
            }
        }
    }
}

/*
================
FeckLibSetState
================
*/
void FeckLibSetState(sFeckObject *pObj, f32 state)
{
    UASSERT(1228, state >= 0.0f);

    if (state == pObj->state) {
        return;
    }

    if (pObj->numStates - 1 <= state) {
        state = pObj->numStates - 1;
        if (state < 0.0f) {
            state = 0.0f;
        }
    }
    if (pObj->renderFrac < 1.0f && state != pObj->prevState) {
        f32 optionFade = FeckLibResGetOptionFade();

        if (optionFade > 0.0f) {
            // nothing under this test in the release
        }

        if (pObj->renderFrac > 1.0f) {
            pObj->renderFrac = 1.0f;
        }
        return;
    }
    if (pObj->renderFrac < 1.0f) {
        pObj->prevState = pObj->state;
        pObj->state = state;
        pObj->renderFrac = 1.0f - pObj->renderFrac;
    } else {
        pObj->prevState = pObj->state;
        pObj->state = state;
        pObj->renderFrac = 0.0f;
    }

    if (pObj->type == FECK_OBJ_TYPE_LAYER) {
        f32 setState;

        pObj = ((sFeckObjectLayer *) pObj)->pObjectLst;

        while (pObj) {
            if (pObj->objectFlags & 0x1000) {
                pObj = pObj->pNext;
                continue;
            }
            setState = state;

            if (pObj->numStates - 1 <= setState) {
                setState = pObj->numStates - 1;
            }

            pObj->prevState = pObj->state;
            pObj->state = setState;
            pObj->renderFrac = 0.0f;

            pObj = pObj->pNext;
        }
    }
}

/*
================
FeckLibSetStateNoPrev
================
*/
void FeckLibSetStateNoPrev(sFeckObject *pObj, f32 state)
{
    UASSERT(1302, state >= 0.0f);

    if (pObj->numStates - 1 <= state) {
        state = pObj->numStates - 1;
        if (state < 0.0f) {
            state = 0.0f;
        }
    }
    pObj->state = state;
    pObj->prevState = state;
    pObj->renderFrac = 1.0f;

    if (pObj->type == FECK_OBJ_TYPE_LAYER) {
        f32 setState;

        pObj = ((sFeckObjectLayer *) pObj)->pObjectLst;

        while (pObj) {
            if (pObj->objectFlags & 0x1000) {
                pObj = pObj->pNext;
                continue;
            }
            setState = state;

            if (pObj->numStates - 1 <= setState) {
                setState = pObj->numStates - 1;
                if (setState < 0.0f) {
                    state = 0.0f;
                }
            }
            pObj->state = setState;
            pObj->prevState = setState;
            pObj->renderFrac = 1.0f;

            pObj = pObj->pNext;
        }
    }
}

/*
================
FeckLibCurrentMenu
================
*/
sFeckMenu *FeckLibCurrentMenu(void)
{
    return gFeckLibVar.pCurrentMenu;
}

/*
================
FeckLibPrevMenu
================
*/
sFeckMenu *FeckLibPrevMenu(void)
{
    return gFeckLibVar.pPrevMenu;
}

/*
================
FeckLibCurrentLayer
================
*/
sFeckObjectLayer *FeckLibCurrentLayer(void)
{
    if (gFeckLibVar.pCurrentMenu) {
        return gFeckLibVar.pCurrentMenu->pCurrentLayer;
    } else {
        return NULL;
    }
}

/*
================
FeckLibCopyObjects
================
*/
void FeckLibCopyObjects(sFeckObject *pObj, sFeckMenu *pMenu, bool bClone, u32 *pObjectTag)
{
    while (pObj) {
        FeckLibCopyObject(pObj, bClone, pObjectTag);

        pObj = pObj->pNext;
    }
}

/*
================
FeckLibCopyObject
================
*/
sFeckObject *FeckLibCopyObject(sFeckObject *pObj, bool bClone, u32 *pObjectTag)
{
    sFeckObject *pNewObj;

    pNewObj = FeckLibNewObject(pObj->type, pObj->name, false, (*pObjectTag)++);
    FeckLibLinkAddObject(pNewObj);

    pNewObj->type = pObj->type;
    strcpy(pNewObj->name, pObj->name);

    if (bClone) {
        pNewObj->tag = pObj->tag;
    }

    memcpy(pNewObj->events, pObj->events, sizeof(pNewObj->events));

    pNewObj->objectFlags = pObj->objectFlags;
    pNewObj->colour = pObj->colour;
    pNewObj->numStates = pObj->numStates;
    pNewObj->state = pObj->state;

    switch (pObj->type) {
    case FECK_OBJ_TYPE_LAYER:
        {
            sFeckObjectLayer *pNewL = (sFeckObjectLayer *) pNewObj;
            sFeckObjectLayer *pL = (sFeckObjectLayer *) pObj;

            memcpy(&pNewL->spares, &pL->spares, 1752);

            memset(&pNewL->layerOptions, 0, sizeof(pNewL->layerOptions));

            pNewL->pObjectLst = NULL;

            FeckLibCopyObjects(pL->pObjectLst, FeckLibCurrentMenu(), bClone, pObjectTag);
            break;
        }
    case FECK_OBJ_TYPE_TEXT:
        {
            sFeckObjectText *pNewT = (sFeckObjectText *) pNewObj;
            sFeckObjectText *pT = (sFeckObjectText *) pObj;

            memcpy(&pNewT->translationNumber, &pT->translationNumber, 796);
            break;
        }
    case FECK_OBJ_TYPE_SPRITE:
        {
            sFeckObjectSprite *pNewS = (sFeckObjectSprite *) pNewObj;
            sFeckObjectSprite *pS = (sFeckObjectSprite *) pObj;

            memcpy(&pNewS->spares, &pS->spares, 1168);
            break;
        }
    case FECK_OBJ_TYPE_ANIM:
        {
            sFeckObjectAnim *pNewA = (sFeckObjectAnim *) pNewObj;
            sFeckObjectAnim *pA = (sFeckObjectAnim *) pObj;

            memcpy(&pNewA->animCtrl, &pA->animCtrl, 1536);
            break;
        }
    case FECK_OBJ_TYPE_MODEL:
        {
            sFeckObjectModel *pNewM = (sFeckObjectModel *) pNewObj;
            sFeckObjectModel *pM = (sFeckObjectModel *) pObj;

            memcpy(&pNewM->pModelData, &pM->pModelData, 1288);
            break;
        }
    default:
        break;
    }
    return pNewObj;
}

/*
================
FeckLibDoPropagate
================
*/
void FeckLibDoPropagate(sFeckMenu *pSrcMenu, sFeckMenu *pDstMenu)
{
    sFeckMenu *pCurrentMenu = FeckLibCurrentMenu();
    sFeckObjectLayer *pCurrentLayer = FeckLibCurrentLayer();
    sFeckObjectLayer *pLayer;
    u32 ignore;

    ignore = 10000;

    gFeckLibVar.pCurrentMenu = pDstMenu;

    pLayer = (sFeckObjectLayer *) pSrcMenu->pLayerLst;
    while (pLayer) {
        sFeckObject *pObj = pLayer->pObjectLst;

        if (!FeckLibGetObjectMenuTag(pDstMenu, pLayer->objHead.tag)) {
            FeckLibCopyObject((sFeckObject *) pLayer, true, &ignore);
        }

        pDstMenu->pCurrentLayer = (sFeckObjectLayer *) FeckLibGetObjectTag(pDstMenu->pLayerLst, pLayer->objHead.tag);

        while (pObj) {
            if (!FeckLibGetObjectMenuTag(pDstMenu, pObj->tag)) {
                FeckLibCopyObject(pObj, true, &ignore);
            }

            pObj = pObj->pNext;
        }

        pLayer = (sFeckObjectLayer *) pLayer->objHead.pNext;
    }

    gFeckLibVar.pCurrentMenu = pCurrentMenu;
    gFeckLibVar.pCurrentMenu->pCurrentLayer = pCurrentLayer;
}

/*
================
FeckLibPropagate
================
*/
void FeckLibPropagate(void)
{
    sFeckMenu *pCurrentMenu;
    sFeckMenu *pLinkMenu;
    s32 link;
    s32 option;
    sFeckObjectLayer *pLayer;
    s32 linkMode;

    linkMode = FeckLibInputGetLinkMode();

    pCurrentMenu = FeckLibCurrentMenu();
    if (pCurrentMenu) {
        for (link = 0; link < 8; link++) {
            u32 tag = pCurrentMenu->links[link].menuTag[linkMode];

            if (tag) {
                pLinkMenu = FeckLibGetMenuTag(tag);

                if (pLinkMenu) {
                    FeckLibDoPropagate(pCurrentMenu, pLinkMenu);
                }
            }
        }

        pLayer = (sFeckObjectLayer *) pCurrentMenu->pLayerLst;
        while (pLayer) {
            for (option = 0; pLayer->layerOptions.numOptions > option; option++) {
                u32 tag = pLayer->layerOptions.options[option].link.menuTag[linkMode];

                if (tag) {
                    pLinkMenu = FeckLibGetMenuTag(tag);

                    if (pLinkMenu) {
                        FeckLibDoPropagate(pCurrentMenu, pLinkMenu);
                    }
                }
            }
            pLayer = (sFeckObjectLayer *) pLayer->objHead.pNext;
        }
    }
}
