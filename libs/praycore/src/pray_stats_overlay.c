
#include "pray_stats_overlay.h"
#include "common_utils.h"
#include "pray_gpu_stats.h"
#include "pray_input.h"
#include "praystats.h"
#include <math.h>
#include <string.h>

static const Color PANEL_COLOR = {12, 16, 22, 255};
static const Color TEXT_COLOR = {236, 240, 244, 255};
static const Color FAINT_COLOR = {146, 158, 170, 255};
static const Color GOOD_COLOR = {92, 200, 140, 255};
static const Color SLOW_COLOR = {240, 190, 80, 255};
static const Color BAD_COLOR = {245, 105, 90, 255};

#define DEFAULT_TARGET_FPS 60
static const float DEFAULT_OPACITY = 0.65f;
#define FONT_SIZE 10 // The size that raylib's font is drawn at
#define DEFAULT_TEXT_SIZE (2 * FONT_SIZE)
#define LINES_IN_WINDOW 60 // Large windows get larger text, to stay readable on dense displays

// Everything below is in tenths of the text size
#define PADDING 10
#define HINT_PADDING 5
#define LINE_HEIGHT 13
#define INDENT 10
#define GRAPH_HEIGHT 50

#define GRAPH_BARS 240

#define NO_COLUMN 0

// What the window key switches between, in seconds
static const float WINDOWS[] = {2, 5, 10, 30};
#define WINDOW_COUNT ((int)(sizeof(WINDOWS) / sizeof(WINDOWS[0])))

typedef struct
{
    int width;
    // Where the numbers of each column end
    int cpu;
    int slowest;
    int gpu;
    int calls;
    int highestValue;
} Layout;

static const Layout WIDE_LAYOUT = {
    .width = 380,
    .cpu = 220,
    .slowest = 270,
    .gpu = 320,
    .calls = 360,
    .highestValue = 270,
};
// Has fewer columns, so that the text can stay large in a small window
static const Layout NARROW_LAYOUT = {
    .width = 250,
    .cpu = 170,
    .slowest = NO_COLUMN,
    .gpu = 230,
    .calls = NO_COLUMN,
    .highestValue = 230,
};

static StatsOverlayOptions options = {0};

typedef struct
{
    int x;
    int y;
    int bottom;
    int textSize;
    const Layout *layout;
} Panel;

static int scaleToText(int textSize, int tenths)
{
    return tenths * textSize / 10;
}

static int scaled(const Panel *panel, int tenths)
{
    return scaleToText(panel->textSize, tenths);
}

static int contentWidth(const Panel *panel)
{
    return panel->layout->width - (2 * PADDING);
}

static void drawText(const Panel *panel, const char *text, int column, Color color)
{
    DrawText(text, panel->x + scaled(panel, column), panel->y, panel->textSize, color);
}

static void drawRightAligned(const Panel *panel, const char *text, int column, Color color)
{
    if (column == NO_COLUMN)
    {
        return;
    }
    int x = panel->x + scaled(panel, column) - MeasureText(text, panel->textSize);
    DrawText(text, x, panel->y, panel->textSize, color);
}

static void nextLine(Panel *panel)
{
    panel->y += scaled(panel, LINE_HEIGHT);
}

static bool hasRoomForLine(const Panel *panel)
{
    return panel->y + scaled(panel, LINE_HEIGHT) <= panel->bottom;
}

static Color backgroundColor(void)
{
    return Fade(PANEL_COLOR, options.opacity > 0 ? options.opacity : DEFAULT_OPACITY);
}

static float targetMs(void)
{
    return 1000.0f / (float)(options.targetFps > 0 ? options.targetFps : DEFAULT_TARGET_FPS);
}

static Color frameColor(float milliseconds)
{
    // Frames that wait for the display are never exactly on time
    float amount = milliseconds / targetMs();
    return amount < 1.1f ? GOOD_COLOR : amount < 2.1f ? SLOW_COLOR : BAD_COLOR;
}

// Without waiting for the display. The CPU and the GPU work at the same time, so the slower one is the limit.
static float possibleFps(float processingMs, float gpuMs)
{
    float limitingMs = MAX(processingMs, gpuMs);
    return limitingMs > 0 ? 1000 / limitingMs : 0;
}

