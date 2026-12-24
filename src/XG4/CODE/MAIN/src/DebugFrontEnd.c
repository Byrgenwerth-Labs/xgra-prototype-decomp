// DebugFrontEnd.c -- the debug front end: a list of settings to change before and during a race

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/Input.h"
#include "maths/inc/plane.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

sLevelViewer gLevelViewer;
u8 gAIDEBUG_BreakPoint;

u32 gPooNumPlayers = 1;

sDebugMenuItem gDebugFrontEndData[] = {
    {
        "Menu Select", -1, 1, 1, 3, (void *) 0xFFFFFFFE, false, DebugFrontEnd_SetMode,
        { "Startup", "Front End", "Race Menu" }
    },
    {
        "Level", 1, 0, -1, 39, (void *) 0xFFFFFFFE, false, DebugFrontEnd_Start,
        {
            "Front End", "0. Zero", "1. One", "2. Two", "3. Three", "4. Four", "5. Five", "6. Six", "7. Seven",
            "8. Eight", "9. Nine", "Cycle 0. Zero", "Cycle 1. One", "Cycle 2. Two", "Cycle 3. Three",
            "Cycle 4. Four", "Cycle 5. Five", "Cycle 6. Six", "Cycle 7. Seven", "Cycle 8. Eight", "Cycle 9. Nine",
            "character 0. Zero", "character 1. One", "character 2. Two", "character 3. Three", "character 4. Four",
            "character 5. Five", "character 6. Six", "character 7. Seven", "character 8. Eight",
            "character 9. Nine", "misc 0. Zero", "misc 1. One", "misc 2. Two", "misc 3. Three", "misc 4. Four",
            "misc 5. Five", "misc 6. Six", "misc 7. Seven", "misc 8. Eight", "misc 9. Nine"
        }
    },
    { "Num Human Players", 1, 1, 0, 4, &gPooNumPlayers, false, DebugFrontEnd_NumHumanPlayers, { NULL } },
    { "Restart", 4, 0, 0, 0, NULL, false, DebugFrontEnd_Restart, { NULL } },
    { "Exit Front End", 2, 0, 0, 1, &gFeckLibVar.bExit, false, NULL, { NULL } },
    { "Current Menu", 2, 0, 0, 83, &gFeckLibVar.currentMenu, false, DebugFrontEnd_SetCurrentMenu, { NULL } },
    { "Start Menu Idx", 2, -1, -1, 83, &gFeckLibVar.startMenuIdx, false, NULL, { NULL } },
    { "Reload FE", 2, 0, 0, 3, (void *) 0xFFFFFFFF, false, DebugFrontEnd_RestartFE, { NULL } },
    { "Menu Frac", 2, 0, 0, 99999, &gFeckLibVar.menuFrac, true, NULL, { NULL } },
    { "Option Frac", 2, 0, 0, 99999, &gFeckLibVar.optionFrac, true, NULL, { NULL } },
    { "Link Mode", 2, 0, 0, 7, &gFeckLibInputVar, false, NULL, { NULL } },
    { "Resume", -1, 0, 0, 0, NULL, false, DebugFrontEnd_Resume, { NULL } },
    { "Replay", 4, 0, 0, 0, NULL, false, DebugFrontEnd_Replay, { NULL } },
    { "Exit", 4, 0, 0, 0, NULL, false, DebugFrontEnd_ExitRace, { NULL } },
    { NULL, 0, 0, 0, 0, NULL, false, NULL, { NULL } }
};

/*
================
DebugFrontEnd_RestartFE
================
*/
void DebugFrontEnd_RestartFE(f32 value)
{
    u32 val = value;

    if (gFrontEndVar.pFeckDataDat->frontEndCount > val) {
        FrontEndUseRes(val);
    }

    if (gGameVar.gameState == GAME_STATE_DEBUG_FRONTEND) {
        GameChangeState(GAME_STATE_FRONTEND);
    } else {
        gFrontEndVar.bReload = true;
        DebugFrontEnd_Resume(0.0f);
    }
}

/*
================
DebugFrontEnd_Restart
================
*/
void DebugFrontEnd_Restart(f32 value)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    DebugPrintf(0xDFFFFFFF, "Debug Menu: Restart Game\n");
    RaceLogicRestart();

    pG->bMenuActive = false;
    gGameVar.bRacePaused = false;
}

