
#include "pray_stats_overlay.h"
#include "common_utils.h"
#include "pray_gpu_stats.h"
#include "praystats.h"
#include <math.h>
#include <string.h>

static const Color PANEL_COLOR = {12, 16, 22, 225};
static const Color TEXT_COLOR = {236, 240, 244, 255};
static const Color FAINT_COLOR = {146, 158, 170, 255};
static const Color GOOD_COLOR = {92, 200, 140, 255};
static const Color SLOW_COLOR = {240, 190, 80, 255};
static const Color BAD_COLOR = {245, 105, 90, 255};

constexpr int DEFAULT_TARGET_FPS = 60;
constexpr int SMALLEST_TEXT = 10; // The size that raylib's font is drawn at

// Everything below is in tenths of the text size
constexpr int WIDTH = 380;
constexpr int PADDING = 10;
constexpr int LINE_HEIGHT = 13;
constexpr int INDENT = 10;
constexpr int GRAPH_HEIGHT = 50;
// Where the numbers of each column end
constexpr int CPU_COLUMN = 220;
constexpr int SLOWEST_COLUMN = 270;
constexpr int GPU_COLUMN = 320;
constexpr int CALLS_COLUMN = 360;

static StatsOverlayOptions options = {};

typedef struct
{
    int x;
    int y;
    int bottom;
    int textSize;
} Panel;

static int scaled(const Panel *panel, int tenths)
{
    return tenths * panel->textSize / 10;
}

static void drawText(const Panel *panel, const char *text, int column, Color color)
{
    DrawText(text, panel->x + scaled(panel, column), panel->y, panel->textSize, color);
}

