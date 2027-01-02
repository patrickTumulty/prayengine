#include "pray_ui.h"
#include "pray_input.h"
#include "raygui.h"
#include "raymath.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PANELS 16
#define TEXT_SIZE_DEFAULT_FONT 10 // raylib's font is only sharp at multiples of it
#define TEXT_SIZE_OWN_FONT 14     // Even, so that it is a whole number of pixels at every scale
#define GAP 3
#define PADDING 6
#define TITLE_HEIGHT 20
#define LINE_HEIGHT 15
#define CORNER_RADIUS 3  // Unless the theme has another one
#define CLICK_DISTANCE 3 // Moving the mouse farther while it is pressed is a drag
#define BUTTON_GAP 1     // Between a value and the buttons that change it
#define LABEL_SHARE 0.4f
#define EDIT_SIZE 256

static const PrayUiTheme DARK = {
    .panel = {24, 28, 35, 240},
    .control = {44, 51, 62, 255},
    .hovered = {60, 70, 85, 255},
    .accent = {46, 125, 108, 255},
    .border = {72, 82, 97, 255},
    .text = {232, 236, 241, 255},
    .dimText = {150, 162, 176, 255},
};

typedef struct
{
    Rectangle bounds;  // Inside of the title and the border
    float y;           // Of the next row
    float left;        // Of the next control in this row
    float columnWidth; // Of this row
    int columnsLeft;   // In this row
    float rowHeight;
    PrayUiPanel *state;
} OpenPanel;

// A value that is being dragged or typed. Only one at a time, and it belongs to the address that it changes.
typedef struct
{
    const void *id;
    bool isTyping;
    bool isReplaced; // By the first character that is typed
    bool isDragging; // It has moved far enough to not be a click
    bool wasDrawn;   // In this frame. Otherwise, what it belongs to is gone.
    float dragStart; // Of the mouse
    float dragDistance;
    float startNumber;
    char text[EDIT_SIZE];
    char original[EDIT_SIZE];
} Edit;

typedef struct
{
    Rectangle place;
    int layer; // Counts the calls of prayUiBegin in a frame. Higher ones are on top.
} ShownPanel;

typedef struct
{
    PrayUiOptions options;
    PrayUiTheme theme;
    unsigned char *fontFile; // NULL for raylib's font
    int fontFileSize;
    Font font;
    float fontScale; // What the font was made for
    float textSize;
    float letterGap;
    ShownPanel panels[MAX_PANELS]; // Of the last frame, where the mouse belongs to the UI
    int panelCount;
    ShownPanel newPanels[MAX_PANELS];
    int newPanelCount;
    int layer;
    OpenPanel open;
    Edit edit;
    bool isPressFromUi; // Where the mouse button that is down was pressed
    bool isPressFromOutside;
    int pressLayer; // NO_LAYER for a dialog
    bool wasDialogOpen;
    bool isDialogOpen;
} UiContext;

#define NO_LAYER 0 // The first one is 1

static UiContext ui = {0};

// ---------------------------------------------------------------- Setup

static PrayUiCornerRadii cornerRadiiOf(const PrayUiTheme *theme)
{
    switch (theme->cornerShape)
    {
    case PRAY_UI_CORNERS_SQUARE:
        return (PrayUiCornerRadii){0};
    case PRAY_UI_CORNERS_ROUNDED:
        return theme->cornerRadii;
    default:
        return (PrayUiCornerRadii){CORNER_RADIUS, CORNER_RADIUS, CORNER_RADIUS, CORNER_RADIUS};
    }
}

static PrayUiTheme withDefaults(PrayUiTheme theme)
{
    if (theme.onAccent.a == 0)
    {
        theme.onAccent = theme.text;
    }
    theme.cornerRadii = cornerRadiiOf(&theme);
    return theme;
}

static void applyTheme(const PrayUiTheme *theme)
{
    GuiLoadStyleDefault();
    GuiSetStyle(DEFAULT, BACKGROUND_COLOR, ColorToInt(theme->panel));
    GuiSetStyle(DEFAULT, LINE_COLOR, ColorToInt(theme->border));
    const struct
    {
        int border;
        int base;
        int text;
        Color baseColor;
        Color textColor;
    } STATES[] = {
        {BORDER_COLOR_NORMAL, BASE_COLOR_NORMAL, TEXT_COLOR_NORMAL, theme->control, theme->text},
        {BORDER_COLOR_FOCUSED, BASE_COLOR_FOCUSED, TEXT_COLOR_FOCUSED, theme->hovered, theme->text},
        {BORDER_COLOR_PRESSED, BASE_COLOR_PRESSED, TEXT_COLOR_PRESSED, theme->accent, theme->onAccent},
        {BORDER_COLOR_DISABLED, BASE_COLOR_DISABLED, TEXT_COLOR_DISABLED, theme->panel, theme->dimText},
    };
    for (int control = DEFAULT; control <= STATUSBAR; control++)
    {
        for (size_t i = 0; i < sizeof(STATES) / sizeof(STATES[0]); i++)
        {
            GuiSetStyle(control, STATES[i].border, ColorToInt(theme->border));
            GuiSetStyle(control, STATES[i].base, ColorToInt(STATES[i].baseColor));
            GuiSetStyle(control, STATES[i].text, ColorToInt(STATES[i].textColor));
        }
    }
    // The box around it is drawn here, because raygui has no round corners
    GuiSetStyle(TEXTBOX, BORDER_WIDTH, 0);
    GuiSetStyle(TEXTBOX, BASE_COLOR_PRESSED, ColorToInt(BLANK));
    GuiSetStyle(TEXTBOX, TEXT_COLOR_PRESSED, ColorToInt(theme->text)); // That box isn't filled with the accent
    GuiSetStyle(COLORPICKER, BORDER_WIDTH, 0);
}

