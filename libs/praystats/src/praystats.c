
#include "praystats.h"
#include "common_utils.h"
#include "logging_facade.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_DEPTH 32
#define SUMMARY_MS 500
#define MAX_SUMMARIES (PRAY_STATS_MAX_WINDOW * 1000 / SUMMARY_MS)
#define MAX_FRAMES 32768

typedef struct
{
    char name[PRAY_STATS_NAME_LENGTH];
    int depth;
    int parent;
    int firstChild;
    int nextSibling;

    // This frame
    double frameMs;
    int frameCalls;

    // Since the last summary
    double totalMs;
    double slowestMs;
    i64 calls;
    double gpuMs;
    int gpuTimes;

    float slowestOfSummaries[MAX_SUMMARIES];
    PrayStatsSection summary;
} Section;

typedef struct
{
    char name[PRAY_STATS_NAME_LENGTH];
    bool isCounter;

    // This frame
    double frameValue;
    bool isUsedInFrame;

    // Since the last summary
    double total;
    double highest;
    int framesUsed;

    double highestOfSummaries[MAX_SUMMARIES];
    PrayStatsValue summary;
    bool isInSummary;
} Value;

typedef struct
{
    int section; // PRAY_STATS_NONE if there was no room for it
    double startMs;
    bool hasGpuTiming;
    int gpuTiming;
} OpenSection;

typedef struct
{
    double endMs;
    float frameMs;
    float processingMs;
} Frame;

typedef struct
{
    bool isCollecting;
    double frameStartMs;

    Section sections[PRAY_STATS_MAX_SECTIONS];
    int sectionCount;
    int firstSection;
    OpenSection open[MAX_DEPTH];
    int openCount; // Can be more than MAX_DEPTH

    Value values[PRAY_STATS_MAX_VALUES];
    int valueCount;

    int frameCount; // In frameHistory
    int nextFrame;
    int summaryCount; // Since it was enabled

    // Since the last summary
    double totalMs;
    double totalProcessingMs;
    int frames;

    PrayStatsFrame summary;

    bool didWarn;
} Stats;

static bool isEnabled = false;
static float windowSeconds = PRAY_STATS_DEFAULT_WINDOW;
static PrayStatsGpuTimer gpuTimer = {0};
static Stats stats = {.firstSection = PRAY_STATS_NONE};
static Frame frameHistory[MAX_FRAMES]; // Not in stats, which is copied to reset it

static double nowMs(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return ((double)now.tv_sec * 1e3) + ((double)now.tv_nsec / 1e6);
}

static void warnOnce(const char *message, const char *name)
{
    if (!stats.didWarn)
    {
        stats.didWarn = true;
        lfLogWarn("Stats: %s: %s", message, name);
    }
}

void prayStatsSetEnabled(bool enabled)
{
    isEnabled = enabled;
}

bool prayStatsIsEnabled(void)
{
    return isEnabled;
}

void prayStatsSetWindow(float seconds)
{
    const float SHORTEST = (float)SUMMARY_MS / 1000;
    windowSeconds = MIN(MAX(seconds, SHORTEST), PRAY_STATS_MAX_WINDOW);
}

float prayStatsGetWindow(void)
{
    return windowSeconds;
}

bool prayStatsIsCollecting(void)
{
    return stats.isCollecting;
}

// ---------------------------------------------------------------- Sections

// Names are copied when they are added, so compare them the way that they were cut off
static bool isSameName(const char *stored, const char *name)
{
    return strncmp(stored, name, PRAY_STATS_NAME_LENGTH - 1) == 0;
}

static int findOrAddSection(int parent, const char *name)
{
    int *link = parent == PRAY_STATS_NONE ? &stats.firstSection : &stats.sections[parent].firstChild;
    while (*link != PRAY_STATS_NONE)
    {
        if (isSameName(stats.sections[*link].name, name))
        {
            return *link;
        }
        link = &stats.sections[*link].nextSibling;
    }
    if (stats.sectionCount == PRAY_STATS_MAX_SECTIONS)
    {
        warnOnce("Too many sections, ignoring", name);
        return PRAY_STATS_NONE;
    }
    int index = stats.sectionCount++;
    Section *section = &stats.sections[index];
    *section = (Section){
        .depth = parent == PRAY_STATS_NONE ? 0 : stats.sections[parent].depth + 1,
        .parent = parent,
        .firstChild = PRAY_STATS_NONE,
        .nextSibling = PRAY_STATS_NONE,
    };
    snprintf(section->name, sizeof(section->name), "%s", name);
    *link = index;
    return index;
}

