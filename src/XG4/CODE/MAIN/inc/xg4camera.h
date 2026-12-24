// xg4camera.h -- position, matrix, mode and player of each camera

#ifndef XG4CAMERA_H
#define XG4CAMERA_H

#include "maths/inc/vecmat.h"

/*
================
XG4CameraGetPos
================
*/
static inline sVec3 *XG4CameraGetPos(u32 camera)
{
    return &gXG4CameraVar.XG4Camera[camera].pos;
}

/*
================
XG4CameraGetMatrix
================
*/
static inline sMat33 *XG4CameraGetMatrix(u32 camera)
{
    return &gXG4CameraVar.XG4Camera[camera].mat;
}

/*
================
XG4CameraGetVelocity
================
*/
static inline sVec3 *XG4CameraGetVelocity(u32 camera)
{
    return &gXG4CameraVar.XG4Camera[camera].velocity;
}

/*
================
XG4CameraGetFOV
================
*/
static inline f32 XG4CameraGetFOV(u32 camera)
{
    return gXG4CameraVar.XG4Camera[camera].fov;
}

/*
================
XG4CameraGetAspectRatio
================
*/
static inline f32 XG4CameraGetAspectRatio(u32 camera)
{
    return gXG4CameraVar.XG4Camera[camera].aspectRatio;
}

/*
================
XG4CameraActive
================
*/
static inline bool XG4CameraActive(u32 camera)
{
    return gXG4CameraVar.XG4Camera[camera].flags & 1;
}

/*
================
XG4CameraSetPos
================
*/
static inline void XG4CameraSetPos(u32 camera, sVec3 *pPos)
{
    Vec3_Copy(&gXG4CameraVar.XG4Camera[camera].pos, pPos);
}

/*
================
XG4CameraSetMatrix
================
*/
static inline void XG4CameraSetMatrix(u32 camera, sMat33 *pMatrix)
{
    memcpy(&gXG4CameraVar.XG4Camera[camera].mat, pMatrix, sizeof(sMat33));
}

/*
================
XG4CameraSetActive
================
*/
static inline void XG4CameraSetActive(u32 camera, bool bActive)
{
    if (bActive) {
        gXG4CameraVar.XG4Camera[camera].flags |= 1;
    } else {
        gXG4CameraVar.XG4Camera[camera].flags &= 0xFFFFFFFE;
    }
}

/*
================
XG4CameraSetMode
================
*/
static inline void XG4CameraSetMode(u32 camera, enum eXG4CameraMode mode, int value, sVec3 *pPos, sMat33 *pMat)
{
    gXG4CameraVar.XG4Camera[camera].cameraMode = mode;

    gXG4CameraVar.XG4Camera[camera].cycleNo = -1;
    gXG4CameraVar.XG4Camera[camera].freeCamPad = -1;

    switch (mode) {
    case XG4CAMERA_MODE_FREECAM:
    case XG4CAMERA_MODE_FREECAM2:
        UASSERT(442, value != -1);
        UASSERT(443, !pPos);
        UASSERT(444, !pMat);
        gXG4CameraVar.XG4Camera[camera].freeCamPad = value;
        break;
    case XG4CAMERA_MODE_FOLLOW_BIKE:
        UASSERT(449, value != -1);
        UASSERT(450, !pPos);
        UASSERT(451, !pMat);
        gXG4CameraVar.XG4Camera[camera].cycleNo = value;
        break;
    case XG4CAMERA_MODE_RACE:
    case XG4CAMERA_MODE_TRACK_VIEW:
    case XG4CAMERA_MODE_INTRO:
    case XG4CAMERA_MODE_PAN:
    case XG4CAMERA_MODE_COUNT:
        break;
    default:
        UASSERT(461, 1==0);
    }
}

/*
================
InputDeadzoneS8
================
*/
static inline s8 InputDeadzoneS8(s8 input)
{
    int freeCamDeadZone;

    freeCamDeadZone = gXG4CameraVar.freeCamDeadZone;

    if (abs(input) < freeCamDeadZone) {
        input = 0;
    } else if (input >= freeCamDeadZone) {
        input -= freeCamDeadZone;
    } else {
        input += freeCamDeadZone;
    }

    return input;
}

/*
================
XG4CameraGetCycle
================
*/
static inline s32 XG4CameraGetCycle(u32 camera)
{
    return gXG4CameraVar.XG4Camera[camera].cycleNo;
}

/*
================
CameraGetPos
================
*/
static inline sVec3 *CameraGetPos(u32 camera)
{
    return XG4CameraGetPos(camera);
}

/*
================
CameraGetMatrix
================
*/
static inline sMat33 *CameraGetMatrix(u32 camera)
{
    return XG4CameraGetMatrix(camera);
}

/*
================
CameraActive
================
*/
static inline bool CameraActive(u32 camera)
{
    return XG4CameraActive(camera);
}

/*
================
CameraSetMatrix
================
*/
static inline void CameraSetMatrix(u32 camera, sMat33 *pMatrix)
{
    XG4CameraSetMatrix(camera, pMatrix);
}

/*
================
CameraSetActive
================
*/
static inline void CameraSetActive(u32 camera, bool bActive)
{
    XG4CameraSetActive(camera, bActive);
}

#endif
