
#include "components.h"
#include "floating_object_system.h"
#include "pray_camera.h"
#include "pray_default_components.h"
#include "pray_default_systems.h"
#include "pray_engine.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_scene.h"
#include "pray_system.h"
#include "raylib.h"

static void createShape(float x, float y, float phase)
{
    Entity *entity = prayEntityNew(typeid(Transform2D), typeid(Shape2D), typeid(FloatingObject), nullptr);

    Shape2D *shape = prayEntityGetComponent(entity, typeid(Shape2D));
    shape->shapeType = SHAPE_TYPE_CIRCLE;
    shape->circle.radius = 20;
    shape->color = RED;

    Transform2D *transform = prayEntityGetComponent(entity, typeid(Transform2D));
    transform->position.x = x;
    transform->position.y = y;

    FloatingObject *fobj = prayEntityGetComponent(entity, typeid(FloatingObject));
    fobj->amplitude = 10.0f;
    fobj->frequency = 1;
    fobj->phase = phase;

    prayEntityRegister(entity);
}

void mainSceneInit(SystemsContext *sysCtx, void *params)
{
    int x = 100;
    int y = 500;
    float phase = 0;
    float phaseInc = PI / 6.0;
    for (int i = 0; i < 2; i++)
    {
        createShape(x, y, phase);
        phase += phaseInc;
        x += 40;
    }

    // registerFloatingObjectSystem(sysCtx);
    prayRegisterShape2DSystem(sysCtx);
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
    registerComponents();

    SceneCallbacks sceneCallbacks = {
        .init = mainSceneInit,
        .start = mainSceneStart,
        .stop = mainSceneStop,
        .destroy = mainSceneDestroy,
    };

    Camera2D *camera = prayGetCamera();
    // camera->target.x = 0;
    // camera->target.y = 0;
    camera->zoom = 1.0;

    Scene *scene = praySceneNew("Main", sceneCallbacks);

    prayEngineInit("Floating Shapes");

    prayEngineLoadScene(scene, nullptr);

    prayEngineRun();

    prayEngineDestroy();

    return 0;
}
