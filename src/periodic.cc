/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/12/10 21:04:20 $
*  $Revision: 1.92 $
*/

#include "system.h"

#include <cstdio>
#include <cassert>

#include "structs.h"
#include "config.h"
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
#include "ringlog.h"

/* manapoint gain pr. game hour */
word mana_gain(char_data *ch) {
    int gain;
    room_data* rp;

    if(IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_SHIFTER)) {
        gain = GetTotLevel(ch);
    } else {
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

        if(HasClass(ch, CLASS_MAGIC_USER)      ||
                HasClass(ch, CLASS_PSI))
            gain *= 4;
        else if(HasClass(ch, CLASS_CLERIC)     ||
                HasClass(ch, CLASS_DRUID))      
            gain *= 3;
        else if(HasClass(ch, CLASS_RANGER)     ||
                HasClass(ch, CLASS_BARD)       ||
                HasClass(ch, CLASS_PALADIN)    ||
                HasClass(ch, CLASS_SHIFTER))
            gain *= 2;
    }

    /* hospitals are kewl to regen in */
    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
        gain *= 4;

    /* rangers and druids do well in the wilderness */
    if(wilderness(ch)) {
        if(HasClass(ch,CLASS_DRUID))
            gain = gain * 3 / 2;
        if(HasClass(ch,CLASS_RANGER))
            gain = gain * 5 / 4;
    }

    /* give 'em a month a year of really cool regen */
    if (time_info.month == 15)
        gain *= 2;

    /* poison is killer to regen */
    if (IS_AFFECTED(ch,AFF_POISON))
        gain /= 8;

    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if(IsStarved(ch) || IsParched(ch) || IS_SET(ch->mob_act, ACT_IT))
        gain /= 4;


    gain += CheckMeditating(ch);

    gain = max(gain, 1);

    return gain;
}


word hit_gain(char_data *ch)
/* Hitpoint gain pr. game hour */ {
    int gain;
    int sender=0;
    room_data* rp;

    if(FIGHTING(ch))
        return 0;

    if(IS_NPC(ch)) {
        /* based on mob levels now bh */
        gain = (GET_MAX_LEVEL(ch) + 9) / 10;

        /* non-charmed, non-polies heal FAST */
        if(!IS_AFFECTED(ch, AFF_CHARM) &&
                !IS_SET(ch->mob_act, ACT_POLYSELF))
            gain *= 2 * gain;
    } else {
        gain = graf(age(ch).year, 2,5,10,18,6,4,2);
    }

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

    if (GET_RACE(ch) == RACE_DWARF)
        gain += 3;

    // cocoon gives a little extra regen
    if( MobVnum( ch ) == MOB_COCOON )
        gain = gain * 3 / 2;

    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
        gain *= 4;

    if (wilderness(ch)) {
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

    if(IS_AFFECTED(ch, AFF_REGENERATE)) {
        if(!IS_PC(ch))
            gain *= max(2, GET_CON(ch) / 4);
        else
            gain *= 2;
    }

    if (IS_AFFECTED(ch,AFF_POISON))
        gain /= 4;

    /* if PC is either hungry, thirsty, or IT, shorten regen */
    if(IsStarved(ch) || IsParched(ch) || IS_SET(ch->mob_act, ACT_IT))
        gain /= 4;

    gain=max(gain,1);
    return gain;
}

word move_gain(char_data *ch)
/* move gain pr. game hour */ {
    int gain;
    room_data* rp;

    if(!IS_PC(ch)) {
        if(IsRideable(ch))
            gain=50;
        else
            gain=25;
        /* Neat and fast */
    } else {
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

    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, HOSPITAL))
        gain *= 4;

    if (wilderness(ch)) {
        if(HasClass(ch,CLASS_DRUID))
            gain = gain * 3 / 2;
        if(HasClass(ch,CLASS_RANGER))
            gain = gain * 5 / 4;
    }

    if(time_info.month == 15)
        gain = gain * 3 / 2;

    if (IS_AFFECTED(ch,AFF_POISON))
        gain /= 4;

    if(IsStarved(ch) || IsParched(ch) || IS_SET(ch->mob_act, ACT_IT))
        gain /= 4;

#if 0
    gain += CheckMeditating(ch);
#endif

    gain=max(gain,1);
    return gain;
}

