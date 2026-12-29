
#include "common_types.h"
#include "pray_component.h"
#include "pray_default_systems.h"
#include "pray_engine_tests.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_scene.h"
#include "pray_system.h"
#include "test_components.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define countEntities(...) countEntitiesWithTypes(PRAY_TYPES(__VA_ARGS__))

static int countEntitiesWithTypes(const type_t *const *types, u32 typesCount)
{
    int count = 0;
    EntityIterator iterator = prayEntityIteratorNew();
    while (prayEntityIteratorNext(&iterator, types, typesCount) != NULL)
    {
        count++;
    }
    return count;
}

void createEntityTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    u32 entityIDs[4];

    Entity *entity1 = prayEntityNew(type(PlayerComponent), type(TransformComponent), type(HealthComponent));
    entityIDs[0] = entity1->entityId;
    CU_ASSERT_EQUAL(entity1->componentCount, 3);

    Entity *entity2 = prayEntityNew(type(HealthComponent), type(TransformComponent));
    entityIDs[1] = entity2->entityId;
    CU_ASSERT_EQUAL(entity2->componentCount, 2);

    Entity *entity3 = prayEntityNew(type(TransformComponent));
    entityIDs[2] = entity3->entityId;
    CU_ASSERT_EQUAL(entity3->componentCount, 1);

    Entity *entity4 = prayEntityNew(type(WorldComponent), type(TransformComponent));
    entityIDs[3] = entity4->entityId;
    CU_ASSERT_EQUAL(entity4->componentCount, 2);

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (i == j)
            {
                continue;
            }
            CU_ASSERT_NOT_EQUAL(entityIDs[i], entityIDs[j]);
        }
    }

    PlayerComponent *playerComponent = prayEntityGetComponent(entity1, type(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerComponent);
    CU_ASSERT_STRING_EQUAL(playerComponent->playerName, "Deckard");
    CU_ASSERT_STRING_EQUAL(playerComponent->origin, "Los Angeles");
    CU_ASSERT_EQUAL(playerComponent->playerAge, 45);

    playerComponent = prayEntityGetComponent(entity2, type(PlayerComponent));
    CU_ASSERT_PTR_NULL_FATAL(playerComponent);
    TransformComponent *transformComponent = prayEntityGetComponent(entity2, type(TransformComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(transformComponent);
    playerComponent = prayEntityGetComponent(entity3, type(PlayerComponent));
    CU_ASSERT_PTR_NULL_FATAL(playerComponent);
    playerComponent = prayEntityGetComponent(entity4, type(PlayerComponent));
    CU_ASSERT_PTR_NULL_FATAL(playerComponent);

    entity1 = prayEntityFree(entity1);
    CU_ASSERT_PTR_NULL_FATAL(entity1);

    entity2 = prayEntityFree(entity2);
    CU_ASSERT_PTR_NULL_FATAL(entity2);

    entity3 = prayEntityFree(entity3);
    CU_ASSERT_PTR_NULL_FATAL(entity3);

    entity4 = prayEntityFree(entity4);
    CU_ASSERT_PTR_NULL_FATAL(entity4);

    prayComponentDestroy();
    prayEntityRegistryDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

#define LUKE_typeid(HealthComponent) 87
#define VADER_typeid(HealthComponent) 34

void entityRegistryTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *player = prayEntityNew(type(PlayerComponent), type(TransformComponent), type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(player);
    PlayerComponent *playerComponent = prayEntityGetComponent(player, type(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerComponent);
    snprintf(playerComponent->playerName, sizeof(playerComponent->playerName), "Luke Skywalker");
    snprintf(playerComponent->origin, sizeof(playerComponent->origin), "Tatooine");
    playerComponent->playerAge = 20;
    HealthComponent *playerHealth = prayEntityGetComponent(player, type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerHealth);
    playerHealth->currentHealth = LUKE_typeid(HealthComponent);

    rc_t rc = prayEntityRegister(player);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEntityRegister(player);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    Entity *enemy = prayEntityNew(type(EnemyComponent), type(TransformComponent), type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemy);
    EnemyComponent *enemyComponent = prayEntityGetComponent(enemy, type(EnemyComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemyComponent);
    snprintf(enemyComponent->enemyName, sizeof(enemyComponent->enemyName), "Darth Vader");
    snprintf(enemyComponent->origin, sizeof(enemyComponent->origin), "Tatooine");
    enemyComponent->enemyAge = 45;
    HealthComponent *enemyHealth = prayEntityGetComponent(enemy, type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemyHealth);
    enemyHealth->currentHealth = VADER_typeid(HealthComponent);

    rc = prayEntityRegister(enemy);
    CU_ASSERT_EQUAL(rc, RC_OK);

    CU_ASSERT_EQUAL_FATAL(countEntities(type(PlayerComponent), type(HealthComponent)), 1);

    Entity *playerEntity = prayEntityLookup(type(PlayerComponent), type(HealthComponent));
    PlayerComponent *p = prayEntityGetComponent(playerEntity, type(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(p);
    CU_ASSERT_STRING_EQUAL(p->playerName, "Luke Skywalker");
    CU_ASSERT_STRING_EQUAL(p->origin, "Tatooine");
    CU_ASSERT_EQUAL(p->playerAge, 20);
    HealthComponent *phealth = prayEntityGetComponent(playerEntity, type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(phealth);
    CU_ASSERT_EQUAL(phealth->currentHealth, LUKE_typeid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(prayEntityGetComponent(playerEntity, type(TransformComponent)));

    CU_ASSERT_EQUAL_FATAL(countEntities(type(EnemyComponent), type(HealthComponent)), 1);

    Entity *enemyEntity = prayEntityLookup(type(EnemyComponent), type(HealthComponent));
    EnemyComponent *e = prayEntityGetComponent(enemyEntity, type(EnemyComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(e);
    CU_ASSERT_STRING_EQUAL(e->enemyName, "Darth Vader");
    CU_ASSERT_STRING_EQUAL(e->origin, "Tatooine");
    CU_ASSERT_EQUAL(e->enemyAge, 45);
    HealthComponent *ehealth = prayEntityGetComponent(enemyEntity, type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(ehealth);
    CU_ASSERT_EQUAL(ehealth->currentHealth, VADER_typeid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(prayEntityGetComponent(enemyEntity, type(TransformComponent)));

    CU_ASSERT_EQUAL(countEntities(type(TransformComponent), type(HealthComponent)), 2);

    Entity *entity = prayEntityLookup(type(HealthComponent), type(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(entity);
    CU_ASSERT_PTR_EQUAL(entity, playerEntity);

    CU_ASSERT_EQUAL(countEntities(type(TransformComponent), type(HealthComponent), type(WorldComponent)), 0);

    Entity *ent = prayEntityLookup(type(EnemyComponent), type(PlayerComponent));
    CU_ASSERT_PTR_NULL(ent);

    rc = prayEntityUnregister(playerEntity);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEntityUnregister(playerEntity);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);

    rc = prayEntityUnregister(enemyEntity);
    CU_ASSERT_EQUAL(rc, RC_OK);

    playerEntity = prayEntityFree(playerEntity);
    CU_ASSERT_PTR_NULL(playerEntity);
    enemyEntity = prayEntityFree(enemyEntity);
    CU_ASSERT_PTR_NULL(enemyEntity);

    prayComponentDestroy();
    prayEntityRegistryDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void entityWithComponentAllocations(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *worldEntity = prayEntityNew(type(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(worldEntity);
    WorldComponent *world = prayEntityGetComponent(worldEntity, type(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(world);
    CU_ASSERT_EQUAL(world->worldSize, 100);
    for (int i = 0; i < 100; i++)
    {
        CU_ASSERT_EQUAL(world->world[i], i);
    }

    prayEntityRegister(worldEntity);

    Entity *worldEntity2 = prayEntityLookup(type(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(worldEntity2);
    WorldComponent *world2 = prayEntityGetComponent(worldEntity2, type(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(world2);
    CU_ASSERT_EQUAL(world2->worldSize, 100);
    for (int i = 0; i < 100; i++)
    {
        CU_ASSERT_EQUAL(world2->world[i], i);
    }

    CU_ASSERT_PTR_EQUAL(world, world2);

    prayEntityUnregister(worldEntity);
    prayEntityFree(worldEntity);

    prayComponentDestroy();
    prayEntityRegistryDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void componentLookupTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    // Listing a component twice only adds it once
    Entity *entity = prayEntityNew(type(HealthComponent), type(WorldComponent), type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(entity);
    CU_ASSERT_EQUAL(entity->componentCount, 2);

    CU_ASSERT_TRUE(hasComponent(entity, HealthComponent));
    CU_ASSERT_TRUE(hasComponent(entity, WorldComponent));
    CU_ASSERT_FALSE(hasComponent(entity, PlayerComponent));
    CU_ASSERT_FALSE(hasComponent(entity, EnemyComponent)); // Highest id: past the end of the offset table
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(entity, NULL));
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(NULL, type(HealthComponent)));

    CU_ASSERT_TRUE(prayEntityHasComponents(entity, type(WorldComponent), type(HealthComponent)));
    CU_ASSERT_FALSE(prayEntityHasComponents(entity, type(WorldComponent), type(PlayerComponent)));

    HealthComponent *health = NULL;
    WorldComponent *world = NULL;
    PlayerComponent *player = NULL;
    ComponentRef refs[] = {
        COMPONENT_REF(type(HealthComponent), &health),
        COMPONENT_REF(type(WorldComponent), &world),
        COMPONENT_REF(type(PlayerComponent), &player),
    };
    prayEntityGetComponents(entity, refs, COMPONENT_REF_MAP_LEN(refs));
    CU_ASSERT_PTR_EQUAL(health, getComponent(entity, HealthComponent));
    CU_ASSERT_PTR_EQUAL(world, getComponent(entity, WorldComponent));
    CU_ASSERT_PTR_NULL(player);

    // Types that aren't components are left out
    type_t unregistered = {.name = "Unregistered"};
    Entity *partial = prayEntityNew(type(HealthComponent), &unregistered);
    CU_ASSERT_PTR_NOT_NULL_FATAL(partial);
    CU_ASSERT_EQUAL(partial->componentCount, 1);
    CU_ASSERT_TRUE(hasComponent(partial, HealthComponent));
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(partial, &unregistered));
    CU_ASSERT_FALSE(prayEntityHasComponents(partial, type(HealthComponent), &unregistered));
    prayEntityFree(partial);

    // Components are aligned for any type and don't overlap
    CU_ASSERT_EQUAL((uintptr_t)health % alignof(max_align_t), 0);
    CU_ASSERT_EQUAL((uintptr_t)world % alignof(max_align_t), 0);
    health->currentHealth = UINT32_MAX;
    health->maxHealth = UINT32_MAX;
    CU_ASSERT_EQUAL(world->worldSize, 100);

    prayEntityFree(entity);
    prayEntityRegistryDestroy();
    prayComponentDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void registrySlotReuseTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *entities[50];
    for (int i = 0; i < 50; i++)
    {
        entities[i] = prayEntityNew(type(HealthComponent));
        CU_ASSERT_EQUAL(prayEntityRegister(entities[i]), RC_OK);
    }

    // Remove every other entity, then register them again
    for (int round = 0; round < 3; round++)
    {
        for (int i = 0; i < 50; i += 2)
        {
            CU_ASSERT_EQUAL(prayEntityUnregister(entities[i]), RC_OK);
            CU_ASSERT_EQUAL(prayEntityUnregister(entities[i]), RC_NOT_FOUND);
        }

        CU_ASSERT_EQUAL(countEntities(type(HealthComponent)), 25);

        for (int i = 0; i < 50; i += 2)
        {
            CU_ASSERT_EQUAL(prayEntityRegister(entities[i]), RC_OK);
            CU_ASSERT_EQUAL(prayEntityRegister(entities[i]), RC_BAD_INPUT_ARG);
        }
        CU_ASSERT_EQUAL(countEntities(type(HealthComponent)), 50);
    }

    prayEntityRegistryDestroy(); // Frees everything still registered
    prayComponentDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static Entity *addHealthEntity(u32 currentHealth)
{
    Entity *entity = prayEntityNew(type(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(entity);
    getComponent(entity, HealthComponent)->currentHealth = currentHealth;
    CU_ASSERT_EQUAL(prayEntityRegister(entity), RC_OK);
    return entity;
}

static void cleanupAndCheckForLeaks(void)
{
    prayEntityRegistryDestroy();
    prayComponentDestroy();
    CU_ASSERT_EQUAL(tMemGetStats().current, 0);
}

void destroyEntityTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *entity = addHealthEntity(5);
    CU_ASSERT_EQUAL(prayEntityDestroy(NULL), RC_BAD_INPUT_ARG);
    CU_ASSERT_EQUAL(prayEntityDestroy(entity), RC_OK);
    CU_ASSERT_EQUAL(prayEntityDestroy(entity), RC_ALREADY_DONE);
    CU_ASSERT_EQUAL(prayEntityRegister(entity), RC_BAD_INPUT_ARG);
    CU_ASSERT_EQUAL(prayEntityUnregister(entity), RC_NOT_FOUND);

    // Not found anymore, but still valid until the end of the frame
    CU_ASSERT_PTR_NULL(prayEntityLookup(type(HealthComponent)));
    CU_ASSERT_EQUAL(getComponent(entity, HealthComponent)->currentHealth, 5);

    // An entity that was never registered, and owns memory
    CU_ASSERT_EQUAL(prayEntityDestroy(prayEntityNew(type(WorldComponent))), RC_OK);

    CU_ASSERT_NOT_EQUAL(tMemGetStats().current, 0);
    prayEntityFreeDestroyed();
    CU_ASSERT_EQUAL(tMemGetStats().current, 0);
    prayEntityFreeDestroyed();

    prayEntityDestroy(addHealthEntity(1)); // Freed along with the registry
    cleanupAndCheckForLeaks();
}

void nestedForEachTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();
    for (u32 i = 0; i < 5; i++)
    {
        addHealthEntity(i);
    }

    int pairs = 0;
    prayForEach(outer, type(HealthComponent))
    {
        prayForEach(inner, type(HealthComponent))
        {
            pairs++;
        }
    }
    CU_ASSERT_EQUAL(pairs, 25);

    int visited = 0;
    prayForEach(entity, type(HealthComponent))
    {
        u32 health = getComponent(entity, HealthComponent)->currentHealth;
        if (health == 1)
        {
            continue;
        }
        if (health == 3)
        {
            break;
        }
        visited++;
    }
    CU_ASSERT_EQUAL(visited, 2);

    cleanupAndCheckForLeaks();
}

void changeEntitiesDuringForEachTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();
    Entity *entities[10];
    for (u32 i = 0; i < 10; i++)
    {
        entities[i] = addHealthEntity(i);
    }

    // Each visit destroys the entity and the one after it, and adds a new one.
    // The new ones land in both reused and new registry slots.
    int visited = 0;
    prayForEach(entity, type(HealthComponent))
    {
        u32 index = getComponent(entity, HealthComponent)->currentHealth;
        CU_ASSERT_EQUAL_FATAL(index % 2, 0);
        prayEntityDestroy(entity);
        prayEntityDestroy(entities[index + 1]);
        addHealthEntity(101);
        addHealthEntity(101);
        addHealthEntity(101);
        visited++;
    }
    CU_ASSERT_EQUAL(visited, 5);
    CU_ASSERT_EQUAL(countEntities(type(HealthComponent)), 15);

    prayEntityFreeDestroyed();
    CU_ASSERT_EQUAL(countEntities(type(HealthComponent)), 15);

    cleanupAndCheckForLeaks();
}

void entityHandleTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    CU_ASSERT_PTR_NULL(prayEntityFromHandle((EntityHandle){0}));
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(prayEntityGetHandle(NULL)));
    Entity *unregistered = prayEntityNew(type(HealthComponent));
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(prayEntityGetHandle(unregistered)));
    prayEntityFree(unregistered);

    Entity *first = addHealthEntity(1);
    Entity *second = addHealthEntity(2);
    EntityHandle firstHandle = prayEntityGetHandle(first);
    EntityHandle secondHandle = prayEntityGetHandle(second);
    CU_ASSERT_PTR_EQUAL(prayEntityFromHandle(firstHandle), first);
    CU_ASSERT_PTR_EQUAL(prayEntityFromHandle(secondHandle), second);

    prayEntityDestroy(first);
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(firstHandle));
    prayEntityFreeDestroyed();

    Entity *replacement = addHealthEntity(3);
    CU_ASSERT_EQUAL(replacement->registryIndex, firstHandle.registryIndex);
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(firstHandle));
    CU_ASSERT_PTR_EQUAL(prayEntityFromHandle(prayEntityGetHandle(replacement)), replacement);
    CU_ASSERT_PTR_EQUAL(prayEntityFromHandle(secondHandle), second);

    cleanupAndCheckForLeaks();
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(secondHandle));
}

void destroyAllEntitiesTest(void)
{
    prayEntityRegistryInit();
    registerTestComponents();

    prayEntityDestroyAll();
    prayEntityDestroy(addHealthEntity(1));
    EntityHandle handle = prayEntityGetHandle(addHealthEntity(2));
    CU_ASSERT_EQUAL(prayEntityRegister(prayEntityNew(type(WorldComponent))), RC_OK);
    CU_ASSERT_EQUAL(prayEntityCount(), 2);

    prayEntityDestroyAll();
    CU_ASSERT_EQUAL(prayEntityCount(), 0);
    CU_ASSERT_PTR_NULL(prayEntityFromHandle(handle));
    prayEntityFreeDestroyed();

    addHealthEntity(3);
    CU_ASSERT_EQUAL(countEntities(type(HealthComponent)), 1);

    cleanupAndCheckForLeaks();
}

static int systemUpdateCount = 0;

static void countSystemUpdate(void)
{
    systemUpdateCount++;
}

void clearSystemsTest(void)
{
    systemUpdateCount = 0;
    SystemsContext context;
    praySystemsContextInit(&context);

    for (int load = 1; load <= 3; load++)
    {
        praySystemsRegister(&context, (System){.name = "Counter", .gameUpdate = countSystemUpdate});
        praySystemsRunGameUpdate(&context);
        CU_ASSERT_EQUAL(systemUpdateCount, load);
        praySystemsContextClear(&context);
    }
    praySystemsRunGameUpdate(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 3);

    praySystemsContextDestroy(&context);
}

void defaultSystemsTest(void)
{
    prayEntityRegistryInit();
    SystemsContext context;
    praySystemsContextInit(&context);

    // Runs every callback, so that memory checkers notice any that were never set
    prayRegisterDefaultSystems(&context);
    CU_ASSERT_TRUE(array_list_get_length(context.systems) > 0);
    praySystemsRunInit(&context);
    praySystemsRunStart(&context);
    praySystemsRunGameUpdate(&context);
    praySystemsRunFixedUpdate(&context);
    praySystemsRunLateUpdate(&context);
    praySystemsRunRenderPrepare(&context);
    praySystemsRunRenderUpdateWorldSpace(&context);
    praySystemsRunRenderUpdateScreenSpace(&context);
    praySystemsRunStop(&context);
    praySystemsRunDestroy(&context);

    praySystemsContextDestroy(&context);
    prayEntityRegistryDestroy();
}

static void countRender(void)
{
    systemUpdateCount++;
}

void renderPassesTest(void)
{
    systemUpdateCount = 0;
    SystemsContext context;
    praySystemsContextInit(&context);

    praySystemsRegister(&context, (System){.name = "Prepares", .renderPrepare = countRender});
    praySystemsRunRenderUpdateWorldSpace(&context);
    praySystemsRunRenderUpdateScreenSpace(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 0);
    praySystemsRunRenderPrepare(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 1);

    praySystemsContextDestroy(&context);
}

void updatePassesTest(void)
{
    systemUpdateCount = 0;
    SystemsContext context;
    praySystemsContextInit(&context);

    praySystemsRegister(&context, (System){.name = "Steps", .fixedUpdate = countSystemUpdate});
    praySystemsRegister(&context, (System){.name = "Follows", .lateUpdate = countSystemUpdate});
    praySystemsRunGameUpdate(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 0);
    praySystemsRunFixedUpdate(&context);
    praySystemsRunFixedUpdate(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 2);
    praySystemsRunLateUpdate(&context);
    CU_ASSERT_EQUAL(systemUpdateCount, 3);

    praySystemsContextDestroy(&context);
}

void sceneModeTest(void)
{
    Scene *scene = praySceneNew("Scene", (SceneCallbacks){0});
    CU_ASSERT_EQUAL(scene->mode, SCENE_2D);
    praySceneSetMode(scene, SCENE_3D);
    CU_ASSERT_EQUAL(scene->mode, SCENE_3D);
    praySceneFree(scene);
}

void registerEntityTests(void)
{
    CU_pSuite suite = CU_add_suite("Entity Tests", NULL, NULL);
    CU_add_test(suite, "Create Entity Test", createEntityTest);
    CU_add_test(suite, "Entity Registry Test", entityRegistryTest);
    CU_add_test(suite, "Entity with Component Allocations", entityWithComponentAllocations);
    CU_add_test(suite, "Component Lookup", componentLookupTest);
    CU_add_test(suite, "Registry Slot Reuse", registrySlotReuseTest);
    CU_add_test(suite, "Destroy Entity", destroyEntityTest);
    CU_add_test(suite, "Nested For Each", nestedForEachTest);
    CU_add_test(suite, "Change Entities During For Each", changeEntitiesDuringForEachTest);
    CU_add_test(suite, "Entity Handles", entityHandleTest);
    CU_add_test(suite, "Destroy All Entities", destroyAllEntitiesTest);
    CU_add_test(suite, "Clear Systems", clearSystemsTest);
    CU_add_test(suite, "Default Systems", defaultSystemsTest);
    CU_add_test(suite, "Update Passes", updatePassesTest);
    CU_add_test(suite, "Render Passes", renderPassesTest);
    CU_add_test(suite, "Scene Mode", sceneModeTest);
}
