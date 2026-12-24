// mem.c -- the memory manager: contexts with a heap each, allocation from either end, and its debug checks and reports

#include "common.h"

static bool MemOutOfMemory(void);
static void MemDEBUGCheckSlack(sMemBlock *pBlock);
static void MemDEBUGValidate(void);
static bool MemDEBUGCheckBlock(sMemBlock *pBlock);
static sMemBlock *MemDEBUGGetBlock(void *pPointer);
static bool MemDEBUGCheckBlockPtr(sMemBlock *pBlock, void *pPointer);
static u16 MemDEBUGCalcCRC(u8 *pBuffer, u32 size);

char *gpMemTypeString = "Memory Block";
char *gpMemContextTypeString = "Memory Context";
sMemClass gMemVar;

/*
================
MemBlockInit
================
*/
void MemBlockInit(u32 addr, u32 size)
{
    sMemClass *pMemVar = &gMemVar;

    pMemVar->pContext = MemDEBUGBlockContextCreate(addr, size, "X:/Dev/Libraries/MEM/src/mem.c", 145);

    pMemVar->flags = 0;
    pMemVar->minSlack = 16;
    pMemVar->pReportFunc = NULL;
}

/*
================
MemBlockContextCreate
================
*/
sMemContext *MemBlockContextCreate(u32 addr, u32 size)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;
    sMemFreeBlock *pSentinel;

    UASSERT(189, MEM_ALIGNED(addr));

    UASSERT(192, MEM_ALIGNED(size));

    UASSERT(195, size != 0);

    UASSERT(198, size >= MEM_POOL_MIN_SIZE);

    if (pMemVar->flags & 8) {
        MemBlockSet32((memHandle) addr, 0xC7C7C7C7, size);
    } else {
        if (pMemVar->flags & 2) {
            MemBlockSet32((memHandle) addr, 0xFFFFFFFF, size);
        }
    }

    pContext = (sMemContext *) addr;
    pSentinel = (sMemFreeBlock *) &pContext[1].pPool;

    addr += 80;
    size -= 80;

    pContext->pPool = (void *) addr;
    pContext->size = size;
    pContext->numFree = 1;
    pContext->numUsed = 0;
    pContext->memUsed = 0;
    pContext->memFree = size;

    pContext->memFreeLowest = size;
    pContext->memSlack = 0;

    pContext->pHeader = pSentinel;
    pContext->pCurrent = pContext->pPool;

    pContext->pHeader->type = MEM_BLOCK_TYPE_SENTINEL;
    pContext->pHeader->pPrev = (struct _sMemBlock *) pContext->pCurrent;
    pContext->pHeader->pNext = (struct _sMemBlock *) pContext->pCurrent;
    pContext->pHeader->size = 0;
    pContext->pHeader->pPrevFree = pContext->pCurrent;
    pContext->pHeader->pNextFree = pContext->pCurrent;

    pContext->pCurrent->type = MEM_BLOCK_TYPE_FREE;
    pContext->pCurrent->pPrev = (struct _sMemBlock *) pContext->pHeader;
    pContext->pCurrent->pNext = (struct _sMemBlock *) pContext->pHeader;
    pContext->pCurrent->size = pContext->size;
    pContext->pCurrent->pPrevFree = pContext->pHeader;
    pContext->pCurrent->pNextFree = pContext->pHeader;

    pContext->pTypeString = gpMemContextTypeString;
    pContext->pHeader->pTypeString = gpMemTypeString;
    pContext->pCurrent->pTypeString = gpMemTypeString;

    pMemVar->numContexts++;

    pContext->pCurrent = pContext->pHeader;

    return pContext;
}

