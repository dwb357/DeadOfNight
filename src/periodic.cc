/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/12/27 15:49:13 $
*  $Revision: 1.73.4.2 $
*/

#include "config.h"

#include <cstdio>
#include <cassert>

#include "structs.h"
#include "utils.h"
#include "utility.h"
#include "db.h"
#include "race.h"
#include "spells.h"
#include "multiclass.h"
#include "util_num.h"
#include "fight.h"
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

/* manapoint gain pr. game hour */
int char_data::mana_gain() {
    int gain;
    struct room_data* rp;
    
    if(IS_NPC(this) && !IS_SET(mob_act, ACT_SHIFTER))
    {
	gain = GetTotLevel();
    }
    else
    {
	gain = graf(age().year, 2,4,6,8,12,15,18);
    
	/* Class calculations */
    
	/* Skill/Spell calculations */
	gain += regen_mana;
	
	/* Position calculations    */
	switch (GET_POS(this)) {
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

	if(HasClass(this, CLASS_MAGIC_USER)      ||
	   HasClass(this, CLASS_PSI))
	    gain *= 4;
	else if(HasClass(this, CLASS_CLERIC)     ||
		HasClass(this, CLASS_DRUID)      ||
		HasClass(this, CLASS_BARD)       ||
		HasClass(this, CLASS_SHIFTER))
	    gain *= 2;
    }
  
    /* poison is killer to regen */
    if (IS_AFFECTED(this, AFF_POISON))
	gain /= 8;
  
    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if(IsStarved(this) || IsParched(this) || IS_SET(mob_act, ACT_IT))
	gain /= 4;

    /* hospitals are kewl to regen in */
    if((rp = real_roomp(in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;

    /* rangers and druids do well in the wilderness */
    if(wilderness(this))
    {
	if(HasClass(this,CLASS_DRUID))
	    gain = gain * 3 / 2;
	if(HasClass(this,CLASS_RANGER))
	    gain = gain * 5 / 4;
    }

    /* give 'em a month a year of really cool regen */
    if (time_info.month == 15)
	gain *= 2;

    gain += CheckMeditating(this);
 
    return gain;
}


     /* Hitpoint gain pr. game hour */
int char_data::hit_gain() {
    int gain;
    int sender=0;
    struct room_data* rp;
  
    if(FIGHTING(this))
	return 0;

    if(IS_NPC(this))
    {
	/* based on mob levels now bh */
	gain = (GET_MAX_LEVEL(this) + 9) / 10;

	/* non-charmed, non-polies heal FAST */
	if(!IS_AFFECTED(this, AFF_CHARM) &&
	   !IS_SET(mob_act, ACT_POLYSELF))
	    gain *= 2 * gain;
    }
    else
    {
	gain = graf(age().year, 2,5,10,18,6,4,2);
    }
  
    /* Skill/Spell calculations */
    gain += regen_hit;

    /* Position calculations    */
    switch (GET_POS(this)) {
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
    
    if (GET_RACE(this) == RACE_DWARF)
	gain += 3;
  
    if (IS_AFFECTED(this,AFF_POISON))
	gain /= 4;
  
    // cocoon gives a little extra regen
    if(MobVnum() == MOB_COCOON)
	gain = gain * 3 / 2;

    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if(IsStarved(this) || IsParched(this) || IS_SET(mob_act, ACT_IT))
	gain /= 4;

    if((rp = real_roomp(in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;

    if (wilderness(this)) {
	if(HasClass(this,CLASS_DRUID)) {
	    gain = gain * 3 / 2;
	    sender=1;
	}
	if(HasClass(this,CLASS_RANGER)) {
	    gain = gain * 5 / 4;
	    sender=1;
	}
    }

    if(time_info.month == 15)
	gain = gain * 3 / 2;

    if(IS_AFFECTED(this, AFF_REGENERATE))
    {
	if(!IS_PC(this))
	    gain *= max(2, GET_CON(this) / 4);
	else
	    gain *= 2;
    }

    return gain;
}

     /* move gain pr. game hour */
int char_data::move_gain() {
    int gain;
    struct room_data* rp;
  
    if(!IS_PC(this))
    {
	if(IsRideable(this))
	    gain=50;
	else
	    gain=25;	
	/* Neat and fast */
    }
    else
    {
	if(!FIGHTING(this))
	    gain = 5 + GET_CON(this);
	else
	    gain = 0;
    
	/* spell calculations */
	gain += regen_move;
	
	/* Position calculations    */
	switch (GET_POS(this)) {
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
  
  
    if (GET_RACE(this) == RACE_DWARF)
	gain += 8;
  
    if (IS_AFFECTED(this, AFF_POISON))
	gain /= 4;
  
    if(IsStarved(this) || IsParched(this) || IS_SET(mob_act, ACT_IT))
	gain /= 4;
    
    if((rp = real_roomp(in_room)) && IS_SET(rp->room_flags, HOSPITAL))
	gain *= 4;

    if (wilderness(this)) {
	if(HasClass(this,CLASS_DRUID))
	    gain = gain * 3 / 2;
	if(HasClass(this,CLASS_RANGER))
	    gain = gain * 5 / 4;
    }

    if(time_info.month == 15)
	gain = gain * 3 / 2;

#if 0
    gain += CheckMeditating(this);
#endif

    return gain;
}

void char_data::gain_condition(int condition, int value) {
    bool intoxicated;
  
    if(GET_COND(this, condition) == -1) /* No change */
	return;
  
    intoxicated = GET_COND(this, DRUNK) > 0;
  
    GET_COND(this,condition) = bound(0, GET_COND(this,condition) + value, 24);
  
    if((condition != DRUNK) && IS_NPC(this) && GET_COND(this, condition) < 1)
	GET_COND(this, condition) = 1;

    update_regens(updateAll);

    if(GET_COND(this,condition))
	return;

    switch(condition){
    case FULL :
	if(!IsVampire(this))
	    send_to_char("You are hungry.\n\r");
	break;
	
    case THIRST :
	if(IsVampire(this))
	    send_to_char("You thirst for blood.\n\r");
	else
	    send_to_char("You are thirsty.\n\r");
	break;
	
    case DRUNK :
	if(intoxicated)
	    send_to_char("You are now sober.\n\r");
	break;
    }
}

class food_event : public event_t
{
public:
    food_event(char_data* player)
	: event_t("food: %s", GET_NAME(player))
    {
	m_player = player->Ident();
	player->timers[FOOD_TIMER] = this;
    }
    ~food_event(void)
    {
	struct char_data*	ch = FindChar(m_player);
	if(ch)
	    ch->timers[FOOD_TIMER] = 0;
    }

    void	process(int when)
    {
	struct char_data*	ch = FindChar(m_player);
	struct room_data*	rp;
    
	if(!ch)
	{
	    delete this;
	    return;
	}

	if (GET_TRUST(ch) < TRUST_DEMIGOD)
	    ch->check_idling();

	// check and see if we idled into oblivion, if so just exit
	// up the call chain
	if(!(ch = FindChar(m_player)))
	    return;

	// end of out of place code, this is what we're really here for
	if((rp = real_roomp(ch->in_room)) != NULL)
	{
	    switch(rp->sector_type)
	    {
	    case SECT_WATER_SWIM:
	    case SECT_WATER_NOSWIM:
		ch->gain_condition(FULL, -1);
		ch->gain_condition(DRUNK, -1);
		break;
	    
	    case SECT_DESERT:
		ch->gain_condition(FULL, -1);
		ch->gain_condition(DRUNK, -2);
		ch->gain_condition(THIRST, -2);
		break;
	    
	    case SECT_MOUNTAIN:
	    case SECT_HILLS:
		ch->gain_condition(FULL, -2);
		ch->gain_condition(DRUNK, -2);
		break;
	    
	    default:
		ch->gain_condition(FULL, -1);
		ch->gain_condition(DRUNK, -1);
		ch->gain_condition(THIRST, -1);
	    }
	}

	queue(next_pulse(PULSE_PER_MUD_HOUR - 20 + number(0, 40)), TRUE);
    }
    
protected:
    CHARACTER		m_player;
};

void char_data::start_eating() {
    if(!timers[FOOD_TIMER])
    {
	food_event* evt = new food_event(this);
	evt->queue(next_pulse(PULSE_PER_MUD_HOUR - 20 + number(0, 40)),
			  TRUE);
    }
}

class regen_event : public event_t
{
public:
    regen_event(char_data* player, int which, int rate) 
	: event_t("%s: %s", 
		  which == MANA_TIMER ? "mana" :
		  (which == MOVE_TIMER ? "move" : "heal"),
		  GET_REAL_NAME(player))
    {
	m_player = player->Ident();
	m_which = which;
	m_rate = rate;
	player->timers[which] = this;

	linkcheck();
    }
    ~regen_event(void)
    {
	linkcheck();

	struct char_data*	ch = FindChar(m_player);

	if(ch)
	    ch->timers[m_which] = 0;
    }

    int		rate(void) const	{ return m_rate; }
    void	rate(int r)		{ m_rate = r; }

    void linkcheck(void)
    {
	char_data*		ch = FindChar(m_player);

	if(!ch || (ch->timers[m_which] == this))
	    return;

	log("link check failed");

	m_player = 0;
    }

    void process(int now)
    {
	linkcheck();

	struct char_data*	ch;
	bool			redo = false;
    
	if((ch = FindChar(m_player)) != NULL)
	{
	    switch(m_which)
	    {
	    case HP_TIMER:
		if(++ch->hit >= GET_MAX_HIT(ch))
		    ch->hit = GET_MAX_HIT(ch);
		else
		    redo = true;
		ch->update_pos();
		break;

	    case MANA_TIMER:
		if(++ch->mana >= GET_MAX_MANA(ch))
		    ch->mana = GET_MAX_MANA(ch);
		else
		    redo = true;
		break;

	    case MOVE_TIMER:
		if(++ch->move >= GET_MAX_MOVE(ch))
		    ch->move = GET_MAX_MOVE(ch);
		else
		    redo = true;
		break;
	    }
	}

	if(redo)
	    queue(next_pulse(m_rate), TRUE);
	else
	    delete this;
    }
	
protected:
    CHARACTER		m_player;
    int			m_which;
    int			m_rate;
};

void char_data::update_one_regen(int index,
		      int gain, word& cur, int max) {
    assert(gain >= 0);
    
    if(gain == 0 || cur >= max)
    {				// fully healed, cancel any events
	if(timers[index])
	{
	    delete timers[index];
	    timers[index] = 0;
	}

	if(cur > max)
	    cur = max;
    }
    else
    {				// need healing
	regen_event*	event;
	
	if(gain)
	{
	    gain = (PULSE_PER_MUD_HOUR + gain - 1) / gain;
	    gain = bound(0, gain, PULSE_PER_MUD_HOUR);
	}
	else
	    gain = PULSE_PER_MUD_HOUR;

	if(!(event = (regen_event*) timers[index]))
	{			// not yet healing, queue new event
	    event = new regen_event(this, index, gain);
	    event->queue(next_pulse(gain), TRUE);
	}
	else if(event->rate() != gain)
	{			// already healing, update when
	    int next = gain - (pulse - (event->when() - event->rate()));
	    
	    next = bound(0, next, gain);

	    event->rate(gain);
	    event->cancel();
	    event->queue(next_pulse(next), TRUE);
	}
    }
}

void char_data::update_regens(int which) {
    if(!real_roomp(in_room))
	return;
    
    if(which & updateHP)
	update_one_regen(HP_TIMER, 
			 hit_gain(), GET_HIT(this), GET_MAX_HIT(this));
    
    if(which & updateMana)
	update_one_regen(MANA_TIMER,
			 mana_gain(), GET_MANA(this), GET_MAX_MANA(this));
    
    if(which & updateMove)
	update_one_regen(MOVE_TIMER,
			 move_gain(), GET_MOVE(this), GET_MAX_MOVE(this));
}
