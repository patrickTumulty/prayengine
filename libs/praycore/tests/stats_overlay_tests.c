#include "pray_engine_tests.h"
#include "pray_plugins.h"
#include "pray_stats_overlay.h"
#include "praystats.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>

static int pressedKey = KEY_NULL;

static bool isPressedKey(int key)
{
    return key == pressedKey;
}

static bool isNothing(int code)
{
    (void)code;
    return false;
}

static const PrayInputSource KEYBOARD = {
    .isKeyDown = isPressedKey,
    .isKeyPressed = isPressedKey,
    .isKeyRepeated = isPressedKey,
    .isMouseDown = isNothing,
    .isMousePressed = isNothing,
    .isPadDown = isNothing,
    .isPadPressed = isNothing,
};

static void press(SystemsContext *systems, KeyboardKey key)
{
    pressedKey = key;
    prayInputUpdate();
    praySystemsRunGameUpdate(systems);
    pressedKey = KEY_NULL;
}

static void checkInputMapIsRegisteredOnce(void)
{
    prayInputUpdate();
    const PrayInputMap *map = prayInputMapAt(0);
    CU_ASSERT_PTR_NOT_NULL_FATAL(map);
    CU_ASSERT_STRING_EQUAL(map->name, "Stats overlay");
    CU_ASSERT_EQUAL(map->layer, PRAY_INPUT_PLUGIN);
    CU_ASSERT_PTR_NULL(prayInputMapAt(1));
}

static void pluginStaysShownBetweenScenes(void)
{
    prayInputSetSource(&KEYBOARD);
    Scene menu = {.mode = SCENE_2D};
    Scene level = {.mode = SCENE_3D};
    prayPluginsAdd(prayStatsOverlayPlugin((StatsOverlayOptions){.toggleKey = KEY_F5, .windowKey = KEY_F6}));
    prayPluginsInit();

    prayPluginsEnterScene(&menu);
    checkInputMapIsRegisteredOnce();
    CU_ASSERT_FALSE(prayStatsIsEnabled());
    press(prayPluginsSystems(), KEY_F5);
    CU_ASSERT_TRUE(prayStatsIsEnabled());
    prayPluginsLeaveScene();

    prayPluginsEnterScene(&level);
    checkInputMapIsRegisteredOnce();
    CU_ASSERT_TRUE(prayStatsIsEnabled());
    press(prayPluginsSystems(), KEY_F6);
    CU_ASSERT_TRUE(prayStatsGetWindow() > PRAY_STATS_DEFAULT_WINDOW);
    press(prayPluginsSystems(), KEY_F5);
    CU_ASSERT_FALSE(prayStatsIsEnabled());
    prayPluginsLeaveScene();

    prayPluginsDestroy();
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
    prayInputSetSource(NULL);
}

static void overlayWorksInOneScene(void)
{
    prayInputSetSource(&KEYBOARD);
    SystemsContext systems = {0};
    praySystemsContextInit(&systems);
    prayRegisterStatsOverlay(&systems, (StatsOverlayOptions){.toggleKey = KEY_F5, .startsVisible = true});
    praySystemsRunInit(&systems);
    checkInputMapIsRegisteredOnce();
    CU_ASSERT_TRUE(prayStatsIsEnabled());
    press(&systems, KEY_F5);
    CU_ASSERT_FALSE(prayStatsIsEnabled());
    praySystemsRunDestroy(&systems);
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
    praySystemsContextDestroy(&systems);
    prayInputSetSource(NULL);
}

void registerStatsOverlayTests(void)
{
    CU_pSuite suite = CU_add_suite("Stats overlay", NULL, NULL);
    CU_add_test(suite, "Plugin stays shown between scenes", pluginStaysShownBetweenScenes);
    CU_add_test(suite, "Overlay works in one scene", overlayWorksInOneScene);
}
