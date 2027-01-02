#include "pray_input.h"
#include "pray_input_maps.h"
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

static float padAxis(int direction)
{
    static const struct
    {
        GamepadAxis axis;
        float sign;
    } STICKS[] = {
        [PRAY_LEFT_STICK_LEFT] = {GAMEPAD_AXIS_LEFT_X, -1},
        [PRAY_LEFT_STICK_RIGHT] = {GAMEPAD_AXIS_LEFT_X, 1},
        [PRAY_LEFT_STICK_UP] = {GAMEPAD_AXIS_LEFT_Y, -1},
        [PRAY_LEFT_STICK_DOWN] = {GAMEPAD_AXIS_LEFT_Y, 1},
        [PRAY_RIGHT_STICK_LEFT] = {GAMEPAD_AXIS_RIGHT_X, -1},
        [PRAY_RIGHT_STICK_RIGHT] = {GAMEPAD_AXIS_RIGHT_X, 1},
        [PRAY_RIGHT_STICK_UP] = {GAMEPAD_AXIS_RIGHT_Y, -1},
        [PRAY_RIGHT_STICK_DOWN] = {GAMEPAD_AXIS_RIGHT_Y, 1},
    };
    int gamepad = prayGamepadFind();
    if (gamepad == PRAY_NO_GAMEPAD)
    {
        return 0;
    }
    float amount = 0;
    if (direction == PRAY_LEFT_TRIGGER || direction == PRAY_RIGHT_TRIGGER)
    {
        GamepadAxis trigger = direction == PRAY_LEFT_TRIGGER ? GAMEPAD_AXIS_LEFT_TRIGGER : GAMEPAD_AXIS_RIGHT_TRIGGER;
        amount = (GetGamepadAxisMovement(gamepad, trigger) + 1) * 0.5f; // They report -1 when nobody touches them
    }
    else
    {
        amount = GetGamepadAxisMovement(gamepad, STICKS[direction].axis) * STICKS[direction].sign;
    }
    return amount < 0 ? 0 : (amount > 1 ? 1 : amount);
}

static const PrayInputSource RAYLIB = {
    .isKeyDown = IsKeyDown,
    .isKeyPressed = IsKeyPressed,
    .isKeyRepeated = isRepeated,
    .isMouseDown = IsMouseButtonDown,
    .isMousePressed = IsMouseButtonPressed,
    .isPadDown = isPadDown,
    .isPadPressed = isPadPressed,
    .padAxis = padAxis,
};

typedef struct
{
    const PrayInputSource *source;
    bool isKeyboardCaptured;
    bool isMouseCaptured;
    PrayDevice device;
    bool isAxisDown[PRAY_AXIS_DIRECTION_COUNT];
    bool wasAxisDown[PRAY_AXIS_DIRECTION_COUNT];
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

int prayInputModifiers(void)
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
    bool hasModifiers = binding.kind == PRAY_BINDING_KEY || binding.kind == PRAY_BINDING_MOUSE;
    if (!hasModifiers || (binding.kind == PRAY_BINDING_KEY && isModifierKey(binding.code)))
    {
        return true;
    }
    int held = prayInputModifiers();
    return held == binding.modifiers || (binding.modifiers == 0 && held == PRAY_SHIFT);
}

typedef enum
{
    CHECK_DOWN,
    CHECK_PRESSED,
    CHECK_REPEATED,
} Check;

static bool isAxisTriggered(int direction, Check check)
{
    return context.isAxisDown[direction] && (check == CHECK_DOWN || !context.wasAxisDown[direction]);
}

