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
 * Read them in gameUpdate. Several lists are fine, such as one for each scene. Register them as input maps (below), so
 * that two lists with the same key don't both react to it.
 */

typedef enum
{
    PRAY_BINDING_NONE,
    PRAY_BINDING_KEY,
    PRAY_BINDING_MOUSE,
    PRAY_BINDING_GAMEPAD,
    PRAY_BINDING_AXIS, // One direction of a stick, or a trigger
} PrayBindingKind;

typedef enum
{
    PRAY_LEFT_STICK_LEFT,
    PRAY_LEFT_STICK_RIGHT,
    PRAY_LEFT_STICK_UP,
    PRAY_LEFT_STICK_DOWN,
    PRAY_RIGHT_STICK_LEFT,
    PRAY_RIGHT_STICK_RIGHT,
    PRAY_RIGHT_STICK_UP,
    PRAY_RIGHT_STICK_DOWN,
    PRAY_LEFT_TRIGGER,
    PRAY_RIGHT_TRIGGER,
    PRAY_AXIS_DIRECTION_COUNT,
} PrayAxisDirection;

typedef enum
{
    PRAY_CTRL = 1 << 0,
    PRAY_SHIFT = 1 << 1,
    PRAY_ALT = 1 << 2,
} PrayModifier;

typedef struct
{
    PrayBindingKind kind;
    int code;      // A KeyboardKey, MouseButton, GamepadButton or PrayAxisDirection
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
#define PRAY_PAD_AXIS(DIRECTION)                                                                                       \
    {                                                                                                                  \
        PRAY_BINDING_AXIS, (DIRECTION), 0                                                                              \
    }

#define PRAY_ACTION_MAX_BINDINGS 3

typedef struct
{
    const char *name; // In the file with the bindings
    PrayBinding bindings[PRAY_ACTION_MAX_BINDINGS];
    const char *label; // For players, such as "Landing gear" in a list of all keys. Can be left out.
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

typedef enum
{
    PRAY_DEVICE_KEYBOARD, // And the mouse
    PRAY_DEVICE_GAMEPAD,
} PrayDevice;

// PrayModifier values that are held now, for clicks that mean something else with them. That isn't an action, so it
// doesn't take the key from anything.
int prayInputModifiers(void);

// How far it is pressed, from 0 to 1. Keys and buttons are all or nothing. Sticks have no dead zone here, because games
// shape them in different ways. For the other functions, an axis counts as pressed from half of the way.
float prayActionAmount(const PrayAction *action);
// The same for only one of the devices, for a game that treats sticks and keys differently
float prayActionAmountFrom(const PrayAction *action, PrayDevice device);

// ---------------------------------------------------------------- Maps

/*
 * A list of actions that is in use, so that all input is known in one place:
 *
 * PrayInputMapId map = prayInputRegister((PrayInputMap){"Level", actions, ACTION_COUNT, PRAY_INPUT_SCENE});
 * ...
 * prayInputUnregister(map);
 *
 * If two active maps use the same key, only one of them gets it: the one in the higher layer, or else the one that was
 * registered first. The log says so once, as an error within a layer and as a warning between two of them. The same key
 * twice in one map is up to the game, and both actions get it.
 *
 * Actions of a map that isn't active are never pressed. Turn off what has no meaning at the moment, such as the
 * controls of the player while a menu is open. Then both can use the same keys.
 *
 * A list that isn't registered still works, but any active map can take its keys.
 */

typedef enum
{
    PRAY_INPUT_SCENE,
    PRAY_INPUT_PLUGIN, // See pray_plugin.h
    PRAY_INPUT_UI,     // Questions and text fields. It also gets keys that prayInputCapture keeps from the others.
} PrayInputLayer;

typedef struct
{
    const char *name;          // For the log, and for a list of all keys
    const PrayAction *actions; // Have to exist until the map is unregistered. Bindings can change meanwhile.
    int count;
    PrayInputLayer layer;
} PrayInputMap;

typedef int PrayInputMapId; // 0 is none

// Starts out active. Returns 0 if there are too many.
PrayInputMapId prayInputRegister(PrayInputMap map);
void prayInputUnregister(PrayInputMapId id);
// From the next frame on, so that who gets a key doesn't depend on what was called first in this one
void prayInputSetActive(PrayInputMapId id, bool isActive);
bool prayInputIsActive(PrayInputMapId id);

// All active maps, those that get a key first at the beginning. NULL after the last one. To show all keys that work at
// the moment.
const PrayInputMap *prayInputMapAt(int index);

typedef struct
{
    const PrayInputMap *winner;
    const PrayAction *winning;
    const PrayInputMap *loser;
    const PrayAction *losing;
    PrayBinding binding; // That the losing action doesn't get
} PrayInputConflict;

// Between active maps. Returns how many there are, which can be more than fit. For a screen where players choose keys.
int prayInputFindConflicts(PrayInputConflict conflicts[], int capacity);

// ---------------------------------------------------------------- Devices

// While something else uses them, such as a text field, actions don't see the keyboard or the mouse. Until the next
// call.
void prayInputCapture(bool isKeyboardCaptured, bool isMouseCaptured);

// What was used last, to show the right hints
PrayDevice prayInputDevice(void);

// The engine calls it at the start of every frame. Only a program without prayEngineRun has to do that itself.
void prayInputUpdate(void);

#define PRAY_NO_GAMEPAD (-1)
// The first real gamepad, or PRAY_NO_GAMEPAD. Skips keyboards that also report a joystick, which raylib counts as one.
int prayGamepadFind(void);

// "Ctrl+Shift+Z", "Mouse left", "Pad A" or "Pad left stick up". The text is valid until the next few calls.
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
    float (*padAxis)(int direction); // From 0 to 1, for a PrayAxisDirection
} PrayInputSource;

void prayInputSetSource(const PrayInputSource *source);

#endif // PRAY_INPUT_H