static void drawSummary(Panel *panel, const PrayStatsSection sections[], int sectionCount)
{
    PrayStatsFrame frame = prayStatsGetFrame();
    float gpuMs = 0;
    bool hasGpuTime = false;
    for (int i = 0; i < sectionCount; i++)
    {
        if (sections[i].depth == 0 && strcmp(sections[i].name, PRAY_STATS_PRESENT) != 0)
        {
            gpuMs += sections[i].gpuMs;
            hasGpuTime |= sections[i].hasGpuTime;
        }
    }
    int right = contentWidth(panel);
    drawText(panel,
             TextFormat("%.0f FPS (max ~%.0f)", frame.fps, possibleFps(frame.processingMs, gpuMs)),
             0,
             frameColor(frame.averageMs));
    drawRightAligned(panel, hasGpuTime ? TextFormat("GPU %.2f ms", gpuMs) : "GPU ?", right, TEXT_COLOR);
    nextLine(panel);
    drawText(panel, TextFormat("Frame processing %.2f ms", frame.processingMs), 0, TEXT_COLOR);
    drawRightAligned(panel, TextFormat("slowest %.2f ms", frame.slowestProcessingMs), right, TEXT_COLOR);
    nextLine(panel);
    drawText(panel, TextFormat("With waiting %.1f ms", frame.averageMs), 0, FAINT_COLOR);
    drawRightAligned(panel, TextFormat("slowest %.1f ms", frame.slowestMs), right, FAINT_COLOR);
    nextLine(panel);
    drawText(panel, TextFormat("99%% of frames under %.1f ms", frame.percentile99Ms), 0, FAINT_COLOR);
    nextLine(panel);
}

// Rounds up to 1, 2, 5, 10, 20 and so on, so that the scale only changes when it has to
static float graphScaleMs(float highestMs)
{
    // One very long frame shouldn't flatten all of the others
    float neededMs = MIN(highestMs, 6 * targetMs());
    float power = 1;
    while (power * 10 < neededMs)
    {
        power *= 10;
    }
    return neededMs <= power       ? power
           : neededMs <= 2 * power ? 2 * power
           : neededMs <= 5 * power ? 5 * power
                                   : 10 * power;
}

static const char *specialKeyName(KeyboardKey key)
{
    switch (key)
    {
    case KEY_SPACE:
        return "Space";
    case KEY_ESCAPE:
        return "Escape";
    case KEY_ENTER:
        return "Enter";
    case KEY_TAB:
        return "Tab";
    case KEY_BACKSPACE:
        return "Backspace";
    case KEY_INSERT:
        return "Insert";
    case KEY_DELETE:
        return "Delete";
    case KEY_RIGHT:
        return "Right";
    case KEY_LEFT:
        return "Left";
    case KEY_DOWN:
        return "Down";
    case KEY_UP:
        return "Up";
    case KEY_PAGE_UP:
        return "Page Up";
    case KEY_PAGE_DOWN:
        return "Page Down";
    case KEY_HOME:
        return "Home";
    case KEY_END:
        return "End";
    case KEY_CAPS_LOCK:
        return "Caps Lock";
    case KEY_SCROLL_LOCK:
        return "Scroll Lock";
    case KEY_NUM_LOCK:
        return "Num Lock";
    case KEY_PRINT_SCREEN:
        return "Print Screen";
    case KEY_PAUSE:
        return "Pause";
    case KEY_LEFT_SHIFT:
        return "Left Shift";
    case KEY_LEFT_CONTROL:
        return "Left Control";
    case KEY_LEFT_ALT:
        return "Left Alt";
    case KEY_LEFT_SUPER:
        return "Left Super";
    case KEY_RIGHT_SHIFT:
        return "Right Shift";
    case KEY_RIGHT_CONTROL:
        return "Right Control";
    case KEY_RIGHT_ALT:
        return "Right Alt";
    case KEY_RIGHT_SUPER:
        return "Right Super";
    case KEY_KB_MENU:
        return "Menu";
    case KEY_KP_ENTER:
        return "Keypad Enter";
    default:
        return NULL;
    }
}

