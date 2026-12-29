
#ifndef PRAY_GPU_STATS_H
#define PRAY_GPU_STATS_H

/*
 * Measures GPU times for prayStatsBeginGpu, and counts draw calls and
 * triangles. The engine calls these.
 *
 * GPU times need desktop OpenGL with timestamps, which macOS doesn't have.
 * Without them, everything else still works.
 */

void prayGpuStatsInit(void);    // After InitWindow
void prayGpuStatsDestroy(void); // Before CloseWindow
void prayGpuStatsFrameBegin(void);
void prayGpuStatsFrameEnd(void);

// Draw calls between these aren't counted
void prayGpuStatsPauseCounting(void);
void prayGpuStatsResumeCounting(void);

#endif // PRAY_GPU_STATS_H
