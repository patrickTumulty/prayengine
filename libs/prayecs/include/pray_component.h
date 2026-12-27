
#ifndef PRAY_COMPONENTS_H
#define PRAY_COMPONENTS_H

#include "common_type.h"
#include "common_types.h"

/*
 * Expands a list of type handles to two arguments: an array and its length.
 */
#define PRAY_TYPES(...)                                                                                                \
    (const type_t *[]){__VA_ARGS__}, (sizeof((const type_t *[]){__VA_ARGS__}) / sizeof(const type_t *))

typedef struct
{
    type_t *type;
    u64 size;
    Consumer initialize;
    Consumer deinitialize;
} ComponentInitializer;

rc_t prayComponentGetInitializer(const type_t *type, ComponentInitializer *componentInitialzer);
type_t *prayComponentFindByTypeId(type_id typeID);
type_t *prayComponentFindByRuntimeId(runtime_id runtimeID);
rc_t prayComponentRegister(type_t *type, u64 componentSize, Consumer initCallback, Consumer deinitCallback);
void prayComponentInit();
void prayComponentDestroy();

/*
 * Registers a component. INIT and DEINIT can be nullptr. The type only needs
 * DECLARE_TYPE and DEFINE_TYPE, for example:
 *
 * registerComponent(Transform2D, nullptr, nullptr);
 */
#define registerComponent(TYPE, INIT, DEINIT) prayComponentRegister(type(TYPE), sizeof(TYPE), INIT, DEINIT)

#endif // PRAY_COMPONENTS_H
