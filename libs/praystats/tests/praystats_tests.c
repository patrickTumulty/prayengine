#include "praystats.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stdio.h>
#include <time.h>

typedef void (*FrameBody)(int frame);

static PrayStatsSection sections[PRAY_STATS_MAX_SECTIONS];
static PrayStatsValue values[PRAY_STATS_MAX_VALUES];

static double nowMs(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return ((double)now.tv_sec * 1e3) + ((double)now.tv_nsec / 1e6);
}

// Watches the clock, because sleeping for 1 ms can take 16 ms on Windows
static void waitMs(int milliseconds)
{
    const double MARGIN = 0.05; // So that rounding never makes it look too short
    double endMs = nowMs() + milliseconds + MARGIN;
    while (nowMs() < endMs)
    {
    }
}

static void restart(void)
{
    prayStatsSetEnabled(false);
    prayStatsFrameBegin();
    prayStatsFrameEnd();
    prayStatsSetEnabled(true);
}

// Runs frames until there is a summary of them. Returns how many it took.
static int runFrames(FrameBody body)
{
    int frame = 0;
    float previousMs = prayStatsGetFrame().averageMs;
    while (prayStatsGetFrame().averageMs == previousMs && frame < 1000)
    {
        prayStatsFrameBegin();
        body(frame++);
        waitMs(50);
        prayStatsFrameEnd();
    }
    return frame;
}

static void emptyFrame(int unused)
{
}

static void nestedFrame(int unused)
{
    prayStatsBegin("Update");
    prayStatsBegin("First");
    prayStatsEnd();
    prayStatsEnd();
    prayStatsBegin("Draw");
    prayStatsBegin("First");
    waitMs(5);
    prayStatsEnd();
    prayStatsEnd();
    prayStatsBegin("Update");
    prayStatsBegin("Second");
    prayStatsEnd();
    prayStatsEnd();
}

static void checkSection(int index, const char *name, int depth, float calls)
{
    CU_ASSERT_STRING_EQUAL(sections[index].name, name);
    CU_ASSERT_EQUAL(sections[index].depth, depth);
    CU_ASSERT_DOUBLE_EQUAL(sections[index].callsPerFrame, calls, 0.001);
}

static void sectionsTest(void)
{
    restart();
    runFrames(nestedFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetSections(sections), 5);
    checkSection(0, "Update", 0, 2);
    checkSection(1, "First", 1, 1);
    checkSection(2, "Second", 1, 1);
    checkSection(3, "Draw", 0, 1);
    checkSection(4, "First", 1, 1);
    CU_ASSERT(sections[4].averageMs >= 5);
    CU_ASSERT(sections[3].averageMs >= sections[4].averageMs);
    CU_ASSERT(sections[4].slowestMs >= sections[4].averageMs);
    CU_ASSERT(sections[1].averageMs < 5);
    CU_ASSERT_FALSE(sections[0].hasGpuTime);
}

static void unusedSectionsTest(void)
{
    restart();
    runFrames(nestedFrame);
    runFrames(emptyFrame);
    CU_ASSERT_EQUAL(prayStatsGetSections(sections), 0);
}

static void frameTest(void)
{
    restart();
    runFrames(emptyFrame);
    PrayStatsFrame frame = prayStatsGetFrame();
    CU_ASSERT(frame.averageMs >= 50);
    CU_ASSERT(frame.slowestMs >= frame.averageMs);
    CU_ASSERT(frame.percentile99Ms <= frame.slowestMs);
    CU_ASSERT_DOUBLE_EQUAL(frame.fps, 1000 / frame.averageMs, 0.01);
}

static void processingFrame(int unused)
{
    prayStatsBegin("Update");
    waitMs(5);
    prayStatsEnd();
    prayStatsBegin(PRAY_STATS_PRESENT);
    waitMs(60);
    prayStatsEnd();
}

static void processingTest(void)
{
    restart();
    runFrames(processingFrame);
    PrayStatsFrame frame = prayStatsGetFrame();
    CU_ASSERT(frame.averageMs >= 115);
    CU_ASSERT(frame.processingMs >= 55);
    CU_ASSERT(frame.processingMs <= frame.averageMs - 60);
    CU_ASSERT(frame.slowestProcessingMs >= frame.processingMs);

    PrayStatsSlice slices[50];
    prayStatsGetHistory(slices, 50);
    CU_ASSERT(slices[49].processingMs >= 55);
    CU_ASSERT(slices[49].processingMs <= slices[49].frameMs - 60);
}