static void useFont(Font font, float textSize, float letterGap)
{
    ui.font = font;
    ui.textSize = textSize;
    ui.letterGap = letterGap;
    GuiSetFont(font);
    GuiSetStyle(DEFAULT, TEXT_SIZE, (int)textSize);
    GuiSetStyle(DEFAULT, TEXT_SPACING, (int)letterGap);
}

static void useDefaultFont(void)
{
    useFont(GetFontDefault(), TEXT_SIZE_DEFAULT_FONT, 1);
}

// Letters are only sharp if they are drawn at the size that they were made for
static void makeFontForScale(float scale)
{
    enum
    {
        FIRST = ' ',
        COUNT_ASCII = '~' - FIRST + 1,
        FIRST_ACCENTED = 160, // Western European languages, up to 255. What is in between can't be drawn.
        COUNT = COUNT_ASCII + 256 - FIRST_ACCENTED,
    };
    if (ui.fontFile == NULL || scale == ui.fontScale)
    {
        return;
    }
    int characters[COUNT];
    for (int i = 0; i < COUNT; i++)
    {
        characters[i] = i < COUNT_ASCII ? FIRST + i : FIRST_ACCENTED + i - COUNT_ASCII;
    }
    int pixels = (int)roundf(TEXT_SIZE_OWN_FONT * scale);
    Font font = LoadFontFromMemory(".ttf", ui.fontFile, ui.fontFileSize, pixels, characters, COUNT);
    UnloadFont(ui.font);
    ui.fontScale = scale;
    bool isLoaded = IsFontValid(font) && font.texture.id != GetFontDefault().texture.id;
    if (isLoaded)
    {
        // raylib cuts the width of each letter to whole pixels, which moves them too close together
        const float LOST_PIXELS = 0.4f;
        useFont(font, TEXT_SIZE_OWN_FONT, LOST_PIXELS / scale);
    }
    else
    {
        useDefaultFont();
    }
}

void prayUiSetTheme(const PrayUiTheme *theme)
{
    ui.theme = withDefaults(theme != NULL ? *theme : DARK);
    GuiSetFont(GetFontDefault()); // Loading a style unloads any other font
    applyTheme(&ui.theme);
    if (ui.textSize > 0)
    {
        useFont(ui.font, ui.textSize, ui.letterGap);
    }
}

void prayUiInit(PrayUiOptions options)
{
    const float LAYOUT_WIDTH = 960;
    const float LAYOUT_HEIGHT = 540;
    ui = (UiContext){.options = options};
    ui.options.layoutWidth = options.layoutWidth > 0 ? options.layoutWidth : LAYOUT_WIDTH;
    ui.options.layoutHeight = options.layoutHeight > 0 ? options.layoutHeight : LAYOUT_HEIGHT;
    prayUiSetTheme(options.theme);
    useDefaultFont();
    if (options.fontPath != NULL)
    {
        ui.fontFile = LoadFileData(options.fontPath, &ui.fontFileSize);
    }
}

void prayUiDestroy(void)
{
    prayInputCapture(false, false);
    GuiSetFont(GetFontDefault());
    UnloadFont(ui.font);
    UnloadFileData(ui.fontFile);
    ui = (UiContext){0};
}

float prayUiScale(void)
{
    const float STEPS_PER_UNIT = 2;
    // A maximized window is a bit smaller than the display, which should not cost it a whole step
    const float ROUND_UP_FROM = 0.75f;
    float exact =
        fminf((float)GetScreenWidth() / ui.options.layoutWidth, (float)GetScreenHeight() / ui.options.layoutHeight);
    float steps = floorf((exact * STEPS_PER_UNIT) + (1 - ROUND_UP_FROM));
    return fmaxf(steps / STEPS_PER_UNIT, 1);
}

float prayUiWidth(void)
{
    return (float)GetScreenWidth() / prayUiScale();
}

float prayUiHeight(void)
{
    return (float)GetScreenHeight() / prayUiScale();
}

// ---------------------------------------------------------------- Who gets the input

// Of the panel that is on top there, or NO_LAYER if there is none
static int layerAt(Vector2 position)
{
    int top = NO_LAYER;
    for (int i = 0; i < ui.panelCount; i++)
    {
        if (ui.panels[i].layer > top && CheckCollisionPointRec(position, ui.panels[i].place))
        {
            top = ui.panels[i].layer;
        }
    }
    return top;
}

static bool isMouseDown(void)
{
    return IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
           IsMouseButtonDown(MOUSE_BUTTON_MIDDLE);
}

// While nothing is drawn. Between prayUiBegin and prayUiEnd, the position is in units already.
static int layerAtMouse(void)
{
    return layerAt(Vector2Scale(GetMousePosition(), 1 / prayUiScale()));
}

// Several parts of a program can draw a UI of their own, so a frame is only complete when the next one begins
static void finishFrame(void)
{
    memcpy(ui.panels, ui.newPanels, sizeof(ui.panels));
    ui.panelCount = ui.newPanelCount;
    ui.wasDialogOpen = ui.isDialogOpen;
    if (!ui.edit.wasDrawn)
    {
        ui.edit = (Edit){0};
    }
    ui.newPanelCount = 0;
    ui.isDialogOpen = false;
    ui.edit.wasDrawn = false;
    ui.layer = NO_LAYER;
}

void prayUiUpdate(void)
{
    finishFrame();
    if (!isMouseDown() && !IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        ui.isPressFromUi = false;
        ui.isPressFromOutside = false;
    }
    else if (!ui.isPressFromUi && !ui.isPressFromOutside)
    {
        ui.pressLayer = layerAtMouse();
        bool isOver = ui.wasDialogOpen || ui.pressLayer != NO_LAYER;
        ui.isPressFromUi = isOver;
        ui.isPressFromOutside = !isOver;
    }
    prayInputCapture(prayUiWantsKeyboard(), prayUiWantsMouse());
}

bool prayUiWantsMouse(void)
{
    if (ui.isPressFromUi || ui.wasDialogOpen)
    {
        return true;
    }
    return !ui.isPressFromOutside && layerAtMouse() != NO_LAYER;
}

