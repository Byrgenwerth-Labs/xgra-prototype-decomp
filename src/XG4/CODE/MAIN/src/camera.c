// camera.c -- the cameras: follow a position or a spline, wobble and shake

#include "common.h"
#include "maths/inc/vecmat.h"
#include "utility.h"
#include "input/inc/input.h"
#include "XG4Camera.h"
#include "maths/inc/plane.h"
#include "xai.h"

/*
================
CameraSetSpline
================
*/
void CameraSetSpline(int camera, enum eCameraElement element, sSpline *pSpline)
{
    gCameraVar.gameCamera[camera].element[element].pSpline = pSpline;
}

/*
================
CameraSetSplinePos
================
*/
void CameraSetSplinePos(int camera, enum eCameraElement element, f32 pos)
{
    gCameraVar.gameCamera[camera].element[element].splinePos = pos;
}

/*
================
CameraSetWorldPos
================
*/
void CameraSetWorldPos(int camera, enum eCameraElement element, sVec3 *pPos)
{
    gCameraVar.gameCamera[camera].element[element].pos.x = pPos->x;
    gCameraVar.gameCamera[camera].element[element].pos.y = pPos->y;
    gCameraVar.gameCamera[camera].element[element].pos.z = pPos->z;

    gCameraVar.gameCamera[camera].element[element].pSpline = NULL;
}

/*
================
CameraSetTargetOffsetPos
================
*/
void CameraSetTargetOffsetPos(int camera, enum eCameraElement element, sVec3 *pPos)
{
    gCameraVar.gameCamera[camera].element[element].targetOffset.x = pPos->x;
    gCameraVar.gameCamera[camera].element[element].targetOffset.y = pPos->y;
    gCameraVar.gameCamera[camera].element[element].targetOffset.z = pPos->z;
}

/*
================
CameraSetOffsetPos
================
*/
void CameraSetOffsetPos(int camera, enum eCameraElement element, sVec3 *pPos)
{
    gCameraVar.gameCamera[camera].element[element].offset.x = pPos->x;
    gCameraVar.gameCamera[camera].element[element].offset.y = pPos->y;
    gCameraVar.gameCamera[camera].element[element].offset.z = pPos->z;
}

/*
================
CameraSetOffsetChangeSpeed
================
*/
void CameraSetOffsetChangeSpeed(int camera, enum eCameraElement element, f32 speed)
{
    gCameraVar.gameCamera[camera].element[element].offsetChangeSpeed = speed;
}

/*
================
CameraSetWobbleLimits
================
*/
void CameraSetWobbleLimits(int camera, sVec3 *pLimits)
{
    gCameraVar.gameCamera[camera].wobbleLimits.x = pLimits->x;
    gCameraVar.gameCamera[camera].wobbleLimits.y = pLimits->y;
    gCameraVar.gameCamera[camera].wobbleLimits.z = pLimits->z;
}

/*
================
CameraSetCameraOffsets
================
*/
void CameraSetCameraOffsets(int camera, f32 speed, sVec3 *pOffset)
{
    CameraSetTargetOffsetPos(camera, CAMERA_ELEMENT_CAMERA, pOffset);
    CameraSetOffsetChangeSpeed(camera, CAMERA_ELEMENT_CAMERA, speed);
}

/*
================
CameraUpdateWobble
================
*/
void CameraUpdateWobble(int camera)
{
    sVec3 *pWobble;
    sVec3 *pWobbleLimits;
    f32 random;

    pWobble = &gCameraVar.gameCamera[camera].wobble;
    pWobbleLimits = &gCameraVar.gameCamera[camera].wobbleLimits;

    random = RandomDEBUGGetNDRange(0, 999, __FILE__, 223);
    pWobble->x = random * pWobbleLimits->x / 1000.0f;
    random = RandomDEBUGGetNDRange(0, 999, __FILE__, 225);
    pWobble->y = random * pWobbleLimits->y / 1000.0f;
    random = RandomDEBUGGetNDRange(0, 999, __FILE__, 227);
    pWobble->z = random * pWobbleLimits->z / 1000.0f;
}

