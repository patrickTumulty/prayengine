#include "logging_facade.h"
#include "pray_fields.h"
#include "pray_input.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    int code;
    const char *name;
} CodeName;

static const CodeName KEYS[] = {
    {KEY_SPACE, "Space"},
    {KEY_ESCAPE, "Esc"},
    {KEY_ENTER, "Enter"},
    {KEY_TAB, "Tab"},
    {KEY_BACKSPACE, "Backspace"},
    {KEY_INSERT, "Insert"},
    {KEY_DELETE, "Delete"},
    {KEY_RIGHT, "Right"},
    {KEY_LEFT, "Left"},
    {KEY_DOWN, "Down"},
    {KEY_UP, "Up"},
    {KEY_PAGE_UP, "Page up"},
    {KEY_PAGE_DOWN, "Page down"},
    {KEY_HOME, "Home"},
    {KEY_END, "End"},
    {KEY_CAPS_LOCK, "Caps lock"},
    {KEY_SCROLL_LOCK, "Scroll lock"},
    {KEY_NUM_LOCK, "Num lock"},
    {KEY_PRINT_SCREEN, "Print screen"},
    {KEY_PAUSE, "Pause"},
    {KEY_F1, "F1"},
    {KEY_F2, "F2"},
    {KEY_F3, "F3"},
    {KEY_F4, "F4"},
    {KEY_F5, "F5"},
    {KEY_F6, "F6"},
    {KEY_F7, "F7"},
    {KEY_F8, "F8"},
    {KEY_F9, "F9"},
    {KEY_F10, "F10"},
    {KEY_F11, "F11"},
    {KEY_F12, "F12"},
    {KEY_LEFT_SHIFT, "Left shift"},
    {KEY_LEFT_CONTROL, "Left ctrl"},
    {KEY_LEFT_ALT, "Left alt"},
    {KEY_LEFT_SUPER, "Left super"},
    {KEY_RIGHT_SHIFT, "Right shift"},
    {KEY_RIGHT_CONTROL, "Right ctrl"},
    {KEY_RIGHT_ALT, "Right alt"},
    {KEY_RIGHT_SUPER, "Right super"},
    {KEY_KB_MENU, "Menu"},
    {KEY_KP_0, "Keypad 0"},
    {KEY_KP_1, "Keypad 1"},
    {KEY_KP_2, "Keypad 2"},
    {KEY_KP_3, "Keypad 3"},
    {KEY_KP_4, "Keypad 4"},
    {KEY_KP_5, "Keypad 5"},
    {KEY_KP_6, "Keypad 6"},
    {KEY_KP_7, "Keypad 7"},
    {KEY_KP_8, "Keypad 8"},
    {KEY_KP_9, "Keypad 9"},
    {KEY_KP_DECIMAL, "Keypad ."},
    {KEY_KP_DIVIDE, "Keypad /"},
    {KEY_KP_MULTIPLY, "Keypad *"},
    {KEY_KP_SUBTRACT, "Keypad -"},
    {KEY_KP_ADD, "Keypad plus"},
    {KEY_KP_ENTER, "Keypad enter"},
    {KEY_KP_EQUAL, "Keypad ="},
};

static const CodeName MOUSE_BUTTONS[] = {
    {MOUSE_BUTTON_LEFT, "Mouse left"},
    {MOUSE_BUTTON_RIGHT, "Mouse right"},
    {MOUSE_BUTTON_MIDDLE, "Mouse middle"},
    {MOUSE_BUTTON_SIDE, "Mouse side"},
    {MOUSE_BUTTON_EXTRA, "Mouse extra"},
    {MOUSE_BUTTON_FORWARD, "Mouse forward"},
    {MOUSE_BUTTON_BACK, "Mouse back"},
};

// As on an Xbox gamepad
static const CodeName PAD_BUTTONS[] = {
    {GAMEPAD_BUTTON_LEFT_FACE_UP, "Pad up"},
    {GAMEPAD_BUTTON_LEFT_FACE_RIGHT, "Pad right"},
    {GAMEPAD_BUTTON_LEFT_FACE_DOWN, "Pad down"},
    {GAMEPAD_BUTTON_LEFT_FACE_LEFT, "Pad left"},
    {GAMEPAD_BUTTON_RIGHT_FACE_UP, "Pad Y"},
    {GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, "Pad B"},
    {GAMEPAD_BUTTON_RIGHT_FACE_DOWN, "Pad A"},
    {GAMEPAD_BUTTON_RIGHT_FACE_LEFT, "Pad X"},
    {GAMEPAD_BUTTON_LEFT_TRIGGER_1, "Pad LB"},
    {GAMEPAD_BUTTON_LEFT_TRIGGER_2, "Pad LT"},
    {GAMEPAD_BUTTON_RIGHT_TRIGGER_1, "Pad RB"},
    {GAMEPAD_BUTTON_RIGHT_TRIGGER_2, "Pad RT"},
    {GAMEPAD_BUTTON_MIDDLE_LEFT, "Pad back"},
    {GAMEPAD_BUTTON_MIDDLE, "Pad guide"},
    {GAMEPAD_BUTTON_MIDDLE_RIGHT, "Pad start"},
    {GAMEPAD_BUTTON_LEFT_THUMB, "Pad left stick"},
    {GAMEPAD_BUTTON_RIGHT_THUMB, "Pad right stick"},
};

