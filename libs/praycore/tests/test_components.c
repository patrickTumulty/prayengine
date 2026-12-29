
#include "test_components.h"
#include "common_type.h"
#include "common_types.h"
#include "pray_component.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <CUnit/TestRun.h>
#include <stdint.h>
#include <stdio.h>

DEFINE_TYPE(PlayerComponent);
DEFINE_TYPE(TransformComponent);
DEFINE_TYPE(HealthComponent);
DEFINE_TYPE(WorldComponent);
DEFINE_TYPE(EnemyComponent);

void initPlayer(void *ptr)
{
    PlayerComponent *player = ptr;
    snprintf(player->playerName, sizeof(player->playerName), "Deckard");
    snprintf(player->origin, sizeof(player->origin), "Los Angeles");
    player->playerAge = 45;
}

void initWorld(void *ptr)
{
    WorldComponent *world = ptr;
    world->world = tmemcalloc(1, 100);
    for (int i = 0; i < 100; i++)
    {
        world->world[i] = i;
    }
    world->worldSize = 100;
}

void deinitWorld(void *ptr)
{
    WorldComponent *world = ptr;
    tmemfree(world->world);
    world->world = NULL;
    world->worldSize = 0;
}

void registerTestComponents(void)
{
    prayComponentInit();

    registerComponent(PlayerComponent, initPlayer, NULL);
    registerComponent(TransformComponent, NULL, NULL);
    registerComponent(HealthComponent, NULL, NULL);
    registerComponent(WorldComponent, initWorld, deinitWorld);
    registerComponent(EnemyComponent, NULL, NULL);
}

void registerComponentTest(void)
{
    rc_t rc = registerComponent(PlayerComponent, initPlayer, NULL);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(PlayerComponent, initPlayer, NULL);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    rc = registerComponent(TransformComponent, NULL, NULL);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(HealthComponent, NULL, NULL);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(WorldComponent, initWorld, deinitWorld);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(EnemyComponent, NULL, NULL);
    CU_ASSERT_EQUAL(rc, RC_OK);

    // The type id is a hash of the name
    type_t unnamed = {0};
    rc = prayComponentRegister(&unnamed, 4, NULL, NULL);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    // Two types with the same type id would be mixed up in saved data
    type_t collision = {.name = "Collision", .id = typeid(HealthComponent)};
    rc = prayComponentRegister(&collision, 4, NULL, NULL);
    CU_ASSERT_EQUAL(rc, RC_NOT_ALLOWED);
    CU_ASSERT_EQUAL(collision.runtimeId, RUNTIME_ID_INVALID);

    ComponentInitializer ci = {0};
    rc = prayComponentGetInitializer(&collision, &ci);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);
    rc = prayComponentGetInitializer(NULL, &ci);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);

    rc = prayComponentGetInitializer(type(PlayerComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_PTR_EQUAL(ci.type, type(PlayerComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL(ci.initialize);
    CU_ASSERT_PTR_EQUAL(ci.initialize, initPlayer);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(type(TransformComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_PTR_EQUAL(ci.type, type(TransformComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(TransformComponent));
    CU_ASSERT_PTR_NULL(ci.initialize);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(type(HealthComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_PTR_EQUAL(ci.type, type(HealthComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(HealthComponent));
    CU_ASSERT_PTR_NULL(ci.initialize);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(type(WorldComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_PTR_EQUAL(ci.type, type(WorldComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL(ci.initialize);
    CU_ASSERT_PTR_EQUAL(ci.initialize, initWorld);
    CU_ASSERT_PTR_NOT_NULL(ci.deinitialize);
    CU_ASSERT_PTR_EQUAL(ci.deinitialize, deinitWorld);

    prayComponentDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void initDeinitComponents(void)
{
    registerTestComponents();

    ComponentInitializer componentInitializer = {0};
    rc_t rc = prayComponentGetInitializer(type(PlayerComponent), &componentInitializer);
    CU_ASSERT_EQUAL_FATAL(rc, RC_OK);

    PlayerComponent *playerComponent = tmemcalloc(1, componentInitializer.size);
    CU_ASSERT_PTR_NOT_NULL_FATAL(componentInitializer.initialize);

    componentInitializer.initialize(playerComponent);

    CU_ASSERT_STRING_EQUAL(playerComponent->playerName, "Deckard");
    CU_ASSERT_STRING_EQUAL(playerComponent->origin, "Los Angeles");
    CU_ASSERT_EQUAL(playerComponent->playerAge, 45);

    tmemfree(playerComponent);

    rc = prayComponentGetInitializer(type(WorldComponent), &componentInitializer);
    CU_ASSERT_EQUAL_FATAL(rc, RC_OK);

    WorldComponent *worldComponent = tmemcalloc(1, componentInitializer.size);
    CU_ASSERT_PTR_NOT_NULL_FATAL(componentInitializer.initialize);
    CU_ASSERT_PTR_NOT_NULL_FATAL(componentInitializer.deinitialize);

    CU_ASSERT_PTR_NULL(worldComponent->world);
    CU_ASSERT_EQUAL(worldComponent->worldSize, 0);

    componentInitializer.initialize(worldComponent);

    CU_ASSERT_PTR_NOT_NULL(worldComponent->world);
    CU_ASSERT_EQUAL(worldComponent->worldSize, 100);

    componentInitializer.deinitialize(worldComponent);

    CU_ASSERT_PTR_NULL(worldComponent->world);
    CU_ASSERT_EQUAL(worldComponent->worldSize, 0);

    tmemfree(worldComponent);

    prayComponentDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void typeIdTest(void)
{
    registerComponent(PlayerComponent, NULL, NULL);
    registerComponent(HealthComponent, NULL, NULL);

    // Fixed values: if these change, existing save files stop working
    CU_ASSERT_EQUAL(typeid(PlayerComponent), 0xF95D258F);
    CU_ASSERT_EQUAL(typeid(HealthComponent), 0xBDD8D10A);

    // Runtime ids follow registration order. Type ids don't
    type_id savedID = typeid(HealthComponent);
    CU_ASSERT_EQUAL(type(PlayerComponent)->runtimeId, 1);
    CU_ASSERT_EQUAL(type(HealthComponent)->runtimeId, 2);
    CU_ASSERT_PTR_EQUAL(prayComponentFindByRuntimeId(2), type(HealthComponent));
    prayComponentDestroy();
    CU_ASSERT_EQUAL(type(HealthComponent)->runtimeId, RUNTIME_ID_INVALID);

    // As if the game was started again with a different registration order
    registerComponent(HealthComponent, NULL, NULL);
    registerComponent(PlayerComponent, NULL, NULL);
    CU_ASSERT_EQUAL(type(HealthComponent)->runtimeId, 1);
    CU_ASSERT_PTR_EQUAL(prayComponentFindByTypeId(savedID), type(HealthComponent));
    CU_ASSERT_PTR_NULL(prayComponentFindByTypeId(typeid(WorldComponent)));
    CU_ASSERT_PTR_NULL(prayComponentFindByRuntimeId(RUNTIME_ID_INVALID));
    prayComponentDestroy();
}

void registerComponentsTests(void)
{
    CU_pSuite suite = CU_add_suite("Pray Components Test", NULL, NULL);
    CU_add_test(suite, "Register Components", registerComponentTest);
    CU_add_test(suite, "Init/Deinit Components", initDeinitComponents);
    CU_add_test(suite, "Type Ids and Runtime Ids", typeIdTest);
}
