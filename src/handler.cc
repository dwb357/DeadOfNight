/* ************************************************************************
 *  file: handler.c , Handler module.                      Part of DIKUMUD *
 *  Usage: Various routines for moving about objects/players               *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/27 15:49:12 $
*  $Revision: 1.67.2.4.2.2 $
 ************************************************************************* */

#include "config.h"

#include <cstdio>
#include <cctype>
#include <cassert>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "comm.h"
#include "db.h"
#include "handler.h"
#include "spells.h"
#include "utility.h"
#include "modify.h"
#include "multiclass.h"
#include "constants.h"
#include "spell_util.h"
#include "act.h"
#include "fight.h"
#include "opinion.h"
#include "race.h"
#include "track.h"
#include "interp.h"
#include "newsaves.h"
#include "actor.h"
#include "spelltab.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "periodic.h"
#include <cstdarg>

void char_data::affect_modify(byte loc, long mod, long bitv, bool add) {
    int i;
    
    switch(loc)
    {
    case APPLY_RESIST:
	if (add)
	    SET_BIT(resist, mod);
	else
	    REMOVE_BIT(resist, mod);
	break;
	
    case APPLY_SUSC:
	if (add)
	    SET_BIT(susc, mod);
	else
	    REMOVE_BIT(susc, mod);
	break;
	
    case APPLY_IMMUNE:
	if (add)
	    SET_BIT(immune, mod);
	else
	    REMOVE_BIT(immune, mod);
	break;
	
    case APPLY_SPELL:
	if (add)
	    SET_BIT(affected_by, mod);
	else
	    REMOVE_BIT(affected_by, mod);
	break;
	
    case APPLY_SEX:
	GET_SEX(this) = (!(sex-1))+1;
	break;

    case APPLY_ATTACK_TYPE:
	attack_type = add ? mod : 0;
	break;

    case APPLY_SKILL:
	{
	    int skill, amt;
		
	    if(!skills) return;
	    skill = (mod >> 16) & 0xffff;
	    amt = mod && 0xffff;
	    if(skill < 0 || skill > MAX_SKILLS)
	    {
		print_log("bad skill apply: %d %d", skill, mod);
	    }
	    else if(add)
		skills[skill].learned += amt;
	    else
		skills[skill].learned -= amt;
	}
	break;
	    
    default:
	if (add) {
	    SET_BIT(affected_by, bitv);
	} else {
	    REMOVE_BIT(affected_by, bitv);
	    mod = -mod;
	}
	
	if(bitv & AFF_PARALYSIS)
	    update_pos();

	switch(loc)
	{
	case APPLY_NONE:
	case APPLY_WEAPON_SPELL:
	case APPLY_EAT_SPELL:
	case APPLY_CLASS:
	case APPLY_LEVEL:
	case APPLY_GOLD:
	case APPLY_EXP:
	    break;
	    
	case APPLY_STR:
	    abilities.str += mod;
	    break;
	    
	case APPLY_DEX:
	    abilities.dex += mod;
	    break;
	    
	case APPLY_INT:
	    abilities.intel += mod;
	    break;
	    
	case APPLY_WIS:
	    abilities.wis += mod;
	    break;
	    
	case APPLY_CON:
	    abilities.con += mod;
	    break;
	    
	case APPLY_AGE:
	    birth -= SECS_PER_MUD_YEAR*mod;
	    break;
	    
	case APPLY_CHAR_WEIGHT:
	    GET_WEIGHT(this) += mod;
	    break;
	    
	case APPLY_CHAR_HEIGHT:
	    GET_HEIGHT(this) += mod;
	    break;
	    
	case APPLY_MANA:
	    max_mana += mod;
	    if(mana > GET_MAX_MANA(this))
		mana = GET_MAX_MANA(this);
	    break;
	    
	case APPLY_HIT:
	    max_hit += mod;
	    if(hit > GET_MAX_HIT(this))
		hit = GET_MAX_HIT(this);
	    if(mod < 0 && add)
	    {
		update_pos();
		if(GET_POS(this) == POSITION_DEAD)
		{
		    die(this);
		    return;
		}
	    }
	    else if(hit < -10)
		hit = -9;
	    update_pos();
	    break;
	    
	case APPLY_MOVE:
	    max_move += mod;
	    if(move > GET_MAX_MOVE(this))
		move = GET_MAX_MOVE(this);
	    break;
	    
	case APPLY_AC:
	    armor += mod;
	    break;
	    
	case APPLY_HITROLL:
	    GET_HITROLL(this) += mod;
	    break;
	    
	case APPLY_DAMROLL:
	    damroll += mod;
	    break;
	    
	case APPLY_SAVING_PARA:
	    apply_saving_throw[0] += mod;
	    break;
	    
	case APPLY_SAVING_ROD:
	    apply_saving_throw[1] += mod;
	    break;
	    
	case APPLY_SAVING_PETRI:
	    apply_saving_throw[2] += mod;
	    break;
	    
	case APPLY_SAVING_BREATH:
	    apply_saving_throw[3] += mod;
	    break;
	    
	case APPLY_SAVING_SPELL:
	    apply_saving_throw[4] += mod;
	    break;
	    
	case APPLY_SAVE_ALL: 
	    {
		for (i=0;i<=4;i++)
		    apply_saving_throw[i] += mod;
	    }
	    break;
	    
	case APPLY_HITNDAM:
	    GET_HITROLL(this) += mod;
	    damroll += mod;
	    break; 
	    
	case APPLY_BACKSTAB:
	    if (!skills) return;
	    skills[SKILL_BACKSTAB].learned += mod;
	    break;
	    
	case APPLY_KICK:
	    if (!skills) return;
	    skills[SKILL_KICK].learned += mod;
	    break;
	    
	case APPLY_SNEAK:
	    if (!skills) return;
	    skills[SKILL_SNEAK].learned += mod;
	    break;
	    
	case APPLY_HIDE:
	    if (!skills) return;
	    skills[SKILL_HIDE].learned += mod;
	    break;
	    
	case APPLY_BASH:
	    if (!skills) return;
	    skills[SKILL_BASH].learned += mod;
	    break;

	case APPLY_PICK:
	    if (!skills) return;
	    skills[SKILL_PICK_LOCK].learned += mod;
	    break;

	case APPLY_STEAL:
	    if (!skills) return;
	    skills[SKILL_STEAL].learned += mod;
	    break;

	case APPLY_TRACK:
	    if (!skills) return;
	    skills[SKILL_HUNT].learned += mod;
	    break;

	case APPLY_RIDE:
	    if(!skills) return;
	    skills[SKILL_RIDE].learned += mod;
	    break;

        case APPLY_NUM_DICE:
            damnodice += mod;
            break;

        case APPLY_SIZE_DICE:
            damsizedice += mod;
            break;

        case APPLY_BHD:
            damnodice += mod;
            damsizedice += mod;
            break;

	case APPLY_SPEED:
	    mult_att += mod;
	    break;

	case APPLY_MANA_REGEN:
	    regen_mana += mod;
	    update_regens(updateMana);
	    break;
	    
	case APPLY_HIT_REGEN:
	    regen_hit += mod;
	    update_regens(updateHP);
	    break;
	    
	case APPLY_MOVE_REGEN:
	    regen_move += mod;
	    update_regens(updateMove);
	    break;
	    
	case APPLY_THIRST:
	    if(add)
		conditions[THIRST] = mod;
	    else
		conditions[THIRST] = 0;
	    break;
	    
	case APPLY_HUNGER:
	    if(add)
		conditions[FULL] = mod;
	    else
		conditions[FULL] = 0;
	    break;
	    
	case APPLY_DRUNK:
	    if(add)
		conditions[DRUNK] = mod;
	    else
		conditions[DRUNK] = 0;
	    break;
	    
	default:
	    {
		print_log("bad apply: %s: %d", GET_NAME(this), loc);
	    }
	    break;
	} /* switch */
    }
}