/*
================
DebugFrontEnd_EndSession
================
*/
void DebugFrontEnd_EndSession(f32 value)
{
    DebugPrintf(0xDFFFFFFF, "Demo Pause: End Session\n");
    GameChangeState(GAME_STATE_LEVEL_TERM);
    XG4DemoStopMusic();
    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    FeckLibSetStartMenu(35);
}

/*
================
DebugFrontEnd_ExitRace
================
*/
void DebugFrontEnd_ExitRace(f32 value)
{
    DebugPrintf(0xDFFFFFFF, "Demo Pause: Exit Game\n");
    GameChangeState(GAME_STATE_LEVEL_TERM);
    XG4DemoStopMusic();
    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    FeckLibSetStartMenu(-1);
}

/*
================
DebugFrontEnd_SetCurrentMenu
================
*/
void DebugFrontEnd_SetCurrentMenu(f32 value)
{
    u32 menuIdx = value;

    if (gFeckLibResVar.pFeckProject && value >= 0.0f && gFeckLibResVar.pFeckProject->numMenus >= value) {
        FeckLibSwitchMenuTag(menuIdx);
    }
}

/*
================
DebugFrontEnd_NumHumanPlayers
================
*/
void DebugFrontEnd_NumHumanPlayers(f32 value)
{
    gPooNumPlayers = value;
}

/*
================
DebugFrontEnd_Start
================
*/
void DebugFrontEnd_Start(f32 level)
{
    u32 i = 0;
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    if (gGameVar.gameState == GAME_STATE_RACE) {
        gGameVar.bRacePaused = false;
    }

    if ((int) level == -1) {
        GameChangeState(GAME_STATE_FRONTEND);
    } else {
        gGameVar.raceInfo.levelNo = level;
        GameChangeState(GAME_STATE_PRERACE_LOADINTRO);

        for (i = 0; i < gPooNumPlayers; i++) {
            PlayerCreateHumanPlayerTEMP(i);
        }
    }

    pG->bMenuActive = false;

    FeckLibSetStartMenu(-1);
}

/*
================
DebugFrontEnd_Resume
================
*/
void DebugFrontEnd_Resume(f32 unused)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    pG->bMenuActive = false;

    gGameVar.bRacePaused = false;
}

/*
================
DebugFrontEnd_Replay
================
*/
void DebugFrontEnd_Replay(f32 unused)
{
    ControlsLevelInit(true);
    DebugFrontEnd_Restart(0.0f);
}

/*
================
DebugFrontEnd_SetMode
================
*/
void DebugFrontEnd_SetMode(f32 mode)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    pG->menuMode = 1 << ((int) mode - 1);

    strcpy(pG->menuModeTitle, "> ");
    strcat(pG->menuModeTitle, gDebugFrontEndData[0].pValueStrings[(int) mode - 1]);
    strcat(pG->menuModeTitle, " >");

    pG->numActiveOptions = 0;
    pG->totalOptions = 0;
    pG->option = -1;

    gDebugFrontEndData[0].value = (int) mode;

    while (gDebugFrontEndData[pG->totalOptions].pString) {
        if (gDebugFrontEndData[pG->totalOptions].inMenu & pG->menuMode) {
            if (pG->option < 0) {
                pG->option = pG->totalOptions;
            }
            pG->numActiveOptions++;
        }

        pG->totalOptions++;
    }
}

/*
================
DebugFrontEndInit
================
*/
void DebugFrontEndInit(void)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    pG->bInitialised = true;
    pG->bMenuActive = false;
    pG->increment = 1;

    pG->menuMode = 1;
    pG->option = 0;
    pG->totalOptions = 0;
    pG->numActiveOptions = 0;

    pG->spr.r = 0;
    pG->spr.g = 0;
    pG->spr.b = 70;
    pG->spr.a = 150;

    Vec3_Set(pG->spr.pos, 0.0f, 0.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[1], 640.0f, 0.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[2], 640.0f, 512.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[3], 0.0f, 512.0f, 1.0f);
}

/*
================
DebugFrontEndTerm
================
*/
void DebugFrontEndTerm(void)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    pG->bInitialised = false;
    pG->bMenuActive = false;
}

