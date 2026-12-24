// ClothCreate.c -- open. It belongs in XG4/CODE/MAIN/src/cloth.c
//
// Differs: 15 of 1115 instructions, all in the sum for numSprings: the original adds the last -2 inside the last product (li -2; addu) and doubles zDim / zSize - 1 instead of xDim / xSize - 1.
// Tried: about 40 forms of the sum: (x + 1) and (z + 1) as groups, * 2, << 1, - 2, + ~1, casts to int. The compiler moves the -2 to the front of the sum each time.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

/*
================
ClothCreate
================
*/
void ClothCreate(sCloth *pCloth, f32 xStart, f32 xDim, f32 xSize, f32 zStart, f32 zDim, f32 zSize)
{
    sClothParticle *pPart;
    sClothVertex *pVert;
    float x;
    float z;
    u32 i;
    u32 j;
    u32 springIndex;
    sClothParticle *pPart0;
    sClothParticle *pPart1;

    pCloth->numXParticles = (unsigned int) xDim / (unsigned int) xSize + 1;
    pCloth->numZParticles = (unsigned int) zDim / (unsigned int) zSize + 1;
    pCloth->numParticles = ((unsigned int) xDim / (unsigned int) xSize + 1)
            * ((unsigned int) zDim / (unsigned int) zSize + 1);
    pCloth->numSprings = 4 * ((unsigned int) xDim / (unsigned int) xSize) * ((unsigned int) zDim / (unsigned int) zSize) + (((unsigned int) xDim / (unsigned int) xSize) + 1)
            + (((unsigned int) zDim / (unsigned int) zSize) + 1)
            + ((((unsigned int) xDim / (unsigned int) xSize) - 1) * ((((unsigned int) zDim / (unsigned int) zSize) - 1) * 2) - 2);

    pPart = pCloth->pGrid = malloc(pCloth->numParticles * 96);
    UASSERT(130, pPart!=NULL);

    memset(pCloth->pGrid, 0, pCloth->numParticles * 96);
    pVert = pCloth->pGridVlist = malloc(pCloth->numParticles * 32);
    UASSERT(134, pVert!=NULL);

    for (z = zStart; zStart + zDim >= z; z += zSize) {
        for (x = xStart; xStart + xDim >= x; x += xSize) {
            pPart->pVert = pVert;

            pVert->pos.x = x;
            pVert->pos.y = 0.0f;
            pVert->pos.z = z;

            pVert->uv.y = 1.0f - (x - xStart) / xDim;
            pVert->uv.x = (z - zStart) / zDim;

            pVert->norm.x = 0.0f;
            pVert->norm.y = 1.0f;
            pVert->norm.z = 0.0f;

            pPart->numSprings = 0;
            memset(pPart->aSprings, 0, sizeof(pPart->aSprings));

            pPart->f.x = 0.0f;
            pPart->f.y = 0.0f;
            pPart->f.z = 0.0f;

            pPart->v.x = 0.0f;
            pPart->v.y = 0.0f;
            pPart->v.z = 0.0f;

            if (x == xStart) {
                pPart->lock = 1;
            }

            pPart++;
            pVert++;
        }
    }

    pCloth->pSprings = malloc(pCloth->numSprings * 28);
    UASSERT(177, pCloth->pSprings!=NULL);
    springIndex = 0;

    for (j = 0; j < pCloth->numZParticles - 1; j++) {
        for (i = 0; i < pCloth->numXParticles - 1; i++) {
            pPart0 = pCloth->pGrid + pCloth->numXParticles * j + i;

            pPart1 = pCloth->pGrid + pCloth->numXParticles * j + (i + 1);
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pCloth->pSprings[springIndex].type = 1;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;

            pPart1 = pCloth->pGrid + pCloth->numXParticles * (j + 1) + i;
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pCloth->pSprings[springIndex].type = 1;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;

            pPart1 = pCloth->pGrid + pCloth->numXParticles * (j + 1) + (i + 1);
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pCloth->pSprings[springIndex].type = 2;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;

            pPart0 = pCloth->pGrid + pCloth->numXParticles * (j + 1) + i;
            pPart1 = pCloth->pGrid + pCloth->numXParticles * j + (i + 1);
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pCloth->pSprings[springIndex].type = 2;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;
        }
    }
    for (j = 0; j < pCloth->numZParticles - 2; j++) {
        for (i = 0; i < pCloth->numXParticles - 2; i++) {
            pPart0 = pCloth->pGrid + pCloth->numXParticles * j + i;

            pPart1 = pCloth->pGrid + pCloth->numXParticles * j + (i + 2);
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].type = 3;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;

            pPart1 = pCloth->pGrid + pCloth->numXParticles * (j + 2) + i;
            pCloth->pSprings[springIndex].pPart0 = pPart0;
            pCloth->pSprings[springIndex].pPart1 = pPart1;
            pCloth->pSprings[springIndex].type = 3;
            pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

            springIndex++;
        }
    }
    for (j = 0; j < pCloth->numZParticles - 1; j++) {
        pPart0 = pCloth->pGrid + pCloth->numXParticles * j + (pCloth->numXParticles - 1);
        pPart1 = pCloth->pGrid + pCloth->numXParticles * (j + 1) + (pCloth->numXParticles - 1);
        pCloth->pSprings[springIndex].pPart0 = pPart0;
        pCloth->pSprings[springIndex].pPart1 = pPart1;
        pCloth->pSprings[springIndex].type = 3;
        pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

        springIndex++;
    }

    for (i = 0; i < pCloth->numXParticles - 1; i++) {
        pPart0 = pCloth->pGrid + pCloth->numXParticles * (pCloth->numZParticles - 1) + i;
        pPart1 = pCloth->pGrid + pCloth->numXParticles * (pCloth->numZParticles - 1) + (i + 1);
        pCloth->pSprings[springIndex].pPart0 = pPart0;
        pCloth->pSprings[springIndex].pPart1 = pPart1;
        pCloth->pSprings[springIndex].type = 3;
        pPart0->aSprings[pPart0->numSprings++] = &pCloth->pSprings[springIndex];

        springIndex++;
    }

    for (i = 0; i < pCloth->numSprings; i++) {
        sVec3 v;

        v.x = pCloth->pSprings[i].pPart1->pVert->pos.x - pCloth->pSprings[i].pPart0->pVert->pos.x;
        v.y = pCloth->pSprings[i].pPart1->pVert->pos.y - pCloth->pSprings[i].pPart0->pVert->pos.y;
        v.z = pCloth->pSprings[i].pPart1->pVert->pos.z - pCloth->pSprings[i].pPart0->pVert->pos.z;

        pCloth->pSprings[i].orgLen = Vec3_Len(&v);
    }

    Vec3_Normalise(&pCloth->windDirection);
}
