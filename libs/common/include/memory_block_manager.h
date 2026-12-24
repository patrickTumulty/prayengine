
#ifndef MEMORY_BLOCK_MANAGER_H
#define MEMORY_BLOCK_MANAGER_H

#include "common_types.h"

typedef struct {
    void *internal;
} MemoryBlockManager;

rc_t memoryBlockManagerInit(MemoryBlockManager *manager, u32 blockSize, u32 initialBlockCount);
rc_t memoryBlockManagerDestroy(MemoryBlockManager *manager, bool force);
void *memoryBlockManagerGetPtr(MemoryBlockManager *manager);
rc_t memoryBlockManagerReleasePtr(MemoryBlockManager *manager, void *ptr);

#endif // MEMORY_BLOCK_MANAGER_H