/* Call affect_remove with every spell of spelltype "skill" */
void char_data::affect_from_char(short skill) {
    affected_type *hjp, *naf;
  
    for(hjp = affected; hjp; hjp = naf)
    {
	naf = hjp->next();
	if (hjp->type() == skill)
	    delete hjp;
    }  
}

void char_data::bit_affect_from_char(long bits) {
    affected_type *hjp, *naf;
  
    for(hjp = affected; hjp; hjp = naf)
    {
	naf = hjp->next();
	for(int i = 0 ; i < hjp->count() ; ++i)
	    if(hjp->bitvector(i) & bits)
	    {
		delete hjp;
		break;
	    }
    }

    REMOVE_BIT(affected_by, bits);
}


/* Return if a char is affected by a spell (SPELL_XXX)     */
bool char_data::affected_by_spell(short skill) {
  affected_type *hjp;
  
  for (hjp = affected; hjp; hjp = hjp->next())
    if ( hjp->type() == skill )
      return TRUE;
  
  return FALSE;
}

void char_data::enable_affects(bool enable) {
    affected_type* aff;

    for(aff = affected ; aff ; aff = aff->next())
	if(enable)
	    aff->affect();
	else
	    aff->unaffect();
}

void char_data::affect_remove_all() {
    struct affected_type* aff;
    
    while((aff = affected) != 0)
	delete aff;
}
    

