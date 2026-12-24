
#include "pray_camera.h"
#include "raylib.h"

static Camera2D camera = {.zoom = 1.0f}; // A zoom of 0 would draw nothing

Camera2D *prayGetCamera()
{
    return &camera;
}
