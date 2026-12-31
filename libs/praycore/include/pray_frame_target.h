#ifndef PRAY_FRAME_TARGET_H
#define PRAY_FRAME_TARGET_H

#include "raylib.h"
#include <stdbool.h>

/*
 * A buffer that a frame is drawn into, instead of right into the window. It can be smoothed without the cost of a
 * smoothed window, which copies every sample of every pixel, and it has float depth, which a window can't have.
 *
 * The engine calls these. See prayEngineSetAntialiasing and SCENE_DEPTH_REVERSED for what games use.
 */

void prayFrameTargetInit(void);    // After InitWindow
void prayFrameTargetDestroy(void); // Before CloseWindow

void prayFrameTargetSetSamples(int samples);
int prayFrameTargetGetSamples(void);
bool prayFrameTargetIsSupported(void);

void prayFrameTargetBegin(Color background);
void prayFrameTargetEnd(void); // Copies it to the window

#endif // PRAY_FRAME_TARGET_H
