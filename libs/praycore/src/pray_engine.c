
#include "pray_engine.h"
#include "logging_facade.h"
#include "pray_camera.h"
#include "pray_component.h"
#include "pray_entity_registry.h"
#include "pray_frame_target.h"
#include "pray_globals.h"
#include "pray_gpu_stats.h"
#include "pray_input.h"
#include "pray_plugins.h"
#include "pray_reversed_depth.h"
#include "pray_scene.h"
#include "pray_system.h"
#include "pray_time.h"
#include "praystats.h"
#include "raylib.h"
#include "tmem.h"
#include <inttypes.h>
#include <stdio.h>

#define BACKGROUND DARKGRAY

typedef struct
{
    Scene *currentScene;
    void *sceneParams;
    Scene *nextScene;
    bool sceneLoopRunning;
    bool engineLoopRunning;
    bool engineStopRequested;
} PrayEngineContext;

static PrayEngineContext engineContext = {0};

void prayEngineLoadScene(Scene *scene, void *sceneParams)
{
    lfLogInfo("Loading scene %s : params %p", scene->name, sceneParams);
    engineContext.sceneLoopRunning = false;
    engineContext.nextScene = scene;
    engineContext.sceneParams = sceneParams;
}

static void updateEngineStats(void)
{
    prayStatsSet("Entities", prayEntityCount());
#ifdef TMEM_TRACK
    static u64 previousAllocations = 0;
    TMemStats memory = tMemGetStats();
    prayStatsSet("Memory (KB)", (double)memory.current / 1024);
    prayStatsSet("Allocations", (double)(memory.allocations - previousAllocations));
    previousAllocations = memory.allocations;
#endif
}

static void runWorldSpace(Scene *scene)
{
    praySystemsRunRenderUpdateWorldSpace(&scene->systemsContext);
    praySystemsRunRenderUpdateWorldSpace(prayPluginsSystems());
}

static bool hasReversedDepth(const Scene *scene)
{
    return scene->mode == SCENE_3D && scene->depthMode == SCENE_DEPTH_REVERSED && prayReversedDepthIsSupported();
}

static void drawWorldSpace3D(Scene *scene)
{
    Camera3D camera = *prayGetCamera3D();
    if (hasReversedDepth(scene))
    {
        prayReversedDepthBegin(camera);
        runWorldSpace(scene);
        prayReversedDepthEnd();
        return;
    }
    BeginMode3D(camera);
    runWorldSpace(scene);
    EndMode3D();
}

static void drawWorldSpace(Scene *scene)
{
    switch (scene->mode)
    {
    case SCENE_2D:
        BeginMode2D(*prayGetCamera());
        runWorldSpace(scene);
        EndMode2D();
        break;
    case SCENE_3D:
        drawWorldSpace3D(scene);
        break;
    }
}

static void runFixedUpdates(Scene *scene, bool isHeld)
{
    int steps = prayTimeAdvance(isHeld ? 0 : GetFrameTime());
    for (int i = 0; i < steps; i++)
    {
        praySystemsRunFixedUpdate(&scene->systemsContext);
        praySystemsRunFixedUpdate(prayPluginsSystems());
    }
}

// Plugins go first, so that they can take input from the scene
static void runUpdates(Scene *scene)
{
    prayStatsBegin("Update");
    prayInputUpdate();
    praySystemsRunGameUpdate(prayPluginsSystems());
    bool isHeld = prayPluginsHoldScene();
    if (!isHeld)
    {
        praySystemsRunGameUpdate(&scene->systemsContext);
    }
    prayStatsEnd();

    prayStatsBegin("Fixed update");
    runFixedUpdates(scene, isHeld);
    prayStatsEnd();

    prayStatsBegin("Late update");
    if (!isHeld)
    {
        praySystemsRunLateUpdate(&scene->systemsContext);
    }
    praySystemsRunLateUpdate(prayPluginsSystems());
    prayStatsEnd();
}