/*
================
DebugFrontEndActivate
================
*/
void DebugFrontEndActivate(void)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;
    s32 modeVal;
    s32 calc;

    pG->bMenuActive = true;

    if (gGameVar.gameState == GAME_STATE_DEBUG_FRONTEND) {
        pG->menuMode = 1;
    } else {
        pG->menuMode = 1;
        if (gGameVar.gameState != GAME_STATE_DEBUG_FRONTEND) {
            if (gGameVar.gameState == GAME_STATE_FRONTEND) {
                pG->menuMode = 2;
            } else {
                pG->menuMode = 4;
            }
        }
    }

    modeVal = 1;
    calc = pG->menuMode;
    while (calc != 1) {
        calc >>= 1;
        modeVal++;
    }

    DebugFrontEnd_SetMode(modeVal);

    if (pG->numActiveOptions > 0) {
        pG->bMenuActive = true;
        if (gGameVar.gameState == GAME_STATE_RACE) {
            gGameVar.bRacePaused = true;
        }
    }
}

/*
================
DebugFrontEndAdjustValue
================
*/
void DebugFrontEndAdjustValue(s32 sign)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;
    s32 *pValue;
    f32 *pFValue;
    f32 floatInc;
    s32 intInc;
    bool bFloat;
    bool bExternalFloat;

    pFValue = NULL;
    floatInc = pG->increment;
    intInc = pG->increment;

    bFloat = gDebugFrontEndData[pG->option].bFloat;
    bExternalFloat = false;

    floatInc *= sign;
    intInc *= sign;

    if (gDebugFrontEndData[pG->option].pValue == (void *) 0xFFFFFFFE
            || gDebugFrontEndData[pG->option].pValue == (void *) -1) {
        pValue = &gDebugFrontEndData[pG->option].value;
    } else {
        if (gDebugFrontEndData[pG->option].pValue) {
            pValue = gDebugFrontEndData[pG->option].pValue;
            bExternalFloat = true;
        } else {
            pValue = NULL;
            return;
        }
    }

    if (bFloat) {
        pFValue = (f32 *) pValue;
        if (bExternalFloat) {
            floatInc /= 1000.0f;
        }
    }

    if (bFloat == false && gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 6) {
        *pValue += sign;
    } else {
        if (bFloat && bExternalFloat) {
            *pFValue += floatInc;
        } else {
            *pValue += intInc;
        }
    }

    if (bFloat && bExternalFloat) {
        if (*pFValue < gDebugFrontEndData[pG->option].min / 1000.0f) {
            *pFValue = gDebugFrontEndData[pG->option].max / 1000.0f;
        } else {
            if (*pFValue > gDebugFrontEndData[pG->option].max / 1000.0f) {
                *pFValue = gDebugFrontEndData[pG->option].min / 1000.0f;
            }
        }
    } else {
        if (*pValue < gDebugFrontEndData[pG->option].min) {
            *pValue = gDebugFrontEndData[pG->option].max;
        } else {
            if (*pValue > gDebugFrontEndData[pG->option].max) {
                *pValue = gDebugFrontEndData[pG->option].min;
            }
        }
    }
    SndOneShotPlay(0, 2);
}

