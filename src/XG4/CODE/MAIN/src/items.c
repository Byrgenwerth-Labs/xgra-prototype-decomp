// items.c -- the weapons and power-ups that each bike carries

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"

sItemsClass gItemsVar;

/*
================
ItemsInit
================
*/
void ItemsInit(void *pRes)
{
    sItemsClass *pItemsVars = &gItemsVar;
    s32 ct;
    s32 *pCur;

    gItemsVar.pItems = pRes;
    UASSERT(87, pRes);

    pCur = &pItemsVars->pItems->pPrimary->weapon;

    for (ct = 0; ct < pItemsVars->pItems->pPrimary->num; ct++) {
        pItemsVars->primaryList[ct] = *pCur;
        pCur++;
    }

    pCur = &pItemsVars->pItems->pSecondary->weapon;

    for (ct = 0; ct < pItemsVars->pItems->pSecondary->num; ct++) {
        pItemsVars->secondaryList[ct] = *pCur;
        pCur++;
    }

    pItemsVars->activateTime = 0.0f;
}

/*
================
ItemsTerm
================
*/
void ItemsTerm(void)
{
}

/*
================
ItemsAdd
================
*/
void ItemsAdd(sItems *pItems, s32 cycleNum, s32 type, f32 time)
{
    s32 which = -1;

    if (type == 0) {
        ItemsUpdateLevel(pItems, cycleNum);
    }

    if (type == 1) {
        if (pItems->which == 1) {
            if (pItems->next != -1) {
                if (pItems->pSecondary) {
                    if (pItems->pSecondary->pWeapon) {
                        if (pItems->pSecondary->pWeapon->type == 15) {
                            WeaponRemove(pItems->pSecondary, time);
                            pItems->secondaryActive = 0;
                        }
                    }
                }

                pItems->secondaryHeld = pItems->next;

                pItems->next = -1;

                pItems->points = 0;

                pItems->which = -1;
            }
        }
    }
}

/*
================
ItemsSecondarySelect
================
*/
void ItemsSecondarySelect(sItems *pItems, s32 cycleNum, void *pInput, f32 time)
{
    sCycleInput *pCycleInput = pInput;
    s32 selectWeapon = 0;

    UASSERT(189, pCycleInput);

    if (pItems->secondaryActive) {
        return;
    }

    if (pItems->secondaryHeld == 15 || (pCycleInput->fireSecondary & 2)) {
        selectWeapon = 1;
    }

    if (selectWeapon) {
        if (pItems->secondaryHeld != -1) {
            if (pItems->secondaryHeld >= 21) {    // power-ups; see ItemsDebugName
                if (pItems->secondaryHeld == 23) {    // double hit
                    pItems->doubleHit = 1;

                    if (pItems->pPrimary->pWeapon) {
                        pItems->pPrimary->pWeapon->doubleHit = 1;
                        pItems->pPrimary->pWeapon->doubleHitTime = time + 10000.0f;
                    }

                    pItems->pPrimary->doubleHit = 1.0f;
                    pItems->pPrimary->doubleHitTime = time + 10000.0f;
                }

                if (pItems->secondaryHeld == 24) {    // quad damage
                    pItems->quad = 1;

                    if (pItems->pPrimary->pWeapon) {
                        pItems->pPrimary->pWeapon->quad = 1;
                        pItems->pPrimary->pWeapon->quadTime = time + 10000.0f;
                    }
                    pItems->pPrimary->quad = 1.0f;
                    pItems->pPrimary->quadTime = time + 10000.0f;
                }

                if (pItems->secondaryHeld == 21) {    // full shield
                    sCycle *pCycle = CycleGetCycle(cycleNum);

                    UASSERT(250, pCycle);

                    pItems->fullShield = 1;
                    pItems->fullShieldTimeStep = time + 100.0f;
                }

                if (pItems->secondaryHeld == 22) {    // speed increase
                    sCycle *pCycle = CycleGetCycle(cycleNum);

                    UASSERT(259, pCycle);

                    pItems->speedIncrease = 1;
                    pItems->speedIncreaseTime = time + 10000.0f;
                    pItems->speedIncreaseTimeStep = time + 100.0f;
                }
                if (pItems->secondaryHeld == 26) {    // invincible
                    sCycle *pCycle = CycleGetCycle(cycleNum);

                    UASSERT(268, pCycle);

                    pItems->invincible = 1.0f;
                    pItems->invincibleTime = time + 5000.0f;
                }
            } else {
                if (pItems->pSecondary) {
                    pItems->pSecondary = WeaponHeldRemove(pItems->pSecondary, pItems->pSecondary->type);
                }
                UASSERT(282, !pItems->pSecondary);

                pItems->pSecondary = WeaponHeldAdd(NULL, pItems->secondaryHeld, cycleNum);
            }
            pItems->secondaryActive = 1;
        }
    }
}

