#ifndef PRAY_INPUT_H
#define PRAY_INPUT_H

#include "common_types.h"
#include "raylib.h"

/*
 * Actions instead of keys, so that players can change what triggers them. A
 * game lists its actions once, with what they are bound to at first:
 *
 * enum { ACTION_JUMP, ACTION_SAVE, ACTION_COUNT };
 *
 * static PrayAction actions[ACTION_COUNT] = {
 *     [ACTION_JUMP] = {"jump", {PRAY_KEY(KEY_SPACE), PRAY_PAD(GAMEPAD_BUTTON_RIGHT_FACE_DOWN)}},
 *     [ACTION_SAVE] = {"save", {PRAY_KEY_WITH(KEY_S, PRAY_CTRL)}},
 * };
 *
 * if (prayActionPressed(&actions[ACTION_JUMP])) ...
 *
 * Read them in gameUpdate. Several lists are fine, such as one for each scene.
 */

typedef enum
{
    PRAY_BINDING_NONE,
    PRAY_BINDING_KEY,
    PRAY_BINDING_MOUSE,
    PRAY_BINDING_GAMEPAD,
} PrayBindingKind;

typedef enum
{
    PRAY_CTRL = 1 << 0,
    PRAY_SHIFT = 1 << 1,
    PRAY_ALT = 1 << 2,
} PrayModifier;

typedef struct
{
    PrayBindingKind kind;
    int code;      // A KeyboardKey, MouseButton or GamepadButton
    int modifiers; // PrayModifier values, only for keys and the mouse
} PrayBinding;

#define PRAY_KEY(KEY)                                                                                                  \
    {                                                                                                                  \
        PRAY_BINDING_KEY, (KEY), 0                                                                                     \
    }
#define PRAY_KEY_WITH(KEY, MODIFIERS)                                                                                  \
    {                                                                                                                  \
        PRAY_BINDING_KEY, (KEY), (MODIFIERS)                                                                           \
    }
#define PRAY_MOUSE(BUTTON)                                                                                             \
    {                                                                                                                  \
        PRAY_BINDING_MOUSE, (BUTTON), 0                                                                                \
    }
#define PRAY_PAD(BUTTON)                                                                                               \
    {                                                                                                                  \
        PRAY_BINDING_GAMEPAD, (BUTTON), 0                                                                              \
    }

#define PRAY_ACTION_MAX_BINDINGS 3

typedef struct
{
    const char *name; // In the file with the bindings
    PrayBinding bindings[PRAY_ACTION_MAX_BINDINGS];
} PrayAction;

/*
 * Modifiers have to match: Ctrl+S doesn't trigger an action that is bound to S,
 * and S doesn't trigger one that is bound to Ctrl+S. Only Shift is ignored if
 * the binding has no modifiers, because it is often held for something else.
 */
bool prayActionPressed(const PrayAction *action);  // In this frame
bool prayActionRepeated(const PrayAction *action); // Also again and again while a key is held
bool prayActionDown(const PrayAction *action);
// -1, 0 or 1, for two actions that are opposites
float prayActionAxis(const PrayAction *negative, const PrayAction *positive);

// While something else uses them, such as a text field, actions don't see the keyboard or the mouse. Until the next
// call.
void prayInputCapture(bool isKeyboardCaptured, bool isMouseCaptured);

typedef enum
{
    PRAY_DEVICE_KEYBOARD, // And the mouse
    PRAY_DEVICE_GAMEPAD,
} PrayDevice;

// What was used last, to show the right hints. Call prayInputUpdate once per frame to keep track of it.
void prayInputUpdate(void);
PrayDevice prayInputDevice(void);

#define PRAY_NO_GAMEPAD (-1)
// The first real gamepad, or PRAY_NO_GAMEPAD. Skips keyboards that also report a joystick, which raylib counts as one.
int prayGamepadFind(void);

// "Ctrl+Shift+Z", "Mouse left" or "Pad A". The text is valid until the next few calls.
const char *prayBindingText(PrayBinding binding);
// False if the text isn't a binding
bool prayBindingFromText(const char *text, PrayBinding *binding);
// The first binding for the device that was used last, or an empty text
const char *prayActionHint(const PrayAction *action);

/*
 * Each action is a line like: save = ["Ctrl+S"]. Actions that are missing in the
 * file keep their bindings, so a game can add new ones later. Loading returns
 * RC_NOT_FOUND without a file, and RC_BAD_INPUT_ARG if it has mistakes. Then
 * nothing changes.
 */
rc_t prayActionsLoad(PrayAction actions[], int count, const char *path);
rc_t prayActionsSave(const PrayAction actions[], int count, const char *path);

// Where the state of the devices comes from. For tests and replays. NULL goes back to raylib.
typedef struct
{
    bool (*isKeyDown)(int key);
    bool (*isKeyPressed)(int key);
    bool (*isKeyRepeated)(int key);
    bool (*isMouseDown)(int button);
    bool (*isMousePressed)(int button);
    bool (*isPadDown)(int button);
    bool (*isPadPressed)(int button);
} PrayInputSource;

void prayInputSetSource(const PrayInputSource *source);

#endif // PRAY_INPUT_H
