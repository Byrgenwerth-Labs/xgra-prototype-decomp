// FeckLibScriptFn.c -- the scripts' functions for the menus and their objects

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "utility/inc/Utility.h"

/*
================
FeckRegisterScripts
================
*/
void FeckRegisterScripts(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETPOS, ScriptFnFeckObjSetPos);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETU, ScriptFnFeckObjGetU);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETV, ScriptFnFeckObjGetV);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETU, ScriptFnFeckObjSetU);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETV, ScriptFnFeckObjSetV);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETX, ScriptFnFeckObjGetX);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETY, ScriptFnFeckObjGetY);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKGETMENU, ScriptFnFeckGetMenu);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKSWITCHMENU, ScriptFnFeckSwitchMenu);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETCOLOUR, ScriptFnFeckObjSetColour);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETCOLOUR, ScriptFnFeckObjGetColour);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETSTATE, ScriptFnFeckObjSetState);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETSTATE, ScriptFnFeckObjGetState);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETTEXTNUM, ScriptFnFeckObjSetTextNum);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETTEXTNUM, ScriptFnFeckObjGetTextNum);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETROTANGLE, ScriptFnFeckObjSetRotAngle);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETROTANGLE, ScriptFnFeckObjGetRotAngle);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETANIMNUM, ScriptFnFeckObjSetAnimNum);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETANIMNUM, ScriptFnFeckObjGetAnimNum);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETSKELNUM, ScriptFnFeckObjSetSkelNum);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETSKELNUM, ScriptFnFeckObjGetSkelNum);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETSKINNUM, ScriptFnFeckObjSetSkinNum);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETSKINNUM, ScriptFnFeckObjGetSkinNum);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETFONTBOX, ScriptFnFeckObjSetFontBox);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKTERM, ScriptFnFeckTerm);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKGETCURRENTOPTION, ScriptFnFeckGetCurrentOption);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKSETCURRENTOPTION, ScriptFnFeckSetCurrentOption);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJGETTAG, ScriptFnFeckObjGetTag);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKSETOPTIONGREY, ScriptFnFeckSetOptionGrey);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKMENUCLOCK, ScriptFnFeckMenuClock);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKOBJSETCURRENTLAYER, ScriptFnFeckObjSetCurrentLayer);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKKEYPRESSED, ScriptFnFeckKeyPressed);
}

/*
================
ScriptFnFeckKeyPressed
================
*/
void ScriptFnFeckKeyPressed(sScriptParameters *pParams)
{
    s32 pad = pParams->uParameters.scInt[0];
    s32 button = pParams->uParameters.scInt[1];

    UASSERT(219, pParams->numValidParams==2);

    FeckLibKeyPressed(pad, button);
}

/*
================
ScriptFnFeckGetMenu
================
*/
s32 ScriptFnFeckGetMenu(sScriptParameters *pParams)
{
    sFeckLibClass *pG = &gFeckLibVar;

    UASSERT(228, pParams->numValidParams==0);

    return gFeckLibVar.currentMenu;
}

/*
================
ScriptFnFeckMenuClock
================
*/
s32 ScriptFnFeckMenuClock(sScriptParameters *pParams)
{
    sFeckLibClass *pG = &gFeckLibVar;
    u32 ms;

    UASSERT(238, pParams->numValidParams==0);

    ms = (int) (gFeckLibResVar.pFeckProject->m_optionFade * gFeckLibVar.optionFrac);

    return ms;
}

/*
================
ScriptFnFeckSwitchMenu
================
*/
void ScriptFnFeckSwitchMenu(sScriptParameters *pParams)
{
    s32 menuTag = pParams->uParameters.scInt[0];

    UASSERT(249, pParams->numValidParams==1);

    FeckLibSwitchMenuTag(menuTag);
    gFeckLibVar.optionFrac = 0.0f;
}

/*
================
ScriptFnFeckObjSetColour
================
*/
void ScriptFnFeckObjSetColour(sScriptParameters *pParams)
{
    u32 colour = pParams->uParameters.scInt[0];

    UASSERT(260, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        switch (gFeckLibVar.pCurrentObj->type) {
        case FECK_OBJ_TYPE_SPRITE: {
            sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

            pSprite->state[(int) pSprite->objHead.state].colour = colour;
            break;
        }
        case FECK_OBJ_TYPE_ANIM: {
            sFeckObjectAnim *pAnim = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;
            pAnim->state[(int) pAnim->objHead.state].colour = colour;
            break;
        }
        case FECK_OBJ_TYPE_LAYER: {
            sFeckObjectLayer *pLayer = (sFeckObjectLayer *) gFeckLibVar.pCurrentObj;
            pLayer->state[(int) pLayer->objHead.state].colour = colour;
            break;
        }
        case FECK_OBJ_TYPE_TEXT: {
            sFeckObjectText *pText = (sFeckObjectText *) gFeckLibVar.pCurrentObj;
            pText->state[(int) pText->objHead.state].colour = colour;
            break;
        }
        default:
            gFeckLibVar.pCurrentObj->colour = colour;
        }
    }
}

