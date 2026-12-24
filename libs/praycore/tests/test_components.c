
#include "test_components.h"
#include "common_type.h"
#include "common_types.h"
#include "pray_component.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <CUnit/TestRun.h>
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
    world->world = nullptr;
    world->worldSize = 0;
}

void registerTestComponents()
{
    prayComponentInit();

    registerComponent(PlayerComponent, initPlayer, nullptr);
    registerComponent(TransformComponent, nullptr, nullptr);
    registerComponent(HealthComponent, nullptr, nullptr);
    registerComponent(WorldComponent, initWorld, deinitWorld);
    registerComponent(EnemyComponent, nullptr, nullptr);
}

void registerComponentTest()
{
    rc_t rc = registerComponent(PlayerComponent, initPlayer, nullptr);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(PlayerComponent, initPlayer, nullptr);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    rc = registerComponent(TransformComponent, nullptr, nullptr);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(HealthComponent, nullptr, nullptr);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(WorldComponent, initWorld, deinitWorld);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = registerComponent(EnemyComponent, nullptr, nullptr);
    CU_ASSERT_EQUAL(rc, RC_OK);

    // Ids that didn't come from REGISTER_TYPE are rejected
    rc = prayComponentRegister(TYPE_ID_INVALID, 4, nullptr, nullptr);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);
    rc = prayComponentRegister(typeGetCount() + 1, 4, nullptr, nullptr);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    ComponentInitializer ci = {};
    rc = prayComponentGetInitializer(TYPE_ID_INVALID, &ci);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);
    rc = prayComponentGetInitializer(typeGetCount() + 1, &ci);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);

    rc = prayComponentGetInitializer(typeid(PlayerComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(ci.id, typeid(PlayerComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL(ci.initialize);
    CU_ASSERT_PTR_EQUAL(ci.initialize, initPlayer);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(typeid(TransformComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(ci.id, typeid(TransformComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(TransformComponent));
    CU_ASSERT_PTR_NULL(ci.initialize);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(typeid(HealthComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(ci.id, typeid(HealthComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(HealthComponent));
    CU_ASSERT_PTR_NULL(ci.initialize);
    CU_ASSERT_PTR_NULL(ci.deinitialize);

    rc = prayComponentGetInitializer(typeid(WorldComponent), &ci);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(ci.id, typeid(WorldComponent));
    CU_ASSERT_EQUAL(ci.size, sizeof(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL(ci.initialize);
    CU_ASSERT_PTR_EQUAL(ci.initialize, initWorld);
    CU_ASSERT_PTR_NOT_NULL(ci.deinitialize);
    CU_ASSERT_PTR_EQUAL(ci.deinitialize, deinitWorld);

    prayComponentDestroy();

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void initDeinitComponents()
{
    registerTestComponents();

    ComponentInitializer componentInitializer = {0};
    rc_t rc = prayComponentGetInitializer(typeid(PlayerComponent), &componentInitializer);
    CU_ASSERT_EQUAL_FATAL(rc, RC_OK);

    PlayerComponent *playerComponent = tmemcalloc(1, componentInitializer.size);
    CU_ASSERT_PTR_NOT_NULL_FATAL(componentInitializer.initialize);

    componentInitializer.initialize(playerComponent);

    CU_ASSERT_STRING_EQUAL(playerComponent->playerName, "Deckard");
    CU_ASSERT_STRING_EQUAL(playerComponent->origin, "Los Angeles");
    CU_ASSERT_EQUAL(playerComponent->playerAge, 45);

    tmemfree(playerComponent);

    rc = prayComponentGetInitializer(typeid(WorldComponent), &componentInitializer);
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

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static int initTests()
{
    REGISTER_TYPE(PlayerComponent);
    REGISTER_TYPE(TransformComponent);
    REGISTER_TYPE(HealthComponent);
    REGISTER_TYPE(WorldComponent);
    REGISTER_TYPE(EnemyComponent);

    return 0;
}

void registerComponentsTests()
{
    CU_pSuite suite = CU_add_suite("Pray Components Test", initTests, nullptr);
    CU_add_test(suite, "Register Components", registerComponentTest);
    CU_add_test(suite, "Init/Deinit Components", initDeinitComponents);
}