static void beginSection(const char *name, bool isDrawing)
{
    if (!stats.isCollecting)
    {
        return;
    }
    int depth = stats.openCount++;
    if (depth >= MAX_DEPTH)
    {
        warnOnce("Sections are nested too deep, ignoring", name);
        return;
    }
    int parent = depth == 0 ? PRAY_STATS_NONE : stats.open[depth - 1].section;
    bool isParentIgnored = depth > 0 && parent == PRAY_STATS_NONE;
    int section = isParentIgnored ? PRAY_STATS_NONE : findOrAddSection(parent, name);
    OpenSection *open = &stats.open[depth];
    *open = (OpenSection){.section = section};
    if (isDrawing && section != PRAY_STATS_NONE && gpuTimer.begin != NULL)
    {
        open->hasGpuTiming = true;
        open->gpuTiming = gpuTimer.begin(section);
    }
    // Read the clock last, so that the work above isn't part of the time
    open->startMs = nowMs();
}

void prayStatsBegin(const char *name)
{
    beginSection(name, false);
}

void prayStatsBeginGpu(const char *name)
{
    beginSection(name, true);
}

void prayStatsEnd(void)
{
    if (!stats.isCollecting)
    {
        return;
    }
    if (stats.openCount == 0)
    {
        warnOnce("prayStatsEnd was called without", "prayStatsBegin");
        return;
    }
    int depth = --stats.openCount;
    if (depth >= MAX_DEPTH || stats.open[depth].section == PRAY_STATS_NONE)
    {
        return;
    }
    const OpenSection *open = &stats.open[depth];
    if (open->hasGpuTiming && gpuTimer.end != NULL)
    {
        // Before reading the clock, because it submits the drawing that raylib has collected
        gpuTimer.end(open->gpuTiming);
    }
    Section *section = &stats.sections[open->section];
    section->frameMs += nowMs() - open->startMs;
    section->frameCalls++;
}

void prayStatsSetGpuTimer(PrayStatsGpuTimer timer)
{
    gpuTimer = timer;
}

void prayStatsAddGpuTime(int sectionId, double milliseconds)
{
    if (sectionId < 0 || sectionId >= stats.sectionCount)
    {
        return;
    }
    stats.sections[sectionId].gpuMs += milliseconds;
    stats.sections[sectionId].gpuTimes++;
}

// ---------------------------------------------------------------- Values

static Value *findOrAddValue(const char *name)
{
    for (int i = 0; i < stats.valueCount; i++)
    {
        if (isSameName(stats.values[i].name, name))
        {
            return &stats.values[i];
        }
    }
    if (stats.valueCount == PRAY_STATS_MAX_VALUES)
    {
        warnOnce("Too many values, ignoring", name);
        return NULL;
    }
    Value *value = &stats.values[stats.valueCount++];
    *value = (Value){0};
    snprintf(value->name, sizeof(value->name), "%s", name);
    for (int i = 0; i < MAX_SUMMARIES; i++)
    {
        value->highestOfSummaries[i] = -INFINITY;
    }
    return value;
}

static void recordValue(const char *name, double number, bool isCounter)
{
    if (!stats.isCollecting)
    {
        return;
    }
    Value *value = findOrAddValue(name);
    if (value == NULL)
    {
        return;
    }
    value->isCounter = isCounter;
    value->frameValue = isCounter && value->isUsedInFrame ? value->frameValue + number : number;
    value->isUsedInFrame = true;
}

void prayStatsAdd(const char *name, double amount)
{
    recordValue(name, amount, true);
}

void prayStatsSet(const char *name, double value)
{
    recordValue(name, value, false);
}

// ---------------------------------------------------------------- Frames

static double presentMsOfFrame(void)
{
    for (int i = stats.firstSection; i != PRAY_STATS_NONE; i = stats.sections[i].nextSibling)
    {
        if (isSameName(stats.sections[i].name, PRAY_STATS_PRESENT))
        {
            return stats.sections[i].frameMs;
        }
    }
    return 0;
}

