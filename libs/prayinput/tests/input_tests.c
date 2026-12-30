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

static const PrayInputSource FAKE = {isKey, isKey, isKey, isMouse, isMouse, isPad, isPad};

static void release(void)
{
    memset(keys, 0, sizeof(keys));
    memset(mouse, 0, sizeof(mouse));
    memset(pad, 0, sizeof(pad));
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

void registerInputTests(void)
{
    CU_pSuite suite = CU_add_suite("Input", NULL, NULL);
    CU_add_test(suite, "Modifiers have to match", modifiersHaveToMatch);
    CU_add_test(suite, "Captured devices are ignored", capturedDevicesAreIgnored);
    CU_add_test(suite, "Bindings are readable text", bindingsAreReadableText);
    CU_add_test(suite, "Bindings are saved and loaded", bindingsAreSavedAndLoaded);
}
