/* ************************************************************************
 *  file: handler.c , Handler module.                      Part of DIKUMUD *
 *  Usage: Various routines for moving about objects/players               *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: egreen $
*  $Date: 1996/03/26 05:10:19 $
*  $Revision: 1.32 $
 ************************************************************************* */

#include "config.h"

#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <assert.h>
#if USE_stdlib
#include <stdlib.h>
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

int affect_event(AffectTimer* timer, int now);

void affect_modify(struct char_data *ch,byte loc, long mod,
		   long bitv, bool add)
{
    int i;
    
    switch(loc)
    {
    case APPLY_IMMUNE:
	if (add)
	    SET_BIT(ch->immune, mod);
	else
	    REMOVE_BIT(ch->immune, mod);
	break;
	
    case APPLY_SUSC:
	if (add)
	    SET_BIT(ch->susc, mod);
	else
	    REMOVE_BIT(ch->susc, mod);
	break;
	
    case APPLY_M_IMMUNE:
	if (add)
	    SET_BIT(ch->M_immune, mod);
	else
	    REMOVE_BIT(ch->M_immune, mod);
	break;
	
    case APPLY_SPELL:
	if (add)
	    SET_BIT(ch->affected_by, mod);
	else
	    REMOVE_BIT(ch->affected_by, mod);
	break;
	
    case APPLY_SEX:
	GET_SEX(ch) = (!(ch->sex-1))+1;
	break;

    case APPLY_SKILL:
	{
	    int skill, amt;
		
	    if(!ch->skills) return;
	    skill = (mod >> 16) & 0xffff;
	    amt = mod && 0xffff;
	    if(skill < 0 || skill > MAX_SKILLS)
	    {
		print_log("bad skill apply: %d %d\n", skill, mod);
	    }
	    else if(add)
		ch->skills[skill].learned += amt;
	    else
		ch->skills[skill].learned -= amt;
	}
	break;
	    
    default:
	if (add) {
	    SET_BIT(ch->affected_by, bitv);
	} else {
	    REMOVE_BIT(ch->affected_by, bitv);
	    mod = -mod;
	}
	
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
	    ch->abilities.str += mod;
	    break;
	    
	case APPLY_DEX:
	    ch->abilities.dex += mod;
	    break;
	    
	case APPLY_INT:
	    ch->abilities.intel += mod;
	    break;
	    
	case APPLY_WIS:
	    ch->abilities.wis += mod;
	    break;
	    
	case APPLY_CON:
	    ch->abilities.con += mod;
	    break;
	    
	case APPLY_AGE:
	    ch->birth -= SECS_PER_MUD_YEAR*mod;
	    break;
	    
	case APPLY_CHAR_WEIGHT:
	    GET_WEIGHT(ch) += mod;
	    break;
	    
	case APPLY_CHAR_HEIGHT:
	    GET_HEIGHT(ch) += mod;
	    break;
	    
	case APPLY_MANA:
	    ch->max_mana += mod;
	    break;
	    
	case APPLY_HIT:
	    ch->max_hit += mod;
	    break;
	    
	case APPLY_MOVE:
	    ch->max_move += mod;
	    break;
	    
	case APPLY_AC:
	    GET_AC(ch) += mod;
	    break;
	    
	case APPLY_HITROLL:
	    GET_HITROLL(ch) += mod;
	    break;
	    
	case APPLY_DAMROLL:
	    GET_DAMROLL(ch) += mod;
	    break;
	    
	case APPLY_SAVING_PARA:
	    ch->apply_saving_throw[0] += mod;
	    break;
	    
	case APPLY_SAVING_ROD:
	    ch->apply_saving_throw[1] += mod;
	    break;
	    
	case APPLY_SAVING_PETRI:
	    ch->apply_saving_throw[2] += mod;
	    break;
	    
	case APPLY_SAVING_BREATH:
	    ch->apply_saving_throw[3] += mod;
	    break;
	    
	case APPLY_SAVING_SPELL:
	    ch->apply_saving_throw[4] += mod;
	    break;
	    
	case APPLY_SAVE_ALL: 
	    {
		for (i=0;i<=4;i++)
		    ch->apply_saving_throw[i] += mod;
	    }
	    break;
	    
	case APPLY_HITNDAM:
	    GET_HITROLL(ch) += mod;
	    GET_DAMROLL(ch) += mod;
	    break; 
	    
	case APPLY_BACKSTAB:
	    if (!ch->skills) return;
	    ch->skills[SKILL_BACKSTAB].learned += mod;
	    break;
	    
	case APPLY_KICK:
	    if (!ch->skills) return;
	    ch->skills[SKILL_KICK].learned += mod;
	    break;
	    
	case APPLY_SNEAK:
	    if (!ch->skills) return;
	    ch->skills[SKILL_SNEAK].learned += mod;
	    break;
	    
	case APPLY_HIDE:
	    if (!ch->skills) return;
	    ch->skills[SKILL_HIDE].learned += mod;
	    break;
	    
	case APPLY_BASH:
	    if (!ch->skills) return;
	    ch->skills[SKILL_BASH].learned += mod;
	    break;

	case APPLY_PICK:
	    if (!ch->skills) return;
	    ch->skills[SKILL_PICK_LOCK].learned += mod;
	    break;

	case APPLY_STEAL:
	    if (!ch->skills) return;
	    ch->skills[SKILL_STEAL].learned += mod;
	    break;

	case APPLY_TRACK:
	    if (!ch->skills) return;
	    ch->skills[SKILL_HUNT].learned += mod;
	    break;

	case APPLY_RIDE:
	    if(!ch->skills) return;
	    ch->skills[SKILL_RIDE].learned += mod;
	    break;

        case APPLY_NUM_DICE:
            ch->damnodice += mod;
            break;

        case APPLY_SIZE_DICE:
            ch->damsizedice += mod;
            break;

        case APPLY_BHD:
            ch->damnodice += mod;
            ch->damsizedice += mod;
            break;

        case APPLY_ATTACK_TYPE:
            ch->attack_type = mod;
            break;

	case APPLY_SPEED:
	    if(add)
		ch->mult_att += mod;
	    else
		ch->mult_att -= mod;
	    break;

	case APPLY_MANA_REGEN:
	    if(add)
		ch->regen_mana += mod;
	    else
		ch->regen_mana -= mod;
	    update_regens(ch, updateMana);
	    break;
	    
	case APPLY_HIT_REGEN:
	    if(add)
		ch->regen_hit += mod;
	    else
		ch->regen_hit -= mod;
	    update_regens(ch, updateHP);
	    break;
	    
	case APPLY_MOVE_REGEN:
	    if(add)
		ch->regen_move += mod;
	    else
		ch->regen_move -= mod;
	    update_regens(ch, updateMove);
	    break;
	    
	case APPLY_THIRST:
	    if(add)
		ch->conditions[THIRST] = mod;
	    else
		ch->conditions[THIRST] = 0;
	    break;
	    
	case APPLY_HUNGER:
	    if(add)
		ch->conditions[FULL] = mod;
	    else
		ch->conditions[FULL] = 0;
	    break;
	    
	case APPLY_DRUNK:
	    if(add)
		ch->conditions[DRUNK] = mod;
	    else
		ch->conditions[DRUNK] = 0;
	    break;
	    
	default:
	    {
		print_log("bad apply: %s: %d", GET_NAME(ch), loc);
	    }
	    break;
	} /* switch */
    }
}