bool prayUiWantsKeyboard(void)
{
    return ui.edit.isTyping || ui.wasDialogOpen;
}

bool prayUiCovers(Rectangle place)
{
    float scale = prayUiScale();
    Rectangle inUnits = {place.x / scale, place.y / scale, place.width / scale, place.height / scale};
    for (int i = 0; i < ui.panelCount; i++)
    {
        if (CheckCollisionRecs(ui.panels[i].place, inUnits))
        {
            return true;
        }
    }
    return false;
}

bool prayUiIsBusy(void)
{
    return ui.edit.id != NULL || ui.isPressFromUi;
}

// ---------------------------------------------------------------- A frame

static bool isBehindOtherUi(void)
{
    if (ui.isPressFromUi)
    {
        return ui.pressLayer != NO_LAYER && ui.pressLayer != ui.layer;
    }
    return layerAt(GetMousePosition()) > ui.layer;
}

static void lockUnlessUsable(bool isOverContent)
{
    // Buttons of raygui also react to a mouse button that was pressed somewhere else
    if (ui.isPressFromOutside || !isOverContent || isBehindOtherUi() || (ui.wasDialogOpen && !ui.isDialogOpen))
    {
        GuiLock();
    }
    else
    {
        GuiUnlock();
    }
}

void prayUiBegin(void)
{
    float scale = prayUiScale();
    ui.layer++;
    makeFontForScale(scale);
    BeginMode2D((Camera2D){.zoom = scale});
    SetMouseScale(1 / scale, 1 / scale);
}

void prayUiEnd(void)
{
    GuiUnlock();
    SetMouseScale(1, 1);
    EndMode2D();
}

// ---------------------------------------------------------------- Drawing

static float toWholePixels(float units)
{
    float scale = prayUiScale();
    return roundf(units * scale) / scale;
}

static Rectangle rectangleToWholePixels(Rectangle place)
{
    float left = toWholePixels(place.x);
    float top = toWholePixels(place.y);
    return (
        Rectangle){left, top, toWholePixels(place.x + place.width) - left, toWholePixels(place.y + place.height) - top};
}

static float borderWidth(void)
{
    const float SHARE_OF_UNIT = 0.5f;
    float scale = prayUiScale();
    return fmaxf(floorf(scale * SHARE_OF_UNIT), 1) / scale;
}

static PrayUiCornerRadii scaleRadii(PrayUiCornerRadii radii, float factor)
{
    return (PrayUiCornerRadii){radii.topLeft * factor,
                               radii.topRight * factor,
                               radii.bottomRight * factor,
                               radii.bottomLeft * factor};
}

// Two corners can't take more than the side between them. All get smaller together, which keeps the shape.
static PrayUiCornerRadii fitRadii(PrayUiCornerRadii radii, Rectangle place)
{
    const float SIDES[][2] = {
        {place.width, radii.topLeft + radii.topRight},
        {place.width, radii.bottomLeft + radii.bottomRight},
        {place.height, radii.topLeft + radii.bottomLeft},
        {place.height, radii.topRight + radii.bottomRight},
    };
    float factor = 1;
    for (size_t i = 0; i < sizeof(SIDES) / sizeof(SIDES[0]); i++)
    {
        factor = SIDES[i][1] > SIDES[i][0] ? fminf(factor, SIDES[i][0] / SIDES[i][1]) : factor;
    }
    return scaleRadii(radii, factor);
}

// raylib can only round all corners by the same radius
static void fillRounded(Rectangle place, PrayUiCornerRadii radii, Color color)
{
    enum
    {
        CORNER_COUNT = 4,
        STEPS = 6,
        POINT_COUNT = CORNER_COUNT * (STEPS + 1),
    };
    if (place.width <= 0 || place.height <= 0)
    {
        return;
    }
    radii = fitRadii(radii, place);
    float right = place.x + place.width;
    float bottom = place.y + place.height;
    const struct
    {
        Vector2 center;
        float radius;
    } CORNERS[CORNER_COUNT] = {
        // Counterclockwise, or raylib doesn't draw it. Each one starts a quarter of a turn after the one before.
        {{right - radii.topRight, place.y + radii.topRight}, radii.topRight},
        {{place.x + radii.topLeft, place.y + radii.topLeft}, radii.topLeft},
        {{place.x + radii.bottomLeft, bottom - radii.bottomLeft}, radii.bottomLeft},
        {{right - radii.bottomRight, bottom - radii.bottomRight}, radii.bottomRight},
    };
    Vector2 points[POINT_COUNT];
    for (int i = 0; i < POINT_COUNT; i++)
    {
        int corner = i / (STEPS + 1);
        int step = i % (STEPS + 1);
        float angle = ((float)corner + ((float)step / STEPS)) * PI / 2;
        points[i] = (Vector2){CORNERS[corner].center.x + (cosf(angle) * CORNERS[corner].radius),
                              CORNERS[corner].center.y - (sinf(angle) * CORNERS[corner].radius)};
    }
    Vector2 strip[POINT_COUNT]; // From one side to the other and back
    for (int i = 0; i < POINT_COUNT; i++)
    {
        strip[i] = points[i % 2 == 1 ? (i + 1) / 2 : (POINT_COUNT - (i / 2)) % POINT_COUNT];
    }
    DrawTriangleStrip(strip, POINT_COUNT, color);
}

// Of a shape that is smaller by this much on every side
static PrayUiCornerRadii radiiInside(PrayUiCornerRadii radii, float border)
{
    return (PrayUiCornerRadii){fmaxf(radii.topLeft - border, 0),
                               fmaxf(radii.topRight - border, 0),
                               fmaxf(radii.bottomRight - border, 0),
                               fmaxf(radii.bottomLeft - border, 0)};
}