static const char *keyName(KeyboardKey key)
{
    if (key >= KEY_F1 && key <= KEY_F12)
    {
        return TextFormat("F%d", key - KEY_F1 + 1);
    }
    const char *special = specialKeyName(key);
    if (special != NULL)
    {
        return special;
    }
    // raylib only names the keys that type something, but follows the keyboard's layout
    const char *typed = GetKeyName(key);
    if (typed == NULL || typed[0] == '\0')
    {
        return TextFormat("key %d", key);
    }
    bool isKeypad = key >= KEY_KP_0 && key <= KEY_KP_EQUAL;
    return TextFormat(isKeypad ? "Keypad %s" : "%s", TextToUpper(typed));
}

static const char *windowLabel(void)
{
    const char *window = TextFormat("last %g s", prayStatsGetWindow());
    return options.windowKey == KEY_NULL ? window : TextFormat("%s (%s)", window, keyName(options.windowKey));
}

/*
 * The bars are as high as the processing time, because waiting for the display
 * hides any spike that still fits in a frame. Their color is that of the whole
 * frame, so that frames that were late for another reason also stand out. Each
 * one is the slowest frame of its time, so no spike is lost at high frame rates.
 */
static void drawGraph(Panel *panel)
{
    PrayStatsSlice slices[GRAPH_BARS];
    prayStatsGetHistory(slices, GRAPH_BARS);
    float highestMs = 0;
    for (int i = 0; i < GRAPH_BARS; i++)
    {
        highestMs = MAX(highestMs, slices[i].processingMs);
    }
    float scaleMs = graphScaleMs(highestMs);

    int width = scaled(panel, contentWidth(panel));
    float height = (float)scaled(panel, GRAPH_HEIGHT);
    float barWidth = (float)width / GRAPH_BARS;
    float bottom = (float)panel->y + height;
    for (int i = 0; i < GRAPH_BARS; i++)
    {
        float barHeight = height * MIN(slices[i].processingMs / scaleMs, 1);
        float x = (float)panel->x + (barWidth * (float)i);
        // Anything thinner than a pixel can disappear, and that could be the spike
        DrawRectangleRec((Rectangle){x, bottom - barHeight, MAX(barWidth, 1), barHeight},
                         frameColor(slices[i].frameMs));
    }
    DrawLine(panel->x, panel->y, panel->x + width, panel->y, Fade(FAINT_COLOR, 0.5f));
    if (targetMs() < scaleMs)
    {
        int targetY = (int)(bottom - (height * targetMs() / scaleMs));
        DrawLine(panel->x, targetY, panel->x + width, targetY, TEXT_COLOR);
    }
    const char *scaleText = TextFormat("%.0f ms", scaleMs);
    DrawRectangle(panel->x, panel->y, MeasureText(scaleText, panel->textSize), panel->textSize, backgroundColor());
    drawText(panel, scaleText, 0, FAINT_COLOR);
    const char *windowText = windowLabel();
    int windowWidth = MeasureText(windowText, panel->textSize);
    DrawRectangle(panel->x + width - windowWidth, panel->y, windowWidth, panel->textSize, backgroundColor());
    drawRightAligned(panel, windowText, contentWidth(panel), FAINT_COLOR);
    panel->y += scaled(panel, GRAPH_HEIGHT + 6);
}

static void drawSections(Panel *panel, const PrayStatsSection sections[], int count)
{
    const Layout *layout = panel->layout;
    drawText(panel, "Per frame", 0, FAINT_COLOR);
    drawRightAligned(panel, "CPU ms", layout->cpu, FAINT_COLOR);
    drawRightAligned(panel, "slowest", layout->slowest, FAINT_COLOR);
    drawRightAligned(panel, "GPU ms", layout->gpu, FAINT_COLOR);
    drawRightAligned(panel, "calls", layout->calls, FAINT_COLOR);
    nextLine(panel);
    for (int i = 0; i < count && hasRoomForLine(panel); i++)
    {
        const PrayStatsSection *section = &sections[i];
        Color color = section->depth == 0 ? TEXT_COLOR : Fade(TEXT_COLOR, 0.8f);
        drawText(panel, section->name, section->depth * INDENT, color);
        drawRightAligned(panel, TextFormat("%.2f", section->averageMs), layout->cpu, color);
        drawRightAligned(panel, TextFormat("%.2f", section->slowestMs), layout->slowest, color);
        if (section->hasGpuTime)
        {
            drawRightAligned(panel, TextFormat("%.2f", section->gpuMs), layout->gpu, color);
        }
        drawRightAligned(panel, TextFormat("%.4g", section->callsPerFrame), layout->calls, color);
        nextLine(panel);
    }
}

