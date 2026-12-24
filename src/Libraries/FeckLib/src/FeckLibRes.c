// FeckLibRes.c -- loads the files of the menus: the project and its texts

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"
#include "utility/inc/Utility.h"

sFeckLibResClass gFeckLibResVar;

sXTexture **gppTVTextures = NULL;

/*
================
FeckLibResInit
================
*/
void FeckLibResInit(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(79, pG->bInitialised == FALSE, "Error: FeckLibRes Already Initialised!");

    pG->bInitialised = true;

    memset(pG->pSTCResources, 0, sizeof(pG->pSTCResources));
}

/*
================
FeckLibResTerm
================
*/
void FeckLibResTerm(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(91, pG->bInitialised == TRUE, "Error: FeckLibRes Not Initialised!");

    FeckLibResSTCFreeAll();

    FeckLibResFree();

    pG->bInitialised = false;
}

/*
================
FeckLibResLoad
================
*/
bool FeckLibResLoad(char *pFilename)
{
    sFeckLibResClass *pG = &gFeckLibResVar;
    bool bLoaded;

    UASSERTTEXT(107, pG->bInitialised == TRUE, "Error: FeckLibRes Not Initialised!");

    bLoaded = ResLoad(pFilename, (void **) &pG->pFeckProject, 0xFFFFFFFF);

    FeckLibSetCurrentMenu(FeckLibResGetStartMenuIdx());

    if (pG->pFeckProject->m_altY == 61) {
        ResLoad("TVBodge.txl", (void **) &gppTVTextures, 0xFFFFFFFF);
    }

    gFeckLibVar.bMenuChanged = true;
    return bLoaded;
}

/*
================
FeckLibResAttachProject
================
*/
void FeckLibResAttachProject(sFeckProject *pProject)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(129, pG->bInitialised == TRUE, "Error: FeckLibRes Not Initialised!");

    pG->pFeckProject = pProject;
}

/*
================
FeckLibResFree
================
*/
void FeckLibResFree(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(138, pG->bInitialised == TRUE, "Error: FeckLibRes Not Initialised!");

    if (gppTVTextures) {
        ResFree((void **) &gppTVTextures);
    }
    if (pG->pFeckProject) {
        ResFree((void **) &pG->pFeckProject);
    }
}

/*
================
FeckLibResSTCLoad
================
*/
bool FeckLibResSTCLoad(char *pFilename)
{
    sFeckLibResClass *pG = &gFeckLibResVar;
    sStringTable *pRes = NULL;

    UASSERTTEXT(156, pG->bInitialised == TRUE, "Error: FeckLibRes Not Initialised!");

    if (ResLoad(pFilename, (void **) &pRes, 0xFFFFFFFF)) {
        sStringTable *pTable;
        s32 i;

        for (i = 0; i < 4; i++) {
            if (!pG->pSTCResources[i]) {
                pG->pSTCResources[i] = (s32 *) pRes;
                break;
            }
        }

        while ((pTable = (sStringTable *) *((s32 *) pRes)++) != NULL) {
            StringTableAdd(pTable);
        }
    }

    return false;
}

/*
================
FeckLibResSTCFreeAll
================
*/
void FeckLibResSTCFreeAll(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;
    int i;

    for (i = 0; i < 4; i++) {
        if (pG->pSTCResources[i]) {
            sStringTable *pTable;
            s32 *pRes;

            pRes = pG->pSTCResources[i];

            while ((pTable = (sStringTable *) *pRes++) != NULL) {
                StringTableRemove(pTable);
            }

            ResFree((void **) &pG->pSTCResources[i]);
        }
    }
}

/*
================
FeckLibResGetMenu
================
*/
sFeckMenu *FeckLibResGetMenu(u32 menuIdx)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(212, pG->pFeckProject, "Error: Project not loaded!");

    return pG->pFeckProject->pMenuArray[menuIdx];
}

/*
================
FeckLibResGetStartMenuIdx
================
*/
s32 FeckLibResGetStartMenuIdx(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(221, pG->pFeckProject, "Error: Project not loaded!");

    if (gFeckLibVar.startMenuIdx == -1) {
        return pG->pFeckProject->startMenu;
    } else {
        return gFeckLibVar.startMenuIdx;
    }
}

/*
================
FeckLibResGetMenuFade
================
*/
f32 FeckLibResGetMenuFade(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(239, pG->pFeckProject, "Error: Project not loaded!");

    return pG->pFeckProject->m_menuFade;
}

/*
================
FeckLibResGetOptionFade
================
*/
f32 FeckLibResGetOptionFade(void)
{
    sFeckLibResClass *pG = &gFeckLibResVar;

    UASSERTTEXT(248, pG->pFeckProject, "Error: Project not loaded!");

    return pG->pFeckProject->m_optionFade;
}
