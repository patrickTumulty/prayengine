
#include "pointer_list.h"
#include "array_list.h"
#include "common_types.h"
#include "common_utils.h"
#include "logging_facade.h"
#include <common_random.h>
#include <stdlib.h>


Rc plistNew(PList *plist, int length)
{
    return alistNew(plist, length, sizeof(u64));
}

Rc plistAppend(PList *plist, const void *ptr)
{
    u64 temp = (u64) ptr;
    return alistAppend(plist, &temp);
}

Rc plistResize(PList *plist, int length)
{
    return alistResize(plist, length);
}

Rc plistClear(PList *plist)
{
    return alistClear(plist);
}

void *plistGet(PList *plist, int index)
{
    u64 *ptr = alistGet(plist, index);
    if (ptr == nullptr)
    {
        return nullptr;
    }
    return (void *) *ptr;
}

Rc plistSet(PList *plist, int index, const void *ptr)
{
    u64 temp = (u64) ptr;
    return alistSet(plist, index, &temp);
}

u32 plistLength(PList *plist)
{
    return alistLength(plist);
}

void plistFree(PList *plist)
{
    return alistFree(plist);
}

/**
 * @brief remove all nullptr elements and resize the array
 *
 * @param[[in,out]] plist pointer list 
 * @return RC_OK if successful  
 */
Rc plistReduce(PList *plist)
{
    if (plist->length == 0)
    {
        return RC_OK;
    }
    int i = 0;
    int end = plist->length - 1;
    while (i < plist->length)
    {
        void *ptr = plistGet(plist, i);
        if (ptr == nullptr && i < end)
        {
            plistSet(plist, i, plistGet(plist, end));
            end--;
        }
        else
        {
            i++;
        }
    }
    return plistResize(plist, end + 1);
}

Rc plistShuffle(PList *plist)
{
    return plistShuffleRange(plist, 0, plist->length);
}

Rc plistShuffleRange(PList *plist, int start, int length)
{
    length = MIN(length, plist->length - start);
    for (int i = length - 1; i > 0; i--)
    {
        int idx = randomInt(0, i + 1) + start;
        void *tmp = plistGet(plist, i + start);
        plistSet(plist, i + start, plistGet(plist, idx));
        plistSet(plist, idx, tmp);
    }
    return RC_OK;
}

static void plistQuickSort(PList *plist, int low, int high, Comparator comparator)
{
    if (low >= high)
    {
        return;
    }

    void *pivot = plistGet(plist, high);
    int i = low - 1;

    for (int j = low; j < high; j++)
    {
        if (comparator(plistGet(plist, j), pivot) >= 0)
        {
            continue;
        }
        i++;
        void *tmp = plistGet(plist, i);
        plistSet(plist, i, plistGet(plist, j));
        plistSet(plist, j, tmp);
    }

    int pi = i + 1;

    void *tmp = plistGet(plist, pi);
    plistSet(plist, pi, plistGet(plist, high));
    plistSet(plist, high, tmp);

    plistQuickSort(plist, low, pi - 1, comparator);
    plistQuickSort(plist, pi + 1, high, comparator);
}

Rc plistSort(PList *plist, Comparator comparator)
{
    plistQuickSort(plist, 0, plist->length - 1, comparator);
    return RC_OK;
}
