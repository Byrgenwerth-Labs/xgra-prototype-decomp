// cloth.c -- a cloth of particles and springs

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "xg4camera.h"
#include "utility.h"
#include "xai.h"

/*
================
ClothDestroy
================
*/
void ClothDestroy(sCloth *pCloth)
{
    free(pCloth->pGrid);
    free(pCloth->pGridVlist);
    free(pCloth->pSprings);
}

/*
================
ClothUpdate
================
*/
void ClothUpdate(sCloth *pCloth, f32 timeDelta)
{
    u32 i;
    u32 j;
    u32 dt;
    float oneOverT;

    dt = timeDelta < 1.0f ? 1 : (unsigned int) timeDelta;
    oneOverT = 1.0f / dt;

    for (i = 0; i < pCloth->numParticles; i++) {
        sClothParticle *pPart = &pCloth->pGrid[i];

        if (pPart->lock) {
            continue;
        }
        pPart->v.x += dt * pPart->f.x * (1.0f / 9000.0f);
        pPart->v.y += dt * pPart->f.y * (1.0f / 9000.0f);
        pPart->v.z += dt * pPart->f.z * (1.0f / 9000.0f);

        pPart->pVert->pos.x += dt * pPart->v.x;
        pPart->pVert->pos.y += dt * pPart->v.y;
        pPart->pVert->pos.z += dt * pPart->v.z;
    }

    for (j = 0; j < 2; j++) for (i = 0; i < pCloth->numSprings; i++) {
        sClothSpring *pSpring = &pCloth->pSprings[i];
        sVec3 n;
        sVec3 m;
        float len;
        float a;
        float maxLen;

        n.x = pSpring->pPart1->pVert->pos.x - pSpring->pPart0->pVert->pos.x;
        n.y = pSpring->pPart1->pVert->pos.y - pSpring->pPart0->pVert->pos.y;
        n.z = pSpring->pPart1->pVert->pos.z - pSpring->pPart0->pVert->pos.z;

        len = (pSpring->orgLen * pSpring->orgLen + Vec3_Dot(&n, &n)) / (pSpring->orgLen * 2.0f);
        a = 1.0f / len;
        n.x *= a;
        n.y *= a;
        n.z *= a;

        if (pSpring->type == 1 || pSpring->type == 2) {
            maxLen = pSpring->orgLen;

            if (len > maxLen) {
                a = len - maxLen;

                if (!pSpring->pPart0->lock) {
                    if (!pSpring->pPart1->lock) {
                        a *= 0.5f;

                        m.x = n.x * a;
                        m.y = n.y * a;
                        m.z = n.z * a;

                        pSpring->pPart0->pVert->pos.x += m.x;
                        pSpring->pPart0->pVert->pos.y += m.y;
                        pSpring->pPart0->pVert->pos.z += m.z;

                        pSpring->pPart1->pVert->pos.x -= m.x;
                        pSpring->pPart1->pVert->pos.y -= m.y;
                        pSpring->pPart1->pVert->pos.z -= m.z;

                        m.x *= oneOverT;
                        m.y *= oneOverT;
                        m.z *= oneOverT;

                        pSpring->pPart0->v.x += m.x;
                        pSpring->pPart0->v.y += m.y;
                        pSpring->pPart0->v.z += m.z;

                        pSpring->pPart1->v.x -= m.x;
                        pSpring->pPart1->v.y -= m.y;
                        pSpring->pPart1->v.z -= m.z;

                        len = maxLen;
                    } else {
                        m.x = n.x * a;
                        m.y = n.y * a;
                        m.z = n.z * a;

                        pSpring->pPart0->pVert->pos.x += m.x;
                        pSpring->pPart0->pVert->pos.y += m.y;
                        pSpring->pPart0->pVert->pos.z += m.z;

                        m.x *= oneOverT;
                        m.y *= oneOverT;
                        m.z *= oneOverT;

                        pSpring->pPart0->v.x += m.x;
                        pSpring->pPart0->v.y += m.y;
                        pSpring->pPart0->v.z += m.z;

                        len = maxLen;
                    }
                    continue;
                }
                if (!pSpring->pPart1->lock) {
                    m.x = n.x * a;
                    m.y = n.y * a;
                    m.z = n.z * a;

                    pSpring->pPart1->pVert->pos.x -= m.x;
                    pSpring->pPart1->pVert->pos.y -= m.y;
                    pSpring->pPart1->pVert->pos.z -= m.z;

                    m.x *= oneOverT;
                    m.y *= oneOverT;
                    m.z *= oneOverT;

                    pSpring->pPart1->v.x -= m.x;
                    pSpring->pPart1->v.y -= m.y;
                    pSpring->pPart1->v.z -= m.z;

                    len = maxLen;
                }
            }
        }
    }

    for (i = 0; i < pCloth->numParticles; i++) {
        pCloth->pGrid[i].f.x = -pCloth->pGrid[i].v.x;
        pCloth->pGrid[i].f.y = -pCloth->pGrid[i].v.y;
        pCloth->pGrid[i].f.z = -pCloth->pGrid[i].v.z;

        if (pCloth->gravity != 0.0f) {
            pCloth->pGrid[i].f.y -= pCloth->gravity;
        }

        if (pCloth->gravity != 0.0f) {
            sVec3 u;
            float f;

            u.x = pCloth->windSpeed * pCloth->windDirection.x - pCloth->pGrid[i].v.x;
            u.y = pCloth->windSpeed * pCloth->windDirection.y - pCloth->pGrid[i].v.y;
            u.z = pCloth->windSpeed * pCloth->windDirection.z - pCloth->pGrid[i].v.z;

            f = Vec3_Dot(&u, &pCloth->pGrid[i].pVert->norm) * 0.25f;

            pCloth->pGrid[i].f.x += f * pCloth->pGrid[i].pVert->norm.x;
            pCloth->pGrid[i].f.y += f * pCloth->pGrid[i].pVert->norm.y;
            pCloth->pGrid[i].f.z += f * pCloth->pGrid[i].pVert->norm.z;
        }
    }

    for (i = 0; i < pCloth->numSprings; i++) {
        sClothSpring *pSpring = &pCloth->pSprings[i];
        sVec3 n;
        sVec3 m;
        float len;
        float a;

        n.x = pSpring->pPart1->pVert->pos.x - pSpring->pPart0->pVert->pos.x;
        n.y = pSpring->pPart1->pVert->pos.y - pSpring->pPart0->pVert->pos.y;
        n.z = pSpring->pPart1->pVert->pos.z - pSpring->pPart0->pVert->pos.z;

        len = (pSpring->orgLen * pSpring->orgLen + Vec3_Dot(&n, &n)) / (pSpring->orgLen * 2.0f);
        a = 1.0f / len;
        n.x *= a;
        n.y *= a;
        n.z *= a;

        memcpy(&pSpring->v, &n, sizeof(n));

        a = (len - pSpring->orgLen) * 0.5f;

        m.x = n.x * a;
        m.y = n.y * a;
        m.z = n.z * a;

        pSpring->pPart1->f.x -= m.x;
        pSpring->pPart1->f.y -= m.y;
        pSpring->pPart1->f.z -= m.z;

        pSpring->pPart0->f.x += m.x;
        pSpring->pPart0->f.y += m.y;
        pSpring->pPart0->f.z += m.z;
    }

    for (j = 0; j < pCloth->numZParticles - 1; j++) {
        for (i = 0; i < pCloth->numXParticles - 1; i++) {
            sClothParticle *pPart = pCloth->pGrid + pCloth->numXParticles * j + i;

            Vec3_Cross(&pPart->pVert->norm, &pPart->aSprings[1]->v, &pPart->aSprings[0]->v);
            Vec3_Normalise(&pPart->pVert->norm);
        }
    }
}

