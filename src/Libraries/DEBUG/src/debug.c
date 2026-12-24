// debug.c -- debug output, and checks of pointers and of the FPU's state

#include "common.h"

sDebugClass gDebugClass;

/*
================
DebugInit
================
*/
void DebugInit(void)
{
    sDebugClass *pDebugClass = &gDebugClass;

    pDebugClass->userMask = 0xDFFFFFFF;

    snDebugInit();
}

/*
================
DebugPrintf
================
*/
void DebugPrintf(u32 user, char *fmt, ...)
{
    sDebugClass *pDebugClass = &gDebugClass;
    va_list marker;
    char output[4096];

    if (!(pDebugClass->userMask & user)) {
        return;
    }

    va_start(marker, fmt);
    vsprintf(output, fmt, marker);

    printf(output);
}

/*
================
DebugPuts
================
*/
void DebugPuts(u32 user, char *string)
{
    sDebugClass *pDebugClass = &gDebugClass;

    if (!(pDebugClass->userMask & user)) {
        return;
    }

    printf(string);
}

/*
================
DebugSetVisibleUsers
================
*/
void DebugSetVisibleUsers(u32 userMask)
{
    sDebugClass *pDebugClass = &gDebugClass;

    pDebugClass->userMask = 0xDFFFFFFF;
}

/*
================
DebugIsValidPtr
================
*/
bool DebugIsValidPtr(void *ptr)
{
    return !(ptr <= (void *) 0xFFFFF || ptr > (void *) 0x80FFFFF);
}

/*
================
DebugIsDebuggerPresent
================
*/
bool DebugIsDebuggerPresent(void)
{
    return false;
}

/*
================
DebugCheckFPUState
================
*/
bool DebugCheckFPUState(void)
{
    static unsigned int SI = 64;
    static unsigned int SD = 32;
    static unsigned int SO = 16;
    static unsigned int SU = 8;
    register unsigned int fpuState;

    asm("cfc1 %0, $31" : "=r" (fpuState));

    if (fpuState & (SI | SD | SO | SU)) {
        if (fpuState & SI) {
            printf("FPU Status : SI flag detected - Invalid Operation\n");
        }
        if (fpuState & SD) {
            printf("FPU Status : SD flag detected - Division by Zero\n");
        }
        if (fpuState & SO) {
            printf("FPU Status : SO flag detected - Overflow\n");
        }
        if (fpuState & SU) {
            printf("FPU Status : SU flag detected - Underflow\n");
        }
        fpuState &= ~(SI | SD | SO | SU);
        asm("ctc1 %0, $31" : : "r" (fpuState));

        return false;
    }

    return true;
}
