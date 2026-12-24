// memfrag.c -- pools of small memory blocks of one size, cut from blocks of the heap

#include "common.h"

static sMemFragBlock *MemFragBlockCreate(sMemFragPool *pPool);
static void MemFragBlockDelete(sMemFragPool *pPool, sMemFragBlock *pBlock);

char *pMemFragPoolTypeStringG = "Fragment Pool";
char *pMemFragBlockTypeStringG = "Fragment Block";

/*
================
MemFragPoolCreate
================
*/
bool MemFragPoolCreate(sMemFragPool **ppPool, u32 fragsPerBlock, u32 maxFrags, u32 fragSize, u32 flags)
{
    sMemFragPool *pPool;

    UASSERT(122, ppPool != NULL);

    UASSERT(125, (*ppPool) == NULL);

    UASSERT(128, fragSize != 0);

    UASSERT(131, (maxFrags == 0) || (fragsPerBlock <= maxFrags));

    UASSERT(135, (maxFrags == 0) || ((maxFrags % fragsPerBlock) == 0));

    fragSize = (fragSize + 15) & 0xFFFFFFF0;

    if (!MemDEBUGBlockAllocLo((memHandle *) ppPool, 32, __FILE__, 143)) {
        return false;
    }

    pPool = *ppPool;

    pPool->pTypeString = pMemFragPoolTypeStringG;

    pPool->flags = flags;

    pPool->maxFrags = maxFrags;
    pPool->fragSize = fragSize;
    pPool->fragsUsed = 0;
    pPool->fragsPerBlock = fragsPerBlock;

    pPool->pFirstBlock = NULL;

    pPool->blocksUsed = 0;

    if (flags & 1) {
        if (!MemFragBlockCreate(pPool)) {
            return false;
        }
    }

    return true;
}

/*
================
MemFragPoolDelete
================
*/
void MemFragPoolDelete(sMemFragPool **ppPool)
{
    sMemClass *pMemVars = &gMemVar;

    UASSERT(211, ppPool != NULL);

    UASSERT(214, (*ppPool) != NULL);

    UASSERT(218, (*ppPool)->pTypeString == MEMFRAG_POOL_TYPE_STRING);
    {
        sMemFragPool *pPool;

        pPool = *ppPool;

        while (pPool->pFirstBlock) {
            MemFragBlockDelete(pPool, pPool->pFirstBlock);
        }

        if (pMemVars->flags & 0x200000) {
            MemDEBUGBlockSet32(pPool, 522133279, 32, __FILE__, 236);
        }

        MemDEBUGBlockFree((memHandle *) ppPool, __FILE__, 241);
    }
}

/*
================
MemFragBlockCreate
================
*/
static sMemFragBlock *MemFragBlockCreate(sMemFragPool *pPool)
{
    sMemFragBlock *pBlock = NULL;

    UASSERT(278, pPool != NULL);

    UASSERT(282, pPool->pTypeString == MEMFRAG_POOL_TYPE_STRING);

    if (pPool->maxFrags && pPool->fragsUsed >= pPool->maxFrags) {
        MemListUsed();

        UASSERT(293, pPool->fragsUsed > pPool->maxFrags);

        return NULL;
    }

    if (!MemDEBUGBlockAllocLo((memHandle *) &pBlock, pPool->fragsPerBlock * pPool->fragSize + 32,
            "X:/Dev/Libraries/MEM/src/memfrag.c", 301)) {
        return NULL;
    }

    pBlock->pTypeString = pMemFragBlockTypeStringG;
    {
        sMemBlock *pMemFrag;
        sMemBlock *pMemBlock;

        pMemFrag = (sMemBlock *) (pBlock - 2);
        pMemBlock = (sMemBlock *) ((int) pPool - ((sizeof(sMemBlock) + 15) & ~15));

        pMemFrag->pFilename = pMemBlock->pFilename;
        pMemFrag->lineNum = pMemBlock->lineNum;
    }

    pBlock->fragsUsed = 0;
    pBlock->insertPoint = 0;

    pBlock->pFreeFrag = NULL;
    pBlock->pNextBlock = pPool->pFirstBlock;

    pBlock->freeFrags = pPool->fragsPerBlock;

    pPool->pFirstBlock = pBlock;

    pPool->blocksUsed++;

    return pBlock;
}

