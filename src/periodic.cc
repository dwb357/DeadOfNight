/*
*  $Author: dwb $
*  $Date: 1997/05/02 05:11:18 $
*  $Revision: 1.35 $
*/

#include "config.h"

#include <stdio.h>
#include <assert.h>

#include "structs.h"
#include "utility.h"
#include "db.h"
#include "race.h"
#include "spells.h"
#include "multiclass.h"
#include "util_num.h"
#include "utility.h"
#include "fight.h"
#include "limits.h"
#include "comm.h"
#include "spell_util.h"
#include "periodic.h"
#include "handler.h"
#include "magicutils.h"
#include "constants.h"
#include "utils.h"
#include "timers.h"
#include "util_mem.h"
#include "vnum.h"
#include "weather.h"

void gain_condition(struct char_data *ch,int condition,int value);

/* manapoint gain pr. game hour */
int mana_gain(struct char_data *ch)
{
    int gain;
    struct room_data* rp;
    
    if(IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_SHIFTER))
    {
	gain = GetTotLevel(ch);
    }
    else
    {
	gain = graf(age(ch).year, 2,4,6,8,12,15,18);
    
	/* Class calculations */
    
	/* Skill/Spell calculations */
	gain += ch->regen_mana;
	
	/* Position calculations    */
	switch (GET_POS(ch)) {
	case POSITION_SLEEPING:
	    gain *= 2;
	    break;
	case POSITION_RESTING:
	    gain = gain * 3 / 2;
	    break;
	case POSITION_SITTING:
	    gain = gain * 5 / 4;
	    break;
	}

	if(HasClass(ch, CLASS_CLERIC)     ||
	   HasClass(ch, CLASS_DRUID)      ||
	   HasClass(ch, CLASS_SHIFTER)    ||
	   HasClass(ch, CLASS_PSI))
	    gain *= 2;

	if(HasClass(ch, CLASS_MAGIC_USER))
	    gain *= 4;
    }
  
    /* poison is killer to regen */
    if (IS_AFFECTED(ch,AFF_POISON))
	gain /= 8;
  
    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if((!IS_NPC(ch) && (GET_COND(ch,FULL) == 0 || GET_COND(ch,THIRST) == 0)) ||
       (IS_SET(ch->mob_act,ACT_IT) && IS_PC(ch)))
	gain /= 4;

    /* hospitals are kewl to regen in */
    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;

    /* rangers and druids do well in the wilderness */
    else if(wilderness(ch))
    {
	if(HasClass(ch,CLASS_DRUID))
	    gain = gain * 3 / 2;
	if(HasClass(ch,CLASS_RANGER))
	    gain = gain * 5 / 4;
    }

    /* give 'em a month a year of really cool regen */
    if (time_info.month == 15)
	gain *= 2;

    gain += CheckMeditating(ch);
 
    return (gain);
}


int hit_gain(struct char_data *ch)
     /* Hitpoint gain pr. game hour */
{
    int gain;
    int sender=0;
    struct room_data* rp;
  
    if(IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_SHIFTER)) {
	/* based on mob levels now bh */
	if (IS_AFFECTED(ch, AFF_CHARM))
	    gain = number(3,6);	/* mobs dont super heal while charmed */
	else if (IS_SET(ch->mob_act, ACT_POLYSELF))
	    gain = number(3,6);
	else
	{
	    gain = GET_MAX_LEVEL(ch) / 10;
	    gain = 2 * gain * gain;
	}
    } else {
    
	if(FIGHTING(ch)) {
	    gain = 0;
	} else {
	    gain = graf(age(ch).year, 2,5,10,18,6,4,2);
	}
    
	/* Class/Level calculations */
    
	/* Skill/Spell calculations */
	gain += ch->regen_hit;
	
	/* Position calculations    */
    
	switch (GET_POS(ch)) {
	case POSITION_SLEEPING:
	    gain = gain * 2;
	    break;
	case POSITION_RESTING:
	    gain = gain * 3 / 2;
	    break;
	case POSITION_SITTING:
	    gain = gain * 5 / 4;
	    break;
	}
    
    }
  
    if (GET_RACE(ch) == RACE_DWARF)
	gain += 3;
  
    if (IS_AFFECTED(ch,AFF_POISON))  {
	gain /= 4;
    }
  
    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if((!IS_NPC(ch) && (GET_COND(ch,FULL) == 0 || GET_COND(ch,THIRST) == 0)) ||
       (IS_SET(ch->mob_act,ACT_IT) && IS_PC(ch)))
	gain /= 4;

    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;
    else if (wilderness(ch)) {
	if(HasClass(ch,CLASS_DRUID)) {
	    gain = gain * 3 / 2;
	    sender=1;
	}
	if(HasClass(ch,CLASS_RANGER)) {
	    gain = gain * 5 / 4;
	    sender=1;
	}
    }

    if(time_info.month == 15)
	gain = gain * 3 / 2;

    if(IS_AFFECTED(ch, AFF_REGENERATE))
    {
	if(IS_NPC(ch))
	    gain *= MAX(2, GET_CON(ch) / 4);
	else
	    gain *= 2;
    }
    
    return (gain);
}

