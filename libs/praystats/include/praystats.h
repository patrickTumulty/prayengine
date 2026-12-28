
#ifndef PRAYSTATS_H
#define PRAYSTATS_H

#include "common_types.h"

/*
 * Collects how long things take and how often they happen.
 *
 * The engine times its phases and every system by itself. Apps can add their
 * own sections and values, from anywhere in a system's callbacks:
 *
 * prayStatsBegin("Pathfinding");
 * findPaths();
 * prayStatsEnd();
 *
 * prayStatsAdd("Paths found", 1);          // Counts up during a frame
 * prayStatsSet("Enemies alive", enemies);  // The last one in a frame counts
 *
 * Sections can be nested. Every prayStatsBegin needs a prayStatsEnd, also when
 * returning early. For drawing, prayStatsBeginGpu also measures how long the
 * GPU takes. The engine does that for the render callbacks of every system.
 *
 * It is off until prayStatsSetEnabled(true), and then all of these functions
 * only check a flag. They also do nothing outside of a frame, such as while a
 * scene loads. Only use them on the main thread.
 *
 * To show the results on screen, see pray_stats_overlay.h.
 */

constexpr int PRAY_STATS_NAME_LENGTH = 50;     // Longer names are cut off
constexpr int PRAY_STATS_MAX_SECTIONS = 128;   // Any more are ignored
constexpr int PRAY_STATS_MAX_VALUES = 64;      // Any more are ignored
constexpr float PRAY_STATS_DEFAULT_WINDOW = 5; // Seconds
constexpr int PRAY_STATS_MAX_WINDOW = 30;      // Seconds. Shorter at more than 1000 frames per second
constexpr int PRAY_STATS_NONE = -1;

void prayStatsBegin(const char *name);
void prayStatsBeginGpu(const char *name); // Needs the same prayStatsEnd
void prayStatsEnd();
void prayStatsAdd(const char *name, double amount);
void prayStatsSet(const char *name, double value);

// Takes effect at the start of the next frame. Turning it off forgets the results.
void prayStatsSetEnabled(bool isEnabled);
bool prayStatsIsEnabled();

// How far back the history goes. Earlier frames are kept, so making it longer shows them right away.
void prayStatsSetWindow(float seconds);
float prayStatsGetWindow();

/*
 * Results. They are updated about every half second, so that they can be read
 * while they change. Averages are of that half second, and the slowest and
 * highest ones are of the whole window. Sections and values that weren't used in
 * the last half second are left out.
 */

typedef struct
{
    float fps;
    float averageMs;
    float slowestMs;
    float percentile99Ms; // Of the window. 99 of 100 frames were at least this fast
    // How long the CPU works on a frame. The times above also include PRAY_STATS_PRESENT.
    float processingMs;
    float slowestProcessingMs;
} PrayStatsFrame;

typedef struct
{
    const char *name;
    int depth;       // How many sections it is inside of
    float averageMs; // Per frame
    float slowestMs; // The most in one frame
    float callsPerFrame;
    bool hasGpuTime;
    float gpuMs; // Per frame
} PrayStatsSection;

typedef struct
{
    const char *name;
    double average; // Per frame
    double highest;
} PrayStatsValue;

PrayStatsFrame prayStatsGetFrame();

// The slowest frame in a part of the window. A frame that is longer than that is in all of the parts that it covers.
typedef struct
{
    float frameMs; // 0 when there were no frames yet
    float processingMs;
} PrayStatsSlice;

// Divides the window into equal parts, for a graph. Oldest first.
void prayStatsGetHistory(PrayStatsSlice slices[], int count);

// Sections come right after the one that they are inside of
int prayStatsGetSections(PrayStatsSection sections[PRAY_STATS_MAX_SECTIONS]);
int prayStatsGetValues(PrayStatsValue values[PRAY_STATS_MAX_VALUES]);

// The section that the engine waits for the next frame in. The rest is actual work.
#define PRAY_STATS_PRESENT "Present and wait"

/*
 * For the engine. Apps that don't use prayEngineRun can call the first two
 * around each frame.
 */

void prayStatsFrameBegin();
void prayStatsFrameEnd();
bool prayStatsIsCollecting(); // Whether this frame is measured

/*
 * Measures the GPU for prayStatsBeginGpu. What begin returns is passed to end.
 * Results come a few frames later, so they are added to the section by its id.
 */
typedef struct
{
    int (*begin)(int sectionId);
    void (*end)(int timing);
} PrayStatsGpuTimer;

void prayStatsSetGpuTimer(PrayStatsGpuTimer timer); // Zeroed to remove it
void prayStatsAddGpuTime(int sectionId, double milliseconds);

#endif // PRAYSTATS_H