/*
================
CameraUpdateOffset
================
*/
void CameraUpdateOffset(int camera)
{
    enum eCameraElement element = CAMERA_ELEMENT_CAMERA;
    sVec3 *pOffset;
    sVec3 *pTargetOffset;
    f32 speed;

    pOffset = &gCameraVar.gameCamera[camera].element[element].offset;
    pTargetOffset = &gCameraVar.gameCamera[camera].element[element].targetOffset;

    speed = ABS(gCameraVar.gameCamera[camera].element[element].offsetChangeSpeed);

    if (pOffset->x != pTargetOffset->x) {
        if (pOffset->x < pTargetOffset->x) {
            pOffset->x += speed;
            if (pOffset->x >= pTargetOffset->x) {
                pOffset->x = pTargetOffset->x;
            }
        } else {
            pOffset->x -= speed;
            if (pOffset->x <= pTargetOffset->x) {
                pOffset->x = pTargetOffset->x;
            }
        }
    }

    if (pOffset->y != pTargetOffset->y) {
        if (pOffset->y < pTargetOffset->y) {
            pOffset->y += speed;
            if (pOffset->y >= pTargetOffset->y) {
                pOffset->y = pTargetOffset->y;
            }
        } else {
            pOffset->y -= speed;
            if (pOffset->y <= pTargetOffset->y) {
                pOffset->y = pTargetOffset->y;
            }
        }
    }

    if (pOffset->z != pTargetOffset->z) {
        if (pOffset->z < pTargetOffset->z) {
            pOffset->z += speed;
            if (pOffset->z >= pTargetOffset->z) {
                pOffset->z = pTargetOffset->z;
            }
            return;
        }

        pOffset->z -= speed;
        if (pOffset->z <= pTargetOffset->z) {
            pOffset->z = pTargetOffset->z;
        }
    }
}

/*
================
CameraUpdateSplines
================
*/
void CameraUpdateSplines(int camera, f32 *pSplinePos)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (gCameraVar.gameCamera[camera].element[i].pSpline) {
            sVec3 *pPos;
            sVec3 *pLookat;
            sSpline *pSpline;
            sVec3 velocity;

            pSpline = gCameraVar.gameCamera[camera].element[i].pSpline;
            pPos = &gCameraVar.gameCamera[camera].element[i].pos;
            pLookat = &gCameraVar.gameCamera[camera].element[i].lookatPos;

            SplineGetPosVel(pSpline, pPos, &velocity, pSplinePos[i]);
            SplineGetPosVel(pSpline, pLookat, &velocity, pSplinePos[i] + 0.001f);
        }
    }
}

