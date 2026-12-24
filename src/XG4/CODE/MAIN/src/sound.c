// sound.c -- the race's sound: engines, triggers, speech and music, and a display to tune the engines with

#include "common.h"
#include "maths/inc/vecmat.h"
#include "utility.h"
#include "xg4camera.h"
#include "input/inc/input.h"
#include "xai.h"
#include "maths/inc/plane.h"
#include "maths/inc/maths.h"

static int DrawEngineGraphs(void);

char *sndBankFilenames[] = {
    "\\Sounds\\XG4PS200.dat", "\\Sounds\\XG4PS201.dat", "\\Sounds\\XG4PS202.dat", "\\Sounds\\XG4PS203.dat",
    "\\Sounds\\XG4PS204.dat", "\\Sounds\\XG4PS205.dat", ""
};

char sndStreamFilename[21] = "\\Sounds\\XG4PS200.dat";

char gSndStreamsPathRoot[9] = "\\Sounds\\";

s32 gGameMusicSource = -1;

s32 gDrawEngineGraphs = 0;

s32 gCannonSource = -1;

s32 gLayerNum = 0;

s32 gEngineEditorGraphPoint = 0;

s32 gGameMusicTrack = 1;

/*
================
SoundInit
================
*/
void SoundInit(void)
{
    return;

    SndInit();
    SoundInitEngines();

    SndLoadBank(0, 1);
    SndLoadBank(1, 1);
    SndLoadBank(2, 1);
    SndLoadBank(4, 1);
    SndLoadBank(3, 1);
    SndLoadBank(5, 1);

    SndSetNumListeners(1);

    XG4DemoSetMusicVol(40);

    SoundUpdate(1);
}

/*
================
SoundCreateBikeEngines
================
*/
void SoundCreateBikeEngines(void)
{
    s32 n;
    s32 numCycles;

    return;

    numCycles = CycleGetNumCycles();
    numCycles = 1;
    for (n = 0; n < numCycles; n++) {
        s32 engineNo;

        engineNo = SoundCreateEngine();
        UASSERT(156, engineNo== n);
    }
}

/*
================
SoundDestroyBikeEngines
================
*/
void SoundDestroyBikeEngines(void)
{
    s32 n;
    s32 numCycles;

    return;

    numCycles = CycleGetNumCycles();
    numCycles = 1;
    for (n = 0; n < numCycles; n++) {
        SoundDestroyEngine(n);
    }
}

/*
================
SoundLvlInit
================
*/
void SoundLvlInit(void)
{
}

/*
================
SoundUpdate
================
*/
s32 SoundUpdate(u8 bNoListener)
{
    sVec3 cameraVel;
    sVec3 cameraPos;
    sMat33 cameraMat;

    return 0;

    if (bNoListener == 0) {
        sSoundEngineProps engineProps;
        s32 n;
        s32 numCycles;

        numCycles = CycleGetNumCycles();
        numCycles = 1;
        for (n = 0; n < numCycles; n++) {
            sCycle *pPlayerCycle = CycleGetCycle(n);

            engineProps.damage = 0.0f;

            engineProps.exhaustPos = pPlayerCycle->pos;
            engineProps.gasPedal = pPlayerCycle->physics.thrust;

            engineProps.pos = pPlayerCycle->pos;
            engineProps.rpm = pPlayerCycle->physics.speed * 5000.0f;
            engineProps.speed = pPlayerCycle->physics.speed * 225.0f * 1.25f;
            engineProps.torque = 0.0f;

            engineProps.vel = pPlayerCycle->physics.vel;

            SoundSetEngineProps(n, &engineProps);
        }

        cameraVel = *XG4CameraGetVelocity(0);
        cameraPos = *XG4CameraGetPos(0);
        cameraMat = *XG4CameraGetMatrix(0);

        Mat33_Transpose(&cameraMat);

        SndSetListenerPos(0, &cameraPos);
        SndSetListenerMat(0, &cameraMat);
        SndSetListenerVel(0, &cameraVel);

        SoundDoSoundTriggers();
    }

    DrawEngineGraphs();
    SndUpdateDone();
    return 0;
}