static void runFrame(Scene *scene)
{
    prayStatsFrameBegin();
    prayGpuStatsFrameBegin();

    runUpdates(scene);

    BeginDrawing();

    ClearBackground(BACKGROUND);

    prayStatsBeginGpu("Prepare drawing");
    praySystemsRunRenderPrepare(&scene->systemsContext);
    praySystemsRunRenderPrepare(prayPluginsSystems());
    prayStatsEnd();

    bool usesTarget = prayFrameTargetIsSupported() && (prayFrameTargetGetSamples() > 0 || hasReversedDepth(scene));
    if (usesTarget)
    {
        prayFrameTargetBegin(BACKGROUND);
    }

    prayStatsBeginGpu("Draw world");
    drawWorldSpace(scene);
    prayStatsEnd();

    if (prayPluginsHavePostProcess())
    {
        prayStatsBeginGpu("Post process");
        prayPluginsRunPostProcess();
        prayStatsEnd();
    }

    prayStatsBeginGpu("Draw screen");
    praySystemsRunRenderUpdateScreenSpace(&scene->systemsContext);
    praySystemsRunRenderUpdateScreenSpace(prayPluginsSystems());
    prayStatsEnd();

    if (usesTarget)
    {
        prayStatsBeginGpu("Copy to window");
        prayFrameTargetEnd();
        prayStatsEnd();
    }

    prayStatsBegin(PRAY_STATS_PRESENT);
    EndDrawing();
    prayStatsEnd();

    prayEntityFreeDestroyed();

    updateEngineStats();
    prayGpuStatsFrameEnd();
    prayStatsFrameEnd();
}

static void prayEngineRunScene(Scene *scene)
{
    if (scene == NULL)
    {
        return;
    }

    lfLogInfo("*** Starting scene %s", scene->name);

    engineContext.sceneLoopRunning = true;
    prayTimeStart(scene->fixedRate);

    scene->callbacks.init(&scene->systemsContext, engineContext.sceneParams);

    scene->callbacks.start(&scene->systemsContext);

    praySystemsRunInit(&scene->systemsContext);

    praySystemsRunStart(&scene->systemsContext);

    prayPluginsEnterScene(scene);

    while (engineContext.sceneLoopRunning && !WindowShouldClose())
    {
        runFrame(scene);
    }

    prayPluginsLeaveScene();

    praySystemsRunStop(&scene->systemsContext);

    praySystemsRunDestroy(&scene->systemsContext);

    scene->callbacks.stop(&scene->systemsContext);

    scene->callbacks.destroy(&scene->systemsContext);

    // The init callback registers the systems again if the scene is reloaded
    praySystemsContextClear(&scene->systemsContext);

    prayEntityDestroyAll();
    prayEntityFreeDestroyed();

    lfLogInfo("*** Exiting scene %s", scene->name);
}

void prayEngineRun(void)
{
    lfLogInfo("** Pray Engine Starting");

    engineContext.engineLoopRunning = true;
    prayPluginsInit();

    while (engineContext.engineLoopRunning && !WindowShouldClose())
    {
        prayEngineRunScene(engineContext.currentScene);

        if (engineContext.nextScene != NULL)
        {
            lfLogInfo("Changing to next scene");
            engineContext.currentScene = engineContext.nextScene;
            engineContext.nextScene = NULL;
        }
    }

    prayPluginsDestroy();
    prayFrameTargetDestroy();
    prayGpuStatsDestroy();
    CloseWindow();

    lfLogInfo("** Pray Engine Stopped");
}

void prayEngineStop(void)
{
    engineContext.engineStopRequested = true;
    engineContext.engineLoopRunning = false;
    engineContext.sceneLoopRunning = false;
}

void prayEngineInit(char *windowTitle)
{
    prayEngineInitWithSize(windowTitle, SCREEN_WIDTH, SCREEN_HEIGHT);
}

void prayEngineInitWithSize(char *windowTitle, int width, int height)
{
    prayEntityRegistryInit();

    InitWindow(width, height, windowTitle);
    prayGpuStatsInit();
    prayFrameTargetInit();
    prayReversedDepthInit();

    u32 flags = FLAG_WINDOW_RESIZABLE;
    // flags |= FLAG_WINDOW_MAXIMIZED;
    SetWindowState(flags);
    SetWindowMinSize(width, height);
    // SetExitKey(KEY_NULL);

    SetTargetFPS(60);
}

void prayEngineSetAntialiasing(int samples)
{
    prayFrameTargetSetSamples(samples);
}

rc_t prayEngineRegisterPlugin(PrayPlugin plugin)
{
    return prayPluginsAdd(plugin);
}

void prayEngineDestroy(void)
{
    prayEntityRegistryDestroy();
    prayComponentDestroy(); // Entities need their component deinitializers, so this goes last
}
