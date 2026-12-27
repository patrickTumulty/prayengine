
#include "pray_entity.h"
#include "common_types.h"
#include "common_utils.h"
#include "linked_list.h"
#include "pray_component.h"
#include "tmem.h"
#include <stddef.h>

static u32 entityCounter = 0;

static u64 alignUp(u64 value)
{
    constexpr u64 alignment = alignof(max_align_t);
    return (value + alignment - 1) / alignment * alignment;
}

Entity *prayEntityNew(const component_id *componentIDs, u32 componentIDsCount)
{
    // First pass: work out how much memory is needed
    u32 offsetsLen = 0;
    u64 componentsSize = 0;
    for (u32 i = 0; i < componentIDsCount; i++)
    {
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(componentIDs[i], &compInitializer) != RC_OK)
        {
            continue;
        }
        offsetsLen = MAX(offsetsLen, componentIDs[i] + 1);
        componentsSize += alignUp(compInitializer.size);
    }

    u64 offset = alignUp(sizeof(Entity) + (offsetsLen * sizeof(u32)));
    u64 size = offset + componentsSize;
    if (size > UINT32_MAX)
    {
        return nullptr; // Component offsets are 32 bit
    }

    Entity *newEntity = tmemcalloc(1, size);
    if (newEntity == nullptr)
    {
        return nullptr;
    }

    newEntity->entityId = entityCounter++;
    newEntity->registryIndex = ENTITY_NOT_REGISTERED;
    newEntity->componentOffsetsLen = offsetsLen;
    llist_init_node(&newEntity->lnode, newEntity);

    // Second pass: place and initialize each component
    for (u32 i = 0; i < componentIDsCount; i++)
    {
        component_id componentID = componentIDs[i];
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(componentID, &compInitializer) != RC_OK)
        {
            continue;
        }
        if (newEntity->componentOffsets[componentID] != 0)
        {
            continue; // Listed more than once
        }
        newEntity->componentOffsets[componentID] = (u32) offset;
        newEntity->componentCount++;
        if (compInitializer.initialize != nullptr)
        {
            compInitializer.initialize((u8 *) newEntity + offset);
        }
        offset += alignUp(compInitializer.size);
    }

    return newEntity;
}

/**
 * @brief Free an entity. If the entity is registered, unregister it first.
 *
 * @param[[in]] entity entity
 * @return nullptr
 */
Entity *prayEntityFree(Entity *entity)
{
    for (component_id id = 0; id < entity->componentOffsetsLen; id++)
    {
        void *component = prayEntityGetComponent(entity, id);
        if (component == nullptr)
        {
            continue;
        }
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(id, &compInitializer) != RC_OK)
        {
            continue;
        }
        if (compInitializer.deinitialize != nullptr)
        {
            compInitializer.deinitialize(component);
        }
    }
    tmemfree(entity);
    return nullptr;
}

void *prayEntityGetComponent(Entity *entity, component_id componentID)
{
    if (entity == nullptr || componentID >= entity->componentOffsetsLen)
    {
        return nullptr;
    }
    u32 offset = entity->componentOffsets[componentID];
    return offset == 0 ? nullptr : (u8 *) entity + offset;
}

/**
 * @brief Check that an entity has all of the given components
 */
bool prayEntityHasComponents(const Entity *entity, const component_id *componentIDs, u32 componentIDsCount)
{
    if (entity == nullptr)
    {
        return false;
    }
    for (u32 i = 0; i < componentIDsCount; i++)
    {
        component_id id = componentIDs[i];
        if (id >= entity->componentOffsetsLen || entity->componentOffsets[id] == 0)
        {
            return false;
        }
    }
    return true;
}

/**
 * @brief Look up several components at once. Pointers for components that the
 * entity doesn't have are left untouched.
 */
void prayEntityGetComponents(Entity *entity, ComponentIDRef *refMap, u32 refMapLen)
{
    for (u32 i = 0; i < refMapLen; i++)
    {
        void *component = prayEntityGetComponent(entity, refMap[i].componentID);
        if (component != nullptr)
        {
            *refMap[i].ptr = component;
        }
    }
}
