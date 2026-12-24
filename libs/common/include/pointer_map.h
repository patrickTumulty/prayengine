
#ifndef POINTER_MAP_H
#define POINTER_MAP_H

#include "common_types.h"


typedef struct {
    u32 size;
    void *internal;
} PMap;

rc_t pmapNew(PMap *pmap);
rc_t pmapPut(PMap *pmap, u32 key, void *value);
void *pmapGet(PMap *pmap, u32 key);
void *pmapRemove(PMap *pmap, u32 key);
bool pmapContains(PMap *pmap, u32 key);
rc_t pmapClear(PMap *pmap);
rc_t pmapFree(PMap *pmap);
rc_t pmapGetKeys(PMap *pmap, u32 *keysArray, u32 keysArrayLen, u32 *totalKeys);

#endif // POINTER_MAP_H
