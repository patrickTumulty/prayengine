#ifndef PRAY_FLY_CAMERA_H
#define PRAY_FLY_CAMERA_H

#include "raylib.h"
#include <stdbool.h>

/*
 * A free camera for looking around in a 3D scene, such as in an editor. It
 * doesn't read any input, so the game decides on the keys:
 *
 * prayFlyCameraUpdate(&camera, &input, GetFrameTime());
 * *prayGetCamera3D() = prayFlyCameraView(&camera);
 */
typedef struct
{
    Vector3 position;
    float yaw;   // Radians. 0 is toward -Z, and positive is left
    float pitch; // Positive is up
    float speed; // Units per second
    float fovy;  // Degrees
} PrayFlyCamera;

typedef struct
{
    Vector2 look; // How far the mouse moved, in pixels
    float right;  // Each from -1 to 1
    float up;     // Of the world
    float forward;
    float speedSteps; // Positive makes it faster. The wheel of the mouse fits well.
    bool isFast;      // Several times faster while it is true
} PrayFlyInput;

void prayFlyCameraUpdate(PrayFlyCamera *camera, const PrayFlyInput *input, float deltaTime);
Vector3 prayFlyCameraForward(const PrayFlyCamera *camera);
// Turns toward a point
void prayFlyCameraLookAt(PrayFlyCamera *camera, Vector3 target);
// Moves back without turning, until a ball fits on the screen
void prayFlyCameraFrame(PrayFlyCamera *camera, Vector3 center, float radius);
Camera3D prayFlyCameraView(const PrayFlyCamera *camera);

#endif // PRAY_FLY_CAMERA_H