/*
================
SoundInitEngines
================
*/
void SoundInitEngines(void)
{
    s32 n;
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;

    return;

    for (n = 0; n < 35; n++) {
        pEngineVar->engine[n].Allocated = 0;
    }

    for (n = 0; n < 16; n++) {
        pEngineVar->model[n].layer[0].accelOffPitchOffset = 0;
        pEngineVar->model[n].layer[0].accelOffVol = 80;
        pEngineVar->model[n].layer[0].bIsExhaust = 0;
        pEngineVar->model[n].layer[0].bIsPutt = 0;
        pEngineVar->model[n].layer[0].bPitchIsSpeedGraph = 1;
        pEngineVar->model[n].layer[0].bVolIsSpeedGraph = 1;
        pEngineVar->model[n].layer[0].maxPitchChangeDown = 15000;
        pEngineVar->model[n].layer[0].maxPitchChangeUp = 5000;
        pEngineVar->model[n].layer[0].maxVolChangeDown = 100;
        pEngineVar->model[n].layer[0].maxVolChangeUp = 100;
        pEngineVar->model[n].layer[0].pitchPointPitch[0] = 11960;
        pEngineVar->model[n].layer[0].pitchPointPitch[1] = 31788;
        pEngineVar->model[n].layer[0].pitchPointPitch[2] = 61069;
        pEngineVar->model[n].layer[0].pitchPointPitch[3] = 65192;
        pEngineVar->model[n].layer[0].pitchPointRevs[0] = 0;
        pEngineVar->model[n].layer[0].pitchPointRevs[1] = 179;
        pEngineVar->model[n].layer[0].pitchPointRevs[2] = 388;
        pEngineVar->model[n].layer[0].pitchPointRevs[3] = 533;
        pEngineVar->model[n].layer[0].puttMaxRevs = 8000;
        pEngineVar->model[n].layer[0].puttRange = 3500;
        pEngineVar->model[n].layer[0].volPointRevs[0] = 0;
        pEngineVar->model[n].layer[0].volPointRevs[1] = 144;
        pEngineVar->model[n].layer[0].volPointRevs[2] = 409;
        pEngineVar->model[n].layer[0].volPointRevs[3] = 548;
        pEngineVar->model[n].layer[0].volPointVol[0] = 38;
        pEngineVar->model[n].layer[0].volPointVol[1] = 78;
        pEngineVar->model[n].layer[0].volPointVol[2] = 100;
        pEngineVar->model[n].layer[0].volPointVol[3] = 89;
        pEngineVar->model[n].layer[0].bankNo = 2;
        pEngineVar->model[n].layer[0].sampleNo = 0;

        pEngineVar->model[n].layer[1].accelOffPitchOffset = 0;
        pEngineVar->model[n].layer[1].accelOffVol = 100;
        pEngineVar->model[n].layer[1].bIsExhaust = 0;
        pEngineVar->model[n].layer[1].bIsPutt = 0;
        pEngineVar->model[n].layer[1].bPitchIsSpeedGraph = 1;
        pEngineVar->model[n].layer[1].bVolIsSpeedGraph = 1;
        pEngineVar->model[n].layer[1].maxPitchChangeDown = 15000;
        pEngineVar->model[n].layer[1].maxPitchChangeUp = 5000;
        pEngineVar->model[n].layer[1].maxVolChangeDown = 100;
        pEngineVar->model[n].layer[1].maxVolChangeUp = 100;
        pEngineVar->model[n].layer[1].pitchPointPitch[0] = 979;
        pEngineVar->model[n].layer[1].pitchPointPitch[1] = 7955;
        pEngineVar->model[n].layer[1].pitchPointPitch[2] = 37200;
        pEngineVar->model[n].layer[1].pitchPointPitch[3] = 52000;
        pEngineVar->model[n].layer[1].pitchPointRevs[0] = 0;
        pEngineVar->model[n].layer[1].pitchPointRevs[1] = 149;
        pEngineVar->model[n].layer[1].pitchPointRevs[2] = 336;
        pEngineVar->model[n].layer[1].pitchPointRevs[3] = 528;
        pEngineVar->model[n].layer[1].puttMaxRevs = 8000;
        pEngineVar->model[n].layer[1].puttRange = 3500;
        pEngineVar->model[n].layer[1].volPointRevs[0] = 0;
        pEngineVar->model[n].layer[1].volPointRevs[1] = 77;
        pEngineVar->model[n].layer[1].volPointRevs[2] = 348;
        pEngineVar->model[n].layer[1].volPointRevs[3] = 538;
        pEngineVar->model[n].layer[1].volPointVol[0] = 42;
        pEngineVar->model[n].layer[1].volPointVol[1] = 22;
        pEngineVar->model[n].layer[1].volPointVol[2] = 100;
        pEngineVar->model[n].layer[1].volPointVol[3] = 100;
        pEngineVar->model[n].layer[1].bankNo = 2;
        pEngineVar->model[n].layer[1].sampleNo = 3;

        pEngineVar->model[n].layer[2].accelOffPitchOffset = 0;
        pEngineVar->model[n].layer[2].accelOffVol = 100;
        pEngineVar->model[n].layer[2].bIsExhaust = 0;
        pEngineVar->model[n].layer[2].bIsPutt = 0;
        pEngineVar->model[n].layer[2].bPitchIsSpeedGraph = 1;
        pEngineVar->model[n].layer[2].bVolIsSpeedGraph = 1;
        pEngineVar->model[n].layer[2].maxPitchChangeDown = 14000;
        pEngineVar->model[n].layer[2].maxPitchChangeUp = 4000;
        pEngineVar->model[n].layer[2].maxVolChangeDown = 100;
        pEngineVar->model[n].layer[2].maxVolChangeUp = 100;
        pEngineVar->model[n].layer[2].pitchPointPitch[0] = 3576;
        pEngineVar->model[n].layer[2].pitchPointPitch[1] = 11864;
        pEngineVar->model[n].layer[2].pitchPointPitch[2] = 20490;
        pEngineVar->model[n].layer[2].pitchPointPitch[3] = 53544;
        pEngineVar->model[n].layer[2].pitchPointRevs[0] = 0;
        pEngineVar->model[n].layer[2].pitchPointRevs[1] = 100;
        pEngineVar->model[n].layer[2].pitchPointRevs[2] = 303;
        pEngineVar->model[n].layer[2].pitchPointRevs[3] = 524;
        pEngineVar->model[n].layer[2].puttMaxRevs = 8000;
        pEngineVar->model[n].layer[2].puttRange = 3500;
        pEngineVar->model[n].layer[2].volPointRevs[0] = 0;
        pEngineVar->model[n].layer[2].volPointRevs[1] = 152;
        pEngineVar->model[n].layer[2].volPointRevs[2] = 268;
        pEngineVar->model[n].layer[2].volPointRevs[3] = 531;
        pEngineVar->model[n].layer[2].volPointVol[0] = 21;
        pEngineVar->model[n].layer[2].volPointVol[1] = 24;
        pEngineVar->model[n].layer[2].volPointVol[2] = 28;
        pEngineVar->model[n].layer[2].volPointVol[3] = 89;
        pEngineVar->model[n].layer[2].bankNo = 2;
        pEngineVar->model[n].layer[2].sampleNo = 2;

        pEngineVar->model[n].layer[3].accelOffPitchOffset = 0;
        pEngineVar->model[n].layer[3].accelOffVol = 30;
        pEngineVar->model[n].layer[3].bIsExhaust = 1;
        pEngineVar->model[n].layer[3].bIsPutt = 0;
        pEngineVar->model[n].layer[3].bPitchIsSpeedGraph = 1;
        pEngineVar->model[n].layer[3].bVolIsSpeedGraph = 1;
        pEngineVar->model[n].layer[3].maxPitchChangeDown = 5000;
        pEngineVar->model[n].layer[3].maxPitchChangeUp = 5000;
        pEngineVar->model[n].layer[3].maxVolChangeDown = 8;
        pEngineVar->model[n].layer[3].maxVolChangeUp = 25;
        pEngineVar->model[n].layer[3].pitchPointPitch[0] = 6564;
        pEngineVar->model[n].layer[3].pitchPointPitch[1] = 8620;
        pEngineVar->model[n].layer[3].pitchPointPitch[2] = 19532;
        pEngineVar->model[n].layer[3].pitchPointPitch[3] = 38364;
        pEngineVar->model[n].layer[3].pitchPointRevs[0] = 0;
        pEngineVar->model[n].layer[3].pitchPointRevs[1] = 80;
        pEngineVar->model[n].layer[3].pitchPointRevs[2] = 271;
        pEngineVar->model[n].layer[3].pitchPointRevs[3] = 531;
        pEngineVar->model[n].layer[3].puttMaxRevs = 4000;
        pEngineVar->model[n].layer[3].puttRange = 4700;
        pEngineVar->model[n].layer[3].volPointRevs[0] = 0;
        pEngineVar->model[n].layer[3].volPointRevs[1] = 120;
        pEngineVar->model[n].layer[3].volPointRevs[2] = 374;
        pEngineVar->model[n].layer[3].volPointRevs[3] = 536;
        pEngineVar->model[n].layer[3].volPointVol[0] = 68;
        pEngineVar->model[n].layer[3].volPointVol[1] = 56;
        pEngineVar->model[n].layer[3].volPointVol[2] = 88;
        pEngineVar->model[n].layer[3].volPointVol[3] = 100;
        pEngineVar->model[n].layer[3].bankNo = 2;
        pEngineVar->model[n].layer[3].sampleNo = 1;
    }
}