static const CodeName AXES[] = {
    {PRAY_LEFT_STICK_LEFT, "Pad left stick left"},
    {PRAY_LEFT_STICK_RIGHT, "Pad left stick right"},
    {PRAY_LEFT_STICK_UP, "Pad left stick up"},
    {PRAY_LEFT_STICK_DOWN, "Pad left stick down"},
    {PRAY_RIGHT_STICK_LEFT, "Pad right stick left"},
    {PRAY_RIGHT_STICK_RIGHT, "Pad right stick right"},
    {PRAY_RIGHT_STICK_UP, "Pad right stick up"},
    {PRAY_RIGHT_STICK_DOWN, "Pad right stick down"},
    {PRAY_LEFT_TRIGGER, "Pad left trigger"},
    {PRAY_RIGHT_TRIGGER, "Pad right trigger"},
};

static const struct
{
    int modifier;
    const char *prefix;
} MODIFIERS[] = {{PRAY_CTRL, "Ctrl+"}, {PRAY_SHIFT, "Shift+"}, {PRAY_ALT, "Alt+"}};

#define COUNT_OF(ARRAY) ((int)(sizeof(ARRAY) / sizeof((ARRAY)[0])))

static const char *findName(const CodeName names[], int count, int code)
{
    for (int i = 0; i < count; i++)
    {
        if (names[i].code == code)
        {
            return names[i].name;
        }
    }
    return NULL;
}

static bool findCode(const CodeName names[], int count, const char *name, int *code)
{
    for (int i = 0; i < count; i++)
    {
        if (strcmp(names[i].name, name) == 0)
        {
            *code = names[i].code;
            return true;
        }
    }
    return false;
}

// raylib's codes of letters, digits and punctuation are their characters
static bool isCharacterKey(int code)
{
    return (code > ' ' && code <= KEY_RIGHT_BRACKET) || code == KEY_GRAVE;
}

const char *prayBindingText(PrayBinding binding)
{
#define TEXTS 8
    static char texts[TEXTS][48];
    static int next = 0;
    char *text = texts[next];
    next = (next + 1) % TEXTS;
    text[0] = '\0';

    char character[2] = {(char)binding.code, '\0'};
    const char *name = NULL;
    switch (binding.kind)
    {
    case PRAY_BINDING_KEY:
        name = isCharacterKey(binding.code) ? character : findName(KEYS, COUNT_OF(KEYS), binding.code);
        break;
    case PRAY_BINDING_MOUSE:
        name = findName(MOUSE_BUTTONS, COUNT_OF(MOUSE_BUTTONS), binding.code);
        break;
    case PRAY_BINDING_GAMEPAD:
        name = findName(PAD_BUTTONS, COUNT_OF(PAD_BUTTONS), binding.code);
        break;
    case PRAY_BINDING_AXIS:
        name = findName(AXES, COUNT_OF(AXES), binding.code);
        break;
    case PRAY_BINDING_NONE:
        break;
    }
    if (name == NULL)
    {
        return text;
    }
    snprintf(text,
             sizeof(texts[0]),
             "%s%s%s%s",
             (binding.modifiers & PRAY_CTRL) != 0 ? "Ctrl+" : "",
             (binding.modifiers & PRAY_SHIFT) != 0 ? "Shift+" : "",
             (binding.modifiers & PRAY_ALT) != 0 ? "Alt+" : "",
             name);
    return text;
}

bool prayBindingFromText(const char *text, PrayBinding *binding)
{
    *binding = (PrayBinding){0};
    for (int i = 0; i < COUNT_OF(MODIFIERS); i++)
    {
        size_t length = strlen(MODIFIERS[i].prefix);
        if (strncmp(text, MODIFIERS[i].prefix, length) == 0)
        {
            binding->modifiers |= MODIFIERS[i].modifier;
            text += length;
        }
    }
    if (strlen(text) == 1 && isCharacterKey(text[0]))
    {
        binding->kind = PRAY_BINDING_KEY;
        binding->code = text[0];
        return true;
    }
    if (findCode(KEYS, COUNT_OF(KEYS), text, &binding->code))
    {
        binding->kind = PRAY_BINDING_KEY;
        return true;
    }
    if (findCode(MOUSE_BUTTONS, COUNT_OF(MOUSE_BUTTONS), text, &binding->code))
    {
        binding->kind = PRAY_BINDING_MOUSE;
        return true;
    }
    if (binding->modifiers == 0 && findCode(PAD_BUTTONS, COUNT_OF(PAD_BUTTONS), text, &binding->code))
    {
        binding->kind = PRAY_BINDING_GAMEPAD;
        return true;
    }
    if (binding->modifiers == 0 && findCode(AXES, COUNT_OF(AXES), text, &binding->code))
    {
        binding->kind = PRAY_BINDING_AXIS;
        return true;
    }
    *binding = (PrayBinding){0};
    return false;
}

