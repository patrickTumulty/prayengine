#include "input_tests.h"
#include "pray_input.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stdio.h>
#include <string.h>

static bool keys[512];
static bool mouse[8];
static bool pad[32];

static bool isKey(int key)
{
    return keys[key];
}

static bool isMouse(int button)
{
    return mouse[button];
}

static bool isPad(int button)
{
    return pad[button];
}

static float axes[PRAY_AXIS_DIRECTION_COUNT];

static float axis(int direction)
{
    return axes[direction];
}

static const PrayInputSource FAKE = {isKey, isKey, isKey, isMouse, isMouse, isPad, isPad, axis};

static void release(void)
{
    memset(keys, 0, sizeof(keys));
    memset(mouse, 0, sizeof(mouse));
    memset(pad, 0, sizeof(pad));
    memset(axes, 0, sizeof(axes));
}

static const PrayAction MOVE = {"move", {PRAY_KEY(KEY_S), PRAY_PAD(GAMEPAD_BUTTON_LEFT_FACE_DOWN)}};
static const PrayAction SAVE = {"save", {PRAY_KEY_WITH(KEY_S, PRAY_CTRL)}};
static const PrayAction SAVE_AS = {"saveAs", {PRAY_KEY_WITH(KEY_S, PRAY_CTRL | PRAY_SHIFT)}};
static const PrayAction SELECT = {"select", {PRAY_MOUSE(MOUSE_BUTTON_LEFT)}};
static const PrayAction FASTER = {"faster", {PRAY_KEY(KEY_LEFT_SHIFT)}};

static void modifiersHaveToMatch(void)
{
    prayInputSetSource(&FAKE);
    release();
    keys[KEY_S] = true;
    CU_ASSERT_TRUE(prayActionPressed(&MOVE));
    CU_ASSERT_FALSE(prayActionPressed(&SAVE));
    keys[KEY_LEFT_SHIFT] = true;
    CU_ASSERT_TRUE(prayActionDown(&MOVE));
    CU_ASSERT_TRUE(prayActionDown(&FASTER));
    keys[KEY_RIGHT_CONTROL] = true;
    CU_ASSERT_FALSE(prayActionPressed(&MOVE));
    CU_ASSERT_FALSE(prayActionPressed(&SAVE));
    CU_ASSERT_TRUE(prayActionPressed(&SAVE_AS));
    CU_ASSERT_TRUE(prayActionDown(&FASTER));
    keys[KEY_LEFT_SHIFT] = false;
    CU_ASSERT_TRUE(prayActionPressed(&SAVE));
    prayInputSetSource(NULL);
}

static void capturedDevicesAreIgnored(void)
{
    prayInputSetSource(&FAKE);
    release();
    keys[KEY_S] = true;
    mouse[MOUSE_BUTTON_LEFT] = true;
    prayInputCapture(true, false);
    CU_ASSERT_FALSE(prayActionDown(&MOVE));
    CU_ASSERT_TRUE(prayActionDown(&SELECT));
    prayInputCapture(false, true);
    CU_ASSERT_TRUE(prayActionDown(&MOVE));
    CU_ASSERT_FALSE(prayActionDown(&SELECT));
    prayInputCapture(true, true);
    pad[GAMEPAD_BUTTON_LEFT_FACE_DOWN] = true;
    CU_ASSERT_TRUE(prayActionDown(&MOVE));
    CU_ASSERT_EQUAL(prayActionAxis(&MOVE, &SAVE), -1);
    prayInputCapture(false, false);
    prayInputSetSource(NULL);
}

static void checkText(PrayBinding binding, const char *text)
{
    CU_ASSERT_STRING_EQUAL(prayBindingText(binding), text);
    PrayBinding read;
    CU_ASSERT_TRUE(prayBindingFromText(text, &read));
    CU_ASSERT_EQUAL(read.kind, binding.kind);
    CU_ASSERT_EQUAL(read.code, binding.code);
    CU_ASSERT_EQUAL(read.modifiers, binding.modifiers);
}

