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

craft_event::craft_event(char_data* player, craft_stage* stage)
    : event_t("craft skill (%s)", GET_NAME(player))
{
    m_player = player->myIdent;
    m_stage = stage;
}

craft_event::~craft_event(void)
{
    char_data* ch = player();

    if(ch)
    {
	ch->timers[CRAFT_TIMER] = 0;
	REMOVE_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
	REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
    }
}

void craft_event::process(int now)
{
    craft_stage*	stage = m_stage;
    struct char_data*	ch = player();

    if(!ch)
    {
	delete this;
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

	    stage = ++m_stage; // next stage
	    
	    if(!stage->skill)	// done?
	    {
		complete(TRUE);
		delete this;
		return;
	    }
	}
	else
	{
	    if(stage->fail_to_char)
		send_to_char(stage->fail_to_char, ch);
	    if(stage->fail_to_room)
		act(stage->fail_to_room, TRUE, ch, 0, 0, TO_ROOM);
	    complete(FALSE);
	    delete this;
	    return;
	}
    }

    requeue();
}

void craft_event::requeue(void)
{
    char_data* ch = player();

    if(m_stage->mana)
    {
	if(m_stage->mana > GET_MANA(ch))
	{
	    send_to_char("You don't have the energy to finish", ch);
	    delete this;
	    return;
	}
	use_mana(ch, m_stage->mana);
    }

    if(m_stage->start_to_char)
	send_to_char(m_stage->start_to_char, ch);
    if(m_stage->start_to_room)
	act(m_stage->start_to_room, TRUE, ch, 0, 0, TO_ROOM);
    
    WAIT_STATE(ch, m_stage->duration + 1);
    SET_BIT(ch->mob_act, ACT_IMMOBILE);
    SET_BIT(ch->mob_act, ACT_INTERRUPTIBLE);

    queue(next_pulse(m_stage->duration), TRUE);
}

void abort_craft(struct char_data* ch)
{
    if(ch->timers[CRAFT_TIMER])
    {
	delete ch->timers[CRAFT_TIMER];
	ch->timers[CRAFT_TIMER] = 0;
    }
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
