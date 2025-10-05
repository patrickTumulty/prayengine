
#ifndef POINTER_LIST_H
#define POINTER_LIST_H

#include "array_list.h"

typedef AList PList;

Rc plistNew(PList *plist, int length);
Rc plistAppend(PList *plist, const void *ptr);
Rc plistResize(PList *plist, int length);
Rc plistClear(PList *plist);
void *plistGet(PList *plist, int index);
Rc plistSet(PList *plist, int index, const void *ptr);
u32 plistLength(PList *plist);
void plistFree(PList *plist);
Rc plistReduce(PList *plist);
Rc plistShuffle(PList *plist);
Rc plistShuffleRange(PList *plist, int start, int length);

#endif // POINTER_LIST_H
