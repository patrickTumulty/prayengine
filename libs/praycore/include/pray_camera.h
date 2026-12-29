
#ifndef PRAY_CAMERA_H
#define PRAY_CAMERA_H

#include "raylib.h"

// The world space pass of a scene is drawn through one of these, depending on the scene's mode
Camera2D *prayGetCamera(void);
Camera3D *prayGetCamera3D(void);

#endif // PRAY_CAMERA_H
