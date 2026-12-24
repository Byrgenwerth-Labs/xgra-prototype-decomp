// XG4Camera.c -- the race's camera modes, and the free camera

#include "common.h"
#include "maths/inc/vecmat.h"
#include "utility.h"
#include "XG4Camera.h"
#include "input/inc/input.h"
#include "maths/inc/plane.h"
#include "xai.h"
#include "maths/inc/qtn.h"

/*
================
XG4CameraInitCamera
================
*/
void XG4CameraInitCamera(int camera)
{
    sXG4Camera *pXG4Camera;

    pXG4Camera = &gXG4CameraVar.XG4Camera[camera];

    memset(pXG4Camera, 0, sizeof(*pXG4Camera));

    pXG4Camera->fov = 55.0f;
    pXG4Camera->aspectRatio = (float) XGetInteger(X_INTEGER_WIDTH) / XGetInteger(X_INTEGER_HEIGHT);

    Mat33_SetIdentity(&pXG4Camera->mat);

    XG4CameraSetMode(camera, XG4CAMERA_MODE_COUNT, 0, NULL, NULL);

    pXG4Camera->bikeCamOffset.x = 0.0f;
    pXG4Camera->bikeCamOffset.y = 1.65f;
    pXG4Camera->bikeCamOffset.z = -4.84002f;

    pXG4Camera->bikeCamDistance = 5.0f;

    pXG4Camera->bikeLagCamScaleX = 0.0315999f;
    pXG4Camera->bikeLagCamScaleY = 0.1f;

    pXG4Camera->bikeCamDir.x = 0.0f;
    pXG4Camera->bikeCamDir.y = -0.1001f;
    pXG4Camera->bikeCamDir.z = 1.0f;

    Mat33_SetIdentity(&pXG4Camera->oldCycleMat);
    pXG4Camera->matrixSlerpRate = 0.4f;
    pXG4Camera->useRenderMat = 0;
}

/*
================
XG4CameraInit
================
*/
void XG4CameraInit(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        XG4CameraInitCamera(i);
    }
    gXG4CameraVar.pSelectionSetHeader = NULL;

    XG4CameraSetFreecamScale(XG4CAMERA_FREECAM_SCALE_NORMAL);

    XG4CameraSetMode(0, XG4CAMERA_MODE_FREECAM, 1, NULL, NULL);
}

/*
================
XG4CameraFollowBike
================
*/
void XG4CameraFollowBike(int cameraNo)
{
    sCycle *pCycle;
    sXG4Camera *pCamera;
    sVec3 relCamOffset;
    sVec3 currCamOffset;
    sVec3 delta;
    sVec3 forwards;
    sVec3 up;
    sVec3 right;
    u32 cycleNo;
    sVec3 *pCyclePos;
    sMat33 *pCycleMat;
    f32 camSwingRatio;
    f32 length;
    sVec3 newPos;
    sQtn qtnOld;
    sQtn qtnNew;

    camSwingRatio = 0.1f;

    pCamera = &gXG4CameraVar.XG4Camera[cameraNo];
    cycleNo = pCamera->cycleNo;
    pCycle = CycleGetCycle(cycleNo);
    if (!pCycle) {
        return;
    }
    pCyclePos = &pCycle->pos;
    if (pCamera->useRenderMat) {
        pCycleMat = pCycle->render.pMat;
    } else {
        pCycleMat = &pCycle->physics.mat;
    }

    if (gXG4CameraVar.debugFlags.bFollowSplineBikes) {
        pCyclePos = &gAIVar.raceAIBikeDetails[cycleNo].pos;
        pCycleMat = &gAIVar.raceAIBikeDetails[cycleNo].mat;
    }

    Qtn_FromMat(&qtnOld, &pCamera->oldCycleMat);
    Qtn_FromMat(&qtnNew, pCycleMat);
    Qtn_Slerp(&qtnNew, &qtnOld, &qtnNew, pCamera->matrixSlerpRate);
    Qtn_ToMat(&pCamera->oldCycleMat, &qtnNew);
    pCycleMat = &pCamera->oldCycleMat;

    Vec3_Copy(&relCamOffset, &pCamera->bikeCamOffset);

    Vec3_Copy(&currCamOffset, &pCamera->currCamOffset);
    Vec3_MulMatTransp(&currCamOffset, &currCamOffset, pCycleMat);

    Vec3_Sub(&delta, &relCamOffset, &currCamOffset);
    delta.x *= pCamera->bikeLagCamScaleX;
    delta.y *= pCamera->bikeLagCamScaleY;
    Vec3_Add(&currCamOffset, &currCamOffset, &delta);

    Vec3_Normalise(&currCamOffset);
    length = Vec3_Len(&relCamOffset);
    Vec3_Scale(&currCamOffset, length);

    Vec3_MulMat(&currCamOffset, &currCamOffset, pCycleMat);
    Vec3_Add(&newPos, &currCamOffset, pCyclePos);

    Vec3_Sub(&delta, &newPos, (sVec3 *) pCamera);
    Vec3_Add((sVec3 *) pCamera, (sVec3 *) pCamera, &delta);

    Vec3_Copy(&pCamera->currCamOffset, &currCamOffset);

    Vec3_MulMat(&forwards, &pCamera->bikeCamDir, pCycleMat);
    Vec3_Normalise(&forwards);
    Vec3_Cross(&right, &forwards, (sVec3 *) &pCycleMat->Yx);
    Vec3_Normalise(&right);
    Vec3_Cross(&up, &right, &forwards);
    Mat33_SetFromVec3(&pCamera->mat, &right, &up, &forwards);
    Mat33_Transpose(&pCamera->mat);
}