static bool isBindingTriggered(PrayBinding binding, Check check)
{
    const PrayInputSource *source = context.source;
    switch (binding.kind)
    {
    case PRAY_BINDING_KEY:
        return check == CHECK_DOWN      ? source->isKeyDown(binding.code)
               : check == CHECK_PRESSED ? source->isKeyPressed(binding.code)
                                        : source->isKeyRepeated(binding.code);
    case PRAY_BINDING_MOUSE:
        return check == CHECK_DOWN ? source->isMouseDown(binding.code) : source->isMousePressed(binding.code);
    case PRAY_BINDING_GAMEPAD:
        return check == CHECK_DOWN ? source->isPadDown(binding.code) : source->isPadPressed(binding.code);
    case PRAY_BINDING_AXIS:
        return isAxisTriggered(binding.code, check);
    case PRAY_BINDING_NONE:
        break;
    }
    return false;
}

static bool isCaptured(PrayBinding binding, const PrayInputMap *map)
{
    if (map != NULL && map->layer == PRAY_INPUT_UI)
    {
        return false;
    }
    return (binding.kind == PRAY_BINDING_KEY && context.isKeyboardCaptured) ||
           (binding.kind == PRAY_BINDING_MOUSE && context.isMouseCaptured);
}

// Whether the action may react to what is bound to it, apart from being pressed
static bool isAvailable(PrayBinding binding, const PrayInputOwner *owner)
{
    return !isCaptured(binding, owner->map) && doModifiersMatch(binding) &&
           !prayInputMapsTake(binding, owner, doModifiersMatch);
}

static bool isTriggered(const PrayAction *action, Check check)
{
    PrayInputOwner owner = prayInputMapsOwner(action);
    if (owner.isAsleep)
    {
        return false;
    }
    for (int i = 0; i < PRAY_ACTION_MAX_BINDINGS; i++)
    {
        PrayBinding binding = action->bindings[i];
        // Most keys aren't pressed, so that goes first
        if (isBindingTriggered(binding, check) && isAvailable(binding, &owner))
        {
            return true;
        }
    }
    return false;
}

bool prayActionPressed(const PrayAction *action)
{
    return isTriggered(action, CHECK_PRESSED);
}

bool prayActionRepeated(const PrayAction *action)
{
    return isTriggered(action, CHECK_REPEATED);
}

bool prayActionDown(const PrayAction *action)
{
    return isTriggered(action, CHECK_DOWN);
}

static float axisAmount(int direction)
{
    return context.source->padAxis != NULL ? context.source->padAxis(direction) : 0;
}

float prayActionAmountFrom(const PrayAction *action, PrayDevice device)
{
    PrayInputOwner owner = prayInputMapsOwner(action);
    float most = 0;
    for (int i = 0; i < PRAY_ACTION_MAX_BINDINGS && !owner.isAsleep; i++)
    {
        PrayBinding binding = action->bindings[i];
        bool isOfGamepad = binding.kind == PRAY_BINDING_GAMEPAD || binding.kind == PRAY_BINDING_AXIS;
        if (binding.kind == PRAY_BINDING_NONE || isOfGamepad != (device == PRAY_DEVICE_GAMEPAD))
        {
            continue;
        }
        float amount = binding.kind == PRAY_BINDING_AXIS         ? axisAmount(binding.code)
                       : isBindingTriggered(binding, CHECK_DOWN) ? 1
                                                                 : 0;
        if (amount > most && isAvailable(binding, &owner))
        {
            most = amount;
        }
    }
    return most;
}

float prayActionAmount(const PrayAction *action)
{
    float keyboard = prayActionAmountFrom(action, PRAY_DEVICE_KEYBOARD);
    float gamepad = prayActionAmountFrom(action, PRAY_DEVICE_GAMEPAD);
    return keyboard > gamepad ? keyboard : gamepad;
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

static void updateAxes(void)
{
    const float PRESSED_FROM = 0.5f;
    for (int i = 0; i < PRAY_AXIS_DIRECTION_COUNT; i++)
    {
        context.wasAxisDown[i] = context.isAxisDown[i];
        context.isAxisDown[i] = axisAmount(i) >= PRESSED_FROM;
    }
}

void prayInputUpdate(void)
{
    updateAxes();
    prayInputMapsUpdate();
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
