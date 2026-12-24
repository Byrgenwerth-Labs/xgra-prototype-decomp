// demopause.c -- the pause menu of the demo

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/Input.h"
#include "Utility.h"
#include "xai.h"
#include "maths/inc/plane.h"
#include "xg4camera.h"

u8 gAIDEBUG_BreakPoint;
sLevelViewer gLevelViewer;

char *gDemoPauseStrings[4] = { "Resume\n\n\n", "\nRestart\n\n", "\n\nEnd Session\n", "\n\n\nExit" };

/*
================
DemoPauseInit
================
*/
void DemoPauseInit(void)
{
    sDemoPauseClass *pG = &gDemoPauseVar;

    pG->bInitialised = true;
    pG->bMenuActive = false;

    pG->spr.r = 0;
    pG->spr.g = 0;
    pG->spr.b = 70;
    pG->spr.a = 150;

    Vec3_Set(&pG->spr.pos[0], 0.0f, 0.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[1], 640.0f, 0.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[2], 640.0f, 512.0f, 1.0f);
    Vec3_Set(&pG->spr.pos[3], 0.0f, 512.0f, 1.0f);
}

/*
================
DemoPauseTerm
================
*/
void DemoPauseTerm(void)
{
    sDemoPauseClass *pG = &gDemoPauseVar;

    pG->bInitialised = false;
    pG->bMenuActive = false;
}

/*
================
DemoPauseUpdate
================
*/
void DemoPauseUpdate(void)
{
    sDemoPauseClass *pG = &gDemoPauseVar;

    if (gGameVar.gameState == GAME_STATE_RACE) {
        if (pG->bMenuActive == false) {
            if (InputPadIsButtonHit(0, PAD_START)) {
                SndPauseAll();
                SndOneShotPlay(0, 3);
                pG->option = DEMO_PAUSE_RESUME;
                pG->bMenuActive = true;
                gGameVar.bRacePaused = true;
            }

        } else if (InputPadIsButtonHit(0, PAD_START) || InputPadIsButtonHit(0, PAD_CROSS)) {
            SndUnpauseAll();
            SndOneShotPlay(0, 3);
            gGameVar.bRacePaused = false;
            pG->bMenuActive = false;
            switch (pG->option) {
            case DEMO_PAUSE_RESTART:
                RaceLogicRestart();
                break;
            case DEMO_PAUSE_END_SESSION:
                RaceLogicExit();
                break;
            case DEMO_PAUSE_EXIT:
                DebugPrintf(0xDFFFFFFF, "Demo Pause: Exit Game\n");
                GameChangeState(GAME_STATE_LEVEL_TERM);
                XG4DemoStopMusic();
                XClear(3);
                XSwapBuffers();
                XClear(3);
                XSwapBuffers();

                FeckLibSetStartMenu(-1);
                break;
            }
        } else if (InputPadIsButtonHit(0, PAD_DPAD_UP) || InputPadIsButtonHit(0, PAD_STICK1_UP)) {
            pG->option = (int) (pG->option + 3) % DEMO_PAUSE_NUM_OPTIONS;
            SndOneShotPlay(0, 2);
        } else if (InputPadIsButtonHit(0, PAD_DPAD_DOWN) || InputPadIsButtonHit(0, PAD_STICK1_DOWN)) {
            pG->option = (int) (pG->option + 1) % DEMO_PAUSE_NUM_OPTIONS;
            SndOneShotPlay(0, 2);
        }
    }
}

/*
================
DemoPauseRender
================
*/
void DemoPauseRender(void)
{
    sDemoPauseClass *pG = &gDemoPauseVar;
    s32 i;

    if (gGameVar.gameState == GAME_STATE_RACE) {
        if (pG->bMenuActive) {
            XSetTexture(0, NULL);
            XSetTexture(1, NULL);
            XSetTexture(2, NULL);
            XSetTexture(3, NULL);
            XEnable(X_BLEND);
            XBlendFunc(0, X_BLEND_ALPHACHANNEL);
            XSprite(&pG->spr);

            FontSetDefaults();
            FontSetResidentFont(1);

            FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
            FontSetZoom(1.2f);

            FontSetColour(0xFF000000);
            FontPrint(1.0f, 122.0f, true, "- PAUSED -");
            FontPrint(1.0f, 332.0f, true, "- PAUSED -");

            FontSetColour(0xFFFF2222);
            FontPrint(0.0f, 120.0f, true, "- PAUSED -");
            FontPrint(0.0f, 330.0f, true, "- PAUSED -");

            FontSetZoom(1.0f);
            FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_CENTRE);
            for (i = 0; i < DEMO_PAUSE_NUM_OPTIONS; i++) {
                FontSetColour(0xFF000000);
                FontPrint(1.0f, 2.0f, true, gDemoPauseStrings[i]);

                if (i == pG->option) {
                    FontSetColour(0xFF22FF25);
                } else {
                    FontSetColour(0x77FFFFFF);
                }

                FontPrint(0.0f, 0.0f, true, gDemoPauseStrings[i]);
            }
        }
    }
}

sDemoPauseClass gDemoPauseVar;
