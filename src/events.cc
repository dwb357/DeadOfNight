/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/02/22 03:28:45 $
*  $Revision: 1.12 $
 */

#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <time.h>
#include <string.h>

#include "structs.h"
#include "events.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "ringlog.h"
#include "util_mem.h"
#include "find.h"
#include "utils.h"

/* global variables */
int			pulse_hash;
static list_head*	pulse_events;

/* forward declarations */
static event_t* queue_event(list_head* head, event_t* theEvent,
			long when, event_func proc, char* tag);
static int time_sorter(event_t* eventA, event_t* eventB);

/* external routines */
void event_init(void)
{
    int i;
    
    pulse_hash = PULSE_PER_MUD_HOUR * 4;
    
    CREATE(pulse_events, list_head, pulse_hash);
    
    for(i = 0 ; i < pulse_hash ; ++i)
	list_init(&pulse_events[i], (list_sort_func) time_sorter);
}

void event_kill(void)
{
    int i;

    for(i = 0 ; i < pulse_hash ; ++i)
	list_kill(&pulse_events[i]);

    FREE(pulse_events);
}       

event_t* event_queue_pulse(event_t* theEvent, long when,
			 event_func proc, char* tag)
{
  while(when <= 0) when += PULSE_PER_MUD_HOUR;

  return queue_event(&pulse_events[when % pulse_hash],
		     theEvent, when, proc, tag);
}

void event_cancel(event_t* theEvent, int do_free)
{
    if(!theEvent)
	return;
  
    if(theEvent->list.list)
	list_delete(theEvent->list.list, &theEvent->list);
    
    if(do_free)
	event_free(theEvent);
}

void event_free(event_t* theEvent)
{
    if(theEvent->tag)	FREE(theEvent->tag);
    FREE(theEvent);
}

void event_process(int pulse)
{
    list_head*	list;
    event_t*	event;
    event_t*	last = 0;
    
    ring_log(0, "event_process(%d)\n", pulse);

    list = &pulse_events[pulse % pulse_hash];
    while((event = (event_t*) list_pop(list)) != NULL)
    {
	__debug_check(event, __FILE__, __LINE__);

	if(event == last)
	{
	    ring_log(0, "Repeated event\n");
	    break;
	}
	
	if(event->when > pulse)
	{
	    list_push(list, &event->list);
	    break;
	}
	
	ring_log(0, "handle event: %lx %s\n",
		 (long) event, event->tag ? event->tag : "no tag");
    
	(event->proc)(event, pulse);

	ring_log(0, "handle event: done\n");

	last = event;
    }

    ring_log(0, "event_process done\n");
}

void event_display(struct char_data* ch)
{
}

/* internal routines */
static event_t* queue_event(list_head* head, event_t* theEvent,
			  long when, event_func proc, char* tag)
{
    if(!theEvent)
	CREATE(theEvent, event_t, 1);

    theEvent->when = when;
    theEvent->proc = proc;
    if(tag)
	theEvent->tag = str_dup(tag);
    
    list_insert(head, &theEvent->list);

    return theEvent;
}

static int time_sorter(event_t* eventA, event_t* eventB)
{
    void __debug_check(void* ptr, const char* file, int line);
    __debug_check(eventB, __FILE__, __LINE__);
    __debug_check(eventA, __FILE__, __LINE__);
    return eventB->when - eventA->when;
}

typedef struct
{
  struct char_data* ch;
  char* mask;
  int mask_len;
} de_info;

static int display_event(event_t* event, de_info* info)
{
    if(!info->mask_len ||
       (event->tag && !strncmp(info->mask, event->tag, info->mask_len)))
    {
	print_ch(info->ch, "%08lx %10.10ld %s\n\r",
	      (long) event, event->when, event->tag ? event->tag : "no tag");
    }

    return 1;
}

void do_events(struct char_data* ch, char* argument, int cmd)
{
    int i;
    char	type[256];
    char	mask[256];
    de_info	info;

    argument = one_argument(argument, type);
    argument = one_argument(argument, mask);
	
    info.ch = ch;
    info.mask = mask;
    info.mask_len = strlen(mask);
    
    if(is_abbrev(type, "pulse"))
    {
	print_ch(ch, "Pulse Events: (%d)\n\r", pulse);

	for(i = 0 ; i < pulse_hash ; ++i)
	{
	    list_find(&pulse_events[i],
		      (list_find_func) display_event,
		      (void*) &info);
	}
    }
    else if(is_abbrev(type, "mob"))
    {
	struct char_data*	mob;
	
	if((mob = get_char_vis(ch, mask)) == NULL)
	{
	    send_to_char("can't find 'em\n\r", ch);
	    return;
	}
	
	print_ch(ch, "Events on %s (now=%d)\n\r", GET_NAME(mob), pulse);
	
	for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	{
	    event_t*	event;
	    
	    if((event = mob->timers[i]) != NULL)
	    {
		print_ch(ch, "%08lx %10.10ld %s\n\r",
			 (long) event, event->when,
			 event->tag ? event->tag : "no tag");
	    }
	}
    }
    else
	send_to_char("events pulse [mask]\n\r", ch);
}

int next_pulse(int delta)
{
    while(delta < 0)
	delta += PULSE_PER_MUD_HOUR;
    return pulse + delta;
}
