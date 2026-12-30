#include "pray_input.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <stddef.h>

#define MAX_GAMEPADS 4

int prayGamepadFind(void)
{
    for (int i = 0; i < MAX_GAMEPADS; i++)
    {
        if (IsGamepadAvailable(i) && glfwJoystickIsGamepad(i))
        {
            return i;
        }
    }
    return PRAY_NO_GAMEPAD;
}

static bool isRepeated(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static bool isPadDown(int button)
{
    int gamepad = prayGamepadFind();
    return gamepad != PRAY_NO_GAMEPAD && IsGamepadButtonDown(gamepad, button);
}

static bool isPadPressed(int button)
{
    int gamepad = prayGamepadFind();
    return gamepad != PRAY_NO_GAMEPAD && IsGamepadButtonPressed(gamepad, button);
}

static const PrayInputSource RAYLIB = {
    .isKeyDown = IsKeyDown,
    .isKeyPressed = IsKeyPressed,
    .isKeyRepeated = isRepeated,
    .isMouseDown = IsMouseButtonDown,
    .isMousePressed = IsMouseButtonPressed,
    .isPadDown = isPadDown,
    .isPadPressed = isPadPressed,
};

typedef struct
{
    const PrayInputSource *source;
    bool isKeyboardCaptured;
    bool isMouseCaptured;
    PrayDevice device;
} InputContext;

static InputContext context = {.source = &RAYLIB};

void prayInputSetSource(const PrayInputSource *source)
{
    context.source = source != NULL ? source : &RAYLIB;
}

void prayInputCapture(bool isKeyboardCaptured, bool isMouseCaptured)
{
    context.isKeyboardCaptured = isKeyboardCaptured;
    context.isMouseCaptured = isMouseCaptured;
}

// ---------------------------------------------------------------- Actions

static int heldModifiers(void)
{
    const PrayInputSource *source = context.source;
    bool isCtrl = source->isKeyDown(KEY_LEFT_CONTROL) || source->isKeyDown(KEY_RIGHT_CONTROL);
    bool isShift = source->isKeyDown(KEY_LEFT_SHIFT) || source->isKeyDown(KEY_RIGHT_SHIFT);
    bool isAlt = source->isKeyDown(KEY_LEFT_ALT) || source->isKeyDown(KEY_RIGHT_ALT);
    return (isCtrl ? PRAY_CTRL : 0) | (isShift ? PRAY_SHIFT : 0) | (isAlt ? PRAY_ALT : 0);
}

static bool isModifierKey(int key)
{
    return key >= KEY_LEFT_SHIFT && key <= KEY_RIGHT_SUPER;
}

static bool doModifiersMatch(PrayBinding binding)
{
    if (binding.kind == PRAY_BINDING_KEY && isModifierKey(binding.code))
    {
        return true;
    }
    int held = heldModifiers();
    return held == binding.modifiers || (binding.modifiers == 0 && held == PRAY_SHIFT);
}

typedef bool (*StateCheck)(int code);

static bool isTriggered(const PrayAction *action, StateCheck key, StateCheck mouse, StateCheck pad)
{
    for (int i = 0; i < PRAY_ACTION_MAX_BINDINGS; i++)
    {
        PrayBinding binding = action->bindings[i];
        bool isActive = false;
        switch (binding.kind)
        {
        case PRAY_BINDING_KEY:
            isActive = !context.isKeyboardCaptured && key(binding.code) && doModifiersMatch(binding);
            break;
        case PRAY_BINDING_MOUSE:
            isActive = !context.isMouseCaptured && mouse(binding.code) && doModifiersMatch(binding);
            break;
        case PRAY_BINDING_GAMEPAD:
            isActive = pad(binding.code);
            break;
        case PRAY_BINDING_NONE:
            break;
        }
        if (isActive)
        {
            return true;
        }
    }
    return false;
}

bool prayActionPressed(const PrayAction *action)
{
    const PrayInputSource *source = context.source;
    return isTriggered(action, source->isKeyPressed, source->isMousePressed, source->isPadPressed);
}

bool prayActionRepeated(const PrayAction *action)
{
    const PrayInputSource *source = context.source;
    return isTriggered(action, source->isKeyRepeated, source->isMousePressed, source->isPadPressed);
}

bool prayActionDown(const PrayAction *action)
{
    const PrayInputSource *source = context.source;
    return isTriggered(action, source->isKeyDown, source->isMouseDown, source->isPadDown);
}

float prayActionAxis(const PrayAction *negative, const PrayAction *positive)
{
    return (prayActionDown(positive) ? 1.0f : 0.0f) - (prayActionDown(negative) ? 1.0f : 0.0f);
}

// ---------------------------------------------------------------- The last device

static bool isGamepadUsed(void)
{
    const float DEADZONE = 0.3f;
    int gamepad = prayGamepadFind();
    if (gamepad == PRAY_NO_GAMEPAD)
    {
        return false;
    }
    for (int button = GAMEPAD_BUTTON_LEFT_FACE_UP; button <= GAMEPAD_BUTTON_RIGHT_THUMB; button++)
    {
        if (IsGamepadButtonDown(gamepad, button))
        {
            return true;
        }
    }
    for (int axis = GAMEPAD_AXIS_LEFT_X; axis <= GAMEPAD_AXIS_RIGHT_Y; axis++)
    {
        float value = GetGamepadAxisMovement(gamepad, axis);
        if (value > DEADZONE || value < -DEADZONE)
        {
            return true;
        }
    }
    return false;
}

static bool isKeyboardUsed(void)
{
    for (int key = KEY_SPACE; key <= KEY_KB_MENU; key++)
    {
        if (IsKeyDown(key))
        {
            return true;
        }
    }
    Vector2 moved = GetMouseDelta();
    return moved.x != 0 || moved.y != 0 || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

void prayInputUpdate(void)
{
    if (isGamepadUsed())
    {
        context.device = PRAY_DEVICE_GAMEPAD;
    }
    else if (isKeyboardUsed())
    {
        context.device = PRAY_DEVICE_KEYBOARD;
    }
}

PrayDevice prayInputDevice(void)
{
    return context.device;
}