/*
================
SoundCreateEngine
================
*/
s32 SoundCreateEngine(void)
{
    s32 n;
    sSoundEngine *pEngine;
    sSoundEngineClass *pEngineVar;

    pEngineVar = &gSoundEngineVar;

    return 0;

    for (n = 0; n < 35; n++) {
        if (pEngineVar->engine[n].Allocated == 0) {
            break;
        }
    }
    if (n == 35) {
        n = -1;
    } else {
        s32 layerNum;

        pEngine = &pEngineVar->engine[n];
        pEngine->Allocated = 1;
        pEngine->pModel = pEngineVar->model;

        for (layerNum = 0; layerNum < 4; layerNum++) {
            pEngine->sourceNum[layerNum] =
                    SndCreateSource(pEngine->pModel->layer[layerNum].bankNo,
                    pEngine->pModel->layer[layerNum].sampleNo);

            SndOverrideVol(pEngine->sourceNum[layerNum], 0);

            SndPlay(pEngine->sourceNum[layerNum], 0);

            UASSERT(424, pEngine->sourceNum[layerNum] != -1);
        }
    }

    return n;
}

/*
================
SoundSetEngineProps
================
*/
s32 SoundSetEngineProps(s32 engineNum, sSoundEngineProps *pEngineProps)
{
    s32 layerNum;
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;
    sSoundEngine *pEngine = &pEngineVar->engine[engineNum];

    return 0;

    if (pEngineProps->gasPedal < 0.0f) {
        pEngineProps->gasPedal *= -1.0f;
    }

    for (layerNum = 0; layerNum < 4; layerNum++) {
        s32 targetVol;
        s32 graphVol;
        s32 graphPitch;
        s32 targetPitch;
        Snd_3DProps props3D;
        sSoundEngineLayer *pLayer;

        pLayer = &pEngine->pModel->layer[layerNum];

        targetVol = 1000;

        if (pLayer->bVolIsSpeedGraph) {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->speed > pLayer->volPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphVol = (pLayer->volPointVol[graphPointPassed + 1] - pLayer->volPointVol[graphPointPassed])
                    * ((int) pEngineProps->speed - pLayer->volPointRevs[graphPointPassed])
                    / (pLayer->volPointRevs[graphPointPassed + 1] - pLayer->volPointRevs[graphPointPassed]);
            graphVol += pLayer->volPointVol[graphPointPassed];
        } else {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->rpm > pLayer->volPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphVol = (pLayer->volPointVol[graphPointPassed + 1] - pLayer->volPointVol[graphPointPassed])
                    * ((int) pEngineProps->rpm - pLayer->volPointRevs[graphPointPassed])
                    / (pLayer->volPointRevs[graphPointPassed + 1] - pLayer->volPointRevs[graphPointPassed]);
            graphVol += pLayer->volPointVol[graphPointPassed];
        }

        if (graphVol <= 0) {
            targetVol = 0;
        } else if (graphVol >= 101) {
            // nothing under this test in the release
        } else {
            targetVol *= graphVol;
            targetVol /= 100;
        }

        if (pLayer->bPitchIsSpeedGraph) {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->speed > pLayer->pitchPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphPitch = (pLayer->pitchPointPitch[graphPointPassed + 1] - pLayer->pitchPointPitch[graphPointPassed])
                    * ((int) pEngineProps->speed - pLayer->pitchPointRevs[graphPointPassed])
                    / (pLayer->pitchPointRevs[graphPointPassed + 1] - pLayer->pitchPointRevs[graphPointPassed]);
            graphPitch += pLayer->pitchPointPitch[graphPointPassed];
        } else {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->rpm > pLayer->pitchPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphPitch = (pLayer->pitchPointPitch[graphPointPassed + 1] - pLayer->pitchPointPitch[graphPointPassed])
                    * ((int) pEngineProps->rpm - pLayer->pitchPointRevs[graphPointPassed])
                    / (pLayer->pitchPointRevs[graphPointPassed + 1] - pLayer->pitchPointRevs[graphPointPassed]);
            graphPitch += pLayer->pitchPointPitch[graphPointPassed];
        }

        if (graphPitch < 251) {
            targetPitch = 250;
        } else {
            if (graphPitch > 100000) {
                targetPitch = 100000;
            } else {
                targetPitch = graphPitch;
            }
        }

        if (pEngineProps->gasPedal == 0.0f) {
            targetPitch += pLayer->accelOffPitchOffset;
            targetVol *= pLayer->accelOffVol;
            targetVol /= 100;
        } else {
            if (pEngineProps->gasPedal < 1.0f) {
                targetVol -= (int) ((1.0f - pEngineProps->gasPedal) * (100 - pLayer->accelOffVol) * 10.0f);
            }
        }
        targetVol /= 25;

        if (pLayer->bIsExhaust == 0) {
            props3D.position = pEngineProps->pos;
        } else {
            props3D.position = pEngineProps->exhaustPos;
        }
        props3D.velocity = pEngineProps->vel;

        if (targetVol > pEngine->vol[layerNum] + pLayer->maxVolChangeUp) {
            pEngine->vol[layerNum] += pLayer->maxVolChangeUp;
        } else {
            if (pEngine->vol[layerNum] - pLayer->maxVolChangeDown > targetVol) {
                pEngine->vol[layerNum] -= pLayer->maxVolChangeDown;
            } else {
                pEngine->vol[layerNum] = targetVol;
            }
        }
        if (pEngine->vol[layerNum] < 0) {
            pEngine->vol[layerNum] = 0;
        } else {
            if (pEngine->vol[layerNum] >= 101) {
                pEngine->vol[layerNum] = 100;
            }
        }
        if (targetPitch < 250) {
            targetPitch = 250;
        }
        if (targetPitch > pEngine->pitch[layerNum] + pLayer->maxPitchChangeUp) {
            pEngine->pitch[layerNum] += pLayer->maxPitchChangeUp;
        } else {
            if (pEngine->pitch[layerNum] - pLayer->maxPitchChangeDown > targetPitch) {
                pEngine->pitch[layerNum] -= pLayer->maxPitchChangeDown;
            } else {
                pEngine->pitch[layerNum] = targetPitch;
            }
        }
        pEngine->props = *pEngineProps;

        SndOverrideVol(pEngine->sourceNum[layerNum], pEngine->vol[layerNum]);
        SndOverrideFreq(pEngine->sourceNum[layerNum], pEngine->pitch[layerNum]);
        SndSet3Dprops(pEngine->sourceNum[layerNum], &props3D);

        if (pLayer->bIsPutt) {
            s32 puttRate;

            if (pEngineProps->rpm < pLayer->puttMaxRevs) {
                if (pEngineProps->rpm >= 0.0f) {
                    puttRate = (int) (pEngineProps->rpm * 255.0f) / pLayer->puttMaxRevs;
                } else {
                    puttRate = (int) (pEngineProps->rpm * -255.0) / pLayer->puttMaxRevs;
                }
            } else {
                puttRate = 255;
            }

            SndSetPuttRate(pEngine->sourceNum[layerNum], (unsigned char) puttRate, pLayer->puttRange);
        }
    }

    return 0;
}

