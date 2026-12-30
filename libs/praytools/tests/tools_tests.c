#include "tools_tests.h"
#include "pray_fly_camera.h"
#include "pray_gizmo.h"
#include "pray_picking.h"
#include "raymath.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>

static const Vector3 EYE = {0, 0, 10};

static Ray rayTo(Vector3 target)
{
    return (Ray){EYE, Vector3Normalize(Vector3Subtract(target, EYE))};
}

static void raysHitTurnedBoxes(void)
{
    float distance;
    Vector3 half = {2, 1, 1};
    CU_ASSERT_TRUE(prayRayHitsBox(rayTo((Vector3){0}), (Vector3){0}, QuaternionIdentity(), half, &distance));
    CU_ASSERT_DOUBLE_EQUAL(distance, 9, 1e-4);
    Quaternion quarter = QuaternionFromAxisAngle((Vector3){0, 1, 0}, PI / 2);
    CU_ASSERT_TRUE(prayRayHitsBox(rayTo((Vector3){0}), (Vector3){0}, quarter, half, &distance));
    CU_ASSERT_DOUBLE_EQUAL(distance, 8, 1e-4);
    CU_ASSERT_FALSE(prayRayHitsBox(rayTo((Vector3){1.5f, 0, 0}), (Vector3){0}, quarter, half, &distance));
    CU_ASSERT_FALSE(prayRayHitsBox(rayTo((Vector3){0, 0, 20}), (Vector3){0}, quarter, half, &distance));
}

static void raysHitPlanesAndLines(void)
{
    float distance;
    CU_ASSERT_TRUE(prayRayHitsPlane(rayTo((Vector3){0}), (Vector3){0, 0, 2}, (Vector3){0, 0, 1}, &distance));
    CU_ASSERT_DOUBLE_EQUAL(distance, 8, 1e-4);
    CU_ASSERT_FALSE(prayRayHitsPlane(rayTo((Vector3){0}), (Vector3){0, 1, 0}, (Vector3){0, 1, 0}, &distance));
    float gap = prayRayDistanceToSegment(rayTo((Vector3){0}), (Vector3){-1, 2, 0}, (Vector3){1, 2, 0}, &distance);
    CU_ASSERT_DOUBLE_EQUAL(gap, 2, 1e-4);
    CU_ASSERT_DOUBLE_EQUAL(distance, 10, 1e-4);
    gap = prayRayDistanceToSegment(rayTo((Vector3){0}), (Vector3){3, 0, 0}, (Vector3){3, 0, 0}, &distance);
    CU_ASSERT_DOUBLE_EQUAL(gap, 3, 1e-4);
}

static PrayGizmoTarget drag(PrayGizmo *gizmo, Vector3 from, Vector3 to)
{
    PrayGizmoTarget target = {.rotation = QuaternionIdentity(), .scale = {2, 2, 2}};
    prayGizmoUpdate(gizmo, &target, (PrayGizmoMouse){rayTo(from), false, false}, EYE); // Lets go of the last one
    prayGizmoUpdate(gizmo, &target, (PrayGizmoMouse){rayTo(from), true, true}, EYE);
    prayGizmoUpdate(gizmo, &target, (PrayGizmoMouse){rayTo(to), false, true}, EYE);
    return target;
}

static void handlesMoveAlongOneAxis(void)
{
    PrayGizmo gizmo = {.mode = PRAY_GIZMO_MOVE};
    PrayGizmoTarget target = drag(&gizmo, (Vector3){1, 0, 0}, (Vector3){3.3f, 2, 0});
    CU_ASSERT_EQUAL(gizmo.dragged, PRAY_HANDLE_X);
    CU_ASSERT_DOUBLE_EQUAL(target.position.x, 2.3, 1e-3);
    CU_ASSERT_EQUAL(target.position.y, 0);
    CU_ASSERT_FALSE(prayGizmoUpdate(&gizmo, &target, (PrayGizmoMouse){rayTo((Vector3){9, 9, 0}), false, false}, EYE));
    CU_ASSERT_EQUAL(gizmo.dragged, PRAY_HANDLE_NONE);

    gizmo.moveSnap = 0.5f;
    target = drag(&gizmo, (Vector3){0, 1, 0}, (Vector3){0, 2.2f, 0});
    CU_ASSERT_DOUBLE_EQUAL(target.position.y, 1, 1e-4);

    target = drag(&gizmo, (Vector3){5, 5, 0}, (Vector3){6, 6, 0});
    CU_ASSERT_EQUAL(gizmo.dragged, PRAY_HANDLE_NONE);
    CU_ASSERT_EQUAL(target.position.x, 0);
}

static void handlesTurnAndScale(void)
{
    float radius = 10 * 0.14f; // HANDLE_SIZE at the distance of the eye
    PrayGizmo gizmo = {.mode = PRAY_GIZMO_TURN, .turnSnap = PI / 12};
    Vector3 from = {radius * cosf(0.8f), radius * sinf(0.8f), 0};
    Vector3 to = {radius * cosf(0.8f + 1.55f), radius * sinf(0.8f + 1.55f), 0};
    PrayGizmoTarget target = drag(&gizmo, from, to);
    CU_ASSERT_EQUAL(gizmo.dragged, PRAY_HANDLE_Z);
    Vector3 turned = Vector3RotateByQuaternion((Vector3){1, 0, 0}, target.rotation);
    CU_ASSERT_DOUBLE_EQUAL(turned.y, 1, 1e-3);

    gizmo = (PrayGizmo){.mode = PRAY_GIZMO_SCALE};
    target = drag(&gizmo, (Vector3){1, 0, 0}, (Vector3){1 + radius, 0, 0});
    CU_ASSERT_DOUBLE_EQUAL(target.scale.x, 4, 1e-3);
    CU_ASSERT_EQUAL(target.scale.y, 2);
    gizmo.isScaleUniform = true;
    target = drag(&gizmo, (Vector3){1, 0, 0}, (Vector3){-9, 0, 0});
    CU_ASSERT_TRUE(target.scale.x > 0 && target.scale.x == target.scale.y);
}

static void cameraFliesWhereItLooks(void)
{
    PrayFlyCamera camera = {.speed = 10, .fovy = 60};
    PrayFlyInput forward = {.forward = 1};
    prayFlyCameraUpdate(&camera, &forward, 0.1f);
    CU_ASSERT_DOUBLE_EQUAL(camera.position.z, -1, 1e-4);
    prayFlyCameraLookAt(&camera, (Vector3){10, 0, -1});
    prayFlyCameraUpdate(&camera, &forward, 0.1f);
    CU_ASSERT_DOUBLE_EQUAL(camera.position.x, 1, 1e-4);
    PrayFlyInput look = {.look = {0, -100000}};
    prayFlyCameraUpdate(&camera, &look, 0.1f);
    CU_ASSERT_TRUE(camera.pitch < PI / 2);
    prayFlyCameraFrame(&camera, (Vector3){0}, 5);
    CU_ASSERT_TRUE(Vector3Length(camera.position) > 10);
}

void registerToolsTests(void)
{
    CU_pSuite suite = CU_add_suite("Tools", NULL, NULL);
    CU_add_test(suite, "Rays hit turned boxes", raysHitTurnedBoxes);
    CU_add_test(suite, "Rays hit planes and lines", raysHitPlanesAndLines);
    CU_add_test(suite, "Handles move along one axis", handlesMoveAlongOneAxis);
    CU_add_test(suite, "Handles turn and scale", handlesTurnAndScale);
    CU_add_test(suite, "The camera flies where it looks", cameraFliesWhereItLooks);
}
