
#ifndef PRAY_ENGINE_H
#define PRAY_ENGINE_H

#include "pray_plugin.h"
#include "pray_scene.h"

void prayEngineLoadScene(Scene *scene, void *sceneParams);
void prayEngineRun(void);
void prayEngineStop(void);
void prayEngineInit(char *windowTitle);
void prayEngineInitWithSize(char *windowTitle, int width, int height);
/*
 * Smooth edges in all scenes, with this many samples for each pixel. 4 is common, and 0 turns it off. Call after
 * prayEngineInit and before any scene runs. It is a lot faster than FLAG_MSAA_4X_HINT of raylib at high resolutions, so
 * leave that out.
 *
 * Frames are then drawn into a buffer that replaces what is in the window at the end. So renderPrepare can't draw to
 * the window, and BeginTextureMode only works in renderPrepare and in updates.
 */
void prayEngineSetAntialiasing(int samples);
// For all scenes, see pray_plugin.h. Call after prayEngineInit and before prayEngineRun.
rc_t prayEngineRegisterPlugin(PrayPlugin plugin);
void prayEngineDestroy(void);

#endif // PRAY_ENGINE_H
