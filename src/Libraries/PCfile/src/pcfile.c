// pcfile.c -- loads and saves whole files on the PC

#include "common.h"

/*
================
PCFileSaveData
================
*/
s32 PCFileSaveData(char *name, void *pData, u32 count)
{
    s32 handle;
    s32 result;

    handle = PCFileCreate(name);
    result = PCFileWrite(handle, pData, count);
    PCFileClose(handle);

    return result;
}

/*
================
PCFileLoadData
================
*/
s32 PCFileLoadData(char *name, void *pData, u32 count)
{
    s32 handle;
    s32 result;

    handle = PCFileOpen(name, 1);
    result = PCFileRead(handle, pData, count);
    PCFileClose(handle);

    return result;
}
