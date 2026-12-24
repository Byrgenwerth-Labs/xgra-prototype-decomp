// MemGetLargestFree.c -- open. It belongs in Libraries/MEM/src/mem.c
//
// Differs: 6 of 112 instructions, in the return: the original computes minSlack + 48 first and then loads largest; here the 48 is subtracted from largest first.
// Tried: casts of the sum to int, u32 and char *; -(a + 48) + largest; largest + -(...); a comma expression; largest -= ... (two instructions more).

#include "common.h"

/*
================
MemGetLargestFree
================
*/
u32 MemGetLargestFree(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(3078, pContext != NULL);

    UASSERT(3081, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(3084, pContext->pPool != NULL);

    UASSERT(3087, pContext->size != 0);
    {
        u32 largest;
        sMemFreeBlock *pFree;
        sMemFreeBlock *pFooter;

        largest = 0;

        pFree = pContext->pHeader->pNextFree;
        pFooter = pContext->pHeader;

        do {
            if (pFree->size > largest) {
                largest = pFree->size;
            }

            pFree = pFree->pNextFree;
        } while (pFree != pFooter);

        return largest - (pMemVar->minSlack + 48);
    }
}
