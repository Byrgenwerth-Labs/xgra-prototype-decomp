// Replay.c -- records and plays back the players' input

#include "common.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"

sReplayClass gReplayVar;

/*
================
ReplayInit
================
*/
bool ReplayInit(u32 numPlayers)
{
    sReplayClass *pReplayVar = &gReplayVar;

    if (numPlayers) {
        if (!MemDEBUGBlockAllocLo((memHandle *) &pReplayVar->pReplay, numPlayers * (60000 * sizeof(sReplayData)),
                __FILE__, 91)) {
            return false;
        }
    }

    pReplayVar->mode = REPLAY_NONE;

    ReplayReset();

    return true;
}

/*
================
ReplayTerm
================
*/
void ReplayTerm(void)
{
    sReplayClass *pReplayVar = &gReplayVar;

    if (pReplayVar->pReplay) {
        MemDEBUGBlockFree((memHandle *) &pReplayVar->pReplay, __FILE__, 117);
    }
}

/*
================
ReplaySetMode
================
*/
void ReplaySetMode(eReplay mode)
{
    sReplayClass *pReplayVar = &gReplayVar;

    UASSERT(132, mode < REPLAY_MAX);

    pReplayVar->mode = mode;
}

/*
================
ReplayReset
================
*/
void ReplayReset(void)
{
    sReplayClass *pReplayVar = &gReplayVar;

    pReplayVar->pos = 0;
}

/*
================
ReplayDataPut
================
*/
void ReplayDataPut(sReplayData *pData)
{
    sReplayClass *pReplayVar = &gReplayVar;

    UASSERT(169, pReplayVar->mode == REPLAY_RECORDING);

    UASSERT(172, pReplayVar->pReplay != NULL);

    if (pReplayVar->pos < 60000) {
        pReplayVar->pReplay[pReplayVar->pos] = *pData;
        pReplayVar->pos++;
    }
}

/*
================
ReplayDataGet
================
*/
sReplayData *ReplayDataGet(void)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sReplayData *pData;

    UASSERT(196, pReplayVar->mode == REPLAY_PLAYING);

    UASSERT(199, pReplayVar->pReplay != NULL);

    pData = &pReplayVar->pReplay[pReplayVar->pos];
    pReplayVar->pos++;

    return pData;
}

/*
================
ReplayLoadFromDisk
================
*/
bool ReplayLoadFromDisk(char *pFilename)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sFMFile *pFile;
    u32 length;

    pFile = NULL;

    if (!FMOpen(&pFile, pFilename, FM_PERMISSION_READ_ONLY)) {
        UASSERT(227, 0);

        return false;
    }

    length = FMLength(pFile);

    if (length > 4800000) {
        UASSERT(237, 0);

        return false;
    }

    if (!FMRead(pFile, pReplayVar->pReplay, length)) {
        UASSERT(245, 0);

        return false;
    }

    FMClose(&pFile);

    return true;
}

/*
================
ReplaySaveToDisk
================
*/
bool ReplaySaveToDisk(char *pFilename)
{
    sReplayClass *pReplayVar = &gReplayVar;
    sFMFile *pFile;

    pFile = NULL;

    if (!FMOpen(&pFile, pFilename, FM_PERMISSION_CREATE)) {
        UASSERT(271, 0);

        return false;
    }

    // BUG: this reads; a function that writes was meant
    if (!FMRead(pFile, pReplayVar->pReplay, pReplayVar->pos * sizeof(sReplayData))) {
        UASSERT(279, 0);

        return false;
    }

    FMClose(&pFile);

    return true;
}
