/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:19 $
*  $Revision: 1.4 $
*/

#ifndef __UTIL_TIME_H
#define __UTIL_TIME_H

#include <sys/time.h>
#include <stdio.h>

struct timeval timediff(struct timeval a, struct timeval b);
struct timeval timeadd(struct timeval a, struct timeval b);
double tv_double(struct timeval a);

struct time_record
{
    struct timeval	time;
    struct timeval	start;
    int			count;
    char*		name;
};

void tr_reset(struct time_record* rec, char* name);
void tr_start(struct time_record* rec);
void tr_end(struct time_record* rec);
double tr_average(struct time_record* rec);
void tr_dump_file(FILE* fp, struct time_record* rec, int count);
void tr_dump_char(struct char_data* ch, struct time_record* rec, int count);

#endif