/* Insert an affect_type in a char_data structure
   Automatically sets apropriate bits and apply's */
struct affected_type* affect_to_char(struct char_data *ch,
				     struct affected_type *af,
				     event_func func)
{
    struct affected_type*	affected_alloc;
    AffectTimer*		timer;
    char			buf[256];
    
    CREATE(affected_alloc, struct affected_type, 1);
  
    *affected_alloc = *af;

    affected_alloc->next = ch->affected;
    ch->affected = affected_alloc;

    affected_alloc->holder = ch;
  
    affect_modify(ch, af->location, af->modifier, af->bitvector, TRUE);

    CREATE(timer, AffectTimer, 1);
    timer->affect = affected_alloc;
    affected_alloc->timer = (event_t*) timer;

    sprintf(buf, "affect: ch(%s) skill(%s)",
	    GET_NAME(ch), spell_name(affected_alloc->type));

    event_queue_pulse((event_t*) timer,
		      next_pulse(PULSE_PER_MUD_HOUR),
		      func ? func : (event_func) affect_event,
		      buf);
    
    return affected_alloc;
}



/* Remove an affected_type structure from a char (called when duration
   reaches zero). Pointer *af must never be NIL! Frees mem and calls 
   affect_location_apply                                                */
void affect_remove( struct char_data *ch, struct affected_type *af )
{
  struct affected_type *hjp;
  
  assert(ch->affected);
  
  affect_modify(ch, af->location, af->modifier,
		af->bitvector, FALSE);
  
  
  /* remove structure *af from linked list */
  
  if (ch->affected == af) {
    /* remove head of list */
    ch->affected = af->next;
  } else {
    
    for(hjp = ch->affected; (hjp->next) && (hjp->next != af); hjp = hjp->next);
    
    if (hjp->next != af) {
      log("Could not locate affected_type in ch->affected. (handler.c, affect_remove)");
      return;
    }
    hjp->next = af->next; /* skip the af element */
  }

  event_cancel(af->timer, 1);
  
  FREE ( af );
}