static void drawRightAligned(const Panel *panel, const char *text, int column, Color color)
{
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

static float targetMs()
{
    return 1000.0f / (float)(options.targetFps > 0 ? options.targetFps : DEFAULT_TARGET_FPS);
}

static Color frameColor(float milliseconds)
{
    // Frames that wait for the display are never exactly on time
    float amount = milliseconds / targetMs();
    return amount < 1.1f ? GOOD_COLOR : amount < 2.1f ? SLOW_COLOR : BAD_COLOR;
}

static void drawSummary(Panel *panel, const PrayStatsSection sections[], int sectionCount)
{
    PrayStatsFrame frame = prayStatsGetFrame();
    float cpuMs = 0;
    float gpuMs = 0;
    bool hasGpuTime = false;
    for (int i = 0; i < sectionCount; i++)
    {
        if (sections[i].depth == 0 && strcmp(sections[i].name, PRAY_STATS_PRESENT) != 0)
        {
            cpuMs += sections[i].averageMs;
            gpuMs += sections[i].gpuMs;
            hasGpuTime |= sections[i].hasGpuTime;
        }
    }
    drawText(panel, TextFormat("%.0f FPS", frame.fps), 0, frameColor(frame.averageMs));
    drawRightAligned(panel, TextFormat("CPU %.2f ms", cpuMs), CPU_COLUMN, TEXT_COLOR);
    drawRightAligned(panel, hasGpuTime ? TextFormat("GPU %.2f ms", gpuMs) : "GPU ?", CALLS_COLUMN, TEXT_COLOR);
    nextLine(panel);
    drawText(panel,
             TextFormat("Frame %.1f ms    99%% under %.1f ms    Slowest %.1f ms",
                        frame.averageMs,
                        frame.percentile99Ms,
                        frame.slowestMs),
             0,
             FAINT_COLOR);
    nextLine(panel);
}

static void drawGraph(Panel *panel)
{
    float history[PRAY_STATS_HISTORY_LENGTH];
    int count = prayStatsGetFrameHistory(history);
    float highestMs = 2 * targetMs();
    for (int i = 0; i < count; i++)
    {
        highestMs = MAX(highestMs, history[i]);
    }
    // One long frame shouldn't flatten all of the others
    highestMs = MIN(highestMs, 6 * targetMs());

    float height = (float)scaled(panel, GRAPH_HEIGHT);
    float barWidth = (float)scaled(panel, WIDTH - (2 * PADDING)) / PRAY_STATS_HISTORY_LENGTH;
    float bottom = (float)panel->y + height;
    for (int i = 0; i < count; i++)
    {
        float barHeight = height * MIN(history[i] / highestMs, 1);
        float x = (float)panel->x + (barWidth * (float)(PRAY_STATS_HISTORY_LENGTH - count + i));
        DrawRectangleRec((Rectangle){x, bottom - barHeight, barWidth, barHeight}, frameColor(history[i]));
    }
    int lineY = (int)(bottom - (height * targetMs() / highestMs));
    DrawLine(panel->x, lineY, panel->x + scaled(panel, WIDTH - (2 * PADDING)), lineY, TEXT_COLOR);
    panel->y += scaled(panel, GRAPH_HEIGHT + 6);
}

static void drawSections(Panel *panel, const PrayStatsSection sections[], int count)
{
    drawText(panel, "Per frame", 0, FAINT_COLOR);
    drawRightAligned(panel, "CPU ms", CPU_COLUMN, FAINT_COLOR);
    drawRightAligned(panel, "slowest", SLOWEST_COLUMN, FAINT_COLOR);
    drawRightAligned(panel, "GPU ms", GPU_COLUMN, FAINT_COLOR);
    drawRightAligned(panel, "calls", CALLS_COLUMN, FAINT_COLOR);
    nextLine(panel);
    for (int i = 0; i < count && hasRoomForLine(panel); i++)
    {
        const PrayStatsSection *section = &sections[i];
        Color color = section->depth == 0 ? TEXT_COLOR : Fade(TEXT_COLOR, 0.8f);
        drawText(panel, section->name, section->depth * INDENT, color);
        drawRightAligned(panel, TextFormat("%.2f", section->averageMs), CPU_COLUMN, color);
        drawRightAligned(panel, TextFormat("%.2f", section->slowestMs), SLOWEST_COLUMN, color);
        if (section->hasGpuTime)
        {
            drawRightAligned(panel, TextFormat("%.2f", section->gpuMs), GPU_COLUMN, color);
        }
        drawRightAligned(panel, TextFormat("%.4g", section->callsPerFrame), CALLS_COLUMN, color);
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
    panel->y += scaled(panel, LINE_HEIGHT) / 2;
    if (hasRoomForLine(panel))
    {
        drawRightAligned(panel, "average", CPU_COLUMN, FAINT_COLOR);
        drawRightAligned(panel, "highest", SLOWEST_COLUMN, FAINT_COLOR);
        nextLine(panel);
    }
    for (int i = 0; i < count && hasRoomForLine(panel); i++)
    {
        drawText(panel, values[i].name, 0, TEXT_COLOR);
        drawRightAligned(panel, formatValue(values[i].average), CPU_COLUMN, TEXT_COLOR);
        drawRightAligned(panel, formatValue(values[i].highest), SLOWEST_COLUMN, TEXT_COLOR);
        nextLine(panel);
    }
}

// Draws the background, and returns the area inside of it
static Panel openPanel(int lineCount)
{
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    // Only whole multiples of the font's size are sharp
    int fittingSize = MAX(screenHeight / 1000, 1) * SMALLEST_TEXT;
    Panel panel = {.textSize = options.textSize > 0 ? options.textSize : fittingSize};

    int padding = scaled(&panel, PADDING);
    int width = scaled(&panel, WIDTH);
    int height = MIN(scaled(&panel, (lineCount * LINE_HEIGHT) + GRAPH_HEIGHT + LINE_HEIGHT) + (2 * padding),
                     screenHeight - (2 * padding));
    bool isRight = options.corner == STATS_CORNER_TOP_RIGHT || options.corner == STATS_CORNER_BOTTOM_RIGHT;
    bool isBottom = options.corner == STATS_CORNER_BOTTOM_LEFT || options.corner == STATS_CORNER_BOTTOM_RIGHT;
    int x = isRight ? screenWidth - width - padding : padding;
    int y = isBottom ? screenHeight - height - padding : padding;
    DrawRectangle(x, y, width, height, PANEL_COLOR);
    panel.x = x + padding;
    panel.y = y + padding;
    panel.bottom = y + height - padding;
    return panel;
}

static void drawOverlay()
{
    static PrayStatsSection sections[PRAY_STATS_MAX_SECTIONS];
    static PrayStatsValue values[PRAY_STATS_MAX_VALUES];
    int sectionCount = prayStatsGetSections(sections);
    int valueCount = prayStatsGetValues(values);
    if (sectionCount == 0)
    {
        return; // There are no results yet
    }
    constexpr int OTHER_LINES = 4; // The summary and the titles of the columns
    Panel panel = openPanel(OTHER_LINES + 1 + sectionCount + valueCount);
    drawSummary(&panel, sections, sectionCount);
    drawGraph(&panel);
    drawSections(&panel, sections, sectionCount);
    drawValues(&panel, values, valueCount);
}

static void overlaySystemUpdate()
{
    if (options.toggleKey != KEY_NULL && IsKeyPressed(options.toggleKey))
    {
        prayStatsSetEnabled(!prayStatsIsEnabled());
    }
}

static void overlaySystemRender()
{
    if (!prayStatsIsCollecting())
    {
        return;
    }
    // What the overlay itself draws would only be confusing in the results
    prayGpuStatsPauseCounting();
    drawOverlay();
    prayGpuStatsResumeCounting();
}

void prayRegisterStatsOverlay(SystemsContext *context, StatsOverlayOptions overlayOptions)
{
    options = overlayOptions;
    if (options.startsVisible)
    {
        prayStatsSetEnabled(true);
    }
    praySystemsRegister(context,
                        (System){
                            .name = "Stats overlay",
                            .gameUpdate = overlaySystemUpdate,
                            .renderUpdateScreenSpace = overlaySystemRender,
                        });
}
