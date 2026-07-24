
#include "pray_entity.h"
#include "array_list.h"
#include "common_types.h"
#include "linked_list.h"
#include "pray_component.h"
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
    if (componentID == 0)
    {
        return nullptr;
    }

    u64 size = sizeof(Entity);
    u32 componentIDsCount = 0;

    va_list l1, l2;
    va_start(l1, componentID);
    va_copy(l2, l1);

    va_start(l1, componentID);
    u32 cid = componentID;
    do
    {
        componentIDsCount++;
        ComponentInitializer compInitializer = {0};
        if (prayComponentGetInitializer(cid, &compInitializer) != RC_OK)
        {
            continue;
        }
        size += compInitializer.size;
        cid = va_arg(l1, u32);
    } while (cid != 0);
    va_end(l1);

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
    va_start(l2, componentID);
    cid = componentID;
    do
    {
        ComponentInitializer compInitializer = {0};
        if (prayComponentGetInitializer(cid, &compInitializer) != RC_OK)
        {
            continue;
        }
        ComponentPtr *cptr = alistGet(&newEntity->componentLookup, cidx++);
        cptr->componentID = componentID;
        cptr->componentPtr = ptr;
        if (compInitializer.initialize != nullptr)
        {
            compInitializer.initialize(ptr);
        }
        ptr += compInitializer.size;
        cid = va_arg(l2, u32);
    } while (cid != 0);
    va_end(l2);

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
