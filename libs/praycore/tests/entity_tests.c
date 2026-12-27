
#include "common_types.h"
#include "linked_list.h"
#include "pray_component.h"
#include "pray_engine_tests.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "test_components.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void createEntityTest()
{
    prayEntityRegistryInit();
    registerTestComponents();

    u32 entityIDs[4];

    Entity *entity1 = prayEntityNew(C(componentid(PlayerComponent), componentid(TransformComponent), componentid(HealthComponent)), 3);
    entityIDs[0] = entity1->entityId;
    CU_ASSERT_EQUAL(entity1->componentCount, 3);

    Entity *entity2 = prayEntityNew(C(componentid(HealthComponent), componentid(TransformComponent)), 2);
    entityIDs[1] = entity2->entityId;
    CU_ASSERT_EQUAL(entity2->componentCount, 2);

    Entity *entity3 = prayEntityNew(C(componentid(TransformComponent)), 1);
    entityIDs[2] = entity3->entityId;
    CU_ASSERT_EQUAL(entity3->componentCount, 1);

    Entity *entity4 = prayEntityNew(C(componentid(WorldComponent), componentid(TransformComponent)), 2);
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

    PlayerComponent *playerComponent = prayEntityGetComponent(entity1, componentid(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerComponent);
    CU_ASSERT_STRING_EQUAL(playerComponent->playerName, "Deckard");
    CU_ASSERT_STRING_EQUAL(playerComponent->origin, "Los Angeles");
    CU_ASSERT_EQUAL(playerComponent->playerAge, 45);

    playerComponent = prayEntityGetComponent(entity2, componentid(PlayerComponent));
    CU_ASSERT_PTR_NULL_FATAL(playerComponent);
    TransformComponent *transformComponent = prayEntityGetComponent(entity2, componentid(TransformComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(transformComponent);
    playerComponent = prayEntityGetComponent(entity3, componentid(PlayerComponent));
    CU_ASSERT_PTR_NULL_FATAL(playerComponent);
    playerComponent = prayEntityGetComponent(entity4, componentid(PlayerComponent));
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

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

#define LUKE_typeid(HealthComponent) 87
#define VADER_typeid(HealthComponent) 34

void entityRegistryTest()
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *player = prayEntityNew(C(componentid(PlayerComponent), componentid(TransformComponent), componentid(HealthComponent)), 3);
    CU_ASSERT_PTR_NOT_NULL_FATAL(player);
    PlayerComponent *playerComponent = prayEntityGetComponent(player, componentid(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerComponent);
    snprintf(playerComponent->playerName, sizeof(playerComponent->playerName), "Luke Skywalker");
    snprintf(playerComponent->origin, sizeof(playerComponent->origin), "Tatooine");
    playerComponent->playerAge = 20;
    HealthComponent *playerHealth = prayEntityGetComponent(player, componentid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(playerHealth);
    playerHealth->currentHealth = LUKE_typeid(HealthComponent);

    rc_t rc = prayEntityRegister(player);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEntityRegister(player);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    Entity *enemy = prayEntityNew(C(componentid(EnemyComponent), componentid(TransformComponent), componentid(HealthComponent)), 3);
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemy);
    EnemyComponent *enemyComponent = prayEntityGetComponent(enemy, componentid(EnemyComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemyComponent);
    snprintf(enemyComponent->enemyName, sizeof(enemyComponent->enemyName), "Darth Vader");
    snprintf(enemyComponent->origin, sizeof(enemyComponent->origin), "Tatooine");
    enemyComponent->enemyAge = 45;
    HealthComponent *enemyHealth = prayEntityGetComponent(enemy, componentid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(enemyHealth);
    enemyHealth->currentHealth = VADER_typeid(HealthComponent);

    rc = prayEntityRegister(enemy);
    CU_ASSERT_EQUAL(rc, RC_OK);

    llist_t playerList;

    rc = prayEntityLookupAll(&playerList, C(componentid(PlayerComponent), componentid(HealthComponent)), 2);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL_FATAL(playerList.size, 1);

    Entity *playerEntity = LLIST_GET_ENTRY(playerList.head, Entity);
    PlayerComponent *p = prayEntityGetComponent(playerEntity, componentid(PlayerComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(p);
    CU_ASSERT_STRING_EQUAL(p->playerName, "Luke Skywalker");
    CU_ASSERT_STRING_EQUAL(p->origin, "Tatooine");
    CU_ASSERT_EQUAL(p->playerAge, 20);
    HealthComponent *phealth = prayEntityGetComponent(playerEntity, componentid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(phealth);
    CU_ASSERT_EQUAL(phealth->currentHealth, LUKE_typeid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(prayEntityGetComponent(playerEntity, componentid(TransformComponent)));

    llist_t enemyList;

    rc = prayEntityLookupAll(&enemyList, C(componentid(EnemyComponent), componentid(HealthComponent)), 2);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL_FATAL(enemyList.size, 1);

    Entity *enemyEntity = LLIST_GET_ENTRY(enemyList.head, Entity);
    EnemyComponent *e = prayEntityGetComponent(enemyEntity, componentid(EnemyComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(e);
    CU_ASSERT_STRING_EQUAL(e->enemyName, "Darth Vader");
    CU_ASSERT_STRING_EQUAL(e->origin, "Tatooine");
    CU_ASSERT_EQUAL(e->enemyAge, 45);
    HealthComponent *ehealth = prayEntityGetComponent(enemyEntity, componentid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(ehealth);
    CU_ASSERT_EQUAL(ehealth->currentHealth, VADER_typeid(HealthComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(prayEntityGetComponent(enemyEntity, componentid(TransformComponent)));

    llist_t transportHealthList;
    llist_init(&transportHealthList);
    rc = prayEntityLookupAll(&transportHealthList, C(componentid(TransformComponent), componentid(HealthComponent)), 2);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(transportHealthList.size, 2);

    Entity *entity = prayEntityLookup(C(componentid(HealthComponent), componentid(PlayerComponent)), 2);
    CU_ASSERT_PTR_NOT_NULL_FATAL(entity);
    CU_ASSERT_PTR_EQUAL(entity, playerEntity);

    llist_t worldList;

    rc = prayEntityLookupAll(&worldList, C(componentid(TransformComponent), componentid(HealthComponent), componentid(WorldComponent)), 3);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(worldList.size, 0);

    Entity *ent = prayEntityLookup(C(componentid(EnemyComponent), componentid(PlayerComponent)), 2);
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

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void entityWithComponentAllocations()
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *worldEntity = prayEntityNew(C(componentid(WorldComponent)), 1);
    CU_ASSERT_PTR_NOT_NULL_FATAL(worldEntity);
    WorldComponent *world = prayEntityGetComponent(worldEntity, componentid(WorldComponent));
    CU_ASSERT_PTR_NOT_NULL_FATAL(world);
    CU_ASSERT_EQUAL(world->worldSize, 100);
    for (int i = 0; i < 100; i++)
    {
        CU_ASSERT_EQUAL(world->world[i], i);
    }

    prayEntityRegister(worldEntity);

    Entity *worldEntity2 = prayEntityLookup(C(componentid(WorldComponent)), 1);
    CU_ASSERT_PTR_NOT_NULL_FATAL(worldEntity2);
    WorldComponent *world2 = prayEntityGetComponent(worldEntity2, componentid(WorldComponent));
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

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void componentLookupTest()
{
    prayEntityRegistryInit();
    registerTestComponents();

    // Listing a component twice only adds it once
    Entity *entity = prayEntityNew(C(componentid(HealthComponent), componentid(WorldComponent), componentid(HealthComponent)), 3);
    CU_ASSERT_PTR_NOT_NULL_FATAL(entity);
    CU_ASSERT_EQUAL(entity->componentCount, 2);

    CU_ASSERT_TRUE(hasComponent(entity, HealthComponent));
    CU_ASSERT_TRUE(hasComponent(entity, WorldComponent));
    CU_ASSERT_FALSE(hasComponent(entity, PlayerComponent));
    CU_ASSERT_FALSE(hasComponent(entity, EnemyComponent)); // Highest id: past the end of the offset table
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(entity, COMPONENT_ID_INVALID));
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(entity, UINT32_MAX));
    CU_ASSERT_PTR_NULL(prayEntityGetComponent(nullptr, componentid(HealthComponent)));

    CU_ASSERT_TRUE(prayEntityHasComponents(entity, C(componentid(WorldComponent), componentid(HealthComponent)), 2));
    CU_ASSERT_FALSE(prayEntityHasComponents(entity, C(componentid(WorldComponent), componentid(PlayerComponent)), 2));

    HealthComponent *health = nullptr;
    WorldComponent *world = nullptr;
    PlayerComponent *player = nullptr;
    ComponentIDRef refs[] = {
        CID_REF(componentid(HealthComponent), &health),
        CID_REF(componentid(WorldComponent), &world),
        CID_REF(componentid(PlayerComponent), &player),
    };
    prayEntityGetComponents(entity, refs, CID_REF_MAP_LEN(refs));
    CU_ASSERT_PTR_EQUAL(health, getComponent(entity, HealthComponent));
    CU_ASSERT_PTR_EQUAL(world, getComponent(entity, WorldComponent));
    CU_ASSERT_PTR_NULL(player);

    // Components are aligned for any type and don't overlap
    CU_ASSERT_EQUAL((uintptr_t) health % alignof(max_align_t), 0);
    CU_ASSERT_EQUAL((uintptr_t) world % alignof(max_align_t), 0);
    health->currentHealth = UINT32_MAX;
    health->maxHealth = UINT32_MAX;
    CU_ASSERT_EQUAL(world->worldSize, 100);

    prayEntityFree(entity);
    prayEntityRegistryDestroy();
    prayComponentDestroy();

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void registrySlotReuseTest()
{
    prayEntityRegistryInit();
    registerTestComponents();

    Entity *entities[50];
    for (int i = 0; i < 50; i++)
    {
        entities[i] = prayEntityNew(C(componentid(HealthComponent)), 1);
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

        llist_t found;
        prayEntityLookupAll(&found, C(componentid(HealthComponent)), 1);
        CU_ASSERT_EQUAL(found.size, 25);

        for (int i = 0; i < 50; i += 2)
        {
            CU_ASSERT_EQUAL(prayEntityRegister(entities[i]), RC_OK);
            CU_ASSERT_EQUAL(prayEntityRegister(entities[i]), RC_BAD_INPUT_ARG);
        }
        prayEntityLookupAll(&found, C(componentid(HealthComponent)), 1);
        CU_ASSERT_EQUAL(found.size, 50);
    }

    prayEntityRegistryDestroy(); // Frees everything still registered
    prayComponentDestroy();

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void registerEntityTests()
{
    CU_pSuite suite = CU_add_suite("Entity Tests", nullptr, nullptr);
    CU_add_test(suite, "Create Entity Test", createEntityTest);
    CU_add_test(suite, "Entity Registry Test", entityRegistryTest);
    CU_add_test(suite, "Entity with Component Allocations", entityWithComponentAllocations);
    CU_add_test(suite, "Component Lookup", componentLookupTest);
    CU_add_test(suite, "Registry Slot Reuse", registrySlotReuseTest);
}