/*
================
SoundDestroyEngine
================
*/
void SoundDestroyEngine(s32 engineNum)
{
    sSoundEngine *pEngine;
    s32 layerNum;
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;

    return;

    pEngine = &pEngineVar->engine[engineNum];

    UASSERT(674, pEngine->Allocated >0);
    pEngine->Allocated = 0;
    for (layerNum = 0; layerNum < 4; layerNum++) {
        SndStop(pEngine->sourceNum[layerNum]);
        SndDestroySource(pEngine->sourceNum[layerNum], 1);
    }

    return;
}

/*
================
SoundLoadEngines
================
*/
void SoundLoadEngines(s32 val)
{
    u8 path[64];

    strcpy(path, "x:\\dvd\\Sounds\\SoundEngines.dat");
}

/*
================
SoundSaveEngines
================
*/
void SoundSaveEngines(s32 val)
{
    u8 path[64];

    strcpy(path, "host0:x:\\dvd\\Sounds\\SoundEngines.dat");
}

/*
================
ScriptFnSndFeckSound
================
*/
void ScriptFnSndFeckSound(sScriptParameters *pParams)
{
    return;

    SoundFeckSound(pParams->uParameters.scInt[0]);
}

/*
================
SoundFeckSound
================
*/
void SoundFeckSound(s32 soundNum)
{
    switch (soundNum) {
    case 0:
    case 1:
        SndOneShotPlay(0, 2);
        break;
    case 2:
        SndOneShotPlay(0, 3);
        break;
    case 3:
        SndOneShotPlay(0, 0);
        break;
    case 4:
        SndOneShotPlay(0, 4);
        break;
    default:
        break;
    }
}

/*
================
EnterMikes2DMode
================
*/
float EnterMikes2DMode(void)
{
    float pixelZ;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pixelZ = XGetInteger(X_INTEGER_WIDTH) / 2 / tanf(XGetFloat(X_FLOAT_FOV) / 2.0f * ONE_DEGREE);
    b2DModeOldZTest = XIsEnabled(X_DEPTH_TEST);

    XDisable(X_DEPTH_TEST);

    return pixelZ;
}

/*
================
ExitMikes2DMode
================
*/
void ExitMikes2DMode(void)
{
    XMatrixMode(X_MODEL);
    XPopMatrix();
    XMatrixMode(X_VIEW);
    XPopMatrix();
    if (b2DModeOldZTest) {
        XEnable(X_DEPTH_TEST);
    }
}

