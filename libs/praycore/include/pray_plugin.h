#ifndef PRAY_PLUGIN_H
#define PRAY_PLUGIN_H

#include "pray_input.h"
#include "pray_scene.h"

/*
 * Something that works across scenes without them knowing about it, such as effects over the picture, a console, or a
 * panel to change values with:
 *
 * static PrayAction actions[] = {{"console", {PRAY_KEY(KEY_GRAVE)}}};
 *
 * prayEngineRegisterPlugin((PrayPlugin){
 *     .system = {.name = "Console", .gameUpdate = update, .renderUpdateScreenSpace = draw},
 *     .input = {"Console", actions, 1},
 *     .holdsScene = isOpen,
 * });
 *
 * Plugins get their updates before the scene, so they see input first, and they draw after it, so they are on top.
 * Among them, it is the order in which they were registered. What only one scene needs is a System of that scene
 * instead.
 */
typedef struct
{
    /*
     * The same callbacks as in a scene, and all of them can be left out. But init runs only once, before the first
     * scene, and destroy after the last one, while the window still exists. start and stop run with every scene.
     */
    System system;
    // Registered from init to destroy, and active in the scenes that the plugin is in. In PRAY_INPUT_PLUGIN, unless the
    // layer is a higher one.
    PrayInputMap input;
    // Whether the plugin is in a scene, asked once when that begins. NULL is all of them.
    bool (*isWanted)(const Scene *scene);
    // Between the world and the screen space, with the size of the window and no camera. For shaders over the finished
    // world, see pray_full_screen.h.
    Callback renderPostProcess;
    // Asked in every frame, after the updates of the plugins. While it is true, the scene gets no updates and its time
    // stands still, but it is still drawn. NULL is never.
    bool (*holdsScene)(void);
} PrayPlugin;

#endif // PRAY_PLUGIN_H
