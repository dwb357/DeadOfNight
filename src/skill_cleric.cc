/*
*  $Author: dwb $
*  $Date: 1996/02/07 06:25:16 $
*  $Revision: 1.7 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <strings.h>

#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "skills.h"
#include "spells.h"
#include "handler.h"
#include "utility.h"
#include "util_num.h"
#include "constants.h"
#include "multiclass.h"
#include "magicutils.h"
#include "periodic.h"
#include "craft.h"
#include "db.h"
#include "find.h"

int prayer_event(struct affected_type* aff, int now)
{
    struct char_data *ch;
    int flag = 0;

    ch = aff->holder;
    if (ch->fighting || GET_POS(ch)!=POSITION_RESTING ||
	!IS_AFFECTED(ch, AFF_MEDITATE))
	flag = 1;

    affect_remove(aff->holder, aff);

    if (flag)
	return 0;

    send_to_char("Your god is pleased and rewards your devotion.\n\r", ch);

    return 0;
}

void do_prayer (struct char_data *ch, char *argument, int command)
{
  struct affected_type *aff;

  if (!can_do(ch, SKILL_PRAYER, FALSE))
    return;

  if (HasClass(ch, CLASS_PALADIN) && GET_ALIGNMENT(ch) < 350)
  {
    send_to_char("Your god will not reward such wicked behaviour.\n\r", ch);
    return;
  }

  if(IS_SET(ch->affected_by, AFF_MEDITATE))
  {
    send_to_char("You are already deep in prayer.\n\r", ch);
    return;
  }

  if ( ch->skills[SKILL_PRAYER].learned < dice (1,101) ) {
    send_to_char ("You attempt to pray to your deity, but lose focus.\n\r",ch);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_PRAYER, 0);
  }
  else
  {
    ch->position=POSITION_RESTING; /* is meditating */
    send_to_char ("You kneel, lowering your head, and begin praying to your deity.\n\r",ch);
    act ("$n kneels, lowering $s head, and begins praying to $s deity.",TRUE,ch,0,0,TO_ROOM);

    aff = MakeAffect(ch, ch, SPELL_TYPE_SPELL,
		     SKILL_PRAYER, APPLY_NONE, 0, AFF_MEDITATE,
		     0, 0, FALSE, FALSE, FALSE,
		     NULL, (event_func) prayer_event);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

static craft_stage consecrate_stages[] =
{
    {
	PULSE_VIOLENCE,		SKILL_CONSECRATE,	10,
	
	"You light some sweet incense and move about the room.\n\r",
	"$n lights some sweet incense and moves about the room.",

	"The spirits just don't seem to be with you today.\n\r",
	"$n sighs unhappily and looks around."
	},
    
    {
	PULSE_VIOLENCE,		SKILL_CONSECRATE,	10,
	
	"You settle into deep prayer.\n\r",
	"$n settles into deep prayer.",

	"Concentrate!  You've got to concentrate better.\n\r",
	"$n sighs unhappily and looks around."
	},

    {
	PULSE_VIOLENCE,		SKILL_CONSECRATE,	10,
	
	"You begin to dance around the room.\n\r",
	"$n begins to dance around the room.",

	"'one - two - THREE - four' you club footed ox!\n\r",
	"$n trips over his own feet and goes sprawling",

	"It is done.  You sigh happily.\n\r",
	"$n sighs and pronounces, 'It is done!'"
	},

    {
	0,			0,			0
	}
};

void consecrate(craft_event* event, int success)
{
    struct char_data*	ch = FindChar(event->player);
    
    if(!ch)
	return;
    
    if(success)
    {
	struct room_data*	rp = real_roomp(ch->in_room);
	
	if(!rp)
	    return;
	
	SET_BIT(rp->room_flags, SACRED);
    }
    else
	LearnFromMistake(ch, SKILL_CONSECRATE, 1);
}

