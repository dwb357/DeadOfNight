#ifndef UTIL_NUM
#define UTIL_NUM

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

int number(int from, int to);
#define dice(a, b)	internal_dice(a, b, __FILE__, __LINE__)
int internal_dice(int count, int size, const char* file, int line);
int roll_drop(int count, int size, int drop);

#endif