/* Call affect_remove with every spell of spelltype "skill" */
void affect_from_char( struct char_data *ch, short skill)
{
    struct affected_type *hjp, *naf;
  
    for(hjp = ch->affected; hjp; hjp = naf)
    {
	naf = hjp->next;
	if (hjp->type == skill)
	    affect_remove( ch, hjp );
    }  
}

void bit_affect_from_char(struct char_data* ch, long bits)
{
    struct affected_type *hjp, *naf;
  
    for(hjp = ch->affected; hjp; hjp = naf)
    {
	naf = hjp->next;
	if(hjp->bitvector & bits)
	    affect_remove(ch, hjp);
    }
}


/* Return if a char is affected by a spell (SPELL_XXX), NULL indicates 
   not affected                                                        */
bool affected_by_spell( struct char_data *ch, short skill )
{
  struct affected_type *hjp;
  
  for (hjp = ch->affected; hjp; hjp = hjp->next)
    if ( hjp->type == skill )
      return( TRUE );
  
  return( FALSE );
}



struct affected_type* affect_join(struct char_data *ch,
				  struct affected_type *af,
				  bool avg_dur, bool avg_mod )
{
  struct affected_type *hjp;
  
  for (hjp = ch->affected; hjp; hjp = hjp->next) {
    if ( hjp->type == af->type && hjp->location==af->location) {
      
      af->duration += hjp->duration;
      if (avg_dur)
	af->duration /= 2;
      
      af->modifier += hjp->modifier;
      if (avg_mod)
	af->modifier /= 2;
      
      affect_remove(ch, hjp);
      return affect_to_char(ch, af, NULL);
    }
  }
  return affect_to_char(ch, af, NULL);
}

void affect_remove_all(struct char_data* ch)
{
    struct affected_type* aff;
    
    while((aff = ch->affected) != 0)
    {
	affect_modify(ch, aff->location, aff->modifier,
		      aff->bitvector, FALSE);
	ch->affected = aff->next;

	event_cancel(aff->timer, 1);
	
	FREE(aff);
    }
}
    

/* Return the effect of a piece of armor in position eq_pos */
int apply_ac(struct char_data *ch, int eq_pos)
{
  assert(ch->equipment[eq_pos]);
  
  if (!(GET_ITEM_TYPE(ch->equipment[eq_pos]) == ITEM_ARMOR))
    return 0;
  
  switch (eq_pos) {
    
  case WEAR_BODY:
    return (3*ch->equipment[eq_pos]->value[0]);  /* 30% */
  case WEAR_HEAD:
    return (2*ch->equipment[eq_pos]->value[0]);  /* 20% */
  case WEAR_LEGS:
    return (2*ch->equipment[eq_pos]->value[0]);  /* 20% */
  case WEAR_FEET:
    return (ch->equipment[eq_pos]->value[0]);    /* 10% */
  case WEAR_HANDS:
    return (ch->equipment[eq_pos]->value[0]);    /* 10% */
  case WEAR_ARMS:
    return (ch->equipment[eq_pos]->value[0]);    /* 10% */
  case WEAR_OFFHAND:
    return (ch->equipment[eq_pos]->value[0]);    /* 10% */
  }
  return 0;
}

/* Cycles through the equipped gear and checks to see if anything is of
   the wrong alignment or of the wrong power level. - Rob */

