// main.c -- starts and stops everything, and main itself

#include "common.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"
#include "XG4Camera.h"
#include "xai.h"

u8 gAIDEBUG_BreakPoint;

/*
================
DirectPrint
================
*/
void DirectPrint(char *pString)
{
    DebugPrintf(0xDFFFFFFF, pString);
}

/*
================
MainInit
================
*/
s32 MainInit(void)
{
    DebugInit();

    PlatformInit();

    InputKeyboardInit();

    MemDEBUGSetFlags(0, 4, DirectPrint);

    ScriptInit(2);
    ScriptLevelInit();

    InputPadInit(0);

    FontInit();

    ParticleSystemInit();

    VeffectInit();

    WeaponInit();

    FontLoadResidentFonts("XG4Fonts.FTG");

    FontSetResidentFont(0);

    ScriptExecInit();
    XG4CameraInit();

    XAIInit();

    SoundInit();

    DebugFrontEndInit();

    return 1;
}

/*
================
MainTerm
================
*/
void MainTerm(void)
{
    DebugFrontEndTerm();

    ScriptLevelTerm();

    ScriptTerm();

    FontTerm();

    VeffectTerm();

    ParticleSystemTerm();

    WeaponTerm();

    InputPadTerm();

    PlatformTerm();
}

/*
================
main
================
*/
int main(int argc, char **argv)
{
    if (!MainInit()) {
        UASSERT(220, 0);
    }

    DebugPrintf(0xDFFFFFFF, "XG4 running...\n");

    IntroMoviePlay();

    GameDefaultsInit();

    GameLoop();

    MainTerm();

    return 0;
}
