
#ifndef OBJECT_REGISTRY_H
#define OBJECT_REGISTRY_H

#include "common_types.h"
#include "pray_entity.h"
#include <stdint.h>

void prayEntityRegistryInit(void);
void prayEntityRegistryDestroy(void);
rc_t prayEntityRegister(Entity *entity);
rc_t prayEntityUnregister(Entity *entity);
rc_t prayEntityDestroy(Entity *entity);
void prayEntityFreeDestroyed(void);
i32 prayEntityCount(void); // Registered entities

// Like prayEntityDestroy for every registered entity. The engine does this at the end of every scene.
void prayEntityDestroyAll(void);

/*
 * Remembers an entity for longer than a frame. A pointer would be invalid once
 * the entity is destroyed, but a handle notices:
 *
 * missile->target = prayEntityGetHandle(entity);
 * ...
 * Entity *target = prayEntityFromHandle(missile->target);
 * if (target != NULL)
 *
 * It costs about as much as an array access. An empty handle, {0}, is no entity.
 */
typedef struct
{
    i32 registryIndex;
    u64 registrationNumber; // 0 is never used
} EntityHandle;

// Empty if the entity isn't registered. Registering an entity again makes its earlier handles invalid.
EntityHandle prayEntityGetHandle(const Entity *entity);
// NULL if the entity is gone
Entity *prayEntityFromHandle(EntityHandle handle);

/*
 * Finds the first entity that has all of the given components, for example:
 *
 * Entity *player = prayEntityLookup(type(Player), type(Transform2D));
 */
#define prayEntityLookup(...) prayEntityLookupTypes(PRAY_TYPES(__VA_ARGS__))

Entity *prayEntityLookupTypes(const type_t *const *types, u32 typesCount);

typedef struct
{
    i32 nextIndex;
    u64 registrationsAtStart;
} EntityIterator;

EntityIterator prayEntityIteratorNew(void);
Entity *prayEntityIteratorNext(EntityIterator *iterator, const type_t *const *types, u32 typesCount);

/*
 * Loops over every entity that has all of the given components:
 *
 * prayForEach(entity, type(Transform2D), type(Sprite2D))
 * {
 *     Transform2D *transform = getComponent(entity, Transform2D);
 * }
 *
 * Loops can be nested, and the body can create and destroy entities. Entities
 * registered during the loop aren't visited, and neither are entities that are
 * destroyed before the loop gets to them.
 *
 * The outer loop runs once. It only holds the iterator, so that break and
 * continue in the body act on the inner loop.
 */
#define prayForEach(ENTITY, ...)                                                                                       \
    for (EntityIterator prayIterator = prayEntityIteratorNew(), *prayRunOnce = &prayIterator; prayRunOnce != NULL;     \
         prayRunOnce = NULL)                                                                                           \
        for (Entity *ENTITY = prayEntityIteratorNext(&prayIterator, PRAY_TYPES(__VA_ARGS__)); (ENTITY) != NULL;        \
             (ENTITY) = prayEntityIteratorNext(&prayIterator, PRAY_TYPES(__VA_ARGS__)))

#endif
