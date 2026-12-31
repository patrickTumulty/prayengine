
#include "pray_scene.h"
#include "pray_system.h"
#include "tmem.h"
#include <stdio.h>

static void initSceneNoOpCallback(SystemsContext *context, void *params)
{
    // No op
}

static void sceneNoOpCallback(SystemsContext *context)
{
    // No op
}

#define SET_IF_NULL(VAR, DEFAULT)                                                                                      \
    if ((VAR) == NULL)                                                                                                 \
    {                                                                                                                  \
        (VAR) = (DEFAULT);                                                                                             \
    }

Scene *praySceneNew(char *name, SceneCallbacks callbacks)
{
    Scene *scene = tmemcalloc(1, sizeof(Scene));
    scene->callbacks = callbacks;
    scene->fixedRate = SCENE_DEFAULT_FIXED_RATE;
    SET_IF_NULL(scene->callbacks.init, initSceneNoOpCallback);
    SET_IF_NULL(scene->callbacks.start, sceneNoOpCallback);
    SET_IF_NULL(scene->callbacks.stop, sceneNoOpCallback);
    SET_IF_NULL(scene->callbacks.destroy, sceneNoOpCallback);
    praySystemsContextInit(&scene->systemsContext);
    snprintf(scene->name, sizeof(scene->name), "%s", name);
    return scene;
}

void praySceneSetMode(Scene *scene, SceneMode mode)
{
    scene->mode = mode;
}

void praySceneSetDepthMode(Scene *scene, SceneDepthMode mode)
{
    scene->depthMode = mode;
}

void praySceneSetFixedRate(Scene *scene, int stepsPerSecond)
{
    scene->fixedRate = stepsPerSecond > 0 ? stepsPerSecond : SCENE_DEFAULT_FIXED_RATE;
}

void praySceneFree(Scene *scene)
{
    praySystemsContextDestroy(&scene->systemsContext);
    tmemfree(scene);
}
