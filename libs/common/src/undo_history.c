#include "undo_history.h"
#include "tmem.h"
#include <string.h>

typedef struct State State;

struct State
{
    State *older;
    State *newer;
    u64 size;
    u8 bytes[];
};

struct UndoHistory
{
    State *oldest;
    State *current;
    u64 bytes;
    u64 maxBytes;
};

UndoHistory *undoHistoryNew(u64 maxBytes)
{
    UndoHistory *history = tmemcalloc(1, sizeof(UndoHistory));
    if (history != NULL)
    {
        history->maxBytes = maxBytes;
    }
    return history;
}

static void freeNewerThan(UndoHistory *history, State *state)
{
    State *next = state->newer;
    state->newer = NULL;
    while (next != NULL)
    {
        State *newer = next->newer;
        history->bytes -= next->size;
        tmemfree(next);
        next = newer;
    }
}

void undoHistoryClear(UndoHistory *history)
{
    if (history->oldest != NULL)
    {
        freeNewerThan(history, history->oldest);
        tmemfree(history->oldest);
    }
    history->oldest = NULL;
    history->current = NULL;
    history->bytes = 0;
}

UndoHistory *undoHistoryFree(UndoHistory *history)
{
    if (history != NULL)
    {
        undoHistoryClear(history);
        tmemfree(history);
    }
    return NULL;
}

static void forgetOldest(UndoHistory *history)
{
    while (history->bytes > history->maxBytes && history->oldest != history->current)
    {
        State *oldest = history->oldest;
        history->oldest = oldest->newer;
        history->oldest->older = NULL;
        history->bytes -= oldest->size;
        tmemfree(oldest);
    }
}

/**
 * @return RC_OK, RC_BAD_INPUT_ARG without a state, or RC_MEM_ALLOC_ERROR
 */
rc_t undoHistoryAdd(UndoHistory *history, const void *state, u64 size)
{
    if (state == NULL)
    {
        return RC_BAD_INPUT_ARG;
    }
    State *current = history->current;
    if (current != NULL && current->size == size && memcmp(current->bytes, state, size) == 0)
    {
        return RC_OK;
    }
    State *added = tmemmalloc(sizeof(State) + size);
    if (added == NULL)
    {
        return RC_MEM_ALLOC_ERROR;
    }
    *added = (State){.older = current, .size = size};
    memcpy(added->bytes, state, size);
    if (current == NULL)
    {
        history->oldest = added;
    }
    else
    {
        freeNewerThan(history, current);
        current->newer = added;
    }
    history->current = added;
    history->bytes += size;
    forgetOldest(history);
    return RC_OK;
}

bool undoHistoryCanUndo(const UndoHistory *history)
{
    return history->current != NULL && history->current->older != NULL;
}

bool undoHistoryCanRedo(const UndoHistory *history)
{
    return history->current != NULL && history->current->newer != NULL;
}

const void *undoHistoryUndo(UndoHistory *history, u64 *size)
{
    if (!undoHistoryCanUndo(history))
    {
        return NULL;
    }
    history->current = history->current->older;
    *size = history->current->size;
    return history->current->bytes;
}

const void *undoHistoryRedo(UndoHistory *history, u64 *size)
{
    if (!undoHistoryCanRedo(history))
    {
        return NULL;
    }
    history->current = history->current->newer;
    *size = history->current->size;
    return history->current->bytes;
}
