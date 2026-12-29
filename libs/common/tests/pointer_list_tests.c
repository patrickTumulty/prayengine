
#include "array_list.h"
#include "common_tests.h"
#include "common_types.h"
#include "pointer_list.h"
#include "standard_array_list.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <string.h>
#include <sys/types.h>

int setup(void)
{
    tMemInit();
    return 0;
}

int teardown(void)
{
    tMemDestroy();
    return 0;
}

typedef struct
{
    u64 arg1;
    u64 arg2;
    u64 arg3;
    u64 arg4;
    u64 arg5;
} TestStruct;

void plistTest(void)
{
    TestStruct *structs[5];

    for (int i = 0; i < 5; i++)
    {
        TestStruct *ts = tmemcalloc(1, sizeof(TestStruct));
        structs[i] = ts;
        ts->arg1 = 1UL * i;
        ts->arg2 = 2UL * i;
        ts->arg3 = 3UL * i;
        ts->arg4 = 4UL * i;
        ts->arg5 = 5UL * i;
    }

    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 5);

    CU_ASSERT_EQUAL(array_list_get_element_size(plist), sizeof(void *));
    CU_ASSERT_EQUAL(array_list_get_length(plist), 5);

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        void *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NULL(ptr);
    }

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        rc_t rc = array_list_set_ptr(plist, i, structs[i]);
        CU_ASSERT_EQUAL(rc, RC_OK);
    }

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        TestStruct *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        CU_ASSERT_PTR_EQUAL(ptr, structs[i]);
        CU_ASSERT_EQUAL(ptr->arg1, 1UL * i);
        CU_ASSERT_EQUAL(ptr->arg2, 2UL * i);
        CU_ASSERT_EQUAL(ptr->arg3, 3UL * i);
        CU_ASSERT_EQUAL(ptr->arg4, 4UL * i);
        CU_ASSERT_EQUAL(ptr->arg5, 5UL * i);
    }

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        TestStruct *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        tmemfree(ptr);
        rc_t rc = array_list_set_ptr(plist, i, NULL);
        CU_ASSERT_EQUAL(rc, RC_OK);
    }

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        void *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NULL(ptr);
    }

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistAppendTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 0);

    CU_ASSERT_EQUAL(array_list_get_length(plist), 0);

    TestStruct structs[3] = {0};
    for (int i = 0; i < 3; i++)
    {
        structs[i].arg1 = 1UL * i;
        structs[i].arg2 = 2UL * i;
    }

    for (int i = 0; i < 3; i++)
    {
        rc_t rc = array_list_append_ptr(plist, &structs[i]);
        CU_ASSERT_EQUAL(rc, RC_OK);
        CU_ASSERT_EQUAL(array_list_get_length(plist), i + 1);
    }

    for (int i = 0; i < 3; i++)
    {
        TestStruct *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_EQUAL(ptr, &structs[i]);
        CU_ASSERT_EQUAL(ptr->arg1, 1UL * i);
        CU_ASSERT_EQUAL(ptr->arg2, 2UL * i);
    }

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistResizeTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 5);

    TestStruct structs[3] = {0};
    for (int i = 0; i < 3; i++)
    {
        structs[i].arg1 = 10UL * i;
        array_list_set_ptr(plist, i, &structs[i]);
    }

    rc_t rc = array_list_resize(plist, 10);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 10);

    for (int i = 0; i < 3; i++)
    {
        TestStruct *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_EQUAL(ptr, &structs[i]);
        CU_ASSERT_EQUAL(ptr->arg1, 10UL * i);
    }

    for (int i = 3; i < 10; i++)
    {
        void *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NULL(ptr);
    }

    rc = array_list_resize(plist, 2);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 2);

    for (int i = 0; i < 2; i++)
    {
        TestStruct *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_EQUAL(ptr, &structs[i]);
    }

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistClearTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 5);

    TestStruct structs[3] = {0};
    for (int i = 0; i < 3; i++)
    {
        structs[i].arg1 = 20UL * i;
        array_list_set_ptr(plist, i, &structs[i]);
    }

    for (int i = 0; i < 3; i++)
    {
        void *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
    }

    rc_t rc = array_list_clear(plist);
    CU_ASSERT_EQUAL(rc, RC_OK);

    for (int i = 0; i < array_list_get_length(plist); i++)
    {
        void *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NULL(ptr);
    }

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistLengthTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 5);

    CU_ASSERT_EQUAL(array_list_get_length(plist), 5);

    array_list_resize(plist, 10);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 10);

    array_list_resize(plist, 0);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 0);

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

int intComparator(void *a, void *b)
{
    int *ia = (int *)a;
    int *ib = (int *)b;

    if (*ia > *ib)
    {
        return 1;
    }
    if (*ia < *ib)
    {
        return -1;
    }
    return 0;
}

void plistSortTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 5);

    int values[] = {5, 2, 8, 1, 9};
    int expected[] = {1, 2, 5, 8, 9};

    for (int i = 0; i < 5; i++)
    {
        array_list_set_ptr(plist, i, &values[i]);
    }

    rc_t rc = plistSort(plist, intComparator);
    CU_ASSERT_EQUAL(rc, RC_OK);

    for (int i = 0; i < 5; i++)
    {
        int *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        CU_ASSERT_EQUAL(*ptr, expected[i]);
    }

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistShuffleTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 10);

    int values[10];
    for (int i = 0; i < 10; i++)
    {
        values[i] = i;
        array_list_set_ptr(plist, i, &values[i]);
    }

    rc_t rc = plistShuffle(plist);
    CU_ASSERT_EQUAL(rc, RC_OK);

    bool allSame = true;
    for (int i = 0; i < 10; i++)
    {
        int *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        if (*ptr != i)
        {
            allSame = false;
            break;
        }
    }

    CU_ASSERT_EQUAL(allSame, false);

    // Re-init
    for (int i = 0; i < 10; i++)
    {
        array_list_set_ptr(plist, i, &values[i]);
    }

    rc = plistShuffleRange(plist, 2, 5);
    CU_ASSERT_EQUAL(rc, RC_OK);

    allSame = true;
    for (int i = 0; i < 2; i++)
    {
        int *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        if (*ptr != i)
        {
            allSame = false;
            break;
        }
    }

    CU_ASSERT_EQUAL(allSame, true);

    allSame = true;
    for (int i = 2; i < 7; i++)
    {
        int *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        if (*ptr != i)
        {
            allSame = false;
            break;
        }
    }

    CU_ASSERT_EQUAL(allSame, false);

    allSame = true;
    for (int i = 7; i < 10; i++)
    {
        int *ptr = array_list_get_ptr(plist, i);
        CU_ASSERT_PTR_NOT_NULL(ptr);
        if (*ptr != i)
        {
            allSame = false;
            break;
        }
    }

    CU_ASSERT_EQUAL(allSame, true);

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistEdgeCasesTest(void)
{
    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 0);

    CU_ASSERT_EQUAL(array_list_get_length(plist), 0);

    void *ptr = array_list_get_ptr(plist, 0);
    CU_ASSERT_PTR_NULL(ptr);

    rc_t rc = array_list_set_ptr(plist, 0, NULL);
    CU_ASSERT_EQUAL(rc, RC_BAD_INPUT_ARG);

    rc = plistReduce(plist);
    CU_ASSERT_EQUAL(rc, RC_OK);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 0);

    rc = plistSort(plist, intComparator);
    CU_ASSERT_EQUAL(rc, RC_OK);

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void plistReduceTest(void)
{
    TestStruct structs[5] = {0};
    for (int i = 0; i < 5; i++)
    {
        TestStruct *ts = &structs[i];
        ts->arg1 = 1UL * i;
        ts->arg2 = 2UL * i;
        ts->arg3 = 3UL * i;
        ts->arg4 = 4UL * i;
        ts->arg5 = 5UL * i;
    }

    array_list_ptr_t plist = NULL;
    array_list_init_ptr(&plist, 6);

    array_list_set_ptr(plist, 0, &structs[0]);
    array_list_set_ptr(plist, 1, &structs[1]);
    array_list_set_ptr(plist, 2, NULL);
    array_list_set_ptr(plist, 3, &structs[2]);
    array_list_set_ptr(plist, 4, NULL);
    array_list_set_ptr(plist, 5, NULL);

    CU_ASSERT_EQUAL(array_list_get_length(plist), 6);
    plistReduce(plist);
    CU_ASSERT_EQUAL(array_list_get_length(plist), 3);

    TestStruct *ts0 = array_list_get_ptr(plist, 0);
    CU_ASSERT_PTR_EQUAL(ts0, &structs[0]);
    TestStruct *ts1 = array_list_get_ptr(plist, 1);
    CU_ASSERT_PTR_EQUAL(ts1, &structs[1]);
    TestStruct *ts2 = array_list_get_ptr(plist, 2);
    CU_ASSERT_PTR_EQUAL(ts2, &structs[2]);

    array_list_free(plist);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void registerPointerListTests(void)
{
    CU_pSuite suite = CU_add_suite("Pointer List Tests", setup, teardown);
    CU_add_test(suite, "PList test", plistTest);
    CU_add_test(suite, "PList Append test", plistAppendTest);
    CU_add_test(suite, "PList Resize test", plistResizeTest);
    CU_add_test(suite, "PList Clear test", plistClearTest);
    CU_add_test(suite, "PList Length test", plistLengthTest);
    CU_add_test(suite, "PList Sort test", plistSortTest);
    CU_add_test(suite, "PList Shuffle test", plistShuffleTest);
    CU_add_test(suite, "PList Edge Cases test", plistEdgeCasesTest);
    CU_add_test(suite, "PList Reduce test", plistReduceTest);
}
