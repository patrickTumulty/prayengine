
#include "oscillate_system.h"
#include "pray_entity_registry.h"
#include "pray_system.h"

static void update()
{
    LList entities;
    prayEntityLookupAll(&entities, C(typeid(Shape2D)), 1);
}

void registerOscillateSystem(SystemsContext *sysCtx)
{
    System system = {
        .name = "Oscillate",
        .gameUpdate = update,
    };
    praySystemsRegister(sysCtx, system);
}