void gain_condition(char_data *ch,int condition,int value) {
    bool intoxicated;

    ring_log(NULL, "gain_condition(%s, %d, %d)\n",
	     GET_NAME(ch).c_str(), condition, value);

    if(GET_COND(ch, condition) == -1) /* No change */
    {
	ring_log(NULL, "invariant\n");
        return;
    }

    intoxicated = GET_COND(ch, DRUNK) > 0;

    ring_log(NULL, "old value: %d\n", GET_COND(ch, condition));
    SET_COND(ch,condition,bound(0, GET_COND(ch,condition) + value, 24));
    ring_log(NULL, "new value: %d\n", GET_COND(ch, condition));

    if((condition != DRUNK) && IS_NPC(ch) && GET_COND(ch, condition) < 1)
    {
        SET_COND(ch, condition, 1);
	ring_log(NULL, "new value: %d\n", GET_COND(ch, condition));
    }

    ring_log(NULL, "update_regens\n");
    update_regens(ch, updateAll);

    if(GET_COND(ch,condition))
    {
	ring_log(NULL, "not empty\n");
        return;
    }

    switch(condition) {
    case FULL :
	ring_log(NULL, "condition == FULL\n");
        if(!IsVampire(ch))
            send_to_char("You are hungry.\n\r",ch);
        break;

    case THIRST :
	ring_log(NULL, "condition == THIRST\n");
        if(IsVampire(ch))
            send_to_char("You thirst for blood.\n\r", ch);
        else
            send_to_char("You are thirsty.\n\r",ch);
        break;

    case DRUNK :
	ring_log(NULL, "condition == DRUNK\n");
        if(intoxicated)
            send_to_char("You are now sober.\n\r",ch);
        break;
    }

    ring_log(NULL, "gain_condition: done\n");
}

class food_event : public event_t {
public:
    food_event(char_data* player)
            : event_t("food: %s", GET_NAME(player).c_str()) {
        m_player = player->Ident();
        player->timers[FOOD_TIMER] = this->EventIdent();
    }
    ~food_event(void) {
        char_data*	ch = FindChar(m_player);
        if(ch)
            ch->timers[FOOD_TIMER] = 0;
    }