/*
================
MemFragBlockDelete
================
*/
static void MemFragBlockDelete(sMemFragPool *pPool, sMemFragBlock *pBlock)
{
    UASSERT(367, pPool != NULL);

    UASSERT(370, pBlock != NULL);

    UASSERT(374, pPool->pTypeString == MEMFRAG_POOL_TYPE_STRING);

    UASSERT(377, pBlock->pTypeString == MEMFRAG_BLOCK_TYPE_STRING);

    UASSERT(381, pBlock->fragsUsed == 0);
    {
        sMemFragBlock **ppBlock;

        ppBlock = &pPool->pFirstBlock;

        while (*ppBlock) {
            if (*ppBlock == pBlock) {
                *ppBlock = pBlock->pNextBlock;
                break;
            }

            ppBlock = &(*ppBlock)->pNextBlock;
        }

        UASSERT(404, pBlock != NULL);

        pPool->blocksUsed--;

        MemDEBUGBlockFree((memHandle *) &pBlock, "X:/Dev/Libraries/MEM/src/memfrag.c", 413);
    }
}

/*
================
MemFragCreate
================
*/
memFragHandle MemFragCreate(sMemFragPool *pPool)
{
    sMemClass *pMemVars = &gMemVar;

    UASSERT(449, pPool != NULL);

    UASSERT(453, pPool->pTypeString == MEMFRAG_POOL_TYPE_STRING);
    {
        sMemFragBlock *pBlock;

        pBlock = pPool->pFirstBlock;

        while (pBlock) {
            if (!pBlock->pFreeFrag) {
                if (pBlock->fragsUsed < pPool->fragsPerBlock) {
                    sMemFragFree *pFrag =
                            (sMemFragFree *) ((int) pBlock + ((sizeof(sMemFragBlock) + 15) & ~15) + pBlock->insertPoint * pPool->fragSize);

                    UASSERT(473, pBlock->insertPoint < pPool->fragsPerBlock);

                    if (pMemVars->flags & 0x100000) {
                        MemDEBUGBlockSet32(pFrag, 437918234, pPool->fragSize, "X:/Dev/Libraries/MEM/src/memfrag.c",
                                480);
                    }

                    pPool->fragsUsed++;
                    pBlock->freeFrags--;

                    pBlock->fragsUsed++;
                    pBlock->insertPoint++;

                    return pFrag;
                }
            } else {
                sMemFragFree *pFrag = pBlock->pFreeFrag;

                pBlock->pFreeFrag = pBlock->pFreeFrag->pNextFrag;

                if (pMemVars->flags & 0x100000) {
                    MemDEBUGBlockSet32(pFrag, 437918234, pPool->fragSize, "X:/Dev/Libraries/MEM/src/memfrag.c", 509);
                }

                pPool->fragsUsed++;
                pBlock->freeFrags--;

                pBlock->fragsUsed++;

                return pFrag;
            }

            pBlock = pBlock->pNextBlock;
        }

        pBlock = MemFragBlockCreate(pPool);

        if (pBlock) {
            sMemFragFree *pFrag = (sMemFragFree *) &pBlock[1].insertPoint;

            if (pMemVars->flags & 0x100000) {
                MemDEBUGBlockSet32(pFrag, 437918234, pPool->fragSize, "X:/Dev/Libraries/MEM/src/memfrag.c", 542);
            }

            pPool->fragsUsed++;

            pBlock->fragsUsed++;
            pBlock->insertPoint++;

            return pFrag;
        }

        return NULL;
    }
}

/*
================
MemFragDelete
================
*/
void MemFragDelete(sMemFragPool *pPool, memFragHandle fragHandle)
{
    sMemClass *pMemVars = &gMemVar;
    sMemFragFree *pFrag;

    pFrag = fragHandle;

    UASSERT(595, pPool != NULL);

    UASSERT(598, pFrag != NULL);

    UASSERT(602, pPool->pTypeString == MEMFRAG_POOL_TYPE_STRING);
    {
        u32 fragAddress;
        u32 blockSize;
        sMemFragBlock *pBlock;

        fragAddress = (u32) pFrag;
        blockSize = pPool->fragsPerBlock * pPool->fragSize + 32;

        pBlock = pPool->pFirstBlock;

        while (pBlock) {
            if (fragAddress >= pBlock && (int) pBlock + blockSize > fragAddress) {
                if (pMemVars->flags & 0x200000) {
                    MemDEBUGBlockSet32(pFrag, 522133279, pPool->fragSize, __FILE__, 624);
                }

                pPool->fragsUsed--;
                pBlock->freeFrags++;

                pBlock->fragsUsed--;

                if (pBlock->fragsUsed) {
                    pFrag->pNextFrag = pBlock->pFreeFrag;
                    pBlock->pFreeFrag = pFrag;
                } else {
                    if (!(pPool->flags & 1) || pPool->pFirstBlock->pNextBlock) {
                        MemFragBlockDelete(pPool, pBlock);
                    } else {
                        pBlock->pFreeFrag = NULL;
                        pBlock->insertPoint = 0;
                    }
                }

                break;
            }

            pBlock = pBlock->pNextBlock;
        }

        UASSERT(668, pBlock != NULL);
    }
}