int move_gain(struct char_data *ch)
     /* move gain pr. game hour */
{
    int gain;
    struct room_data* rp;
  
    if(!IS_PC(ch))
    {
	if(IsRideable(ch))
	    gain=50;
	else
	    gain=25;	
	/* Neat and fast */
    }
    else
    {
	if(!FIGHTING(ch))
	    gain = 5 + GET_CON(ch);
	else
	    gain = 0;
    
	/* spell calculations */
	gain += ch->regen_move;
	
	/* Position calculations    */
	switch (GET_POS(ch)) {
	case POSITION_SLEEPING:
	    gain = gain * 3 / 2;
	    break;
	case POSITION_RESTING:
	    gain = gain * 5 / 4;
	    break;
	case POSITION_SITTING:
	    gain = gain * 9 / 8;
	    break;
	}
    }
  
  
    if (GET_RACE(ch) == RACE_DWARF)
	gain += 8;
  
    if (IS_AFFECTED(ch,AFF_POISON))
	gain /= 4;
  
    if((!IS_NPC(ch) && (GET_COND(ch,FULL) == 0 || GET_COND(ch,THIRST) == 0)) ||
       (IS_SET(ch->mob_act,ACT_IT) && IS_PC(ch)))
	gain /= 4;
    
    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;
    else if (wilderness(ch)) {
	if(HasClass(ch,CLASS_DRUID))
	    gain = gain * 3 / 2;
	if(HasClass(ch,CLASS_RANGER))
	    gain = gain * 5 / 4;
    }

    if(time_info.month == 15)
	gain = gain * 3 / 2;

#if 0
    gain += CheckMeditating(ch);
#endif

    return (gain);
}

void gain_condition(struct char_data *ch,int condition,int value)
{
    bool intoxicated;
  
    if(GET_COND(ch, condition) == -1) /* No change */
	return;
  
    intoxicated = GET_COND(ch, DRUNK) > 0;
  
    GET_COND(ch, condition)  += value;
  
    GET_COND(ch,condition) = MAX(0,GET_COND(ch,condition));
    GET_COND(ch,condition) = MIN(24,GET_COND(ch,condition));
  
    if(IS_NPC(ch))
    {
	if(GET_COND(ch, condition) < 1)
	    GET_COND(ch, condition) = 1;
	return;
    }

    if(GET_COND(ch,condition))
	return;

    switch(condition){
    case FULL :
	send_to_char("You are hungry.\n\r",ch);
	break;
	
    case THIRST :
	send_to_char("You are thirsty.\n\r",ch);
	break;
	
    case DRUNK :
	if(intoxicated)
	    send_to_char("You are now sober.\n\r",ch);
	break;
    }
}

struct food_event
{
    event_t		event;
    CHARACTER		player;
};

void food_proc(event_t* e, long now)
{
    struct char_data*	ch;
    struct food_event*	event = (food_event*) e;
    struct room_data*	rp;
    
    if(!(ch = FindChar(event->player)))
	return;
    
    if (GET_TRUST(ch) < TRUST_DEMIGOD)
	check_idling(ch);

    // end of out of place code, this is what we're really here for
    if((rp = real_roomp(ch->in_room)) != NULL)
    {
	switch(rp->sector_type)
	{
	case SECT_WATER_SWIM:
	case SECT_WATER_NOSWIM:
	    gain_condition(ch,FULL,-1);
	    gain_condition(ch,DRUNK,-1);
	    break;
	    
	case SECT_DESERT:
	    gain_condition(ch,FULL,-1);
	    gain_condition(ch,DRUNK,-2);
	    gain_condition(ch,THIRST,-2);
	    break;
	    
	case SECT_MOUNTAIN:
	case SECT_HILLS:
	    gain_condition(ch,FULL,-2);
	    gain_condition(ch,DRUNK,-2);
	    break;
	    
	default:
	    gain_condition(ch,FULL,-1);
	    gain_condition(ch,DRUNK,-1);
	    gain_condition(ch,THIRST,-1);
	}
    }

    if(IS_NPC(ch))
    {
	if(GET_COND(ch, FULL) == 0)
	    GET_COND(ch, FULL) = 1;
	if(GET_COND(ch, THIRST) == 0)
	    GET_COND(ch, THIRST) = 1;
    }

    event_queue_pulse(e, 
		      next_pulse(PULSE_PER_MUD_HOUR - 20 + number(0, 40)),
		      food_proc, NULL);
}
    
