
#include "common_type.h"

static u32 typeCount = 0;

/**
 * @brief Assign an id to a type. A type that already has an id keeps it.
 *
 * @param[[in,out]] type type to register
 * @return type id
 */
type_id typeRegister(type_t *type)
{
    if (type->id == TYPE_ID_INVALID)
    {
        type->id = ++typeCount;
    }
    return type->id;
}

/**
 * @brief Get the number of registered types. Valid ids are 1 to this count (inclusive).
 */
u32 typeGetCount(void)
{
    return typeCount;
}