void equip_align_update(struct char_data *ch)
{
   int pos;
   for (pos = 0; pos < MAX_WEAR; pos++)  
    if (ch->equipment[pos])
     if (equip_align_fail(ch, ch->equipment[pos])) {
       act("You feel sickened at the thought of wearing $p, and throw it to the ground!",FALSE, ch, ch->equipment[pos], 0, TO_CHAR);
       act("$n scowls in disgust, removes $p and throws it to the ground!",FALSE, ch, ch->equipment[pos], 0, TO_ROOM);
       obj_to_room(unequip_char(ch, pos), ch->in_room);
      } else 
       if (!IsLevelOk(ch, ch->equipment[pos])) 
         if (ch->in_room != NOWHERE ) {
           act("You hear insane laughter in your mind as $p is filled with the spirit of Loki and falls from your grasp!", FALSE, ch, ch->equipment[pos], 0, TO_CHAR);
           act("$n suddenly looks very sheepish and insecure...\n\r$n removes $p and stowes it away.", FALSE, ch, ch->equipment[pos], 0, TO_ROOM);
           obj_to_char(unequip_char(ch, pos), ch);
         } else {
           log("MAJOR ERROR: ch->in_room = NOWHERE when level drained and humming show tunes.");
           extract_obj(ch->equipment[pos]);
         }
 }

int equip_align_fail(struct char_data *ch, struct obj_data *obj)
{
    if (((IS_SET(obj->rest_flags, REST_ANTI_EVIL) && IS_EVIL(ch)) ||
	 (IS_SET(obj->rest_flags, REST_ANTI_GOOD) && IS_GOOD(ch)) ||
	 (IS_SET(obj->rest_flags, REST_ANTI_NEUTRAL) && IS_NEUTRAL(ch))) &&
        !IS_GOD(ch)) {
        if (ch->in_room != NOWHERE) 
	{
	    return(TRUE);
        }
	else
	{
	    log("MAJOR ERROR: DANGER WILL ROBINSON! DANGER! ch->in_room = NOWHERE when equipping char.");
	    extract_obj(obj);
	    return(TRUE);
        }
    }
    return(FALSE); 

}


void equip_char(struct char_data *ch, struct obj_data *obj, int pos)
{
  assert(pos>=0 && pos<MAX_WEAR);
  assert(!(ch->equipment[pos]));
  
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
    if(IsRacialWeapon(ch, obj))
      send_to_char("Your confidence swells as you wield the weaponry of your ancestors.\n\r", ch);
  }

  if (equip_align_fail(ch, obj)) {
    act("You feel sickened at the thought of wearing $p and throw it to the ground!", FALSE, ch, obj, 0, TO_CHAR);
    act("$n scowls in disgust, removes $p and throws it to the ground!", FALSE, ch, obj, 0, TO_ROOM);
    obj_to_room(obj, ch->in_room);
  } else
    raw_equip(ch, obj, pos);
}

/* Extract a ch completely from the world, and leave his stuff behind */
void extract_char(struct char_data *ch)
{
    struct affected_type *af;
    struct obj_data *i;
    struct char_data *k;
    struct descriptor_data *t_desc;
    int was_in, j;
  
    OccurToMob(ch, NULL, occurDelete, 0, NULL);
    
    if (ch->followers || ch->master)
	die_follower(ch);

    /* eliminate the character and all of it's polies... */
    while((k = pop_character(ch)) != 0)
    {
	if(IS_SET(ch->mob_act, ACT_POLYSELF))
	    extract_char(ch);
	ch = k;
    }
    
    if(ch->desc)
    {
	/* Forget snooping */
	if ((ch->desc->snoop.snooping) && (ch->desc->snoop.snooping->desc))
	    ch->desc->snoop.snooping->desc->snoop.snoop_by = 0;
    
	if (ch->desc->snoop.snoop_by) {
	    send_to_char("Your victim is no longer among us.\n\r",
			 ch->desc->snoop.snoop_by);
	    if (ch->desc->snoop.snoop_by->desc)
		ch->desc->snoop.snoop_by->desc->snoop.snooping = 0;
	}
    
	ch->desc->snoop.snooping = ch->desc->snoop.snoop_by = 0;
    }
  
    /* Must remove from room before removing the equipment! */
    was_in = ch->in_room;
    if(real_roomp(was_in))
	char_from_room(ch);

    if(IS_PC(ch))
	count_objects = FALSE;
    
    /* purge carried objects */
    while (ch->carrying)
    {
	i = ch->carrying;
	extract_obj(i);
    }

    /*
      equipment too
      */
  
    for (j=0; j<MAX_WEAR; j++)
	if ((i = ch->equipment[j]) != 0)
	    extract_obj(unequip_char(ch, j));

    /* and affects */
    while((af = ch->affected) != 0)
	affect_remove(ch, af);

    if(IS_PC(ch))
	count_objects = TRUE;
    
    stop_fighting(ch);
    stop_charging(ch);
    
    if (MOUNTED(ch))
	Dismount(ch, MOUNTED(ch), POSITION_STANDING);    

    if (RIDDEN(ch))
	Dismount(RIDDEN(ch), ch, POSITION_STANDING);

    /* pull the char from the list */
    char_from_world(ch);
    
    GET_AC(ch) = 100;
  
    t_desc = ch->desc;

    affect_remove_all(ch);
    
    /* make sure we don't leave events dangling around */
    for(j = 0 ; j < MAX_CHAR_TIMERS ; ++j)
	if(ch->timers[j])
	{
	    event_cancel(ch->timers[j], 1);
	    ch->timers[j] = 0;
	}
    
    if (!IS_PC(ch))
    {
	free_char(ch);
    }
    else if(!t_desc)
    {
	free_char(ch);
    }
    else if (t_desc)
    {
	t_desc->connected = CON_DISCONNECT;
	t_desc->character = 0;
    }
    
    actor_died(ch);		/* if we were the currently acting */
				/* character, make sure everybody knows */
				/* we're dead now */
}


