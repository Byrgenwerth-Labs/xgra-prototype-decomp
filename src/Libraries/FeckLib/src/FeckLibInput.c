// FeckLibInput.c -- the menu library's input: turns the pads' buttons into moves between options and menus

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "utility/inc/Utility.h"

sFeckLibInputClass gFeckLibInputVar;

/*
================
FeckLibInputSetLinkMode
================
*/
void FeckLibInputSetLinkMode(s32 linkMode)
{
    sFeckLibInputClass *pG = &gFeckLibInputVar;

    if (linkMode < 8) {
        pG->linkMode = linkMode;
    }
}

/*
================
FeckLibInputGetLinkMode
================
*/
u8 FeckLibInputGetLinkMode(void)
{
    sFeckLibInputClass *pG = &gFeckLibInputVar;

    return pG->linkMode;
}

/*
================
FeckLibKeyPressed
================
*/
void FeckLibKeyPressed(s32 pad, s32 button)
{
    sFeckMenu *pMenu = FeckLibCurrentMenu();
    u32 tag;
    bool bOptionChanged;
    s32 linkMode;
    sFeckMenu *pNewMenu;

    bOptionChanged = false;
    linkMode = FeckLibInputGetLinkMode();
    pNewMenu = NULL;

    UASSERT(110, pMenu);

    if ((button == 6 || button == 4)
            && (pMenu->pCurrentLayer && pMenu->pCurrentLayer->layerOptions.numOptions
            && pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions)) {
        FeckLibSetCurrentOption(pMenu->pCurrentLayer->layerOptions.currentOption - 1, true);

        if (pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions) {
            SoundFeckSound(0);

            if ((tag =
                    pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].scriptHighlight) != 0) {
                DebugPrintf(4, "Option Highlight Script Executed\n");
                FeckLibExecuteScript(NULL, (sScript *) tag);
            }
            bOptionChanged = true;
        }
        return;
    }
    if ((button == 7 || button == 5)
            && (pMenu->pCurrentLayer && pMenu->pCurrentLayer->layerOptions.numOptions
            && pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions)) {
        FeckLibSetCurrentOption(pMenu->pCurrentLayer->layerOptions.currentOption + 1, true);

        if (pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions) {
            SoundFeckSound(1);

            if ((tag =
                    pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].scriptHighlight) != 0) {
                DebugPrintf(4, "Option Highlight Script Executed\n");
                FeckLibExecuteScript(NULL, (sScript *) tag);
            }
            bOptionChanged = true;
        }
        return;
    }
    if (button == 0 && pMenu->pCurrentLayer && pMenu->pCurrentLayer->layerOptions.numOptions
            && pMenu->pCurrentLayer->layerOptions.currentOption < pMenu->pCurrentLayer->layerOptions.numOptions) {
        u8 optFlags =
                pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].optionFlags;

        if (!(optFlags & 4)) {
            bool bWrong = true;
            s32 lm = 0;

            if ((tag =
                    pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].link.scriptTag) != 0) {
                DebugPrintf(4, "Option Activate Script Executed\n");
                FeckLibExecuteScript(NULL, (sScript *) tag);
                bOptionChanged = true;
                bWrong = false;
            }
            if ((tag =
                    pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].link.menuTag[linkMode]) != 0) {
                pNewMenu = FeckLibSwitchMenuTag(tag);
                if (pNewMenu) {
                    bWrong = false;
                }
                SoundFeckSound(2);
            } else {
                if (bWrong) {
                    SoundFeckSound(4);
                }
            }

            if (bWrong == false) {
                lm = pMenu->pCurrentLayer->layerOptions.options[pMenu->pCurrentLayer->layerOptions.currentOption].link.setLinkMode;
                if (lm > 0) {
                    FeckLibInputSetLinkMode(lm - 1);
                }
            }
        } else {
            SoundFeckSound(4);
        }

        return;
    }
    if (pMenu->links[button].bActive) {
        bool bDoLink = true;
        u32 tag;

        tag = pMenu->links[button].scriptTag;
        if (tag) {
            sScript *pScript = (sScript *) pMenu->links[button].scriptTag;

            if (pScript) {
                DebugPrintf(4, "Link Script Executed\n");
                FeckLibExecuteScript((sFeckObject *) pMenu->pCurrentLayer, pScript);

                bDoLink = pMenu->links[button].menuTag[linkMode] != 0;
            } else {
                DebugPrintf(4, "Warning: Invalid script tag in link\n");
            }
        }

        if (bDoLink) {
            if (&pMenu->links[button].menuTag) {
                pNewMenu = FeckLibSwitchMenuTag(pMenu->links[button].menuTag[linkMode]);

                switch (button) {
                case 0:
                    SoundFeckSound(2);
                    break;
                case 1:
                    SoundFeckSound(3);
                    break;
                default:
                    SoundFeckSound(2);
                }
            }
        }

        if (pNewMenu && pMenu->links[button].setLinkMode) {
            FeckLibInputSetLinkMode(pMenu->links[button].setLinkMode - 1);
        }
    }
}

/*
================
FeckLibInput
================
*/
void FeckLibInput(void)
{
    s32 numButtons = 12;
    s32 buttonCodes[] = { 12, 15, 24, 13, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    s32 pad;
    sFeckMenuLink *pLink;
    s32 button;

    pad = 0;

    pLink = gFeckLibResVar.pFeckProject->pMenuArray[gFeckLibVar.currentMenu]->links;

    if (gFeckLibVar.menuFrac < 1.0f) {
        return;
    }

    if (gFeckLibVar.optionFrac < 0.5f) {
        return;
    }

    for (button = 0; button < numButtons; button++) {
        if (InputPadIsButtonHit(pad, buttonCodes[button])) {
            s32 adjust = 0;

            if (button >= 8) {
                adjust = 4;
            }
            if (button >= 12) {
                adjust = 8;
            }
            FeckLibKeyPressed(pad, button - adjust);
            break;
        }
    }
}
