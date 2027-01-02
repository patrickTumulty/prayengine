#ifndef PRAY_UI_H
#define PRAY_UI_H

#include "pray_fields.h"
#include "raylib.h"

/*
 * Panels with buttons and fields, for editors, tools and settings. Built on
 * raygui, whose functions can be mixed in between prayUiBegin and prayUiEnd:
 * include raygui.h for them.
 *
 * void update(void) // gameUpdate
 * {
 *     prayUiUpdate();
 *     if (!prayUiWantsMouse() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) selectWhatIsUnderTheMouse();
 * }
 *
 * void draw(void) // renderUpdateScreenSpace
 * {
 *     static PrayUiPanel panel = {0};
 *     prayUiBegin();
 *     prayUiPanelBegin(&panel, (Rectangle){0, 0, 200, prayUiHeight()}, "Lamp");
 *     prayUiFields(&LAMP, &lamp);
 *     if (prayUiButton("Delete")) deleteLamp();
 *     prayUiPanelEnd();
 *     prayUiEnd();
 * }
 *
 * Everything returns true in the frame in which it was clicked or changed.
 */

typedef enum
{
    PRAY_UI_CORNERS_DEFAULT, // Slightly rounded, whatever the radii are
    PRAY_UI_CORNERS_SQUARE,  // The same
    PRAY_UI_CORNERS_ROUNDED, // By the radius of each corner
} PrayUiCornerShape;

// In units of the layout. A corner with a radius of 0 is square, and radii that don't fit into something get smaller.
typedef struct
{
    float topLeft;
    float topRight;
    float bottomRight;
    float bottomLeft;
} PrayUiCornerRadii;

typedef struct
{
    Color panel;
    Color control;
    Color hovered;
    Color accent; // What is pressed, selected or edited
    Color border;
    Color text;
    Color dimText;
    // These can be left at 0
    Color onAccent; // Text and check marks on the accent, for one that is too bright for the text. 0 is like text.
    PrayUiCornerShape cornerShape;
    PrayUiCornerRadii cornerRadii; // Only for PRAY_UI_CORNERS_ROUNDED
} PrayUiTheme;

// Everything can be left at 0
typedef struct
{
    // The UI is laid out for a window of this size, and enlarged with the real one in steps that keep the text sharp.
    // 0 is 960 by 540.
    float layoutWidth;
    float layoutHeight;
    const PrayUiTheme *theme; // NULL for a dark one
    const char *fontPath;     // A .ttf or .otf file. NULL for raylib's font.
} PrayUiOptions;

// The window has to exist already. Corners are only smooth in one with FLAG_MSAA_4X_HINT.
void prayUiInit(PrayUiOptions options);
void prayUiDestroy(void);
// For a part of a program with a look of its own. Not between prayUiBegin and prayUiEnd. NULL for the dark one.
void prayUiSetTheme(const PrayUiTheme *theme);

// Call at the start of gameUpdate, once per frame for everything that draws a UI. Actions of pray_input.h don't see
// what the UI is using.
void prayUiUpdate(void);
// Whether the mouse is over a panel, or was pressed there and is still down
bool prayUiWantsMouse(void);
// Whether something is being typed, or a dialog is open
bool prayUiWantsKeyboard(void);
// Whether a panel is in the way there, for what a game draws without prayui. In pixels of the window.
bool prayUiCovers(Rectangle place);
// Whether a value is being dragged or typed, so that it may change again. Undo can wait for the end of it.
bool prayUiIsBusy(void);

// Between these, positions and sizes are in units of the layout. Parts of a program that don't know each other can each
// have a pair in the same frame. What is drawn later is on top, and gets the mouse first.
void prayUiBegin(void);
void prayUiEnd(void);
float prayUiWidth(void);
float prayUiHeight(void);
float prayUiScale(void); // Pixels per unit

// ---------------------------------------------------------------- Panels

#define PRAY_UI_ROW_HEIGHT 18

// Remembers how far it is scrolled. Keep one for each panel.
typedef struct
{
    Vector2 scroll;
    float contentHeight;
} PrayUiPanel;

