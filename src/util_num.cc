/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*									  *
*  $Author: smith $							  *
*  $Date: 2002/11/09 05:15:01 $						  *
*  $Revision: 1.14 $							  *
*/

#include "system.h"

#ifdef USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "utility.h"

/* creates a random number in interval [from;to] */
int number(int from, int to) {
    int range = to - from + 1;

    if(range > 0)
	return rand() % range + from;
    else
        return from;
}

/* simulates dice roll */
int internal_dice(int count, int size, const char* file, int line) {
    int r;
    int sum = 0;

    if(size <= 0) {
        print_log("%s: %d: Dice size == %d", file, line, size);
        return 0;
    }

    if(count <= 0) {
        print_log("%s: %d: Dice count == %d", file, line, count);
        return 0;
    }

    for (r = 0 ; r < count ; r++)
        sum += number(1, size);

    return sum;
}

int roll_drop(int count, int size, int drop) {
    int		die[256];
    int		i, j, sum;

    for(i = 0 ; i < count ; ++i)
        die[i] = number(1, size);

    for(i = 0 ; i < count - 1 ; ++i)
        for(j = i + 1 ; j < count ; ++j)
            if(die[i] < die[j]) {
                die[i] ^= die[j];
                die[j] ^= die[i];
                die[i] ^= die[j];
            }

    for(sum = 0, i = 0 ; i < (count - drop) ; ++i)
        sum += die[i];

    return sum;
}
