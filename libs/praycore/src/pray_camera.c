
#include "pray_camera.h"
#include "raylib.h"

static Camera2D camera = {.zoom = 1.0f}; // A zoom of 0 would draw nothing

static Camera3D camera3D = {
    .position = {0, 5, 10},
    .up = {0, 1, 0},
    .fovy = 60,
    .projection = CAMERA_PERSPECTIVE,
};

Camera2D *prayGetCamera(void)
{
    return &camera;
}

Camera3D *prayGetCamera3D(void)
{
    return &camera3D;
}