void start_eating(struct char_data* ch)
{
    if(!ch->timers[FOOD_TIMER])
    {
	char		buf[256];
	food_event*	e;
	
	CREATE(e, food_event, 1);
	e->player = ch->myIdent;
	
	sprintf(buf, "food: %s", GET_REAL_NAME(ch));
	ch->timers[FOOD_TIMER] =
	    event_queue_pulse((event_t*) e,
			      next_pulse(PULSE_PER_MUD_HOUR - 20 +
					 number(0, 40)),
			      food_proc,
			      buf);
    }
}

struct regen_event 
{
    event_t		event;
    CHARACTER		player;
    int			which;
    int			rate;
};

void regen_proc(event_t* e, long now)
{
    regen_event*	event = (regen_event*) e;
    struct char_data*	ch;
    bool		done = false;
    
    if((ch = FindChar(event->player)) != NULL)
    {
	switch(event->which)
	{
	case HP_TIMER:
	    if(++ch->hit >= GET_MAX_HIT(ch))
	    {
		ch->hit = GET_MAX_HIT(ch);
		done = true;
	    }
	    update_pos(ch);
	    break;

	case MANA_TIMER:
	    if(++ch->mana >= GET_MAX_MANA(ch))
	    {
		ch->mana = GET_MAX_MANA(ch);
		done = true;
	    }
	    break;

	case MOVE_TIMER:
	    if(++ch->move >= GET_MAX_MOVE(ch))
	    {
		ch->move = GET_MAX_MOVE(ch);
		done = true;
	    }
	    break;
	}

	if(done)
	{
	    ch->timers[event->which] = 0;
	    event_free(e);
	}
	else
	{
	    event_queue_pulse(e,
			      next_pulse(event->rate),
			      regen_proc,
			      NULL);
	}
    }
}
	
void update_one_regen(struct char_data* ch, int index,
		      int gain, word& cur, int max)
{
    assert(gain >= 0);
    
    if(gain == 0 || cur >= max)
    {				// fully healed, cancel any events
	if(ch->timers[index])
	{
	    event_cancel(ch->timers[index], 1);
	    ch->timers[index] = 0;
	}
	if(cur > max)
	    cur = max;
    }
    else
    {				// need healing
	regen_event*	event;
	
	if(gain < PULSE_PER_MUD_HOUR)
	    gain = (PULSE_PER_MUD_HOUR + gain - 1) / gain;
	else
	    gain = 1;
	
	if(!(event = (regen_event*) ch->timers[index]))
	{			// not yet healing, queue new event
	    char	buf[256];
	    
	    CREATE(event, regen_event, 1);
	    event->player = ch->myIdent;
	    event->which = index;
	    event->rate = gain;
	    
	    sprintf(buf, "%s: %s", 
		    index == MANA_TIMER ? "mana" :
		    (index == MOVE_TIMER ? "move" : "heal"),
		    GET_REAL_NAME(ch));
	    
	    ch->timers[index] =
		event_queue_pulse((event_t*) event,
				  next_pulse(gain),
				  regen_proc,
				  buf);
	}
	else if(event->rate != gain)
	{			// already healing, update when
	    int		used = pulse - (((event_t*) event)->when -
					event->rate);
	    int		next = gain - used;
	    
	    event->rate = gain;

	    event_cancel((event_t*) event, 0);
	    
	    if(next < 0)		// already should have happened?
		next = 0;
	    
	    event_queue_pulse((event_t*) event,
			      next_pulse(next),
			      regen_proc,
			      NULL);
	}
    }
}

void update_regens(struct char_data* ch, int which)
{
    if(!real_roomp(ch->in_room))
	return;
    
    if(which & updateHP)
	update_one_regen(ch, HP_TIMER, 
			 hit_gain(ch), GET_HIT(ch), GET_MAX_HIT(ch));
    
    if(which & updateMana)
	update_one_regen(ch, MANA_TIMER,
			 mana_gain(ch), GET_MANA(ch), GET_MAX_MANA(ch));
    
    if(which & updateMove)
	update_one_regen(ch, MOVE_TIMER,
			 move_gain(ch), GET_MOVE(ch), GET_MAX_MOVE(ch));
}