static void drawRoundedBox(Rectangle place, Color fill)
{
    float border = borderWidth();
    Rectangle outside = rectangleToWholePixels(place);
    Rectangle inside = {outside.x + border,
                        outside.y + border,
                        outside.width - (2 * border),
                        outside.height - (2 * border)};
    fillRounded(outside, ui.theme.cornerRadii, ui.theme.border);
    fillRounded(inside, radiiInside(ui.theme.cornerRadii, border), fill);
}

static float textWidth(const char *text)
{
    return MeasureTextEx(ui.font, text, ui.textSize, ui.letterGap).x;
}

typedef enum
{
    ALIGN_LEFT,
    ALIGN_CENTER,
} TextAlignment;

// Long texts end where the control does
static void drawTextIn(Rectangle place, const char *text, TextAlignment alignment, Color color)
{
    char shortened[EDIT_SIZE];
    snprintf(shortened, sizeof(shortened), "%s", text);
    float width = textWidth(shortened);
    for (size_t length = strlen(shortened); length > 0 && width > place.width; width = textWidth(shortened))
    {
        shortened[--length] = '\0';
    }
    float left = alignment == ALIGN_CENTER ? place.x + ((place.width - width) / 2) : place.x;
    float top = place.y + ((place.height - ui.textSize) / 2);
    DrawTextEx(ui.font,
               shortened,
               (Vector2){toWholePixels(left), toWholePixels(top)},
               ui.textSize,
               ui.letterGap,
               color);
}

// ---------------------------------------------------------------- Panels

static void claimMouse(Rectangle bounds)
{
    if (ui.newPanelCount < MAX_PANELS)
    {
        ui.newPanels[ui.newPanelCount++] = (ShownPanel){bounds, ui.layer};
    }
}

static bool isAtWindowEdge(Rectangle bounds)
{
    return bounds.x <= 0 || bounds.y <= 0 || bounds.x + bounds.width >= prayUiWidth() ||
           bounds.y + bounds.height >= prayUiHeight();
}

static void drawPanelBackground(Rectangle bounds)
{
    if (!isAtWindowEdge(bounds))
    {
        drawRoundedBox(bounds, ui.theme.panel);
        return;
    }
    // Round corners would leave holes between panels that are next to each other. They share the line between them.
    float border = borderWidth();
    Rectangle place = rectangleToWholePixels(bounds);
    DrawRectangleRec(place, ui.theme.panel);
    DrawRectangleLinesEx((Rectangle){place.x, place.y, place.width + border, place.height + border},
                         border,
                         ui.theme.border);
}

static void drawLineBelow(Rectangle place)
{
    float border = borderWidth();
    DrawRectangleRec((Rectangle){place.x, toWholePixels(place.y + place.height) - border, place.width, border},
                     ui.theme.border);
}

void prayUiPanelBegin(PrayUiPanel *panel, Rectangle bounds, const char *title)
{
    const float SCROLL_SPEED = 30;
    claimMouse(bounds);
    drawPanelBackground(bounds);
    float top = PADDING;
    if (title != NULL)
    {
        Rectangle place = {bounds.x + PADDING, bounds.y, bounds.width - (2 * PADDING), TITLE_HEIGHT};
        drawTextIn(place, title, ALIGN_LEFT, ui.theme.text);
        drawLineBelow((Rectangle){bounds.x, bounds.y, bounds.width, TITLE_HEIGHT});
        top = TITLE_HEIGHT + GAP + 1;
    }
    Rectangle content = {bounds.x + PADDING,
                         bounds.y + top,
                         bounds.width - (2 * PADDING),
                         bounds.height - top - PADDING};
    bool isOverContent = CheckCollisionPointRec(GetMousePosition(), content);
    float hidden = fmaxf(panel->contentHeight - content.height, 0);
    if (isOverContent && !ui.wasDialogOpen && !isBehindOtherUi())
    {
        panel->scroll.y -= GetMouseWheelMove() * SCROLL_SPEED;
    }
    panel->scroll.y = fminf(fmaxf(panel->scroll.y, 0), hidden);
    if (hidden > 0)
    {
        float height = content.height * content.height / panel->contentHeight;
        float y = content.y + ((content.height - height) * panel->scroll.y / hidden);
        DrawRectangleRec((Rectangle){content.x + content.width + 1, y, 3, height}, ui.theme.dimText);
    }
    ui.open = (OpenPanel){.bounds = content, .y = content.y - panel->scroll.y, .state = panel};
    // What is being dragged keeps working when the mouse leaves the panel
    lockUnlessUsable(isOverContent || ui.isPressFromUi);
    float scale = prayUiScale();
    BeginScissorMode((int)(content.x * scale),
                     (int)(content.y * scale),
                     (int)((content.width + 1) * scale),
                     (int)(content.height * scale));
}

static void endRow(void)
{
    if (ui.open.columnsLeft > 0)
    {
        ui.open.columnsLeft = 0;
        ui.open.y += ui.open.rowHeight + GAP;
    }
}

void prayUiPanelEnd(void)
{
    endRow();
    EndScissorMode();
    ui.open.state->contentHeight = ui.open.y - GAP + ui.open.state->scroll.y - ui.open.bounds.y;
    ui.open = (OpenPanel){0};
}

void prayUiRow(int columns)
{
    endRow();
    ui.open.columnsLeft = columns;
    ui.open.columnWidth = (ui.open.bounds.width - (float)(GAP * (columns - 1))) / (float)columns;
    ui.open.left = ui.open.bounds.x;
    ui.open.rowHeight = 0;
}

void prayUiSpace(float height)
{
    endRow();
    ui.open.y += height;
}

Rectangle prayUiPlace(float height)
{
    if (ui.open.columnsLeft == 0)
    {
        prayUiRow(1);
    }
    Rectangle place = {ui.open.left, ui.open.y, ui.open.columnWidth, height};
    ui.open.left += ui.open.columnWidth + GAP;
    ui.open.rowHeight = fmaxf(ui.open.rowHeight, height);
    if (--ui.open.columnsLeft == 0)
    {
        ui.open.y += ui.open.rowHeight + GAP;
    }
    return place;
}