/*
================
DrawEngineGraphs
================
*/
static int DrawEngineGraphs(void)
{
    f32 z;
    s32 debugSpeed;

    return 0;

    if (InputPadIsButtonHeld(1, PAD_L3) && InputPadIsButtonHit(1, PAD_R3)) {
        gDrawEngineGraphs = gDrawEngineGraphs == 0;
    }

    if (gDrawEngineGraphs) {
        char buffer[32];
        f32 volVerts[32];
        f32 pitchVerts[32];
        u8 volColours[32];
        u8 pitchColours[32];
        s32 increment;
        sSoundEngineClass *pEngineClass = &gSoundEngineVar;
        sSoundEngineLayer *pLayer = &pEngineClass->model[0].layer[gLayerNum];
        s32 n;
        u8 volAxesColours[16] = {
            0, 0, 0, 255,
            0, 0, 0, 255,
            0, 0, 0, 255
        };
        f32 volAxesVerts[16] = { 0.0f, -100.0f, 0.0f, 0.0f, 0.0f, -200.0f, 0.0f, 0.0f, 160.0f, -200.0f };
        u8 pitchAxesColours[16] = {
            0, 0, 0, 255,
            0, 0, 0, 255,
            0, 0, 0, 255
        };
        f32 pitchAxesVerts[16] = { 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 160.0f };
        u8 byteArray[8] = { 1, 0, 0, 0, 0, 0, 0, 0 };

        z = EnterMikes2DMode();

        pitchAxesVerts[2] = z;
        pitchAxesVerts[6] = z;
        pitchAxesVerts[10] = z;

        volAxesVerts[2] = z;
        volAxesVerts[6] = z;
        volAxesVerts[10] = z;

        for (n = 0; n < 8; n++) {
            volVerts[n * 4] = pLayer->volPointRevs[n / 2] * (pLayer->bVolIsSpeedGraph ? 0.6f : 0.02f) + 0.0f;
            volVerts[n * 4 + 1] = n % 2 ? pLayer->volPointVol[n / 2] + -200.0f : -200.0f;
            volVerts[n * 4 + 2] = z;
            volVerts[n * 4 + 3] = 0.0f;

            pitchVerts[n * 4] = pLayer->pitchPointRevs[n / 2] * (pLayer->bPitchIsSpeedGraph ? 0.6f : 0.02f) + 0.0f;
            pitchVerts[n * 4 + 1] = n % 2 ? pLayer->pitchPointPitch[n / 2] * 0.003f + 0.0f : 0.0f;
            pitchVerts[n * 4 + 2] = z;
            pitchVerts[n * 4 + 3] = 0.0f;

            pitchColours[n * 4] = 0;
            pitchColours[n * 4 + 1] = 255;
            pitchColours[n * 4 + 2] = 0;
            pitchColours[n * 4 + 3] = 125;

            volColours[n * 4] = 255;
            volColours[n * 4 + 1] = 0;
            volColours[n * 4 + 2] = 0;
            volColours[n * 4 + 3] = 125;
        }

        if (gEngineEditorGraphPoint >= 4) {
            volColours[(gEngineEditorGraphPoint - 4) * 8 + 6] = 255;
        } else {
            pitchColours[gEngineEditorGraphPoint * 8 + 6] = 255;
        }

        XSetTexture(0, NULL);
        XEdgeFlagPointer((s8 *) byteArray, 1);

        XVertexPointer(volVerts, 16);
        XColorPointer(volColours, 4);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 8);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);

        XSetTexture(0, NULL);
        XEdgeFlagPointer((s8 *) byteArray, 1);

        XVertexPointer(pitchVerts, 16);
        XColorPointer(pitchColours, 4);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 8);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);

        XColorPointer(volAxesColours, 4);
        XVertexPointer(volAxesVerts, 16);

        XDrawArrays(X_LINE_STRIP, 0, 4);

        XColorPointer(NULL, 0);
        XVertexPointer(NULL, 0);

        XColorPointer(pitchAxesColours, 4);
        XVertexPointer(pitchAxesVerts, 16);

        XDrawArrays(X_LINE_STRIP, 0, 4);

        XColorPointer(NULL, 0);
        XVertexPointer(NULL, 0);

        ExitMikes2DMode();

        debugSpeed = (int) pEngineClass->engine[0].props.speed;
        if (gEngineEditorGraphPoint >= 4) {
            sprintf(buffer, "Vol Graph point: %2d. %s %d , Vol: %d Speed %d", gEngineEditorGraphPoint - 3,
                    pLayer->bVolIsSpeedGraph ? "Speed: " : "Revs: ", pLayer->volPointRevs[gEngineEditorGraphPoint - 4],
                    pLayer->volPointVol[gEngineEditorGraphPoint - 4], debugSpeed);
        } else {
            sprintf(buffer, "Pitch Graph point: %2d %s %d , Pitch: %d Speed %d", gEngineEditorGraphPoint,
                    pLayer->bPitchIsSpeedGraph ? "Speed: " : "Revs: ", pLayer->pitchPointRevs[gEngineEditorGraphPoint],
                    pLayer->pitchPointPitch[gEngineEditorGraphPoint], debugSpeed);
        }

        XDisable(X_DEPTH_TEST);

        FontSetColour(0x7FFFFFFF);
        FontPrint(50.0f, 460.0f, true, buffer);

        if (InputPadIsButtonHeld(1, PAD_R3)) {
            if (InputPadIsButtonHit(1, PAD_DPAD_DOWN)) {
                XG4DemoStopMusic();
            } else {
                if (InputPadIsButtonHit(1, PAD_DPAD_LEFT)) {
                    XG4DemoPlayMusicTrack(0);
                } else {
                    if (InputPadIsButtonHit(1, PAD_DPAD_UP)) {
                        XG4DemoPlayMusicTrack(1);
                    } else {
                        if (InputPadIsButtonHit(1, PAD_DPAD_RIGHT)) {
                            XG4DemoPlayMusicTrack(2);
                        } else {
                            if (InputPadIsButtonHeld(1, PAD_R1)) {
                                gGameMusicVol++;
                                if (gGameMusicVol >= 101) {
                                    gGameMusicVol = 100;
                                }
                                XG4DemoSetMusicVol(gGameMusicVol);
                            } else {
                                if (InputPadIsButtonHeld(1, PAD_L1)) {
                                    gGameMusicVol--;
                                    if (gGameMusicVol < 0) {
                                        gGameMusicVol = 0;
                                    }
                                    XG4DemoSetMusicVol(gGameMusicVol);
                                }
                            }
                        }
                    }
                }
            }
            if (InputPadIsButtonHit(1, PAD_CROSS)) {
                SndOneShotPlay(2, 0);
            }
        } else {
            if (InputPadIsButtonHeld(1, PAD_CROSS)) {
                increment = 10;
            } else {
                increment = 1;
            }

            if (InputPadIsButtonHit(1, PAD_R1)) {
                gEngineEditorGraphPoint++;
            } else {
                if (InputPadIsButtonHit(1, PAD_L1)) {
                    gEngineEditorGraphPoint--;
                }
            }
            if (gEngineEditorGraphPoint < 0) {
                gEngineEditorGraphPoint = 7;
            }
            if (gEngineEditorGraphPoint >= 8) {
                gEngineEditorGraphPoint = 0;
            }

            if (gEngineEditorGraphPoint >= 4) {
                if (InputPadIsButtonHeld(1, PAD_DPAD_UP)) {
                    if (pLayer->volPointVol[gEngineEditorGraphPoint - 4] < 100) {
                        pLayer->volPointVol[gEngineEditorGraphPoint - 4]++;
                    }
                } else {
                    if (InputPadIsButtonHeld(1, PAD_DPAD_DOWN)) {
                        if (pLayer->volPointVol[gEngineEditorGraphPoint - 4] > 0) {
                            pLayer->volPointVol[gEngineEditorGraphPoint - 4]--;
                        }
                    } else {
                        if (InputPadIsButtonHeld(1, PAD_DPAD_LEFT)) {
                            if (pLayer->volPointRevs[gEngineEditorGraphPoint - 4] > 0) {
                                pLayer->volPointRevs[gEngineEditorGraphPoint - 4] -= increment;
                            }
                        } else {
                            if (InputPadIsButtonHeld(1, PAD_DPAD_RIGHT)) {
                                pLayer->volPointRevs[gEngineEditorGraphPoint - 4] += increment;
                            }
                        }
                    }
                }
            } else {
                if (InputPadIsButtonHeld(1, PAD_DPAD_UP)) {
                    if (pLayer->pitchPointPitch[gEngineEditorGraphPoint] <= 99999) {
                        pLayer->pitchPointPitch[gEngineEditorGraphPoint] += increment * 8;
                    }
                } else {
                    if (InputPadIsButtonHeld(1, PAD_DPAD_DOWN)) {
                        if (pLayer->pitchPointPitch[gEngineEditorGraphPoint] >= 1001) {
                            pLayer->pitchPointPitch[gEngineEditorGraphPoint] -= increment * 8;
                        }
                    } else {
                        if (InputPadIsButtonHeld(1, PAD_DPAD_LEFT)) {
                            if (pLayer->pitchPointRevs[gEngineEditorGraphPoint] > 0) {
                                pLayer->pitchPointRevs[gEngineEditorGraphPoint] -= increment;
                            }
                        } else {
                            if (InputPadIsButtonHeld(1, PAD_DPAD_RIGHT)) {
                                pLayer->pitchPointRevs[gEngineEditorGraphPoint] += increment;
                            }
                        }
                    }
                }
            }
            if (InputPadIsButtonHit(1, PAD_SQUARE)) {
                gLayerNum++;
            } else {
                if (InputPadIsButtonHit(1, PAD_CIRCLE)) {
                    gLayerNum--;
                }
            }
            if (gLayerNum < 0) {
                gLayerNum = 0;
            }
            if (gLayerNum >= 4) {
                gLayerNum = 3;
            }
        }
    }

    return 0;
}