static const char *formatValue(double value)
{
    bool isWhole = fabs(value - round(value)) < 0.005;
    return TextFormat(isWhole || fabs(value) >= 100 ? "%.0f" : "%.2f", value);
}

static void drawValues(Panel *panel, const PrayStatsValue values[], int count)
{
    const Layout *layout = panel->layout;
    panel->y += scaled(panel, LINE_HEIGHT) / 2;
    if (hasRoomForLine(panel))
    {
        drawRightAligned(panel, "average", layout->cpu, FAINT_COLOR);
        drawRightAligned(panel, "highest", layout->highestValue, FAINT_COLOR);
        nextLine(panel);
    }
    for (int i = 0; i < count && hasRoomForLine(panel); i++)
    {
        drawText(panel, values[i].name, 0, TEXT_COLOR);
        drawRightAligned(panel, formatValue(values[i].average), layout->cpu, TEXT_COLOR);
        drawRightAligned(panel, formatValue(values[i].highest), layout->highestValue, TEXT_COLOR);
        nextLine(panel);
    }
}

static bool fitsWindow(const Layout *layout, int textSize)
{
    return scaleToText(textSize, layout->width + (2 * PADDING)) <= GetScreenWidth();
}

static int pickTextSize(void)
{
    if (options.textSize > 0)
    {
        return options.textSize;
    }
    // Only whole multiples of the font's size are sharp
    int multiple = (int)lroundf((float)GetScreenHeight() / (float)(LINES_IN_WINDOW * FONT_SIZE));
    int textSize = MAX(multiple * FONT_SIZE, DEFAULT_TEXT_SIZE);
    while (textSize > FONT_SIZE && !fitsWindow(&NARROW_LAYOUT, textSize))
    {
        textSize -= FONT_SIZE;
    }
    return textSize;
}

// Draws a background in the chosen corner, and returns the area inside of it
static Rectangle drawBox(int width, int height, int padding, int margin)
{
    bool isRight = options.corner == STATS_CORNER_TOP_RIGHT || options.corner == STATS_CORNER_BOTTOM_RIGHT;
    bool isBottom = options.corner == STATS_CORNER_BOTTOM_LEFT || options.corner == STATS_CORNER_BOTTOM_RIGHT;
    int x = isRight ? GetScreenWidth() - width - margin : margin;
    int y = isBottom ? GetScreenHeight() - height - margin : margin;
    DrawRectangle(x, y, width, height, backgroundColor());
    return (Rectangle){
        (float)(x + padding),
        (float)(y + padding),
        (float)(width - (2 * padding)),
        (float)(height - (2 * padding)),
    };
}

static Panel openPanel(int lineCount)
{
    int textSize = pickTextSize();
    Panel panel = {
        .textSize = textSize,
        .layout = fitsWindow(&WIDE_LAYOUT, textSize) ? &WIDE_LAYOUT : &NARROW_LAYOUT,
    };
    int padding = scaled(&panel, PADDING);
    int height = MIN(scaled(&panel, (lineCount * LINE_HEIGHT) + GRAPH_HEIGHT + LINE_HEIGHT) + (2 * padding),
                     GetScreenHeight() - (2 * padding));
    Rectangle inside = drawBox(scaled(&panel, panel.layout->width), height, padding, padding);
    panel.x = (int)inside.x;
    panel.y = (int)inside.y;
    panel.bottom = (int)(inside.y + inside.height);
    return panel;
}

static void drawOverlay(void)
{
    static PrayStatsSection sections[PRAY_STATS_MAX_SECTIONS];
    static PrayStatsValue values[PRAY_STATS_MAX_VALUES];
    int sectionCount = prayStatsGetSections(sections);
    int valueCount = prayStatsGetValues(values);
    if (sectionCount == 0)
    {
        return; // There are no results yet
    }
    const int OTHER_LINES = 6; // The summary and the titles of the columns
    Panel panel = openPanel(OTHER_LINES + 1 + sectionCount + valueCount);
    drawSummary(&panel, sections, sectionCount);
    drawGraph(&panel);
    drawSections(&panel, sections, sectionCount);
    drawValues(&panel, values, valueCount);
}