/*
================
CameraUpdate
================
*/
void CameraUpdate(int camera, f32 *pSplinePos)
{
    int i;

    CameraUpdateWobble(camera);
    CameraUpdateOffset(camera);
    CameraUpdateSplines(camera, pSplinePos);

    for (i = 0; i < 2; i++) {
        sVec3 *pLookatPos;

        switch (gCameraVar.gameCamera[camera].element[i].lookatMode) {
        case ELEMENT_LOOKAT_SPLINE:
            break;
        case ELEMENT_LOOKAT_TARGET:
            pLookatPos = &gCameraVar.gameCamera[camera].element[1].pos;
            gCameraVar.gameCamera[camera].element[i].lookatPos.x = pLookatPos->x;
            gCameraVar.gameCamera[camera].element[i].lookatPos.y = pLookatPos->y;
            gCameraVar.gameCamera[camera].element[i].lookatPos.z = pLookatPos->z;
            break;
        default:
            UASSERT(353, 1==0);
        }

        gCameraVar.gameCamera[camera].element[i].up.x = 0.0f;
        gCameraVar.gameCamera[camera].element[i].up.y = 1.0f;
        gCameraVar.gameCamera[camera].element[i].up.z = 0.0f;
    }

    for (i = 0; i < 2; i++) {
        sVec3 *pPos;
        sVec3 *pLookat;
        sVec3 *pOffset;
        sVec3 *pWobble;
        sVec3 offsetAndWobble;
        sVec3 look;
        sVec3 right;
        sVec3 up;
        sMat33 *pMat;
        sVec3 *pRot;
        sVec3 *pUp;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        pUp = &up;

        pMat = &gCameraVar.gameCamera[camera].element[i].mat;
        pRot = &gCameraVar.gameCamera[camera].element[i].rotations;

        pPos = &gCameraVar.gameCamera[camera].element[i].pos;
        pOffset = &gCameraVar.gameCamera[camera].element[i].offset;
        pWobble = &gCameraVar.gameCamera[camera].wobble;

        pLookat = &gCameraVar.gameCamera[camera].element[i].lookatPos;

        Vec3_Sub(&look, pPos, pLookat);
        Vec3_Normalise(&look);
        Vec3_Cross(&right, &look, pUp);
        Vec3_Normalise(&right);
        Vec3_Cross(&up, &right, &look);

        pMat->Xx = right.x;
        pMat->Xy = right.y;
        pMat->Xz = right.z;
        pMat->Yx = up.x;
        pMat->Yy = up.y;
        pMat->Yz = up.z;
        pMat->Zx = -look.x;
        pMat->Zy = -look.y;
        pMat->Zz = -look.z;

        Mat33_ToEulerAcc((f32 *) pRot, &pRot->y, &pRot->z, pMat);

        if (i == 0) {
            offsetAndWobble.x = pOffset->x + pWobble->x;
            offsetAndWobble.y = pOffset->y + pWobble->y;
            offsetAndWobble.z = pOffset->z + pWobble->z;
        } else {
            offsetAndWobble.x = pOffset->x;
            offsetAndWobble.y = pOffset->y;
            offsetAndWobble.z = pOffset->z;
        }

        if (offsetAndWobble.x != 0.0f || offsetAndWobble.y != 0.0f || offsetAndWobble.z != 0.0f) {
            sVec3 newPos;

            Vec3_MulMat(&gCameraVar.gameCamera[camera].element[i].rotatedOffset, &offsetAndWobble, pMat);

            newPos.x = pPos->x + gCameraVar.gameCamera[camera].element[i].rotatedOffset.x;
            newPos.y = pPos->y + gCameraVar.gameCamera[camera].element[i].rotatedOffset.y;
            newPos.z = pPos->z + gCameraVar.gameCamera[camera].element[i].rotatedOffset.z;

            Vec3_Sub(&look, &newPos, pLookat);
            Vec3_Normalise(&look);
            Vec3_Cross(&right, &look, pUp);
            Vec3_Normalise(&right);
            Vec3_Cross(&up, &right, &look);

            pMat->Xx = right.x;
            pMat->Xy = right.y;
            pMat->Xz = right.z;
            pMat->Yx = up.x;
            pMat->Yy = up.y;
            pMat->Yz = up.z;
            pMat->Zx = -look.x;
            pMat->Zy = -look.y;
            pMat->Zz = -look.z;

            Mat33_ToEulerAcc((f32 *) pRot, &pRot->y, &pRot->z, pMat);
        }
    }
}

/*
================
CameraFindNearestReplayCamera
================
*/
void CameraFindNearestReplayCamera(int camera)
{
    sReplayCamera *pReplayCameraList;
    sVec3 *pTargetPos;
    int replayCamNo;
    f32 bestDistance = *(f32 *) "\377\377\177\177";
    int bestReplayCamNo;
    bool bFoundCam;

    bFoundCam = false;

    pReplayCameraList = gCameraVar.pReplayCameraList;

    pTargetPos = &gCameraVar.gameCamera[camera].element[1].pos;

    replayCamNo = 0;
    while (pReplayCameraList[replayCamNo].radius > 0.0f) {
        sVec3 distVec;
        f32 distance;

        Vec3_Sub(&distVec, pTargetPos, &pReplayCameraList[replayCamNo].pos);
        distance = Vec3_Len(&distVec);

        if (distance < pReplayCameraList[replayCamNo].radius) {
            if (distance < bestDistance) {
                if (pReplayCameraList[replayCamNo].pSpline) {
                    CameraSetSplinePos(camera, CAMERA_ELEMENT_CAMERA, 0.0f);
                } else {
                    bFoundCam = true;
                    bestReplayCamNo = replayCamNo;
                    bestDistance = distance;
                }
            }
        }

        replayCamNo++;
        UASSERT(513, replayCamNo < MAX_REPLAY_CAMERAS);
    }

    if (bFoundCam) {
        CameraSetWorldPos(camera, CAMERA_ELEMENT_CAMERA, &pReplayCameraList[bestReplayCamNo].pos);
    }
}