void AddAffects( struct char_data *ch, struct obj_data *o)
{
    int i;

    for (i=0;i<MAX_OBJ_AFFECT;i++) {
	if (o->affected[i].location != APPLY_NONE) {
	    affect_modify(ch, o->affected[i].location,
			  o->affected[i].modifier, 0, TRUE);
	} else {
	    return;
	}
    }
}

int affect_event(AffectTimer* timer, int)
{
    struct affected_type*	aff = timer->affect;
    struct char_data*		caster = FindChar(aff->caster);
    
    if(aff->mana_cost)		// pay ongoing mana, if any
    {
	if(aff->duration > 0)	// decrement any duration associated
	    aff->duration--;
    
	if(caster &&
	   (GET_MANA(caster) > aff->mana_cost) &&
	   same_zone(aff->holder, caster))
	    use_mana(caster, aff->mana_cost);
	else
	    aff->duration = -1;
    }
    else
	aff->duration--;
    
    if(aff->duration <= 0 && IS_SET(aff->bitvector, AFF_CHARM))
    {
	/* charm is special, the duration is just a delay until
	   we start getting saves, we should probably find a better
	   way of dealing with this, but for now it works */
	if(!caster ||
	   NewSkillSave(caster, aff->holder, aff->type,
			aff->save_bonus, IMM_CHARM))
	    aff->duration = -1;
	else
	{
	    aff->save_bonus--;
	    aff->duration = 0;
	}
    }
    
    if(aff->duration < 0)	/* worn off... */
    {
	if((aff->type > 0) && (aff->type <= MAX_SKILLS))
	{
	    if (!aff->next || (aff->next->type != aff->type))
	    {
		if (*spell_wear_off_msg[aff->type])
		{
		    send_to_char(spell_wear_off_msg[aff->type], aff->holder);
		    send_to_char("\n\r", aff->holder);
		}
	    }
	}

	if (aff->expire_proc_pointer)
	    (aff->expire_proc_pointer)(aff->holder, "", 0);
	else
	    affect_remove(aff->holder, aff);
    }
    else
    {
	/* not expired, requeue */
	event_queue_pulse((event_t*) timer,
			  next_pulse(PULSE_PER_MUD_HOUR),
			  (event_func) affect_event,
			  NULL);
    }

    return 1;
}    


void update_speed(struct char_data* ch)
{
    struct affected_type*	aff;
    
    if(!IS_PC(ch))
	return;
    
    // figure base speed for class, etc.
    ch->mult_att = get_speed(ch);

    // update for direct affects
    for(aff = ch->affected ; aff ; aff = aff->next)
	if(aff->location == APPLY_SPEED)
	    ch->mult_att += aff->modifier;
    
    // update for object affects
    for(int i = 0 ; i < MAX_WEAR ; ++i)
    {
	struct obj_data* obj	= ch->equipment[i];
	if(obj)
	{
	    for(int j = 0 ; j < MAX_OBJ_AFFECT ; ++j)
	    {
		if(obj->affected[j].location == APPLY_SPEED)
		    ch->mult_att += obj->affected[j].modifier;
	    }
	}
    }
}