static void drawHint(void)
{
    int textSize = pickTextSize();
    int padding = scaleToText(textSize, HINT_PADDING);
    const char *text = TextFormat("Press %s to show stats", keyName(options.toggleKey));
    Rectangle inside = drawBox(MeasureText(text, textSize) + (2 * padding), textSize + (2 * padding), padding, padding);
    DrawText(text, (int)inside.x, (int)inside.y, textSize, TEXT_COLOR);
}

// The next longer one, or the shortest one after the longest
static float nextWindow(void)
{
    for (int i = 0; i < WINDOW_COUNT; i++)
    {
        if (WINDOWS[i] > prayStatsGetWindow())
        {
            return WINDOWS[i];
        }
    }
    return WINDOWS[0];
}

enum
{
    ACTION_TOGGLE,
    ACTION_WINDOW,
    ACTION_COUNT,
};

static PrayAction actions[ACTION_COUNT] = {
    [ACTION_TOGGLE] = {.name = "toggle", .label = "Performance stats"},
    [ACTION_WINDOW] = {.name = "window", .label = "Time shown in the stats"},
};
static PrayInputMapId inputMap = 0;

static void bind(PrayAction *action, KeyboardKey key)
{
    action->bindings[0] = key != KEY_NULL ? (PrayBinding)PRAY_KEY(key) : (PrayBinding){0};
}

static PrayInputMap overlayInputMap(void)
{
    return (PrayInputMap){"Stats overlay", actions, ACTION_COUNT, PRAY_INPUT_PLUGIN};
}

static void registerInput(void)
{
    inputMap = prayInputRegister(overlayInputMap());
}

static void unregisterInput(void)
{
    prayInputUnregister(inputMap);
}

static void overlaySystemUpdate(void)
{
    if (prayActionPressed(&actions[ACTION_TOGGLE]))
    {
        prayStatsSetEnabled(!prayStatsIsEnabled());
    }
    if (prayStatsIsEnabled() && prayActionPressed(&actions[ACTION_WINDOW]))
    {
        prayStatsSetWindow(nextWindow());
    }
}

static void overlaySystemRender(void)
{
    if (!prayStatsIsEnabled())
    {
        if (options.toggleKey != KEY_NULL && !options.hidesHint)
        {
            drawHint();
        }
        return;
    }
    if (!prayStatsIsCollecting())
    {
        return;
    }
    // What the overlay itself draws would only be confusing in the results
    prayGpuStatsPauseCounting();
    drawOverlay();
    prayGpuStatsResumeCounting();
}

void prayStatsOverlaySetToggleKey(KeyboardKey key)
{
    options.toggleKey = key;
    bind(&actions[ACTION_TOGGLE], key);
}

static void applyOptions(StatsOverlayOptions overlayOptions)
{
    options = overlayOptions;
    bind(&actions[ACTION_TOGGLE], options.toggleKey);
    bind(&actions[ACTION_WINDOW], options.windowKey);
    prayStatsSetWindow(options.windowSeconds > 0 ? options.windowSeconds : PRAY_STATS_DEFAULT_WINDOW);
    if (options.startsVisible)
    {
        prayStatsSetEnabled(true);
    }
}

static System overlaySystem(void)
{
    return (System){
        .name = "Stats overlay",
        .gameUpdate = overlaySystemUpdate,
        .renderUpdateScreenSpace = overlaySystemRender,
    };
}

PrayPlugin prayStatsOverlayPlugin(StatsOverlayOptions overlayOptions)
{
    applyOptions(overlayOptions);
    return (PrayPlugin){.system = overlaySystem(), .input = overlayInputMap()};
}

void prayRegisterStatsOverlay(SystemsContext *context, StatsOverlayOptions overlayOptions)
{
    applyOptions(overlayOptions);
    System system = overlaySystem();
    // The engine does this for the plugin
    system.init = registerInput;
    system.destroy = unregisterInput;
    praySystemsRegister(context, system);
}