#define	UNDEAD_SCALE	3 / 4

void	CreateUndead(int room, int vnum)
{
    char		buf[256];
    struct char_data*	mob = make_mobile(vnum, VIRTUAL);
    
    if(!mob)
    {
	print_log("Problem creating mob vnum %d for CreateUndead", vnum);
	return;
    }
    
    struct char_data*	zombie = make_mobile(MOB_UNDEAD, VIRTUAL);
    if(!zombie)
    {
	print_log("Can't make zombies!");
	extract_char(mob);
	return;
    }
    
    if((zombie->mult_att = mob->mult_att - 1) < 1)
	zombie->mult_att = 1;
    
    // fix up the strings
    sprintf(buf, "The corpse of %s", ss_data(mob->short_descr));
    ss_free(zombie->short_descr);
    zombie->short_descr = ss_make(buf);
    
    strcat(buf, " is here, slowly animating\n\r");
    ss_free(zombie->long_descr);
    zombie->long_descr = ss_make(buf);
    
    sprintf(buf, "corpse zombie %s", ss_data(mob->name));
    ss_free(zombie->name);
    zombie->name = ss_make(buf);

    // now tone 'em down a bit
    for(int i = 0 ; i < MAX_LEVEL_IND ; ++i)
    {
	int	l = mob->level[i] * UNDEAD_SCALE;
	if(mob->level[i] && (l < 1))
	    l = 1;
	if(l > zombie->level[i])
	    zombie->level[i] = l;
    }
    zombie->max_level = GetMaxLevel(zombie);
    
    zombie->armor = (mob->armor - 200) * UNDEAD_SCALE + 200;
    zombie->hitroll = mob->hitroll * UNDEAD_SCALE;
    zombie->damroll = mob->damroll * UNDEAD_SCALE;
    if((zombie->damnodice = mob->damnodice * UNDEAD_SCALE) < 1)
	zombie->damnodice = 1;
    if((zombie->damsizedice = mob->damsizedice * UNDEAD_SCALE) < 1)
	zombie->damsizedice = 1;

    if((zombie->max_hit = mob->max_hit * UNDEAD_SCALE) < 1)
       zombie->max_hit = 1;
    zombie->hit = GET_MAX_HIT(mob);

    zombie->exp = mob->exp * UNDEAD_SCALE;
    zombie->gold = 0;

    char_lurk_room(zombie, room);

    extract_char(mob);
}

void	RaiseUndead(void)
{
    int		chance;
    
    if(moontype <= 16)
	chance = 5 + 2 * moontype;
    else
	chance = 5 + 2 * (32 - moontype);
    
    for(int i = 0 ; i < WORLD_SIZE ; ++i)
    {
	struct room_data*	rp = real_roomp(i);
	
	if(rp)
	{
	    mob_death*		md;

	    if(!IS_SET(rp->room_flags, SACRED) &&
	       !IS_SET(rp->room_flags, CIVILIZED)) 
	    {
		struct char_data*	mob;
	    
		while((md = rp->deaths) != NULL)
		{
		    rp->deaths = md->next;
		
		    for(int j = 0 ; j < md->count ; ++j)
		    {
			if(number(1, 100) < chance)
			    CreateUndead(i, md->mob);
		    }

		    FREE(md);
		}

		while((mob = rp->lurkers) != NULL)
		{
		    char_from_room(mob);
		    char_to_room(mob, i);
		    act("With a fearsome groan $n emerges from the ground.\n",
			FALSE, mob, NULL, NULL, TO_ROOM);
		}
	    }
	    else
		while((md = rp->deaths) != NULL)
		{
		    rp->deaths = md->next;
		    FREE(md);
		}
	}
    }
}

void	SettleUndead(void)
{
    for(int i = 0 ; i < WORLD_SIZE ; ++i)
    {
	struct room_data*	rp = real_roomp(i);
	
	if(rp)
	{
	    struct char_data*	mob;
	    struct char_data*	next;
	    
	    for(mob = rp->people ; mob ; mob = next)
	    {
		next = mob->next_in_room;
		
		if(MobVnum(mob) == MOB_UNDEAD)
		{
		    act("With a mind-numbing shriek $n sinks into the ground.",
			FALSE, mob, NULL, NULL, ACT_TO_ROOM);
		    char_from_room(mob);
		    char_lurk_room(mob, i);
		}
	    }
	}
    }
}

