// uassert_ps2.c -- prints failed asserts and warnings

#include "common.h"

sUAssertClass gUAssertVar;

/*
================
UAssert
================
*/
int UAssert(char *pExpression, char *pFilename, unsigned int lineNum)
{
    printf("\n\nASSERT failed\n\nExpression: %s\n\nFile: %s, Line: %u\n\n", pExpression, pFilename, lineNum);

    return 1;
}

/*
================
UAssertText
================
*/
int UAssertText(char *pExpression, char *pText, char *pFilename, unsigned int lineNum)
{
    printf("\n\n%s\n\nExpression: %s\n\nFile: %s, Line: %u\n\n", pText, pExpression, pFilename, lineNum);

    return 1;
}

/*
================
UWarningMsg
================
*/
void UWarningMsg(char *pMessage, char *pFilename, unsigned int lineNum)
{
    printf("WARNING - %s, File: %s, Line: %u\n", pMessage, pFilename, lineNum);
}