/*
================
ClothRender
================
*/
void ClothRender(sCloth *pCloth)
{
    sClothParticle *pPart;
    u32 i;
    u32 j;

    XSetTexture(0, gLevelVar.pLevelRes->pFlag);

    XBegin(X_TRIANGLE_STRIP);

    for (j = 0; j < pCloth->numZParticles - 1; j++) {
        for (i = 0; i < pCloth->numXParticles - 1; i++) {
            pPart = pCloth->pGrid + pCloth->numXParticles * j + i;
            XColor(20, 20, 20, 255);
            XTexCoord(0, pPart->pVert->uv.x, pPart->pVert->uv.y);
            XNormal(pPart->pVert->norm.x, pPart->pVert->norm.y, pPart->pVert->norm.z);
            XVertex(pPart->pVert->pos.x, pPart->pVert->pos.y, pPart->pVert->pos.z);

            pPart = pCloth->pGrid + pCloth->numXParticles * (j + 1) + i;
            XColor(20, 20, 20, 255);
            XTexCoord(0, pPart->pVert->uv.x, pPart->pVert->uv.y);
            XNormal(pPart->pVert->norm.x, pPart->pVert->norm.y, pPart->pVert->norm.z);
            XVertex(pPart->pVert->pos.x, pPart->pVert->pos.y, pPart->pVert->pos.z);
        }
    }

    XEnd();
}

s32 gClothCreated = 0;

sVec3 gClothPos = { 0.0f };

/*
================
ClothTestUpdate
================
*/
void ClothTestUpdate(u64 frameTime)
{
    {
        sLightingDynData lightData;    // unused in the original as well: the debug info and the stack frame have it
        f32 timeDelta;    // unused as well
        sVec3 min;    // unused as well
        sVec3 max;    // unused as well
        s32 i;    // unused as well
    }
}

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sCloth gCloth;

sMat33 gClothMat;
