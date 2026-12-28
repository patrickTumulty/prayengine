
#include "memory_block_manager.h"
#include "common_types.h"
#include "linked_list.h"
#include "tmem.h"
#include <assert.h>

static constexpr u32 MEM_BLOCK_MAGIC_NUMBER = 0xDEADCAFE;

typedef struct
{
    llist_t activeMemoryBlocks;
    llist_t freeMemoryBlocks;
    u32 blockSize;
} MemoryBlockManagerInternal;

typedef struct
{
    u32 magic;
    MemoryBlockManagerInternal *internal;
    void *data;
    lnode_t node;
} MemoryBlock;

static MemoryBlock *memoryBlockAllocateNewBlock(MemoryBlockManagerInternal *internal)
{
    void *ptr = tmemcalloc(1, sizeof(MemoryBlock) + internal->blockSize);
    if (ptr == nullptr)
    {
        return nullptr;
    }

    MemoryBlock *memoryBlock = ptr;
    llist_init_node(&memoryBlock->node, memoryBlock);

    ptr += sizeof(MemoryBlock);

    memoryBlock->magic = MEM_BLOCK_MAGIC_NUMBER;
    memoryBlock->internal = internal;
    memoryBlock->data = ptr;

    return memoryBlock;
}

rc_t memoryBlockManagerInit(MemoryBlockManager *manager, u32 blockSize, u32 initialBlockCount)
{
    MemoryBlockManagerInternal *internal = tmemcalloc(1, sizeof(MemoryBlockManagerInternal));
    if (internal == nullptr)
    {
        return RC_MEM_ALLOC_ERROR;
    }
    internal->activeMemoryBlocks = (llist_t){};
    internal->freeMemoryBlocks = (llist_t){};
    internal->blockSize = blockSize;
    manager->internal = internal;

    for (int i = 0; i < initialBlockCount; i++)
    {
        MemoryBlock *memoryBlock = memoryBlockAllocateNewBlock(internal);
        if (memoryBlock == nullptr)
        {
            continue;
        }
        llist_append(&internal->freeMemoryBlocks, &memoryBlock->node);
    }

    return RC_OK;
}

rc_t memoryBlockManagerDestroy(MemoryBlockManager *manager, bool force)
{
    if (manager == nullptr)
    {
        return RC_BAD_INPUT_ARG;
    }

    MemoryBlockManagerInternal *internal = manager->internal;

    if (internal->activeMemoryBlocks.size != 0 && !force)
    {
        return RC_NOT_ALLOWED; // Still have active memory blocks
    }

    lnode_t *node = nullptr;

    while ((node = llist_pop_front(&internal->activeMemoryBlocks)) != nullptr)
    {
        MemoryBlock *memoryBlock = LLIST_GET_ENTRY(node, MemoryBlock);
        tmemfree(memoryBlock);
    }

    while ((node = llist_pop_front(&internal->freeMemoryBlocks)) != nullptr)
    {
        MemoryBlock *memoryBlock = LLIST_GET_ENTRY(node, MemoryBlock);
        tmemfree(memoryBlock);
    }

    tmemfree(internal);

    manager->internal = nullptr;

    return RC_OK;
}

void *memoryBlockManagerGetPtr(MemoryBlockManager *manager)
{
    if (manager == nullptr)
    {
        return nullptr;
    }

    MemoryBlockManagerInternal *internal = manager->internal;

    MemoryBlock *memoryBlock = nullptr;
    lnode_t *node = llist_pop_front(&internal->freeMemoryBlocks);
    if (node == nullptr)
    {
        memoryBlock = memoryBlockAllocateNewBlock(internal);
        if (memoryBlock == nullptr)
        {
            return nullptr;
        }
    }
    else
    {
        memoryBlock = LLIST_GET_ENTRY(node, MemoryBlock);
    }

    llist_append(&internal->activeMemoryBlocks, &memoryBlock->node);

    return memoryBlock->data;
}

rc_t memoryBlockManagerReleasePtr(MemoryBlockManager *manager, void *ptr)
{
    if (ptr == nullptr || manager == nullptr)
    {
        return RC_BAD_INPUT_ARG;
    }

    MemoryBlockManagerInternal *internal = manager->internal;
    MemoryBlock *memoryBlock = ptr - sizeof(MemoryBlock);
    [[maybe_unused]] bool magicIsValid = memoryBlock->magic == MEM_BLOCK_MAGIC_NUMBER;
    [[maybe_unused]] bool blockBelongsToManager = memoryBlock->internal == internal;
    assert(magicIsValid && blockBelongsToManager);

    [[maybe_unused]] lnode_t *node = llist_remove(&internal->activeMemoryBlocks, &memoryBlock->node);
    assert(node != nullptr); // Something is up, this block wasn't active
    llist_append(&internal->freeMemoryBlocks, &memoryBlock->node);

    return RC_OK;
}
