
#include "pray_entity_registry.h"
#include "common_types.h"
#include "greedy_array_list.h"
#include "linked_list.h"
#include "pray_entity.h"

static array_list_ptr_t entityList = nullptr; // Unused slots are nullptr
static array_list_i32_t freeSlots = nullptr;  // Indices of the unused slots in entityList

void prayEntityRegistryInit()
{
    array_list_init_greedy_ptr(&entityList, 0);
    array_list_init_greedy_i32(&freeSlots, 0);
}

void prayEntityRegistryDestroy()
{
    for (i32 i = 0; i < array_list_get_length(entityList); i++)
    {
        Entity *entity = array_list_get_ptr(entityList, i);
        if (entity == nullptr)
        {
            continue;
        }
        prayEntityFree(entity);
    }
    array_list_free(entityList);
    array_list_free(freeSlots);
    entityList = nullptr;
    freeSlots = nullptr;
}

rc_t prayEntityRegister(Entity *entity)
{
    if (entity == nullptr || entity->registryIndex != ENTITY_NOT_REGISTERED)
    {
        return RC_BAD_INPUT_ARG;
    }

    rc_t rc = RC_OK;
    i32 index = 0;
    i32 freeCount = array_list_get_length(freeSlots);
    if (freeCount > 0)
    {
        index = array_list_get_i32(freeSlots, freeCount - 1);
        rc = array_list_set_ptr(entityList, index, entity);
        RETURN_IF_ERROR(rc);
        array_list_resize(freeSlots, freeCount - 1);
    }
    else
    {
        index = array_list_get_length(entityList);
        rc = array_list_append_ptr(entityList, entity);
        RETURN_IF_ERROR(rc);
    }

    entity->registryIndex = index;
    return RC_OK;
}

rc_t prayEntityUnregister(Entity *entity)
{
    if (entity == nullptr || entity->registryIndex == ENTITY_NOT_REGISTERED)
    {
        return RC_NOT_FOUND;
    }

    rc_t rc = array_list_append_i32(freeSlots, entity->registryIndex);
    RETURN_IF_ERROR(rc);
    array_list_set_ptr(entityList, entity->registryIndex, nullptr);
    entity->registryIndex = ENTITY_NOT_REGISTERED;
    return RC_OK;
}

Entity *prayEntityLookup(const component_id *componentIDs, u32 componentIDsCount)
{
    for (i32 i = 0; i < array_list_get_length(entityList); i++)
    {
        Entity *entity = array_list_get_ptr(entityList, i);
        if (prayEntityHasComponents(entity, componentIDs, componentIDsCount))
        {
            return entity;
        }
    }
    return nullptr;
}

/**
 * @brief Collect every registered entity that has all of the given components
 *
 * Entities are linked through a node stored in the entity itself, so an entity
 * can only be in one result list at a time: don't look up overlapping sets of
 * entities while still iterating over an earlier result.
 *
 * @param[[out]] llist list of matching entities
 * @param[[in]] componentIDs component ids
 * @param[[in]] componentIDsCount component ids count
 * @return RC_OK if successful
 */
rc_t prayEntityLookupAll(llist_t *llist, const component_id *componentIDs, u32 componentIDsCount)
{
    llist_init(llist);
    for (i32 i = 0; i < array_list_get_length(entityList); i++)
    {
        Entity *entity = array_list_get_ptr(entityList, i);
        if (prayEntityHasComponents(entity, componentIDs, componentIDsCount))
        {
            llist_init_node(&entity->lnode, entity);
            llist_append(llist, &entity->lnode);
        }
    }
    return RC_OK;
}
