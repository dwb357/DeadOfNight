#ifndef HEAP_H
#define HEAP_H

/*
**  Heap data structs
*
* Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:19 $
*  $Revision: 1.5.4.1 $
*/

struct StrHeapList {
    char *string;   /* the matching string */
    int  total;     /* total # of occurences */
};

struct StrHeap {
    int uniq;   /* number of uniq items in list */
    StrHeapList *str;   /* the list of strings and totals */
};

StrHeap* InitHeap(void);
void StringHeap(const char* string, StrHeap* heap);
void DisplayStringHeap(StrHeap* Heap, char_data* ch,
                       int type, int destroy);

#endif
