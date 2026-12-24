// Random.c -- two series of random numbers: one that replays depend on, and one (ND) that they don't

#include "common.h"

sRandomClass gRandomVar;

/*
================
RandomSetSeed
================
*/
void RandomSetSeed(u32 seed)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seed = seed;
}

/*
================
RandomGet
================
*/
u32 RandomGet(void)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seed = pRandomVars->seed * 1664525 + 1013904223;

    return pRandomVars->seed ^ (pRandomVars->seed >> 10);
}

/*
================
RandomGetRange
================
*/
u16 RandomGetRange(u16 lower, u16 upper)
{
    u32 randomNum = RandomGet();

    randomNum = (((randomNum >> 16) * (upper - lower + 1)) >> 16) + lower;

    return randomNum;
}

/*
================
RandomSetNDSeed
================
*/
void RandomSetNDSeed(u32 seedND)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seedND = seedND;
}

/*
================
RandomGetND
================
*/
u32 RandomGetND(void)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seedND = pRandomVars->seedND * 1664525 + 1013904223;

    return pRandomVars->seedND ^ (pRandomVars->seedND >> 10);
}

/*
================
RandomGetNDRange
================
*/
u16 RandomGetNDRange(u16 lower, u16 upper)
{
    u32 randomNum = RandomGetND();

    randomNum = (((randomNum >> 16) * (upper - lower + 1)) >> 16) + lower;

    return randomNum;
}

/*
================
RandomDEBUGSetSeed
================
*/
void RandomDEBUGSetSeed(s32 seed, char *pFilename, unsigned int lineNum)
{
    DebugPrintf(0x20000000, "RandomSetSeed(%d), file\t- %s, line - %d\n", seed, pFilename, lineNum);

    RandomSetSeed(seed);
}

/*
================
RandomDEBUGGet
================
*/
u32 RandomDEBUGGet(char *pFilename, unsigned int lineNum)
{
    sRandomClass *pRandomVars = &gRandomVar;
    u32 randomNum;

    randomNum = RandomGet();

    UASSERT(198, pRandomVars->bLock == TRUE);

    DebugPrintf(0x20000000, "RandomGet()\treturns\t%u,\tfile - %s, line\t- %d\n", randomNum, pFilename, lineNum);

    return randomNum;
}

/*
================
RandomDEBUGGetRange
================
*/
u16 RandomDEBUGGetRange(u16 lower, u16 upper, char *pFilename, unsigned int lineNum)
{
    sRandomClass *pRandomVars = &gRandomVar;
    u32 randomNum;

    randomNum = RandomGetRange(lower, upper);

    UASSERT(227, lower < upper);

    UASSERT(231, pRandomVars->bLock == TRUE);

    DebugPrintf(0x20000000, "RandomGetRange(%d, %d) returns %u, file\t- %s, line - %d\n", lower, upper, randomNum,
            pFilename, lineNum);

    UASSERT(237, randomNum >= lower);
    UASSERT(238, randomNum <= upper);

    return randomNum;
}

/*
================
RandomDEBUGLock
================
*/
void RandomDEBUGLock(char *pFilename, unsigned int lineNum)
{
    sRandomClass *pRandomVars = &gRandomVar;

    DebugPrintf(0x20000000, "RandomLock(), file - %s, line -\t%d\n", pFilename, lineNum);

    pRandomVars->bLock = true;
}

/*
================
RandomDEBUGUnlock
================
*/
void RandomDEBUGUnlock(char *pFilename, unsigned int lineNum)
{
    sRandomClass *pRandomVars = &gRandomVar;

    DebugPrintf(0x20000000, "RandomUnlock(),\tfile - %s, line\t- %d\n", pFilename, lineNum);

    pRandomVars->bLock = false;
}

/*
================
RandomDEBUGSetNDSeed
================
*/
void RandomDEBUGSetNDSeed(s32 seedND, char *pFilename, unsigned int lineNum)
{
    DebugPrintf(0x20000000, "RandomSetNDSeed(%d), file -\t%s,\tline - %d\n", seedND, pFilename, lineNum);

    RandomSetNDSeed(seedND);
}

/*
================
RandomDEBUGGetND
================
*/
u32 RandomDEBUGGetND(char *pFilename, unsigned int lineNum)
{
    u32 randomNum = RandomGetND();

    DebugPrintf(0x20000000, "RandomGetND() returns %u, file - %s, line -\t%d\n", randomNum, pFilename, lineNum);

    return randomNum;
}

/*
================
RandomDEBUGGetNDRange
================
*/
u16 RandomDEBUGGetNDRange(u16 lower, u16 upper, char *pFilename, unsigned int lineNum)
{
    u32 randomNum = RandomGetNDRange(lower, upper);

    UASSERT(353, lower < upper);

    DebugPrintf(0x20000000, "RandomGetRange(%d, %d) returns %u, file\t- %s, line - %d\n", lower, upper, randomNum,
            pFilename, lineNum);

    UASSERT(360, randomNum >= lower);
    UASSERT(361, randomNum <= upper);

    return randomNum;
}
