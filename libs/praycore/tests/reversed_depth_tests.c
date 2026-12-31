#include "pray_engine_tests.h"
#include "pray_reversed_depth.h"
#include "raymath.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>

static const float NEAR_PLANE = 0.5f;
static const float FAR_PLANE = 30000;

static Vector4 project(Matrix projection, float distance)
{
    return QuaternionTransform((Vector4){0.3f, -0.2f, -distance, 1}, projection);
}

static float depthAt(Matrix projection, float distance)
{
    Vector4 position = project(projection, distance);
    return position.z / position.w;
}

static void perspectiveTest(void)
{
    Matrix standard = MatrixPerspective(60 * DEG2RAD, 1.6, NEAR_PLANE, FAR_PLANE);
    Matrix projection = prayReversedDepthProjection(standard);
    CU_ASSERT_DOUBLE_EQUAL(depthAt(projection, NEAR_PLANE), 1, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(depthAt(projection, 1000), NEAR_PLANE / 1000, 0.000001);
    CU_ASSERT_TRUE(depthAt(projection, 100 * FAR_PLANE) > 0);
}

static void samePlaceOnScreenTest(void)
{
    Matrix standard = MatrixPerspective(60 * DEG2RAD, 1.6, NEAR_PLANE, FAR_PLANE);
    Vector4 before = project(standard, 70);
    Vector4 after = project(prayReversedDepthProjection(standard), 70);
    CU_ASSERT_EQUAL(before.x, after.x);
    CU_ASSERT_EQUAL(before.y, after.y);
    CU_ASSERT_EQUAL(before.w, after.w);
}

static void distantSurfacesTest(void)
{
    Matrix projection = prayReversedDepthProjection(MatrixPerspective(60 * DEG2RAD, 1.6, NEAR_PLANE, FAR_PLANE));
    CU_ASSERT_TRUE(depthAt(projection, 10000) > depthAt(projection, 10000.01f));
}

static void orthographicTest(void)
{
    Matrix projection = prayReversedDepthProjection(MatrixOrtho(-1, 1, -1, 1, 1, 101));
    CU_ASSERT_DOUBLE_EQUAL(depthAt(projection, 1), 1, 0.0001);
    CU_ASSERT_DOUBLE_EQUAL(depthAt(projection, 51), 0.5, 0.0001);
    CU_ASSERT_DOUBLE_EQUAL(depthAt(projection, 101), 0, 0.0001);
}

void registerReversedDepthTests(void)
{
    CU_pSuite suite = CU_add_suite("Reversed Depth Tests", NULL, NULL);
    CU_add_test(suite, "Perspective", perspectiveTest);
    CU_add_test(suite, "Same place on the screen", samePlaceOnScreenTest);
    CU_add_test(suite, "Distant surfaces", distantSurfacesTest);
    CU_add_test(suite, "Orthographic", orthographicTest);
}