/*
================
XG4DemoSoundPlayCannonLoop
================
*/
s32 XG4DemoSoundPlayCannonLoop(void)
{
    return 0;
}

/*
================
XG4DemoSoundStopCannonLoop
================
*/
void XG4DemoSoundStopCannonLoop(s32 cannonSource)
{
    return;
}

/*
================
XG4DemoSoundPlayCollision
================
*/
void XG4DemoSoundPlayCollision(sVec3 *pPos)
{
    return;
    {
        Snd_3DProps props;
        s32 collisionSource;

        collisionSource = SndCreateSource(3, 4);

        printf("Collision!\n");

        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;
        SndSet3Dprops(collisionSource, &props);
        SndPlay(collisionSource, 0);
        SndDestroySource(collisionSource, 2);
    }
}

/*
================
XG4DemoSoundPlayBulletHit
================
*/
void XG4DemoSoundPlayBulletHit(sVec3 *pPos)
{
    return;
    {
        Snd_3DProps props;
        s32 collisionSource;

        collisionSource = SndCreateSource(3, 9);

        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;
        SndSet3Dprops(collisionSource, &props);
        SndPlay(collisionSource, 0);
        SndDestroySource(collisionSource, 2);
    }
}

/*
================
XG4DemoSoundPlayTurretFire
================
*/
void XG4DemoSoundPlayTurretFire(sVec3 *pPos)
{
    return;
    {
        Snd_3DProps props;
        s32 collisionSource;

        collisionSource = SndCreateSource(3, 8);

        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;
        SndSet3Dprops(collisionSource, &props);
        SndPlay(collisionSource, 0);
        SndDestroySource(collisionSource, 2);
    }
}

/*
================
XG4DemoSoundPlayExplosion
================
*/
void XG4DemoSoundPlayExplosion(sVec3 *pPos)
{
    return;
    {
        s32 explosionSource;
        Snd_3DProps props;

        explosionSource = SndCreateSource(3, 5);
        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;
        SndSet3Dprops(explosionSource, &props);
        SndPlay(explosionSource, 0);
        SndDestroySource(explosionSource, 2);
        return;
    }
}

/*
================
XG4DemoSoundPlayExplosionTwo
================
*/
void XG4DemoSoundPlayExplosionTwo(sVec3 *pPos)
{
    return;
    {
        s32 explosionSource;
        Snd_3DProps props;

        explosionSource = SndCreateSource(3, 0);
        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;
        SndSet3Dprops(explosionSource, &props);
        SndPlay(explosionSource, 0);
        SndDestroySource(explosionSource, 2);
        return;
    }
}

/*
================
XG4DemoSoundPlayCannonfire
================
*/
void XG4DemoSoundPlayCannonfire(sVec3 *pPos, s32 cannonLevel)
{
    return;
    {
        s32 cannonSource;
        s32 soundNum;
        Snd_3DProps props;

        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;

        switch (cannonLevel) {
        case 1:
            soundNum = 1;
            break;
        case 2:
            soundNum = 2;
            break;
        case 3:
            soundNum = 3;
            break;
        }

        cannonSource = SndCreateSource(3, soundNum);
        SndSet3Dprops(cannonSource, &props);
        SndPlay(cannonSource, 0);
        SndDestroySource(cannonSource, 2);
        return;
    }
}

/*
================
XG4DemoSoundPlayPortal
================
*/
void XG4DemoSoundPlayPortal(sVec3 *pPos)
{
    return;
    {
        s32 portalSource;
        Snd_3DProps props;

        props.position = *pPos;
        props.velocity.x = 0.0f;
        props.velocity.y = 0.0f;
        props.velocity.z = 0.0f;

        portalSource = SndCreateSource(5, 11);

        SndPlay(portalSource, 0);
        SndDestroySource(portalSource, 2);
        return;
    }
}

/*
================
XG4DemoSoundLaunchRocket
================
*/
s32 XG4DemoSoundLaunchRocket(sVec3 *pPos, sVec3 *pVel)
{
    Snd_3DProps props;
    s32 rocketLoopSource;

    return 0;

    SndOneShotPlay(3, 7);

    rocketLoopSource = SndCreateSource(3, 6);
    props.position = *pPos;
    props.velocity = *pVel;
    SndSet3Dprops(rocketLoopSource, &props);
    SndPlay(rocketLoopSource, 0);

    return rocketLoopSource;
}