/*
================
XG4CameraFreecam2
================
*/
void XG4CameraFreecam2(int cameraNo)
{
    static bool bAutoRoll = true;
    sXG4Camera *pCamera;
    sVec3 xdir;
    sVec3 ydir;
    sVec3 zdir;
    sMat33 m;
    int padNo;
    int x;
    int y;
    float yaw;
    float pitch;
    float roll;
    float strafeX;
    float strafeY;
    float strafeZ;

    pCamera = &gXG4CameraVar.XG4Camera[cameraNo];
    Vec3_Copy(&pCamera->lastPos, (sVec3 *) pCamera);
    padNo = pCamera->freeCamPad;

    x = InputPadGetStick1X(padNo);
    y = InputPadGetStick1Y(padNo);
    ControlsApplyDeadZone(&x, &y);
    yaw = -(float) x / 4000.0f;
    pitch = -(float) y / 4000.0f;
    roll = 0.0f;
    if (bAutoRoll) {
        roll = pCamera->mat.Yx * 0.05f;
    } else {
        if (InputPadIsButtonHeld(padNo, PAD_CROSS) || InputPadIsButtonHeld(padNo, PAD_R3)) {
            roll = x / 4000.0f;
            yaw = 0.0f;
        }
    }

    if (InputPadIsButtonHeld(padNo, PAD_CROSS)) {
        bAutoRoll = false;
    }
    if (InputPadIsButtonHeld(padNo, PAD_SQUARE)) {
        bAutoRoll = true;
    }

    x = InputPadGetStick2X(padNo);
    y = InputPadGetStick2Y(padNo);
    ControlsApplyDeadZone(&x, &y);
    strafeX = x / 500.0f;
    strafeY = y / 500.0f;

    x = (InputPadGetButtonAnalogue(padNo, PAD_L1) >> 1);
    y = (InputPadGetButtonAnalogue(padNo, PAD_R1) >> 1);
    ControlsApplyDeadZone(&x, &y);
    strafeZ = (y - x) / 150.0f;

    strafeX *= fabsf(strafeZ) + 1.0f;
    strafeY *= fabsf(strafeZ) + 1.0f;

    pitch /= fabsf(strafeZ) + 1.0f;
    yaw /= fabsf(strafeZ) + 1.0f;

    Vec3_Set(&xdir, pCamera->mat.Xx, pCamera->mat.Yx, pCamera->mat.Zx);
    Vec3_Set(&ydir, pCamera->mat.Xy, pCamera->mat.Yy, pCamera->mat.Zy);
    Vec3_Set(&zdir, pCamera->mat.Xz, pCamera->mat.Yz, pCamera->mat.Zz);
    Vec3_Scale(&xdir, strafeX);
    Vec3_Scale(&ydir, strafeY);
    Vec3_Scale(&zdir, strafeZ);
    Vec3_AddEq((sVec3 *) pCamera, &xdir);
    Vec3_AddEq((sVec3 *) pCamera, &ydir);
    Vec3_AddEq((sVec3 *) pCamera, &zdir);

    Mat33_SetRotXYZFloat(&m, pitch, yaw, roll);
    Mat33_Mul(&pCamera->mat, &pCamera->mat, &m);

    Vec3_Sub(&pCamera->velocity, (sVec3 *) pCamera, &pCamera->lastPos);
}

