// Fmv.c -- plays movies, on the whole screen or behind the menus

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/Input.h"

/*
================
FMVInitSprite
================
*/
void FMVInitSprite(void)
{
    sFMVClass *pG = &gFMVVar;

    Vec3_Set(&pG->spr.pos[0], 0.0f, 0.0f, 0.5f);
    Vec3_Set(&pG->spr.pos[1], pG->renderWidth, 0.0f, 0.5f);
    Vec3_Set(&pG->spr.pos[2], pG->renderWidth, pG->renderHeight, 0.5f);
    Vec3_Set(&pG->spr.pos[3], 0.0f, pG->renderHeight, 0.5f);

    pG->spr.texture[0].x = 0.0f;
    pG->spr.texture[0].y = 0.0f;

    pG->spr.texture[1].x = 1.0f;
    pG->spr.texture[1].y = 0.0f;

    pG->spr.texture[2].x = 1.0f;
    pG->spr.texture[2].y = 1.0f;

    pG->spr.texture[3].x = 0.0f;
    pG->spr.texture[3].y = 1.0f;

    pG->spr.r = 255;
    pG->spr.g = 255;
    pG->spr.b = 255;
    pG->spr.a = 255;
}

/*
================
FMVInit
================
*/
void FMVInit(void)
{
    sFMVClass *pG = &gFMVVar;

    pG->bInitialised = true;
    pG->pathName[0] = '\\';

    pG->renderWidth = XGetInteger(X_INTEGER_WIDTH);
    pG->renderHeight = XGetInteger(X_INTEGER_HEIGHT);

    pG->movieWidth = XGetInteger(X_INTEGER_WIDTH);
    pG->movieHeight = XGetInteger(X_INTEGER_HEIGHT);
    pG->bHasBackground = false;
    pG->bEnded = true;
    FMVInitSprite();
}

/*
================
FMVTerm
================
*/
void FMVTerm(void)
{
    sFMVClass *pG = &gFMVVar;

    if (pG->bInitialised) {
        if (pG->bHasBackground) {
            FMVPlatformTerm();
        }
        pG->bHasBackground = false;
    }
}

/*
================
FMVPlay
================
*/
bool FMVPlay(char *filename, s32 allowExitAfterMS)
{
    sFMVClass *pG = &gFMVVar;
    bool bMovieEnded = false;
    bool bPlayedToEnd = false;

    UASSERT(154, pG->bInitialised);
    UASSERT(155, strlen(filename) < FMV_MAX_PATH_CHARS);

    strcpy(pG->fullName, pG->pathName);
    strcat(pG->fullName, filename);
    pG->allowExitAfterMS = allowExitAfterMS;

    if (allowExitAfterMS <= 0) {
        InputPadUpdateState();
        if (InputPadIsButtonHeld(0, PAD_CROSS)) {
            return true;
        }
    }

    FMVPlatformInit();

    while (bMovieEnded == false) {
        InputPadUpdateState();
        if (allowExitAfterMS <= 0 && InputPadIsButtonHeld(0, PAD_CROSS)) {
            bMovieEnded = true;
            DebugPrintf(4, "Movie Aborted");
        } else {
            bMovieEnded = FMVPlatformProcess();
            if (bMovieEnded) {
                bPlayedToEnd = true;
            }
        }

        allowExitAfterMS -= 16;
    }

    FMVPlatformTerm();

    return bPlayedToEnd;
}

/*
================
FMVPlayBackground
================
*/
bool FMVPlayBackground(char *filename)
{
    sFMVClass *pG = &gFMVVar;

    UASSERT(213, pG->bInitialised);
    UASSERT(214, strlen(filename) < FMV_MAX_PATH_CHARS);

    strcpy(pG->fullName, pG->pathName);
    strcat(pG->fullName, filename);

    FMVPlatformInit();
    pG->bEnded = false;
    pG->bFrame = false;
    pG->bHasBackground = true;

    return true;
}

/*
================
FMVChangeBackground
================
*/
bool FMVChangeBackground(char *filename)
{
    sFMVClass *pG = &gFMVVar;
    char buffer[256];

    UASSERT(236, pG->bInitialised);
    UASSERT(237, strlen(filename) < FMV_MAX_PATH_CHARS);

    if (*filename) {
        strcpy(buffer, pG->pathName);
        strcat(buffer, filename);

        if (strcasecmp(pG->fullName, buffer)) {
            strcpy(pG->fullName, buffer);

            pG->bEnded = true;
            pG->bFrame = false;
            pG->bHasBackground = true;
            return true;
        }
    } else {
        if (pG->fullName[0]) {
            pG->bHasBackground = false;
            pG->bEnded = true;
            pG->fullName[0] = '\0';
            return true;
        }
    }

    return false;
}

/*
================
FMVPlayBackgroundUpdate
================
*/
bool FMVPlayBackgroundUpdate(void)
{
    sFMVClass *pG = &gFMVVar;

    if (pG->bHasBackground) {
        if (pG->bEnded == false) {
            pG->bEnded = FMVPlatformBackgroundProcess();
        }

        if (pG->bEnded) {
            FMVPlatformLoop();
        }

        return pG->bEnded;
    } else {
        return true;
    }
}

/*
================
FMVPlayBackgroundDraw
================
*/
void FMVPlayBackgroundDraw(void)
{
    FMVPlatformBlit();
}

/*
================
FMVChDir
================
*/
void FMVChDir(char *pathName)
{
    sFMVClass *pG = &gFMVVar;

    UASSERT(319, strlen(pathName) < FMV_MAX_PATH_CHARS);

    strcpy(pG->pathName, pathName);
}

sFMVClass gFMVVar;
