#include "config.h"
#include "structs.h"
#include "events.h"
#include "craft.h"
#include "db.h"
#include "utils.h"
#include "util_num.h"
#include "util_mem.h"
#include "utility.h"
#include "comm.h"
#include "timers.h"

void craft_proc(event_t* e, long now)
{
    craft_event*	event = (craft_event*) e;
    craft_stage*	stage = event->stage;
    struct char_data*	ch;

    if(!(ch = FindChar(event->player)))
    {
    abort:
	if(ch)
	{
	    ch->timers[CRAFT_TIMER] = 0;
	    REMOVE_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
	    REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
	}
	event_free(e);
	return;
    }
    
    if(now)			// called from event code
    {
	if(stage->skill < 0 ||	// use skill == -1 for no skill check
	   number(1, 100) < ch->skills[stage->skill].learned)
	{
	    if(stage->succ_to_char)
		send_to_char(stage->succ_to_char, ch);
	    if(stage->succ_to_room)
		act(stage->succ_to_room, TRUE, ch, 0, 0, TO_ROOM);

	    stage = ++event->stage; // next stage
	    
	    if(!stage->skill)	// done?
	    {
		if(event->proc)
		    (*event->proc)(event, TRUE);
		goto abort;
	    }
	}
	else
	{
	    if(stage->fail_to_char)
		send_to_char(stage->fail_to_char, ch);
	    if(stage->fail_to_room)
		act(stage->fail_to_room, TRUE, ch, 0, 0, TO_ROOM);
	    if(event->proc)
		(*event->proc)(event, FALSE);
	    goto abort;
	}
    }

    start_craft(event, ch, stage, NULL, NULL);
}

void start_craft(craft_event*	event,
		 struct char_data* ch, 
		 craft_stage* stage, 
		 void (*proc)(craft_event* event, int success),
		 void* extra)
{
    if(!event)
    {
	CREATE(event, craft_event, 1);
	event->player = ch->myIdent;
	event->stage = stage;
	event->proc = proc;
	event->extra = extra;
	ch->timers[CRAFT_TIMER] = (event_t*) event;
    }
    
    if(stage->mana)
    {
	if(stage->mana > GET_MANA(ch))
	{
	    send_to_char("You don't have the energy to finish", ch);

	    ch->timers[CRAFT_TIMER] = 0;
	    event_free((event_t*) event);
	    return;
	}
	use_mana(ch, stage->mana);
    }

    if(stage->start_to_char)
	send_to_char(stage->start_to_char, ch);
    if(stage->start_to_room)
	act(stage->start_to_room, TRUE, ch, 0, 0, TO_ROOM);
    
    WAIT_STATE(ch, stage->duration + 1);
    SET_BIT(ch->mob_act, ACT_IMMOBILE);
    SET_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
    event_queue_pulse((event_t*) event, next_pulse(stage->duration),
		      craft_proc, NULL);
}



void abort_craft(struct char_data* ch)
{
    event_cancel(ch->timers[CRAFT_TIMER], 1);
    ch->timers[CRAFT_TIMER] = 0;
    
    REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
    REMOVE_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
}

void do_abort(struct char_data *ch, char *arg, int cmd)
{
    if(!ch->timers[CRAFT_TIMER])
    {
	send_to_char("Yeah right...\n", ch);
	return;
    }

    abort_craft(ch);
    
    send_to_char("OK\n", ch);
}
