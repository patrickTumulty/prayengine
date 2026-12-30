#include "pray_gizmo.h"
#include "pray_picking.h"
#include "raymath.h"
#include "rlgl.h"

// The handles always look about the same size, so all of these are relative to the distance of the camera
#define HANDLE_SIZE 0.14f
#define GRAB_DISTANCE 0.013f
#define LEVEL_START 0.25f // Of the handle size
#define LEVEL_END 0.5f
#define CENTER_SIZE 0.12f
#define RING_SEGMENTS 48

static const Color AXIS_COLORS[] = {{235, 80, 80, 255}, {110, 210, 90, 255}, {80, 140, 245, 255}};
static const Color LEVEL_COLOR = {240, 220, 100, 255};
static const Color ACTIVE_COLOR = {255, 255, 255, 255};

static Vector3 unitAxis(int axis)
{
    return (Vector3){axis == 0, axis == 1, axis == 2};
}

static Vector3 handleAxis(const PrayGizmo *gizmo, const PrayGizmoTarget *target, int axis)
{
    bool isOfWorld = gizmo->mode == PRAY_GIZMO_MOVE;
    return isOfWorld ? unitAxis(axis) : Vector3RotateByQuaternion(unitAxis(axis), target->rotation);
}

// ---------------------------------------------------------------- Finding the handle under the mouse

static bool isOnLevelHandle(const PrayGizmo *gizmo, Vector3 center, Ray ray, float size)
{
    float distance;
    if (gizmo->mode == PRAY_GIZMO_SCALE)
    {
        float along;
        return prayRayDistanceToSegment(ray, center, center, &along) < size * CENTER_SIZE;
    }
    if (gizmo->mode != PRAY_GIZMO_MOVE || !prayRayHitsPlane(ray, center, unitAxis(1), &distance))
    {
        return false;
    }
    Vector3 hit = Vector3Subtract(Vector3Add(ray.position, Vector3Scale(ray.direction, distance)), center);
    return hit.x > size * LEVEL_START && hit.x < size * LEVEL_END && hit.z > size * LEVEL_START &&
           hit.z < size * LEVEL_END;
}

static float distanceToRing(Ray ray, Vector3 center, Vector3 axis, float radius)
{
    float distance;
    if (!prayRayHitsPlane(ray, center, axis, &distance))
    {
        return INFINITY;
    }
    Vector3 hit = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
    return fabsf(Vector3Distance(hit, center) - radius);
}

static PrayGizmoHandle findHandle(const PrayGizmo *gizmo, const PrayGizmoTarget *target, Ray ray, float distance)
{
    float size = distance * HANDLE_SIZE;
    if (isOnLevelHandle(gizmo, target->position, ray, size))
    {
        return PRAY_HANDLE_LEVEL;
    }
    PrayGizmoHandle closest = PRAY_HANDLE_NONE;
    float closestDistance = distance * GRAB_DISTANCE;
    for (int i = 0; i < 3; i++)
    {
        Vector3 axis = handleAxis(gizmo, target, i);
        float along;
        Vector3 tip = Vector3Add(target->position, Vector3Scale(axis, size));
        float toHandle = gizmo->mode == PRAY_GIZMO_TURN ? distanceToRing(ray, target->position, axis, size)
                                                        : prayRayDistanceToSegment(ray, target->position, tip, &along);
        if (toHandle < closestDistance)
        {
            closestDistance = toHandle;
            closest = (PrayGizmoHandle)(PRAY_HANDLE_X + i);
        }
    }
    return closest;
}

// ---------------------------------------------------------------- Dragging

// The plane through the axis that faces the camera the most, so that the mouse can follow the axis on it
static Vector3 planeAlong(Vector3 axis, Vector3 toEye)
{
    return Vector3Normalize(Vector3CrossProduct(axis, Vector3CrossProduct(toEye, axis)));
}

// Where the mouse is on the plane that belongs to the dragged handle
static bool findGrabbedPoint(const PrayGizmo *gizmo, Ray ray, Vector3 eye, Vector3 *point)
{
    Vector3 center = gizmo->start.position;
    Vector3 toEye = Vector3Subtract(eye, center);
    Vector3 normal;
    if (gizmo->dragged == PRAY_HANDLE_LEVEL)
    {
        normal = gizmo->mode == PRAY_GIZMO_MOVE ? unitAxis(1) : Vector3Normalize(toEye);
    }
    else
    {
        Vector3 axis = handleAxis(gizmo, &gizmo->start, gizmo->dragged - PRAY_HANDLE_X);
        normal = gizmo->mode == PRAY_GIZMO_TURN ? axis : planeAlong(axis, toEye);
    }
    float distance;
    if (!prayRayHitsPlane(ray, center, normal, &distance))
    {
        return false;
    }
    *point = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
    return true;
}

