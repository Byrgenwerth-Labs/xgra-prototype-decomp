// anim_render_ps2.c -- draws a skinned model in the pose of its skeleton (PS2)

#include "common.h"
#include "maths/inc/vecmat.h"
#include "x/inc/xdma_ps2.inl"
#include "anim_internal_ps2.h"

s32 gRP2 = 0;

/*
================
AnimRender
================
*/
void AnimRender(sAnimSkin *pSkin, sAnimOutput *pAnimOut, sXMD **ppXMDC)
{
    sAnimSkinMaterial *pMtl;
    sAnimSkinVertPos *pVtx;
    sMat44 *pMat;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sMat44 *pMat2;    // unused as well
    sVec4 *pPos;    // unused as well
    sVec4 *pPos2;    // unused as well
    s32 mtl;
    s32 vtx;
    sVec4 vec1;    // unused as well
    sVec4 vec2;    // unused as well
    u32 vtxCount = 0;
    u32 *pColours = NULL;
    u32 *pColPtr = NULL;
    s32 doLighting;
    sVec4 *pVertF;
    sVec4 *pNormF;
    sVec4 vt1;    // unused as well
    sVec4 vt2;    // unused as well
    sXMD *pXMD;
    sXMD *paXMD[2];
    void *pD;
    sXMDMat *pXMDMtl;
    s32 oldBone;
    s32 oldParent;
    bool bRGB2;

    pD = NULL;

    oldBone = -2;
    oldParent = -2;
    bRGB2 = false;

    doLighting = XIsEnabled(X_LIGHTING);

    paXMD[0] = NULL;
    paXMD[1] = NULL;
    {
        u32 size;

        size = (((pSkin->numMaterials - 1) * 4 + 39) & 0xFFFFFFF0) + pSkin->numMaterials * 96;
        for (mtl = 0; mtl < pSkin->numMaterials; mtl++) {
            pMtl = pSkin->pMaterials[mtl];
            size += ((pMtl->numVerts * 16 + 15) & 0xFFFFFFF0) * 2;
        }

        pD = XMemAlloc(size);

        pXMD = pD;

        pD = (void *) ((int) pD + (((pSkin->numMaterials - 1) * 4 + 39) & 0xFFFFFFF0));

        pXMD->materials = pSkin->numMaterials;

        for (mtl = 0; mtl < pSkin->numMaterials; mtl++) {
            pMtl = pSkin->pMaterials[mtl];

            pXMDMtl = pD;

            pXMDMtl->numPasses = 1;
            pXMDMtl->vertices = pMtl->numVerts;
            pXMDMtl->selfIllumination = 0.0f;

            pXMDMtl->pass[0].pTexture = pMtl->pTexture[0];
            pXMDMtl->pass[0].blend = X_BLEND_NONE;
            pXMDMtl->pass[0].texCoordMode = X_TEXCOORD_PASS_THRU;

            pD = (void *) ((int) pD + 96);

            pXMDMtl->pXYZ = pD;
            pD = (void *) ((int) pD + ((pMtl->numVerts * 16 + 15) & 0xFFFFFFF0));
            pXMDMtl->pNorm = pD;
            pD = (void *) ((int) pD + ((pMtl->numVerts * 16 + 15) & 0xFFFFFFF0));

            pXMDMtl->pUV[0] = (f32 *) pMtl->pUV;

            if (pMtl->pRGB[0]) {
                pXMDMtl->pRGB = (f32 *) pMtl->pRGB[0];
            }

            pXMD->pMaterialList[mtl] = pXMDMtl;
        }

        pXMD->flags = 0x20000;
        pXMD->triangles = 0;
        pXMD->vertices = 0;
        pXMD->pFixups = NULL;
        pXMD->materials = pSkin->numMaterials;

        paXMD[0] = pXMD;
    }
    {
        u32 size;

        size = (((pSkin->numMaterials - 1) * 4 + 39) & 0xFFFFFFF0) + pSkin->numMaterials * 96;

        pD = XMemAlloc(size);

        pXMD = pD;

        pD = (void *) ((int) pD + (((pSkin->numMaterials - 1) * 4 + 39) & 0xFFFFFFF0));

        pXMD->materials = pSkin->numMaterials;

        for (mtl = 0; mtl < pSkin->numMaterials; mtl++) {
            pMtl = pSkin->pMaterials[mtl];
            pMtl = pSkin->pMaterials[mtl];

            pXMDMtl = pD;

            pXMDMtl->numPasses = 1;
            pXMDMtl->vertices = pMtl->numVerts;
            pXMDMtl->selfIllumination = 0.0f;

            pXMDMtl->pass[0].pTexture = pMtl->pTexture[1];
            pXMDMtl->pass[0].blend = X_BLEND_ALPHACHANNEL;
            pXMDMtl->pass[0].texCoordMode = X_TEXCOORD_PASS_THRU;

            pD = (void *) ((int) pD + 96);

            pXMDMtl->pXYZ = paXMD[0]->pMaterialList[mtl]->pXYZ;
            pXMDMtl->pNorm = paXMD[0]->pMaterialList[mtl]->pNorm;
            pXMDMtl->pUV[0] = paXMD[0]->pMaterialList[mtl]->pUV[0];

            if (pMtl->pRGB[1]) {
                pXMDMtl->pRGB = (f32 *) pMtl->pRGB[1];
                bRGB2 = true;
            }

            pXMD->pMaterialList[mtl] = pXMDMtl;
        }

        pXMD->flags = 0x20000;
        pXMD->triangles = 0;
        pXMD->vertices = 0;
        pXMD->pFixups = NULL;

        pXMD->materials = pSkin->numMaterials;

        paXMD[1] = pXMD;
    }

    if (pAnimOut) {
        for (mtl = 0; mtl < pSkin->numMaterials; mtl++) {
            pMtl = pSkin->pMaterials[mtl];
            pVertF = (sVec4 *) pXMD->pMaterialList[mtl]->pXYZ;
            pNormF = (sVec4 *) pXMD->pMaterialList[mtl]->pNorm;

            vtxCount += pMtl->numVerts;

            for (vtx = 0; vtx < pMtl->numVerts; vtx++) {
                pVtx = &pMtl->pVertPos[vtx];

                if (pVtx->weight == 1.0f) {
                    AnimMulLoadMat(&pAnimOut->aMat[pVtx->boneIdx]);
                    AnimMul(pVtx, &pVertF[vtx], &pNormF[vtx]);
                } else {
                    AnimMulLoadMat(&pAnimOut->aMat[pVtx->boneIdx]);
                    AnimMulLoadPar(&pAnimOut->aMat[pVtx->parentIdx]);
                    AnimBlend(pVtx, &pVertF[vtx], &pNormF[vtx]);
                }
            }
        }
    }

    if (ppXMDC) {
        *ppXMDC = paXMD[0];
    }
    XRenderObject(paXMD[0]);

    if (bRGB2) {
        if (ppXMDC) {
            ppXMDC[1] = paXMD[1];
        }
        XRenderObject(paXMD[1]);
    }

    if (pColours) {
        MemDEBUGBlockFree((memHandle *) &pColours, __FILE__, 315);
    }
}
