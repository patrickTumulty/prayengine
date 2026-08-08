
#include "pray_entity.h"
#include "array_list.h"
#include "common_type.h"
#include "common_types.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "pray_component.h"
#include "pray_entity_utils.h"
#include "tmem.h"
#include <stdarg.h>

typedef struct
{
    u32 componentID;
    void *componentPtr;
} ComponentPtr;

static u64 entityCounter = 0;

Entity *prayEntityNew(const u32 componentID, ...)
{
    u32 cidArr[MAX_COMPONENT_COUNT];
    u32 cidArrLen = 0;
    cidArr[cidArrLen++] = componentID;

    va_list args;
    va_start(args, componentID);
    u32 cidTmp = 0;
    while ((cidTmp = va_arg(args, u32)) != 0)
    {
        cidArr[cidArrLen++] = cidTmp;
        if (cidArrLen == MAX_COMPONENT_COUNT && cidTmp != 0)
        {
            lfLogError("Unable to initialize entity with more than %d components", MAX_COMPONENT_COUNT);
            return nullptr;
        }
    }
    va_end(args);

    u64 size = sizeof(Entity);

    if (cidArrLen == 0)
    {
        lfLogError("No component IDs provided");
        return nullptr;
    }

    u32 cid;
    for (int i = 0; i < cidArrLen; i++)
    {
        cid = cidArr[i];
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
    alistNew(&newEntity->componentLookup, cidArrLen, sizeof(ComponentPtr));
    llistInitNode(&newEntity->lnode, newEntity);

    u8 *ptr = (u8 *)newEntity;
    ptr += sizeof(Entity);

    int cidx = 0;
    for (int i = 0; i < cidArrLen; i++)
    {
        cid = cidArr[i];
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