static float snapTo(float value, float step)
{
    return step > 0 ? roundf(value / step) * step : value;
}

static void move(const PrayGizmo *gizmo, PrayGizmoTarget *target, Vector3 moved)
{
    Vector3 start = gizmo->start.position;
    PrayGizmoHandle handle = gizmo->dragged;
    // Only along the dragged axes, or snapping would also change the others
    if (handle == PRAY_HANDLE_X || handle == PRAY_HANDLE_LEVEL)
    {
        target->position.x = snapTo(start.x + moved.x, gizmo->moveSnap);
    }
    if (handle == PRAY_HANDLE_Y)
    {
        target->position.y = snapTo(start.y + moved.y, gizmo->moveSnap);
    }
    if (handle == PRAY_HANDLE_Z || handle == PRAY_HANDLE_LEVEL)
    {
        target->position.z = snapTo(start.z + moved.z, gizmo->moveSnap);
    }
}

static void turn(const PrayGizmo *gizmo, PrayGizmoTarget *target, Vector3 point)
{
    Vector3 axis = handleAxis(gizmo, &gizmo->start, gizmo->dragged - PRAY_HANDLE_X);
    Vector3 before = Vector3Subtract(gizmo->grabbed, gizmo->start.position);
    Vector3 after = Vector3Subtract(point, gizmo->start.position);
    float angle = atan2f(Vector3DotProduct(Vector3CrossProduct(before, after), axis), Vector3DotProduct(before, after));
    Quaternion added = QuaternionFromAxisAngle(axis, snapTo(angle, gizmo->turnSnap));
    target->rotation = QuaternionNormalize(QuaternionMultiply(added, gizmo->start.rotation));
}

static float scaleOne(const PrayGizmo *gizmo, float start, float factor)
{
    const float SMALLEST = 0.01f;
    return fmaxf(snapTo(start * factor, gizmo->scaleSnap), gizmo->scaleSnap > 0 ? gizmo->scaleSnap : SMALLEST);
}

static void scale(const PrayGizmo *gizmo, PrayGizmoTarget *target, Vector3 point, Vector3 eye)
{
    float size = Vector3Distance(eye, gizmo->start.position) * HANDLE_SIZE;
    Vector3 moved = Vector3Subtract(point, gizmo->grabbed);
    PrayGizmoHandle handle = gizmo->dragged;
    // To the right and up makes it larger when all axes are scaled at once
    Vector3 toEye = Vector3Normalize(Vector3Subtract(eye, gizmo->start.position));
    Vector3 right = Vector3Normalize(Vector3CrossProduct(unitAxis(1), toEye));
    Vector3 direction = handle == PRAY_HANDLE_LEVEL ? Vector3Add(right, unitAxis(1))
                                                    : handleAxis(gizmo, &gizmo->start, handle - PRAY_HANDLE_X);
    float factor = fmaxf(1 + (Vector3DotProduct(moved, direction) / size), 0);
    bool isUniform = handle == PRAY_HANDLE_LEVEL || gizmo->isScaleUniform;
    Vector3 start = gizmo->start.scale;
    if (isUniform || handle == PRAY_HANDLE_X)
    {
        target->scale.x = scaleOne(gizmo, start.x, factor);
    }
    if (isUniform || handle == PRAY_HANDLE_Y)
    {
        target->scale.y = scaleOne(gizmo, start.y, factor);
    }
    if (isUniform || handle == PRAY_HANDLE_Z)
    {
        target->scale.z = scaleOne(gizmo, start.z, factor);
    }
}

static bool isSame(const PrayGizmoTarget *a, const PrayGizmoTarget *b)
{
    return Vector3Equals(a->position, b->position) && QuaternionEquals(a->rotation, b->rotation) &&
           Vector3Equals(a->scale, b->scale);
}