/*
================
XG4DemoSoundMoveRocket
================
*/
void XG4DemoSoundMoveRocket(s32 rocketNum, sVec3 *pPos, sVec3 *pVel)
{
    return;
    {
        Snd_3DProps props;

        props.position = *pPos;
        props.velocity = *pVel;
        SndSet3Dprops(rocketNum, &props);
        return;
    }
}

/*
================
XG4DemoSoundDestroyRocket
================
*/
void XG4DemoSoundDestroyRocket(s32 rocketNum, sVec3 *pPos)
{
    return;

    SndStop(rocketNum);
    SndDestroySource(rocketNum, 0);
    XG4DemoSoundPlayExplosion(pPos);
    return;
}

/*
================
XG4DemoPlayMusicTrack
================
*/
void XG4DemoPlayMusicTrack(s32 trackNo)
{
    return;

    if (gGameMusicSource != -1) {
        XG4DemoStopMusic();
    } else {
        gGameMusicSource = SndCreateSource(255, trackNo);
        if (gGameMusicSource != -1) {
            SndOverrideVol(gGameMusicSource, gGameMusicVol);
            SndPlay(gGameMusicSource, 0);
        }
    }
}

/*
================
XG4DemoStopMusic
================
*/
void XG4DemoStopMusic(void)
{
    return;

    if (gGameMusicSource != -1) {
        SndStop(gGameMusicSource);
        SndDestroySource(gGameMusicSource, 1);
        gGameMusicSource = -1;
    }
}

/*
================
XG4DemoSetMusicVol
================
*/
void XG4DemoSetMusicVol(s32 vol)
{
    return;

    gGameMusicVol = vol / 2;
    if (gGameMusicSource != -1) {
        SndOverrideVol(gGameMusicSource, vol);
    }
}

/*
================
Sound_nearestPtAABB
================
*/
void Sound_nearestPtAABB(sVec3 *pNearest, sVec3 *pPt, sColAABB *pBox)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    if (v.x > pBox->h.x) {
        v.x = pBox->h.x;
    } else if (-pBox->h.x > v.x) {
        v.x = -pBox->h.x;
    }
    if (v.y > pBox->h.y) {
        v.y = pBox->h.y;
    } else if (-pBox->h.y > v.y) {
        v.y = -pBox->h.y;
    }
    if (v.z > pBox->h.z) {
        v.z = pBox->h.z;
    } else if (-pBox->h.z > v.z) {
        v.z = -pBox->h.z;
    }
    Vec3_Add(pNearest, &v, (sVec3 *) pBox);
}

/*
================
Sound_distPtAABB
================
*/
f32 Sound_distPtAABB(sVec3 *pPt, sColAABB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    xdist = Math_Fabs(v.x) - pBox->h.x;
    ydist = Math_Fabs(v.y) - pBox->h.y;
    zdist = Math_Fabs(v.z) - pBox->h.z;

    if (xdist > ydist) {
        if (xdist > zdist) {
            return xdist;
        } else {
            return zdist;
        }
        return;
    }

    if (ydist > zdist) {
        return ydist;
    } else {
        return zdist;
    }
}

/*
================
Sound_nearestPtOBB
================
*/
void Sound_nearestPtOBB(sVec3 *pNearest, sVec3 *pPt, sColOBB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    xdist = Vec3_Dot(&v, (sVec3 *) &pBox->axes);
    ydist = Vec3_Dot(&v, (sVec3 *) &pBox->axes.Yx);
    zdist = Vec3_Dot(&v, (sVec3 *) &pBox->axes.Zx);

    if (xdist > pBox->h.x) {
        xdist = pBox->h.x;
    } else {
        if (-pBox->h.x > xdist) {
            xdist = -pBox->h.x;
        }
    }
    if (ydist > pBox->h.y) {
        ydist = pBox->h.y;
    } else {
        if (-pBox->h.y > ydist) {
            ydist = -pBox->h.y;
        }
    }
    if (zdist > pBox->h.z) {
        zdist = pBox->h.z;
    } else {
        if (-pBox->h.z > zdist) {
            zdist = -pBox->h.z;
        }
    }

    *pNearest = pBox->pos;
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes, xdist);
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes.Yx, ydist);
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes.Zx, zdist);
}

/*
================
Sound_distPtOBB
================
*/
f32 Sound_distPtOBB(sVec3 *pPt, sColOBB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    xdist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes)) - pBox->h.x;
    ydist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Yx)) - pBox->h.y;
    zdist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Zx)) - pBox->h.z;

    if (xdist > ydist) {
        if (xdist > zdist) {
            return xdist;
        } else {
            return zdist;
        }
        return;
    }

    if (ydist > zdist) {
        return ydist;
    } else {
        return zdist;
    }
}

/*
================
Sound_distPtSphere
================
*/
f32 Sound_distPtSphere(sVec3 *pPt, sColSphere *pSphere)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, (sVec3 *) pSphere);

    return Vec3_Len(&v) - pSphere->r;
}