const char *prayActionHint(const PrayAction *action)
{
    bool isForGamepad = prayInputDevice() == PRAY_DEVICE_GAMEPAD;
    for (int i = 0; i < PRAY_ACTION_MAX_BINDINGS; i++)
    {
        PrayBindingKind kind = action->bindings[i].kind;
        bool isOfGamepad = kind == PRAY_BINDING_GAMEPAD || kind == PRAY_BINDING_AXIS;
        if (kind != PRAY_BINDING_NONE && isOfGamepad == isForGamepad)
        {
            return prayBindingText(action->bindings[i]);
        }
    }
    return "";
}

// ---------------------------------------------------------------- Files

static PrayAction *findAction(PrayAction actions[], int count, const char *name)
{
    for (int i = 0; i < count; i++)
    {
        if (strcmp(actions[i].name, name) == 0)
        {
            return &actions[i];
        }
    }
    return NULL;
}

static void readBindings(toml_datum_t list, const char *name, PrayBinding *bindings, PrayMistakes *mistakes)
{
    if (list.type != TOML_ARRAY || list.u.arr.size > PRAY_ACTION_MAX_BINDINGS)
    {
        prayMistakesAdd(mistakes, list.lineno, "%s has to be a list of up to %d", name, PRAY_ACTION_MAX_BINDINGS);
        return;
    }
    for (int i = 0; bindings != NULL && i < PRAY_ACTION_MAX_BINDINGS; i++)
    {
        bindings[i] = (PrayBinding){0};
    }
    for (int i = 0; i < list.u.arr.size; i++)
    {
        toml_datum_t text = list.u.arr.elem[i];
        PrayBinding binding;
        if (text.type != TOML_STRING || !prayBindingFromText(text.u.s, &binding))
        {
            prayMistakesAdd(mistakes, text.lineno, "%s has a key that doesn't exist", name);
        }
        else if (bindings != NULL)
        {
            bindings[i] = binding;
        }
    }
}

// Only checks the file if it shouldn't be applied
static void readActions(toml_datum_t table, PrayAction actions[], int count, bool isApplied, PrayMistakes *mistakes)
{
    for (int i = 0; i < table.u.tab.size; i++)
    {
        const char *name = table.u.tab.key[i];
        toml_datum_t list = table.u.tab.value[i];
        PrayAction *action = findAction(actions, count, name);
        if (action == NULL)
        {
            prayMistakesAdd(mistakes, list.lineno, "there is no action called %s", name);
            continue;
        }
        readBindings(list, name, isApplied ? action->bindings : NULL, mistakes);
    }
}

/**
 * @return RC_OK, RC_NOT_FOUND, or RC_BAD_INPUT_ARG for a file with mistakes
 */
rc_t prayActionsLoad(PrayAction actions[], int count, const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return RC_NOT_FOUND;
    }
    toml_result_t result = toml_parse_file(file);
    fclose(file);
    PrayMistakes mistakes = {.file = path};
    if (!result.ok)
    {
        lfLogError("%s: %s", path, result.errmsg);
        mistakes.count++;
    }
    else
    {
        readActions(result.toptab, actions, count, false, &mistakes);
    }
    if (mistakes.count == 0)
    {
        readActions(result.toptab, actions, count, true, &mistakes);
    }
    toml_free(result);
    return mistakes.count == 0 ? RC_OK : RC_BAD_INPUT_ARG;
}

static void writeQuoted(const char *text, FILE *file)
{
    fputc('"', file);
    for (; *text != '\0'; text++)
    {
        if (*text == '\\' || *text == '"')
        {
            fputc('\\', file);
        }
        fputc(*text, file);
    }
    fputc('"', file);
}

/**
 * @return RC_OK, or RC_ERROR if it can't be written
 */
rc_t prayActionsSave(const PrayAction actions[], int count, const char *path)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
    {
        lfLogError("Unable to write %s: %s", path, strerror(errno));
        return RC_ERROR;
    }
    for (int i = 0; i < count; i++)
    {
        fprintf(file, "%s = [", actions[i].name);
        bool isFirst = true;
        for (int j = 0; j < PRAY_ACTION_MAX_BINDINGS; j++)
        {
            const char *text = prayBindingText(actions[i].bindings[j]);
            if (text[0] != '\0')
            {
                fputs(isFirst ? "" : ", ", file);
                writeQuoted(text, file);
                isFirst = false;
            }
        }
        fputs("]\n", file);
    }
    bool isWritten = ferror(file) == 0;
    isWritten = fclose(file) == 0 && isWritten;
    return isWritten ? RC_OK : RC_ERROR;
}
