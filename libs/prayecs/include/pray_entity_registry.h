
#ifndef OBJECT_REGISTRY_H
#define OBJECT_REGISTRY_H

#include "common_types.h"
#include "pray_entity.h"
#include "linked_list.h"
#include <stdint.h>

void prayEntityRegistryInit();
void prayEntityRegistryDestroy();
rc_t prayEntityRegister(Entity *entity);
rc_t prayEntityUnregister(Entity *entity);
Entity *prayEntityLookup(const component_id *componentIDs, u32 componentIDsCount);
rc_t prayEntityLookupAll(llist_t *llist, const component_id *componentIDs, u32 componentIDsCount);

#endif
