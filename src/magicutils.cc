/*
**  magicutils -- stuff that makes the magic files easier to read.
*
* Copyright 1995-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/27 15:49:13 $
*  $Revision: 1.28.2.2.2.2 $
*/

#include "config.h"

#include <cstdio>
#include <cassert>

#include "structs.h"
#include "comm.h"
#include "spells.h"
#include "handler.h"
#include "multiclass.h"
#include "utility.h"
#include "fight.h"
#include "db.h"
#include "act.h"
#include "utils.h"
#include "periodic.h"
#include "util_str.h"
#include "spelltab.h"

int char_data::CHARM_COST(char_data* vict)  {
    return (GET_MAX_LEVEL(vict) + 9) / 10;
};

void char_data::MakeCharmed(char_data* victim,
                        int level_in, int spell_type, int bonus,
                        bool summoned = TRUE) {
    MakeCharmed(victim, level_in, spell_type,
                bonus, CHARM_COST(victim), summoned);
}

void char_data::MakeCharmed(char_data* victim,
                        bool summoned = TRUE)
{
    MakeCharmed(victim, GET_MAX_LEVEL(this),
                0, 0, 0, summoned);
}

void char_data::SwitchStuff(char_data *taker) {
    obj_data *obj;
    int j;
  
    /*
     *  take all the stuff from the giver, put in on the
     *  taker
     */
  
    while(!carrying.empty())
    {
	obj = FindObject(carrying.back());
	if (obj) {
	    obj_from_char(obj);
	    obj_to_char(obj, taker);
	}
	else {
	    print_log("Bad stuff happening with mob inventories in SwitchStuff");
	    carrying.pop_back();
	}
    }
  
    for (j = 1; j< MAX_WEAR; j++) {
	if (equipment[j]) {
	    obj = unequip_char(j);
	    obj_to_char(obj, taker);
	}
    }
  
    // if the target isn't sexless, transfer their sex
    if(IS_NPC(taker) && taker->sex != SEX_NEUTRAL)
	taker->sex = sex;

    /*
     *    gold...
     */

    GET_GOLD(taker) = GET_GOLD(this);
  
    /*
     *   hit point, mana, movement, experience, align
     */

    GET_MANA(taker)=GET_MANA(this);
    GET_MOVE(taker)=GET_MOVE(this);
    GET_HIT(taker)=GET_HIT(this);

    taker->update_regens(updateAll);
  
    GET_EXP(taker) = GET_EXP(this);
    GET_ALIGNMENT(taker) = GET_ALIGNMENT(this);

    /*
     *  set savings throws, etc, if going into a mob
     */

    /*
     *  transfer class, level, spells/skills
     */
    taker->trust = trust;
    taker->god_cmds = god_cmds;
    
#if 0
    /* transfer skills backwards so they learn as well */
    if (IS_NPC(taker)) 
#endif
    {
	// copy over class and levels
	taker->clss = clss;
	for (j = 0;j<=MAX_LEVEL_IND;j++) {
	    taker->level[j] = level[j];
	    taker->high_level[j] = high_level[j];
	}
	taker->SET_MAX_LEVEL();

	// reset racial abilities, some may be level-specific
	taker->SetRacialAttribs();

	// copy skills
	if (!taker->skills)
	    taker->SpaceForSkills();
	for (j = 0; j< MAX_SKILLS; j++) {
	    taker->skills[j].learned = skills[j].learned;
	    taker->skills[j].recognize = skills[j].recognize;
	}
    }

    /*
     *  aliases
     */
    taker->aliases = aliases;
    aliases = 0;

    /*
     *  transfer hunger/thirst conditions
     */
    taker->conditions[FULL] = max(conditions[FULL], (byte) 1);
    taker->conditions[THIRST] = max(conditions[THIRST], (byte) 1);
    taker->conditions[DRUNK] = max(conditions[DRUNK], (byte) 0);

    /*
     *  set the timer to 0 to avoid any autorent timer conflictions...
     */
    if (!IS_NPC(taker))
	taker->timer=0;

    taker->birth=birth;

    /*
     *  transfer special flags and all affects
     */
    taker->flags = flags;
    taker->guild = guild;
    taker->guild_level = guild_level;

    trans_affects(taker);

    /*
     * transfer some ACT_* flags
     */
#define PORT_FLAGS	ACT_IT
    taker->mob_act = ((taker->mob_act & ~PORT_FLAGS) |
		      (mob_act & PORT_FLAGS));
}


void char_data::FailCharm(char_data *victim) {
  if (IS_NPC(victim)) {
      StartFight(victim, 0, true);
  } else {
    victim->send_to_char("You feel charmed, but the feeling fades.\n\r");
  }
}

void char_data::FailSleep(char_data *victim) {  
  victim->send_to_char("You feel sleepy for a moment,but then you recover\n\r");
  if (IS_NPC(victim))
    if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
	StartFight(victim, 0, true);
}


void char_data::FailPara(char_data *victim) {
  victim->send_to_char("You feel frozen for a moment,but then you recover\n\r");
  if (IS_NPC(victim))
    if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
	StartFight(victim, 0, true);
}