void do_consecrate(char_data* ch, char* args, int cmd)
{
    struct room_data*	rp = real_roomp(ch->in_room);
    
    if(!rp)
    {
	send_to_char("Where are you anyway?\n\r", ch);
	print_log("Consecrate used by %s in unknown room %d\n",
		  GET_NAME(ch), ch->in_room);
    }
    else if(IS_SET(rp->room_flags, SACRED))
    {
	send_to_char("This is already holy ground.\n\r", ch);
    }
    else
	start_craft(NULL, ch, consecrate_stages, consecrate, NULL);
}

void desecrate(craft_event* event, int success)
{
    struct char_data*	ch = FindChar(event->player);
    
    if(!ch)
	return;
    
    if(success)
    {
	struct room_data*	rp = real_roomp(ch->in_room);
	
	if(!rp)
	    return;
	
	REMOVE_BIT(rp->room_flags, SACRED);
    }
    else
	LearnFromMistake(ch, SKILL_CONSECRATE, 1);
}

static craft_stage desecrate_stages[] = 
{
    {
	PULSE_VIOLENCE,		SKILL_CONSECRATE,	10,

	"You spread foul incense around the room.\n\r",
	"$n begins to spread foul incense around the room.",

	"You just can't go through with it.\n\r",
	"$n sighs in disgust."
	},
    
    {
	PULSE_VIOLENCE,		SKILL_CONSECRATE,	10,

	"You shit and piss on everything in sight.\n\r",
	"$n shits and pisses on everything in sight.",

	"You just can't go through with it.\n\r",
	"$n sighs in disgust.",

	"It is done.  You cackle maniacally.\n\r",
	"$n cackles maniacally and pronounces, 'It is done!'"
	},

    {
	0,			0,			0
	}
};

	
void do_desecrate(char_data* ch, char* args, int cmd)
{
    struct room_data*	rp = real_roomp(ch->in_room);
    
    if(!rp)
    {
	send_to_char("Where are you anyway?\n\r", ch);
	print_log("Desecrate used by %s in unknown room %d\n",
		  GET_NAME(ch), ch->in_room);
    }
    else if(!IS_SET(rp->room_flags, SACRED))
    {
	send_to_char("This is not holy ground.\n\r", ch);
    }
    else
	start_craft(NULL, ch, desecrate_stages, desecrate, NULL);
}


static craft_stage last_rite_stages[] =
{
    {
	PULSE_VIOLENCE,		SKILL_LAST_RITE,	10,

	"You begin to dig a shallow grave.\n\r",
	"$n begins to dig a hole in the ground.",

	"Damn!  A rock, can't finish it here.\n\r",
	"$n mutters as his shovel hits a rock.",

	"You finish your hole and plant the corpse.\n\r",
	"$n finishs the grave and says a few words over the corpse."
	},

    {
	0,			0,			0
	}
};


void last_rite(craft_event* event, int success)
{
    struct char_data*	ch = FindChar(event->player);
    
    if(!ch)
	return;
    
    if(success)
    {
	struct obj_data*	obj = FindObject((OBJECT) event->extra);
	
	obj->char_vnum = 0;	// prevent spirit counting
	
	if(obj)
	    extract_obj(obj);
    }
    else
	LearnFromMistake(ch, SKILL_LAST_RITE, 1);
}

void do_last_rite(char_data* ch, char* args, int cmd)
{
    struct obj_data*	corpse;
    struct room_data*	rp = real_roomp(ch->in_room);
    
    if(!rp)
    {
	send_to_char("Where are you anyway?\n\r", ch);
	print_log("last rite used by %s in unknown room %d",
		  GET_NAME(ch), ch->in_room);
    }
    else if((corpse = get_obj_in_list_vis(ch, args, rp->contents)) == NULL)
	send_to_char("You can't seem to find it.\n\r", ch);
    else if(corpse->type_flag != ITEM_CONTAINER ||
	    corpse->value[3] == 0 ||
	    strncmp(ss_data(corpse->name), "corpse ", 7))
	send_to_char("You can only give last rites to corpses.\n", ch);
    else
	start_craft(NULL, ch, last_rite_stages, 
		    last_rite, (void*) corpse->myIdent);
}
