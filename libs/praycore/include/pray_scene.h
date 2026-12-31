
#ifndef PRAY_SCENE_H
#define PRAY_SCENE_H

#include "pray_system.h"

typedef void (*InitSceneCallback)(SystemsContext *systemsContext, void *params);
typedef void (*SceneCallback)(SystemsContext *systemsContext);

typedef struct
{
    InitSceneCallback init;
    SceneCallback start;
    SceneCallback stop;
    SceneCallback destroy;
} SceneCallbacks;

// Which camera the world space pass is drawn with
typedef enum
{
    SCENE_2D, // prayGetCamera
    SCENE_3D, // prayGetCamera3D
} SceneMode;

// How the world space pass of a 3D scene tells what is in front
typedef enum
{
    SCENE_DEPTH_STANDARD,
    /*
     * For large worlds, where distant surfaces would flicker. It has no far plane. Shaders don't have to know, unless
     * they write gl_FragDepth: the near plane is 1 and infinity is 0. Falls back to standard depth on systems without
     * it, see prayReversedDepthIsSupported. The same limits as for prayEngineSetAntialiasing apply.
     */
    SCENE_DEPTH_REVERSED,
} SceneDepthMode;

#define SCENE_DEFAULT_FIXED_RATE 60

typedef struct
{
    char name[25];
    SceneCallbacks callbacks;
    SceneMode mode;
    SceneDepthMode depthMode;
    int fixedRate;
    SystemsContext systemsContext;
} Scene;

Scene *praySceneNew(char *name, SceneCallbacks callbacks);
void praySceneSetMode(Scene *scene, SceneMode mode);           // SCENE_2D unless it is set
void praySceneSetDepthMode(Scene *scene, SceneDepthMode mode); // SCENE_DEPTH_STANDARD unless it is set
// How many times per second fixedUpdate runs. SCENE_DEFAULT_FIXED_RATE unless it is set.
void praySceneSetFixedRate(Scene *scene, int stepsPerSecond);
void praySceneFree(Scene *scene);

#endif // PRAY_SCENE_H