static void finishFrameOfSections(void)
{
    for (int i = 0; i < stats.sectionCount; i++)
    {
        Section *section = &stats.sections[i];
        section->totalMs += section->frameMs;
        section->slowestMs = MAX(section->slowestMs, section->frameMs);
        section->calls += section->frameCalls;
        section->frameMs = 0;
        section->frameCalls = 0;
    }
}

static void finishFrameOfValues(void)
{
    for (int i = 0; i < stats.valueCount; i++)
    {
        Value *value = &stats.values[i];
        if (value->isUsedInFrame)
        {
            value->total += value->frameValue;
            value->highest = value->framesUsed == 0 ? value->frameValue : MAX(value->highest, value->frameValue);
            value->framesUsed++;
            value->isUsedInFrame = false;
        }
    }
}

// How many of the last summaries are in the window, including the one being made
static int summariesInWindow(void)
{
    return MIN((int)ceil(windowSeconds * 1000 / SUMMARY_MS), stats.summaryCount + 1);
}

static int summaryIndex(int age)
{
    return (stats.summaryCount - age) % MAX_SUMMARIES;
}

static float slowestInWindow(const Section *section)
{
    float slowest = 0;
    for (int age = 0; age < summariesInWindow(); age++)
    {
        slowest = MAX(slowest, section->slowestOfSummaries[summaryIndex(age)]);
    }
    return slowest;
}

static double highestInWindow(const Value *value)
{
    double highest = -INFINITY;
    for (int age = 0; age < summariesInWindow(); age++)
    {
        highest = MAX(highest, value->highestOfSummaries[summaryIndex(age)]);
    }
    return highest;
}

static void summarizeSections(void)
{
    for (int i = 0; i < stats.sectionCount; i++)
    {
        Section *section = &stats.sections[i];
        section->slowestOfSummaries[summaryIndex(0)] = (float)section->slowestMs;
        section->summary = (PrayStatsSection){
            .name = section->name,
            .depth = section->depth,
            .averageMs = (float)(section->totalMs / stats.frames),
            .slowestMs = slowestInWindow(section),
            .callsPerFrame = (float)section->calls / (float)stats.frames,
            .hasGpuTime = section->gpuTimes > 0,
            .gpuMs = (float)(section->gpuMs / stats.frames),
        };
        section->totalMs = 0;
        section->slowestMs = 0;
        section->calls = 0;
        section->gpuMs = 0;
        section->gpuTimes = 0;
    }
}

static void summarizeValues(void)
{
    for (int i = 0; i < stats.valueCount; i++)
    {
        Value *value = &stats.values[i];
        // A counter that wasn't used in a frame was 0, but any other value is unknown
        int frames = value->isCounter ? stats.frames : MAX(value->framesUsed, 1);
        value->highestOfSummaries[summaryIndex(0)] = value->framesUsed > 0 ? value->highest : -INFINITY;
        value->summary = (PrayStatsValue){value->name, value->total / frames, highestInWindow(value)};
        value->isInSummary = value->framesUsed > 0;
        value->total = 0;
        value->highest = 0;
        value->framesUsed = 0;
    }
}

// 0 is the last frame
static const Frame *frameOfAge(int age)
{
    return &frameHistory[(stats.nextFrame - 1 - age + MAX_FRAMES) % MAX_FRAMES];
}

static void addToHistory(Frame frame)
{
    frameHistory[stats.nextFrame] = frame;
    stats.nextFrame = (stats.nextFrame + 1) % MAX_FRAMES;
    stats.frameCount = MIN(stats.frameCount + 1, MAX_FRAMES);
}

static int compareFloats(const void *a, const void *b)
{
    float first = *(const float *)a;
    float second = *(const float *)b;
    return (first > second) - (first < second);
}

static void summarizeFrames(void)
{
    static float sorted[MAX_FRAMES];
    double windowStartMs = frameOfAge(0)->endMs - (windowSeconds * 1000);
    float slowestProcessingMs = 0;
    int count = 0;
    while (count < stats.frameCount && frameOfAge(count)->endMs > windowStartMs)
    {
        const Frame *frame = frameOfAge(count);
        slowestProcessingMs = MAX(slowestProcessingMs, frame->processingMs);
        sorted[count++] = frame->frameMs;
    }
    qsort(sorted, (size_t)count, sizeof(float), compareFloats);
    int rank = ((count * 99) + 99) / 100; // Rounded up
    float averageMs = (float)(stats.totalMs / stats.frames);
    stats.summary = (PrayStatsFrame){
        .fps = averageMs > 0 ? 1000 / averageMs : 0,
        .averageMs = averageMs,
        .slowestMs = sorted[count - 1],
        .percentile99Ms = sorted[rank - 1],
        .processingMs = (float)(stats.totalProcessingMs / stats.frames),
        .slowestProcessingMs = slowestProcessingMs,
    };
}

