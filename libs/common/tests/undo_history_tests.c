#include "common_tests.h"
#include "tmem.h"
#include "undo_history.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>

static void add(UndoHistory *history, int value)
{
    CU_ASSERT_EQUAL(undoHistoryAdd(history, &value, sizeof(value)), RC_OK);
}

static int undo(UndoHistory *history)
{
    u64 size = 0;
    const int *value = undoHistoryUndo(history, &size);
    return value == NULL || size != sizeof(int) ? -1 : *value;
}

static int redo(UndoHistory *history)
{
    u64 size = 0;
    const int *value = undoHistoryRedo(history, &size);
    return value == NULL || size != sizeof(int) ? -1 : *value;
}

static void undoAndRedoWalkThroughStates(void)
{
    UndoHistory *history = undoHistoryNew(1024);
    CU_ASSERT_EQUAL(undo(history), -1);
    CU_ASSERT_EQUAL(undoHistoryAdd(history, NULL, 4), RC_BAD_INPUT_ARG);
    add(history, 1);
    CU_ASSERT_FALSE(undoHistoryCanUndo(history));
    add(history, 2);
    add(history, 2);
    add(history, 3);
    CU_ASSERT_EQUAL(undo(history), 2);
    CU_ASSERT_EQUAL(undo(history), 1);
    CU_ASSERT_EQUAL(undo(history), -1);
    CU_ASSERT_EQUAL(redo(history), 2);
    add(history, 9);
    CU_ASSERT_FALSE(undoHistoryCanRedo(history));
    CU_ASSERT_EQUAL(undo(history), 2);
    CU_ASSERT_EQUAL(redo(history), 9);
    undoHistoryClear(history);
    CU_ASSERT_FALSE(undoHistoryCanUndo(history));
    CU_ASSERT_PTR_NULL(undoHistoryFree(history));
}

static void oldStatesAreForgotten(void)
{
    u64 before = tMemGetStats().current;
    UndoHistory *history = undoHistoryNew(3 * sizeof(int));
    for (int i = 0; i < 10; i++)
    {
        add(history, i);
    }
    CU_ASSERT_EQUAL(undo(history), 8);
    CU_ASSERT_EQUAL(undo(history), 7);
    CU_ASSERT_EQUAL(undo(history), -1);
    undoHistoryFree(history);

    history = undoHistoryNew(1); // Too small for even one
    add(history, 1);
    add(history, 2);
    CU_ASSERT_FALSE(undoHistoryCanUndo(history));
    undoHistoryFree(history);
    CU_ASSERT_EQUAL(tMemGetStats().current, before);
}

void registerUndoHistoryTests(void)
{
    CU_pSuite suite = CU_add_suite("Undo history", NULL, NULL);
    CU_add_test(suite, "Undo and redo walk through states", undoAndRedoWalkThroughStates);
    CU_add_test(suite, "Old states are forgotten", oldStatesAreForgotten);
}