// ---------------------------------------------------------------- Text

static void drawWrapped(const char *text, Color color)
{
    char line[EDIT_SIZE] = "";
    float width = ui.open.bounds.width;
    while (*text != '\0')
    {
        size_t wordLength = strcspn(text, " \n");
        char longer[2 * EDIT_SIZE];
        snprintf(longer, sizeof(longer), "%s%s%.*s", line, line[0] != '\0' ? " " : "", (int)wordLength, text);
        if (line[0] != '\0' && textWidth(longer) > width)
        {
            drawTextIn(prayUiPlace(LINE_HEIGHT - GAP), line, ALIGN_LEFT, color);
            line[0] = '\0';
            continue;
        }
        memcpy(line, longer, sizeof(line) - 1);
        text += wordLength;
        if (*text == '\n')
        {
            drawTextIn(prayUiPlace(LINE_HEIGHT - GAP), line, ALIGN_LEFT, color);
            line[0] = '\0';
        }
        text += *text != '\0';
    }
    if (line[0] != '\0')
    {
        drawTextIn(prayUiPlace(LINE_HEIGHT - GAP), line, ALIGN_LEFT, color);
    }
    ui.open.y += GAP;
}

void prayUiText(const char *text)
{
    endRow();
    drawWrapped(text, ui.theme.text);
}

void prayUiHint(const char *text)
{
    endRow();
    drawWrapped(text, ui.theme.dimText);
}

void prayUiRestOfRow(const char *text)
{
    if (ui.open.columnsLeft == 0)
    {
        prayUiRow(1);
    }
    Rectangle place = prayUiPlace(PRAY_UI_ROW_HEIGHT);
    place.x += GAP;
    place.width = ui.open.bounds.x + ui.open.bounds.width - place.x;
    drawTextIn(place, text, ALIGN_LEFT, ui.theme.text);
    endRow();
}

void prayUiHeading(const char *text)
{
    prayUiSpace(GAP);
    Rectangle place = prayUiPlace(PRAY_UI_ROW_HEIGHT - 2);
    drawLineBelow(place);
    drawTextIn(place, text, ALIGN_LEFT, ui.theme.dimText);
}

// Puts the label on the left, and returns what is left for the control
static Rectangle placeWithLabel(const char *label)
{
    Rectangle place = prayUiPlace(PRAY_UI_ROW_HEIGHT);
    if (label == NULL || label[0] == '\0')
    {
        return place;
    }
    float width = floorf(place.width * LABEL_SHARE);
    drawTextIn((Rectangle){place.x, place.y, width - GAP, place.height}, label, ALIGN_LEFT, ui.theme.dimText);
    return (Rectangle){place.x + width, place.y, place.width - width, place.height};
}

// ---------------------------------------------------------------- Buttons

static bool isHovered(Rectangle place)
{
    return !GuiIsLocked() && CheckCollisionPointRec(GetMousePosition(), place) &&
           CheckCollisionPointRec(GetMousePosition(), ui.open.bounds);
}

