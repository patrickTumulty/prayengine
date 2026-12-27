
#include "prayevents.h"
#include "array_list.h"
#include "common_types.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "pointer_map.h"
#include "standard_array_list.h"
#include "tmem.h"
#include <inttypes.h>

typedef struct
{
    lnode_t lnode;
    bool consumed;
} EventInternal;

#define GET_INTERNAL(EVENT) ((EventInternal *)event->internal)

typedef struct
{
    llist_t pendingList;
    llist_t freeList;
    u32 eventID;
    u32 eventDataSize;
} EventQueueContainer;

static PMap eventListenersMap;
static bool initialized = false;
static u32 activePosts = 0; // Above 1 when a handler posts another event
static llist_t freeEvents = {};
static llist_t pendingEvents = {};

void prayEventConsume(Event *event)
{
    EventInternal *internal = GET_INTERNAL(event);
    internal->consumed = true;
}

static bool prayEventIsConsumed(Event *event)
{
    EventInternal *internal = GET_INTERNAL(event);
    return internal->consumed;
}

rc_t prayEventsInit()
{
    if (initialized)
    {
        return RC_ALREADY_DONE;
    }
    rc_t rc = pmapNew(&eventListenersMap);
    if (rc != RC_OK)
    {
        return rc;
    }
    initialized = true;
    return RC_OK;
}

rc_t cleanupListenersMap()
{
    rc_t rc = RC_OK;
    u32 *keys = tmemcalloc(1, sizeof(u32) * eventListenersMap.size);
    if (keys == nullptr)
    {
        return RC_MEM_ALLOC_ERROR;
    }
    u32 keysCount = 0;
    rc = pmapGetKeys(&eventListenersMap, keys, eventListenersMap.size, &keysCount);
    if (rc != RC_OK)
    {
        goto EXIT;
    }
    for (int i = 0; i < keysCount; i++)
    {
        array_list_ptr_t listenersList = pmapGet(&eventListenersMap, keys[i]);
        array_list_free(listenersList);
    }
    rc = pmapFree(&eventListenersMap);
EXIT:
    tmemfree(keys);
    return rc;
}

rc_t cleanupEventQueues()
{
    lnode_t *lnode = nullptr;
    while ((lnode = llist_pop_front(&freeEvents)) != nullptr)
    {
        Event *event = lnode->data;
        tmemfree(event);
    }
    while ((lnode = llist_pop_front(&pendingEvents)) != nullptr)
    {
        Event *event = lnode->data;
        tmemfree(event);
    }
    return RC_OK;
}

rc_t prayEventsDestroy()
{
    cleanupListenersMap();

    cleanupEventQueues();

    initialized = false;

    return RC_OK;
}

rc_t prayEventsRegisterHandler(u32 eventID, EventHandlerCallback callback)
{
    // TODO(ptumulty): Ensure duplicate callbacks can't get added
    array_list_ptr_t listenersList = pmapGet(&eventListenersMap, eventID);
    if (listenersList == nullptr)
    {
        rc_t rc = array_list_init_ptr(&listenersList, 0);
        if (rc != RC_OK)
        {
            return rc;
        }
        rc = pmapPut(&eventListenersMap, eventID, listenersList);
        if (rc != RC_OK)
        {
            array_list_free(listenersList);
            return rc;
        }
    }
    return array_list_append_ptr(listenersList, callback);
}

static void removeEmptyListenerSlots(array_list_ptr_t listenersList)
{
    i32 length = array_list_get_length(listenersList);
    i32 kept = 0;
    for (i32 i = 0; i < length; i++)
    {
        void *callback = array_list_get_ptr(listenersList, i);
        if (callback != nullptr)
        {
            array_list_set_ptr(listenersList, kept++, callback);
        }
    }
    if (kept < length)
    {
        array_list_resize(listenersList, kept);
    }
}

/**
 * @brief Unregister an event handler. Safe to call from inside a handler.
 *
 * @param[[in]] eventID event ID
 * @param[[in]] callback handler
 * @return RC_OK if successful, RC_NOT_FOUND if the handler isn't registered
 */
