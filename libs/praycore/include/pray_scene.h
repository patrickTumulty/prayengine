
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

constexpr int SCENE_DEFAULT_FIXED_RATE = 60;

typedef struct
{
    char name[25];
    SceneCallbacks callbacks;
    SceneMode mode;
    int fixedRate;
    SystemsContext systemsContext;
} Scene;

Scene *praySceneNew(char *name, SceneCallbacks callbacks);
void praySceneSetMode(Scene *scene, SceneMode mode); // SCENE_2D unless it is set
// How many times per second fixedUpdate runs. SCENE_DEFAULT_FIXED_RATE unless it is set.
void praySceneSetFixedRate(Scene *scene, int stepsPerSecond);
void praySceneFree(Scene *scene);

#endif // PRAY_SCENE_H