/*
================
CameraAddFixedReplayCamera
================
*/
void CameraAddFixedReplayCamera(sVec3 *pPos, f32 radius)
{
    sReplayCamera *pReplayCameraList;
    int replayCamNo;

    pReplayCameraList = gCameraVar.pReplayCameraList;

    replayCamNo = 0;
    while (pReplayCameraList[replayCamNo].radius > 0.0f) {
        replayCamNo++;
        UASSERT(533, replayCamNo < MAX_REPLAY_CAMERAS);
    }
    pReplayCameraList[replayCamNo].radius = radius;
    pReplayCameraList[replayCamNo].pos.x = pPos->x;
    pReplayCameraList[replayCamNo].pos.y = pPos->y;
    pReplayCameraList[replayCamNo].pos.z = pPos->z;
}

/*
================
CameraAddSplineReplayCamera
================
*/
void CameraAddSplineReplayCamera(sSpline *pSpline, f32 radius)
{
    sReplayCamera *pReplayCameraList;
    int replayCamNo;

    pReplayCameraList = gCameraVar.pReplayCameraList;

    replayCamNo = 0;
    while (pReplayCameraList[replayCamNo].radius > 0.0f) {
        replayCamNo++;
        UASSERT(552, replayCamNo < MAX_REPLAY_CAMERAS);
    }
    pReplayCameraList[replayCamNo].radius = radius;
    pReplayCameraList[replayCamNo].pSpline = pSpline;

    SplineGetPos(pSpline, &pReplayCameraList[replayCamNo].pos, 0.0f);
}

/*
================
CameraScanForPickup
================
*/
bool CameraScanForPickup(void)
{
    return true;
}

/*
================
CameraScanForDropoff
================
*/
bool CameraScanForDropoff(void)
{
    return true;
}

/*
================
CameraClearReplayCameraList
================
*/
void CameraClearReplayCameraList(void)
{
    int i;

    gCameraVar.pReplayCameraList = replayCameraList;
    for (i = 0; i < 100; i++) {
        gCameraVar.pReplayCameraList[i].radius = 0.0f;
    }
}

/*
================
CameraGetSpline
================
*/
struct _sSpline *CameraGetSpline(int camera, enum eCameraElement element)
{
    sSpline *pSpline;

    pSpline = gCameraVar.gameCamera[camera].element[element].pSpline;

    return pSpline;
}

/*
================
CameraGetTarget
================
*/
void CameraGetTarget(int camera, sVec3 *pTarget)
{
    sVec3 *pPos;

    pPos = &gCameraVar.gameCamera[camera].element[1].pos;

    pTarget->x = pPos->x;
    pTarget->y = pPos->y;
    pTarget->z = pPos->z;
}