/*
================
MemFragDEBUGValidate
================
*/
void MemFragDEBUGValidate(sMemFragPool *pPool)
{
    UASSERT(698, pPool != NULL);

    UASSERT(702, pPool->pTypeString == MEMFRAG_POOL_TYPE_STRING);

    UASSERT(706, (pPool->maxFrags == 0) || (pPool->fragsUsed <= pPool->maxFrags));
    {
        u32 fragCount;
        u32 blockCount;
        sMemFragBlock *pBlock;

        fragCount = 0;
        blockCount = 0;

        pBlock = pPool->pFirstBlock;

        while (pBlock) {
            u32 freeCount = 0;
            sMemFragFree *pFreeFrag;

            pFreeFrag = pBlock->pFreeFrag;

            UASSERT(725, pBlock->pTypeString == MEMFRAG_BLOCK_TYPE_STRING);

            fragCount += pBlock->fragsUsed;
            blockCount++;

            while (pFreeFrag) {
                UASSERT(736, freeCount <= pBlock->freeFrags);

                freeCount++;

                pFreeFrag = pFreeFrag->pNextFrag;
            }

            UASSERT(749, freeCount <= pBlock->freeFrags);

            pBlock = pBlock->pNextBlock;
        }

        UASSERT(759, pPool->fragsUsed == fragCount);

        UASSERT(763, pPool->blocksUsed == blockCount);
    }
}

/*
================
MemFragPoolDEBUGCreate
================
*/
bool MemFragPoolDEBUGCreate(sMemFragPool **ppPool, u32 fragsPerBlock, u32 maxFrags, u32 fragSize, u32 flags,
        char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVars;

    pMemVars = &gMemVar;

    retVal = MemFragPoolCreate(ppPool, fragsPerBlock, maxFrags, fragSize, flags);

    if (retVal) {
        sMemBlock *pMemBlock = (sMemBlock *) ((int) *ppPool - ((sizeof(sMemBlock) + 15) & ~15));

        pMemBlock->pFilename = pFilename;
        pMemBlock->lineNum = lineNum;
    }

    if (pMemVars->flags & 0x40000000) {
        MemDEBUGReport(retVal, "MemFragPoolAlloc", pFilename, lineNum);
    }

    return retVal;
}

/*
================
MemFragPoolDEBUGDelete
================
*/
void MemFragPoolDEBUGDelete(sMemFragPool **ppPool, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVars = &gMemVar;

    MemFragPoolDelete(ppPool);

    if (pMemVars->flags & 0x40000000) {
        MemDEBUGReport(true, "MemFragPoolFree", pFilename, lineNum);
    }
}

/*
================
MemFragDEBUGCreate
================
*/
memFragHandle MemFragDEBUGCreate(sMemFragPool *pPool, char *pFilename, u32 lineNum)
{
    memFragHandle retVal;
    sMemClass *pMemVars;

    pMemVars = &gMemVar;

    if ((pMemVars->flags & 0x4000000) && (pMemVars->flags & 0x1000000)) {
        MemFragDEBUGValidate(pPool);
    }

    retVal = MemFragCreate(pPool);

    if (pMemVars->flags & 0x40000000) {
        if (retVal) {
            MemDEBUGReport(true, "MemFragAlloc", pFilename, lineNum);
        } else {
            MemDEBUGReport(false, "MemFragAlloc", pFilename, lineNum);
        }
    }

    if ((pMemVars->flags & 0x8000000) && (pMemVars->flags & 0x1000000)) {
        MemFragDEBUGValidate(pPool);
    }

    return retVal;
}

/*
================
MemFragDEBUGDelete
================
*/
void MemFragDEBUGDelete(sMemFragPool *pPool, memFragHandle fragHandle, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVars = &gMemVar;

    if ((pMemVars->flags & 0x4000000) && (pMemVars->flags & 0x2000000)) {
        MemFragDEBUGValidate(pPool);
    }

    MemFragDelete(pPool, fragHandle);

    if (pMemVars->flags & 0x40000000) {
        MemDEBUGReport(true, "MemFragFree", pFilename, lineNum);
    }

    if ((pMemVars->flags & 0x8000000) && (pMemVars->flags & 0x2000000)) {
        MemFragDEBUGValidate(pPool);
    }
}
