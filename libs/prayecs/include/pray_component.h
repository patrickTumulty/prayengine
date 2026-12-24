
#ifndef PRAY_COMPONENTS_H
#define PRAY_COMPONENTS_H

#include "common_type.h"
#include "common_types.h"

/*
 * Simple macro for inline definition of typeids 
 */
#define C(...) \
    (type_id[]) { __VA_ARGS__ }

typedef struct
{
    type_id id;
    u64 size;
    Consumer initialize;
    Consumer deinitialize;
} ComponentInitializer;

rc_t prayComponentGetInitializer(type_id componentID, ComponentInitializer *componentInitialzer);
rc_t prayComponentRegister(type_id componentID,
                         u64 componentSize,
                         Consumer initCallback,
                         Consumer deinitCallback);
void prayComponentInit();
void prayComponentDestroy();

#define registerComponent(TYPE, INIT, DEINIT) prayComponentRegister(typeid(TYPE), sizeof(TYPE), INIT, DEINIT);

#endif // PRAY_COMPONENTS_H