/*
================
CameraUpdateFreecam
================
*/
void CameraUpdateFreecam(u32 camera, s32 pad)
{
    sGameCamera *pGameCamera;
    sVec3 movement;
    s8 sidestep;
    s8 forward;
    s8 xAxis;
    s8 yAxis;
    sVec3 *pCameraPos;
    sMat33 *pCameraMat;
    f32 scale;
    sXG4Camera *pCamera;

    scale = 1.0f;

    pCamera = &gXG4CameraVar.XG4Camera[camera];

    pGameCamera = &gCameraVar.gameCamera[camera];

    yAxis = InputPadGetStick1X(pad);
    pGameCamera->rotY += -(float) InputDeadzoneS8(yAxis) / gXG4CameraVar.freeCamRotationScale;

    xAxis = InputPadGetStick1Y(pad);

    pGameCamera->rotX += -(float) InputDeadzoneS8(xAxis) / gXG4CameraVar.freeCamRotationScale;

    sidestep = InputPadGetStick2X(pad);
    movement.x = InputDeadzoneS8(sidestep);

    forward = InputPadGetStick2Y(pad);
    movement.z = InputDeadzoneS8(forward);

    movement.y = 0.0f;
    if (InputPadIsButtonHeld(pad, PAD_L1)) {
        movement.y = -gXG4CameraVar.freeCamMoveSpeed;
    }
    if (InputPadIsButtonHeld(pad, PAD_R1)) {
        movement.y = gXG4CameraVar.freeCamMoveSpeed;
    }

    if (InputPadIsButtonHeld(pad, PAD_CROSS)) {
        if (InputPadIsButtonHeld(pad, PAD_SQUARE)) {
            scale = 0.1f;
        } else {
            scale = 10.0f;
        }
    } else {
        if (InputPadIsButtonHeld(pad, PAD_SQUARE)) {
            scale = 50.0f;
        }
    }
    scale *= gXG4CameraVar.freeCamMoveScale;

    pCameraPos = CameraGetPos(camera);
    Vec3_Copy(&pCamera->lastPos, pCameraPos);
    pCameraMat = CameraGetMatrix(camera);

    if (InputPadIsButtonHeld(pad, PAD_START)) {
        pGameCamera->rotX = 0.0f;
        pGameCamera->rotY = 0.0f;
        movement.x = 0.0f;
        movement.y = 0.0f;
        movement.z = 0.0f;
        pCameraPos->x = 0.0f;
        pCameraPos->y = 0.0f;
        pCameraPos->z = 0.0f;
    }

    Mat33_SetRotYXZFloat(pCameraMat, pGameCamera->rotX, pGameCamera->rotY, 0.0f);

    Vec3_Scale(&movement, scale);
    Vec3_MulMatTransp(&movement, &movement, pCameraMat);
    Vec3_AddEq(pCameraPos, &movement);

    Vec3_Sub(&pCamera->velocity, pCameraPos, &pCamera->lastPos);
}

/*
================
CameraUpdateFreecamFly
================
*/
void CameraUpdateFreecamFly(u32 camera, s32 pad)
{
    sGameCamera *pGameCamera;
    s8 xAxis;
    s8 yAxis;
    sVec3 *pCameraPos;
    sMat33 *pCameraMat;

    pGameCamera = &gCameraVar.gameCamera[camera];

    yAxis = InputPadGetStick1X(pad);
    pGameCamera->rotY += -(float) InputDeadzoneS8(yAxis) / gXG4CameraVar.freeCamRotationScale;

    xAxis = InputPadGetStick1Y(pad);
    pGameCamera->rotX += -(float) InputDeadzoneS8(xAxis) / gXG4CameraVar.freeCamRotationScale;

    pCameraPos = CameraGetPos(camera);
    pCameraMat = CameraGetMatrix(camera);

    if (InputPadIsButtonHeld(pad, PAD_START)) {
        pGameCamera->rotX = 0.0f;
        pGameCamera->rotY = 0.0f;
    }

    Mat33_SetRotYXZFloat(pCameraMat, pGameCamera->rotX, pGameCamera->rotY, 0.0f);
    {
        sLevel *pLevelRes;
        sCameraSplines *pCameraSplines;
        sSpline *pSpline;
        static bool bInitSpline = false;

        if (bInitSpline == false) {
            pLevelRes = gLevelVar.pLevelRes;
            pCameraSplines = pLevelRes->pCameraSplines;
            pSpline = pCameraSplines->pSplineList[0];

            CameraSetSpline(0, CAMERA_ELEMENT_CAMERA, pSpline);
            CameraSetSpline(0, CAMERA_ELEMENT_TARGET, pSpline);
            CameraSetSplinePos(0, CAMERA_ELEMENT_CAMERA, 0.0f);
            CameraSetSplinePos(0, CAMERA_ELEMENT_TARGET, 0.0001f);

            bInitSpline = true;
        }
    }
    {
        static f32 splinePos[3] = { 0.0f };

        CameraUpdateSplines(0, splinePos);

        splinePos[0] += 0.0002f;
    }
}