static bool isClickedIn(Rectangle place)
{
    return isHovered(place) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static bool drawButton(Rectangle place, const char *text, bool isOn)
{
    bool isOver = isHovered(place);
    bool isAccent = isOn || (isOver && IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    drawRoundedBox(place, isAccent ? ui.theme.accent : (isOver ? ui.theme.hovered : ui.theme.control));
    drawTextIn(place, text, ALIGN_CENTER, isAccent ? ui.theme.onAccent : ui.theme.text);
    return isClickedIn(place);
}

bool prayUiButton(const char *text)
{
    return drawButton(prayUiPlace(PRAY_UI_ROW_HEIGHT), text, false);
}

bool prayUiButtonIf(bool isEnabled, const char *text)
{
    if (isEnabled)
    {
        return prayUiButton(text);
    }
    Rectangle place = prayUiPlace(PRAY_UI_ROW_HEIGHT);
    drawRoundedBox(place, ui.theme.panel);
    drawTextIn(place, text, ALIGN_CENTER, ui.theme.dimText);
    return false;
}

bool prayUiToggle(const char *text, bool isOn)
{
    return drawButton(prayUiPlace(PRAY_UI_ROW_HEIGHT), text, isOn);
}

bool prayUiItem(const char *text, bool isSelected)
{
    const float HEIGHT = 16;
    Rectangle place = prayUiPlace(HEIGHT);
    bool isOver = isHovered(place);
    if (isSelected || isOver)
    {
        fillRounded(rectangleToWholePixels(place),
                    ui.theme.cornerRadii,
                    isSelected ? ui.theme.accent : ui.theme.hovered);
    }
    drawTextIn((Rectangle){place.x + GAP, place.y, place.width - (2 * GAP), place.height},
               text,
               ALIGN_LEFT,
               isSelected ? ui.theme.onAccent : ui.theme.text);
    return isOver && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool prayUiCheckbox(const char *label, bool *isChecked)
{
    Rectangle place = placeWithLabel(label);
    const float SIZE = 14;
    Rectangle box = {place.x, place.y + ((place.height - SIZE) / 2), SIZE, SIZE};
    bool isClicked = isClickedIn(box);
    *isChecked ^= isClicked;
    drawRoundedBox(box, *isChecked ? ui.theme.accent : (isHovered(box) ? ui.theme.hovered : ui.theme.control));
    if (*isChecked)
    {
        const float THICKNESS = 1.5f;
        Vector2 corner = {box.x + (0.43f * SIZE), box.y + (0.71f * SIZE)};
        DrawLineEx((Vector2){box.x + (0.24f * SIZE), box.y + (0.52f * SIZE)}, corner, THICKNESS, ui.theme.onAccent);
        DrawLineEx(corner, (Vector2){box.x + (0.77f * SIZE), box.y + (0.3f * SIZE)}, THICKNESS, ui.theme.onAccent);
    }
    return isClicked;
}

bool prayUiChoice(const char *label, int *choice, const char *const names[], int count)
{
    const float ARROW_WIDTH = 14;
    Rectangle place = placeWithLabel(label);
    int before = *choice;
    if (drawButton((Rectangle){place.x, place.y, ARROW_WIDTH, place.height}, "<", false))
    {
        *choice = (*choice + count - 1) % count;
    }
    Rectangle right = {place.x + place.width - ARROW_WIDTH, place.y, ARROW_WIDTH, place.height};
    float left = place.x + ARROW_WIDTH + BUTTON_GAP;
    Rectangle middle = {left, place.y, right.x - BUTTON_GAP - left, place.height};
    bool isNext = drawButton(middle, *choice >= 0 && *choice < count ? names[*choice] : "", false);
    isNext = drawButton(right, ">", false) || isNext;
    if (isNext)
    {
        *choice = (*choice + 1) % count;
    }
    return *choice != before;
}

// ---------------------------------------------------------------- Typing and dragging

static void startTyping(const void *id, const char *text)
{
    ui.edit = (Edit){.id = id, .isTyping = true, .wasDrawn = true};
    snprintf(ui.edit.text, sizeof(ui.edit.text), "%s", text);
    snprintf(ui.edit.original, sizeof(ui.edit.original), "%s", text);
}

static void replaceWithFirstCharacter(const char *before)
{
    char *text = ui.edit.text;
    size_t length = strlen(text);
    if (!ui.edit.isReplaced || strcmp(before, text) == 0)
    {
        return;
    }
    ui.edit.isReplaced = false;
    if (length > strlen(before))
    {
        size_t place = 0;
        while (before[place] == text[place])
        {
            place++;
        }
        text[0] = text[place];
        text[1] = '\0';
    }
}

// Returns whether the text is a different one now. The Escape key brings back what it was.
static bool typeInto(Rectangle place, int size)
{
    char before[EDIT_SIZE];
    memcpy(before, ui.edit.text, sizeof(before));
    ui.edit.wasDrawn = true;
    drawRoundedBox(place, ui.theme.panel);
    bool isDone = GuiTextBox(place, ui.edit.text, size < EDIT_SIZE ? size : EDIT_SIZE, true) != 0;
    replaceWithFirstCharacter(before);
    if (IsKeyPressed(KEY_ESCAPE))
    {
        memcpy(ui.edit.text, ui.edit.original, sizeof(ui.edit.text));
        isDone = true;
    }
    bool isChanged = strcmp(before, ui.edit.text) != 0;
    if (isDone || IsKeyPressed(KEY_TAB))
    {
        ui.edit.id = NULL;
        ui.edit.isTyping = false;
    }
    return isChanged;
}

static void drawBox(Rectangle place, const char *text, bool isActive)
{
    drawRoundedBox(place, isActive ? ui.theme.accent : (isHovered(place) ? ui.theme.hovered : ui.theme.control));
    drawTextIn((Rectangle){place.x + GAP + 1, place.y, place.width - (2 * GAP), place.height},
               text,
               ALIGN_LEFT,
               isActive ? ui.theme.onAccent : ui.theme.text);
}

bool prayUiTextField(const char *label, char *text, int size)
{
    Rectangle place = placeWithLabel(label);
    if (ui.edit.id == text && ui.edit.isTyping)
    {
        bool isChanged = typeInto(place, size);
        if (isChanged)
        {
            snprintf(text, (size_t)size, "%s", ui.edit.text);
        }
        return isChanged;
    }
    drawBox(place, text, false);
    if (isHovered(place) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        startTyping(text, text);
    }
    return false;
}

static const char *formatNumber(float number)
{
    static char text[32];
    snprintf(text, sizeof(text), "%.3f", number);
    char *end = text + strlen(text) - 1;
    while (*end == '0')
    {
        *end-- = '\0';
    }
    if (*end == '.')
    {
        *end = '\0';
    }
    return strcmp(text, "-0") == 0 ? "0" : text;
}

typedef struct
{
    PrayLimits limits;
    float step;
} NumberRules;

static float stepFor(float number, const NumberRules *rules)
{
    if (rules->step > 0)
    {
        return rules->step;
    }
    const float PIXELS_FOR_ALL = 250;
    const PrayLimits *limits = &rules->limits;
    bool isRange = limits->hasMin && limits->hasMax;
    return isRange ? (limits->max - limits->min) / PIXELS_FOR_ALL : fmaxf(fabsf(number) * 0.01f, 0.1f);
}

// Adding steps gives numbers like 0.76000005, which would be in files, and would never equal the default
static float withoutNoise(float number)
{
    const float NOISE = 3e-7f; // Of the number. What is more than that was meant.
    char text[32];
    snprintf(text, sizeof(text), "%.6g", number);
    float rounded = strtof(text, NULL);
    return fabsf(rounded - number) <= fabsf(number) * NOISE ? rounded : number;
}

static bool dragNumber(float *number, const NumberRules *rules)
{
    Edit *edit = &ui.edit;
    edit->wasDrawn = true;
    float moved = GetMousePosition().x - edit->dragStart;
    edit->isDragging = edit->isDragging || fabsf(moved) > CLICK_DISTANCE;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        bool wasClick = !edit->isDragging;
        *edit = (Edit){.wasDrawn = true};
        if (wasClick)
        {
            startTyping(number, formatNumber(*number));
            edit->isReplaced = true;
            edit->startNumber = *number;
        }
        return false;
    }
    if (!edit->isDragging)
    {
        return false;
    }
    float step = stepFor(edit->startNumber, rules);
    float dragged = withoutNoise(prayLimitsClamp(&rules->limits, edit->startNumber + (roundf(moved) * step)));
    bool isChanged = dragged != *number;
    *number = dragged;
    return isChanged;
}

/**
 * @brief Draw a number in its box, while nobody types in it
 *
 * @param[[in]] place where the box goes
 * @param[[in]] name shown in front of the number (nullable)
 * @param[[in]] number number to show
 * @param[[in]] isActive whether it is being clicked or dragged, which highlights the box
 */
static void drawNumber(Rectangle place, const char *name, float number, bool isActive)
{
    if (name == NULL)
    {
        drawBox(place, formatNumber(number), isActive);
        return;
    }
    const float NAME_GAP = 3;
    drawBox(place, "", isActive);
    Rectangle inside = {place.x + NAME_GAP, place.y, place.width - (2 * NAME_GAP), place.height};
    drawTextIn(inside, name, ALIGN_LEFT, isActive ? ui.theme.onAccent : ui.theme.dimText);
    float nameWidth = textWidth(name) + NAME_GAP;
    inside.x += nameWidth;
    inside.width -= nameWidth;
    drawTextIn(inside, formatNumber(number), ALIGN_LEFT, isActive ? ui.theme.onAccent : ui.theme.text);
}

/**
 * @brief Show a number that can be dragged, or clicked to type
 *
 * @param[[in]] place where the box goes
 * @param[[in]] name shown in front of the number (nullable)
 * @param[[in,out]] number number to show and change. Its address tells the boxes apart, so it has to stay the same.
 * @param[[in]] rules limits and step of what is changed here
 * @return true if the number changed
 */
static bool numberBox(Rectangle place, const char *name, float *number, const NumberRules *rules)
{
    Edit *edit = &ui.edit;
    if (edit->id == number && edit->isTyping)
    {
        bool isTextChanged = typeInto(place, EDIT_SIZE);
        if (IsKeyPressed(KEY_ESCAPE))
        {
            // The text is rounded, so reading it again would change the number
            bool isRestored = *number != edit->startNumber;
            *number = edit->startNumber;
            return isRestored;
        }
        if (!isTextChanged)
        {
            return false;
        }
        char *end;
        float typed = strtof(edit->text, &end);
        if (end == edit->text || !isfinite(typed))
        {
            return false;
        }
        *number = prayLimitsClamp(&rules->limits, typed);
        return true;
    }
    bool isActive = edit->id == number;
    bool isChanged = isActive && dragNumber(number, rules);
    drawNumber(place, name, *number, isActive);
    if (!isActive && isHovered(place))
    {
        SetMouseCursor(MOUSE_CURSOR_RESIZE_EW);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            *edit = (Edit){.id = number, .wasDrawn = true, .dragStart = GetMousePosition().x, .startNumber = *number};
        }
    }
    return isChanged;
}

bool prayUiNumbers(const char *label, float numbers[], int count, PrayLimits limits, float step)
{
    return prayUiNamedNumbers(label, numbers, NULL, count, limits, step);
}

bool prayUiNamedNumbers(const char *label,
                        float numbers[],
                        const char *const names[],
                        int count,
                        PrayLimits limits,
                        float step)
{
    Rectangle place = placeWithLabel(label);
    float width = (place.width - (float)(GAP * (count - 1))) / (float)count;
    bool isChanged = false;
    for (int i = 0; i < count; i++)
    {
        Rectangle box = {place.x + ((float)i * (width + GAP)), place.y, width, place.height};
        isChanged =
            numberBox(box, names != NULL ? names[i] : NULL, &numbers[i], &(NumberRules){limits, step}) || isChanged;
    }
    return isChanged;
}

bool prayUiInt(const char *label, int *number, PrayLimits limits)
{
    Rectangle place = placeWithLabel(label);
    const float BUTTON_WIDTH = 14;
    int before = *number;
    if (drawButton((Rectangle){place.x, place.y, BUTTON_WIDTH, place.height}, "-", false) && *number > INT_MIN)
    {
        *number = prayLimitsClampInt(&limits, *number - 1);
    }
    Rectangle right = {place.x + place.width - BUTTON_WIDTH, place.y, BUTTON_WIDTH, place.height};
    if (drawButton(right, "+", false) && *number < INT_MAX)
    {
        *number = prayLimitsClampInt(&limits, *number + 1);
    }
    char text[16];
    snprintf(text, sizeof(text), "%d", *number);
    float left = place.x + BUTTON_WIDTH + BUTTON_GAP;
    drawBox((Rectangle){left, place.y, right.x - BUTTON_GAP - left, place.height}, text, false);
    return *number != before;
}

bool prayUiColor(const char *label, u8 color[3])
{
    const float PICKER_HEIGHT = 60;
    const float BAR_WIDTH = 22; // raygui puts the bar with the hues to the right of the bounds
    Rectangle place = placeWithLabel(label);
    Color picked = {color[0], color[1], color[2], 255};
    drawRoundedBox(place, picked);
    Rectangle panel = prayUiPlace(PICKER_HEIGHT);
    float indent = place.x - panel.x;
    panel.x += indent;
    panel.width -= indent + BAR_WIDTH;
    GuiColorPicker(panel, NULL, &picked);
    bool isChanged = picked.r != color[0] || picked.g != color[1] || picked.b != color[2];
    color[0] = picked.r;
    color[1] = picked.g;
    color[2] = picked.b;
    return isChanged;
}

// ---------------------------------------------------------------- Pictures

static void drawPictureIn(Rectangle place, Texture2D picture)
{
    if (picture.id == 0)
    {
        return;
    }
    Rectangle source = {0, 0, (float)picture.width, (float)picture.height};
    picture.height = abs(picture.height);
    float width = (float)picture.width;
    float height = (float)picture.height;
    float scale = fminf(place.width / width, place.height / height);
    Rectangle fitted = {place.x + ((place.width - (width * scale)) / 2),
                        place.y + ((place.height - (height * scale)) / 2),
                        width * scale,
                        height * scale};
    DrawTexturePro(picture, source, rectangleToWholePixels(fitted), (Vector2){0}, 0, WHITE);
}

void prayUiPicture(Texture2D picture, float height)
{
    drawPictureIn(prayUiPlace(height), picture);
}

static void followDrag(PrayUiPictureButton *button)
{
    Edit *edit = &ui.edit;
    edit->wasDrawn = true;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        button->isClicked = !edit->isDragging && button->isHovered;
        *edit = (Edit){.wasDrawn = true};
        return;
    }
    float scale = prayUiScale();
    Vector2 delta = GetMouseDelta();
    edit->dragDistance += (fabsf(delta.x) + fabsf(delta.y)) / scale;
    edit->isDragging = edit->isDragging || edit->dragDistance > CLICK_DISTANCE;
    button->isPressed = true;
    if (edit->isDragging)
    {
        button->dragged = (Vector2){delta.x / scale, delta.y / scale};
    }
}

