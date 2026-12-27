
#include "pray_entity.h"
#include "common_types.h"
#include "common_utils.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "pray_component.h"
#include "tmem.h"
#include <stddef.h>

static u32 entityCounter = 0;

static u64 alignUp(u64 value)
{
    constexpr u64 alignment = alignof(max_align_t);
    return (value + alignment - 1) / alignment * alignment;
}

Entity *prayEntityNewFromTypes(const type_t *const *types, u32 typesCount)
{
    // First pass: work out how much memory is needed
    u32 offsetsLen = 0;
    u64 componentsSize = 0;
    for (u32 i = 0; i < typesCount; i++)
    {
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(types[i], &compInitializer) != RC_OK)
        {
            lfLogWarn("%s is not a registered component", types[i] == nullptr ? "nullptr" : types[i]->name);
            continue;
        }
        offsetsLen = MAX(offsetsLen, types[i]->runtimeId + 1);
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
    for (u32 i = 0; i < typesCount; i++)
    {
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(types[i], &compInitializer) != RC_OK)
        {
            continue;
        }
        runtime_id runtimeID = types[i]->runtimeId;
        if (newEntity->componentOffsets[runtimeID] != 0)
        {
            continue; // Listed more than once
        }
        newEntity->componentOffsets[runtimeID] = (u32) offset;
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
    for (runtime_id id = 1; id < entity->componentOffsetsLen; id++)
    {
        type_t *type = prayComponentFindByRuntimeId(id);
        void *component = prayEntityGetComponent(entity, type);
        if (component == nullptr)
        {
            continue;
        }
        ComponentInitializer compInitializer = {};
        if (prayComponentGetInitializer(type, &compInitializer) != RC_OK)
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

void *prayEntityGetComponent(Entity *entity, const type_t *type)
{
    if (entity == nullptr || type == nullptr || type->runtimeId >= entity->componentOffsetsLen)
    {
        return nullptr;
    }
    u32 offset = entity->componentOffsets[type->runtimeId];
    return offset == 0 ? nullptr : (u8 *) entity + offset;
}

/**
 * @brief Check that an entity has all of the given components
 */
bool prayEntityHasTypes(const Entity *entity, const type_t *const *types, u32 typesCount)
{
    if (entity == nullptr)
    {
        return false;
    }
    for (u32 i = 0; i < typesCount; i++)
    {
        runtime_id id = types[i]->runtimeId;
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
void prayEntityGetComponents(Entity *entity, ComponentRef *refMap, u32 refMapLen)
{
    for (u32 i = 0; i < refMapLen; i++)
    {
        void *component = prayEntityGetComponent(entity, refMap[i].type);
        if (component != nullptr)
        {
            *refMap[i].ptr = component;
        }
    }
}
