#include "pray_engine_tests.h"
#include "pray_plugins.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <string.h>

static char calls[64]; // One letter for each
static bool isHolding;

static void note(char letter)
{
    size_t length = strlen(calls);
    calls[length] = letter;
    calls[length + 1] = '\0';
}

static void checkCalls(const char *expected)
{
    CU_ASSERT_STRING_EQUAL(calls, expected);
    calls[0] = '\0';
}

static void initA(void)
{
    note('i');
}

static void destroyA(void)
{
    note('d');
}

static void startA(void)
{
    note('s');
}

static void stopA(void)
{
    note('e');
}

static void updateA(void)
{
    note('u');
}

static void processA(void)
{
    note('p');
}

static void initB(void)
{
    note('I');
}

static void destroyB(void)
{
    note('D');
}

static void updateB(void)
{
    note('U');
}

static bool holds(void)
{
    return isHolding;
}

static bool isFor3D(const Scene *scene)
{
    return scene->mode == SCENE_3D;
}

static const PrayAction ACTIONS[] = {{"toggle", {PRAY_KEY(KEY_F4)}}};

static void addBoth(void)
{
    PrayPlugin a = {
        .system =
            {.name = "A", .init = initA, .destroy = destroyA, .start = startA, .stop = stopA, .gameUpdate = updateA},
        .input = {"A", ACTIONS, 1},
        .isWanted = isFor3D,
        .renderPostProcess = processA,
        .holdsScene = holds,
    };
    PrayPlugin b = {.system = {.name = "B", .init = initB, .destroy = destroyB, .gameUpdate = updateB}};
    CU_ASSERT_EQUAL(prayPluginsAdd(a), RC_OK);
    CU_ASSERT_EQUAL(prayPluginsAdd(b), RC_OK);
}

static void pluginsOutliveScenes(void)
{
    u64 memory = tMemGetStats().current;
    calls[0] = '\0';
    addBoth();
    checkCalls("");
    prayPluginsInit();
    checkCalls("iI");
    Scene scene = {.mode = SCENE_3D};
    for (int i = 0; i < 2; i++)
    {
        prayPluginsEnterScene(&scene);
        praySystemsRunGameUpdate(prayPluginsSystems());
        prayPluginsRunPostProcess();
        prayPluginsLeaveScene();
        checkCalls("suUpe");
    }
    prayPluginsDestroy();
    checkCalls("Dd");
    CU_ASSERT_EQUAL(tMemGetStats().current, memory);
}

static void pluginsCanSkipScenes(void)
{
    addBoth();
    prayPluginsInit();
    calls[0] = '\0';
    Scene menu = {.mode = SCENE_2D};
    Scene level = {.mode = SCENE_3D};
    isHolding = true;
    prayPluginsEnterScene(&menu);
    prayInputUpdate();
    praySystemsRunGameUpdate(prayPluginsSystems());
    checkCalls("U");
    CU_ASSERT_FALSE(prayPluginsHavePostProcess());
    CU_ASSERT_FALSE(prayPluginsHoldScene());
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
    prayPluginsLeaveScene();

    prayPluginsEnterScene(&level);
    prayInputUpdate();
    CU_ASSERT_TRUE(prayPluginsHavePostProcess());
    CU_ASSERT_TRUE(prayPluginsHoldScene());
    CU_ASSERT_STRING_EQUAL(prayInputMapAt(0)->name, "A");
    CU_ASSERT_EQUAL(prayInputMapAt(0)->layer, PRAY_INPUT_PLUGIN);
    isHolding = false;
    CU_ASSERT_FALSE(prayPluginsHoldScene());
    prayPluginsLeaveScene();
    prayPluginsDestroy();
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
}

static void pluginsAreRegisteredBefore(void)
{
    prayPluginsInit();
    CU_ASSERT_NOT_EQUAL(prayPluginsAdd((PrayPlugin){.system = {.name = "Late"}}), RC_OK);
    prayPluginsDestroy();
}

static void nothingHappensWithoutPlugins(void)
{
    Scene scene = {.mode = SCENE_3D};
    prayPluginsInit();
    prayPluginsEnterScene(&scene);
    praySystemsRunGameUpdate(prayPluginsSystems());
    CU_ASSERT_FALSE(prayPluginsHoldScene());
    CU_ASSERT_FALSE(prayPluginsHavePostProcess());
    prayPluginsLeaveScene();
    prayPluginsDestroy();
}

void registerPluginTests(void)
{
    CU_pSuite suite = CU_add_suite("Plugins", NULL, NULL);
    CU_add_test(suite, "Plugins outlive scenes", pluginsOutliveScenes);
    CU_add_test(suite, "Plugins can skip scenes", pluginsCanSkipScenes);
    CU_add_test(suite, "Plugins are registered before", pluginsAreRegisteredBefore);
    CU_add_test(suite, "Nothing happens without plugins", nothingHappensWithoutPlugins);
}