/*
================
DebugFrontEndUpdate
================
*/
void DebugFrontEndUpdate(void)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;

    if (pG->bMenuActive == false) {
        if (InputPadIsButtonHit(0, PAD_START)) {
            SndOneShotPlay(0, 3);

            DebugFrontEndActivate();
        }
        return;
    }

    if (InputPadIsButtonHit(0, PAD_START)) {
        SndOneShotPlay(0, 3);

        gDebugFrontEndVar.bMenuActive = false;
    } else {
        if (InputPadIsButtonHit(0, PAD_CROSS)) {
            SndOneShotPlay(0, 3);
            if (gDebugFrontEndData[pG->option].pFn) {
                bool bFloat = gDebugFrontEndData[pG->option].bFloat;

                if (gDebugFrontEndData[pG->option].pValue == (void *) 0xFFFFFFFE
                        || gDebugFrontEndData[pG->option].pValue == (void *) -1) {
                    if (bFloat) {
                        gDebugFrontEndData[pG->option].pFn(gDebugFrontEndData[pG->option].value / 1000.0f);
                    } else {
                        gDebugFrontEndData[pG->option].pFn(gDebugFrontEndData[pG->option].value);
                    }
                } else if (gDebugFrontEndData[pG->option].pValue) {
                    if (bFloat) {
                        gDebugFrontEndData[pG->option].pFn(*(float *) gDebugFrontEndData[pG->option].pValue);
                    } else {
                        gDebugFrontEndData[pG->option].pFn(*(s32 *) gDebugFrontEndData[pG->option].pValue);
                    }
                } else {
                    gDebugFrontEndData[pG->option].pFn(0.0f);
                }
            }
        } else if (InputPadIsButtonHit(0, PAD_L1)) {
            SndOneShotPlay(0, 3);
            if (pG->increment >= 2) {
                pG->increment /= 10;
            }
        } else {
            if (InputPadIsButtonHit(0, PAD_R1)) {
                SndOneShotPlay(0, 3);
                if (pG->increment <= 999999) {
                    pG->increment *= 10;
                }
            } else {
                if (InputPadIsButtonHit(0, PAD_DPAD_UP) || InputPadIsButtonHit(0, PAD_STICK1_UP)) {
                    do {
                        pG->option = (pG->option + pG->totalOptions - 1) % pG->totalOptions;
                    } while (!(gDebugFrontEndData[pG->option].inMenu & pG->menuMode));

                    if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 50) {
                        pG->increment = 1;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 100) {
                        pG->increment = 10;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 1000) {
                        pG->increment = 100;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 10000) {
                        pG->increment = 1000;
                    }
                    SndOneShotPlay(0, 2);
                } else if (InputPadIsButtonHit(0, PAD_DPAD_DOWN) || InputPadIsButtonHit(0, PAD_STICK1_DOWN)) {
                    do {
                        pG->option = (pG->option + 1) % pG->totalOptions;
                    } while (!(gDebugFrontEndData[pG->option].inMenu & pG->menuMode));

                    if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 50) {
                        pG->increment = 1;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 100) {
                        pG->increment = 10;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 1000) {
                        pG->increment = 100;
                    } else if (gDebugFrontEndData[pG->option].max - gDebugFrontEndData[pG->option].min < 10000) {
                        pG->increment = 1000;
                    }
                    SndOneShotPlay(0, 2);
                } else {
                    if (InputPadIsButtonHit(0, PAD_DPAD_LEFT) || InputPadIsButtonHit(0, PAD_STICK1_LEFT)) {
                        DebugFrontEndAdjustValue(-1);
                        if (pG->option == 0) {
                            DebugFrontEnd_SetMode(gDebugFrontEndData[0].value);
                        }
                    } else if (InputPadIsButtonHit(0, PAD_DPAD_RIGHT) || InputPadIsButtonHit(0, PAD_STICK1_RIGHT)) {
                        DebugFrontEndAdjustValue(1);
                        if (pG->option == 0) {
                            DebugFrontEnd_SetMode(gDebugFrontEndData[0].value);
                        }
                    }
                }
            }
        }
    }
    InputPadClearHitsAllPads();
}