/*
================
ScriptFnFeckObjGetColour
================
*/
u32 ScriptFnFeckObjGetColour(sScriptParameters *pParams)
{
    u32 colour = 0;

    UASSERT(301, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        switch (gFeckLibVar.pCurrentObj->type) {
        case FECK_OBJ_TYPE_SPRITE: {
            sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;
            colour = pSprite->state[(int) pSprite->objHead.state].colour;
            break;
        }
        case FECK_OBJ_TYPE_ANIM: {
            sFeckObjectAnim *pAnim = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;
            colour = pAnim->state[(int) pAnim->objHead.state].colour;
            break;
        }
        case FECK_OBJ_TYPE_LAYER: {
            sFeckObjectLayer *pLayer = (sFeckObjectLayer *) gFeckLibVar.pCurrentObj;
            colour = pLayer->state[(int) pLayer->objHead.state].colour;
            break;
        }
        case FECK_OBJ_TYPE_TEXT: {
            sFeckObjectText *pText = (sFeckObjectText *) gFeckLibVar.pCurrentObj;
            colour = pText->state[(int) pText->objHead.state].colour;
            break;
        }
        default:
            colour = gFeckLibVar.pCurrentObj->colour;
        }
    } else {
        colour = 0xFFFFFFFF;
    }

    return colour;
}

/*
================
ScriptFnFeckObjSetState
================
*/
void ScriptFnFeckObjSetState(sScriptParameters *pParams)
{
    f32 state = pParams->uParameters.scFloat[0];

    UASSERT(349, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->numStates > state && state != gFeckLibVar.pCurrentObj->state) {
            gFeckLibVar.pCurrentObj->prevState = gFeckLibVar.pCurrentObj->state;
            gFeckLibVar.pCurrentObj->state = state;
            gFeckLibVar.pCurrentObj->renderFrac = 0.0f;
        }
    }
}

/*
================
ScriptFnFeckObjGetState
================
*/
u32 ScriptFnFeckObjGetState(sScriptParameters *pParams)
{
    f32 state = 0.0f;

    UASSERT(369, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        state = gFeckLibVar.pCurrentObj->state;
    }

    return *(u32 *) &state;
}

/*
================
ScriptFnFeckObjSetTextNum
================
*/
void ScriptFnFeckObjSetTextNum(sScriptParameters *pParams)
{
    u32 textNum = pParams->uParameters.scInt[0];

    UASSERT(385, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_TEXT) {
            sFeckObjectText *pT = (sFeckObjectText *) gFeckLibVar.pCurrentObj;

            pT->translationNumber = textNum;
        }
    }
}

/*
================
ScriptFnFeckObjGetTextNum
================
*/
u32 ScriptFnFeckObjGetTextNum(sScriptParameters *pParams)
{
    u32 textNum = 0;

    UASSERT(403, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_TEXT) {
            sFeckObjectText *pT = (sFeckObjectText *) gFeckLibVar.pCurrentObj;
            textNum = pT->translationNumber;
        }
    }

    return textNum;
}

/*
================
ScriptFnFeckObjSetRotAngle
================
*/
void ScriptFnFeckObjSetRotAngle(sScriptParameters *pParams)
{
    f32 rotAngle = pParams->uParameters.scFloat[0];

    UASSERT(423, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
            sFeckObjectSprite *pS = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

            pS->state[(int) pS->objHead.state].rotAngle = rotAngle;
        }
    }
}

/*
================
ScriptFnFeckObjGetRotAngle
================
*/
u32 ScriptFnFeckObjGetRotAngle(sScriptParameters *pParams)
{
    f32 rotAngle = 0.0f;

    UASSERT(441, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
            sFeckObjectSprite *pS = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;
            rotAngle = pS->state[(int) pS->objHead.state].rotAngle;
        }
    }

    return *(u32 *) &rotAngle;
}

/*
================
ScriptFnFeckObjSetAnimNum
================
*/
void ScriptFnFeckObjSetAnimNum(sScriptParameters *pParams)
{
    u32 animNum = pParams->uParameters.scInt[0];

    UASSERT(462, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;

            if (pA->numAnims > animNum) {
                if (pA->animNum != animNum) {
                    pA->animCtrl.startTime = GetTimeMS();
                }
                pA->animNum = animNum;
            }
        }
    }
}

