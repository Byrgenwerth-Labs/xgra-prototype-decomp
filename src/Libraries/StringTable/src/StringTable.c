// StringTable.c -- the texts of each language, by number

#include "common.h"

sStringTableData gStringTableVar;

/*
================
StringTableAdd
================
*/
bool StringTableAdd(sStringTable *pNewStringTable)
{
    sStringTable *pST;
    sStringTable **ppST;
    char *pString;
    int language;
    int firstId;
    int lastId;
    int ids;
    int index;

    language = pNewStringTable->language;
    UASSERT(33, language>=LANGUAGE_ENGLISH && language<LANGUAGE_MAX);

    firstId = pNewStringTable->firstId;
    lastId = pNewStringTable->lastId;
    UASSERT(37, firstId<=lastId);

    for (ids = firstId; ids <= lastId; ids++) {
        index = ids - firstId;
        pString = pNewStringTable->pStringTable[index];
        // the table's own texts stand between it and its list of pointers
        if ((int) pString < (int) (pNewStringTable + 1) || (int) pString > (int) pNewStringTable->pStringTable) {
            UASSERT(47, 0);
            return false;
        }
    }

    ppST = &gStringTableVar.pLang[language];
    pST = *ppST;
    while (pST) {
        if (pST == pNewStringTable) {
            UASSERT(60, 0);
            return false;
        }

        UASSERT(65, pST->language==language);

        // no number may be in two tables
        if ((firstId <= pST->firstId && lastId >= pST->firstId) || (firstId >= pST->firstId && lastId <= pST->lastId)
                || (firstId <= pST->lastId && lastId >= pST->lastId) || (firstId <= pST->firstId && lastId >= pST->lastId)) {
            return false;
        }

        ppST = &pST->pNext;
        pST = *ppST;
    }

    *ppST = pNewStringTable;
    pNewStringTable->pNext = NULL;

    return true;
}

/*
================
StringTableRemove
================
*/
bool StringTableRemove(sStringTable *pToFreeStringTable)
{
    sStringTable *pST;
    sStringTable **ppST;
    int language;

    language = pToFreeStringTable->language;
    UASSERT(96, language>=LANGUAGE_ENGLISH && language<LANGUAGE_MAX);

    ppST = &gStringTableVar.pLang[language];
    pST = *ppST;
    while (pST) {
        if (pST == pToFreeStringTable) {
            *ppST = pST->pNext;
            pST->pNext = NULL;
            return true;
        }

        ppST = &pST->pNext;
        pST = *ppST;
    }

    return false;
}

/*
================
StringTableSetLanguage
================
*/
int StringTableSetLanguage(int language)
{
    int oldLang;

    UASSERT(123, language>=LANGUAGE_ENGLISH && language<LANGUAGE_MAX);

    oldLang = gStringTableVar.activeLanguage;
    gStringTableVar.activeLanguage = language;

    return oldLang;
}

/*
================
StringTableGetStringEx
================
*/
char *StringTableGetStringEx(int ids, int language)
{
    sStringTable *pST;
    char *pString;
    int index;

    pST = gStringTableVar.pLang[language];
    while (pST) {
        if (pST->firstId <= ids && pST->lastId >= ids) {
            index = ids - pST->firstId;
            pString = pST->pStringTable[index];
            return pString;
        }
        pST = pST->pNext;
    }

    return NULL;
}

/*
================
StringTableGetString
================
*/
char *StringTableGetString(int ids)
{
    return StringTableGetStringEx(ids, gStringTableVar.activeLanguage);
}

/*
================
StringTableGetUnicodeString
================
*/
int StringTableGetUnicodeString(int ids, unsigned short *pUnicodeStringOut, int unicodeLen)
{
    char *pstr;

    pstr = StringTableGetStringEx(ids, gStringTableVar.activeLanguage);
    if (!pstr) {
        *pUnicodeStringOut = 0;
        return 0;
    }
    return MBSToUnicode(pstr, pUnicodeStringOut, unicodeLen);
}