/*
================
MemBlockContextDelete
================
*/
void MemBlockContextDelete(sMemContext *pMemContext)
{
    sMemClass *pMemVar = &gMemVar;

    UASSERT(297, pMemContext != NULL);

    UASSERT(300, pMemContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    pMemContext->pTypeString = NULL;

    if (pMemVar->pContext == pMemContext) {
        pMemVar->pContext = NULL;
    }

    if (pMemVar->flags & 2) {
        MemBlockSet32(pMemContext, 0xFFFFFFFF, pMemContext->size + 80);
    }

    pMemVar->numContexts--;
}

/*
================
MemBlockContextSet
================
*/
sMemContext *MemBlockContextSet(sMemContext *pMemContext)
{
    sMemContext *pOldContext;
    sMemClass *pMemVar;

    pMemVar = &gMemVar;

    UASSERT(354, pMemContext != NULL);

    UASSERT(357, pMemContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    pOldContext = MemDEBUGBlockContextGet("X:/Dev/Libraries/MEM/src/mem.c", 360);
    pMemVar->pContext = pMemContext;

    return pOldContext;
}

/*
================
MemBlockContextGet
================
*/
sMemContext *MemBlockContextGet(void)
{
    sMemClass *pMemVar = &gMemVar;

    UASSERT(393, pMemVar->pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    return pMemVar->pContext;
}

/*
================
MemBlockAllocLo
================
*/
bool MemBlockAllocLo(memHandle *pHandle, u32 size)
{
    u32 headerSize = 48;
    u32 wantedSize;
    memHandle handle;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(445, pContext != NULL);

    UASSERT(448, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(451, pHandle != NULL);

    UASSERT(454, (*pHandle) == NULL);

    UASSERT(457, pContext->pPool != NULL);

    UASSERT(460, size != 0);

    size = (size + 15) & 0xFFFFFFF0;

    wantedSize = (size + headerSize + pMemVar->minSlack + 15) & 0xFFFFFFF0;

    wantedSize = ((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 > wantedSize
            ? ((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 : wantedSize;

    UASSERT(483, wantedSize <= pContext->size);
    {
        u32 slackSize;
        sMemBlock *pUsed;
        sMemFreeBlock *pFree;
        sMemFreeBlock *pFooter;

        pFree = pContext->pHeader->pNextFree;
        pFooter = pContext->pHeader;

        while (pFree->size < wantedSize) {
            pFree = pFree->pNextFree;

            if (pFree == pFooter) {
                return MemOutOfMemory();
            }

            UASSERT(516, pFree->type != MEM_BLOCK_TYPE_USED);

            UASSERT(519, pFree >= (sMemFreeBlock *)((u32)pContext + MEM_SIZE_CONTEXT));
            UASSERT(520, pFree < (sMemFreeBlock *)((u32)pContext->pPool + pContext->size));
        }

        if (wantedSize + (64 + ((pMemVar->minSlack + 15) & ~15)) > pFree->size) {
            pUsed = (sMemBlock *) pFree;

            pUsed->type = MEM_BLOCK_TYPE_USED;

            UASSERT(535, pFree->pNextFree->type != MEM_BLOCK_TYPE_USED);
            UASSERT(536, pFree->pPrevFree->type != MEM_BLOCK_TYPE_USED);

            pFree->pPrevFree->pNextFree = pFree->pNextFree;
            pFree->pNextFree->pPrevFree = pFree->pPrevFree;

            pContext->pCurrent = pFree->pNextFree;

            slackSize = pFree->size - wantedSize > pMemVar->minSlack ? pFree->size - wantedSize : pMemVar->minSlack;

            pContext->numFree--;
        } else {
            sMemFreeBlock *pNewFree = (sMemFreeBlock *) ((int) pFree + wantedSize);

            pUsed = (sMemBlock *) pFree;

            UASSERT(565, pFree->pPrevFree->type != MEM_BLOCK_TYPE_USED);
            UASSERT(566, pFree->pNextFree->type != MEM_BLOCK_TYPE_USED);

            pNewFree->pPrevFree = pFree->pPrevFree;
            pNewFree->pNextFree = pFree->pNextFree;

            pFree->pNextFree->pPrevFree = pNewFree;
            pFree->pPrevFree->pNextFree = pNewFree;

            pNewFree->pPrev = pUsed;
            pNewFree->pNext = pUsed->pNext;

            pUsed->pNext->pPrev = (struct _sMemBlock *) pNewFree;
            pUsed->pNext = (struct _sMemBlock *) pNewFree;

            pNewFree->size = pFree->size - wantedSize;
            pUsed->size = wantedSize;

            pUsed->type = MEM_BLOCK_TYPE_USED;
            pNewFree->type = MEM_BLOCK_TYPE_FREE;

            pNewFree->pTypeString = gpMemTypeString;

            slackSize = pMemVar->minSlack;

            pContext->pCurrent = pNewFree;
        }

        handle = (memHandle) ((int) pUsed + headerSize);

        pContext->numUsed++;

        pUsed->pFilename = NULL;
        pUsed->lineNum = 0;
        pUsed->slackSize = slackSize;
        pUsed->locked = 0;
        pUsed->crc = 0;

        if (pMemVar->flags & 1) {
            MemBlockSet32(handle, 0xADADADAD, size);
        }

        if (pMemVar->flags & 4) {
            if (slackSize) {
                MemBlockSet32((memHandle) ((int) handle + size), 0xABABABAB, slackSize);
            }
        }

        pContext->memSlack += slackSize;

        pContext->memUsed += pUsed->size;
        pContext->memFree -= pUsed->size;

        if (pContext->memFree < pContext->memFreeLowest) {
            pContext->memFreeLowest = pContext->memFree;
        }
    }

    *pHandle = handle;

    return true;
}

/*
================
MemBlockAllocLoAlign
================
*/
bool MemBlockAllocLoAlign(memHandle *pHandle, u32 size, u32 alignment)
{
    memHandle handle;
    memHandle alignedHandle;

    UASSERT(711, MEM_ALIGNED(alignment));

    size = (size + (alignment - 1)) & ~(alignment - 1);

    size += alignment;

    if (!MemBlockAllocLo(pHandle, size)) {
        return false;
    }

    handle = *pHandle;
    alignedHandle = (memHandle) (((int) handle + (alignment - 1)) & ~(alignment - 1));

    if (alignedHandle != handle) {
        MemDEBUGBlockCompress(pHandle, (int) alignedHandle - (int) handle, "X:/Dev/Libraries/MEM/src/mem.c", 733);

        UASSERT(737, MEM_ALIGNED_VALUE((*pHandle), alignment));
    }

    return true;
}

/*
================
MemBlockAllocHi
================
*/
bool MemBlockAllocHi(memHandle *pHandle, u32 size)
{
    u32 headerSize = 48;
    u32 wantedSize;
    memHandle handle;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(792, pContext != NULL);

    UASSERT(795, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(798, pHandle != NULL);

    UASSERT(801, (*pHandle) == NULL);

    UASSERT(804, pContext->pPool != NULL);

    UASSERT(807, size != 0);

    size = (size + 15) & 0xFFFFFFF0;

    wantedSize = (size + headerSize + pMemVar->minSlack + 15) & 0xFFFFFFF0;

    wantedSize = ((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 > wantedSize
            ? ((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 : wantedSize;

    UASSERT(830, wantedSize <= pContext->size);
    {
        u32 slackSize;
        sMemBlock *pUsed;
        sMemFreeBlock *pFree;
        sMemFreeBlock *pFooter;

        pFree = pContext->pHeader->pPrevFree;
        pFooter = pContext->pHeader;

        while (pFree->size < wantedSize) {
            pFree = pFree->pPrevFree;

            if (pFree == pFooter) {
                return MemOutOfMemory();
            }

            UASSERT(859, pFree >= (sMemFreeBlock *)((u32)pContext + MEM_SIZE_CONTEXT));
            UASSERT(860, pFree < (sMemFreeBlock *)((u32)pContext->pPool + pContext->size));
        }

        if (wantedSize + (64 + ((pMemVar->minSlack + 15) & ~15)) > pFree->size) {
            pUsed = (sMemBlock *) pFree;

            pUsed->type = MEM_BLOCK_TYPE_USED;

            UASSERT(875, pFree->pNextFree->type != MEM_BLOCK_TYPE_USED);
            UASSERT(876, pFree->pPrevFree->type != MEM_BLOCK_TYPE_USED);

            pFree->pPrevFree->pNextFree = pFree->pNextFree;
            pFree->pNextFree->pPrevFree = pFree->pPrevFree;

            pContext->pCurrent = pFree->pNextFree;

            slackSize = pFree->size - wantedSize > pMemVar->minSlack ? pFree->size - wantedSize : pMemVar->minSlack;

            pContext->numFree--;
        } else {
            sMemFreeBlock *pNewFree = pFree;

            pFree = (sMemFreeBlock *) ((int) pFree + pFree->size - wantedSize);
            pUsed = (sMemBlock *) pFree;

            pUsed->size = wantedSize;
            pNewFree->size -= wantedSize;

            pUsed->type = MEM_BLOCK_TYPE_USED;
            pNewFree->type = MEM_BLOCK_TYPE_FREE;

            pUsed->pNext = pNewFree->pNext;
            pUsed->pPrev = (struct _sMemBlock *) pNewFree;
            pNewFree->pNext->pPrev = pUsed;
            pNewFree->pNext = pUsed;

            pUsed->pTypeString = gpMemTypeString;

            slackSize = pMemVar->minSlack;

            pContext->pCurrent = pNewFree;
        }

        handle = (memHandle) ((int) pUsed + headerSize);

        pContext->numUsed++;

        pUsed->pFilename = NULL;
        pUsed->lineNum = 0;
        pUsed->slackSize = slackSize;
        pUsed->locked = 0;
        pUsed->crc = 0;

        if (pMemVar->flags & 1) {
            MemBlockSet32(handle, 0xADADADAD, size);
        }

        if (pMemVar->flags & 4) {
            if (slackSize) {
                MemBlockSet32((memHandle) ((int) handle + size), 0xABABABAB, slackSize);
            }
        }

        pContext->memSlack += slackSize;

        pContext->memUsed += pUsed->size;
        pContext->memFree -= pUsed->size;

        if (pContext->memFree < pContext->memFreeLowest) {
            pContext->memFreeLowest = pContext->memFree;
        }
    }

    *pHandle = handle;

    return true;
}

/*
================
MemBlockAllocHiAlign
================
*/
bool MemBlockAllocHiAlign(memHandle *pHandle, u32 size, u32 alignment)
{
    memHandle handle;
    memHandle alignedHandle;

    UASSERT(1029, MEM_ALIGNED(alignment));

    size = (size + (alignment - 1)) & ~(alignment - 1);

    size += alignment;

    if (!MemBlockAllocHi(pHandle, size)) {
        return false;
    }

    handle = *pHandle;
    alignedHandle = (memHandle) (((int) handle + (alignment - 1)) & ~(alignment - 1));

    if (alignedHandle != handle) {
        MemDEBUGBlockCompress(pHandle, (int) alignedHandle - (int) handle, "X:/Dev/Libraries/MEM/src/mem.c", 1051);

        UASSERT(1055, MEM_ALIGNED_VALUE((*pHandle), alignment));
    }

    return true;
}

/*
================
MemBlockFree
================
*/
void MemBlockFree(memHandle *pHandle)
{
    memHandle handle;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(1097, pContext != NULL);

    UASSERT(1100, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(1103, pHandle != NULL);

    UASSERT(1106, (*pHandle) != NULL);

    UASSERT(1109, pContext->pPool != NULL);

    handle = *pHandle;
    {
        sMemBlock *pUsed;
        sMemFreeBlock *pFree;

        pUsed = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(1123, MemDEBUGCheckBlock(pUsed) == TRUE);

        UASSERT(1126, pUsed->locked != MEM_DEBUG_BLOCK_LOCKED);

        UASSERT(1133, pUsed->pTypeString == MEM_TYPE_STRING);

        if (pMemVar->flags & 0x20) {
            MemDEBUGCheckSlack(pUsed);
        }

        pContext->memSlack -= pUsed->slackSize;

        pContext->memUsed -= pUsed->size;
        pContext->memFree += pUsed->size;

        UASSERT(1153, pContext->memUsed <= pContext->size);

        UASSERT(1156, pContext->memFree <= pContext->size);

        if (pUsed->pPrev->type == MEM_BLOCK_TYPE_FREE) {
            if (pUsed->pNext->type == MEM_BLOCK_TYPE_FREE) {
                sMemFreeBlock *pNext = (sMemFreeBlock *) pUsed->pNext;

                pFree = (sMemFreeBlock *) pUsed->pPrev;

                pFree->pNext = pNext->pNext;
                pNext->pNext->pPrev = (struct _sMemBlock *) pFree;

                UASSERT(1181, pNext->pNextFree->type != MEM_BLOCK_TYPE_USED);
                pFree->pNextFree = pNext->pNextFree;
                pNext->pNextFree->pPrevFree = pFree;

                pFree->size = pFree->size + pUsed->size + pNext->size;

                pContext->numFree--;

                pContext->pCurrent = pFree;
            } else {
                sMemBlock *pNext = pUsed->pNext;

                pFree = (sMemFreeBlock *) pUsed->pPrev;

                pFree->pNext = pNext;
                pNext->pPrev = (struct _sMemBlock *) pFree;

                pFree->size += pUsed->size;
            }
        } else {
            if (pUsed->pNext->type == MEM_BLOCK_TYPE_FREE) {
                sMemFreeBlock *pNext = (sMemFreeBlock *) pUsed->pNext;

                pFree = (sMemFreeBlock *) pUsed;

                pFree->pNext = pNext->pNext;
                pNext->pNext->pPrev = (struct _sMemBlock *) pFree;

                UASSERT(1254, pNext->pNextFree->type != MEM_BLOCK_TYPE_USED);
                pFree->pNextFree = pNext->pNextFree;
                pFree->pPrevFree = pNext->pPrevFree;
                pNext->pPrevFree->pNextFree = pFree;
                pNext->pNextFree->pPrevFree = pFree;

                pFree->size += pNext->size;

                pContext->pCurrent = pFree;
            } else {
                sMemFreeBlock *pPrev = (sMemFreeBlock *) pUsed->pPrev;
                sMemFreeBlock *pNext = (sMemFreeBlock *) pUsed->pNext;

                pFree = (sMemFreeBlock *) pUsed;

                while (pPrev->type == MEM_BLOCK_TYPE_USED) {
                    pPrev = (sMemFreeBlock *) pPrev->pPrev;
                }

                UASSERT(1300, pPrev->type != MEM_BLOCK_TYPE_USED);

                while (pNext->type == MEM_BLOCK_TYPE_USED) {
                    pNext = (sMemFreeBlock *) pNext->pNext;
                }

                UASSERT(1308, pNext->type != MEM_BLOCK_TYPE_USED);

                pFree->pNextFree = pNext;
                pFree->pPrevFree = pPrev;
                pPrev->pNextFree = pFree;
                pNext->pPrevFree = pFree;

                pContext->numFree++;
            }
        }

        pFree->type = MEM_BLOCK_TYPE_FREE;

        if (pMemVar->flags & 2) {
            MemBlockSet32(&pFree[1].type, 0xFFFFFFFF, pFree->size - 32);
        }

        pContext->numUsed--;
    }

    *pHandle = NULL;
}

/*
================
MemBlockGrow
================
*/
bool MemBlockGrow(memHandle *pHandle, u32 size)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(1385, pContext != NULL);

    UASSERT(1388, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(1391, pHandle != NULL);

    UASSERT(1394, (*pHandle) != NULL);

    UASSERT(1397, pContext->pPool != NULL);

    UASSERT(1400, size != 0);
    {
        u32 wantedSize;
        u32 headerSize;
        memHandle handle;
        sMemBlock *pBlock;

        headerSize = 48;

        handle = *pHandle;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(1414, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(1417, pBlock->locked != MEM_DEBUG_BLOCK_LOCKED);

        size = (size + 15) & 0xFFFFFFF0;

        wantedSize = (size + headerSize + pMemVar->minSlack + 15) & 0xFFFFFFF0;

        if (wantedSize <= pBlock->size) {
            u32 newSlack = pBlock->size - wantedSize + pMemVar->minSlack;
            u32 slackReduction = pBlock->slackSize - newSlack;

            pContext->memSlack -= slackReduction;

            if (pMemVar->flags & 1) {
                if (slackReduction) {
                    MemBlockSet32(pBlock->size - pBlock->slackSize + (int) pBlock, 0xADADADAD, slackReduction);
                }
            }

            pBlock->slackSize = newSlack;

            if (pMemVar->flags & 4) {
                if (pBlock->slackSize) {
                    MemBlockSet32(pBlock->size - pBlock->slackSize + (int) pBlock, 0xABABABAB, pBlock->slackSize);
                }
            }

            return true;
        }
        {
            u32 growth;

            growth = wantedSize - pBlock->size;
            {
                sMemFreeBlock *pFree;

                pFree = (sMemFreeBlock *) pBlock->pNext;

                if (pFree->type == MEM_BLOCK_TYPE_FREE) {
                    u32 overflow = wantedSize - pBlock->size;

                    if (overflow <= pFree->size) {
                        if (overflow + (64 + ((pMemVar->minSlack + 15) & ~15)) <= pFree->size) {
                            u32 freeSize = pFree->size - overflow;
                            sMemBlock *pBlockNN;
                            sMemFreeBlock *pNewFree;
                            sMemFreeBlock *pNextFree;
                            sMemFreeBlock *pPrevFree;

                            pBlockNN = pBlock->pNext->pNext;

                            pNextFree = pFree->pNextFree;
                            pPrevFree = pFree->pPrevFree;

                            pContext->memSlack -= pBlock->slackSize - pMemVar->minSlack;

                            pBlock->slackSize = pMemVar->minSlack;

                            pNewFree = (sMemFreeBlock *) ((int) pBlock + wantedSize);

                            pNewFree->pTypeString = gpMemTypeString;

                            pNewFree->pNext = pBlockNN;
                            pNewFree->pPrev = pBlock;

                            pNewFree->type = MEM_BLOCK_TYPE_FREE;
                            pNewFree->size = freeSize;

                            pNewFree->pNext->pPrev = (struct _sMemBlock *) pNewFree;
                            pNewFree->pPrev->pNext = (struct _sMemBlock *) pNewFree;

                            UASSERT(1552, pNextFree->type != MEM_BLOCK_TYPE_USED);
                            pNewFree->pPrevFree = pPrevFree;
                            pNewFree->pNextFree = pNextFree;

                            pPrevFree->pNextFree = pNewFree;
                            pNextFree->pPrevFree = pNewFree;

                            pBlock->size = wantedSize;

                            if (pContext->pCurrent == pFree) {
                                pContext->pCurrent = pNewFree;
                            }

                            pContext->memUsed += growth;
                            pContext->memFree -= growth;

                            if (pContext->memFree < pContext->memFreeLowest) {
                                pContext->memFreeLowest = pContext->memFree;
                            }
                        } else {
                            sMemFreeBlock *pNextFree = pFree->pNextFree;

                            UASSERT(1585, pFree->pNextFree->type != MEM_BLOCK_TYPE_USED);
                            pFree->pPrevFree->pNextFree = pFree->pNextFree;
                            pFree->pNextFree->pPrevFree = pFree->pPrevFree;

                            pBlock->size = wantedSize + (pFree->size - overflow);

                            pBlock->pNext = pFree->pNext;
                            pBlock->pNext->pPrev = pBlock;

                            pContext->memSlack += pFree->size - overflow;

                            pBlock->slackSize += pFree->size - overflow;

                            if (pContext->pCurrent == pFree) {
                                pContext->pCurrent = pNextFree;
                            }

                            pContext->numFree--;

                            pContext->memUsed += pFree->size;
                            pContext->memFree -= pFree->size;

                            if (pContext->memFree < pContext->memFreeLowest) {
                                pContext->memFreeLowest = pContext->memFree;
                            }
                        }

                        if (pMemVar->flags & 1) {
                            MemBlockSet32((memHandle) ((int) pBlock + pBlock->size - pBlock->slackSize - growth),
                                    0xADADADAD, growth);
                        }

                        if (pMemVar->flags & 4) {
                            if (pBlock->slackSize) {
                                MemBlockSet32((memHandle) ((int) pBlock + pBlock->size - pBlock->slackSize), 0xABABABAB,
                                        pBlock->slackSize);
                            }
                        }

                        return true;
                    }
                }
            }
            {
                memHandle newHandle;
                bool retVal;

                newHandle = NULL;

                retVal = MemDEBUGBlockAllocLo(&newHandle, size, "X:/Dev/Libraries/MEM/src/mem.c", 1666);
                if (retVal != true) {
                    return retVal;
                }

                MemBlockCopy32(newHandle, handle, pBlock->size - headerSize - pBlock->slackSize);

                MemDEBUGBlockFree(&handle, "X:/Dev/Libraries/MEM/src/mem.c", 1684);

                *pHandle = newHandle;

                return true;
            }
        }
    }
}

/*
================
MemBlockShrink
================
*/
void MemBlockShrink(memHandle *pHandle, u32 size)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(1734, pContext != NULL);

    UASSERT(1737, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(1740, pHandle != NULL);

    UASSERT(1743, (*pHandle) != NULL);

    UASSERT(1746, pContext->pPool != NULL);

    UASSERT(1749, size != 0);
    {
        u32 shrinkage;
        u32 headerSize;
        u32 wantedSize;
        memHandle handle;
        sMemBlock *pBlock;

        headerSize = 48;

        handle = *pHandle;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(1764, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(1767, pBlock->locked != MEM_DEBUG_BLOCK_LOCKED);

        size = (size + 15) & 0xFFFFFFF0;

        wantedSize = (size + headerSize + pMemVar->minSlack + 15) & 0xFFFFFFF0;

        shrinkage = pBlock->size - wantedSize;

        pContext->memUsed -= shrinkage;
        pContext->memFree += shrinkage;
        {
            sMemFreeBlock *pNext;

            pNext = (sMemFreeBlock *) pBlock->pNext;

            if (pNext->type == MEM_BLOCK_TYPE_FREE) {
                sMemFreeBlock *pNewFree = (sMemFreeBlock *) ((int) pBlock + wantedSize);

                pNewFree->pTypeString = gpMemTypeString;

                UASSERT(1825, pNext->pNextFree->type != MEM_BLOCK_TYPE_USED);

                pNewFree->type = MEM_BLOCK_TYPE_FREE;
                pNewFree->size = pNext->size + pBlock->size - wantedSize;
                pNewFree->pPrev = pNext->pPrev;
                pNewFree->pNext = pNext->pNext;
                pNewFree->pPrevFree = pNext->pPrevFree;
                pNewFree->pNextFree = pNext->pNextFree;

                pNewFree->pNext->pPrev = (struct _sMemBlock *) pNewFree;
                pNewFree->pPrev->pNext = (struct _sMemBlock *) pNewFree;
                pNewFree->pNextFree->pPrevFree = pNewFree;
                pNewFree->pPrevFree->pNextFree = pNewFree;

                pBlock->size = wantedSize;

                if (pContext->pCurrent == pNext) {
                    pContext->pCurrent = pNext->pNextFree;
                }

                pContext->memSlack -= pBlock->slackSize;
                pContext->memSlack += pMemVar->minSlack;

                pBlock->slackSize = pMemVar->minSlack;

                if (pMemVar->flags & 4) {
                    if (pBlock->slackSize) {
                        MemBlockSet32((memHandle) (handle + size), 0xABABABAB, pBlock->slackSize);
                    }
                }

                if (pMemVar->flags & 2) {
                    MemBlockSet32(&pNewFree[1].type, 0xFFFFFFFF, pNewFree->size - 32);
                }

                return;
            }
        }

        if (((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 > shrinkage) {
            pContext->memSlack += shrinkage;

            pBlock->slackSize += shrinkage;

            if (pMemVar->flags & 4) {
                if (pBlock->slackSize) {
                    MemBlockSet32((memHandle) ((int) handle + size), 0xABABABAB, pBlock->slackSize);
                }
            }

            return;
        }
        {
            sMemFreeBlock *pPrev;
            sMemFreeBlock *pNext;
            sMemFreeBlock *pNewFree;

            pPrev = (sMemFreeBlock *) pBlock->pPrev;
            pNext = (sMemFreeBlock *) pBlock->pNext;
            pNewFree = (sMemFreeBlock *) ((int) pBlock + wantedSize);

            pNewFree->size = pBlock->size - wantedSize;
            pBlock->size = wantedSize;

            pNewFree->pPrev = pBlock;
            pNewFree->pNext = pBlock->pNext;
            pBlock->pNext = (struct _sMemBlock *) pNewFree;
            pNewFree->pNext->pPrev = (struct _sMemBlock *) pNewFree;

            while (pPrev->type == MEM_BLOCK_TYPE_USED) {
                pPrev = (sMemFreeBlock *) pPrev->pPrev;
            }

            UASSERT(1943, pPrev->type != MEM_BLOCK_TYPE_USED);

            while (pNext->type == MEM_BLOCK_TYPE_USED) {
                pNext = (sMemFreeBlock *) pNext->pNext;
            }

            UASSERT(1951, pNext->type != MEM_BLOCK_TYPE_USED);

            pNewFree->pNextFree = pNext;
            pNewFree->pPrevFree = pPrev;
            pPrev->pNextFree = pNewFree;
            pNext->pPrevFree = pNewFree;

            pContext->numFree++;

            pNewFree->pTypeString = gpMemTypeString;

            pContext->memSlack -= pBlock->slackSize - pMemVar->minSlack;

            pBlock->slackSize = pMemVar->minSlack;

            if (pMemVar->flags & 4) {
                if (pBlock->slackSize) {
                    MemBlockSet32((memHandle) (handle + size), 0xABABABAB, pBlock->slackSize);
                }
            }

            if (pMemVar->flags & 2) {
                MemBlockSet32(&pNewFree[1].type, 0xFFFFFFFF, pNewFree->size - 32);
            }

            pNewFree->type = MEM_BLOCK_TYPE_FREE;
            return;
        }
    }
}

/*
================
MemBlockCompress
================
*/
void MemBlockCompress(memHandle *pHandle, u32 compression)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(2034, pContext != NULL);

    UASSERT(2037, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(2040, pHandle != NULL);

    UASSERT(2043, (*pHandle) != NULL);

    UASSERT(2046, pContext->pPool != NULL);

    UASSERT(2049, compression != 0);

    UASSERT(2052, MEM_ALIGNED(compression));
    {
        u32 size;
        memHandle handle;
        sMemBlock *pBlock;

        handle = *pHandle;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(2065, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(2068, pBlock->locked != MEM_DEBUG_BLOCK_LOCKED);

        UASSERT(2071, pBlock->size > compression);

        size = (pBlock->size - compression + 15) & 0xFFFFFFF0;

        if (pBlock->pPrev->type == MEM_BLOCK_TYPE_FREE) {
            sMemBlock *pNewBlock = (sMemBlock *) ((int) pBlock + compression);
            sMemFreeBlock *pFree;

            pFree = (sMemFreeBlock *) pBlock->pPrev;

            MemBlockMove32(pNewBlock, pBlock, 48);

            pFree->pNext = pNewBlock;
            pNewBlock->pNext->pPrev = pNewBlock;

            pFree->size += compression;
            pNewBlock->size -= compression;

            pContext->memUsed -= compression;
            pContext->memFree += compression;

            *pHandle = (memHandle) (handle + compression);

            if (pMemVar->flags & 2) {
                MemBlockSet32(pBlock, 0xFFFFFFFF, compression);
            }

            return;
        }

        if (((pMemVar->minSlack + 15) & 0xFFFFFFF0) + 64 <= compression) {
            sMemBlock *pNewBlock = (sMemBlock *) ((int) pBlock + compression);
            sMemFreeBlock *pPrev;
            sMemFreeBlock *pNext;
            sMemFreeBlock *pFree;

            pPrev = (sMemFreeBlock *) pBlock->pPrev;
            pNext = (sMemFreeBlock *) pBlock->pNext;
            pFree = (sMemFreeBlock *) pBlock;

            MemBlockMove32(pNewBlock, pBlock, 48);

            pFree->type = MEM_BLOCK_TYPE_FREE;

            pFree->size -= size;
            pNewBlock->size = size;

            pNewBlock->pPrev = (struct _sMemBlock *) pFree;
            pNewBlock->pNext->pPrev = pNewBlock;
            pFree->pNext = pNewBlock;

            while (pPrev->type == MEM_BLOCK_TYPE_USED) {
                pPrev = (sMemFreeBlock *) pPrev->pPrev;
            }

            UASSERT(2165, pPrev->type != MEM_BLOCK_TYPE_USED);

            while (pNext->type == MEM_BLOCK_TYPE_USED) {
                pNext = (sMemFreeBlock *) pNext->pNext;
            }

            UASSERT(2173, pNext->type != MEM_BLOCK_TYPE_USED);

            pFree->pNextFree = pNext;
            pFree->pPrevFree = pPrev;
            pNext->pPrevFree = pFree;
            pPrev->pNextFree = pFree;

            pContext->memUsed -= compression;
            pContext->memFree += compression;

            if (pMemVar->flags & 2) {
                MemBlockSet32(&pFree[1].type, 0xFFFFFFFF, pFree->size - 32);
            }

            pContext->numFree++;

            *pHandle = (memHandle) ((int) handle + compression);
        } else {
            sMemBlock *pNewBlock = (sMemBlock *) ((int) pBlock + compression);
            sMemBlock *pPrev;

            pPrev = pBlock->pPrev;

            MemBlockMove32(pNewBlock, pBlock, 48);

            if (pMemVar->flags & 4) {
                MemBlockSet32((memHandle) ((int) pPrev + pPrev->size), 0xABABABAB, compression);
            }

            pNewBlock->size -= compression;
            pPrev->size += compression;

            pNewBlock->pNext->pPrev = pNewBlock;
            pPrev->pNext = pNewBlock;

            pPrev->slackSize += compression;

            pContext->memSlack += compression;

            *pHandle = (memHandle) (handle + compression);
        }
    }
}

/*
================
MemBlockExpand
================
*/
bool MemBlockExpand(memHandle *pHandle, u32 expansion)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(2298, pContext != NULL);

    UASSERT(2301, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(2304, pHandle != NULL);

    UASSERT(2307, (*pHandle) != NULL);

    UASSERT(2310, pContext->pPool != NULL);

    UASSERT(2313, expansion != 0);

    UASSERT(2316, MEM_ALIGNED(expansion));
    {
        u32 size;
        memHandle handle;
        sMemBlock *pBlock;

        handle = *pHandle;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(2329, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(2332, pBlock->locked != MEM_DEBUG_BLOCK_LOCKED);

        size = (pBlock->size + expansion + 15) & 0xFFFFFFF0;

        if (pBlock->pPrev->type == MEM_BLOCK_TYPE_FREE) {
            sMemFreeBlock *pFree = (sMemFreeBlock *) pBlock->pPrev;

            if (pFree->size >= expansion) {
                if (pFree->size > expansion + (64 + ((pMemVar->minSlack + 15) & ~15))) {
                    sMemBlock *pNewBlock = (sMemBlock *) ((int) pBlock - expansion);

                    MemBlockMove32(pNewBlock, pBlock, 48);

                    pFree->pNext = pNewBlock;
                    pNewBlock->pNext->pPrev = pNewBlock;

                    pFree->size -= expansion;
                    pNewBlock->size += expansion;

                    pContext->memUsed += expansion;
                    pContext->memFree -= expansion;

                    *pHandle = (memHandle) ((int) handle - expansion);

                    if (pMemVar->flags & 1) {
                        MemBlockSet32(&pNewBlock[1].size, 0xADADADAD, expansion);
                    }

                    return true;
                }
                {
                    sMemBlock *pNewBlock;

                    pNewBlock = (sMemBlock *) ((int) pBlock - expansion);

                    UASSERT(2399, pFree->pNextFree->type != MEM_BLOCK_TYPE_USED);

                    pFree->pPrevFree->pNextFree = pFree->pNextFree;
                    pFree->pNextFree->pPrevFree = pFree->pPrevFree;

                    pBlock->pPrev = pFree->pPrev;

                    MemBlockMove32(pNewBlock, pBlock, 48);

                    pNewBlock->size += expansion;

                    pNewBlock->pNext->pPrev = pNewBlock;

                    pContext->memUsed += expansion;
                    pContext->memFree -= expansion;

                    pContext->numFree--;

                    if (pMemVar->flags & 1) {
                        MemBlockSet32(&pNewBlock[1].size, 0xADADADAD, expansion);
                    }

                    *pHandle = (memHandle) ((int) handle - expansion);

                    return true;
                }
            }
        }
    }

    return false;
}

/*
================
MemBlockResize
================
*/
bool MemBlockResize(memHandle *pHandle, u32 size)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(2489, pContext != NULL);

    UASSERT(2492, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(2495, pHandle != NULL);

    UASSERT(2498, pContext->pPool != NULL);

    if (!*pHandle) {
        return MemDEBUGBlockAllocLo(pHandle, size, "X:/Dev/Libraries/MEM/src/mem.c", 2506);
    } else {
        if (size == 0) {
            MemDEBUGBlockFree(pHandle, __FILE__, 2513);

            return true;
        } else {
            u32 headerSize = 48;
            u32 wantedSize;
            memHandle handle;
            sMemBlock *pBlock;

            handle = *pHandle;

            pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

            UASSERT(2532, pBlock->pTypeString == MEM_TYPE_STRING);

            UASSERT(2535, pBlock->locked != MEM_DEBUG_BLOCK_LOCKED);

            size = (size + 15) & 0xFFFFFFF0;

            wantedSize = (size + headerSize + pMemVar->minSlack + 15) & 0xFFFFFFF0;
            {
                u32 memUsed;

                memUsed = pBlock->size - pBlock->slackSize - 48;

                if (memUsed < size) {
                    bool retVal = MemDEBUGBlockGrow(pHandle, size, __FILE__, 2568);

                    if (retVal != true) {
                        return retVal;
                    }
                } else {
                    MemDEBUGBlockShrink(pHandle, size, __FILE__, 2578);
                }
            }
        }
    }

    return true;
}

/*
================
MemBlockFreeAll
================
*/
void MemBlockFreeAll(void)
{
    sMemBlock *pBlock;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(2619, pContext != NULL);

    UASSERT(2622, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(2625, pContext->pPool != NULL);

    for (;;) {
        pBlock = (sMemBlock *) pContext->pHeader;

        while (pBlock->type == MEM_BLOCK_TYPE_FREE) {
            pBlock = pBlock->pNext;
        }

        if (pBlock->type == MEM_BLOCK_TYPE_USED) {
            memHandle handle = &pBlock[1].size;

            MemDEBUGBlockFree(&handle, "X:/Dev/Libraries/MEM/src/mem.c", 2647);
        } else {
            break;
        }
    }
}

/*
================
MemBlockTerm
================
*/
void MemBlockTerm(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(2686, pContext != NULL);

    UASSERT(2689, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if (pContext->pPool) {
        MemListUsed();

        UASSERT(2700, pContext->numUsed == 0);

        if (pMemVar->flags & 2) {
            MemBlockSet32(pContext->pPool, 0xFFFFFFFF, pContext->size);
        }

        pContext->pPool = NULL;
        pContext->pHeader = NULL;
        pContext->pCurrent = NULL;

        pContext->numFree = 0;
        pContext->numUsed = 0;
        pContext->size = 0;

        MemDEBUGBlockContextDelete(pContext, "X:/Dev/Libraries/MEM/src/mem.c", 2720);

        UASSERT(2724, pMemVar->numContexts == 0);
    }
}

/*
================
MemBlockSet32
================
*/
void MemBlockSet32(memHandle handle, u32 value, u32 size)
{
    UASSERT(2757, handle != NULL);

    UASSERT(2760, MEM_ALIGNED_32BIT(handle));

    UASSERT(2763, size != 0);

    UASSERT(2766, MEM_ALIGNED_32BIT(size));
    {
        u32 *pHandle;

        pHandle = handle;

        size >>= 2;

        while (size) {
            *pHandle = value;

            pHandle++;
            size--;
        }
    }
}

/*
================
MemBlockCopy32
================
*/
void MemBlockCopy32(memHandle dstHandle, memHandle srcHandle, u32 size)
{
    UASSERT(2821, dstHandle != NULL);

    UASSERT(2824, srcHandle != NULL);

    UASSERT(2827, size != 0);

    UASSERT(2830, MEM_ALIGNED_32BIT(dstHandle));

    UASSERT(2833, MEM_ALIGNED_32BIT(srcHandle));

    UASSERT(2836, MEM_ALIGNED_32BIT(size));
    {
        u32 *pSrc;
        u32 *pDst;

        pSrc = srcHandle;
        pDst = dstHandle;

        size >>= 2;

        while (size) {
            *pDst = *pSrc;

            pDst++;
            pSrc++;
            size--;
        }
    }
}

/*
================
MemBlockMove32
================
*/
void MemBlockMove32(memHandle dstHandle, memHandle srcHandle, u32 size)
{
    UASSERT(2896, dstHandle != NULL);

    UASSERT(2899, srcHandle != NULL);

    UASSERT(2902, size != 0);

    UASSERT(2905, MEM_ALIGNED_32BIT(dstHandle));

    UASSERT(2908, MEM_ALIGNED_32BIT(srcHandle));

    UASSERT(2911, MEM_ALIGNED_32BIT(size));

    if (dstHandle < srcHandle) {
        u32 *pSrc = srcHandle;
        u32 *pDst = dstHandle;

        size >>= 2;

        while (size) {
            *pDst = *pSrc;

            pDst++;
            pSrc++;
            size--;
        }
        return;
    }
    {
        u32 *pSrc;
        u32 *pDst;

        pSrc = (u32 *) ((int) srcHandle + size - 4);
        pDst = (u32 *) ((int) dstHandle + size - 4);

        size >>= 2;

        while (size) {
            *pDst = *pSrc;

            pDst--;
            pSrc--;
            size--;
        }
    }
}

/*
================
MemGetUsed
================
*/
u32 MemGetUsed(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(2981, pContext != NULL);

    UASSERT(2984, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(2987, pContext->pPool != NULL);

    UASSERT(2990, pContext->size != 0);

    return pContext->memUsed;
}

/*
================
MemGetFree
================
*/
u32 MemGetFree(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(3025, pContext != NULL);

    UASSERT(3028, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(3031, pContext->pPool != NULL);

    UASSERT(3034, pContext->size != 0);

    return pContext->memFree - pContext->numFree * 48 + pMemVar->minSlack;
}

/*
================
MemOutOfMemory
================
*/
static bool MemOutOfMemory(void)
{
    sMemClass *pMemVar = &gMemVar;

    if (pMemVar->flags & ~0x7FFFFFFF) {
        if (pMemVar->pReportFunc) {
            pMemVar->pReportFunc("--- OUT OF MEMORY ---");
        }
    }

    MemListUsed();

    UASSERT(3175, 0);

    return false;
}

/*
================
MemListUsed
================
*/
void MemListUsed(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(3204, pContext->pPool != NULL);

    UASSERT(3207, pContext->size != 0);

    UASSERT(3210, pContext->pHeader != NULL);

    UASSERT(3213, pContext->pCurrent != NULL);

    UASSERT(3216, MemDEBUGCheckBlock((sMemBlock *)pContext->pCurrent));
    {
        char buffer[120];
        sMemBlock *pBlock;
        sMemBlock *pFooter;
        u32 used;
        u32 free;

        pBlock = pContext->pHeader->pNext;
        pFooter = (sMemBlock *) pContext->pHeader;

        used = 0;
        free = 0;

        do {
            UASSERT(3236, pBlock != NULL);
            UASSERT(3237, pBlock->pPrev != NULL);
            UASSERT(3238, pBlock->pNext != NULL);

            UASSERT(3241, pBlock->pTypeString == MEM_TYPE_STRING);

            UASSERT(3244, MemDEBUGCheckBlock(pBlock));

            if (pBlock->type == MEM_BLOCK_TYPE_USED) {
                if (pMemVar->pReportFunc) {
                    sprintf(buffer, "Block %9d bytes, allocated by %s, line %d\n", pBlock->size - 48, pBlock->pFilename,
                            pBlock->lineNum);

                    pMemVar->pReportFunc(buffer);
                }

                used += pBlock->size;
            } else {
                if (pBlock->type == MEM_BLOCK_TYPE_FREE) {
                    if (pMemVar->pReportFunc) {
                        sprintf(buffer, "Free %10d bytes\n", pBlock->size);

                        pMemVar->pReportFunc(buffer);
                    }

                    free += pBlock->size;
                }
            }

            pBlock = pBlock->pNext;
        } while (pBlock != pFooter);

        if (pMemVar->pReportFunc) {
            sprintf(buffer, "\nUsed  %9d bytes (%.1f percent)\n", used, (float) used / pContext->size * 100.0f);
            pMemVar->pReportFunc(buffer);

            sprintf(buffer, "Free  %9d bytes (%.1f percent)\n", free, (float) free / pContext->size * 100.0f);
            pMemVar->pReportFunc(buffer);

            sprintf(buffer, "Total %9d bytes\n", pContext->size);
            pMemVar->pReportFunc(buffer);
        }
    }
}

/*
================
MemDEBUGSetFlags
================
*/
void MemDEBUGSetFlags(u32 flags, u32 minSlack, fnMemReportFunc *pReportFunc)
{
    sMemClass *pMemVar = &gMemVar;

    UASSERT(3361, (minSlack != 0) || (flags & MEM_DEBUG_CHECK_SLACK));

    UASSERT(3364, (!(flags & MEM_DEBUG_CHECK_FREE)) || (flags & MEM_DEBUG_WIPE_FREE));

    UASSERT(3367, (!(flags & MEM_DEBUG_CHECK_SLACK)) || (flags & MEM_DEBUG_WIPE_SLACK));

    pMemVar->flags = flags;
    pMemVar->minSlack = minSlack < 16 ? 16 : minSlack;
    pMemVar->pReportFunc = pReportFunc;
}

/*
================
MemDEBUGBlockInit
================
*/
void MemDEBUGBlockInit(u32 addr, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    MemBlockInit(addr, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemInit", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x100)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockContextCreate
================
*/
sMemContext *MemDEBUGBlockContextCreate(u32 addr, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    pMemVar->pContext = MemBlockContextCreate(addr, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(pMemVar->pContext != NULL, "MemContextCreate", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x100)) {
        MemDEBUGValidate();
    }

    return pMemVar->pContext;
}

/*
================
MemDEBUGBlockContextDelete
================
*/
void MemDEBUGBlockContextDelete(sMemContext *pMemContext, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    MemBlockContextDelete(pMemContext);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemContextDelete", pFilename, lineNum);
    }
}

/*
================
MemDEBUGBlockContextSet
================
*/
sMemContext *MemDEBUGBlockContextSet(sMemContext *pMemContext, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pOldContext;

    pOldContext = MemBlockContextSet(pMemContext);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemContextSet", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x100)) {
        MemDEBUGValidate();
    }

    return pOldContext;
}

/*
================
MemDEBUGBlockContextGet
================
*/
sMemContext *MemDEBUGBlockContextGet(char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = MemBlockContextGet();

    UASSERT(3609, pContext != NULL);

    UASSERT(3612, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemContextGet", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x100)) {
        MemDEBUGValidate();
    }

    return pContext;
}

/*
================
MemDEBUGBlockAllocLo
================
*/
bool MemDEBUGBlockAllocLo(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(3673, pContext != NULL);

    UASSERT(3676, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockAllocLo(pHandle, size);

    if (retVal == true) {
        sMemBlock *pUsed = (sMemBlock *) ((int) *pHandle - 48);

        pUsed->pHandle = pHandle;
        pUsed->pFilename = pFilename;
        pUsed->lineNum = lineNum;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemAllocLo", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockAllocLoAlign
================
*/
bool MemDEBUGBlockAllocLoAlign(memHandle *pHandle, u32 size, u32 alignment, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(3761, pContext != NULL);

    UASSERT(3764, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockAllocLoAlign(pHandle, size, alignment);

    if (retVal == true) {
        sMemBlock *pUsed = (sMemBlock *) ((int) *pHandle - 48);

        pUsed->pHandle = pHandle;
        pUsed->pFilename = pFilename;
        pUsed->lineNum = lineNum;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemAllocLoAlign", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockAllocHi
================
*/
bool MemDEBUGBlockAllocHi(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(3847, pContext != NULL);

    UASSERT(3850, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockAllocHi(pHandle, size);

    if (retVal == true) {
        sMemBlock *pUsed = (sMemBlock *) ((int) *pHandle - 48);

        pUsed->pHandle = pHandle;
        pUsed->pFilename = pFilename;
        pUsed->lineNum = lineNum;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemAllocHi", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockAllocHiAlign
================
*/
bool MemDEBUGBlockAllocHiAlign(memHandle *pHandle, u32 size, u32 alignment, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(3935, pContext != NULL);

    UASSERT(3938, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockAllocHiAlign(pHandle, size, alignment);

    if (retVal == true) {
        sMemBlock *pUsed = (sMemBlock *) ((int) *pHandle - 48);

        pUsed->pHandle = pHandle;
        pUsed->pFilename = pFilename;
        pUsed->lineNum = lineNum;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemAllocHiAlign", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x200)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockGrow
================
*/
bool MemDEBUGBlockGrow(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(4021, pContext != NULL);

    UASSERT(4024, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x800)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockGrow(pHandle, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemGrow", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x800)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockShrink
================
*/
void MemDEBUGBlockShrink(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4091, pContext != NULL);

    UASSERT(4094, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x1000)) {
        MemDEBUGValidate();
    }

    MemBlockShrink(pHandle, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemShrink", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x1000)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockCompress
================
*/
void MemDEBUGBlockCompress(memHandle *pHandle, u32 compression, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4158, pContext != NULL);

    UASSERT(4161, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x2000)) {
        MemDEBUGValidate();
    }

    MemBlockCompress(pHandle, compression);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemCompress", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x2000)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockExpand
================
*/
bool MemDEBUGBlockExpand(memHandle *pHandle, u32 expansion, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;
    bool bRetVal;

    pContext = pMemVar->pContext;

    UASSERT(4227, pContext != NULL);

    UASSERT(4230, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x4000)) {
        MemDEBUGValidate();
    }

    bRetVal = MemBlockExpand(pHandle, expansion);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemExpand", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x4000)) {
        MemDEBUGValidate();
    }

    return bRetVal;
}

/*
================
MemDEBUGBlockResize
================
*/
bool MemDEBUGBlockResize(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum)
{
    bool retVal;
    sMemClass *pMemVar;
    sMemContext *pContext;

    pMemVar = &gMemVar;

    pContext = pMemVar->pContext;

    UASSERT(4302, pContext != NULL);

    UASSERT(4305, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x8000)) {
        MemDEBUGValidate();
    }

    retVal = MemBlockResize(pHandle, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(retVal, "MemResize", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x8000)) {
        MemDEBUGValidate();
    }

    return retVal;
}

/*
================
MemDEBUGBlockFree
================
*/
void MemDEBUGBlockFree(memHandle *pHandle, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4372, pContext != NULL);

    UASSERT(4375, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x400)) {
        MemDEBUGValidate();
    }

    MemBlockFree(pHandle);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemFree", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x400)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockSet32
================
*/
void MemDEBUGBlockSet32(memHandle handle, u32 value, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4441, pContext != NULL);

    UASSERT(4444, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x20000)) {
        MemDEBUGValidate();
    }

    MemBlockSet32(handle, value, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemSet", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x20000)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockCopy32
================
*/
void MemDEBUGBlockCopy32(memHandle dstHandle, memHandle srcHandle, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4510, pContext != NULL);

    UASSERT(4513, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(4516, MemDEBUGCheckPointer(dstHandle));

    UASSERT(4519, MemDEBUGCheckBlockPtr(MemDEBUGGetBlock(dstHandle), (memHandle)((u32)dstHandle + size)));

    UASSERT(4522, MemDEBUGCheckPointer(srcHandle));

    UASSERT(4525, MemDEBUGCheckBlockPtr(MemDEBUGGetBlock(srcHandle), (memHandle)((u32)srcHandle + size)));

    UASSERT(4528, ((u32)dstHandle >= ((u32)srcHandle + size)) || ((u32)srcHandle >= ((u32)dstHandle + size)));

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x40000)) {
        MemDEBUGValidate();
    }

    MemBlockCopy32(dstHandle, srcHandle, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemCopy", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x40000)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockMove32
================
*/
void MemDEBUGBlockMove32(memHandle dstHandle, memHandle srcHandle, u32 size, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4594, pContext != NULL);

    UASSERT(4597, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(4600, MemDEBUGCheckPointer(dstHandle));

    UASSERT(4603, MemDEBUGCheckBlockPtr(MemDEBUGGetBlock(dstHandle), (memHandle)((u32)dstHandle + size)));

    UASSERT(4606, MemDEBUGCheckPointer(srcHandle));

    UASSERT(4609, MemDEBUGCheckBlockPtr(MemDEBUGGetBlock(srcHandle), (memHandle)((u32)srcHandle + size)));

    if ((pMemVar->flags & 0x100000) && (pMemVar->flags & 0x80000)) {
        MemDEBUGValidate();
    }

    MemBlockMove32(dstHandle, srcHandle, size);

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemMove", pFilename, lineNum);
    }

    if ((pMemVar->flags & 0x200000) && (pMemVar->flags & 0x80000)) {
        MemDEBUGValidate();
    }
}

/*
================
MemDEBUGBlockFreeAll
================
*/
void MemDEBUGBlockFreeAll(char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    MemBlockFreeAll();

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemFreeAll", pFilename, lineNum);
    }
}

/*
================
MemDEBUGBlockTerm
================
*/
void MemDEBUGBlockTerm(char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    MemBlockTerm();

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemTerm", pFilename, lineNum);
    }
}

/*
================
MemDEBUGBlockLock
================
*/
void MemDEBUGBlockLock(memHandle handle, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4747, pContext != NULL);

    UASSERT(4750, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(4753, handle != NULL);

    UASSERT(4756, pContext->pPool != NULL);
    {
        u16 crc;
        sMemBlock *pBlock;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(4767, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(4770, pBlock->type == MEM_BLOCK_TYPE_USED);

        UASSERT(4773, pBlock->locked == 0);

        crc = MemDEBUGCalcCRC(handle, pBlock->size - 48);
        pBlock->locked = 1;
        pBlock->crc = crc;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemLock", pFilename, lineNum);
    }
}

/*
================
MemDEBUGBlockUnlock
================
*/
void MemDEBUGBlockUnlock(memHandle handle, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4824, pContext != NULL);

    UASSERT(4827, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(4830, handle != NULL);

    UASSERT(4833, pContext->pPool != NULL);
    {
        u16 crc;
        sMemBlock *pBlock;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        UASSERT(4844, pBlock->pTypeString == MEM_TYPE_STRING);

        UASSERT(4847, pBlock->type == MEM_BLOCK_TYPE_USED);

        UASSERT(4850, pBlock->locked == 1);

        crc = MemDEBUGCalcCRC(handle, pBlock->size - 48);

        UASSERT(4857, pBlock->crc == crc);

        pBlock->locked = 0;
        pBlock->crc = 0;
    }

    if (pMemVar->flags & ~0x7FFFFFFF) {
        MemDEBUGReport(true, "MemUnlock", pFilename, lineNum);
    }
}

/*
================
MemDEBUGCheckSlack
================
*/
static void MemDEBUGCheckSlack(sMemBlock *pBlock)
{
    u32 i;
    u32 size = pBlock->slackSize >> 2;
    u32 *pSlack = (u32 *) ((int) pBlock + pBlock->size - pBlock->slackSize);

    for (i = 0; i < size; i++) {
        if (*pSlack != 0xABABABAB) {
            UASSERT(4906, (*pSlack) != MEM_DEBUG_WIPE_SLACK_VALUE);
        }
    }
}

/*
================
MemDEBUGCheckFree
================
*/
static void MemDEBUGCheckFree(sMemFreeBlock *pBlock)
{
    u32 i;
    u32 size = pBlock->size - 32;
    u32 *pFree = (u32 *) &pBlock[1].type;

    for (i = 0; i < size; i += 4) {
        UASSERT(4945, ((*pFree) == MEM_DEBUG_WIPE_FREE_VALUE) || ((*pFree) == MEM_DEBUG_WIPE_INIT_VALUE));

        pFree++;
    }
}

/*
================
MemDEBUGValidate
================
*/
static void MemDEBUGValidate(void)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(4980, pContext != NULL);

    UASSERT(4983, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    UASSERT(4986, pContext->pPool != NULL);

    UASSERT(4989, pContext->size != 0);

    UASSERT(4992, pContext->pHeader != NULL);

    UASSERT(4995, pContext->pCurrent != NULL);

    UASSERT(4998, MemDEBUGCheckBlock((sMemBlock *)pContext->pCurrent));
    {
        u32 memory;
        u32 freeMemory;
        u32 usedMemory;
        u32 usedBlocks;
        u32 freeBlocks;
        u32 slackMemory;
        sMemBlock *pBlock;
        sMemBlock *pFooter;

        memory = 0;
        freeMemory = 0;
        usedMemory = 0;
        usedBlocks = 0;
        freeBlocks = 0;
        slackMemory = 0;

        pBlock = pContext->pHeader->pNext;
        pFooter = (sMemBlock *) pContext->pHeader;

        do {
            UASSERT(5016, pBlock != NULL);
            UASSERT(5017, pBlock->pPrev != NULL);
            UASSERT(5018, pBlock->pNext != NULL);

            UASSERT(5021, pBlock->pTypeString == MEM_TYPE_STRING);

            UASSERT(5024, MemDEBUGCheckBlock(pBlock));

            if (pBlock->type == MEM_BLOCK_TYPE_USED) {
                usedBlocks++;

                usedMemory += pBlock->size;
                slackMemory += pBlock->slackSize;

                UASSERT(5037, slackMemory <= pContext->memSlack);

                UASSERT(5040, usedMemory <= pContext->memUsed);

                UASSERT(5043, pBlock->slackSize >= pMemVar->minSlack);

                MemDEBUGCheckSlack(pBlock);
            } else {
                if (pBlock->type == MEM_BLOCK_TYPE_FREE) {
                    freeBlocks++;

                    freeMemory += pBlock->size;

                    UASSERT(5057, freeMemory <= pContext->memFree);
                }
            }

            UASSERT(5062, usedBlocks <= pContext->numUsed);
            UASSERT(5063, freeBlocks <= pContext->numFree);

            memory += pBlock->size;

            UASSERT(5071, memory <= pContext->size);

            pBlock = pBlock->pNext;
        } while (pBlock != pFooter);

        UASSERT(5082, memory == pContext->size);

        UASSERT(5085, usedBlocks == pContext->numUsed);
        UASSERT(5086, freeBlocks == pContext->numFree);

        UASSERT(5089, usedMemory == pContext->memUsed);

        UASSERT(5092, freeMemory == pContext->memFree);

        UASSERT(5095, slackMemory == pContext->memSlack);
    }
    {
        u32 freeMemory;
        u32 freeBlocks;
        sMemFreeBlock *pBlock;
        sMemFreeBlock *pFooter;

        freeMemory = 0;
        freeBlocks = 0;

        pBlock = pContext->pHeader->pNextFree;
        pFooter = pContext->pHeader;

        do {
            UASSERT(5111, pBlock != NULL);
            UASSERT(5112, pBlock->pPrevFree != NULL);
            UASSERT(5113, pBlock->pNextFree != NULL);

            UASSERT(5116, pBlock->pTypeString == MEM_TYPE_STRING);

            UASSERT(5119, MemDEBUGCheckBlock((sMemBlock *)pBlock));

            if (pBlock->type == MEM_BLOCK_TYPE_FREE) {
                freeBlocks++;

                if (pMemVar->flags & 0x10) {
                    MemDEBUGCheckFree(pBlock);
                }

                freeMemory += pBlock->size;

                UASSERT(5135, freeMemory <= pContext->memFree);
            }

            UASSERT(5140, freeBlocks <= pContext->numFree);

            pBlock = pBlock->pNextFree;
        } while (pBlock != pFooter);

        UASSERT(5151, freeBlocks == pContext->numFree);

        UASSERT(5154, freeMemory == pContext->memFree);
    }
}

/*
================
MemDEBUGCheckBlock
================
*/
static bool MemDEBUGCheckBlock(sMemBlock *pBlock)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(5193, pContext != NULL);

    UASSERT(5196, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if (!pBlock) {
        UASSERT(5202, pBlock != NULL);

        return false;
    }

    if (pBlock->pTypeString != gpMemTypeString) {
        UASSERT(5210, pBlock->pTypeString == MEM_TYPE_STRING);

        return false;
    }

    if (!pBlock->pNext || pBlock->pNext->pPrev != pBlock) {
        UASSERT(5219, 0);

        return false;
    }

    if (!pBlock->pPrev || pBlock->pPrev->pNext != pBlock) {
        UASSERT(5228, 0);

        return false;
    }

    if (pBlock->type == MEM_BLOCK_TYPE_FREE) {
        sMemFreeBlock *pFreeBlock = (sMemFreeBlock *) pBlock;

        if (!pFreeBlock->pNextFree || pFreeBlock->pNextFree->pPrevFree != pFreeBlock) {
            UASSERT(5242, 0);

            return false;
        }

        if (!pFreeBlock->pPrevFree || pFreeBlock->pPrevFree->pNextFree != pFreeBlock) {
            UASSERT(5251, 0);

            return false;
        }
    }

    if (&pContext->memFree > pBlock || (int) pContext->pPool + pContext->size <= pBlock) {
        UASSERT(5261, 0);

        return false;
    }

    return true;
}

/*
================
MemDEBUGCheckHandle
================
*/
bool MemDEBUGCheckHandle(memHandle handle)
{
    if (!handle) {
        return false;
    }

    return MemDEBUGCheckBlock((sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48));
}

/*
================
MemDEBUGCheckPointer
================
*/
bool MemDEBUGCheckPointer(void *pPointer)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    if (!pPointer) {
        return false;
    }
    {
        sMemBlock *pBlock;
        sMemBlock *pFooter;

        pBlock = pContext->pHeader->pNext;
        pFooter = (sMemBlock *) pContext->pHeader;

        do {
            if (&pBlock[1].size <= pPointer && pBlock->size - pBlock->slackSize + (int) pBlock > pPointer) {
                return true;
            }

            pBlock = pBlock->pNext;
        } while (pBlock != pFooter);
    }

    return false;
}

/*
================
MemDEBUGGetBlock
================
*/
static sMemBlock *MemDEBUGGetBlock(void *pPointer)
{
    sMemClass *pMemVar = &gMemVar;
    sMemContext *pContext;

    pContext = pMemVar->pContext;

    UASSERT(5406, pContext != NULL);

    UASSERT(5409, pContext->pTypeString == MEM_CONTEXT_TYPE_STRING);

    if (!pPointer) {
        return NULL;
    }
    {
        sMemBlock *pBlock;
        sMemBlock *pFooter;

        pBlock = pContext->pHeader->pNext;
        pFooter = (sMemBlock *) pContext->pHeader;

        do {
            if (&pBlock[1].size <= pPointer && pBlock->size - pBlock->slackSize + (int) pBlock > pPointer) {
                return pBlock;
            }

            pBlock = pBlock->pNext;
        } while (pBlock != pFooter);
    }

    return NULL;
}

/*
================
MemDEBUGCheckHandlePtr
================
*/
bool MemDEBUGCheckHandlePtr(memHandle handle, void *pPointer)
{
    if (!handle) {
        return false;
    }

    if (!pPointer) {
        return false;
    }
    {
        sMemBlock *pBlock;

        pBlock = (sMemBlock *) (((int) handle & 0xFFFFFFF0) - 48);

        if (!MemDEBUGCheckBlock(pBlock)) {
            return false;
        }

        if (&pBlock[1].size <= pPointer && pBlock->size - pBlock->slackSize + (int) pBlock > pPointer) {
            return true;
        }
    }

    return false;
}

/*
================
MemDEBUGCheckBlockPtr
================
*/
static bool MemDEBUGCheckBlockPtr(sMemBlock *pBlock, void *pPointer)
{
    if (!pBlock) {
        return false;
    }

    if (!pPointer) {
        return false;
    }

    if (!MemDEBUGCheckBlock(pBlock)) {
        return false;
    }

    if (&pBlock[1].size <= pPointer && pPointer <= pBlock->size - pBlock->slackSize + (int) pBlock) {
        return true;
    }

    return false;
}

/*
================
MemDEBUGReport
================
*/
void MemDEBUGReport(bool bSuccess, char *pFunction, char *pFilename, u32 lineNum)
{
    sMemClass *pMemVar = &gMemVar;

    if (pMemVar->pReportFunc) {
        char buffer[120];

        if (bSuccess) {
            sprintf(buffer, "SUCCESS %.30s, File - %.40s, line - %d\n", pFunction, pFilename, lineNum);
        } else {
            sprintf(buffer, " FAIL!  %.30s, File - %.40s, line - %d\n", pFunction, pFilename, lineNum);
        }

        pMemVar->pReportFunc(buffer);
    }
}

/*
================
MemDEBUGCalcCRC
================
*/
static u16 MemDEBUGCalcCRC(u8 *pBuffer, u32 size)
{
    u8 temp;
    u8 *pCRCLower;
    u8 *pCRCUpper;
    u8 *pOldCRCLower;
    u8 *pOldCRCUpper;
    u16 crc;
    u16 oldCRC;

    crc = 0xFFFF;

    UASSERT(5657, pBuffer != NULL);

    UASSERT(5660, size != 0);

    pCRCLower = (u8 *) &crc;
    pCRCUpper = &pCRCLower[1];

    pOldCRCLower = (u8 *) &oldCRC;
    pOldCRCUpper = &pOldCRCLower[1];

    while (size) {
        temp = *pCRCLower;
        *pCRCLower = *pCRCUpper;
        *pCRCUpper = temp;

        oldCRC = crc;

        *pOldCRCLower = *pCRCLower ^ *pBuffer;
        *pOldCRCLower ^= *pOldCRCLower >> 4;
        *pCRCUpper = *pOldCRCLower << 4;
        *pOldCRCUpper ^= *pCRCUpper;
        *pCRCLower = *pOldCRCLower;
        *pCRCUpper = 0;
        crc <<= 5;

        crc ^= oldCRC;

        pBuffer++;
        size--;
    }

    return crc;
}