void prayStatsFrameBegin(void)
{
    if (stats.isCollecting != isEnabled)
    {
        stats = (Stats){.firstSection = PRAY_STATS_NONE, .isCollecting = isEnabled};
    }
    if (!stats.isCollecting)
    {
        return;
    }
    stats.frameStartMs = nowMs();
}

void prayStatsFrameEnd(void)
{
    if (!stats.isCollecting)
    {
        return;
    }
    if (stats.openCount > 0)
    {
        int section = stats.open[0].section;
        warnOnce("There is no prayStatsEnd for",
                 section == PRAY_STATS_NONE ? "a section" : stats.sections[section].name);
        while (stats.openCount > 0)
        {
            prayStatsEnd();
        }
    }

    double endMs = nowMs();
    double frameMs = endMs - stats.frameStartMs;
    double processingMs = frameMs - presentMsOfFrame();
    addToHistory((Frame){endMs, (float)frameMs, (float)processingMs});
    stats.totalMs += frameMs;
    stats.totalProcessingMs += processingMs;
    stats.frames++;
    finishFrameOfSections();
    finishFrameOfValues();

    if (stats.totalMs >= SUMMARY_MS)
    {
        summarizeFrames();
        summarizeSections();
        summarizeValues();
        stats.summaryCount++;
        stats.totalMs = 0;
        stats.totalProcessingMs = 0;
        stats.frames = 0;
    }
}

// ---------------------------------------------------------------- Results

PrayStatsFrame prayStatsGetFrame(void)
{
    return stats.summary;
}

void prayStatsGetHistory(PrayStatsSlice slices[], int count)
{
    memset(slices, 0, (size_t)count * sizeof(PrayStatsSlice));
    if (stats.frameCount == 0)
    {
        return;
    }
    // Slices start at fixed times and not at the last frame, or frames would keep moving between them and the graph
    // would flicker
    double sliceMs = windowSeconds * 1000 / count;
    i64 oldestSlice = (i64)(frameOfAge(0)->endMs / sliceMs) - count + 1;
    for (int age = 0; age < stats.frameCount; age++)
    {
        const Frame *frame = frameOfAge(age);
        i64 last = (i64)(frame->endMs / sliceMs) - oldestSlice;
        if (last < 0)
        {
            return;
        }
        // From the end of the previous frame, so that there are no gaps
        double startMs = age + 1 < stats.frameCount ? frameOfAge(age + 1)->endMs : frame->endMs - frame->frameMs;
        i64 first = MIN((i64)(startMs / sliceMs) - oldestSlice + 1, last);
        for (i64 i = MAX(first, 0); i <= last; i++)
        {
            slices[i].frameMs = MAX(slices[i].frameMs, frame->frameMs);
            slices[i].processingMs = MAX(slices[i].processingMs, frame->processingMs);
        }
    }
}

static int nextSection(int index)
{
    if (stats.sections[index].firstChild != PRAY_STATS_NONE)
    {
        return stats.sections[index].firstChild;
    }
    while (index != PRAY_STATS_NONE && stats.sections[index].nextSibling == PRAY_STATS_NONE)
    {
        index = stats.sections[index].parent;
    }
    return index == PRAY_STATS_NONE ? PRAY_STATS_NONE : stats.sections[index].nextSibling;
}

int prayStatsGetSections(PrayStatsSection sections[PRAY_STATS_MAX_SECTIONS])
{
    int count = 0;
    for (int i = stats.firstSection; i != PRAY_STATS_NONE; i = nextSection(i))
    {
        if (stats.sections[i].summary.callsPerFrame > 0)
        {
            sections[count++] = stats.sections[i].summary;
        }
    }
    return count;
}

int prayStatsGetValues(PrayStatsValue values[PRAY_STATS_MAX_VALUES])
{
    int count = 0;
    for (int i = 0; i < stats.valueCount; i++)
    {
        if (stats.values[i].isInSummary)
        {
            values[count++] = stats.values[i].summary;
        }
    }
    return count;
}
