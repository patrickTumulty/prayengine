
#include "pray_entity_registry.h"
#include "common_types.h"
#include "linked_list.h"
#include "pointer_list.h"
#include "pray_entity.h"
#include "pray_entity_utils.h"
#include <stdarg.h>
#include <stdint.h>

static PList entityList;

void prayEntityRegistryInit()
{
    plistNew(&entityList, 0);
}

void prayEntityRegistryDestroy()
{
    for (int i = 0; i < entityList.length; i++)
    {
        Entity *entity = plistGet(&entityList, i);
        if (entity == nullptr)
        {
            continue;
        }
        prayEntityFree(entity);
    }
    plistFree(&entityList);
}

static bool isEntityRegistered(Entity *entity)
{
    for (int i = 0; i < entityList.length; i++)
    {
        Entity *e = plistGet(&entityList, i);
        if (e == nullptr)
        {
            continue;
        }
        if (e == entity)
        {
            return true;
        }
    }
    return false;
}

Rc prayEntityRegister(Entity *entity)
{
    if (isEntityRegistered(entity))
    {
        return RC_BAD_PARAM;
    }
    for (int i = 0; i < entityList.length; i++)
    {
        Entity *e = plistGet(&entityList, i);
        if (e == nullptr)
        {
            return plistSet(&entityList, i, entity);
        }
    }
    return plistAppend(&entityList, entity);
}

Rc prayEntityUnregister(Entity *entity)
{
    for (int i = 0; i < entityList.length; i++)
    {
        Entity *e = plistGet(&entityList, i);
        if (e == entity)
        {
            return plistSet(&entityList, i, nullptr);
        }
    }
    return RC_NOT_FOUND;
}

Entity *prayEntityLookup(const u32 componentID, ...)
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

    Entity *entity = nullptr;
    bool entityFound = false;
    for (int i = 0; i < entityList.length; i++)
    {
        entity = plistGet(&entityList, i);
        if (entity == nullptr)
        {
            continue;
        }
        int matches = 0;
        for (int j = 0; j < cidArrLen; j++)
        {
            u32 componentID = cidArr[j];
            void *comp = prayEntityGetComponent(entity, componentID);
            if (comp != nullptr)
            {
                matches++;
            }
        }
        if (matches == cidArrLen)
        {
            entityFound = true;
            goto EXIT;
        }
    }

EXIT:

    return entityFound ? entity : nullptr;
}

Rc prayEntityLookupAll(LList *llist, ...)
{
    u32 cidArr[MAX_COMPONENT_COUNT];
    u32 cidArrLen = 0;

    va_list args;
    va_start(args, llist);
    u32 cidTmp = 0;
    while ((cidTmp = va_arg(args, u32)) != 0)
    {
        cidArr[cidArrLen++] = cidTmp;
        if (cidArrLen == MAX_COMPONENT_COUNT && cidTmp != 0)
        {
            lfLogError("Unable to initialize entity with more than %d components", MAX_COMPONENT_COUNT);
            return RC_ERROR;
        }
    }
    va_end(args);

    llistInit(llist);

    for (int i = 0; i < entityList.length; i++)
    {
        Entity *entity = plistGet(&entityList, i);
        if (entity == nullptr)
        {
            continue;
        }

        int matches = 0;
        for (int j = 0; j < cidArrLen; j++)
        {
            u32 componentID = cidArr[j];
            void *comp = prayEntityGetComponent(entity, componentID);
            if (comp != nullptr)
            {
                matches++;
            }
        }

        if (matches == cidArrLen)
        {
            entity->lnode.next = nullptr;
            entity->lnode.prev = nullptr;
            llistAppend(llist, &entity->lnode);
        }
    }
    return RC_OK;
}