/*
================
ScriptFnFeckObjGetAnimNum
================
*/
u32 ScriptFnFeckObjGetAnimNum(sScriptParameters *pParams)
{
    u32 animNum = 0;

    UASSERT(487, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;
            animNum = pA->animNum;
        }
    }

    return animNum;
}

/*
================
ScriptFnFeckObjSetSkelNum
================
*/
void ScriptFnFeckObjSetSkelNum(sScriptParameters *pParams)
{
    u32 skelNum = pParams->uParameters.scInt[0];

    UASSERT(507, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;

            if (pA->numSkels > skelNum) {
                pA->skelNum = skelNum;
            }
        }
    }
}

/*
================
ScriptFnFeckObjGetSkelNum
================
*/
u32 ScriptFnFeckObjGetSkelNum(sScriptParameters *pParams)
{
    u32 skelNum = 0;

    UASSERT(528, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;

            if (pA->numSkels > skelNum) {
                skelNum = pA->skelNum;
            }
        }
    }

    return skelNum;
}

/*
================
ScriptFnFeckObjSetSkinNum
================
*/
void ScriptFnFeckObjSetSkinNum(sScriptParameters *pParams)
{
    u32 skinNum = pParams->uParameters.scInt[0];

    UASSERT(551, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;

            if (pA->numSkins > skinNum) {
                pA->skinNum = skinNum;
            }
        }
    }
}

/*
================
ScriptFnFeckObjGetSkinNum
================
*/
u32 ScriptFnFeckObjGetSkinNum(sScriptParameters *pParams)
{
    u32 skinNum = 0;

    UASSERT(571, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_ANIM) {
            sFeckObjectAnim *pA = (sFeckObjectAnim *) gFeckLibVar.pCurrentObj;

            if (pA->numSkins > skinNum) {
                skinNum = pA->skinNum;
            }
        }
    }

    return skinNum;
}

/*
================
ScriptFnFeckObjSetFontBox
================
*/
void ScriptFnFeckObjSetFontBox(sScriptParameters *pParams)
{
    sVec2 *pVerts;

    UASSERT(592, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        pVerts = FeckLibGetVerts(gFeckLibVar.pCurrentObj, -2);
        if (pVerts) {
            FontSetBox((int) pVerts->x, pVerts->y, pVerts[1].x, (int) pVerts[2].y);
        }

        if (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_TEXT) {
            sFeckObjectText *pT = (sFeckObjectText *) gFeckLibVar.pCurrentObj;

            FontSetNonProportional(pT->bNonProportional >= 1);
            FontSetZoom(pT->state[(int) pT->objHead.state].zoom / 100.0f);
            FontSetColour(pT->state[(int) pT->objHead.state].colour);
            FontSetResidentFont(pT->fontNum);
            FontSetScissor(pT->bScissor);
            FontSetJustify(pT->horizJustify, pT->vertJustify);
            FontSetVertSpacing(pT->vertSpacing);
            FontSetHorizSpacing(pT->horizSpacing);
            FontSetWidthScale(pT->widthScale / 100.0f);
        }
    }
}

/*
================
ScriptFnFeckTerm
================
*/
void ScriptFnFeckTerm(sScriptParameters *pParams)
{
    UASSERT(621, pParams->numValidParams==0);

    gFeckLibVar.bExit = true;
}

/*
================
ScriptFnFeckGetCurrentOption
================
*/
u32 ScriptFnFeckGetCurrentOption(sScriptParameters *pParams)
{
    u32 option = 0;

    UASSERT(630, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentMenu && gFeckLibVar.pCurrentMenu->pCurrentLayer) {
        if (gFeckLibVar.pCurrentMenu->pCurrentLayer->layerOptions.numOptions) {
            option = gFeckLibVar.pCurrentMenu->pCurrentLayer->layerOptions.currentOption;
        }
    }

    return option;
}

/*
================
ScriptFnFeckSetCurrentOption
================
*/
void ScriptFnFeckSetCurrentOption(sScriptParameters *pParams)
{
    u32 option = pParams->uParameters.scInt[0];
    u32 bFade = pParams->uParameters.scInt[1];

    UASSERT(648, pParams->numValidParams==2);

    FeckLibSetCurrentOption(option, bFade);
}

/*
================
ScriptFnFeckObjGetTag
================
*/
u32 ScriptFnFeckObjGetTag(sScriptParameters *pParams)
{
    u32 tag = 0;

    UASSERT(657, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        tag = gFeckLibVar.pCurrentObj->tag;
    }

    return tag;
}