static void bindingsAreReadableText(void)
{
    checkText((PrayBinding)PRAY_KEY_WITH(KEY_Z, PRAY_CTRL | PRAY_SHIFT), "Ctrl+Shift+Z");
    checkText((PrayBinding)PRAY_KEY(KEY_BACKSLASH), "\\");
    checkText((PrayBinding)PRAY_KEY(KEY_DELETE), "Delete");
    checkText((PrayBinding)PRAY_MOUSE(MOUSE_BUTTON_MIDDLE), "Mouse middle");
    checkText((PrayBinding)PRAY_PAD(GAMEPAD_BUTTON_RIGHT_FACE_DOWN), "Pad A");
    checkText((PrayBinding)PRAY_PAD_AXIS(PRAY_RIGHT_STICK_DOWN), "Pad right stick down");
    checkText((PrayBinding)PRAY_PAD_AXIS(PRAY_LEFT_TRIGGER), "Pad left trigger");
    PrayBinding binding;
    CU_ASSERT_FALSE(prayBindingFromText("Ctrl+", &binding));
    CU_ASSERT_FALSE(prayBindingFromText("Ctrl+Pad A", &binding));
    CU_ASSERT_FALSE(prayBindingFromText("Hyper", &binding));
    CU_ASSERT_EQUAL(binding.kind, PRAY_BINDING_NONE);
}

static void bindingsAreSavedAndLoaded(void)
{
    const char *path = "prayinput_test.toml";
    PrayAction saved[] = {SAVE, {"jump", {PRAY_KEY(KEY_APOSTROPHE), PRAY_KEY(KEY_BACKSLASH)}}, {"unbound", {{0}}}};
    CU_ASSERT_EQUAL(prayActionsSave(saved, 3, path), RC_OK);
    PrayAction loaded[] = {{"save", {{0}}}, {"jump", {{0}}}, {"unbound", {PRAY_KEY(KEY_A)}}, MOVE};
    CU_ASSERT_EQUAL(prayActionsLoad(loaded, 4, path), RC_OK);
    CU_ASSERT_EQUAL(loaded[0].bindings[0].modifiers, PRAY_CTRL);
    CU_ASSERT_EQUAL(loaded[1].bindings[1].code, KEY_BACKSLASH);
    CU_ASSERT_EQUAL(loaded[2].bindings[0].kind, PRAY_BINDING_NONE);
    CU_ASSERT_EQUAL(loaded[3].bindings[0].code, KEY_S);

    FILE *file = fopen(path, "w");
    fputs("save = ['Q']\njump = ['Nothing']\n", file);
    fclose(file);
    CU_ASSERT_EQUAL(prayActionsLoad(loaded, 4, path), RC_BAD_INPUT_ARG);
    CU_ASSERT_EQUAL(loaded[0].bindings[0].code, KEY_S);
    remove(path);
    CU_ASSERT_EQUAL(prayActionsLoad(loaded, 4, path), RC_NOT_FOUND);
}

// ---------------------------------------------------------------- Axes

static const PrayAction THRUST = {"thrust", {PRAY_KEY(KEY_SPACE), PRAY_PAD_AXIS(PRAY_RIGHT_TRIGGER)}};

static void axesHaveAnAmount(void)
{
    prayInputSetSource(&FAKE);
    release();
    axes[PRAY_RIGHT_TRIGGER] = 0.25f;
    CU_ASSERT_EQUAL(prayActionAmount(&THRUST), 0.25f);
    CU_ASSERT_EQUAL(prayActionAmountFrom(&THRUST, PRAY_DEVICE_KEYBOARD), 0);
    keys[KEY_SPACE] = true;
    CU_ASSERT_EQUAL(prayActionAmount(&THRUST), 1);
    CU_ASSERT_EQUAL(prayActionAmountFrom(&THRUST, PRAY_DEVICE_GAMEPAD), 0.25f);
    prayInputSetSource(NULL);
}