rc_t prayEventsUnregisterHandler(u32 eventID, EventHandlerCallback callback)
{
    array_list_ptr_t listenersList = pmapGet(&eventListenersMap, eventID);
    if (listenersList == nullptr || callback == nullptr)
    {
        return RC_NOT_FOUND;
    }
    for (int i = 0; i < array_list_get_length(listenersList); i++)
    {
        if (array_list_get_ptr(listenersList, i) == callback)
        {
            // The slot is only emptied here, because prayEventsPostEvent may be
            // looping over this list. The next post removes it.
            return array_list_set_ptr(listenersList, i, nullptr);
        }
    }
    return RC_NOT_FOUND;
}

void addEventToFreeList(Event *event)
{
    EventInternal *internal = GET_INTERNAL(event);
    internal->consumed = false;
    lnode_t *removed = llist_remove(&pendingEvents, &internal->lnode);
    if (removed == nullptr)
    {
        lfLogWarn("Freeing an event that was not present in the pending list: weird");
    }
    llist_append(&freeEvents, &internal->lnode);
}

/**
 * @brief Call the handlers of an event in the order they were registered, until
 * one consumes it. Handlers can register and unregister handlers: a new handler
 * is first called for the next event, and a removed one isn't called again.
 *
 * @param[[in]] event event from prayEventsGetEvent. Don't use it after this call
 * @return RC_OK if successful, RC_NOT_FOUND if the event has no handlers
 */
rc_t prayEventsPostEvent(Event *event)
{
    array_list_ptr_t listenersList = pmapGet(&eventListenersMap, event->eventID);
    if (listenersList == nullptr)
    {
        addEventToFreeList(event);
        return RC_NOT_FOUND; // No listeners registered for this event
    }

    if (activePosts == 0)
    {
        removeEmptyListenerSlots(listenersList);
    }

    activePosts++;
    bool handlerFound = false;
    i32 listenersCount = array_list_get_length(listenersList);
    for (i32 i = 0; i < listenersCount; i++)
    {
        EventHandlerCallback callback = array_list_get_ptr(listenersList, i);
        if (callback == nullptr)
        {
            continue;
        }
        handlerFound = true;
        callback(event);
        if (prayEventIsConsumed(event))
        {
            break;
        }
    }
    activePosts--;

    addEventToFreeList(event);
    return handlerFound ? RC_OK : RC_NOT_FOUND;
}

Event *createNewEvent(u32 eventID, u32 eventDataSize)
{
    u64 size = sizeof(Event) + sizeof(EventInternal) + eventDataSize;
    void *ptr = tmemcalloc(1, size);
    if (ptr == nullptr)
    {
        return nullptr;
    }
    Event *event = ptr;
    event->eventID = eventID;
    ptr += sizeof(Event);
    event->internal = ptr;
    EventInternal *eventInternal = (EventInternal *)event->internal;
    llist_init_node(&eventInternal->lnode, event);
    if (eventDataSize > 0)
    {
        ptr += sizeof(EventInternal);
        event->eventDataLen = eventDataSize;
        event->eventData = ptr;
    }
    return event;
}

/**
 * @brief Get an event pointer from the pray event manager. This function will
 * allocate new events as needed, but will otherwise hold on to previously used
 * poitners for reuse.
 *
 * @param[[in]] eventID event ID
 * @param[[in]] eventDataSize event attached data size
 * @return event pointer or nullptr if error
 */
Event *prayEventsGetEvent(u32 eventID, u32 eventDataSize)
{
    Event *event = nullptr;
    lnode_t *lnode = llist_pop_front(&freeEvents);
    if (lnode != nullptr)
    {
        event = (Event *)lnode->data;
        if (event->eventDataLen < eventDataSize)
        {
            tmemfree(event);
            event = createNewEvent(eventID, eventDataSize);
        }
        else
        {
            event->eventID = eventID;
        }
    }
    else
    {
        event = createNewEvent(eventID, eventDataSize);
        if (event == nullptr)
        {
            return nullptr;
        }
    }
    EventInternal *internal = GET_INTERNAL(event);
    llist_append(&pendingEvents, &internal->lnode);
    return event;
}
