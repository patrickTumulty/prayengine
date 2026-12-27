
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

/*
 * Variadic versions of the functions below. Pass type handles, for example:
 *
 * llist_t entities;
 * prayEntityLookupAll(&entities, type(Transform2D), type(Sprite2D));
 */
#define prayEntityLookup(...) prayEntityLookupTypes(PRAY_TYPES(__VA_ARGS__))
#define prayEntityLookupAll(LLIST, ...) prayEntityLookupAllTypes((LLIST), PRAY_TYPES(__VA_ARGS__))

Entity *prayEntityLookupTypes(const type_t *const *types, u32 typesCount);
rc_t prayEntityLookupAllTypes(llist_t *llist, const type_t *const *types, u32 typesCount);

#endif
