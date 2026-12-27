
#include "praytimer.h"
#include "common_types.h"
#include "common_utils.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "memory_block_manager.h"
#include "tmem.h"
#include <time.h>

typedef struct
{
    u64 dueTimeMS;
    u64 sequence; // Counts up with every timer added
    TimerCallback callback;
    void *data;
    lnode_t node;
} TimerEvent;

typedef struct
{
    llist_t timerEvents;
    MemoryBlockManager timerEventManager;
    u64 nextSequence;
} TimerContextInternal;

static u64 currentTimeMS()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now); // Unlike the wall clock, never jumps
    return ((u64)now.tv_sec * 1000) + ((u64)now.tv_nsec / 1000000);
}

rc_t prayTimerContextInit(TimerContext *context)
{
    TimerContextInternal *internal = tmemcalloc(1, sizeof(TimerContextInternal));
    if (internal == nullptr)
    {
        return RC_MEM_ALLOC_ERROR;
    }

    internal->timerEvents = (llist_t){};
    rc_t rc = memoryBlockManagerInit(&internal->timerEventManager, sizeof(TimerEvent), 3);
    if (rc != RC_OK)
    {
        tmemfree(internal);
        return rc;
    }

    context->internal = internal;

    return RC_OK;
}

/**
 * @brief Destroy a timer context
 *
 * @param[[in]] context timer context
 * @return RC_OK if successful, RC_STILL_IN_USE if timers are still pending. Call
 *         prayTimerCancelAll first to drop them
 */
rc_t prayTimerContextDestroy(TimerContext *context)
{
    TimerContextInternal *internal = context->internal;

    if (internal->timerEvents.size != 0)
    {
        return RC_STILL_IN_USE; // Still have pending timed events
    }

    rc_t rc = memoryBlockManagerDestroy(&internal->timerEventManager, true);
    if (rc != RC_OK)
    {
        lfLogError("Error while trying to destroy memory block manager for pray timer context: rc=%s", rc2str(rc));
    }

    tmemfree(internal);
    context->internal = nullptr;

    return RC_OK;
}

static TimerEvent *findNextDueEvent(TimerContextInternal *internal, u64 nowMS, u64 firstNewSequence)
{
    TimerEvent *next = nullptr;
    lnode_t *node = nullptr;
    LLIST_FOR_EACH(&internal->timerEvents, node)
    {
        TimerEvent *event = LLIST_GET_ENTRY(node, TimerEvent);
        if (event->dueTimeMS > nowMS || event->sequence >= firstNewSequence)
        {
            continue;
        }
        if (next == nullptr || event->dueTimeMS < next->dueTimeMS)
        {
            next = event;
        }
    }
    return next;
}

static void removeTimerEvent(TimerContextInternal *internal, TimerEvent *event)
{
    llist_remove(&internal->timerEvents, &event->node);
    memoryBlockManagerReleasePtr(&internal->timerEventManager, event);
}

/**
 * @brief Call every callback whose delay has passed, earliest first. Call this
 * once per frame.
 *
 * Callbacks can add and cancel timers. A timer added by a callback runs on the
 * next tick at the earliest, so a callback can safely repeat itself.
 *
 * @param[[in]] context timer context
 * @return RC_OK if successful
 */
rc_t prayTimerTick(TimerContext *context)
{
    TimerContextInternal *internal = context->internal;
    u64 nowMS = currentTimeMS();
    u64 firstNewSequence = internal->nextSequence;

    // Search again after every callback, since callbacks can change the list
    TimerEvent *event = nullptr;
    while ((event = findNextDueEvent(internal, nowMS, firstNewSequence)) != nullptr)
    {
        TimerCallback callback = event->callback;
        void *data = event->data;
        removeTimerEvent(internal, event);
        callback(data);
    }
    return RC_OK;
}

/**
 * @brief Call a function once after a delay. It is called from prayTimerTick.
 *
 * @param[[in]] context timer context
 * @param[[in]] delayMS delay in milliseconds
 * @param[[in]] callback function to call
 * @param[[in]] data passed to the callback (nullable). Must stay valid until then
 * @return RC_OK if successful
 *         RC_BAD_INPUT_ARG if the delay is negative or there is no callback
 *         RC_MEM_ALLOC_ERROR if can't allocate memory
 */
rc_t prayTimerDelayCallback(TimerContext *context, int delayMS, TimerCallback callback, void *data)
{
    if (delayMS < 0 || callback == nullptr)
    {
        return RC_BAD_INPUT_ARG;
    }

    TimerContextInternal *internal = context->internal;
    TimerEvent *event = memoryBlockManagerGetPtr(&internal->timerEventManager);
    if (event == nullptr)
    {
        return RC_MEM_ALLOC_ERROR;
    }

    event->dueTimeMS = currentTimeMS() + (u64)delayMS;
    event->sequence = internal->nextSequence++;
    event->callback = callback;
    event->data = data;
    llist_init_node(&event->node, event);
    llist_append(&internal->timerEvents, &event->node);
    return RC_OK;
}

/**
 * @brief Drop all pending timers without calling them
 */
rc_t prayTimerCancelAll(TimerContext *context)
{
    TimerContextInternal *internal = context->internal;
    while (!llist_is_empty(&internal->timerEvents))
    {
        removeTimerEvent(internal, LLIST_GET_ENTRY(internal->timerEvents.head, TimerEvent));
    }
    return RC_OK;
}
