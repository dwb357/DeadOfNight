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
#include "vnum.h"
#include "spells.h"
#include "util_str.h"
#include "skills.h"

craft_event::craft_event(char_data* player, craft_stage* stage)
    : event_t("craft skill (%s)", GET_NAME(player))
{
    m_player = player->Ident();
    m_stage = stage;
}

craft_event::~craft_event(void)
{
    char_data* ch = player();

    if(ch)
    {
	ch->timers[CRAFT_TIMER] = 0;
	REMOVE_BIT(ch->mob_act, ACT_INTER);
	REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
	REMOVE_BIT(ch->mob_act, ACT_CONCEN);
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
		act(stage->succ_to_room, stage->hide, ch, 0, 0, TO_ROOM);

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
		act(stage->fail_to_room, stage->hide, ch, 0, 0, TO_ROOM);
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
	act(m_stage->start_to_room, m_stage->hide, ch, 0, 0, TO_ROOM);
    
    WAIT_STATE(ch, m_stage->duration + 1);
    SET_BIT(ch->mob_act, ACT_IMMOBILE);
    SET_BIT(ch->mob_act, ACT_INTER);

    queue(next_pulse(m_stage->duration), TRUE);
}

void abort_craft(struct char_data* ch)
{
    if(ch->timers[CRAFT_TIMER])
	ch->timers[CRAFT_TIMER]->abort();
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


class fletchery : public craft_event
{
    static craft_stage	stages[];

public:
    fletchery(char_data* player)
	: craft_event(player, stages)
    {
    }

    void complete(bool success)
    {
	struct obj_data*	obj;
	struct char_data*	ch = player();
    
	if(!ch)
	    return;
    
	if(success)
	{
	    /* build the final result */
	    if(!(obj = make_object(OBJ_ARROW, VIRTUAL)))
	    {
		log("Serious screwup in do_fletchery");
		return; 
	    }

	    obj->cost_per_day = GET_MAX_LEVEL(ch);
	    obj->cost = GET_MAX_LEVEL(ch);
	    obj->value[0] = 70 - 
		GET_MAX_LEVEL(ch) * ch->skills[SKILL_FLETCHERY].learned / 100;
	    if(obj->value[0] < 5)
		obj->value[0] = 5;
	    obj->value[1] = 3 +
		GET_MAX_LEVEL(ch) * ch->skills[SKILL_FLETCHERY].learned / 1000;
	    obj->value[2] = obj->value[1];
	    obj->value[3] = 1;
	    obj->level = GET_MAX_LEVEL(ch) - 10;
	    if(obj->level < 1)
		obj->level = 1;
	    obj_to_char(obj, ch);
	}
	else
	{
	    LearnFromMistake(ch, SKILL_FLETCHERY, 1);
	}
    }
};

craft_stage	fletchery::stages[] =
{
    {
	PULSE_VIOLENCE * 2,	SKILL_FLETCHERY,	10,

	"You look for something sturdy with which to make arrows.\n\r",
	"$n begins looking carefully at the surrounding trees",

	"You can't seem to find anything sturdy enough.\n\r",
	"$n grunts and places $s hands on $s hips in exasperation.",

	"You find an acceptable branch and begin crafting your arrow.\n\r",
	"$n picks a long, slender branch and begins crafting $s arrow.",

	TRUE
    },
    {
	PULSE_VIOLENCE,		SKILL_FLETCHERY,	10,

	"You try to attach the fletching to the shaft...\n\r",
	"$n begins binding the fletching to the shaft...",

	"You break your carefully picked shaft.\n\r",
	"$n breaks the shaft, and throws the broken stick to the ground.",

	"You craft a fine arrow.\n\r",
	"$n smoothes the feathers and inspects $s newly made arrow.",

	TRUE
    },
    {
	0,			0,			0
    }
};

void do_fletchery(struct char_data *ch, char *argument, int command)
{
    struct obj_data *obj;

    if (!can_do(ch, SKILL_FLETCHERY, FALSE))
	return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) 
    {
	send_to_char("You think you'd have better luck in a forest.\n\r", ch);
	return;
    }

    /* Let's force the people to have "components" for the arrow */
    if (!(obj = ch->equipment[WEAR_OFFHAND]) || ObjVnum(obj) != OBJ_FEATHERS)
    {
	send_to_char("You need to hold some feathers to make arrows.\n\r",ch);
	return;
    }
  
    extract_obj(obj);

    // drag out the actual construction    
    (new fletchery(ch))->process(0);
}

class bowyery : public craft_event
{
    static craft_stage	stages[];

public:
    bowyery(char_data* player)
	: craft_event(player, stages)
    {
    }

    void complete(bool success)
    {
	struct obj_data*	obj;
	struct char_data*	ch = player();
    
	if(!ch)
	    return;
    
	if(success)
	{
	    /* build the final result */
	    if(!(obj = make_object(OBJ_BOW, VIRTUAL)))
	    {
		log("Serious screwup in do_bowyery.");
		return;
	    }

	    obj->cost_per_day = GET_MAX_LEVEL(ch) * 100;
	    obj->value[0] = GET_STR(ch);
	    obj->value[1] = min(GET_STR(ch),
				GET_MAX_LEVEL(ch) *
				ch->skills[SKILL_BOWYERY].learned
				/ 500);
	    if(obj->value[1] > 10)
		obj->value[1] = 10;
	    obj->value[2] = obj->value[1];
	    obj->value[3] = 1;

	    obj->weight = 7 + number(1, 3);

	    obj_to_char(obj, ch);
	}
	else
	    LearnFromMistake(ch, SKILL_BOWYERY, 1);
    }
};

craft_stage	bowyery::stages[] = 
{
    {
	PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	"You begin to search for an appropriate tree.\n\r",
	"$n begins searching through the woods for something.",

	"You can't seem to find an appropriate tree.\n\r",
	"$n stomps around in disgust.",

	"You carefully look around and pick out an appropriate limb.\n\r",
	"$n carefully cuts a long limb from its trunk.",

	TRUE
    },

    {
	PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	"You begin bending the wood into the proper shape...\n\r",
	"$n carefully wets the wood and begins bending it.",

	"The wood shatters into splinters!\n\r",
	"$n gasps in suprise as the limb suddenly shatters!",
	    
	"You slowly bend the limb into the proper shape.\n\r",
	"$n smiles broadly as they bend the limb into the proper shape.",
	
	TRUE
    },
      
    {
	PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	"You take a length of catgut and begin stringing the bow...\n\r",
	"$n takes a length of catgut and begins stringing the bow.",

	"The string snaps and the bow is ruined!\n\r",
	"The string suddenly snaps and the bow is ruined!",

	"You carefully string the bow and admire your craftsmanship!\n\r",
	"$n slowly runs $s hands over the bow, feeling its quality.",

	TRUE
    },
    {
	0,			0,			0
    }
};

void do_bowyery(struct char_data *ch, char *argument, int command)
{
    if (!can_do(ch, SKILL_BOWYERY, FALSE))
	return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) 
    {
	send_to_char("What are you going to do, make a stone bow?\n\r", ch);
	return;
    }

    (new bowyery(ch))->process(0);
}  