/*
================
DebugFrontEndRender
================
*/
void DebugFrontEndRender(void)
{
    sDebugFrontEndClass *pG = &gDebugFrontEndVar;
    s32 i;
    char buf[256] = "";

    if (pG->bMenuActive) {
        bool bFloat = false;
        s32 numOptionsDrawn;

        numOptionsDrawn = 0;

        XSetTexture(0, NULL);
        XSetTexture(1, NULL);
        XSetTexture(2, NULL);
        XSetTexture(3, NULL);
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XSprite(&pG->spr);

        FontSetDefaults();
        FontSetZoom(1.0f);
        FontSetResidentFont(1);

        if (!gGameVar.pCoreRes) {
            FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
            FontSetBox(0, 0, 640, 512);

            FontSetColour(0xDD000000);
            FontPrint(3.0f, 22.0f, true, "\n\n\nWarning: XG4Core.cor NOT LOADED");

            FontSetColour(0xFFFFCC99);
            FontPrint(-2.0f, 18.0f, true, "\n\n\nWarning: XG4Core.cor NOT LOADED");

            FontSetColour(0xFFDD2222);
            FontPrint(0.0f, 20.0f, true, "\n\n\nWarning: XG4Core.cor NOT LOADED");
        }

        FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
        FontSetBox(0, 0, 640, 512);

        FontSetColour(0xDD000000);
        FontPrint(3.0f, 22.0f, true, pG->menuModeTitle);

        FontSetColour(0xFFFFCC99);
        FontPrint(-2.0f, 18.0f, true, pG->menuModeTitle);

        FontSetColour(0xFFDD2222);
        FontPrint(0.0f, 20.0f, true, pG->menuModeTitle);

        bFloat = gDebugFrontEndData[pG->option].bFloat;

        FontSetResidentFont(0);
        FontSetZoom(1.25f);
        if (bFloat) {
            FontSetColour(0xCC000000);
            FontPrintf(1.0f, 451.0f, true, "Increment = %0.3f", pG->increment / 1000.0f);
            FontSetColour(0xFF00C7FF);
            FontPrintf(0.0f, 450.0f, true, "Increment = %0.3f", pG->increment / 1000.0f);
        } else {
            FontSetColour(0xCC000000);
            FontPrintf(1.0f, 451.0f, true, "Increment = %d", pG->increment);
            FontSetColour(0xFF00C7FF);
            FontPrintf(0.0f, 450.0f, true, "Increment = %d", pG->increment);
        }

        FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_CENTRE);
        for (i = 0; i < pG->totalOptions; i++) {
            bool bExternalVar = false;
            s32 newLines;
            s32 pass;
            s32 *pValue;

            pass = 2;

            if (!(gDebugFrontEndData[i].inMenu & pG->menuMode)) {
                continue;
            }
            bFloat = gDebugFrontEndData[i].bFloat;

            if (gDebugFrontEndData[i].pValue == (void *) 0xFFFFFFFE || gDebugFrontEndData[i].pValue == (void *) -1) {
                pValue = &gDebugFrontEndData[i].value;
            } else {
                if (gDebugFrontEndData[i].pValue) {
                    pValue = gDebugFrontEndData[i].pValue;
                    bExternalVar = true;
                } else {
                    pValue = NULL;
                }
            }

            FontSetBox(0, 0, 320, 512);

            while (pass > 0) {
                buf[0] = '\0';

                newLines = 0;
                while (numOptionsDrawn > newLines++) {
                    strcat(buf, "\n");
                }
                if (pass == 2) {
                    strcat(buf, gDebugFrontEndData[i].pString);

                    if (pValue) {
                        pass = 1;
                    } else {
                        pass = 0;
                    }
                } else {
                    if (gDebugFrontEndData[i].pValue == (void *) 0xFFFFFFFE) {
                        strcat(buf, gDebugFrontEndData[i].pValueStrings[gDebugFrontEndData[i].value
                                - gDebugFrontEndData[i].min]);
                    } else {
                        if (pValue) {
                            char numBuf[128];

                            if (bFloat && bExternalVar) {
                                sprintf(numBuf, "%0.3f", *(float *) &*pValue);
                            } else if (bFloat) {
                                sprintf(numBuf, "%0.3f", *pValue / 1000.0f);
                            } else {
                                sprintf(numBuf, "%d", *pValue);
                            }
                            strcat(buf, numBuf);
                        }
                    }
                    pass = 0;
                }

                newLines = pG->numActiveOptions - numOptionsDrawn;
                while (--newLines >= 0) {
                    strcat(buf, "\n");
                }
                if (!pValue || pass > 0) {
                    newLines = 0;
                } else {
                    newLines = 320;
                }

                FontSetColour(0xFF000000);
                FontPrint(newLines + 1.0f, 2.0f, true, buf);

                if (i == pG->option) {
                    FontSetColour(0xFF22FF25);
                } else {
                    FontSetColour(0x77FFFFFF);
                }

                FontPrint(newLines, 0.0f, true, buf);
            }

            numOptionsDrawn++;
        }

        return;
    }
    if (gGameVar.gameState == GAME_STATE_DEBUG_FRONTEND) {
        char *pXG = "X.G.R.A";
        char *pSubHead = "Press Start";

        XClearColor(0, 4, 22, 128);
        XClear(3);

        FontSetDefaults();
        FontSetZoom(2.0f);
        FontSetResidentFont(1);

        FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
        FontSetBox(0, 0, 640, 512);

        FontSetColour(0xDD000000);
        FontPrint(2.0f, 22.0f, true, pXG);
        FontPrint(2.0f, 422.0f, true, pXG);

        FontSetColour(0xFFFFFFFF);
        FontPrint(-2.0f, 18.0f, true, pXG);
        FontPrint(-2.0f, 418.0f, true, pXG);

        FontSetColour(0xFFD65522);
        FontPrint(0.0f, 20.0f, true, pXG);
        FontPrint(0.0f, 420.0f, true, pXG);

        FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_CENTRE);
        FontSetResidentFont(0);
        FontSetZoom(1.2f);
        FontSetColour(0xFF55AFFF);
        FontPrint(0.0f, 0.0f, true, pSubHead);
        FontPrint(0.0f, 0.0f, true, pSubHead);
    }
}

sDebugFrontEndClass gDebugFrontEndVar;