/*
================
CameraBuildMatrixFromLookat
================
*/
void CameraBuildMatrixFromLookat(u32 camera)
{
    sVec3 *pCameraPos;
    sVec3 *pCameraLookat;
    sMat33 *pCameraMat;
    sVec3 up;
    sVec3 movement;
    sVec3 right;

    pCameraPos = CameraGetPos(camera);
    pCameraMat = CameraGetMatrix(camera);
    pCameraLookat = &gCameraVar.gameCamera[camera].element[0].lookatPos;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;

    Vec3_Sub(&movement, pCameraLookat, pCameraPos);
    Vec3_Normalise(&movement);
    Vec3_Cross(&right, &movement, &up);
    Vec3_Normalise(&right);
    Vec3_Cross(&up, &right, &movement);

    pCameraMat->Xx = right.x;
    pCameraMat->Yx = right.y;
    pCameraMat->Zx = right.z;
    pCameraMat->Xy = up.x;
    pCameraMat->Yy = up.y;
    pCameraMat->Zy = up.z;
    pCameraMat->Xz = movement.x;
    pCameraMat->Yz = movement.y;
    pCameraMat->Zz = movement.z;

    up.x = 0.0f;
    up.y = 5.0f;
    up.z = 0.0f;

    Vec3_MulMatTransp(&up, &up, pCameraMat);
    Vec3_Add(pCameraPos, pCameraPos, &up);

    CameraSetMatrix(camera, pCameraMat);
}

/*
================
CameraUpdateFreecams
================
*/
void CameraUpdateFreecams(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        sGameCamera *pGameCamera;

        pGameCamera = &gCameraVar.gameCamera[i];

        if (pGameCamera->freeCamPad >= 0) {
            switch (pGameCamera->gameCameraMode) {
            case CAMERA_GAME_MODE_FREECAM:
                CameraUpdateFreecam(i, pGameCamera->freeCamPad);
                break;
            case CAMERA_GAME_MODE_SPLINEFLY:
                CameraUpdateFreecamFly(i, pGameCamera->freeCamPad);
                CameraBuildMatrixFromLookat(i);
                break;
            case CAMERA_GAME_MODE_FOLLOW_BIKE:
                {
                    sCycle *pCycle;
                    sVec3 *pCameraOffset;
                    sVec3 rotatedCamOffset;

                    pCycle = CycleGetCycle(0);

                    CameraUpdateOffset(i);

                    Vec3_Copy(&pGameCamera->element[1].pos, &pCycle->pos);
                    Mat33_Copy(&pGameCamera->element[1].mat, &pCycle->mat);
                    pCameraOffset = &pGameCamera->element[0].offset;

                    Vec3_MulMat(&rotatedCamOffset, pCameraOffset, &pCycle->mat);

                    Vec3_Add(&pGameCamera->element[0].pos, &pCycle->pos, &rotatedCamOffset);

                    Vec3_Copy(&pGameCamera->element[0].lookatPos, &pCycle->pos);
                    CameraBuildMatrixFromLookat(i);
                }
            }
        }
    }
}

/*
================
CameraDebugDisplay
================
*/
void CameraDebugDisplay(void)
{
    sSpline *pSpline;

    pSpline = CameraGetSpline(0, CAMERA_ELEMENT_CAMERA);
    if (pSpline) {
        CameraSplineRender(pSpline, 0.0002f, 127, 63, 0, 255);
    }
}

/*
================
CameraSplineRender
================
*/
void CameraSplineRender(sSpline *pSpline, f32 res, u8 r, u8 g, u8 b, u8 a)
{
    f32 i;
    sVec3 newpos;

    XBegin(X_LINES);
    for (i = res; i <= 1.0f; i += res) {
        SplineGetPos(pSpline, &newpos, i);
        XColor(r, g, b, a);
        XVertex(newpos.x, newpos.y, newpos.z);
    }

    XEnd();
}

sCameraClass gCameraVar;

sLevelViewer gLevelViewer;

u8 gAIDEBUG_BreakPoint;

sReplayCamera replayCameraList[100];
