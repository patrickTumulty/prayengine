
#ifndef COMMON_TYPE_H
#define COMMON_TYPE_H

#include "common_hash.h"
#include "common_types.h"
#include <string.h>

#define TYPE_NAME_LEN 50

/*
 * Identifies a type. It is a hash of the type's name, so it is the same on every
 * run and is safe to write to disk (for example in a save file). Renaming the
 * type changes it.
 */
typedef u32 type_id;

/*
 * Small consecutive integer that identifies a component while the game runs.
 * It is used as an array index to find components in an entity. It is assigned
 * when the component is registered and can differ between runs, so never write
 * it to disk: use the type id for that.
 */
typedef u32 component_id;

#define TYPE_ID_INVALID 0
#define COMPONENT_ID_INVALID 0

typedef struct type
{
    char name[TYPE_NAME_LEN];
    type_id id;
    component_id componentId; // Managed by the component registry
} type_t;

#define type(T) (__type_##T)
#define typeid(T) (type(T).id)
#define componentid(T) (type(T).componentId)
#define typename(T) (type(T).name)

/*
 * Step 1: Use DECLARE_TYPE in header file. 
 *
 * Example: test.h
 *
 * typedef struct {
 *     int a;
 * } MyStruct;
 *
 * DECLARE_TYPE(MyStruct);
 */
#define DECLARE_TYPE(T) extern type_t type(T);

/*
 * Step 2: Use DEFINE_TYPE in cooresponding source file
 *
 * Example: test.c
 *
 * DEFINE_TYPE(MyStruct);
 */
#define DEFINE_TYPE(T) type_t type(T) = {.name = #T, .id = TYPE_ID_INVALID};

/*
 * Step 3: Use REGISTER_TYPE in a function that gets called at runtime. 
 *
 * Example: main.c
 *
 * int main() {
 *     REGISTER_TYPE(MyStruct);
 * }
 */
#define REGISTER_TYPE(T) (type(T).id = hashFNV_1A_32((const u8 *) type(T).name, strlen(type(T).name)))

#endif // COMMON_TYPE_H
