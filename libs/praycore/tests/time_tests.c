
#include "pray_engine_tests.h"
#include "pray_scene.h"
#include "pray_time.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stdlib.h>

static int stepsDuring(float seconds, float frameSeconds)
{
    int steps = 0;
    int frames = (int)((seconds / frameSeconds) + 0.5f);
    for (int i = 0; i < frames; i++)
    {
        steps += prayTimeAdvance(frameSeconds);
        CU_ASSERT_TRUE(prayTimeStepProgress() >= 0 && prayTimeStepProgress() < 1);
    }
    return steps;
}

static void frameRateTest(void)
{
    const float frameRates[] = {30, 60, 144, 1000};
    for (int i = 0; i < 4; i++)
    {
        prayTimeStart(120);
        // The last step may fall just after the end because of rounding
        CU_ASSERT_TRUE(abs(stepsDuring(10, 1 / frameRates[i]) - 1200) <= 1);
    }
}

static void stepProgressTest(void)
{
    prayTimeStart(100);
    CU_ASSERT_DOUBLE_EQUAL(prayTimeFixedDelta(), 0.01, 0.00001);
    CU_ASSERT_EQUAL(prayTimeAdvance(0.025f), 2);
    CU_ASSERT_DOUBLE_EQUAL(prayTimeDelta(), 0.025, 0.00001);
    CU_ASSERT_DOUBLE_EQUAL(prayTimeStepProgress(), 0.5, 0.001);
    CU_ASSERT_EQUAL(prayTimeAdvance(0.007f), 1);
    CU_ASSERT_DOUBLE_EQUAL(prayTimeStepProgress(), 0.2, 0.001);
}

static void timeScaleTest(void)
{
    prayTimeStart(120);
    prayTimeSetScale(0.25f);
    CU_ASSERT_TRUE(abs(stepsDuring(10, 1.0f / 60) - 300) <= 1);
    prayTimeSetScale(0);
    CU_ASSERT_EQUAL(stepsDuring(10, 1.0f / 60), 0);
    CU_ASSERT_EQUAL(prayTimeDelta(), 0);
    prayTimeSetScale(-1);
    CU_ASSERT_EQUAL(prayTimeGetScale(), 0);

    prayTimeStart(120);
    CU_ASSERT_EQUAL(prayTimeGetScale(), 1);
}

static void slowFrameTest(void)
{
    prayTimeStart(120);
    CU_ASSERT_TRUE(prayTimeAdvance(5) <= 12);
    CU_ASSERT_TRUE(prayTimeAdvance(1.0f / 120) <= 2);
}

static void sceneFixedRateTest(void)
{
    Scene *scene = praySceneNew("Scene", (SceneCallbacks){0});
    CU_ASSERT_EQUAL(scene->fixedRate, SCENE_DEFAULT_FIXED_RATE);
    praySceneSetFixedRate(scene, 120);
    CU_ASSERT_EQUAL(scene->fixedRate, 120);
    praySceneSetFixedRate(scene, 0);
    CU_ASSERT_EQUAL(scene->fixedRate, SCENE_DEFAULT_FIXED_RATE);
    praySceneFree(scene);
}

void registerTimeTests(void)
{
    CU_pSuite suite = CU_add_suite("Time Tests", NULL, NULL);
    CU_add_test(suite, "Same Steps at Any Frame Rate", frameRateTest);
    CU_add_test(suite, "Step Progress", stepProgressTest);
    CU_add_test(suite, "Time Scale", timeScaleTest);
    CU_add_test(suite, "Slow Frame", slowFrameTest);
    CU_add_test(suite, "Scene Fixed Rate", sceneFixedRateTest);
}