PrayUiPictureButton prayUiPictureButton(Texture2D picture, const char *text, float height)
{
    const float BORDER = 3;
    const float TEXT_HEIGHT = 15;
    Rectangle place = prayUiPlace(height);
    PrayUiPictureButton button = {.isHovered = isHovered(place) && (ui.edit.id == NULL || ui.edit.id == text)};
    if (ui.edit.id == text)
    {
        followDrag(&button);
    }
    else if (ui.edit.id == NULL && button.isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        ui.edit = (Edit){.id = text, .wasDrawn = true};
        button.isPressed = true;
    }
    bool isBright = button.isHovered || button.isPressed;
    drawRoundedBox(place, isBright ? ui.theme.hovered : ui.theme.control);
    Rectangle inside = {place.x + BORDER, place.y + BORDER, place.width - (2 * BORDER), place.height - (2 * BORDER)};
    drawPictureIn((Rectangle){inside.x, inside.y, inside.width, inside.height - TEXT_HEIGHT}, picture);
    Rectangle below = {inside.x, inside.y + inside.height - TEXT_HEIGHT, inside.width, TEXT_HEIGHT};
    drawTextIn(below, text, ALIGN_CENTER, ui.theme.text);
    return button;
}

// ---------------------------------------------------------------- Fields

static bool showField(const PrayField *field, void *value)
{
    char label[EDIT_SIZE];
    prayFieldWriteLabel(field, label, sizeof(label));
    switch (field->kind)
    {
    case PRAY_FIELD_KIND_FLOAT:
        return prayUiNamedNumbers(label,
                                  value,
                                  field->numberNames,
                                  prayFieldNumberCount(field),
                                  field->limits,
                                  field->step);
    case PRAY_FIELD_KIND_INT:
        return prayUiInt(label, value, field->limits);
    case PRAY_FIELD_KIND_BOOL:
        return prayUiCheckbox(label, value);
    case PRAY_FIELD_KIND_COLOR:
        return prayUiColor(label, value);
    case PRAY_FIELD_KIND_TEXT:
        return prayUiTextField(label, value, (int)field->size);
    case PRAY_FIELD_KIND_CHOICE:
        return prayUiChoice(label, value, field->choices, field->choiceCount);
    }
    return false;
}

