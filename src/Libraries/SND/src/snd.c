// snd.c -- sound library: stubs, so this build has no sound effects

#include "common.h"
#include "maths/inc/vecmat.h"

/*
================
SndInit
================
*/
void SndInit(void)
{
    return;
}

/*
================
SndTerm
================
*/
void SndTerm(void)
{
    return;
}

/*
================
SndLoadBank
================
*/
s32 SndLoadBank(u8 bankID, u8 block)
{
    return 0;
}

/*
================
SndUnloadBank
================
*/
s32 SndUnloadBank(u8 bankId)
{
    return 0;
}

/*
================
SndCreateSource
================
*/
s32 SndCreateSource(u8 bank, s32 sound)
{
    return 0;
}

/*
================
SndDestroySource
================
*/
s32 SndDestroySource(s32 source, u8 doItNow)
{
    return 0;
}

/*
================
SndSetGroupVol
================
*/
s32 SndSetGroupVol(s32 group, s32 vol)
{
    return 0;
}

/*
================
SndDoWork
================
*/
void SndDoWork(void)
{
    return;
}

/*
================
SndUpdateBegin
================
*/
void SndUpdateBegin(void)
{
    return;
}

/*
================
SndUpdateDone
================
*/
void SndUpdateDone(void)
{
    return;
}

/*
================
SndSetMode
================
*/
s32 SndSetMode(u8 mode)
{
    return 0;
}

/*
================
SndSetBankPriority
================
*/
s32 SndSetBankPriority(u8 numBanks, u8 *bankIDs)
{
    return 0;
}

/*
================
SndPlay
================
*/
s32 SndPlay(s32 source, u8 force)
{
    return 0;
}

/*
================
SndStop
================
*/
s32 SndStop(s32 source)
{
    return 0;
}

/*
================
SndRewind
================
*/
s32 SndRewind(s32 source)
{
    return 0;
}

/*
================
SndSet3Dprops
================
*/
s32 SndSet3Dprops(s32 source, Snd_3DProps *pProps)
{
    return 0;
}

/*
================
SndOverride3DdistanceSettings
================
*/
s32 SndOverride3DdistanceSettings(s32 source)
{
    return 0;
}

/*
================
SndOverrideVol
================
*/
s32 SndOverrideVol(s32 source, u8 vol)
{
    return 0;
}

/*
================
SndOverridePan
================
*/
s32 SndOverridePan(s32 source, s32 pan)
{
    return 0;
}

/*
================
SndOverrideFreq
================
*/
s32 SndOverrideFreq(s32 source, u32 freq)
{
    return 0;
}

/*
================
SndSetPuttRate
================
*/
s32 SndSetPuttRate(s32 source, u8 rate, u32 silence)
{
    return 0;
}

/*
================
SndCreateListener
================
*/
s32 SndCreateListener(void)
{
    return 0;
}

/*
================
SndPauseSource
================
*/
s32 SndPauseSource(s32 source)
{
    return 0;
}

/*
================
SndUnpauseSource
================
*/
s32 SndUnpauseSource(s32 source)
{
    return 0;
}

/*
================
SndPauseAll
================
*/
s32 SndPauseAll(void)
{
    return 0;
}

/*
================
SndUnpauseAll
================
*/
s32 SndUnpauseAll(void)
{
    return 0;
}

/*
================
SndSetNumListeners
================
*/
s32 SndSetNumListeners(u8 numListeners)
{
    return 0;
}

/*
================
SndSetListenerPos
================
*/
s32 SndSetListenerPos(s32 listenerNum, sVec3 *pPos)
{
    return 0;
}

/*
================
SndSetListenerMat
================
*/
s32 SndSetListenerMat(s32 listenerNum, sMat33 *pMat)
{
    return 0;
}

/*
================
SndSetListenerVel
================
*/
s32 SndSetListenerVel(s32 listenerNum, sVec3 *pVel)
{
    return 0;
}

/*
================
SndSetSourceReverbLevel
================
*/
s32 SndSetSourceReverbLevel(s32 source, s32 level)
{
    return 0;
}

/*
================
SndSetListenerReverbLevel
================
*/
s32 SndSetListenerReverbLevel(s32 listener, s32 level)
{
    return 0;
}

/*
================
SndCreateSoundCueSource
================
*/
s32 SndCreateSoundCueSource(s32 cueBank, s32 cue)
{
    return 0;
}

/*
================
SndQueueNextSource
================
*/
s32 SndQueueNextSource(s32 thisSource, s32 nextSource)
{
    return 0;
}

/*
================
SndRegisterCueBank
================
*/
s32 SndRegisterCueBank(s32 bank, s32 cueBank, s16 *pCuelist, s32 numCues)
{
    return 0;
}

/*
================
SndUnregisterCueBank
================
*/
s32 SndUnregisterCueBank(s32 cuebank)
{
    return 0;
}

/*
================
SndFlagBankForUnload
================
*/
s32 SndFlagBankForUnload(u8 bankId)
{
    return 0;
}

/*
================
SndUnloadFlaggedBanks
================
*/
s32 SndUnloadFlaggedBanks(void)
{
    return 0;
}

/*
================
SndKickTheIOP
================
*/
void SndKickTheIOP(u8 block)
{
    return;
}

/*
================
SndOneShotPlay
================
*/
s32 SndOneShotPlay(s32 bank, s32 sound)
{
    s32 sourceNum;

    sourceNum = SndCreateSource(bank, sound);
    if (sourceNum != -1) {
        SndPlay(sourceNum, 0);
        SndDestroySource(sourceNum, 2);
    }
    return sourceNum;
}