/*
================
ScriptFnFeckSetOptionGrey
================
*/
void ScriptFnFeckSetOptionGrey(sScriptParameters *pParams)
{
    u32 option = pParams->uParameters.scInt[0];
    u32 bGrey = pParams->uParameters.scInt[1];
    u32 bDisable = pParams->uParameters.scInt[2];
    u32 bRemove = pParams->uParameters.scInt[3];

    UASSERT(674, pParams->numValidParams==4);

    if (gFeckLibVar.pCurrentLayer) {
        sFeckOptions *pOpt = &gFeckLibVar.pCurrentLayer->layerOptions;

        if (pOpt->numOptions > option) {
            if (bGrey) {
                pOpt->options[option].optionFlags |= 1;
            } else {
                pOpt->options[option].optionFlags &= 0xFE;
            }
            if (bDisable) {
                pOpt->options[option].optionFlags |= 4;
            } else {
                pOpt->options[option].optionFlags &= 0xFB;
            }
            if (bRemove) {
                pOpt->options[option].optionFlags |= 2;
            } else {
                pOpt->options[option].optionFlags &= 0xFD;
            }
        }
    }
}

/*
================
ScriptFnFeckObjSetPos
================
*/
void ScriptFnFeckObjSetPos(sScriptParameters *pParams)
{
    f32 x = pParams->uParameters.scFloat[0];
    f32 y = pParams->uParameters.scFloat[1];

    UASSERT(693, pParams->numValidParams==2);

    if (gFeckLibVar.pCurrentObj) {
        sVec2 *pVerts;
        f32 width;
        f32 height;

        pVerts = FeckLibGetVerts(gFeckLibVar.pCurrentObj, -1);

        if (pVerts) {
            width = pVerts[1].x - pVerts->x;
            height = pVerts[2].y - pVerts->y;

            pVerts->x = x;
            pVerts->y = y;
            pVerts[1].x = x + width;
            pVerts[1].y = y;
            pVerts[2].x = x;
            pVerts[2].y = y + height;
            pVerts[3].x = x + width;
            pVerts[3].y = y + height;
        }
    }
}

/*
================
ScriptFnFeckObjGetU
================
*/
u32 ScriptFnFeckObjGetU(sScriptParameters *pParams)
{
    UASSERT(714, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj && gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
        sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

        return *(u32 *) &pSprite->state[(int) pSprite->objHead.state].uOffset;
    }

    return 0;
}

/*
================
ScriptFnFeckObjGetV
================
*/
u32 ScriptFnFeckObjGetV(sScriptParameters *pParams)
{
    UASSERT(728, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj && gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
        sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

        return *(u32 *) &pSprite->state[(int) pSprite->objHead.state].vOffset;
    }

    return 0;
}

/*
================
ScriptFnFeckObjGetX
================
*/
u32 ScriptFnFeckObjGetX(sScriptParameters *pParams)
{
    f32 x;

    UASSERT(744, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        sVec2 *pVerts = FeckLibGetVerts(gFeckLibVar.pCurrentObj, -2);

        if (pVerts) {
            x = pVerts->x;
        }
    }

    return *(u32 *) &x;
}

/*
================
ScriptFnFeckObjGetY
================
*/
u32 ScriptFnFeckObjGetY(sScriptParameters *pParams)
{
    f32 y;

    UASSERT(763, pParams->numValidParams==0);

    if (gFeckLibVar.pCurrentObj) {
        sVec2 *pVerts = FeckLibGetVerts(gFeckLibVar.pCurrentObj, -2);

        if (pVerts) {
            y = pVerts->y;
        }
    }

    return *(u32 *) &y;
}

/*
================
ScriptFnFeckObjSetU
================
*/
void ScriptFnFeckObjSetU(sScriptParameters *pParams)
{
    f32 u = pParams->uParameters.scFloat[0];

    UASSERT(782, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj && gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
        sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

        pSprite->state[(int) pSprite->objHead.state].uOffset = u;
    }
}

/*
================
ScriptFnFeckObjSetV
================
*/
void ScriptFnFeckObjSetV(sScriptParameters *pParams)
{
    f32 v = pParams->uParameters.scFloat[0];

    UASSERT(796, pParams->numValidParams==1);

    if (gFeckLibVar.pCurrentObj && gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_SPRITE) {
        sFeckObjectSprite *pSprite = (sFeckObjectSprite *) gFeckLibVar.pCurrentObj;

        pSprite->state[(int) pSprite->objHead.state].vOffset = v;
    }
}

/*
================
ScriptFnFeckObjSetCurrentLayer
================
*/
void ScriptFnFeckObjSetCurrentLayer(sScriptParameters *pParams)
{
    UASSERT(808, pParams->numValidParams==0);

    UASSERT(811, gFeckLibVar.pCurrentObj && (gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_LAYER));

    if (gFeckLibVar.pCurrentObj && gFeckLibVar.pCurrentObj->type == FECK_OBJ_TYPE_LAYER) {
        sFeckMenu *pMenu = FeckLibCurrentMenu();

        pMenu->pCurrentLayer = (sFeckObjectLayer *) gFeckLibVar.pCurrentObj;
    }
}
