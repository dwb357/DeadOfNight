/*
*  $Author: dwb $
*  $Date: 1996/02/22 03:28:45 $
*  $Revision: 1.11 $
*/

#include "config.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "ringlog.h"
#include "util_mem.h"

#define RL_COUNT	4096

static ring_log_t	*RingLog;

void ring_init(void)
{
#if defined(RL_COUNT) && RL_COUNT > 0
    RingLog = ring_create(RL_COUNT);
#endif
}

ring_log_t*	ring_create(size_t size)
{
    ring_log_t*	log;
    
    CREATE(log, ring_log_t, 1);
    log->size = size;
    log->next = 0;
    CREATE(log->lines, char, size);
    log->lines[log->size - 1] = 0;
    return log;
}

void ring_log(ring_log_t* log, const char* fmt, ...)
{
    va_list	args;
    char 	buf[256];
    char*	ptr;
    char*	end;
    bool	formatted = false;
    
    if(!log)
	log = RingLog;
    if(!log)
	return;
  
    /* copy bytes until we run into a format character */
    ptr = log->lines + log->next;
    end = log->lines + log->size - 1;
    while(*fmt)
    {
	if(!formatted && *fmt == '%')
	{
	    // if there's room, just printf into the ringlog directly
	    if((size_t) (end - ptr) >= sizeof(buf))
	    {
		va_start(args, fmt);
		vsnprintf(ptr, end - ptr, fmt, args);
		va_end(args);
		while(*ptr)	// skip over what we just put in
		    ptr++;
		break;
	    }

	    va_start(args, fmt);
	    vsnprintf(buf, sizeof(buf), fmt, args);
	    va_end(args);
	    fmt = buf;
	    formatted = true;
	}
	
	*ptr++ = *fmt++;

	if(ptr >= end)		// if ran out of room, wrap around
	    ptr = log->lines;
    }

    *ptr = 0;
    log->next = ptr - log->lines;
}

void rl_dump(ring_log_t* log)
{
    if(!log)
	log = RingLog;
    if(!log)
	return;
    
  fprintf(stderr, ">>>>> Dumping Ring Log <<<<<\n");

  /* dump the last half, (ie., oldest) portion of the buffer */
  fprintf(stderr, "%s", log->lines + log->next + 1);

  /* dump the first half, (ie., more recent) portion of the buffer */
  fprintf(stderr, "%s", log->lines);

  fprintf(stderr, ">>>>> End of Ring Log <<<<<\n");
}
