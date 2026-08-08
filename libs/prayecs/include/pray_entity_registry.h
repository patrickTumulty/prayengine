
#ifndef OBJECT_REGISTRY_H
#define OBJECT_REGISTRY_H

#include "common_types.h"
#include "linked_list.h"
#include "pray_entity.h"
#include <stdint.h>

void prayEntityRegistryInit();
void prayEntityRegistryDestroy();
Rc prayEntityRegister(Entity *entity);
Rc prayEntityUnregister(Entity *entity);
Entity *prayEntityLookup(const u32 componentID, ...);
Rc prayEntityLookupAll(LList *llist, ...);

#endif
