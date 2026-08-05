
#include "pray_entity.h"
#include "array_list.h"
#include "common_type.h"
#include "common_types.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "pray_component.h"
#include "tmem.h"
#include <stdarg.h>

typedef struct
{
    u32 componentID;
    void *componentPtr;
} ComponentPtr;

static u64 entityCounter = 0;

constexpr u32 MAX_COMPONENT_COUNT = 10;

Entity *prayEntityNew(const u32 componentID, ...)
{
    u32 componentIDs[MAX_COMPONENT_COUNT];
    u32 componentIDsCount = 0;

    u64 size = sizeof(Entity);

    va_list l1;

    va_start(l1, componentID);
    u32 cid = componentID;
    do
    {
        componentIDs[componentIDsCount++] = cid;
        cid = va_arg(l1, u32);
        if (componentIDsCount == MAX_COMPONENT_COUNT && cid != 0)
        {
            lfLogError("Unable to initialize entity with more than %d components", MAX_COMPONENT_COUNT);
            return nullptr;
        }
    } while (cid != 0);
    va_end(l1);

    if (componentIDsCount == 0)
    {
        lfLogError("No component IDs provided");
        return nullptr;
    }

    for (int i = 0; i < componentIDsCount; i++)
    {
        cid = componentIDs[i];
        ComponentInitializer compInitializer = {0};
        if (prayComponentGetInitializer(cid, &compInitializer) != RC_OK)
        {
            lfLogError("Unable to get component initializer for ID %d", cid);
            return nullptr;
        }
        size += compInitializer.size;
    }

    Entity *newEntity = tmemcalloc(1, size);
    if (newEntity == nullptr)
    {
        return nullptr;
    }

    newEntity->entityId = entityCounter++;
    alistNew(&newEntity->componentLookup, componentIDsCount, sizeof(ComponentPtr));
    llistInitNode(&newEntity->lnode, newEntity);

    u8 *ptr = (u8 *)newEntity;
    ptr += sizeof(Entity);

    int cidx = 0;
    for (int i = 0; i < componentIDsCount; i++)
    {
        cid = componentIDs[i];
        ComponentInitializer compInitializer = {0};
        if (prayComponentGetInitializer(cid, &compInitializer) != RC_OK)
        {
            continue;
        }
        ComponentPtr *cptr = alistGet(&newEntity->componentLookup, cidx++);
        cptr->componentID = cid;
        cptr->componentPtr = ptr;
        if (compInitializer.initialize != nullptr)
        {
            compInitializer.initialize(ptr);
        }
        ptr += compInitializer.size;
    }

    return newEntity;
}

Entity *prayEntityFree(Entity *entity)
{
    for (int i = 0; i < entity->componentLookup.length; i++)
    {
        ComponentPtr *cptr = alistGet(&entity->componentLookup, i);
        ComponentInitializer compInitializer = {0};
        if (prayComponentGetInitializer(cptr->componentID, &compInitializer) != RC_OK)
        {
            continue;
        }
        if (compInitializer.deinitialize != nullptr)
        {
            compInitializer.deinitialize(cptr->componentPtr);
        }
    }
    alistFree(&entity->componentLookup);
    tmemfree(entity);
    return nullptr;
}

void *prayEntityGetComponent(Entity *entity, u32 componentID)
{
    if (entity == nullptr)
    {
        return nullptr;
    }

    for (int i = 0; i < entity->componentLookup.length; i++)
    {
        ComponentPtr *cptr = alistGet(&entity->componentLookup, i);
        if (cptr->componentID == componentID)
        {
            return cptr->componentPtr;
        }
    }

    return nullptr;
}

void prayEntityGetComponents(Entity *entity, ComponentIDRef *refMap, u32 refMapLen)
{
    if (entity == nullptr)
    {
        return;
    }

    for (int i = 0; i < entity->componentLookup.length; i++)
    {
        ComponentPtr *cptr = alistGet(&entity->componentLookup, i);
        for (int j = 0; j < refMapLen; j++)
        {
            if (cptr->componentID == refMap[j].componentID)
            {
                (*refMap[j].ptr) = cptr->componentPtr;
            }
        }
    }
}
