/*
*									  *
*  $Author: thrytis $							  *
*  $Date: 1995/04/29 08:09:09 $						  *
*  $Revision: 2.30 $							  *
*/

#include <sys/time.h>
#include <stdio.h>

#include "config.h"
#include "structs.h"
#include "comm.h"
#include "util_str.h"
#include "util_time.h"

struct timeval timediff(struct timeval a, struct timeval b)
{
    a.tv_usec -= b.tv_usec;
    while(a.tv_usec < 0)
    {
	a.tv_usec += 1000000;
	a.tv_sec -= 1;
    }

    if((a.tv_sec -= b.tv_sec) < 0)
    {
	a.tv_sec = 0;
	a.tv_usec = 0;
    }

    return a;
}


struct timeval timeadd(struct timeval a, struct timeval b)
{
    a.tv_usec += b.tv_usec;
    a.tv_sec += b.tv_sec;

    while(a.tv_usec > 1000000)
    {
	a.tv_usec -= 1000000;
	a.tv_sec += 1;
    }

    return a;
}

double tv_double(struct timeval a)
{
    return (double) a.tv_sec + (double) a.tv_usec / 1000000.;
}

void tr_reset(struct time_record* rec, char* name)
{
    timerclear(&rec->time);
    rec->count = 0;
    if(name)
	rec->name = strdup(name);
}

void tr_start(struct time_record* rec)
{
    gettimeofday(&rec->start, NULL);
}

void tr_end(struct time_record* rec)
{
    struct timeval	end;

    gettimeofday(&end, NULL);
    end = timediff(end, rec->start);
    rec->time = timeadd(rec->time, end);
    rec->count++;
}

double tr_average(struct time_record* rec)
{
    if(rec->count)
	return tv_double(rec->time) / (double) rec->count;
    else
	return 0.;
}

void tr_dump_char(struct char_data* ch, struct time_record* rec, int count)
{
    char	buf[256];
    int		i;
    
    for(i = 0 ; i < count ; ++rec, ++i)
    {
	sprintf(buf, "%-12s%5.3f%7d%s",
		rec->name, tr_average(rec), rec->count,
		(i % 2) ? "\n\r" : "      ");
	send_to_char(buf, ch);
    }
    if(i % 2)
	send_to_char("\n\r", ch);
}