void char_data::FailCalm(char_data *victim) {
    victim->send_to_char("You feel happy and easygoing, but the effect soon fades.\n\r");
    if (IS_NPC(victim))
	StartFight(victim, 0, true);
}

int char_data::summon_check() {
    room_data* rp = real_roomp(in_room);

    if(IS_SET(rp->room_flags, NO_SUMMON))
    {
	send_to_char("A mysterious force prevents your summoning\n\r");
	return 1;
    }

    return 0;
}

void char_data::identify(obj_data* obj)
{
    bool found = false;
    obj_affected_type *aff;
    int i;
    char buf[MAX_STRING_LENGTH],
	buf2[MAX_STRING_LENGTH],
	buf3[MAX_STRING_LENGTH];
 

    send_to_char("You feel informed:\n\r");
   
    print_ch(this, "Object '%s', Item type: ", OBJ_NAME(obj));
    sprinttype(GET_ITEM_TYPE(obj),item_types,buf);
    send_to_char(buf);
    send_to_char("\n\r");
   
    send_to_char("Item is: ");
    sprintbit( obj->extra_flags,extra_bits,buf);
    send_to_char(buf);
    send_to_char("\n\r");

    print_ch(this, "Level: %d  Rest: ", obj->level);
    if(!obj->rest_flags)
	send_to_char("NONE\n\r");
    else
    {
	sprintbit(obj->rest_flags, rest_bits, buf);
	send_to_char(buf);
	send_to_char("\n\r");
    }
  
    print_ch(this,"Weight: %ld, Value: %ld, Rent cost: %ld\n\r",
	     obj->weight, obj->cost,
	     obj->cost_per_day);

    switch (GET_ITEM_TYPE(obj)) {
    case ITEM_SCROLL:
    case ITEM_POTION:
	print_ch(this, "Level %ld spells of:\n\r",   obj->value[0]);
	if (obj->value[1] >= 1) {
	    print_ch(this, "  %s\n\r", spell_name(obj->value[1]));
	}
	if (obj->value[2] >= 1) {
	    print_ch(this, "  %s\n\r", spell_name(obj->value[2]));
	}
	if (obj->value[3] >= 1) {
	    print_ch(this, "  %s\n\r", spell_name(obj->value[3]));
	}
	break;

    case ITEM_WAND:
    case ITEM_STAFF:
	print_ch(this, "Has %ld charges, with %ld charges left.\n\r",
		 obj->value[1],
		 obj->value[2]);

	print_ch(this, "Level %ld spell of:\n\r",    obj->value[0]);

	if (obj->value[3] >= 1) {
	    print_ch(this, "  %s\n\r", spell_name(obj->value[3]));
	}
	break;

    case ITEM_WEAPON:
	print_ch(this, "Damage: %s for %ldd%ld\n\r", 
		 attack_hit_text[obj->value[3]].plural,
		 obj->value[1], obj->value[2]);
	break;

    case ITEM_FIREWEAPON:
	print_ch(this, "Max range is %ld rooms\n\rType of bow [must match arrow type #] is %ld\n\r",
		 obj->value[2],
		 obj->value[3]);
	break;

    case ITEM_MISSILE:
	print_ch(this,
		 "Change of breaking on impact is %ld%%\n\r"
		 "Damage is %ldD%ld\n\r"
		 "Type of arrow [must match bow type #] is %ld\n\r",
		 obj->value[0],
		 obj->value[1],
		 obj->value[2],
		 obj->value[3]);
	break;

    case ITEM_ARMOR:
	print_ch(this, "AC-apply is %ld\n\r", obj->value[0]);
	break;

    case ITEM_INSTRUMENT:
	sprinttype(obj->value[0], instrument_types, buf);
	print_ch(this, "Instrument type is: %s\n\r", buf);
	break;
    }

    for (aff = obj->affected, i=0 ; i<MAX_OBJ_AFFECT ; aff++, i++) {
	if((aff->location != APPLY_NONE) && (aff->modifier != 0)) {
	    if (!found) {
		send_to_char("Can affect you as:\n\r");
		found = TRUE;
	    }

	    sprinttype(aff->location,apply_types,buf2);
	    switch(aff->location) {
	    case APPLY_SPELL:
		sprintbit(aff->modifier, affected_bits, buf3);
		print_ch(this, "    Affects: %s By %s\n\r", buf2, buf3);
		break;

	    case APPLY_WEAPON_SPELL:
	    case APPLY_EAT_SPELL:
		print_ch(this, "    Affects: %s By %s\n\r", buf2,
			 spell_name(aff->modifier));
		break;

	    case APPLY_RESIST:
	    case APPLY_IMMUNE:
	    case APPLY_SUSC:
		sprintbit(aff->modifier, immunity_names, buf3);
		print_ch(this, "    Affects: %s By %s\n\r", buf2, buf3);
		break;

	    default:
		print_ch(this, "    Affects: %s By %ld\n\r", buf2,aff->modifier);
	    }
	}
    }
}
