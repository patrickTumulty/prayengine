
#include "floating_object_system.h"
#include "components.h"
#include "pray_default_components.h"
#include "pray_entity_registry.h"
#include "pray_system.h"
#include "raylib.h"
#include <math.h>

static void update()
{
    LList entities;
    prayEntityLookupAll(&entities, typeid(FloatingObject), nullptr);
    double t = GetTime();
    LNode *node = nullptr;
    LListForEach(&entities, node)
    {
        Entity *entity = LListGetEntry(node, Entity);
        auto fo = getComponent(entity, FloatingObject);
        auto transform = getComponent(entity, Transform2D);
        transform->position.y += sin(2 * PI * fo->frequency * t + fo->phase) * fo->amplitude;
    }
}

void registerFloatingObjectSystem(SystemsContext *sysCtx)
{
    System system = {
        .name = "Oscillate",
        .gameUpdate = update,
    };
    praySystemsRegister(sysCtx, system);
}
