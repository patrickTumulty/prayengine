
#ifndef ENTITY_H
#define ENTITY_H

#include "common_type.h"
#include "linked_list.h"

typedef struct
{
    type_id componentID;
    void **ptr;
} ComponentIDRef;

#define CID_REF_MAP_LEN(REFMAP) (sizeof(REFMAP) / sizeof(ComponentIDRef))
#define CID_REF(CID, PTR) \
    (ComponentIDRef) { (CID), (void **) (PTR) }

#define ENTITY_NOT_REGISTERED (-1)

/*
 * An entity and all of its components live in a single allocation:
 *
 *   | Entity | componentOffsets[componentOffsetsLen] | component | component | ...
 *
 * componentOffsets is indexed by type id and holds the byte offset of that
 * component from the start of the entity, or 0 if the entity doesn't have it.
 * This makes looking up a component a single array access.
 */
typedef struct
{
    u32 entityId;
    u32 componentCount;
    i32 registryIndex; // Managed by the entity registry
    lnode_t lnode;
    u32 componentOffsetsLen;
    u32 componentOffsets[];
} Entity;

Entity *prayEntityNew(const type_id *componentIDs, u32 componentIDsCount);
Entity *prayEntityFree(Entity *entity);
void *prayEntityGetComponent(Entity *entity, type_id componentID);
bool prayEntityHasComponents(const Entity *entity, const type_id *componentIDs, u32 componentIDsCount);
void prayEntityGetComponents(Entity *entity, ComponentIDRef *refMap, u32 refMapLen);

#define getComponent(ENTITY, TYPE) ((TYPE *) prayEntityGetComponent((ENTITY), typeid(TYPE)))
#define hasComponent(ENTITY, TYPE) (prayEntityGetComponent((ENTITY), typeid(TYPE)) != nullptr)

#endif // ENTITY_H
