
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
constexpr int PRAY_STATS_HISTORY_LENGTH = 240; // Frames
constexpr int PRAY_STATS_NONE = -1;

void prayStatsBegin(const char *name);
void prayStatsBeginGpu(const char *name); // Needs the same prayStatsEnd
void prayStatsEnd();
void prayStatsAdd(const char *name, double amount);
void prayStatsSet(const char *name, double value);

// Takes effect at the start of the next frame. Turning it off forgets the results.
void prayStatsSetEnabled(bool isEnabled);
bool prayStatsIsEnabled();

/*
 * Results. They are summaries of about half a second, so that they can be read
 * while they change. Sections and values that weren't used in that time are
 * left out.
 */

typedef struct
{
    float fps;
    float averageMs;
    float slowestMs;      // Of the history
    float percentile99Ms; // Of the history. 99 of 100 frames were at least this fast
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

// Oldest first. Returns how many of the times were written.
int prayStatsGetFrameHistory(float milliseconds[PRAY_STATS_HISTORY_LENGTH]);
// The same frames, but only how long the CPU worked on them
int prayStatsGetProcessingHistory(float milliseconds[PRAY_STATS_HISTORY_LENGTH]);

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
