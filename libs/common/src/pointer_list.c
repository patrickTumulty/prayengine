
#include "pointer_list.h"
#include "array_list.h"
#include "common_types.h"
#include "common_utils.h"
#include "logging_facade.h"
#include <stdlib.h>
#include <common_random.h>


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