/*
================
ItemsUpdateLevel
================
*/
void ItemsUpdateLevel(sItems *pItems, s32 cycleNum)
{
    if (pItems->level < 2) {
        pItems->level++;
        if (pItems->level >= 2) {
            pItems->level = 2;
        }

        if (pItems->pPrimary) {
            pItems->pPrimary = WeaponHeldRemove(pItems->pPrimary, pItems->pPrimary->type);
        }
        UASSERT(313, !pItems->pPrimary);

        pItems->pPrimary = WeaponHeldAdd(NULL, pItems->whichPrimary + pItems->level, cycleNum);

        pItems->primaryHeld = pItems->whichPrimary + pItems->level;
    }
}

/*
================
ItemsCycleInit
================
*/
void ItemsCycleInit(sItems *pItems, s32 cycleNum, s32 team)
{
    pItems->points = 0;
    pItems->next = -1;

    pItems->pPrimary = NULL;
    pItems->pSecondary = NULL;
    pItems->primaryHeld = -1;
    pItems->secondaryHeld = -1;
    pItems->secondaryActive = 0;

    pItems->level = 0;

    pItems->quad = 0;
    pItems->doubleHit = 0;
    pItems->which = 0;

    pItems->fullShield = 0;
    pItems->fullShieldTimeStep = 0.0f;
    pItems->speedIncrease = 0;
    pItems->speedIncreaseTime = 0.0f;
    pItems->speedIncreaseTimeStep = 0.0f;
    pItems->speedIncreaseValue = 0.0f;
    pItems->invincible = 0.0f;
    pItems->invincibleTime = 0.0f;
    pItems->active = 0;

    switch (team) {
    case XG_TEAM_TERRANOVA:
        pItems->whichPrimary = 12;
        break;
    case XG_TEAM_VIXEN:
        pItems->whichPrimary = 3;
        break;
    case XG_TEAM_PALLUS:
        pItems->whichPrimary = 0;
        break;
    case XG_TEAM_STARCOM:
        pItems->whichPrimary = 12;
        break;
    case XG_TEAM_TALON:
        pItems->whichPrimary = 3;
        break;
    case XG_TEAM_MANTIS:
        pItems->whichPrimary = 0;
        break;
    case XG_TEAM_SCARECROW:
        pItems->whichPrimary = 9;
        break;
    case XG_TEAM_TEMPLAR:
        pItems->whichPrimary = 6;
        break;
    default:
        pItems->whichPrimary = -1;
        break;
    }

    if (team != XG_TEAM_NONE_8) {
        pItems->pPrimary = WeaponHeldAdd(NULL, pItems->whichPrimary + pItems->level, cycleNum);

        pItems->primaryHeld = pItems->whichPrimary + pItems->level;
    } else {
        pItems->pPrimary = NULL;

        pItems->primaryHeld = -1;
    }
}

/*
================
ItemsCycleTerm
================
*/
void ItemsCycleTerm(sItems *pItems)
{
    if (pItems->pPrimary) {
        if (pItems->pPrimary->pWeapon) {
            WeaponRemove(pItems->pPrimary, 0.0f);
        }
    }

    if (pItems->pSecondary) {
        if (pItems->pSecondary->pWeapon) {
            WeaponRemove(pItems->pSecondary, 0.0f);
        }
    }
}

