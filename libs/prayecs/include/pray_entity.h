
#ifndef ENTITY_H
#define ENTITY_H

#include "common_type.h"
#include "pray_component.h"

typedef struct
{
    const type_t *type;
    void **ptr;
} ComponentRef;

#define COMPONENT_REF_MAP_LEN(REFMAP) (sizeof(REFMAP) / sizeof(ComponentRef))
#define COMPONENT_REF(TYPE, PTR)                                                                                       \
    (ComponentRef)                                                                                                     \
    {                                                                                                                  \
        (TYPE), (void **)(PTR)                                                                                         \
    }

#define ENTITY_NOT_REGISTERED (-1)

/*
 * An entity and all of its components live in a single allocation:
 *
 *   | Entity | componentOffsets[componentOffsetsLen] | component | component | ...
 *
 * componentOffsets is indexed by runtime id and holds the byte offset of that
 * component from the start of the entity, or 0 if the entity doesn't have it.
 * This makes looking up a component a single array access.
 */
typedef struct
{
    u32 entityId;
    u32 componentCount;
    i32 registryIndex;      // Managed by the entity registry
    u64 registrationNumber; // Managed by the entity registry
    bool isDestroyed;       // Set by prayEntityDestroy. The memory is freed at the end of the frame
    u32 componentOffsetsLen;
    u32 componentOffsets[];
} Entity;

/*
 * Variadic versions of the functions below. Pass type handles, for example:
 *
 * Entity *entity = prayEntityNew(type(Transform2D), type(Sprite2D));
 */
#define prayEntityNew(...) prayEntityNewFromTypes(PRAY_TYPES(__VA_ARGS__))
#define prayEntityHasComponents(ENTITY, ...) prayEntityHasTypes((ENTITY), PRAY_TYPES(__VA_ARGS__))

Entity *prayEntityNewFromTypes(const type_t *const *types, u32 typesCount);
Entity *prayEntityFree(Entity *entity);
void *prayEntityGetComponent(Entity *entity, const type_t *type);
bool prayEntityHasTypes(const Entity *entity, const type_t *const *types, u32 typesCount);
void prayEntityGetComponents(Entity *entity, ComponentRef *refMap, u32 refMapLen);

#define getComponent(ENTITY, TYPE) ((TYPE *)prayEntityGetComponent((ENTITY), type(TYPE)))
#define getComponentRef(ENTITY, TYPE) (*((TYPE *)prayEntityGetComponent((ENTITY), type(TYPE))))
#define hasComponent(ENTITY, TYPE) (prayEntityGetComponent((ENTITY), type(TYPE)) != nullptr)

#endif // ENTITY_H
