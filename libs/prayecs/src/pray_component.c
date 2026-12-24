
#include "pray_component.h"
#include "common_type.h"
#include "common_types.h"
#include "greedy_array_list.h"

/*
 * Component initializers indexed by type id. Entries whose id is
 * TYPE_ID_INVALID belong to types that aren't registered as components.
 */
static array_list_t components = nullptr;

static ComponentInitializer *findComponentInitializer(type_id componentID)
{
    if (componentID > INT32_MAX)
    {
        return nullptr;
    }
    ComponentInitializer *compInitializer = array_list_get_element(components, (i32) componentID);
    if (compInitializer == nullptr || compInitializer->id == TYPE_ID_INVALID)
    {
        return nullptr;
    }
    return compInitializer;
}

rc_t prayComponentGetInitializer(type_id componentID, ComponentInitializer *componentInitialzer)
{
    ComponentInitializer *compInitializer = findComponentInitializer(componentID);
    if (compInitializer == nullptr)
    {
        return RC_NOT_FOUND;
    }
    *componentInitialzer = *compInitializer;
    return RC_OK;
}

/**
 * @brief Register a component
 *
 * @param[[in]] componentID type id. REGISTER_TYPE must have been called for the type
 * @param[[in]] componentSize component size in bytes
 * @param[[in]] initCallback called on each new component (nullable)
 * @param[[in]] deinitCallback called on each component before it is freed (nullable)
 * @return RC_OK if successful
 *         RC_BAD_INPUT_ARG if the type isn't registered, or the component already is
 *         RC_MEM_ALLOC_ERROR if can't allocate memory
 */
rc_t prayComponentRegister(type_id componentID,
                           u64 componentSize,
                           Consumer initCallback,
                           Consumer deinitCallback)
{
    if (componentID == TYPE_ID_INVALID || componentID > typeGetCount())
    {
        return RC_BAD_INPUT_ARG;
    }

    if (findComponentInitializer(componentID) != nullptr)
    {
        return RC_BAD_INPUT_ARG;
    }

    if (components == nullptr)
    {
        rc_t rc = array_list_init_greedy(&components, 0, sizeof(ComponentInitializer));
        RETURN_IF_ERROR(rc);
    }

    if (array_list_get_length(components) <= (i32) componentID)
    {
        rc_t rc = array_list_resize(components, (i32) componentID + 1);
        RETURN_IF_ERROR(rc);
    }

    ComponentInitializer *compInitializer = array_list_get_element(components, (i32) componentID);
    *compInitializer = (ComponentInitializer) {
        .id = componentID,
        .size = componentSize,
        .initialize = initCallback,
        .deinitialize = deinitCallback,
    };

    return RC_OK;
}

void prayComponentInit()
{
    prayComponentDestroy(); // Start from an empty registry
}

void prayComponentDestroy()
{
    array_list_free(components);
    components = nullptr;
}
