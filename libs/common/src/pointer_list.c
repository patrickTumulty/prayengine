
#include "pointer_list.h"
#include "array_list.h"
#include "common_types.h"
#include "common_utils.h"
#include "common_random.h"
#include <stdlib.h>


/**
 * @brief remove all nullptr elements and resize the array
 *
 * @param[[in,out]] plist pointer list 
 * @return RC_OK if successful  
 */
rc_t plistReduce(array_list_ptr_t plist)
{
    if (array_list_get_length(plist) == 0)
    {
        return RC_OK;
    }
    int i = 0;
    int end = array_list_get_length(plist) - 1;
    while (i < array_list_get_length(plist))
    {
        void *ptr = array_list_get_ptr(plist, i);
        if (ptr == nullptr && i < end)
        {
            array_list_set_ptr(plist, i, array_list_get_ptr(plist, end));
            end--;
        }
        else
        {
            i++;
        }
    }
    return array_list_resize(plist, end + 1);
}

rc_t plistShuffle(array_list_ptr_t plist)
{
    return plistShuffleRange(plist, 0, array_list_get_length(plist));
}

rc_t plistShuffleRange(array_list_ptr_t plist, int start, int length)
{
    length = MIN(length, array_list_get_length(plist) - start);
    for (int i = length - 1; i > 0; i--)
    {
        int idx = randomInt(0, i + 1) + start;
        void *tmp = array_list_get_ptr(plist, i + start);
        array_list_set_ptr(plist, i + start, array_list_get_ptr(plist, idx));
        array_list_set_ptr(plist, idx, tmp);
    }
    return RC_OK;
}

static void plistQuickSort(array_list_ptr_t plist, int low, int high, Comparator comparator)
{
    if (low >= high)
    {
        return;
    }

    void *pivot = array_list_get_ptr(plist, high);
    int i = low - 1;

    for (int j = low; j < high; j++)
    {
        if (comparator(array_list_get_ptr(plist, j), pivot) >= 0)
        {
            continue;
        }
        i++;
        void *tmp = array_list_get_ptr(plist, i);
        array_list_set_ptr(plist, i, array_list_get_ptr(plist, j));
        array_list_set_ptr(plist, j, tmp);
    }

    int pi = i + 1;

    void *tmp = array_list_get_ptr(plist, pi);
    array_list_set_ptr(plist, pi, array_list_get_ptr(plist, high));
    array_list_set_ptr(plist, high, tmp);

    plistQuickSort(plist, low, pi - 1, comparator);
    plistQuickSort(plist, pi + 1, high, comparator);
}

rc_t plistSort(array_list_ptr_t plist, Comparator comparator)
{
    plistQuickSort(plist, 0, array_list_get_length(plist) - 1, comparator);
    return RC_OK;
}