    void	process(int when_in) {
        char_data*	ch = FindChar(m_player);
        room_data*	rp;

        if(!ch)
	{
	    ring_log(NULL, "non-existent character\n");
            return;
	}

        if (GET_TRUST(ch) < TRUST_DEMIGOD)
            check_idling(ch);

        // check and see if we idled into oblivion, if so just exit
        // up the call chain
        if(!(ch = FindChar(m_player)))
	{
	    ring_log(NULL, "character idled out\n");
            return;
	}

	if(NULL == (rp = real_roomp(ch->in_room)))
	{
	    ring_log(NULL, "char in non-existent room: %ld\n", ch->in_room);
	    return;
	}

        // end of out of place code, this is what we're really here for
        if((rp = real_roomp(ch->in_room)) != NULL) {
	    ring_log(NULL, "name(%s) room(%ld) sector_type(%d)\n",
		     GET_NAME(ch).c_str(), ch->in_room, rp->sector_type);
            switch(rp->sector_type) {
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

	ring_log(NULL, "requeueing\n");
        queue(next_pulse(PULSE_PER_MUD_HOUR - 20 + number(0, 40)), true);
    }

protected:
    GAMEDATA		m_player;
};

void start_eating(char_data* ch) {
    if(!ch->timers[FOOD_TIMER]) {
        food_event* evt = new food_event(ch);
        evt->queue(next_pulse(PULSE_PER_MUD_HOUR - 20 + number(0, 40)),
                   true);
    }
}

class regen_event : public event_t {
public:
    regen_event(char_data* player, int which, int rate_in)
            : event_t("%s: %s",
                  which == MANA_TIMER ? "mana" :
                  (which == MOVE_TIMER ? "move" : "heal"),
              GET_REAL_NAME(player).c_str()) {
        m_player = player->Ident();
        m_which = which;
        m_rate = rate_in/PULSE_PER_MUD_HOUR;
        m_carry_rate = rate_in%PULSE_PER_MUD_HOUR;
        m_carry=0;
        player->timers[which] = this->EventIdent();

        linkcheck();
    }
    ~regen_event(void) {
        linkcheck();

        char_data*	ch = FindChar(m_player);

        if(ch)
            ch->timers[m_which] = 0;
    }

    int		rate(void) const	{
        return m_rate*PULSE_PER_MUD_HOUR+m_carry_rate;
    }
    void	rate(int r)		{
        m_rate = r/PULSE_PER_MUD_HOUR;
        m_carry_rate = r%PULSE_PER_MUD_HOUR;
    }

    void linkcheck(void) {
        char_data*		ch = FindChar(m_player);

        if(!ch || (ch->timers[m_which] == this->EventIdent()))
            return;

        log("link check failed");

        m_player = 0;
    }

    void process(int now) {
        linkcheck();

        char_data*	ch;
        bool			redo = false;

        if((ch = FindChar(m_player)) != NULL) {
            switch(m_which) {
            case HP_TIMER:
		if(++ch->hit >= GET_MAX_HIT(ch))
		    ch->hit = GET_MAX_HIT(ch);
		else
		    redo = true;
                update_pos(ch);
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
        m_carry+=m_carry_rate;

        if(redo)
            if (m_carry>=PULSE_PER_MUD_HOUR) {
                m_carry-=PULSE_PER_MUD_HOUR;
                queue(next_pulse(m_rate+1), true);
            } else
                queue(next_pulse(m_rate), true);
        else
            delete this;
    }

protected:
    GAMEDATA		m_player;
    int			m_which;
    int			m_rate;
    int			m_carry;
    int			m_carry_rate;
};

void update_one_regen(char_data* ch, int index,
                      int gain, word& cur, word max) {
    assert(gain >= 0);

    if(gain == 0 || cur >= max)	// fully healed, cancel any events
    {
        if(ch->timers[index])
	{
            event_t* temp;
            FindTypedEvent(ch->timers[index], temp);
            if (temp)
                delete temp;
            ch->timers[index] = 0;
        }
    }
    else
    {				// need healing
        regen_event*	event;
	gain = (PULSE_PER_MUD_HOUR + (gain/2)) * PULSE_PER_MUD_HOUR / gain;
	gain = bound(PULSE_PER_MUD_HOUR,
		     gain,
		     (PULSE_PER_MUD_HOUR*PULSE_PER_MUD_HOUR));
       
        if(!(event = FindTypedEvent(ch->timers[index], event)))
	{
	    // not yet healing, queue new event
            event = new regen_event(ch, index, gain);
            event->queue(next_pulse(gain/PULSE_PER_MUD_HOUR), true);
        }
	else if(event->rate() != gain)
	{
	    // already healing, update when
            int next = (gain - event->rate())/PULSE_PER_MUD_HOUR - (pulse - event->when());

            next = bound(1, next, gain/PULSE_PER_MUD_HOUR);

            event->rate(gain);
            event->cancel();
            event->queue(next_pulse(next), true);
        }
    }
}

void update_regens(char_data* ch, int which) {
    if(!real_roomp(ch->in_room))
        return;

    if(which & updateHP)
        update_one_regen(ch, HP_TIMER,
                         hit_gain(ch), ch->hit, GET_MAX_HIT(ch));

    if(which & updateMana)
        update_one_regen(ch, MANA_TIMER,
                         mana_gain(ch), ch->mana, GET_MAX_MANA(ch));

    if(which & updateMove)
        update_one_regen(ch, MOVE_TIMER,
                         move_gain(ch), ch->move, GET_MAX_MOVE(ch));
}