#if 0
class instrument : public craft_event
{
    static craft_stage	stages[];

public:
    instrument(char_data* player, VNUM result) : craft_event(player, stages)
    {
	mResult = result;
    }

    void complete(bool success)
    {
	struct obj_data*	obj;
	struct char_data*	ch = player();
    
	if(!ch)
	    return;
    
	if(success)
	{
	    /* build the final result */
	    if(!(obj = make_object(mResult, VIRTUAL)))
	    {
		print_log("Serious screwup in do_instrument: %d not fount",
			  mResult;
		return; 
	    }

	    obj_to_char(obj, ch);
	}
	else
	{
	    LearnFromMistake(ch, SKILL_INSTRUMENT, 1);
	}
    }
};

craft_stage	instrument::stages[] =
{
    {
	PULSE_VIOLENCE * 2,	SKILL_INSTRUMENT,	10,

	"You look for something sturdy with which to make arrows.\n\r",
	"$n begins looking carefully at the surrounding trees",

	"You can't seem to find anything sturdy enough.\n\r",
	"$n grunts and places $s hands on $s hips in exasperation.",

	"You find an acceptable branch and begin crafting your arrow.\n\r",
	"$n picks a long, slender branch and begins crafting $s arrow.",

	TRUE
    },
    {
	PULSE_VIOLENCE,		SKILL_INSTRUMENT,	10,

	"You try to attach the fletching to the shaft...\n\r",
	"$n begins binding the fletching to the shaft...",

	"You break your carefully picked shaft.\n\r",
	"$n breaks the shaft, and throws the broken stick to the ground.",

	"You craft a fine arrow.\n\r",
	"$n smoothes the feathers and inspects $s newly made arrow.",

	TRUE
    },
    {
	0,			0,			0
    }
};

void do_instrument(struct char_data *ch, char *argument, int command)
{
    struct obj_data *obj;

    if (!can_do(ch, SKILL_INSTRUMENT, FALSE))
	return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) 
    {
	send_to_char("You must be in the woods to craft an instrument\n\r",
		     ch);
	return;
    }

    // drag out the actual construction    
    (new instrument(ch))->process(0);
}
#endif

void do_craft(struct char_data *ch, char *arg, int cmd)
{
    char buf[MAX_INPUT_LENGTH];

    one_argument(arg,buf);

    if(!buf) 
    {
	send_to_char("Have you been neglecting your thorazine lately?\n\r",ch);
	return;
    }

    if (!str_cmp(buf, "arrow")) 
	do_fletchery(ch,arg,cmd);
    else if (!str_cmp(buf, "bow"))
	do_bowyery(ch,arg,cmd);
    else {
	send_to_char("C'mon chief, select between: arrow & bow.\n\r",ch);
	return;
    }
}   

