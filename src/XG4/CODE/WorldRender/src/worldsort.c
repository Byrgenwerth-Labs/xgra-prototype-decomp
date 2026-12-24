// worldsort.c -- lists of objects, sorted by their distance, and draws them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "main/inc/xg4camera.h"

sLevelViewer gLevelViewer;

char *gpSortEntryStartTypeString = "SortEntryStart";

char *gpSortEntryEndTypeString = "SortEntryEnd";

/*
================
WorldSortInit
================
*/
void WorldSortInit(sSortEntry *pSortBuffer)
{
    WorldSortSetup(pSortBuffer);
}

/*
================
WorldSortTerm
================
*/
void WorldSortTerm(void)
{
}

/*
================
WorldSortResetList
================
*/
void WorldSortResetList(sSortEntry *pEntry)
{
    u32 count = 0;
    sSortEntry *pNext;

    if (!pEntry) {
        return;
    }
    UASSERT(149, pEntry->pPrev==NULL);

    while (pEntry) {
        UASSERT(153, pEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
        UASSERT(154, pEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);

        pNext = pEntry->pNext;

        pEntry->pNext = NULL;
        pEntry->pPrev = NULL;

        pEntry->pObject = NULL;
        pEntry->pRenderFunction = NULL;

        pEntry->distance = -10000.0f;

        pEntry = pNext;
    }
}

/*
================
WorldSortSetup
================
*/
void WorldSortSetup(sSortEntry *pSortBuffer)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    u32 i;

    for (i = 0; i < WORLD_SORT_MAX_ITEMS; i++) {
        pSortBuffer[i].pStartTypeString = gpSortEntryStartTypeString;
        pSortBuffer[i].pEndTypeString = gpSortEntryEndTypeString;

        pSortBuffer[i].pNext = NULL;
        pSortBuffer[i].pPrev = NULL;
        pSortBuffer[i].pObject = NULL;
        pSortBuffer[i].pRenderFunction = NULL;
        pSortBuffer[i].distance = -10000.0f;
    }

    pWorldRender->SortListPosition = 0;
}

/*
================
WorldSortReset
================
*/
void WorldSortReset(sSortEntry *pSortBuffer, u32 num)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    u32 i;

    for (i = 0; i < num; i++) {
        UASSERT(215, pSortBuffer[i].pEndTypeString == SORTENTRY_END_TYPE_STRING);
        UASSERT(216, pSortBuffer[i].pStartTypeString == SORTENTRY_START_TYPE_STRING);

        pSortBuffer[i].pNext = NULL;
        pSortBuffer[i].pPrev = NULL;
        pSortBuffer[i].distance = -10000.0f;
    }

    pWorldRender->SortListPosition = 0;
}

/*
================
WorldSortAddNonSortEntry
================
*/
void WorldSortAddNonSortEntry(void *pObject, pFnRender pFunction, sSortEntry **ppStartEntry, sVec3 *pPos)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    sSortEntry *pList;
    sSortEntry *pNewEntry;

    pList = NULL;
    pNewEntry = NULL;

    UASSERT(240, pObject!=NULL);
    UASSERT(241, pFunction!=NULL);

    pNewEntry = &pWorldRender->SortBuffer[pWorldRender->SortListPosition++];

    UASSERT(246, pWorldRender->SortListPosition < WORLD_SORT_MAX_ITEMS);
    UASSERT(247, pNewEntry!=NULL);

    UASSERT(251, pNewEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
    UASSERT(252, pNewEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);

    pNewEntry->distance = 0.0f;
    pNewEntry->pObject = pObject;
    pNewEntry->pRenderFunction = pFunction;

    pNewEntry->pPos = pPos;

    if (!*ppStartEntry) {
        *ppStartEntry = pNewEntry;
    } else {
        pList = *ppStartEntry;

        UASSERT(273, pList->pPrev==NULL);

        pNewEntry->pNext = pList;
        pList->pPrev = pNewEntry;

        *ppStartEntry = pNewEntry;

        UASSERT(280, pList->pEndTypeString == SORTENTRY_END_TYPE_STRING);
        UASSERT(281, pList->pStartTypeString == SORTENTRY_START_TYPE_STRING);
    }

    UASSERT(284, pNewEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
    UASSERT(285, pNewEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);
}

/*
================
WorldSortAddEntry
================
*/
void WorldSortAddEntry(void *pObject, pFnRender pFunction, sSortEntry **ppStartEntry, f32 distance)
{
    sWorldRenderClass *pWorldRender = &gWorldRender;
    sSortEntry *pList;
    sSortEntry *pNewEntry;

    pList = NULL;
    pNewEntry = NULL;

    UASSERT(303, pObject!=NULL);
    UASSERT(304, pFunction!=NULL);

    pNewEntry = &pWorldRender->SortBuffer[pWorldRender->SortListPosition++];

    UASSERT(315, pWorldRender->SortListPosition < WORLD_SORT_MAX_ITEMS);
    UASSERT(316, pNewEntry!=NULL);

    UASSERT(320, pNewEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
    UASSERT(321, pNewEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);

    pNewEntry->distance = distance;
    pNewEntry->pObject = pObject;
    pNewEntry->pRenderFunction = pFunction;

    pNewEntry->pPos = NULL;

    if (!*ppStartEntry) {
        *ppStartEntry = pNewEntry;
    } else {
        pList = *ppStartEntry;

        while (1) {
            UASSERT(345, pList!=NULL);

            if (pList->distance <= pNewEntry->distance) {
                pNewEntry->pNext = pList;
                pNewEntry->pPrev = pList->pPrev;
                pList->pPrev = pNewEntry;

                if (pNewEntry->pPrev) {
                    pNewEntry->pPrev->pNext = pNewEntry;
                } else {
                    *ppStartEntry = pNewEntry;
                }
                break;
            } else {
                if (!pList->pNext) {
                    pList->pNext = pNewEntry;
                    pNewEntry->pPrev = pList;
                    pNewEntry->pNext = NULL;
                    break;
                }
            }

            pList = pList->pNext;
            UASSERT(375, pList->pEndTypeString == SORTENTRY_END_TYPE_STRING);
            UASSERT(376, pList->pStartTypeString == SORTENTRY_START_TYPE_STRING);
        }
    }

    UASSERT(380, pNewEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
    UASSERT(381, pNewEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);
}

/*
================
WorldSortRenderList
================
*/
u32 WorldSortRenderList(sSortEntry *pEntry)
{
    u32 count = 0;
    sSortEntry *pNext;

    if (!pEntry) {
        return 0;
    }
    UASSERT(400, pEntry->pPrev==NULL);

    while (pEntry) {
        UASSERT(405, pEntry->pEndTypeString == SORTENTRY_END_TYPE_STRING);
        UASSERT(406, pEntry->pStartTypeString == SORTENTRY_START_TYPE_STRING);

        pNext = pEntry->pNext;

        count++;
        pEntry->pRenderFunction(pEntry->pObject);

        pEntry = pNext;
    }

    return count;
}
