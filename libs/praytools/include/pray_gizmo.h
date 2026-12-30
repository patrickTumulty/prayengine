#ifndef PRAY_GIZMO_H
#define PRAY_GIZMO_H

#include "raylib.h"
#include <stdbool.h>

/*
 * Handles to move, turn and scale something with the mouse:
 *
 * PrayGizmoMouse mouse = {ray, isPressed, isDown}; // Nothing pressed while the mouse is over the UI
 * if (prayGizmoUpdate(&gizmo, &target, mouse, camera.position)) ... // It changed
 * prayGizmoDraw(&gizmo, &target, camera);                             // In renderUpdateWorldSpace, last
 *
 * Moving follows the axes of the world. Turning and scaling follow those of the
 * target.
 */
typedef enum
{
    PRAY_GIZMO_MOVE,
    PRAY_GIZMO_TURN,
    PRAY_GIZMO_SCALE,
} PrayGizmoMode;

typedef struct
{
    Vector3 position;
    Quaternion rotation;
    Vector3 scale; // A factor or a size in units, both work
} PrayGizmoTarget;

typedef enum
{
    PRAY_HANDLE_NONE,
    PRAY_HANDLE_X,
    PRAY_HANDLE_Y,
    PRAY_HANDLE_Z,
    PRAY_HANDLE_LEVEL, // Moves in x and z at once. Scales all axes at once.
} PrayGizmoHandle;

typedef struct
{
    PrayGizmoMode mode;
    float moveSnap; // Positions become multiples of it. 0 is off.
    float turnSnap; // Radians. Turns by multiples of it.
    float scaleSnap;
    bool isScaleUniform; // Every handle scales all axes

    // Kept up to date by prayGizmoUpdate
    PrayGizmoHandle hovered;
    PrayGizmoHandle dragged; // PRAY_HANDLE_NONE unless something is being dragged
    PrayGizmoTarget start;   // Where the target was when dragging began
    Vector3 grabbed;
} PrayGizmo;

typedef struct
{
    Ray ray;
    bool isPressed; // In this frame
    bool isDown;
} PrayGizmoMouse;

// Returns whether the target changed. Dragging ends when the button is released.
bool prayGizmoUpdate(PrayGizmo *gizmo, PrayGizmoTarget *target, PrayGizmoMouse mouse, Vector3 eye);
// On top of everything that is already drawn
void prayGizmoDraw(const PrayGizmo *gizmo, const PrayGizmoTarget *target, Camera3D camera);

#endif // PRAY_GIZMO_H
