// pcfile_ps2.c -- files on the PC that the PlayStation is connected to

#include "common.h"

/*
================
PCFileInit
================
*/
s32 PCFileInit(void)
{
    return 0;
}

/*
================
PCFileCreate
================
*/
s32 PCFileCreate(char *name)
{
    char filename[128];
    s32 handle;
    char *ptr;

    UASSERT(85, strchr(name,':')==NULL && strchr(name,'/')==NULL);
    UASSERT(86, strlen(name) < 120);

    strcpy(filename, "host0:");
    strcat(filename, name);

    ptr = filename;
    // RULE-EXCEPTION: R25, the original has no prototype of strchr here, so its result is an int
    while ((ptr = (char *) (int) strchr(ptr, '\\')) != NULL) {
        *ptr = '/';
    }

    handle = sceOpen(filename, 0x203);

    if (handle < 0) {
        return -1;
    }
    return handle;
}

/*
================
PCFileOpen
================
*/
s32 PCFileOpen(char *name, u32 mode)
{
    s32 handle;
    int flags;
    char filename[128];
    char *ptr;
    char ch;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    UASSERT(114, strchr(name,':')==NULL && strchr(name,'/')==NULL);
    UASSERT(115, strlen(name) < 120);

    strcpy(filename, "host0:");

    strcat(filename, name);

    ptr = filename;
    // RULE-EXCEPTION: R25, the original has no prototype of strchr here, so its result is an int
    while ((ptr = (char *) (int) strchr(ptr, '\\')) != NULL) {
        *ptr = '/';
    }
    switch (mode) {
    case 1:
        flags = 1;
        break;
    case 2:
        flags = 2;
        break;
    case 3:
        flags = 3;
        break;
    default:
        UASSERTTEXT(138, 0, "unknown file mode");
        flags = 0;
        break;
    }

    handle = sceOpen(filename, flags);

    if (handle < 0) {
        return -1;
    }
    return handle;
}

/*
================
PCFileClose
================
*/
s32 PCFileClose(s32 file)
{
    if (file >= 0) {
        return sceClose(file);
    }
    return -1;
}

/*
================
PCFileWrite
================
*/
s32 PCFileWrite(s32 file, char *pData, u32 count)
{
    int result;

    if (file >= 0) {
        result = sceWrite(file, pData, count);
        if (result > 0) {
            return result;
        }
    }
    return 0;
}

/*
================
PCFileRead
================
*/
s32 PCFileRead(s32 file, char *pBuffer, u32 count)
{
    int result;

    if (file >= 0) {
        result = sceRead(file, pBuffer, count);
        if (result > 0) {
            return result;
        }
    }
    return 0;
}

/*
================
PCFileSize
================
*/
s32 PCFileSize(s32 file)
{
    int size;
    int now;

    if (file >= 0) {
        now = sceLseek(file, 0, 1);
        size = sceLseek(file, 0, 2);
        now = sceLseek(file, now, 0);
        return size;
    }

    return -1;
}

/*
================
PCFileSeek
================
*/
s32 PCFileSeek(s32 file, s32 offset, u32 from)
{
    switch (from) {
    case 1:
        from = 1;
        break;
    case 2:
        from = 2;
        break;
    case 0:
        from = 0;
        break;
    }

    if (file >= 0) {
        return sceLseek(file, offset, from);
    }
    return -1;
}

/*
================
PCFileTell
================
*/
s32 PCFileTell(s32 file)
{
    if (file >= 0) {
        return sceLseek(file, 0, 1);
    }
    return -1;
}
