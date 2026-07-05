
#include "common_tests.h"
#include "common_utils.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <float.h>
#include <stdint.h>
#include <stdio.h>

typedef struct
{
    int i;
    int j;
    int product;
} TestStruct;

void commonUtilsStructMatrixAllocateTest(void)
{
    int height = 10;
    int width = 20;

    TestStruct **mat = (TestStruct **)allocateMatrix(height, width, sizeof(TestStruct));
    CU_ASSERT_PTR_NOT_NULL_FATAL(mat);

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            TestStruct *ts = &mat[i][j];
            ts->i = i;
            ts->j = j;
            ts->product = i * j;
        }
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            TestStruct *ts = &mat[i][j];
            CU_ASSERT_PTR_EQUAL_FATAL(ts->i, i);
            CU_ASSERT_PTR_EQUAL_FATAL(ts->j, j);
            CU_ASSERT_PTR_EQUAL_FATAL(ts->product, i * j);
        }
    }

    tmemfree((void *)mat);

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void commonUtilsMatrixAllocateTest(void)
{
    int height = 10;
    int width = 20;

    void *ptr = allocateMatrix(height, width, sizeof(int));
    printf("%p\n", ptr);
    int **mat = (int **)ptr;
    printf("%p\n", mat);

    CU_ASSERT_PTR_NOT_NULL_FATAL(mat);

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            mat[i][j] = i * j;
        }
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            CU_ASSERT_PTR_EQUAL_FATAL(mat[i][j], i * j);
        }
    }

    printf("%p\n", ptr);

    tmemfree(ptr);

    auto stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

void registerUtilsTests(void)
{
    CU_pSuite pSuite = nullptr;

    pSuite = CU_add_suite("Common Utils Tests", nullptr, nullptr);
    if (nullptr == pSuite)
    {
        CU_cleanup_registry();
        return;
    }

    if (nullptr == CU_add_test(pSuite, "Matrix Allocate Test (int)", commonUtilsMatrixAllocateTest) ||
        nullptr == CU_add_test(pSuite, "Matrix Allocate Test (struct)", commonUtilsStructMatrixAllocateTest))
    {
        CU_cleanup_registry();
        return;
    }
}
