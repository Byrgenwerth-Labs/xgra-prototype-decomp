// camera.h -- the race cameras' part of the screen

#ifndef CAMERA_H
#define CAMERA_H

/*
================
QCameraSetRect
================
*/
static inline void QCameraSetRect(u32 camera, sGameCameraRect *pRect)
{
    gCameraVar.gameCamera[camera].rect.x = pRect->x;
    gCameraVar.gameCamera[camera].rect.y = pRect->y;
    gCameraVar.gameCamera[camera].rect.width = pRect->width;
    gCameraVar.gameCamera[camera].rect.height = pRect->height;
}

#endif