static void axesArePressedOnce(void)
{
    prayInputSetSource(&FAKE);
    release();
    prayInputUpdate();
    axes[PRAY_RIGHT_TRIGGER] = 0.4f;
    prayInputUpdate();
    CU_ASSERT_FALSE(prayActionDown(&THRUST));
    axes[PRAY_RIGHT_TRIGGER] = 0.8f;
    prayInputUpdate();
    CU_ASSERT_TRUE(prayActionPressed(&THRUST));
    prayInputUpdate();
    CU_ASSERT_FALSE(prayActionPressed(&THRUST));
    CU_ASSERT_TRUE(prayActionDown(&THRUST));
    release();
    prayInputUpdate();
    prayInputSetSource(NULL);
}

// ---------------------------------------------------------------- Maps

static const PrayAction WALK[] = {{"walk", {PRAY_KEY(KEY_W)}}, {"use", {PRAY_KEY(KEY_F)}}};
static const PrayAction DRIVE[] = {{"accelerate", {PRAY_KEY(KEY_W)}}, {"lights", {PRAY_KEY(KEY_L)}}};
static const PrayAction TOOL[] = {{"open", {PRAY_KEY_WITH(KEY_F, PRAY_CTRL)}}, {"fill", {PRAY_KEY(KEY_L)}}};
static const PrayAction QUESTION[] = {{"yes", {PRAY_KEY(KEY_L)}}};

static void higherLayersGetKeysFirst(void)
{
    prayInputSetSource(&FAKE);
    release();
    PrayInputMapId drive = prayInputRegister((PrayInputMap){"Drive", DRIVE, 2, PRAY_INPUT_SCENE});
    PrayInputMapId tool = prayInputRegister((PrayInputMap){"Tool", TOOL, 2, PRAY_INPUT_PLUGIN});
    keys[KEY_L] = true;
    CU_ASSERT_TRUE(prayActionPressed(&TOOL[1]));
    CU_ASSERT_FALSE(prayActionPressed(&DRIVE[1]));
    CU_ASSERT_EQUAL(prayActionAmount(&DRIVE[1]), 0);
    CU_ASSERT_STRING_EQUAL(prayInputMapAt(0)->name, "Tool");
    CU_ASSERT_STRING_EQUAL(prayInputMapAt(1)->name, "Drive");
    CU_ASSERT_PTR_NULL(prayInputMapAt(2));

    prayInputSetActive(tool, false);
    CU_ASSERT_TRUE(prayActionPressed(&TOOL[1])); // Only from the next frame on
    CU_ASSERT_FALSE(prayActionPressed(&DRIVE[1]));
    prayInputUpdate();
    CU_ASSERT_FALSE(prayInputIsActive(tool));
    CU_ASSERT_FALSE(prayActionPressed(&TOOL[1]));
    CU_ASSERT_TRUE(prayActionPressed(&DRIVE[1]));
    prayInputUnregister(drive);
    prayInputUnregister(tool);
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
    CU_ASSERT_TRUE(prayActionPressed(&TOOL[1]));
    prayInputSetSource(NULL);
}

static void otherModifiersAreOtherKeys(void)
{
    prayInputSetSource(&FAKE);
    release();
    PrayInputMapId walk = prayInputRegister((PrayInputMap){"Walk", WALK, 2, PRAY_INPUT_SCENE});
    PrayInputMapId tool = prayInputRegister((PrayInputMap){"Tool", TOOL, 2, PRAY_INPUT_PLUGIN});
    keys[KEY_F] = true;
    CU_ASSERT_TRUE(prayActionPressed(&WALK[1]));
    CU_ASSERT_FALSE(prayActionPressed(&TOOL[0]));
    keys[KEY_LEFT_CONTROL] = true;
    CU_ASSERT_FALSE(prayActionPressed(&WALK[1]));
    CU_ASSERT_TRUE(prayActionPressed(&TOOL[0]));
    CU_ASSERT_EQUAL(prayInputFindConflicts(NULL, 0), 0);
    prayInputUnregister(walk);
    prayInputUnregister(tool);
    prayInputSetSource(NULL);
}

