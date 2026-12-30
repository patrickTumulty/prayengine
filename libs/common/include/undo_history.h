#ifndef UNDO_HISTORY_H
#define UNDO_HISTORY_H

#include "common_types.h"

/*
 * Undo and redo for anything that can be copied as a block of bytes. It keeps
 * the state after every change:
 *
 * undoHistoryAdd(history, &document, sizeof(document)); // Once at the start, and after every change
 *
 * u64 size;
 * const void *state = undoHistoryUndo(history, &size);  // NULL if there is nothing to undo
 *
 * Adding a state that is the same as the current one does nothing. So it is
 * fine to add one whenever a change could have ended, such as when a mouse
 * button is released.
 */
typedef struct UndoHistory UndoHistory;

// Forgets the oldest states when all of them together are larger than that. The current one is always kept.
UndoHistory *undoHistoryNew(u64 maxBytes);
// Returns NULL
UndoHistory *undoHistoryFree(UndoHistory *history);
void undoHistoryClear(UndoHistory *history);

// Everything that was undone can't be redone after this
rc_t undoHistoryAdd(UndoHistory *history, const void *state, u64 size);

// The state to go back to. It belongs to the history, and is valid until the next call that changes it.
const void *undoHistoryUndo(UndoHistory *history, u64 *size);
const void *undoHistoryRedo(UndoHistory *history, u64 *size);
bool undoHistoryCanUndo(const UndoHistory *history);
bool undoHistoryCanRedo(const UndoHistory *history);

#endif // UNDO_HISTORY_H