static bool showReset(const PrayField *field, void *object, float y)
{
    const float WIDTH = 13;
    Rectangle bounds = ui.open.bounds;
    Rectangle place = {bounds.x + bounds.width - WIDTH, y, WIDTH, PRAY_UI_ROW_HEIGHT};
    if (ui.edit.id != NULL || prayFieldIsDefault(field, object))
    {
        return false;
    }
    drawTextIn(place, "x", ALIGN_CENTER, isHovered(place) ? ui.theme.text : ui.theme.dimText);
    if (!isClickedIn(place))
    {
        return false;
    }
    prayFieldSetDefault(field, object);
    return true;
}

bool prayUiFields(const PrayFieldList *list, void *object)
{
    const float RESET_WIDTH = 15;
    bool isChanged = false;
    float width = ui.open.bounds.width;
    for (int i = 0; i < list->count; i++)
    {
        const PrayField *field = &list->fields[i];
        endRow();
        float y = ui.open.y;
        ui.open.bounds.width = width - RESET_WIDTH;
        isChanged = showField(field, (u8 *)object + field->offset) || isChanged;
        endRow();
        ui.open.bounds.width = width;
        if (!field->isRequired)
        {
            isChanged = showReset(field, object, y) || isChanged;
        }
        if (field->hint != NULL)
        {
            prayUiHint(field->hint);
        }
    }
    return isChanged;
}

// ---------------------------------------------------------------- Dialogs

int prayUiDialog(const char *title, const char *message, const char *buttons)
{
    const float WIDTH = 320;
    const float HEIGHT = 130;
    static PrayUiPanel panel = {0};
    ui.isDialogOpen = true;
    // The click that opened it could still go on
    bool isNew = !ui.wasDialogOpen;
    DrawRectangleRec((Rectangle){0, 0, prayUiWidth(), prayUiHeight()}, (Color){0, 0, 0, 130});
    Rectangle bounds = {(prayUiWidth() - WIDTH) / 2, (prayUiHeight() - HEIGHT) / 2, WIDTH, HEIGHT};
    prayUiPanelBegin(&panel, bounds, title);
    prayUiText(message);
    int count = 0;
    char names[EDIT_SIZE];
    snprintf(names, sizeof(names), "%s", buttons);
    for (const char *c = names; *c != '\0'; c++)
    {
        count += *c == ';';
    }
    count++;
    float bottom = ui.open.bounds.y + ui.open.bounds.height - PRAY_UI_ROW_HEIGHT;
    ui.open.y = fmaxf(ui.open.y, bottom);
    prayUiRow(count);
    int answer = PRAY_UI_NO_ANSWER;
    char *name = names;
    for (int i = 0; i < count; i++)
    {
        char *end = name + strcspn(name, ";");
        *end = '\0';
        bool isLast = i == count - 1;
        if (prayUiButton(isLast ? TextFormat("%s [Esc]", name) : name) && !isNew)
        {
            answer = i;
        }
        name = end + 1;
    }
    prayUiPanelEnd();
    if (!isNew && IsKeyPressed(KEY_ESCAPE))
    {
        answer = count - 1;
    }
    return answer;
}
