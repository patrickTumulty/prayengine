
#include "components.h"
#include "pray_default_components.h"
#include "pray_engine.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_scene.h"
#include "pray_system.h"
#include "raylib.h"

void mainSceneInit(SystemsContext *sysCtx, void *params)
{
    Entity *entity = prayEntityNew(typeid(Transform2D), typeid(Shape2D), nullptr);

    Shape2D *shape = prayEntityGetComponent(entity, typeid(Transform2D));
    shape->shapeType = SHAPE_TYPE_CIRCLE;
    shape->circle.radius = 20;
    shape->color = RED;

    Transform2D *transform = prayEntityGetComponent(entity, typeid(Transform2D));
    transform->position.x = 100;
    transform->position.y = 100;

    prayEntityRegister(entity);
}

void mainSceneStart(SystemsContext *sysCtx)
{
}

void mainSceneStop(SystemsContext *sysCtx)
{
}

void mainSceneDestroy(SystemsContext *sysCtx)
{
}

int main()
{
    SceneCallbacks sceneCallbacks = {
        .init = mainSceneInit,
        .start = mainSceneStart,
        .stop = mainSceneStop,
        .destroy = mainSceneDestroy,
    };

    Scene *scene = praySceneNew("Main", sceneCallbacks);

    prayEngineInit("Floating Shapes");

    registerComponents();

    prayEngineLoadScene(scene, nullptr);

    prayEngineRun();

    prayEngineDestroy();

    return 0;
}
