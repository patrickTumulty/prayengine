
#ifndef PRAY_GPU_STATS_H
#define PRAY_GPU_STATS_H

/*
 * Measures GPU times for prayStatsBeginGpu, and counts draw calls and
 * triangles. The engine calls these.
 *
 * GPU times need desktop OpenGL with timestamps, which macOS doesn't have.
 * Without them, everything else still works.
 */

void prayGpuStatsInit();    // After InitWindow
void prayGpuStatsDestroy(); // Before CloseWindow
void prayGpuStatsFrameBegin();
void prayGpuStatsFrameEnd();

// Draw calls between these aren't counted
void prayGpuStatsPauseCounting();
void prayGpuStatsResumeCounting();

#endif // PRAY_GPU_STATS_H