static void runFrameOf(int milliseconds)
{
    prayStatsFrameBegin();
    waitMs(milliseconds);
    prayStatsFrameEnd();
}

static int countSlicesOver(const PrayStatsSlice slices[], int count, float milliseconds)
{
    int over = 0;
    for (int i = 0; i < count; i++)
    {
        over += slices[i].frameMs >= milliseconds;
    }
    return over;
}

static void historyTest(void)
{
    enum
    {
        COUNT = 100, // Of 10 ms each
    };
    PrayStatsSlice slices[COUNT];
    restart();
    prayStatsSetWindow(1);
    prayStatsGetHistory(slices, COUNT);
    CU_ASSERT_EQUAL(countSlicesOver(slices, COUNT, 0.001f), 0);

    runFrameOf(100);
    for (int i = 0; i < 100; i++)
    {
        runFrameOf(1);
    }
    prayStatsGetHistory(slices, COUNT);
    // The slow frame is as wide as it took, and the fast ones after it don't push it out
    CU_ASSERT(countSlicesOver(slices, COUNT, 100) >= 9);
    CU_ASSERT(countSlicesOver(slices, COUNT, 100) <= 13);
    CU_ASSERT(slices[COUNT - 1].frameMs >= 1);
    int filled = countSlicesOver(slices, COUNT, 0.001f);
    CU_ASSERT(filled >= 19);
    for (int i = COUNT - filled; i < COUNT; i++)
    {
        CU_ASSERT(slices[i].frameMs > 0);
    }
    prayStatsSetWindow(PRAY_STATS_DEFAULT_WINDOW);
}

static void spikeFrame(int frame)
{
    prayStatsBegin("Spike");
    waitMs(frame == 0 ? 30 : 1);
    prayStatsEnd();
    prayStatsSet("Height", frame == 0 ? 100 : 1);
}

static void steadyFrame(int unused)
{
    spikeFrame(1);
}

static void windowTest(void)
{
    restart();
    runFrames(spikeFrame);
    runFrames(steadyFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetSections(sections), 1);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetValues(values), 1);
    CU_ASSERT(sections[0].slowestMs >= 30);
    CU_ASSERT(sections[0].averageMs < 15);
    CU_ASSERT_DOUBLE_EQUAL(values[0].highest, 100, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[0].average, 1, 0.001);

    prayStatsSetWindow(0);
    CU_ASSERT_DOUBLE_EQUAL(prayStatsGetWindow(), 0.5, 0.001);
    runFrames(steadyFrame);
    prayStatsGetSections(sections);
    prayStatsGetValues(values);
    CU_ASSERT(sections[0].slowestMs < 30);
    CU_ASSERT_DOUBLE_EQUAL(values[0].highest, 1, 0.001);

    prayStatsSetWindow(1000);
    CU_ASSERT_EQUAL(prayStatsGetWindow(), PRAY_STATS_MAX_WINDOW);
    prayStatsSetWindow(PRAY_STATS_DEFAULT_WINDOW);
}

static void valuesFrame(int frame)
{
    prayStatsAdd("Counter", 2);
    prayStatsAdd("Counter", 3);
    prayStatsSet("Below zero", -1);
    prayStatsSet("Below zero", -4);
    if (frame == 0)
    {
        prayStatsAdd("Rare counter", 1);
        prayStatsSet("Rare value", 7);
    }
}

static void valuesTest(void)
{
    restart();
    int frames = runFrames(valuesFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetValues(values), 4);
    CU_ASSERT_STRING_EQUAL(values[0].name, "Counter");
    CU_ASSERT_DOUBLE_EQUAL(values[0].average, 5, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[1].average, -4, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[1].highest, -4, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[2].average, 1.0 / frames, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[2].highest, 1, 0.001);
    CU_ASSERT_DOUBLE_EQUAL(values[3].average, 7, 0.001);
}

