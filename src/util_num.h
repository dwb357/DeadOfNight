/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/06/29 20:43:11 $
*  $Revision: 1.4 $
*/

#ifndef UTIL_NUM
#define UTIL_NUM

int number(int from, int to);
#define dice(a, b)	internal_dice(a, b, __FILE__, __LINE__)
int internal_dice(int count, int size, const char* file, int line);
int roll_drop(int count, int size, int drop);

#endif
