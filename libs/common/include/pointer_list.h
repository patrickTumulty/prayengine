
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

/*
 * Simple comparator function pointer
 *  1 - Greater Than
 *  0 - Equal To 
 * -1 - Less Than
 */
typedef int(*Comparator)(void *p1, void *p2);
Rc plistSort(PList *plist, Comparator comparator);

#endif // POINTER_LIST_H