/* Return the effect of a piece of armor in position eq_pos */
int apply_ac(obj_data* obj)
{
    assert(obj);
  
    if(GET_ITEM_TYPE(obj) != ITEM_ARMOR)
	return 0;
  
    switch (obj->eq_pos)
    {
    case WEAR_BODY:	return 3*obj->value[0];		/* 30% */
    case WEAR_HEAD:	return 2*obj->value[0];		/* 20% */
    case WEAR_LEGS:	return 2*obj->value[0];		/* 20% */
    case WEAR_FEET:	return obj->value[0];		/* 10% */
    case WEAR_HANDS:	return obj->value[0];		/* 10% */
    case WEAR_ARMS:	return obj->value[0];		/* 10% */
    case WEAR_OFFHAND:	return obj->value[0];		/* 10% */
    }
    return 0;
}

/* Cycles through the equipped gear and checks to see if anything is of
   the wrong alignment or of the wrong power level. - Rob */

void char_data::equip_align_update() {
   int pos;
   obj_data* item;
   
   for (pos = 1; pos < MAX_WEAR; pos++)  
    if ((item=FindObject(equipment[pos])))
     if (equip_align_fail(item)) {
       act("You feel sickened at the thought of wearing $p, and throw it to the ground!",FALSE, this, item, 0, TO_CHAR);
       act("$n scowls in disgust, removes $p and throws it to the ground!",FALSE, this, item, 0, TO_ROOM);
       obj_to_room(unequip_char(pos), in_room);
      } else 
       if (!IsLevelOk(this, item, false)) 
         if (in_room != NOWHERE ) {
           act("You hear insane laughter in your mind as $p is filled with the spirit of Loki and falls from your grasp!", FALSE, this, item, 0, TO_CHAR);
           act("$n suddenly looks very sheepish and insecure...\n\r$n removes $p and stows it away.", FALSE, this, item, 0, TO_ROOM);
           obj_to_char(unequip_char(pos), this);
         } else {
           log("MAJOR ERROR: ch->in_room = NOWHERE when level drained and humming show tunes.");
           extract_obj(item);
         }
 }

int char_data::equip_align_fail(obj_data *obj) {
    if (((IS_SET(obj->rest_flags, REST_ANTI_EVIL) && IS_EVIL(this)) ||
	 (IS_SET(obj->rest_flags, REST_ANTI_GOOD) && IS_GOOD(this)) ||
	 (IS_SET(obj->rest_flags, REST_ANTI_NEUTRAL) && IS_NEUTRAL(this))) &&
        !IS_GOD(this)) {
        if (in_room != NOWHERE) 
	{
	    return TRUE;
        }
	else
	{
	    log("MAJOR ERROR: DANGER WILL ROBINSON! DANGER! ch->in_room = NOWHERE when equipping char.");
	    extract_obj(obj);
	    return TRUE;
        }
    }
    return FALSE; 

}


void char_data::equip_char(obj_data *obj, int pos)
{
  assert(pos>0 && pos<MAX_WEAR);
  assert(!(equipment[pos]));
  
  if (obj->carried_by) {
    log("EQUIP: Obj is carried_by when equip.");
    abort();
  }
  
  if (obj->in_room!=NOWHERE) {
    log("EQUIP: Obj is in_room when equip.");
    abort();
    return;
  }
  
  if(GET_ITEM_TYPE(obj) == ITEM_WEAPON &&
     (pos == WEAR_ONHAND || pos == WEAR_OFFHAND)) {
    if(IsRacialWeapon(obj))
      send_to_char("Your confidence swells as you wield the weaponry of your ancestors.\n\r");
  }

  if (equip_align_fail(obj)) {
    act("You feel sickened at the thought of wearing $p and throw it to the ground!", FALSE, this, obj, 0, TO_CHAR);
    act("$n scowls in disgust, removes $p and throws it to the ground!", FALSE, this, obj, 0, TO_ROOM);
    obj_to_room(obj, in_room);
  } else
    raw_equip(obj, pos);
}

