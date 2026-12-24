
#ifndef POINTER_LIST_H
#define POINTER_LIST_H

#include "array_list.h"
#include "common_types.h"

/*
 * Pointer specific helpers for crox array lists created with
 * array_list_init_ptr() or array_list_init_greedy_ptr().
 */

rc_t plistReduce(array_list_ptr_t plist);
rc_t plistShuffle(array_list_ptr_t plist);
rc_t plistShuffleRange(array_list_ptr_t plist, int start, int length);

/*
 * Simple comparator function pointer
 *  1 - Greater Than
 *  0 - Equal To 
 * -1 - Less Than
 */
typedef int(*Comparator)(void *p1, void *p2);
rc_t plistSort(array_list_ptr_t plist, Comparator comparator);

#endif // POINTER_LIST_H