static void disabledTest(void)
{
    restart();
    prayStatsSetEnabled(false);
    prayStatsFrameBegin();
    CU_ASSERT_FALSE(prayStatsIsCollecting());
    nestedFrame(0);
    // Only from the next frame on, so that sections can't begin without an end
    prayStatsSetEnabled(true);
    CU_ASSERT(prayStatsIsEnabled());
    CU_ASSERT_FALSE(prayStatsIsCollecting());
    prayStatsEnd();
    prayStatsFrameEnd();
    prayStatsFrameBegin();
    CU_ASSERT(prayStatsIsCollecting());
    prayStatsFrameEnd();
}

static void unbalancedFrame(int unused)
{
    prayStatsEnd();
    prayStatsBegin("Left open");
    prayStatsBegin("Also left open");
}

static void unbalancedTest(void)
{
    restart();
    runFrames(unbalancedFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetSections(sections), 2);
    checkSection(0, "Left open", 0, 1);
    checkSection(1, "Also left open", 1, 1);
}

static void overflowingFrame(int unused)
{
    char name[100];
    for (int i = 0; i < PRAY_STATS_MAX_SECTIONS * 2; i++)
    {
        snprintf(name, sizeof(name), "%d", i);
        prayStatsBegin(name);
        prayStatsBegin("Inside");
        prayStatsEnd();
        prayStatsEnd();
        prayStatsAdd(name, 1);
    }
    for (int i = 0; i < 100; i++)
    {
        prayStatsBegin("0");
    }
    for (int i = 0; i < 100; i++)
    {
        prayStatsEnd();
    }
}

static void overflowTest(void)
{
    restart();
    runFrames(overflowingFrame);
    CU_ASSERT_EQUAL(prayStatsGetSections(sections), PRAY_STATS_MAX_SECTIONS);
    CU_ASSERT_EQUAL(prayStatsGetValues(values), PRAY_STATS_MAX_VALUES);
}

static void longNamesFrame(int unused)
{
    prayStatsBegin("This name is a lot longer than what there is room for in a section");
    prayStatsEnd();
}

static void longNamesTest(void)
{
    restart();
    runFrames(longNamesFrame);
    CU_ASSERT_EQUAL(prayStatsGetSections(sections), 1);
}

static int beginFakeTiming(int sectionId)
{
    return sectionId + 10;
}

static void endFakeTiming(int timing)
{
    prayStatsAddGpuTime(timing - 10, 1.5);
}

static void gpuFrame(int unused)
{
    prayStatsBegin("Update");
    prayStatsEnd();
    prayStatsBeginGpu("Draw");
    prayStatsEnd();
    prayStatsBeginGpu("Draw");
    prayStatsEnd();
    prayStatsAddGpuTime(PRAY_STATS_NONE, 100);
}

static void gpuTest(void)
{
    restart();
    prayStatsSetGpuTimer((PrayStatsGpuTimer){beginFakeTiming, endFakeTiming});
    runFrames(gpuFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetSections(sections), 2);
    CU_ASSERT_FALSE(sections[0].hasGpuTime);
    CU_ASSERT(sections[1].hasGpuTime);
    CU_ASSERT_DOUBLE_EQUAL(sections[1].gpuMs, 3, 0.001);

    prayStatsSetGpuTimer((PrayStatsGpuTimer){0});
    restart();
    runFrames(gpuFrame);
    CU_ASSERT_EQUAL_FATAL(prayStatsGetSections(sections), 2);
    CU_ASSERT_FALSE(sections[1].hasGpuTime);
}

void registerPrayStatsTests(void)
{
    CU_pSuite suite = CU_add_suite("Pray Stats Tests", NULL, NULL);
    CU_add_test(suite, "Sections", sectionsTest);
    CU_add_test(suite, "Unused sections", unusedSectionsTest);
    CU_add_test(suite, "Frame", frameTest);
    CU_add_test(suite, "Processing time", processingTest);
    CU_add_test(suite, "History", historyTest);
    CU_add_test(suite, "Window", windowTest);
    CU_add_test(suite, "Values", valuesTest);
    CU_add_test(suite, "Disabled", disabledTest);
    CU_add_test(suite, "Unbalanced sections", unbalancedTest);
    CU_add_test(suite, "Overflow", overflowTest);
    CU_add_test(suite, "Long names", longNamesTest);
    CU_add_test(suite, "GPU time", gpuTest);
}
