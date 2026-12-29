
#include "tmem.h"
#include <assert.h>
#include <common_utils.h>
#include <inttypes.h>
#include <pthread.h> // Not threads.h, which MinGW and macOS can lack
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TMemStats stats = {0};
static pthread_mutex_t lock;

typedef struct
{
    uint64_t size;
    uint64_t ptr;
} TMemMeta;

void tMemInit(void)
{
    memset(&stats, 0, sizeof(TMemStats));
    pthread_mutex_init(&lock, NULL);
}

void tMemPrintStats(void)
{
    TMemStats current = stats;
    printf("tmem stats:\n");
    printf("\tcurrent : %" PRIu64 "b\n", current.current);
    printf("\talltime : %" PRIu64 "b\n", current.alltime);
    printf("\tpeak    : %" PRIu64 "b\n", current.peak);
    printf("\tallocs  : %" PRIu64 "\n", current.allocations);
    printf("\tfrees   : %" PRIu64 "\n", current.frees);
}

void tMemDestroy(void)
{
    pthread_mutex_destroy(&lock);
}

TMemStats tMemGetStats(void)
{
    return stats;
}

static void updateGlobalAllocationStats(uint64_t allocated)
{
    pthread_mutex_lock(&lock);
    stats.current += allocated;
    stats.alltime += allocated;
    stats.peak = MAX(stats.peak, stats.current);
    stats.allocations++;
    pthread_mutex_unlock(&lock);
}

static void updateGlobalFreeStats(uint64_t freed)
{
    pthread_mutex_lock(&lock);
    stats.current -= freed;
    stats.frees++;
    pthread_mutex_unlock(&lock);
}

void *tMemCalloc(uint64_t num, uint64_t size)
{
    uint8_t *mem = calloc(1, (size * num) + sizeof(TMemMeta));
    TMemMeta *meta = (TMemMeta *)mem;
    mem += sizeof(TMemMeta);
    meta->size = size * num;
    meta->ptr = (uint64_t)mem;
    updateGlobalAllocationStats(size * num);
    return mem;
}

void *tMemMalloc(uint64_t size)
{
    uint8_t *mem = malloc(size + sizeof(TMemMeta));
    TMemMeta *meta = (TMemMeta *)mem;
    mem += sizeof(TMemMeta);
    meta->size = size;
    meta->ptr = (uint64_t)mem;
    updateGlobalAllocationStats(size);
    return mem;
}

void tMemFree(void *ptr)
{
    if (ptr == NULL)
    {
        return;
    }
    uint8_t *mem = (uint8_t *)ptr;
    mem -= sizeof(TMemMeta);
    TMemMeta *meta = (TMemMeta *)mem;
    assert(meta->ptr == (uint64_t)ptr); // Tried to free a pointer that wasn't allocated with tmem
    updateGlobalFreeStats(meta->size);
    free(mem);
}