/*
================
SoundDistToSubTrigger
================
*/
f32 SoundDistToSubTrigger(sVec3 *pPt, sVec3 *pTrgPos, sTrigger *pTrigger)
{
    f32 distToSubTrigger = 0.0f;

    switch (pTrigger->pSoundData->subTrgStyle) {
        sColAABB aabb;
        sColOBB obb;
        sColSphere sphere;

    case 0:
        Vec3_Add(&aabb.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        aabb.h = pTrigger->pSoundData->subTrgScale;
        distToSubTrigger = Sound_distPtAABB(pPt, &aabb);
        break;
    case 1:
        Vec3_Add(&obb.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        obb.h = pTrigger->pSoundData->subTrgScale;

        obb.axes = pTrigger->shape.obb.axes;

        distToSubTrigger = Sound_distPtOBB(pPt, &pTrigger->shape.obb);
        break;
    case 3:
        Vec3_Add(&sphere.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        sphere.r = pTrigger->pSoundData->subTrgScale.x;
        distToSubTrigger = Sound_distPtSphere(pPt, &pTrigger->shape.sphere);
        break;
    default:
        break;
    }

    return distToSubTrigger;
}

/*
================
SoundDoSoundTriggers
================
*/
void SoundDoSoundTriggers(void)
{
    s32 n;
    sVec3 listenerPos;

    listenerPos = *XG4CameraGetPos(0);

    if (!gLevelVar.pLevelRes->pSTriggerData) {
        return;
    }
    for (n = 0; gLevelVar.pLevelRes->pSTriggerData->nNodes > n; n++) {
        f32 distToReverbTrigger = 0.0f;
        sTrigger *pTrigger = gLevelVar.pLevelRes->pSTriggerData->apSTriggers[n];

        if (pTrigger->pSoundData->isReverbTrig && distToReverbTrigger >= 0.0f) {
            s32 reverbLevel = 0;
            sVec3 trgPos;

            switch (pTrigger->triggerType) {
            case 0:
                distToReverbTrigger = Sound_distPtAABB(&listenerPos, &pTrigger->shape.aabb);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            case 1:
                distToReverbTrigger = Sound_distPtOBB(&listenerPos, &pTrigger->shape.obb);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            case 3:
                distToReverbTrigger = Sound_distPtSphere(&listenerPos, &pTrigger->shape.sphere);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            default:
                break;
            }

            if (distToReverbTrigger < 0.0f) {
                f32 distToSubTrigger;

                UASSERT(1709, pTrigger->pSoundData->subTrgLevel<=100);

                if (pTrigger->pSoundData->listenerInTrig == 0) {
                    pTrigger->pSoundData->listenerInTrig = 1;
                    printf("We entered trigger %d\n", n);
                }

                distToSubTrigger = SoundDistToSubTrigger(&listenerPos, &trgPos, pTrigger);

                if (distToSubTrigger < 0.0f) {
                    reverbLevel = pTrigger->pSoundData->subTrgLevel;
                } else {
                    reverbLevel =
                            (int) (pTrigger->pSoundData->subTrgLevel
                            * (distToReverbTrigger / (distToReverbTrigger - distToSubTrigger)));
                    UASSERT(1729, reverbLevel>=0);
                    UASSERT(1730, reverbLevel<=(s32)pTrigger->pSoundData->subTrgLevel);
                }

                SndSetListenerReverbLevel(0, reverbLevel);
            } else {
                if (pTrigger->pSoundData->listenerInTrig == 1) {
                    pTrigger->pSoundData->listenerInTrig = 0;
                    printf("We left trigger %d\n", n);
                    SndSetListenerReverbLevel(0, 0);
                }
            }

            continue;
        }
        {
            f32 distToTrigger;
            s32 reverbLevel;
            sVec3 trgPos;

            reverbLevel = 0;

            switch (pTrigger->triggerType) {
            case 0:
                distToTrigger = Sound_distPtAABB(&listenerPos, &pTrigger->shape.aabb);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            case 1:
                distToTrigger = Sound_distPtOBB(&listenerPos, &pTrigger->shape.obb);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            case 3:
                distToTrigger = Sound_distPtSphere(&listenerPos, &pTrigger->shape.sphere);
                trgPos = pTrigger->shape.aabb.pos;
                break;
            default:
                break;
            }

            if (distToTrigger < 0.0f) {
                u8 bStarting = 0;

                if (pTrigger->pSoundData->listenerInTrig == 0) {
                    pTrigger->pSoundData->listenerInTrig = 1;
                    printf("We entered trigger %d\n", n);
                }

                if (pTrigger->pSoundData->sourceNum == -1) {
                    pTrigger->pSoundData->sourceNum =
                            SndCreateSource((unsigned char) pTrigger->pSoundData->bankNo,
                            pTrigger->pSoundData->soundNo);

                    bStarting = 1;
                }
                if (pTrigger->pSoundData->sourceNum != -1) {
                    if (pTrigger->pSoundData->is3DSound) {
                        if (bStarting && pTrigger->pSoundData->subTrgStyle) {
                            Snd_3DProps props;

                            Vec3_Add(&props.position, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                            props.velocity.x = 0.0f;
                            props.velocity.y = 0.0f;
                            props.velocity.z = 0.0f;

                            SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                        }

                        switch (pTrigger->pSoundData->subTrgStyle) {
                        case 0:
                            {
                                Snd_3DProps props;
                                sColAABB aabb;
                                sColOBB obb;

                                if (pTrigger->triggerType != 1) {
                                    props.velocity.x = 0.0f;
                                    props.velocity.y = 0.0f;
                                    props.velocity.z = 0.0f;

                                    Vec3_Add(&aabb.pos, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                                    aabb.h = pTrigger->pSoundData->subTrgScale;
                                    Sound_nearestPtAABB(&props.position, &listenerPos, &aabb);

                                    SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                                    break;
                                } else {
                                    props.velocity.x = 0.0f;
                                    props.velocity.y = 0.0f;
                                    props.velocity.z = 0.0f;

                                    Vec3_Add(&obb.pos, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                                    obb.h = pTrigger->pSoundData->subTrgScale;

                                    obb.axes = pTrigger->shape.obb.axes;
                                    Sound_nearestPtOBB(&props.position, &listenerPos, &obb);

                                    SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                                    break;
                                }
                            }
                        default:
                            break;
                        }
                    } else {
                        f32 distToSubTrigger = SoundDistToSubTrigger(&listenerPos, &trgPos, pTrigger);
                        u8 vol;

                        if (distToSubTrigger > 0.0f) {
                            vol = (int) (pTrigger->pSoundData->subTrgLevel
                                    * (distToTrigger / (distToTrigger - distToSubTrigger)));
                        } else {
                            vol = pTrigger->pSoundData->subTrgLevel;
                        }
                        SndOverrideVol(pTrigger->pSoundData->sourceNum, vol);
                    }

                    if (bStarting) {
                        SndPlay(pTrigger->pSoundData->sourceNum, 0);
                    }
                }

                continue;
            }

            if (pTrigger->pSoundData->listenerInTrig) {
                pTrigger->pSoundData->listenerInTrig = 0;
                printf("We left trigger %d\n", n);
            }

            if (pTrigger->pSoundData->sourceNum != -1) {
                SndStop(pTrigger->pSoundData->sourceNum);
                SndDestroySource(pTrigger->pSoundData->sourceNum, 1);
                pTrigger->pSoundData->sourceNum = -1;
            }
        }
    }

    return;
}

u8 gAIDEBUG_BreakPoint;

sLevelViewer gLevelViewer;

s32 gPlayerEngineNum;

s32 gGameMusicVol;

sSoundEngineClass gSoundEngineVar;

bool b2DModeOldZTest;