// Controls are placed below each other, and scroll if they don't fit. The title can be NULL.
void prayUiPanelBegin(PrayUiPanel *panel, Rectangle bounds, const char *title);
void prayUiPanelEnd(void);
// The next controls share a row, with the same width for each
void prayUiRow(int columns);
void prayUiSpace(float height);
// Where the next control goes, to draw something else there
Rectangle prayUiPlace(float height);

// ---------------------------------------------------------------- Controls

void prayUiHeading(const char *text);
void prayUiText(const char *text);      // Breaks lines where needed
void prayUiHint(const char *text);      // The same in a dim color
void prayUiRestOfRow(const char *text); // One line in the columns that are left, after the controls of a row
bool prayUiButton(const char *text);
bool prayUiButtonIf(bool isEnabled, const char *text);
// A button that stays highlighted while it is on. The caller changes that.
bool prayUiToggle(const char *text, bool isOn);
// A line of a list
bool prayUiItem(const char *text, bool isSelected);
bool prayUiCheckbox(const char *label, bool *isChecked);
bool prayUiChoice(const char *label, int *choice, const char *const names[], int count);
bool prayUiTextField(const char *label, char *text, int size);
bool prayUiColor(const char *label, u8 color[3]);

/**
 * @brief Show numbers in one row, without names
 * Drag a number to change it, or click it to type. Limits only apply to what is changed here. A number that is already
 * outside of them stays as it is.
 *
 * @param[[in]] label text on the left of the row (nullable)
 * @param[[in,out]] numbers numbers to show and change. Their addresses have to stay the same between frames.
 * @param[[in]] count number of numbers, up to PRAY_FIELD_MAX_NUMBERS
 * @param[[in]] limits limits of each number, {0} for none
 * @param[[in]] step how much dragging over a pixel changes, 0 to pick one
 * @return true if a number changed
 */
bool prayUiNumbers(const char *label, float numbers[], int count, PrayLimits limits, float step);

/**
 * @brief Show numbers in one row, with a name in front of each
 * Otherwise the same as prayUiNumbers.
 *
 * @param[[in]] label text on the left of the row (nullable)
 * @param[[in,out]] numbers numbers to show and change. Their addresses have to stay the same between frames.
 * @param[[in]] names as many short names as count, such as "X" (nullable)
 * @param[[in]] count number of numbers, up to PRAY_FIELD_MAX_NUMBERS
 * @param[[in]] limits limits of each number, {0} for none
 * @param[[in]] step how much dragging over a pixel changes, 0 to pick one
 * @return true if a number changed
 */
bool prayUiNamedNumbers(const char *label,
                        float numbers[],
                        const char *const names[],
                        int count,
                        PrayLimits limits,
                        float step);

bool prayUiInt(const char *label, int *number, PrayLimits limits);

// A control for each field, with its limits. Every field that isn't at its default has a button to reset it.
bool prayUiFields(const PrayFieldList *list, void *object);

// ---------------------------------------------------------------- Pictures

// As large as it fits. The textures of raylib's RenderTexture2D are upside down: make their height negative for these.
void prayUiPicture(Texture2D picture, float height);

typedef struct
{
    bool isHovered;
    bool isPressed;  // Also after the mouse left it
    bool isClicked;  // Only without a drag
    Vector2 dragged; // In this frame, such as to turn what is in the picture
} PrayUiPictureButton;

// The text is below the picture, and has to stay at the same address while the button is pressed. A picture that isn't
// there yet can be empty.
PrayUiPictureButton prayUiPictureButton(Texture2D picture, const char *text, float height);

// ---------------------------------------------------------------- Dialogs

#define PRAY_UI_NO_ANSWER (-1)

/*
 * A question that has to be answered before anything else. Draw it last, in
 * every frame until it returns the number of a button. The buttons are separated
 * by semicolons. The Escape key is the last one, and is added to its text.
 */
int prayUiDialog(const char *title, const char *message, const char *buttons);

#endif // PRAY_UI_H
