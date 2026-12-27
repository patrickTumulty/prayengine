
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
 * Small consecutive integer that is only valid while the program runs. It is used
 * as an array index to find components in an entity, and can differ between runs.
 * The engine manages it: game code passes type(T) around and never needs it.
 */
typedef u32 runtime_id;

#define TYPE_ID_INVALID 0
#define RUNTIME_ID_INVALID 0

typedef struct type
{
    char name[TYPE_NAME_LEN];
    type_id id;
    runtime_id runtimeId; // Managed by the component registry
} type_t;

/*
 * Handle (type_t *) for a type. This is what engine functions take. They pick
 * whichever id they need from it.
 */
#define type(T) (&__type_##T)
#define typeid(T) (type(T)->id)
#define typename(T) (type(T)->name)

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
#define DECLARE_TYPE(T) extern type_t __type_##T;

/*
 * Step 2: Use DEFINE_TYPE in cooresponding source file
 *
 * Example: test.c
 *
 * DEFINE_TYPE(MyStruct);
 */
#define DEFINE_TYPE(T) type_t __type_##T = {.name = #T, .id = TYPE_ID_INVALID};

static inline type_id typeIdFromName(const char *name)
{
    return hashFNV_1A_32((const u8 *)name, strlen(name));
}

/*
 * Step 3: Use REGISTER_TYPE in a function that gets called at runtime.
 * Components don't need this step: registerComponent does it for them.
 *
 * Example: main.c
 *
 * int main() {
 *     REGISTER_TYPE(MyStruct);
 * }
 */
#define REGISTER_TYPE(T) (type(T)->id = typeIdFromName(type(T)->name))

#endif // COMMON_TYPE_H