bool prayGizmoUpdate(PrayGizmo *gizmo, PrayGizmoTarget *target, PrayGizmoMouse mouse, Vector3 eye)
{
    if (!mouse.isDown)
    {
        gizmo->dragged = PRAY_HANDLE_NONE;
    }
    if (gizmo->dragged == PRAY_HANDLE_NONE)
    {
        gizmo->hovered = findHandle(gizmo, target, mouse.ray, Vector3Distance(eye, target->position));
        if (!mouse.isPressed || gizmo->hovered == PRAY_HANDLE_NONE)
        {
            return false;
        }
        gizmo->dragged = gizmo->hovered;
        gizmo->start = *target;
        if (!findGrabbedPoint(gizmo, mouse.ray, eye, &gizmo->grabbed))
        {
            gizmo->dragged = PRAY_HANDLE_NONE;
        }
        return false;
    }
    Vector3 point;
    if (!findGrabbedPoint(gizmo, mouse.ray, eye, &point))
    {
        return false;
    }
    PrayGizmoTarget before = *target;
    switch (gizmo->mode)
    {
    case PRAY_GIZMO_MOVE:
        move(gizmo, target, Vector3Subtract(point, gizmo->grabbed));
        break;
    case PRAY_GIZMO_TURN:
        turn(gizmo, target, point);
        break;
    case PRAY_GIZMO_SCALE:
        scale(gizmo, target, point, eye);
        break;
    }
    return !isSame(&before, target);
}

// ---------------------------------------------------------------- Drawing

static Color handleColor(const PrayGizmo *gizmo, PrayGizmoHandle handle)
{
    PrayGizmoHandle active = gizmo->dragged != PRAY_HANDLE_NONE ? gizmo->dragged : gizmo->hovered;
    if (active == handle)
    {
        return ACTIVE_COLOR;
    }
    return handle == PRAY_HANDLE_LEVEL ? LEVEL_COLOR : AXIS_COLORS[handle - PRAY_HANDLE_X];
}

static void drawRing(Vector3 center, Vector3 axis, float radius, float thickness, Color color)
{
    Vector3 across = Vector3Perpendicular(axis);
    across = Vector3Normalize(Vector3Subtract(across, Vector3Scale(axis, Vector3DotProduct(across, axis))));
    Vector3 other = Vector3CrossProduct(axis, across);
    Vector3 previous = Vector3Add(center, Vector3Scale(across, radius));
    for (int i = 1; i <= RING_SEGMENTS; i++)
    {
        float angle = 2 * PI * (float)i / RING_SEGMENTS;
        Vector3 offset = Vector3Add(Vector3Scale(across, cosf(angle)), Vector3Scale(other, sinf(angle)));
        Vector3 next = Vector3Add(center, Vector3Scale(offset, radius));
        DrawCylinderEx(previous, next, thickness, thickness, 6, color);
        previous = next;
    }
}

static void drawAxis(const PrayGizmo *gizmo, Vector3 center, Vector3 axis, float size, Color color)
{
    const float THICKNESS = 0.015f;
    const float TIP = 0.06f;
    const float TIP_LENGTH = 0.2f;
    if (gizmo->mode == PRAY_GIZMO_TURN)
    {
        drawRing(center, axis, size, size * THICKNESS, color);
        return;
    }
    Vector3 end = Vector3Add(center, Vector3Scale(axis, size));
    DrawCylinderEx(center, end, size * THICKNESS, size * THICKNESS, 8, color);
    if (gizmo->mode == PRAY_GIZMO_MOVE)
    {
        DrawCylinderEx(end, Vector3Add(end, Vector3Scale(axis, size * TIP_LENGTH)), size * TIP, 0, 12, color);
        return;
    }
    DrawSphereEx(end, size * TIP, 8, 8, color);
}

static void drawLevelHandle(const PrayGizmo *gizmo, Vector3 center, float size)
{
    Color color = handleColor(gizmo, PRAY_HANDLE_LEVEL);
    if (gizmo->mode == PRAY_GIZMO_SCALE)
    {
        DrawSphereEx(center, size * CENTER_SIZE, 10, 10, color);
    }
    if (gizmo->mode != PRAY_GIZMO_MOVE)
    {
        return;
    }
    float middle = size * (LEVEL_START + LEVEL_END) * 0.5f;
    Vector3 position = {center.x + middle, center.y, center.z + middle};
    float width = size * (LEVEL_END - LEVEL_START);
    DrawCubeV(position, (Vector3){width, size * 0.01f, width}, color);
}

void prayGizmoDraw(const PrayGizmo *gizmo, const PrayGizmoTarget *target, Camera3D camera)
{
    float size = Vector3Distance(camera.position, target->position) * HANDLE_SIZE;
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    rlDisableBackfaceCulling();
    drawLevelHandle(gizmo, target->position, size);
    for (int i = 0; i < 3; i++)
    {
        PrayGizmoHandle handle = (PrayGizmoHandle)(PRAY_HANDLE_X + i);
        // The other handles would only be in the way
        if (gizmo->dragged == PRAY_HANDLE_NONE || gizmo->dragged == handle || gizmo->dragged == PRAY_HANDLE_LEVEL)
        {
            drawAxis(gizmo, target->position, handleAxis(gizmo, target, i), size, handleColor(gizmo, handle));
        }
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthTest();
}