/*
================
XG4CameraGameloopUpdate
================
*/
void XG4CameraGameloopUpdate(u32 timeDeltaUS)
{
    int i;

    for (i = 0; i < 8; i++) {
        sCycleInput *pInput;

        pInput = CycleGetInput(i);
        if (pInput && (pInput->changeView & 2 & 0xFF)) {
            switch (gXG4CameraVar.XG4Camera[i].cameraMode) {
            case XG4CAMERA_MODE_FOLLOW_BIKE:
                XG4CameraSetMode(i, XG4CAMERA_MODE_FREECAM, i, NULL, NULL);
                break;
            case XG4CAMERA_MODE_FREECAM:
                XG4CameraSetMode(i, XG4CAMERA_MODE_FREECAM2, i, NULL, NULL);
                break;
            case XG4CAMERA_MODE_FREECAM2:
                XG4CameraSetMode(i, XG4CAMERA_MODE_FOLLOW_BIKE, i, NULL, NULL);
                break;
            }
        }

        switch (gXG4CameraVar.XG4Camera[i].cameraMode) {
        case XG4CAMERA_MODE_FREECAM:
            CameraUpdateFreecam(i, gXG4CameraVar.XG4Camera[i].freeCamPad);
            break;
        case XG4CAMERA_MODE_FREECAM2:
            XG4CameraFreecam2(i);
            break;
        case XG4CAMERA_MODE_RACE:
            break;
        case XG4CAMERA_MODE_FOLLOW_BIKE:
            UASSERT(472, XG4CameraGetCycle(i) != -1);
            XG4CameraFollowBike(i);
            break;
        case XG4CAMERA_MODE_TRACK_VIEW:
        case XG4CAMERA_MODE_INTRO:
        case XG4CAMERA_MODE_PAN:
        case XG4CAMERA_MODE_COUNT:
            break;

            break;

            break;

            break;
        default:
            UASSERT(485, 1==0);
            break;
        }
    }

    if (gLevelVar.pLevelRes->pSelPtList[0]) {
        sVec3 *pCamPos;
        sVec3 diff;
        sSelPtItem *pItem;
        f32 vecLenSq;

        pCamPos = CameraGetPos(0);

        pItem = gLevelVar.pLevelRes->pSelPtList[0];

        do {
            if (pItem->mask == 0xFFFFFFFF) {
                break;
            }

            Vec3_Sub(&diff, (sVec3 *) pItem, pCamPos);
            vecLenSq = Vec3_LenSquared(&diff);

            if (vecLenSq < 2500.0f) {
                gWorldRender.SelectionSet = pItem->mask;
                break;
            }

            pItem++;
        } while (1);
    }
}

/*
================
XG4CameraSetFreecamScale
================
*/
void XG4CameraSetFreecamScale(enum eXG4CameraFreecamScale scale)
{
    switch (scale) {
    case XG4CAMERA_FREECAM_SCALE_NORMAL:
        gXG4CameraVar.freeCamDeadZone = 70;
        gXG4CameraVar.freeCamMoveSpeed = 30;
        gXG4CameraVar.freeCamRotationScale = 2000.0f;
        gXG4CameraVar.freeCamMoveScale = 0.1f;
        break;
    case XG4CAMERA_FREECAM_SCALE_SMALL:
        gXG4CameraVar.freeCamDeadZone = 70;
        gXG4CameraVar.freeCamMoveSpeed = 30;
        gXG4CameraVar.freeCamRotationScale = 15000.0f;
        gXG4CameraVar.freeCamMoveScale = 0.005f;
        break;
    default:
        UASSERT(592, 1==0);
    }
}

sXG4CameraClass gXG4CameraVar;

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;
