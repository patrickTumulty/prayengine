
#ifndef PRAY_COMPONENTS_H
#define PRAY_COMPONENTS_H

#include "common_type.h"
#include "common_types.h"

/*
 * Simple macro for inline definition of component ids
 */
#define C(...) \
    (component_id[]) { __VA_ARGS__ }

typedef struct
{
    component_id id;
    type_t *type;
    u64 size;
    Consumer initialize;
    Consumer deinitialize;
} ComponentInitializer;

rc_t prayComponentGetInitializer(component_id componentID, ComponentInitializer *componentInitialzer);
component_id prayComponentFindByTypeId(type_id typeID);
type_id prayComponentGetTypeId(component_id componentID);
rc_t prayComponentRegister(type_t *type,
                           u64 componentSize,
                           Consumer initCallback,
                           Consumer deinitCallback);
void prayComponentInit();
void prayComponentDestroy();

#define registerComponent(TYPE, INIT, DEINIT) prayComponentRegister(&type(TYPE), sizeof(TYPE), INIT, DEINIT)

#endif // PRAY_COMPONENTS_H
