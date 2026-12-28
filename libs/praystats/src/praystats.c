
#include "praystats.h"
#include "common_utils.h"
#include "logging_facade.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

constexpr int MAX_DEPTH = 32;
constexpr double SUMMARY_MS = 500;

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
    bool isCollecting;
    double frameStartMs;

    Section sections[PRAY_STATS_MAX_SECTIONS];
    int sectionCount;
    int firstSection;
    OpenSection open[MAX_DEPTH];
    int openCount; // Can be more than MAX_DEPTH

    Value values[PRAY_STATS_MAX_VALUES];
    int valueCount;

    float history[PRAY_STATS_HISTORY_LENGTH];
    float processingHistory[PRAY_STATS_HISTORY_LENGTH];
    int historyCount;
    int historyNext;

    // Since the last summary
    double totalMs;
    double totalProcessingMs;
    double slowestProcessingMs;
    int frames;

    PrayStatsFrame summary;

    bool didWarn;
} Stats;

static bool isEnabled = false;
static PrayStatsGpuTimer gpuTimer = {};
static Stats stats = {.firstSection = PRAY_STATS_NONE};

static double nowMs()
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

bool prayStatsIsEnabled()
{
    return isEnabled;
}

bool prayStatsIsCollecting()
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
    if (isDrawing && section != PRAY_STATS_NONE && gpuTimer.begin != nullptr)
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

void prayStatsEnd()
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
    if (open->hasGpuTiming && gpuTimer.end != nullptr)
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
        return nullptr;
    }
    Value *value = &stats.values[stats.valueCount++];
    *value = (Value){};
    snprintf(value->name, sizeof(value->name), "%s", name);
    return value;
}

static void recordValue(const char *name, double number, bool isCounter)
{
    if (!stats.isCollecting)
    {
        return;
    }
    Value *value = findOrAddValue(name);
    if (value == nullptr)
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

static double presentMsOfFrame()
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

static void finishFrameOfSections()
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

static void finishFrameOfValues()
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

static void summarizeSections()
{
    for (int i = 0; i < stats.sectionCount; i++)
    {
        Section *section = &stats.sections[i];
        section->summary = (PrayStatsSection){
            .name = section->name,
            .depth = section->depth,
            .averageMs = (float)(section->totalMs / stats.frames),
            .slowestMs = (float)section->slowestMs,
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

static void summarizeValues()
{
    for (int i = 0; i < stats.valueCount; i++)
    {
        Value *value = &stats.values[i];
        // A counter that wasn't used in a frame was 0, but any other value is unknown
        int frames = value->isCounter ? stats.frames : MAX(value->framesUsed, 1);
        value->summary = (PrayStatsValue){value->name, value->total / frames, value->highest};
        value->isInSummary = value->framesUsed > 0;
        value->total = 0;
        value->highest = 0;
        value->framesUsed = 0;
    }
}

static int compareFloats(const void *a, const void *b)
{
    float first = *(const float *)a;
    float second = *(const float *)b;
    return (first > second) - (first < second);
}

static void summarizeFrames()
{
    float sorted[PRAY_STATS_HISTORY_LENGTH];
    int count = prayStatsGetFrameHistory(sorted);
    qsort(sorted, (size_t)count, sizeof(float), compareFloats);
    int rank = ((count * 99) + 99) / 100; // Rounded up
    float averageMs = (float)(stats.totalMs / stats.frames);
    stats.summary = (PrayStatsFrame){
        .fps = averageMs > 0 ? 1000 / averageMs : 0,
        .averageMs = averageMs,
        .slowestMs = sorted[count - 1],
        .percentile99Ms = sorted[rank - 1],
        .processingMs = (float)(stats.totalProcessingMs / stats.frames),
        .slowestProcessingMs = (float)stats.slowestProcessingMs,
    };
}

void prayStatsFrameBegin()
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

void prayStatsFrameEnd()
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

    double frameMs = nowMs() - stats.frameStartMs;
    double processingMs = frameMs - presentMsOfFrame();
    stats.history[stats.historyNext] = (float)frameMs;
    stats.processingHistory[stats.historyNext] = (float)processingMs;
    stats.historyNext = (stats.historyNext + 1) % PRAY_STATS_HISTORY_LENGTH;
    stats.historyCount = MIN(stats.historyCount + 1, PRAY_STATS_HISTORY_LENGTH);
    stats.totalMs += frameMs;
    stats.totalProcessingMs += processingMs;
    stats.slowestProcessingMs = MAX(stats.slowestProcessingMs, processingMs);
    stats.frames++;
    finishFrameOfSections();
    finishFrameOfValues();

    if (stats.totalMs >= SUMMARY_MS)
    {
        summarizeFrames();
        summarizeSections();
        summarizeValues();
        stats.totalMs = 0;
        stats.totalProcessingMs = 0;
        stats.slowestProcessingMs = 0;
        stats.frames = 0;
    }
}

// ---------------------------------------------------------------- Results

PrayStatsFrame prayStatsGetFrame()
{
    return stats.summary;
}

static int copyHistory(const float history[PRAY_STATS_HISTORY_LENGTH], float milliseconds[PRAY_STATS_HISTORY_LENGTH])
{
    int oldest = stats.historyNext - stats.historyCount + PRAY_STATS_HISTORY_LENGTH;
    for (int i = 0; i < stats.historyCount; i++)
    {
        milliseconds[i] = history[(oldest + i) % PRAY_STATS_HISTORY_LENGTH];
    }
    return stats.historyCount;
}

int prayStatsGetFrameHistory(float milliseconds[PRAY_STATS_HISTORY_LENGTH])
{
    return copyHistory(stats.history, milliseconds);
}

int prayStatsGetProcessingHistory(float milliseconds[PRAY_STATS_HISTORY_LENGTH])
{
    return copyHistory(stats.processingHistory, milliseconds);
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