static void theFirstMapInALayerWins(void)
{
    prayInputSetSource(&FAKE);
    release();
    PrayInputMapId walk = prayInputRegister((PrayInputMap){"Walk", WALK, 2, PRAY_INPUT_SCENE});
    PrayInputMapId drive = prayInputRegister((PrayInputMap){"Drive", DRIVE, 2, PRAY_INPUT_SCENE});
    keys[KEY_W] = true;
    CU_ASSERT_TRUE(prayActionDown(&WALK[0]));
    CU_ASSERT_FALSE(prayActionDown(&DRIVE[0]));
    PrayInputConflict conflicts[2];
    CU_ASSERT_EQUAL(prayInputFindConflicts(conflicts, 2), 1);
    CU_ASSERT_PTR_EQUAL(conflicts[0].winning, &WALK[0]);
    CU_ASSERT_PTR_EQUAL(conflicts[0].losing, &DRIVE[0]);
    CU_ASSERT_STRING_EQUAL(conflicts[0].loser->name, "Drive");
    CU_ASSERT_EQUAL(conflicts[0].binding.code, KEY_W);
    prayInputSetActive(walk, false);
    prayInputUpdate();
    CU_ASSERT_EQUAL(prayInputFindConflicts(conflicts, 2), 0);
    CU_ASSERT_TRUE(prayActionDown(&DRIVE[0]));
    prayInputUnregister(walk);
    prayInputUnregister(drive);
    prayInputSetSource(NULL);
}

static void onlyTheUiSeesCapturedKeys(void)
{
    prayInputSetSource(&FAKE);
    release();
    PrayInputMapId tool = prayInputRegister((PrayInputMap){"Tool", TOOL, 2, PRAY_INPUT_PLUGIN});
    PrayInputMapId question = prayInputRegister((PrayInputMap){"Question", QUESTION, 1, PRAY_INPUT_UI});
    keys[KEY_L] = true;
    prayInputCapture(true, true);
    CU_ASSERT_TRUE(prayActionPressed(&QUESTION[0]));
    prayInputSetActive(question, false);
    prayInputUpdate();
    CU_ASSERT_FALSE(prayActionPressed(&TOOL[1]));
    prayInputCapture(false, false);
    CU_ASSERT_TRUE(prayActionPressed(&TOOL[1]));
    prayInputUnregister(tool);
    prayInputUnregister(question);
    prayInputSetSource(NULL);
}

static void thereIsALimitOfMaps(void)
{
    PrayInputMapId ids[64];
    int count = 0;
    for (; count < 64; count++)
    {
        ids[count] = prayInputRegister((PrayInputMap){"Walk", WALK, 2, PRAY_INPUT_SCENE});
        if (ids[count] == 0)
        {
            break;
        }
    }
    CU_ASSERT_TRUE(count >= 32 && count < 64);
    for (int i = 0; i < count; i++)
    {
        prayInputUnregister(ids[i]);
    }
    prayInputUnregister(0);
    CU_ASSERT_PTR_NULL(prayInputMapAt(0));
}

void registerInputTests(void)
{
    CU_pSuite suite = CU_add_suite("Input", NULL, NULL);
    CU_add_test(suite, "Modifiers have to match", modifiersHaveToMatch);
    CU_add_test(suite, "Captured devices are ignored", capturedDevicesAreIgnored);
    CU_add_test(suite, "Bindings are readable text", bindingsAreReadableText);
    CU_add_test(suite, "Bindings are saved and loaded", bindingsAreSavedAndLoaded);
    CU_add_test(suite, "Axes have an amount", axesHaveAnAmount);
    CU_add_test(suite, "Axes are pressed once", axesArePressedOnce);
    CU_add_test(suite, "Higher layers get keys first", higherLayersGetKeysFirst);
    CU_add_test(suite, "Other modifiers are other keys", otherModifiersAreOtherKeys);
    CU_add_test(suite, "The first map in a layer wins", theFirstMapInALayerWins);
    CU_add_test(suite, "Only the UI sees captured keys", onlyTheUiSeesCapturedKeys);
    CU_add_test(suite, "There is a limit of maps", thereIsALimitOfMaps);
}
