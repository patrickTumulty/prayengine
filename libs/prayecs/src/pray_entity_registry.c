
#include "pray_entity_registry.h"
#include "common_types.h"
#include "greedy_array_list.h"
#include "pray_entity.h"

static array_list_ptr_t entityList = nullptr;        // Unused slots are nullptr
static array_list_i32_t freeSlots = nullptr;         // Indices of the unused slots in entityList
static array_list_ptr_t destroyedEntities = nullptr; // Waiting to be freed by prayEntityFreeDestroyed
static u64 registrationCount = 0;

void prayEntityRegistryInit()
{
    array_list_init_greedy_ptr(&entityList, 0);
    array_list_init_greedy_i32(&freeSlots, 0);
    array_list_init_greedy_ptr(&destroyedEntities, 0);
}

void prayEntityRegistryDestroy()
{
    prayEntityDestroyAll();
    prayEntityFreeDestroyed();
    array_list_free(entityList);
    array_list_free(freeSlots);
    array_list_free(destroyedEntities);
    entityList = nullptr;
    freeSlots = nullptr;
    destroyedEntities = nullptr;
}

rc_t prayEntityRegister(Entity *entity)
{
    if (entity == nullptr || entity->isDestroyed || entity->registryIndex != ENTITY_NOT_REGISTERED)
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
    entity->registrationNumber = ++registrationCount;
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

/**
 * @brief Remove an entity from the game. Lookups stop finding it right away, but
 * pointers to it stay valid until the end of the frame.
 *
 * @param[[in]] entity entity, registered or not
 * @return RC_OK if successful
 *         RC_BAD_INPUT_ARG if the entity is nullptr
 *         RC_ALREADY_DONE if the entity was already destroyed this frame
 */
rc_t prayEntityDestroy(Entity *entity)
{
    if (entity == nullptr)
    {
        return RC_BAD_INPUT_ARG;
    }
    if (entity->isDestroyed)
    {
        return RC_ALREADY_DONE;
    }

    if (entity->registryIndex != ENTITY_NOT_REGISTERED)
    {
        rc_t rc = prayEntityUnregister(entity);
        RETURN_IF_ERROR(rc);
    }
    rc_t rc = array_list_append_ptr(destroyedEntities, entity);
    RETURN_IF_ERROR(rc);
    entity->isDestroyed = true;
    return RC_OK;
}

void prayEntityDestroyAll()
{
    for (i32 i = 0; i < array_list_get_length(entityList); i++)
    {
        Entity *entity = array_list_get_ptr(entityList, i);
        if (entity != nullptr)
        {
            prayEntityDestroy(entity);
        }
    }
}

EntityHandle prayEntityGetHandle(const Entity *entity)
{
    if (entity == nullptr || entity->registryIndex == ENTITY_NOT_REGISTERED)
    {
        return (EntityHandle){};
    }
    return (EntityHandle){entity->registryIndex, entity->registrationNumber};
}

Entity *prayEntityFromHandle(EntityHandle handle)
{
    if (handle.registrationNumber == 0 || handle.registryIndex >= array_list_get_length(entityList))
    {
        return nullptr;
    }
    // Another entity may be in the slot by now
    Entity *entity = array_list_get_ptr(entityList, handle.registryIndex);
    return entity != nullptr && entity->registrationNumber == handle.registrationNumber ? entity : nullptr;
}

/**
 * @brief Free the entities passed to prayEntityDestroy. The engine calls this at
 * the end of every frame.
 */
void prayEntityFreeDestroyed()
{
    // Read the length every time: component deinitializers can destroy more entities
    for (i32 i = 0; i < array_list_get_length(destroyedEntities); i++)
    {
        prayEntityFree(array_list_get_ptr(destroyedEntities, i));
    }
    array_list_clear(destroyedEntities);
}

i32 prayEntityCount()
{
    return array_list_get_length(entityList) - array_list_get_length(freeSlots);
}

Entity *prayEntityLookupTypes(const type_t *const *types, u32 typesCount)
{
    for (i32 i = 0; i < array_list_get_length(entityList); i++)
    {
        Entity *entity = array_list_get_ptr(entityList, i);
        if (prayEntityHasTypes(entity, types, typesCount))
        {
            return entity;
        }
    }
    return nullptr;
}

EntityIterator prayEntityIteratorNew()
{
    return (EntityIterator){.registrationsAtStart = registrationCount};
}

/**
 * @brief Get the next entity that has all of the given components. Use
 * prayForEach instead of calling this directly.
 *
 * @param[[in,out]] iterator iterator
 * @param[[in]] types component types
 * @param[[in]] typesCount number of types
 * @return entity or nullptr if there are no more
 */
Entity *prayEntityIteratorNext(EntityIterator *iterator, const type_t *const *types, u32 typesCount)
{
    while (iterator->nextIndex < array_list_get_length(entityList))
    {
        Entity *entity = array_list_get_ptr(entityList, iterator->nextIndex++);
        if (prayEntityHasTypes(entity, types, typesCount) &&
            entity->registrationNumber <= iterator->registrationsAtStart)
        {
            return entity;
        }
    }
    return nullptr;
}