/*
================
ItemsCycleUpdate
================
*/
void ItemsCycleUpdate(sItems *pItems, s32 cycleNum, s32 type, f32 time)
{
    if (type == 0) {
        ItemsAdd(pItems, cycleNum, 0, time);
    }

    if (type == 1) {
        s32 ct;    // unused in the original as well

        if (pItems->points < 12) {
            pItems->points++;
        }

        pItems->next = gItemsVar.secondaryList[pItems->points - 1];

        pItems->which = 1;
    }
}

/*
================
ItemsDebug
================
*/
void ItemsDebug(s32 cycleNum, s32 emulate)
{
    s32 cx;
    s32 cy;
    char buffer[80];
    sCycle *pCycle;

    pCycle = &gCycleVar.cycle[cycleNum];

    ConSetFont(gFontVar.pResidentFonts->ppFontList[0]);
    FontSetWidthScale(0.5f);
    FontSetColour(0xFF80FFFF);
    FontSetHorizSpacing(-4);
    cx = 1;
    cy = 1;

    ItemsDebugName(pCycle->items.primaryHeld, buffer);
    ConPrintf(cx, cy, false, "PRIMARY   HELD:", pCycle->items.level);
    ConPrintf(cx + 24, cy, false, buffer);
    cy++;

    ItemsDebugName(pCycle->items.secondaryHeld, buffer);
    ConPrintf(cx, cy, false, "PTS %d, SECONDARY HELD:", pCycle->items.points);
    ConPrintf(cx + 24, cy, false, buffer);
    ItemsDebugName(pCycle->items.next, buffer);
    ConPrintf(cx + 34, cy, false, "NEXT:");
    ConPrintf(cx + 40, cy, false, buffer);
}

/*
================
ItemsDebugName
================
*/
void ItemsDebugName(s32 itemNum, char *buffer)
{
    switch (itemNum) {
    case 0:
        strcpy(buffer, "CANNON1");
        break;
    case 1:
        strcpy(buffer, "CANNON2");
        break;
    case 2:
        strcpy(buffer, "CANNON3");
        break;
    case 3:
        strcpy(buffer, "ROCKET1");
        break;
    case 4:
        strcpy(buffer, "ROCKET2");
        break;
    case 5:
        strcpy(buffer, "ROCKET3");
        break;
    case 6:
        strcpy(buffer, "BOMB1");
        break;
    case 7:
        strcpy(buffer, "BOMB2");
        break;
    case 8:
        strcpy(buffer, "BOMB3");
        break;
    case 9:
        strcpy(buffer, "ELECTRICAL1");
        break;
    case 10:
        strcpy(buffer, "ELECTRICAL2");
        break;
    case 11:
        strcpy(buffer, "ELECTRICAL3");
        break;
    case 12:
        strcpy(buffer, "ENERGY1");
        break;
    case 13:
        strcpy(buffer, "ENERGY2");
        break;
    case 14:
        strcpy(buffer, "ENERGY3");
        break;
    case 15:
        strcpy(buffer, "DEATHSTRIKE");
        break;
    case 16:
        strcpy(buffer, "ROBOHUNTER");
        break;
    case 17:
        strcpy(buffer, "LEECH");
        break;
    case 18:
        strcpy(buffer, "RAPIER");
        break;
    case 19:
        strcpy(buffer, "SMOKEBURST");
        break;
    case 20:
        strcpy(buffer, "MINES");
        break;
    case 21:
        strcpy(buffer, "FULLSHIELD");
        break;
    case 22:
        strcpy(buffer, "SPEEDINCREASE");
        break;
    case 23:
        strcpy(buffer, "DOUBLEHIT");
        break;
    case 24:
        strcpy(buffer, "QUAD");
        break;
    case 25:
        strcpy(buffer, "PREDATOR");
        break;
    case 26:
        strcpy(buffer, "INVINCIBLE");
        break;
    case -1:
        strcpy(buffer, "NONE");
        break;
    default:
        UASSERT(597, 0);
        break;
    }
}
