
#include "pray_component.h"
#include "common_type.h"
#include "common_types.h"
#include "greedy_array_list.h"
#include "logging_facade.h"

/*
 * Component initializers indexed by runtime id. The first entry stays empty
 * because RUNTIME_ID_INVALID is 0.
 */
static array_list_t components = nullptr;

static ComponentInitializer *findComponentInitializer(runtime_id runtimeID)
{
    if (runtimeID > INT32_MAX)
    {
        return nullptr;
    }
    ComponentInitializer *compInitializer = array_list_get_element(components, (i32) runtimeID);
    if (compInitializer == nullptr || compInitializer->type == nullptr)
    {
        return nullptr;
    }
    return compInitializer;
}

rc_t prayComponentGetInitializer(const type_t *type, ComponentInitializer *componentInitialzer)
{
    ComponentInitializer *compInitializer = findComponentInitializer(type == nullptr ? RUNTIME_ID_INVALID : type->runtimeId);
    if (compInitializer == nullptr)
    {
        return RC_NOT_FOUND;
    }
    *componentInitialzer = *compInitializer;
    return RC_OK;
}

/**
 * @brief Find a component by its type id. Meant for loading saved data: it
 * searches every component, so look each type id up once and keep the result.
 *
 * @param[[in]] typeID type id
 * @return type handle or nullptr if there is no such component
 */
type_t *prayComponentFindByTypeId(type_id typeID)
{
    for (i32 i = 1; i < array_list_get_length(components); i++)
    {
        ComponentInitializer *compInitializer = array_list_get_element(components, i);
        if (compInitializer->type->id == typeID)
        {
            return compInitializer->type;
        }
    }
    return nullptr;
}

/**
 * @brief Find a component by its runtime id
 *
 * @param[[in]] runtimeID runtime id
 * @return type handle or nullptr if there is no such component
 */
type_t *prayComponentFindByRuntimeId(runtime_id runtimeID)
{
    ComponentInitializer *compInitializer = findComponentInitializer(runtimeID);
    return compInitializer == nullptr ? nullptr : compInitializer->type;
}

/**
 * @brief Register a component and assign its runtime id
 *
 * @param[[in,out]] type type. REGISTER_TYPE must have been called for it
 * @param[[in]] componentSize component size in bytes
 * @param[[in]] initCallback called on each new component (nullable)
 * @param[[in]] deinitCallback called on each component before it is freed (nullable)
 * @return RC_OK if successful
 *         RC_BAD_INPUT_ARG if the type has no type id, or is already a component
 *         RC_NOT_ALLOWED if another component has the same type id
 *         RC_MEM_ALLOC_ERROR if can't allocate memory
 */
rc_t prayComponentRegister(type_t *type,
                           u64 componentSize,
                           Consumer initCallback,
                           Consumer deinitCallback)
{
    if (type == nullptr || type->id == TYPE_ID_INVALID || type->runtimeId != RUNTIME_ID_INVALID)
    {
        return RC_BAD_INPUT_ARG;
    }

    type_t *existing = prayComponentFindByTypeId(type->id);
    if (existing != nullptr)
    {
        lfLogError("Components %s and %s have the same type id. Rename one of them",
                   type->name,
                   existing->name);
        return RC_NOT_ALLOWED;
    }

    if (components == nullptr)
    {
        rc_t rc = array_list_init_greedy(&components, 1, sizeof(ComponentInitializer));
        RETURN_IF_ERROR(rc);
    }

    ComponentInitializer compInitializer = {
        .type = type,
        .size = componentSize,
        .initialize = initCallback,
        .deinitialize = deinitCallback,
    };
    rc_t rc = array_list_append(components, &compInitializer);
    RETURN_IF_ERROR(rc);

    type->runtimeId = (runtime_id) array_list_get_length(components) - 1;
    return RC_OK;
}

void prayComponentInit()
{
    prayComponentDestroy(); // Start from an empty registry
}

void prayComponentDestroy()
{
    for (i32 i = 1; i < array_list_get_length(components); i++)
    {
        ComponentInitializer *compInitializer = array_list_get_element(components, i);
        compInitializer->type->runtimeId = RUNTIME_ID_INVALID;
    }
    array_list_free(components);
    components = nullptr;
}
