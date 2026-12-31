#ifndef PRAY_REVERSED_DEPTH_H
#define PRAY_REVERSED_DEPTH_H

#include "raylib.h"
#include <stdbool.h>

/*
 * What SCENE_DEPTH_REVERSED in pray_scene.h uses. The depth goes from 1 at the near plane to 0 at infinity, and is
 * stored as a float. Together, these keep surfaces apart that are close to each other but far from the camera, which
 * would flicker with standard depth. There is no far plane.
 *
 * It needs OpenGL 4.5 or GL_ARB_clip_control, which macOS doesn't have.
 */

// After prayEngineInit. False if scenes fall back to standard depth, for shaders that have to know.
bool prayReversedDepthIsSupported(void);

// Turns a projection of raylib into one with reversed depth. A perspective one also loses its far plane.
Matrix prayReversedDepthProjection(Matrix projection);

// The engine calls these
void prayReversedDepthInit(void);             // After prayFrameTargetInit
void prayReversedDepthBegin(Camera3D camera); // Instead of BeginMode3D
void prayReversedDepthEnd(void);

#endif // PRAY_REVERSED_DEPTH_H
