
#ifndef COMMON_TYPE_H
#define COMMON_TYPE_H

#include "common_types.h"

#define TYPE_NAME_LEN 50

/*
 * Type ids are small consecutive integers handed out in registration order,
 * starting at 1, so they can be used directly as array indices. They are only
 * meaningful within one run of the program: never write them to disk.
 */
typedef u32 type_id;

#define TYPE_ID_INVALID 0

typedef struct type
{
    char name[TYPE_NAME_LEN];
    type_id id;
} type_t;

type_id typeRegister(type_t *type);
u32 typeGetCount(void);

#define type(T) (__type_##T)
#define typeid(T) (type(T).id)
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
 *
 * Registering the same type more than once is harmless.
 */
#define REGISTER_TYPE(T) typeRegister(&type(T))

#endif // COMMON_TYPE_H
