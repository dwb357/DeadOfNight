#ifndef __UTIL_TIME_H
#define __UTIL_TIME_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/01/18 15:54:52 $
*  $Revision: 1.8 $
*/

#include <sys/time.h>
#include <cstdio>

timeval timediff(timeval a, timeval b);
timeval timeadd(timeval a, timeval b);
double tv_double(timeval a);

struct time_record {
    timeval	time;
    timeval	start;
    int			count;
    char*		name;
};

void tr_reset(time_record* rec, char* name);
void tr_start(time_record* rec);
void tr_end(time_record* rec);
double tr_average(time_record* rec);
void tr_dump_file(FILE* fp, time_record* rec, int count);
void tr_dump_char(char_data* ch, time_record* rec, int count);

#endif
