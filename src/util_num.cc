/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*									  *
*  $Author: dwb $							  *
*  $Date: 1999/06/06 23:34:20 $						  *
*  $Revision: 1.6 $							  *
*/

#include "config.h"

#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "utils.h"
#include "utility.h"

/* creates a random number in interval [from;to] */
int number(int from, int to) 
{
    if (to - from + 1 )
	return((rand() % (to - from + 1)) + from);
    else
	return(from);
}

/* simulates dice roll */
int dice(int count, int size) 
{
    int r;
    int sum = 0;

    if(size <= 0) 
    {
	slog("Dice size <= 0!");
	return(0);
    }

    if(count <= 0)
    {
	slog("Dice count <= 0");
	return 0;
    }

    for (r = 0 ; r < count ; r++) 
	sum += number(1, size);

    return(sum);
}

int roll_drop(int count, int size, int drop)
{
    int		die[256];
    int		i, j, sum;
    
    for(i = 0 ; i < count ; ++i)
	die[i] = number(1, size);
    
    for(i = 0 ; i < count - 1 ; ++i)
	for(j = i + 1 ; j < count ; ++j)
	    if(die[i] < die[j])
	    {
		die[i] ^= die[j];
		die[j] ^= die[i];
		die[i] ^= die[j];
	    }
    
    for(sum = 0, i = 0 ; i < (count - drop) ; ++i)
	sum += die[i];
    
    return sum;
}