/* Extract a ch completely from the world, and leave his stuff behind */
void char_data::extract_char() {
    affected_type *af;
    char_data *k;
    int was_in, j;
    
    if(this!=FindChar(Ident())) {
        print_log("Extracting %s not in world!",GET_NAME(this));
        print_log("Bringing %s to world temporarily",GET_NAME(this));
        char_to_world();
    }
  
    if (!followers.empty() || master)
	die_follower(this);

    char_data* ch=this;
    /* eliminate the character and all of it's polies... */
    // Smith - Extreme, Dodgyness!;
    while((k = pop_character(this)) != 0)
    {
	if(IS_SET(ch->mob_act, ACT_POLYSELF))
	    ch->extract_char();
	ch = k;
    }
    
    if(ch->desc)
    {
	/* Forget snooping */
	char_data* snoop_targ;
	if ((snoop_targ=FindChar(ch->desc->snoop.snooping)) && (snoop_targ->desc))
	    snoop_targ->desc->snoop.snoop_by = 0;
    
	if ((snoop_targ=FindChar(ch->desc->snoop.snoop_by))) {
	    snoop_targ->send_to_char("Your victim is no longer among us.\n\r");
	    if (snoop_targ->desc)
		snoop_targ->desc->snoop.snooping = 0;
	}
    
	ch->desc->snoop.snooping = ch->desc->snoop.snoop_by = 0;
    }
  
    /* Must remove from room before removing the equipment! */
    was_in = ch->in_room;
    if(real_roomp(was_in))
	ch->char_from_room();

    if(IS_PC(ch))
	count_objects = FALSE;
    
    /* purge carried objects */
    obj_data* item;
    while (!ch->carrying.empty())
        if ((item=FindObject(ch->carrying.back())))
	    extract_obj(item);
	else {
	    print_log("Bad stuff happening with inventory in extract_char");
	    ch->carrying.pop_back();
	}

    /*
      equipment too
      */
  
    for (j=1; j<MAX_WEAR; j++)
	if ((ch->equipment[j]))
	    extract_obj(ch->unequip_char(j));

    /* and affects */
    while((af = ch->affected) != 0)
	delete af;

    if(IS_PC(ch))
	count_objects = TRUE;
    
    ch->stop_fighting();
    ch->stop_charging();
    
    if (MOUNTED(ch))
	ch->Dismount(POSITION_STANDING);    

    if (RIDDEN(ch))
	ch->ThrowRider(POSITION_STANDING);

    /* pull the char from the list */
    ch->char_from_world();
    
    ch->affect_remove_all();
    
    /* make sure we don't leave events dangling around */
    for(j = 0 ; j < MAX_CHAR_TIMERS ; ++j)
	if(ch->timers[j])
	{
	    delete ch->timers[j];
	    ch->timers[j] = 0;
	}
    
    if (!IS_PC(ch) || !ch->desc)
	ch->kill();
    else
	ch->desc->connected = CON_DISCONNECT;
    
    actor_died(ch);		/* if we were the currently acting */
				/* character, make sure everybody knows */
				/* we're dead now */
}


void char_data::AddAffects(obj_data *o) {
    int i;

    for (i=0;i<MAX_OBJ_AFFECT;i++) {
	if (o->affected[i].location != APPLY_NONE) {
	    affect_modify(o->affected[i].location,
			  o->affected[i].modifier, 0, TRUE);
	} else {
	    return;
	}
    }
}

void char_data::update_speed() {
    affected_type*	aff;
    
    if(!IS_PC(this))
	return;
    
    // figure base speed for class, etc.
    mult_att = get_speed();

    // update for direct affects
    for(aff = affected ; aff ; aff = aff->next())
	for(int i = 0 ; i < aff->count() ; ++i)
	    if(aff->location(i) == APPLY_SPEED)
		mult_att += aff->modifier(i);
    
    // update for object affects
    for(int i = 1 ; i < MAX_WEAR ; ++i)
    {
	obj_data* obj = FindObject(equipment[i]);
	if(obj)
	{
	    for(int j = 0 ; j < MAX_OBJ_AFFECT ; ++j)
	    {
		if(obj->affected[j].location == APPLY_SPEED)
		    mult_att += obj->affected[j].modifier;
	    }
	}
    }
}

void char_data::disable_equipment(obj_data** char_eq) {
    for(int i = 1 ; i < MAX_WEAR ; i++) 
    {
	if (equipment[i])
	    char_eq[i] = unequip_char(i);
	else
	    char_eq[i] = 0;
    }
}

void char_data::enable_equipment(obj_data** char_eq) {
    for(int i = 1 ; i < MAX_WEAR ; i++) 
	if(char_eq[i])
	    raw_equip(char_eq[i], i);
}

affected_type* char_data::find_affect(short skill) {
    affected_type *hjp;
  
    for (hjp = affected; hjp; hjp = hjp->next())
	if ( hjp->type() == skill )
	    return hjp;
  
    return NULL;
}
