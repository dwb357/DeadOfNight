/**************************************************************************
*  file: newmagic.c , Implementation of spells.           Forbidden Lands *
*  Usage : The actual effect of magic.                    (DIKUMUD)       *
*
*  $Author: dwb $
*  $Date: 1997/06/14 23:37:39 $
*  $Revision: 1.59.2.1 $
************************************************************************* */

#include "config.h"

#include <stdio.h>
#include <assert.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "spells.h"
#include "handler.h"
#include "limits.h"
#include "db.h"
#include "utility.h"
#include "fight.h"
#include "spell_util.h"
#include "multiclass.h"
#include "act.h"
#include "trap.h"
#include "magicutils.h"
#include "opinion.h"
#include "constants.h"
#include "newsaves.h"
#include "spelltab.h"
#include "util_str.h"
#include "recept.h"
#include "race.h"
#include "periodic.h"
#include "spell_proc.h"
#include "find.h"
#include "vnum.h"
#include "utils.h"
#include "hero.h"
#include "values.h"
#include "skills.h"

/************************/
/*** support routines ***/
/************************/

void fix_mob_bits(struct char_data *mob);
int web_fire_affect(struct char_data *ch, struct char_data *target);

struct affected_type* MakeAffect(struct char_data* caster,
			       struct char_data* target,
			       int spell_type,
			       int aff_type, int modifier,
			       int location, int bitvector,
			       int duration, int mana_cost,
			       bool add_affect, bool avg_dur, bool avg_mod,
			       expire_proc exp_func, event_func ev_func)
{
    struct affected_type af;

    if(spell_type == SPELL_TYPE_PAYSPELL)
	mana_cost = 0;

    af.timer = 0;
    af.type = aff_type;
    af.location = location;
    af.modifier = modifier;
    af.bitvector = bitvector;
    af.expire_proc_pointer = exp_func;
    af.save_bonus = 0;
    af.holder = target;
    
    if(duration && mana_cost && !(bitvector & AFF_CHARM))
    {
	if(spell_type == SPELL_TYPE_SPELL)
	    duration = 0;
	else
	{
	    mana_cost = 0;
	    caster = 0;
	}
    }
    else if(duration < 0)
	duration = 0;
    
    af.duration = duration;
    af.mana_cost = mana_cost;
    af.caster = caster ? caster->myIdent : 0;

    if(add_affect)
	return affect_to_char(target, &af, ev_func);
    else
	return affect_join(target, &af, avg_dur, avg_mod);
}

void MakeCharmed(struct char_data* caster, struct char_data* victim,
		 int level, int spell_type, int bonus)
{
/* create and initialize the affect */
    MakeAffect(caster, victim, SPELL_TYPE_SPELL,
	       spell_type, 0, 0, AFF_CHARM,
	       (GET_MAX_LEVEL(caster) + GET_INT(caster)) -
	       (GET_MAX_LEVEL(victim) + GET_INT(victim)) - bonus,
	       CHARM_COST(victim, caster),
	       FALSE, FALSE, FALSE,
	       (expire_proc) stop_follower, NULL);

    /* make sure the charmee doesn't still hate the charmer */
    if(!IS_PC(victim))
      RemHated(victim, caster);

    if(victim->fighting == caster->myIdent)
	stop_fighting(victim);
}

int wilderness(struct char_data *ch) 
{
    room_data* rp = real_roomp(ch->in_room);

    if(!rp)
	return FALSE;

    switch (rp->sector_type) {
    case SECT_FIELD:
    case SECT_FOREST:
    case SECT_HILLS:
    case SECT_MOUNTAIN:
    case SECT_DESERT:
	return (TRUE);
    default:
	return (FALSE);
    }
}

int underwater(struct char_data *ch)
{
    room_data* rp = real_roomp(ch->in_room);

    if(!rp)
	return FALSE;

    switch (rp->sector_type) {
    case SECT_UNDERWATER:
	return (TRUE);
    default:
	return (FALSE);
    }
}

/*** all successful poison spells have the extra capacity of stunning ***/
/*** the target, besides just poisoning them.                         ***/
void poison_effect(byte	level, struct char_data *ch, struct char_data *victim)
{
  if (NewSkillSave(ch, victim, SPELL_POISON, 0, IMM_POISON))
    return;

  send_to_char("Deadly poison runs through your body!\n\r",victim);
  act("$n is poisoned!",TRUE,victim,0,0,TO_ROOM);

  MakeAffect(0, victim, SPELL_TYPE_POTION,
             SPELL_POISON, -1, APPLY_STR, AFF_POISON,
             level, 0, TRUE, FALSE, FALSE, NULL, NULL);

  if (!IS_AFFECTED(victim, AFF_PARALYSIS)) {
    if (!saves_spell(victim, SAVING_SPELL, IMM_HOLD)) { 
      send_to_char("The poison overcomes you!", victim);
      act("$n is paralyzed by the poison!",TRUE,victim,0,0,TO_ROOM);
      stun_opponent(ch, victim, SPELL_POISON, 0);
    }
  }
}

/*** all successful cold spells have the extra capacity of freezing the ***/
/*** target this is simulated by reducing the strength of the victim by ***/ 
/*** one point. ***/
void cold_effect(byte level, struct char_data *victim)
{
  if (saves_spell(victim, SAVING_SPELL, IMM_COLD))
    return;

  send_to_char("You are frozen by the biting cold!\n\r", victim);
  act("$n's strength is sapped by the biting cold!",TRUE,victim,0,0,TO_ROOM);

  MakeAffect(0, victim, SPELL_TYPE_POTION,
             SPELL_WEAKNESS, -3, APPLY_STR, 0,
             level, 0, TRUE, FALSE, FALSE, NULL, NULL);
}

void wind_effect(byte level, struct char_data *victim)
{
  if (saves_spell(victim, SAVING_SPELL, 0))
    return;

  send_to_char("You're knocked to the ground by a blast of wind!\n\r", victim);
  act ("$n is knocked to the ground by a blast of wind!",TRUE,victim,0,0,TO_ROOM);

  GET_POS(victim)=POSITION_SITTING;
}

/***************************/
/*** generic area affect ***/
/***************************/

void area_affect(int level, int dam, struct char_data *ch,
                 long spell, long imm_type,
                 char mes1[MAX_STRING_LENGTH], char mes2[MAX_STRING_LENGTH])
{
    struct char_data *vict;
    struct char_data* nch;
    struct room_data* rp;
    
    act(mes1, FALSE, ch, 0, 0, TO_CHAR);
    act(mes1, TRUE, ch, 0, 0, TO_ROOM);

    rp = real_roomp(ch->in_room);
    
    for(nch = rp->people ; nch ; )
    {
	vict = nch;
	nch = vict->next_in_room;
	if(ch!=vict && !in_group(ch,vict)) 
	{
	    int done = dam;
		 
	    if(IS_IMMORTAL(vict))
		send_to_char(
			     "Some puny mortal tries to hurt you.\n\r", vict);
	    else 
	    {
		StartFight(ch, vict, 0);

		if(spell == SPELL_LAVA_STORM)
		    web_fire_affect(ch, vict);
		if(!damage(ch, vict, done, spell, NULL)) 
		{
		    if (spell==SPELL_ICE_STORM)
			cold_effect (level, vict);
		    else if (spell==SPELL_WIND_STORM)
			wind_effect (level, vict);
		}
	    }
	}
    }

    act(mes2, FALSE, ch, 0, 0, ACT_TO_ZONE);
}

/*********************/
/*** create spells ***/
/*********************/

void spell_light (byte level, struct char_data *ch, int type,
                 struct char_data *victim,  struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);

  if (!(tmp_obj = make_object(BALL_OF_LIGHT, VIRTUAL))) {
    log ("screwup in create light spell.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  tmp_obj->value[2] = -1;  /* eternal light */
  obj_to_char(tmp_obj,ch);

  act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
  act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_moonbeam(byte level, struct char_data *ch, int type,
                    struct char_data *victim,  struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);

  if (!OUTSIDE(ch)) {
    send_to_char("You must be outdoors to call upon the moon.\n\r",ch);
    return;
  }

  if (!weather_info.sunlight==SUN_DARK) {
    send_to_char("The moon is not out to help you.\n\r",ch);
    return;
  }

  if (!(tmp_obj = make_object(MOONBEAM_LIGHT, VIRTUAL))) {
    log ("screwup in moonbeam spell.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  tmp_obj->value[2] = -1;  /* eternal light */
  obj_to_char(tmp_obj,ch);

  send_to_char("You creates a lantern from beams of moonlight.\n\r",ch);
  act("$n creates a lantern from beams of moonlight.",TRUE,ch,0,0,TO_ROOM);
}

void spell_create_food(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);
  assert(level >= 0);

  if(!(tmp_obj=make_object(MUSHROOM, VIRTUAL))) {
    log ("screwup in create food.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  tmp_obj->value[0]=MAX(10, level/2); /* 5 to 25 hours */
  tmp_obj->value[3]=0; /* not poisoned */
  obj_to_char(tmp_obj,ch); 

  act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
  act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_goodberry(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);
  assert(level >= 0);

  if (!wilderness(ch)) {
      send_to_char ("You are not near any fruit bearing plants.\n\r",ch);
      return;
  }

  if(!(tmp_obj=make_object(GOODBERRY, VIRTUAL))) {
    log ("screwup in goodberry.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  tmp_obj->value[0]=MAX(5, level); /* 5 to 50 hours */
  tmp_obj->value[3]=0; /* not poisoned */
  obj_to_char(tmp_obj,ch);

  send_to_char("You wave your hands and receive a special berry from a fruit bearing plant.\n\r",ch);
  act("$n waves $s hands and a fruit bearing plant offers a special berry.",TRUE,ch,0,0,TO_ROOM);
}

void spell_create_water(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
    struct obj_data *tmp_obj = 0;
    int		room;
    
    assert(ch);
    assert(level >= 0);

    if(obj)
    {
	if(obj->type_flag != ITEM_DRINKCON)
	{
	    send_to_char("You can't put water in that.\n\r", ch);
	    return;
	}
	
	tmp_obj = obj;

	act("$n waves $s hands over $p.",
	    TRUE,ch,tmp_obj,0,TO_ROOM);
	act("You wave your hands over $p.",
	    FALSE,ch,tmp_obj,0,TO_CHAR);
	
	if(tmp_obj->value[2] != LIQ_WATER)
	    tmp_obj->value[2] = LIQ_SLIME;
    }
    else if(!(tmp_obj=make_object(WATER_BARREL, VIRTUAL))) 
    {
	log ("screwup in create water.");
	send_to_char("This spell is experiencing technical difficulty.\n\r", 
		     ch);
	return;
    }
    else
    {
	act("$n waves $s hands and $p suddenly appears.",
	    TRUE,ch,tmp_obj,0,TO_ROOM);
	act("You wave your hands and $p suddenly appears.",
	    FALSE,ch,tmp_obj,0,TO_CHAR);
	
	tmp_obj->value[2] =  LIQ_WATER;

	obj_to_char(tmp_obj,ch);
    }
  
    room = tmp_obj->value[0] - tmp_obj->value[1];
    if(level > room)
	level = room;
    tmp_obj->value[1] += level;
}

void spell_succor(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);

  if(!(tmp_obj=make_object(SCROLL_RECALL, VIRTUAL))) {
    log ("screwup in succor.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  obj_to_char(tmp_obj,ch);

act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_knowledge(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  struct obj_data *tmp_obj;

  assert(ch);

  if(!(tmp_obj=make_object(SCROLL_IDENTIFY, VIRTUAL))) {
    log ("screwup in knowledge.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  obj_to_char(tmp_obj,ch);

  act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
  act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_clone(byte level, struct char_data *ch, int type,
                 struct char_data *vict, struct obj_data *obj)
{
    static FILE* clone_log = 0;
    int success, limit, count;

    assert(ch && (vict || obj));
    assert(level >= 0);

    if (obj) {

        struct obj_data* clone;

        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
          send_to_char("This spell can't be cast while polied.\n\r", ch);
          return;
        }

        if(GET_HIT(ch)<GET_MAX_HIT(ch) || GET_MANA(ch)<GET_MAX_MANA(ch)) {
          send_to_char("You must be at full health for this spell.\n\r", ch);
          return;
        }

        if(GET_CON(ch) <= 3) {
            send_to_char("You aren't healthy enough for this spell.\n\r", ch);
            return;
        }

        limit = obj_index[obj->item_number].limit;
        count = obj_index[obj->item_number].number;
        if(limit == -1)
            success = 5;
        else if(limit == ONCE_PER_REBOOT)
            success = 25;
        else if(limit < count)
            success = 5;
        else
            success = (limit - count) * 70 / limit;

        GET_HIT(ch) = 1;
        GET_MANA(ch) = 1;
	update_regens(ch, updateHP | updateMana);
	
        ch->abilities.con--;

        if(number(1,100) > success) {
            if(clone_log)
                fprintf(clone_log, "Clone: %s destroys %s, %d/%d=%d%%\n",
                        GET_NAME(ch), OBJ_NAME(obj),
                        count, limit, success);

            act("$n takes out some twine and bubble gum and destroys $p!",
                TRUE, ch, obj, 0, TO_ROOM);
            act("You fail to clone $p and destroy it!",
                TRUE, ch, obj, 0, TO_CHAR);

            extract_obj(obj);

        } else {

            if(clone_log)
                fprintf(clone_log, "Clone: %s clones %s, %d/%d=%d%%\n",
                        GET_NAME(ch), OBJ_NAME(obj),
                        count, limit, success);

            if(!(clone = new obj_data(obj)))
            {
                send_to_char("Serious error in clone_object\n", ch);
                return;
            }

            act("Out of twine and bubble gum, $n duplicates $p!",
                TRUE, ch, obj, 0, TO_ROOM);
            act("You clone $p!", TRUE, ch, obj, 0, TO_CHAR);

	    obj_to_world(clone);
            obj_to_char(clone, ch);
        }

    } else if (vict) {

        print_log("%s tried to clone %s\n", GET_NAME(ch), GET_NAME(vict));
        send_to_char("Sorry, can't clone people yet.\n\r", ch);
    }
}

void spell_creation(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  assert(ch && obj);

  obj_to_char(obj,ch);

  act("$n waves $s hands and $p suddenly appears.",TRUE,ch,obj,0,TO_ROOM);
  act("You wave your hands and $p suddenly appears.",FALSE,ch,obj,0,TO_CHAR);
}

/*********************************************/
/*** vision, detect, and associated spells ***/
/*********************************************/

void spell_infravision(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_INFRAVISION)) {
    send_to_char("Nothing seems to happen.\n\r", ch);
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_INFRAVISION, 0, APPLY_NONE, AFF_INFRAVISION,
	     level, 1, FALSE, FALSE, FALSE, NULL, NULL);
  
  send_to_char("Your eyes glow red.\n\r", victim);
  act("$n's eyes glow red.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_invisibility(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  assert((ch && obj) || victim);
  assert(level >= 0);

  if (obj) {
    if ( !IS_SET(obj->extra_flags, ITEM_INVISIBLE) ) {
      act("$p turns invisible.",FALSE,ch,obj,0,TO_CHAR);
      act("$p turns invisible.",TRUE,ch,obj,0,TO_ROOM);
      SET_BIT(obj->extra_flags, ITEM_INVISIBLE);
    }
    return;
  }

  if (IS_AFFECTED(victim, AFF_INVISIBLE)) {
    send_to_char("Nothing seems to happen.\n\r", ch);
    return; 
  }

  act("$n slowly fades out of existence.", TRUE, victim,0,0,TO_ROOM);
  send_to_char("You vanish.\n\r", victim);

  MakeAffect(ch, victim, type,
	     SPELL_INVISIBLE, 0, 0, AFF_INVISIBLE,
	     level * 2, 1, FALSE, FALSE, FALSE, NULL, NULL);
}

void spell_holy_veil(byte level, struct char_data *ch, int type,
		     struct char_data *victim, struct obj_data *obj)
{
  assert((ch && obj) || victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_HOLY_VEIL)) {
    send_to_char("Nothing seems to happen.\n\r", ch);
    return; 
  }

  act("$n begins to glow with holy essence.", TRUE, victim, 0, 0, TO_ROOM);
  send_to_char("You begin to glow with holy essence.\n\r", victim);
  
  MakeAffect(ch, victim, type,
	     SPELL_HOLY_VEIL, 0, 0, AFF_HOLY_VEIL,
	     level * 2, 1, FALSE, FALSE, FALSE, NULL, NULL);
}

void spell_detect_invisibility(byte level, struct char_data *ch, int type,
  struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_DETECT_INVISIBLE)) {
    act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_DETECT_INVISIBLE, 0, APPLY_NONE, AFF_DETECT_INVISIBLE,
	     level / 2, 1, FALSE, FALSE, FALSE, NULL, NULL);

  act("$n's eyes briefly glow yellow", FALSE, victim, 0, 0, TO_ROOM);
  send_to_char("Your eyes tingle.\n\r", victim);
}

void spell_sense_life(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  assert(ch);
  assert(level >= 0);

  if (IS_AFFECTED(ch, AFF_SENSE_LIFE)) {
    act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_SENSE_LIFE, 0, APPLY_NONE, AFF_SENSE_LIFE,
	     level / 2, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your feel your awareness improve.\n\r", ch);
  act("$n seems to be more aware.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_true_seeing(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_TRUE_SIGHT)) {
    act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_TRUE_SIGHT, 0, APPLY_NONE, AFF_TRUE_SIGHT,
	     level / 2, 2, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your eyes glow silver.\n\r", victim);
  act("$n's eyes glow silver.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_sense_aura(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_SENSE_AURA)) {
    act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_SENSE_AURA, 0, APPLY_NONE, AFF_SENSE_AURA,
	     level / 2, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your eyes blur and then refocus.\n\r", victim);
  act("$n's eyes blur and then refocus.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_detect_poison(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  assert(ch && (victim || obj));

  if (victim) {
    if (victim == ch)
      if (IS_AFFECTED(victim, AFF_POISON))
        send_to_char("You can sense poison in your blood!\n\r", ch);
      else
        send_to_char("You sense no poison.\n\r", ch);
    else
      if (IS_AFFECTED(victim, AFF_POISON)) {
        act("You sense that $N is poisoned.",FALSE,ch,0,victim,TO_CHAR);
      } else {
        act("You sense that $N is not poisoned.",FALSE,ch,0,victim,TO_CHAR);
      }
    return;
  }

  if ((obj->type_flag == ITEM_DRINKCON) ||
    (obj->type_flag == ITEM_FOOD)) {
    if (obj->value[3])
      send_to_char("Poisonous properties are revealed!",ch);
    else
      send_to_char("You sense nothing harmful.\n\r", ch);
  }
}

/***************************/
/*** non-castable spells ***/
/***************************/

void spell_identify(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  char buf[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH],
       buf3[MAX_STRING_LENGTH];
  int i;
  bool found;
  struct obj_affected_type *aff;
  struct time_info_data age(struct char_data *ch);
 
  assert(ch);

  if (!obj) {
    send_to_char("This spell requires and object to identify.\n\r", ch);
    return;
  }
 
  send_to_char("You feel informed:\n\r", ch);
   
  print_ch(ch, "Object '%s', Item type: ", OBJ_NAME(obj));
  sprinttype(GET_ITEM_TYPE(obj),item_types,buf);
  send_to_char(buf, ch);
  send_to_char("\n\r", ch);
   
  send_to_char("Item is: ", ch);
  sprintbit( obj->extra_flags,extra_bits,buf);
  send_to_char(buf, ch);
  send_to_char("\n\r", ch);

  print_ch(ch, "Level: %d  Rest: ", obj->level);
  if(!obj->rest_flags)
      send_to_char("NONE\n\r", ch);
  else
  {
      sprintbit(obj->rest_flags, rest_bits, buf);
      send_to_char(buf, ch);
      send_to_char("\n\r", ch);
  }
  
  print_ch(ch,"Weight: %ld, Value: %ld, Rent cost: %ld\n\r",
          obj->weight, obj->cost,
          obj->cost_per_day);

  switch (GET_ITEM_TYPE(obj)) {
    case ITEM_SCROLL :
    case ITEM_POTION :
      print_ch(ch, "Level %ld spells of:\n\r",   obj->value[0]);
      if (obj->value[1] >= 1) {
	  print_ch(ch, "  %s\n\r", spell_name(obj->value[1]));
      }
      if (obj->value[2] >= 1) {
	  print_ch(ch, "  %s\n\r", spell_name(obj->value[2]));
      }
      if (obj->value[3] >= 1) {
	  print_ch(ch, "  %s\n\r", spell_name(obj->value[3]));
      }
      break;

    case ITEM_WAND  :
    case ITEM_STAFF :
      print_ch(ch, "Has %ld charges, with %ld charges left.\n\r",
              obj->value[1],
              obj->value[2]);

      print_ch(ch, "Level %ld spell of:\n\r",    obj->value[0]);

      if (obj->value[3] >= 1) {
	  print_ch(ch, "  %s\n\r", spell_name(obj->value[3]));
      }
      break;

    case ITEM_WEAPON :
      print_ch(ch, "Damage is %ldD%ld\n\r",
              obj->value[1],
              obj->value[2]);
      break;

    case ITEM_FIREWEAPON :
      print_ch(ch, "Max range is %ld rooms\n\rType of bow [must match arrow type #] is %ld\n\r",
              obj->value[2],
              obj->value[3]);
      break;

    case ITEM_MISSILE :
      print_ch(ch,
	      "Change of breaking on impact is %ld%%\n\r"
	      "Damage is %ldD%ld\n\r"
	      "Type of arrow [must match bow type #] is %ld\n\r",
              obj->value[0],
              obj->value[1],
              obj->value[2],
              obj->value[3]);
      break;

    case ITEM_ARMOR :
      print_ch(ch, "AC-apply is %ld\n\r", obj->value[0]);
      break;
  }

  found = FALSE;
  for (aff = obj->affected, i=0 ; i<MAX_OBJ_AFFECT ; aff++, i++) {
    if((aff->location != APPLY_NONE) && (aff->modifier != 0)) {
      if (!found) {
        send_to_char("Can affect you as :\n\r", ch);
        found = TRUE;
      }

      sprinttype(aff->location,apply_types,buf2);
      switch(aff->location) {
        case APPLY_SPELL:
          sprintbit(aff->modifier, affected_bits, buf3);
          print_ch(ch, "    Affects : %s By %s\n\r", buf2, buf3);
          break;

        case APPLY_WEAPON_SPELL:
        case APPLY_EAT_SPELL:
          print_ch(ch, "    Affects : %s By %s\n\r", buf2,
                  spell_name(aff->modifier));
          break;

        case APPLY_IMMUNE:
        case APPLY_M_IMMUNE:
        case APPLY_SUSC:
          sprintbit(aff->modifier, immunity_names, buf3);
          print_ch(ch, "    Affects : %s By %s\n\r", buf2, buf3);
          break;

        default:
          print_ch(ch, "    Affects : %s By %ld\n\r", buf2,aff->modifier);
      }
    }
  }
}

void spell_mana(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  assert(ch);

  use_mana(ch, -100);
}

/*****************************/
/*** misc defensive spells ***/
/*****************************/

void spell_armor(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  assert(victim);
  assert(level >= 0);

  if (affected_by_spell(victim, SPELL_ARMOR))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_ARMOR, -10 - level, APPLY_AC, 0,
	     (level + 4) / 5, 2, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You feel less vulnerable now.\n\r", victim);
  act("$n is less vulnerable now.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_fireshield(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  assert (victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_FIRESHIELD))
    return;

  send_to_char("You start glowing red.\n\r", victim);
  act("$n is surrounded by a flaming red aura.",TRUE,victim,0,0,TO_ROOM);

  MakeAffect(ch, victim, type,
	     SPELL_FIRESHIELD, 0, APPLY_NONE, AFF_FIRESHIELD,
	     3, 10, FALSE, FALSE, FALSE, NULL, NULL);
}

void spell_sanctuary(byte level, struct char_data *ch, int type,
		     struct char_data *victim, struct obj_data *obj)
{
  assert (victim);
  assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_SANCTUARY))
    return;

  send_to_char("You start glowing white.\n\r", victim);
  act("$n is surrounded by a glowing white aura.",TRUE,victim,0,0,TO_ROOM);

  MakeAffect(ch, victim, type,
	     SPELL_SANCTUARY, 0, APPLY_NONE, AFF_SANCTUARY,
	     3, 10, FALSE, FALSE, FALSE, NULL, NULL);
}

void spell_stone_skin(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  assert(victim);
  assert(level >= 0);

  if (affected_by_spell(victim, SPELL_STONE_SKIN))
    return;

  /* improve armor class */
  MakeAffect(ch, victim, type,
	     SPELL_STONE_SKIN, -10 - level, APPLY_AC, 0,
	     6, 1, TRUE, FALSE, FALSE, NULL, NULL);

  /* resistance to piercing weapons */
  MakeAffect(ch, victim, type,
	     SPELL_STONE_SKIN, IMM_PIERCE, APPLY_IMMUNE, 0,
	     6, 3, TRUE, FALSE, FALSE, NULL, NULL);
  
  send_to_char("Your skin hardens into a stone like substance.\n\r",victim);
  act("$n's skin hardens into a stone like substance.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_petrify(byte level, struct char_data *ch, int type,
                   struct char_data *victim, struct obj_data *obj)
{
  assert(ch);
  assert(level >= 0);

  if (affected_by_spell(ch, SPELL_PETRIFY))
    return;

  /* improve armor class */
  MakeAffect(ch, victim, type,
	     SPELL_PETRIFY, -10 - level, APPLY_AC, 0,
	     6, 1, TRUE, FALSE, FALSE, NULL, NULL);

  /* resistance to piercing weapons */
  MakeAffect(ch, victim, type,
	     SPELL_PETRIFY, IMM_PIERCE, APPLY_IMMUNE, 0,
	     6, 3, TRUE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your skin becomes very hard and petrifies.\n\r",ch);
  act("$n's skin becomes very hard and petrifies.", TRUE, ch, 0, 0, TO_ROOM);
}

void spell_shield(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
  assert(victim && ch);
  assert(level >= 0);

  if (affected_by_spell(victim, SPELL_SHIELD))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_SHIELD, -10 - level, APPLY_AC, 0,
	     10, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are surrounded by a force shield.\n\r",victim);
  act("$n is surrounded by a force shield.",TRUE,victim,0,0,TO_ROOM);
}

void spell_fear(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  int i, diff;

  assert(ch && victim);
  assert(level >= 0);

  if (!victim->fighting)
    set_fighting(victim, ch);

  if (IsUndead(victim) || GET_MAX_LEVEL(victim)>level)
    return;

  diff=level-GET_MAX_LEVEL(victim)+1;

  for (i=1; i<=diff; i++) {
    if (!saves_spell(victim, SAVING_SPELL, IMM_FEAR)) {
      act("$n flees in terror!", TRUE, victim, 0, 0, TO_ROOM);
      send_to_char("You flee in terror!",victim);
      do_flee(victim,"",0);
      return;
    }
  }
}

void spell_turn(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  int i, diff;

  assert(ch && victim);
  assert(level >= 0);

  if (!IsUndead(victim) || GET_MAX_LEVEL(victim)>level)
    return;

  diff=level-GET_MAX_LEVEL(victim)+1;

  for (i=1; i<=diff; i++) {
    if (!saves_spell(victim, SAVING_SPELL, IMM_HOLD)) {
      act("$n flees in terror!", TRUE, victim, 0, 0, TO_ROOM);
      send_to_char("You flee in terror!",victim);
      do_flee(victim,"",0);
      return;
    }
  }
}

/***************************/
/*** misc helpful spells ***/
/***************************/

void spell_flying(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if(IS_AFFECTED(victim, AFF_FLYING))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_FLY, 0, 0, AFF_FLYING,
	     level, 2, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your feet rise up off the ground.\n\r", victim);
  act("$n's feet rise off the ground.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_windwalk(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  assert(ch);
  assert(level >= 0);

  if (!OUTSIDE(ch)) {
    send_to_char("You must be outdoors to call upon the winds.\n\r",ch);
    return;
  }

  send_to_char("You call upon the winds for assistance!\n\r",ch);
  act("$n calls upon the winds for assistance!",TRUE,ch,0,0,TO_ROOM);

  if(IS_AFFECTED(ch, AFF_FLYING))
    return;

  MakeAffect(ch, ch, type,
             SPELL_WINDWALK, 0, 0, AFF_FLYING,
             level, 2, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You rise up off the ground.\n\r", ch);
  act("$n rises off the ground.", TRUE, ch, 0, 0, TO_ROOM);
}

void spell_water_breath(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
  assert(level >= 0);

  if(IS_AFFECTED(victim, AFF_WATERBREATH))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_WATER_BREATH, 0, 0, AFF_WATERBREATH,
	     level, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You make a face like a fish.\n\r",victim);
  act("$n makes a face like a fish.",TRUE,victim,0,0,TO_ROOM);
}

void spell_bless(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  assert(level >= 0);
 
  if (victim->fighting ||  affected_by_spell(victim, SPELL_BLESS))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_BLESS, -(MAX(1, level/10)), APPLY_SAVING_SPELL, 0,
	     level, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You feel truly blessed.\n\r", victim);
  act("$n is truly blessed.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_strength(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
    int mod;
    
    assert(victim);
    assert(level >= 0);

    if (affected_by_spell(victim,SPELL_STRENGTH)) {
	act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
	return;
    }

    if (HasClass(victim, CLASS_WARRIOR) ||
	HasClass(victim, CLASS_PALADIN) ||
	HasClass(victim, CLASS_RANGER))
	mod = MAX(level/6,1);
    else
	mod = MAX(level/11,1);

    MakeAffect(ch, victim, type,
	       SPELL_STRENGTH, mod, APPLY_STR, 0,
	       MAX(level, 10), 1, FALSE, FALSE, FALSE, NULL, NULL);

    act("You feel stronger.", FALSE, victim,0,0,TO_CHAR);
    act("$n seems stronger.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_cure_blind(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
    assert(victim);
    assert(level >= 0);

    if (!affected_by_spell(victim, SPELL_BLINDNESS))
	return;

    affect_from_char(victim, SPELL_BLINDNESS);

    send_to_char("Your clarity of vision returns.\n\r", victim);
    act("$n's clarity of vision returns.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_remove_curse(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
    assert(ch && (victim || obj));

    if(obj) 
    {
	if(IS_SET(obj->extra_flags, ITEM_NODROP)) 
	{
	    REMOVE_BIT(obj->extra_flags, ITEM_NODROP);
	    act("$p briefly glows blue for a moment.",
		FALSE, ch, obj, 0, TO_CHAR);
	    act("$p briefly glows blue for a moment.",
		FALSE, ch, obj, 0, TO_ROOM);
	}
	else 
	    act("$p is not cursed!", FALSE, ch, obj, 0, TO_CHAR);
	return;
    }
    else
    {
	int cursed = 0;
	obj_data* eq;
	obj_data* next_obj;

	if(affected_by_spell(victim, SPELL_CURSE) ) 
	{
	    affect_from_char(victim, SPELL_CURSE);
	    send_to_char("You feel better now.\n\r",victim);
	    act("$n is not cursed anymore.",TRUE, victim, 0, 0, TO_ROOM);
	    cursed++;
	}

	if(IS_PC(victim))
	{
	    for(int i = 0 ; i < MAX_WEAR ; ++i)
	    {
		if(((eq = victim->equipment[i]) != 0) &&
		   IS_SET(eq->extra_flags, ITEM_NODROP))
		{
		    eq = unequip_char(victim, i);
		    act("$p glows with a pink light and $n throws it down.",
			TRUE, victim, eq, 0, TO_ROOM);
		    act("$p glows with a pink light and you throw it down.",
			TRUE, victim, eq, 0, TO_CHAR);
		    obj_to_room(eq, victim->in_room);
		    cursed++;
		}
	    }

	    for(eq = victim->carrying ; eq ; eq = next_obj)
	    {
		next_obj = eq->next_content;
		if(IS_SET(eq->extra_flags, ITEM_NODROP))
		{
		    act("$p glows with a pink light and $n throws it down.",
			TRUE, victim, eq, 0, TO_ROOM);
		    act("$p glows with a pink light and you throw it down.",
			TRUE, victim, eq, 0, TO_CHAR);
		    obj_from_char(eq);
		    obj_to_room(eq, victim->in_room);
		    cursed++;
		}
	    }
	}

	if(!cursed)
	{
	    if(ch != victim)
		act("$n does not seem to be afflicted.",
		    TRUE, victim, 0, 0, TO_CHAR);
	    else
		send_to_char("You do not seem to be afflicted.", ch);
	}
    }
}

void spell_remove_poison(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  assert(ch && (victim || obj));

  if (obj) {
    if ((obj->type_flag == ITEM_DRINKCON) ||
        (obj->type_flag == ITEM_FOOD)) {
      obj->value[3] = 0;
      act("$p steams briefly.",FALSE,ch,obj,0,TO_CHAR);
      act("$p steams briefly.",FALSE,ch,obj,0,TO_ROOM);
    }
    return;
  }

  if (!IS_AFFECTED(victim,AFF_POISON))
    return;

  affect_from_char(victim,SPELL_POISON);

  send_to_char("A pleasant feeling runs through your body.\n\r",victim);
  act("$n looks much healthier.",TRUE, victim, 0, 0, TO_ROOM);
}

void spell_remove_paralysis(byte level, struct char_data *ch, int type,
                            struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);

  if (!IS_AFFECTED(victim,AFF_PARALYSIS))
    return;

  affect_from_char(victim,SPELL_PARALYSIS);

  send_to_char("A warm feeling penetrates your body and you are able to move again.", victim);
  act("$n is able to move again.",TRUE,victim,0,0,TO_ROOM);
}

/*
 **   requires the sacrifice of 150k coins, victim loses a con point, and
 **   caster is knocked down to 1 hp, 1 mp, 1 mana, and sits for a LONG
 **   time (if a pc)
 */
void spell_resurrection(byte level, struct char_data *ch, int type,
			struct char_data *victim, struct obj_data *obj)
{
  struct obj_data *obj_object, *next_obj;
  struct char_data* tmp_ch;
 
  if (!obj) return;
 
  if (!CountFollowers(ch, NULL))
    return;

  if (IS_CORPSE(obj))
  {
    if (obj->char_vnum) {	/* corpse is a npc */
      victim = make_mobile(obj->char_vnum, VIRTUAL);

      if(!IS_GOD(ch))
      {
	int cost = GET_MAX_LEVEL(victim) * 2000;
		
	if (GET_GOLD(ch) < cost)
	{
	  send_to_char(
		       "The gods are not happy with your sacrifice.\n\r",
		       ch);
	  extract_char(victim);
	  return;
	}

	GET_GOLD(ch) -= cost;
      }	    

      char_to_room(victim, ch->in_room);
      GET_GOLD(victim)=0;
      GET_EXP(victim)=0;
      GET_HIT(victim)=1;
      update_regens(victim, updateHP);
      GET_POS(victim)=POSITION_STUNNED;

      act("With mystic power, $n resurrects a corpse.", TRUE, ch,
	  0, 0, TO_ROOM);

      act("$N slowly rises from the ground.",
	  FALSE, ch, 0, victim, TO_ROOM);

      /*
	 should be charmed and follower ch
	 */

      if(NewSkillSave(ch, victim, SPELL_RESURRECTION, -7, IMM_CHARM))
      {
	do_say(victim, "Thank you very much!", 0);
	GET_HIT(victim) = GET_MAX_HIT(victim) / 2;
	update_regens(victim, updateHP);
	update_pos(victim);
      }
      else
      {
	MakeCharmed(ch, victim, level, SPELL_RESURRECTION, -4);
	fix_mob_bits(victim);
	add_follower(victim, ch);
      }

      IS_CARRYING_W(victim) = 0;
      IS_CARRYING_N(victim) = 0;

      /*
	 take all from corpse, and give to person
	 */

      for (obj_object=obj->contains; obj_object; obj_object=next_obj) {
	next_obj = obj_object->next_content;
	obj_from_obj(obj_object);
	obj_to_char(obj_object, victim);
      }

      /*
	 get rid of corpse
	 */
      extract_obj(obj);
    } else {			/* corpse is a pc  */
      int	in_game = 0;
      struct descriptor_data* desc;

      /* find them already playing */
      if((tmp_ch = find_player_in_world(ss_data(obj->char_name))) != 0)
      {
	in_game = 1;
      }
      else
      {				/* find them at the menu */
	EACH_DESCRIPTOR(d_iter, desc)
	{
	  if(desc->character &&
	     GET_IDENT(desc->character) &&
	     !str_cmp(GET_IDENT(desc->character),
		      ss_data(obj->char_name)))
	  {
	    tmp_ch = desc->character;
	    in_game = 1;
	  }
	}
	END_ITER(d_iter);
      }

      /* find them in the file */
      if(!tmp_ch &&
	 !(tmp_ch = LoadChar(0, ss_data(obj->char_name), READ_ALL)))
      {
	print_log("Ressing non existent char: %s",
		  ss_data(obj->char_name));
	send_to_char("That's doesn't appear to be a real pc.\n\r", ch);
	return;
      }

      if(!tmp_ch->res_info.valid)
      {
	send_to_char("The gods like him dead...\n\r", ch);
	goto done;
      }

      if(!IS_GOD(ch) || GET_TRUST(ch) < TRUST_DEMIGOD)
      {
	if (GET_GOLD(ch) < 150000)
	{
	  send_to_char(
		       "The gods are not happy with your sacrifice.\n\r",
		       ch);
	  goto done;
	}

	GET_GOLD(ch) -= 150000;
      }
	    
      if(GET_CON(tmp_ch) <= 3)
      {
	send_to_char(
		     "The body does not have the strength to be recreated.\n\r", ch);
	goto done;
      }

      tmp_ch->exp = tmp_ch->res_info.exp;
      GET_LEVEL(tmp_ch, (int) tmp_ch->res_info.clss) =
	tmp_ch->res_info.level;
      tmp_ch->res_info.valid = 0;
      if(tmp_ch->res_info.level > GET_MAX_LEVEL(tmp_ch))
	  GET_MAX_LEVEL(tmp_ch) = tmp_ch->res_info.level;
      add_char_to_hero_list(tmp_ch);
      
      tmp_ch->abilities.con -= 1;
      SaveChar(NULL, tmp_ch, AUTO_RENT, 0);

      act("A clear bell rings throughout the heavens",
	  TRUE, ch, 0, 0, TO_CHAR);
      act("A ghostly spirit smiles, and says 'Thank you'",
	  TRUE, ch, 0, 0, TO_CHAR);
      act("A clear bell rings throughout the heavens",
	  TRUE, ch, 0, 0, TO_ROOM);
      act("A ghostly spirit smiles, and says 'Thank you'",
	  TRUE, ch, 0, 0, TO_ROOM);
      act("$p dissappears in the blink of an eye.",
	  TRUE, ch, obj, 0, TO_ROOM);
      act("$p dissappears in the blink of an eye.",
	  TRUE, ch, obj, 0, TO_ROOM);
      GET_MANA(ch) = 1;
      GET_MOVE(ch) = 1;
      GET_HIT(ch) = 1;
      update_regens(ch, updateAll);
      
      GET_POS(ch) = POSITION_STUNNED;
      act("$n collapses from the effort!",TRUE, ch, 0, 0, TO_ROOM);
      send_to_char("You collapse from the effort\n\r",ch);
      ObjFromCorpse(obj);

      if(in_game &&
	 tmp_ch->desc &&
	 tmp_ch->desc->connected == CON_PLAYING)
      {
	char_from_room(tmp_ch);
	char_to_room(tmp_ch, ch->in_room);

	send_to_char(
		     "You feel strangely disembodied as your world spins around you.\n\r", tmp_ch);
      }

    done:
      if(!in_game)
	extract_char(tmp_ch);
    }
  } 
}

void spell_refresh(byte level, struct char_data *ch, int type,
                   struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam = 50 * MAX(1, level/10);

  use_move(victim, -dam);

  send_to_char("You feel refreshed.\n\r", victim);
  act("$n feels refreshed.",TRUE, victim, 0, 0, TO_ROOM);
}

void spell_track(byte level, struct char_data *ch, int type,
                 struct char_data *victim, int major)
{
  assert(ch && victim);
    assert(level >= 0);

  if(major)
      MakeAffect(ch, victim, type,
		 SPELL_MAJOR_TRACK, 0, APPLY_NONE, 0,
		 level / 10, 2, FALSE, FALSE, FALSE, NULL, NULL);
  else
      MakeAffect(ch, victim, type,
		 SPELL_MINOR_TRACK, 0, APPLY_NONE, 0,
		 level / 10, 1, FALSE, FALSE, FALSE, NULL, NULL);
      
  send_to_char("You feel your awareness grow!\n\r", victim);
  act("$n's eyes become brighter and more alert!",FALSE,victim,0,0,TO_NOTVICT);
}

/* really only practical for a poly to cast, but oh well */
void spell_calm(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  int i, diff;

  assert(ch && victim);
    assert(level >= 0);

  if (victim->fighting)
    return;

  if (!IS_SET(victim->mob_act, ACT_AGGRESSIVE)) {
    act("$N is not aggressive to begin with.",FALSE,ch,0,victim,TO_CHAR);
    return;
  }

  if (GET_MAX_LEVEL(victim)>level ||
      IS_SET(victim->mob_act, ACT_META_AGG)) {
    act("You have no hope of calming $N.",FALSE,ch,0,victim,TO_CHAR);
    return;
  }

  diff=level-GET_MAX_LEVEL(victim)+1;

  for (i=1; i<=diff; i++) {
    if (!saves_spell(victim, SAVING_SPELL, 0)) {
      REMOVE_BIT(victim->mob_act, ACT_AGGRESSIVE);
      send_to_char("You feel much more calm.\n\r", victim);
      act("$n is not aggressive anymore.",TRUE,victim,0,0,TO_ROOM);
      return;
    }
  }

}

void spell_poly_self(byte level, struct char_data *ch, int type,
   struct char_data *mob, struct obj_data *obj, int poly_type)
{
    char buf[256];
      
    assert(ch);

    if(!ch->desc)
	return;

    /* stop following whomever we were */
    if (ch->master)
	stop_follower(ch, NULL, 0);
    stop_all_followers(ch);

    /* bring the poly form into the room */
    char_to_room(mob, ch->in_room);

    /* give all the chars eq/etc to the poly */
    SwitchStuff(ch, mob);

    /*
     *  set savings throws, etc, if going into a mob
     */
    mob->damnodice=1;
    mob->damsizedice=2;
    mob->armor=200;
    mob->hitroll=mob->damroll=0;
    mob->apply_saving_throw[0]=0;
    mob->apply_saving_throw[1]=0;
    mob->apply_saving_throw[2]=0;
    mob->apply_saving_throw[3]=0;
    mob->apply_saving_throw[4]=0;

    act("$n's flesh melts and flows into the shape of $N",TRUE,ch,0,mob,TO_ROOM);
    act("Your flesh melts and flows into the shape of $N",TRUE,ch,0,mob,TO_CHAR);

    /* put the char's original form in storage */
    char_from_room(ch);
    char_to_room(ch, ROOM_STORAGE);

    /* stat the poly eating */
    start_eating(mob);

    /* switch into the mob */
    push_character(ch, mob);

    /* combine names of poly and player */
    sprintf(buf,"%s %s", GET_IDENT(mob), GET_IDENT(ch));
    ss_free(mob->name);
    mob->name = ss_make(buf);

    /* set the polymorphed flag on the player */
    mob->mob_act=0;
    SET_BIT(mob->mob_act, ACT_ISNPC);
    SET_BIT(mob->mob_act, ACT_POLYSELF);

    GET_POS(mob)=POSITION_STANDING;

    /* set new hp proportional to old */
    mob->hit = (mob->max_hit * GET_HIT(ch)) /
	(GET_MAX_HIT(ch) ? GET_MAX_HIT(ch) : 1);
    mob->hit = MIN(mob->max_hit, MAX(1, mob->hit));
  
    use_mana(mob, 30);

    WAIT_STATE(mob, PULSE_VIOLENCE*2);
}

void spell_heroes_feast(byte level, struct char_data *ch, int type,
   struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);
    assert(level >= 0);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if ((in_group(tch, ch)) && (GET_POS(ch) > POSITION_SLEEPING)) {
      if (GET_COND(tch, FULL) != -1)
        gain_condition(tch,FULL,24);
      if (GET_COND(tch, THIRST) != -1)
        gain_condition(tch,THIRST,24);
      if (GET_HIT(tch) < GET_MAX_HIT(tch))
        spell_cure_light(level, ch, type, tch, obj);
      if (GET_MOVE(tch) < GET_MAX_MOVE(tch))
        spell_refresh(level, ch, type, tch, obj);
      send_to_char("You partake of a magnificent feast!\n\r", tch);
    }
  }
}

void spell_mount(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  int mount=MOUNT_ONE;
  struct char_data *m;

  assert(ch);
    assert(level >= 0);

  if (level < 30) {
    if (level < 12) 
      mount++;
    if (level < 18) 
      mount++;
    if (level < 24)
      mount++;
  } else if (IS_EVIL(ch)) {
    mount = MOUNT_EVIL;
  } else if (IS_GOOD(ch)) {
    mount = MOUNT_GOOD;
  } else {
    mount = MOUNT_NEUT;
  }

  if (!(m=make_mobile(mount, VIRTUAL))) {
    log("screwup in mount spell.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  char_to_room(m, ch->in_room);
  act("In a flash of light, $n appears.", FALSE, m, 0, 0, TO_ROOM);
  send_to_char("You hop on your mount's back.\n\r", ch);

  MOUNTED(ch) = m;
  RIDDEN(m)   = ch;
}

/*******************/
/*** item spells ***/
/*******************/

void spell_locate_object(byte level, struct char_data *ch, int type,
			 struct char_data *victim, char *obj)
{
    struct obj_data *i;
    char name[256];
    int j;
  
    assert(ch);

    strcpy(name, obj);

    j=level>>1;

    EACH_OBJECT(iter, i)
    {
	if (isname(name, OBJ_NAME(i)) && CAN_SEE_OBJ(ch, i))
	{
	    if(i->carried_by) {
		if (strlen(PERS(i->carried_by, ch))>0) {
		    print_ch(ch,"%s carried by %s.\n\r",
			    OBJ_SHORT(i),PERS(i->carried_by,ch));
		}
	    } else if(i->equipped_by) {
		if (strlen(PERS(i->equipped_by, ch))>0) {
		    print_ch(ch,"%s equipped by %s.\n\r",
			    OBJ_SHORT(i),PERS(i->equipped_by,ch));
		}
	    } else if (i->in_obj) {
		print_ch(ch,"%s in %s.\n\r",
			OBJ_SHORT(i), OBJ_SHORT(i->in_obj));
	    } else {
		print_ch(ch,"%s in %s.\n\r",OBJ_SHORT(i),
			(i->in_room == NOWHERE ?
			 "use but uncertain." : real_roomp(i->in_room)->name));
	    }      
	    if(--j <= 0)
		break;
	}
    }
    END_AITER(iter);
    
    if(j<=0)
	send_to_char("You are very confused.\n\r",ch);
    if(j==level>>1)
	send_to_char("No such object.\n\r",ch);
}  

void spell_enchant_weapon(byte level, struct char_data *ch, int type,
  struct char_data *victim, struct obj_data *obj)
{
  int i;

  assert(ch && obj);
  assert(MAX_OBJ_AFFECT >= 1);

  if (GET_ITEM_TYPE(obj) != ITEM_WEAPON) {
    send_to_char("You can't enchant that!\n\r", ch);
    return;
  }

  if (IS_SET(obj->extra_flags, ITEM_MAGIC)) {
    send_to_char("This weapon is already enchanted!\n\r", ch);
    return;
  }

  /* make sure there is a free slot */
  i=getFreeAffSlot(obj);
  if (i==-1) {
    send_to_char("This weapon already has too many effects!\n\r", ch);
    return;
  }

  SET_BIT(obj->extra_flags, ITEM_MAGIC);

  obj->affected[i].location = APPLY_HITNDAM;
  obj->affected[i].modifier = 1;
  if (level > 20)
    obj->affected[i].modifier += 1;
  if (level > 40)
    obj->affected[i].modifier += 1;
  if (IS_GOD(ch))
    obj->affected[i].modifier += 1;
  if (GET_TRUST(ch) >= TRUST_IMP)
    obj->affected[i].modifier += 1;

  if (IS_GOOD(ch)) {
    SET_BIT(obj->rest_flags, REST_ANTI_EVIL);
    act("$p glows briefly with a light aura!",FALSE,ch,obj,0,TO_CHAR);
    act("$p glows briefly with a light aura!",TRUE,ch,obj,0,TO_ROOM);
  } else if (IS_EVIL(ch)) {
    SET_BIT(obj->rest_flags, REST_ANTI_GOOD);
    act("$p glows briefly with a dark aura!",FALSE,ch,obj,0,TO_CHAR);
    act("$p glows briefly with a dark aura!",TRUE,ch,obj,0,TO_ROOM);
  } else {
    act("$p glows for a brief moment!",FALSE,ch,obj,0,TO_CHAR);
    act("$p glows for a brief moment!",TRUE,ch,obj,0,TO_ROOM);
  }
}

/*****************************/
/*** misc offensive spells ***/
/*****************************/

void spell_blindness(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
    assert(level >= 0);

  if (affected_by_spell(victim, SPELL_BLINDNESS))
    return;

  if (saves_spell(victim,SAVING_SPELL,0))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_BLINDNESS, -MAX(level/10, 1), APPLY_HITROLL, AFF_BLIND,
	     10, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You have been blinded!\n\r", victim);
  act("$n seems to be blinded!", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_sunray(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{ 
  int dam;

  assert(ch && victim);
    assert(level >= 0);
  dam = 0;

  if (!OUTSIDE(ch)) {
    send_to_char("You must be outdoors to call upon the sun.\n\r",ch);
    return;
  }

  if (weather_info.sunlight==SUN_DARK) {
    send_to_char("The sun is not out to help you.\n\r",ch);
    return;
  }

  send_to_char("You call upon the sun for assistance!\n\r",ch);
  act("$n calls upon the sun for assistance!",TRUE,ch,0,0,TO_ROOM);

  spell_blindness(level, ch, type, victim, obj);

  if(IsUndead(victim)) {
    dam = level * 4;
    damage(ch, victim, dam, SPELL_SUNRAY, NULL);
  }
}

void spell_paralyze(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  assert(victim);

  if (IS_AFFECTED(victim, AFF_PARALYSIS))
    return;

  if (IsUndead(victim))
    return;

  if (GET_MAX_LEVEL(victim) > level+3)
    return;

  if (saves_spell(victim, SAVING_SPELL, IMM_HOLD))
    return;

  MakeAffect(ch, victim, SPELL_TYPE_POTION,
	     SPELL_PARALYSIS, 0, APPLY_NONE, AFF_PARALYSIS,
	     1, 0, FALSE, FALSE, FALSE, NULL, NULL);

  act("Your limbs freeze in place!",FALSE,victim,0,0,TO_CHAR);
  act("$n is paralyzed!",TRUE,victim,0,0,TO_ROOM);
  victim->position=POSITION_STUNNED;
}

void spell_curse(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  assert(ch && (victim || obj));
    assert(level >= 0);

  if (obj) {
    SET_BIT(obj->extra_flags, ITEM_NODROP);
    act("$p briefly glows with a red aura.", FALSE, ch, obj, 0, TO_CHAR);
    act("$p briefly glows with a red aura.", TRUE, ch, obj, 0, TO_ROOM);
    return;
  }

  if (affected_by_spell(victim, SPELL_CURSE))
    return;

  if (saves_spell(victim, SAVING_SPELL, 0))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_CURSE, MAX(level/10, 1), APPLY_SAVING_SPELL, 0,
	     10, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You feel very uncomfortable!\n\r", victim);
  act("$n is cursed!", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_faerie_fire (byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
    assert(level >= 0);

  if (affected_by_spell(victim, SPELL_FAERIE_FIRE))
    return;

  if (saves_spell(victim, SAVING_SPELL, 0))
    return;

  MakeAffect(ch, victim, 0,
	     SPELL_FAERIE_FIRE, 10 + level, APPLY_AC, 0,
	     10, 1, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are briefly surrounded by a redish glow!\n\r",victim);
  act("$n is briefly surrounded by a redish glow!",TRUE,victim,0,0,TO_ROOM);
}

void spell_faerie_fog (byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int found;
  struct char_data *tch;

  assert(ch);
    assert(level >= 0);

  if (!real_roomp(ch->in_room))
    return;

  send_to_char("A redish glowing fog envelops the area.\n\r",ch);
  act("A redish glowing fog envelops the area.",FALSE,ch,0,0,TO_ROOM);

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (!in_group(tch, ch) && !IS_IMMORTAL(tch)) {
      found=FALSE;
      if (affected_by_spell(tch,SPELL_INVISIBLE)) {
        affect_from_char(tch,SPELL_INVISIBLE);
        found=TRUE;
      }
      if (IS_AFFECTED(tch, AFF_INVISIBLE)) {
        REMOVE_BIT(tch->affected_by, AFF_INVISIBLE);
        found=TRUE;
      }
      if (affected_by_spell(tch,SKILL_CHAMELEON)) {
        affect_from_char(tch,SKILL_CHAMELEON);
        found=TRUE;
      }
      if (affected_by_spell(tch,SKILL_CAMOUFLAGE)) {
        affect_from_char(tch,SKILL_CAMOUFLAGE);
        found=TRUE;
      }
      if (IS_AFFECTED(tch, AFF_HIDE)) {
        REMOVE_BIT(tch->affected_by, AFF_HIDE);
        found=TRUE;
      }
      if (affected_by_spell(tch,SKILL_SNEAK)) {
        affect_from_char(tch,SKILL_SNEAK);
        found=TRUE;
      }
      if (IS_AFFECTED(tch, AFF_SNEAK)) {
        REMOVE_BIT(tch->affected_by, AFF_SNEAK);
        found=TRUE;
      }
      if (found)
        send_to_char("You are revealed!\n\r", tch);
        act("$n is revealed!",TRUE,tch,0,0,TO_ROOM);
    }
  }
}

void spell_weakness(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
    assert(level >= 0);

  if (affected_by_spell(victim,SPELL_WEAKNESS))
    return;

  if (saves_spell(victim, SAVING_SPELL, 0))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_WEAKNESS, -MAX(1, level / 10), APPLY_STR, 0,
	     10, 1, TRUE, FALSE, FALSE, NULL, NULL);

  send_to_char("You feel weakend!\n\r",victim);
  act("$n is weakened!",TRUE, victim, 0, 0, TO_ROOM);
}

void spell_web(byte level, struct char_data *ch, int type,
               struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
    assert(level >= 0);

  if (saves_spell(victim, SAVING_SPELL, IMM_HOLD))
    return;

  MakeAffect(ch, victim, type,
	     SPELL_WEB, -level, APPLY_MOVE, 0,
	     level, 1, TRUE, FALSE, FALSE, NULL, NULL);
  MakeAffect(ch, victim, type,
	     SPELL_WEB, IMM_FIRE, APPLY_SUSC, 0,
	     0, 1, TRUE, FALSE, FALSE, NULL, NULL);
  
  if(GET_MOVE(victim) > GET_MAX_MOVE(victim))
    GET_MOVE(victim) = GET_MAX_MOVE(victim);
  update_regens(victim, updateMove);
  
  send_to_char("You are encased in a sticky webbing!\n\r",victim);
  act("$n is encased in a sticky webbing!",TRUE,victim,0,0,TO_ROOM);
}

void spell_sleep(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);
    assert(level >= 0);

  if (GET_POS(victim)<=POSITION_SLEEPING)
    return;

  if(saves_spell(victim, SAVING_SPELL, IMM_SLEEP)) {
    return;
  }

  MakeAffect(ch, victim, type,
	     SPELL_SLEEP, 0, APPLY_NONE, AFF_SLEEP,
	     MIN(5, level), 0, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You suddenly feel very sleepy... zzz...\n\r",victim);
  act("$n lets out a big yawn and goes to sleep.",TRUE,victim,0,0,TO_ROOM);
  victim->position=POSITION_SLEEPING;
}

/**********************/
/*** healing spells ***/
/**********************/

void spell_cure_light(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  int healpoints;

  assert(victim);
    assert(level >= 0);

  healpoints = dice(3,4);

  use_hp(victim, -healpoints);

  update_pos(victim);

  send_to_char("You feel a little better.\n\r", victim);
  act("$n feels a little better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_cure_serious(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  assert(victim);
    assert(level >= 0);

  use_hp(victim, -25);

  update_pos(victim);

  send_to_char("You feel better.\n\r", victim);
  act("$n feels better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_cure_critic(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  assert(victim);
    assert(level >= 0);

  use_hp(victim, -50);

  update_pos(victim);

  send_to_char("You feel much better.\n\r", victim);
  act("$n feels much better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_heal(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  assert(victim);

  spell_cure_blind(level, ch, type, victim, obj);
  spell_remove_poison(level, ch, type, victim, obj);

  use_hp(victim, -100);

  update_pos(victim);

  send_to_char("A warm feeling fills your body.\n\r", victim);
  act("$n is healed.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_regen(byte level, struct char_data *ch, int type,
  struct char_data *victim, struct obj_data *obj)
{
  assert (victim);
    assert(level >= 0);

  if (IS_AFFECTED(victim, AFF_REGENERATE))
    return;

  send_to_char("You feel a regenerative force enter your body.\n\r", victim);
  act("A regenerative force is channeled into $n.",TRUE,victim,0,0,TO_ROOM);

  MakeAffect(ch, victim, type, SPELL_REGEN, 0, APPLY_NONE, AFF_REGENERATE,
             3, 15, FALSE, FALSE, FALSE, NULL, NULL);
  update_regens(victim, updateAll);
}

void spell_empathic_heal(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
    int max_heal, reqd_heal, will_heal;

    assert(ch && victim);
    assert(level >= 0);

    max_heal=GET_HIT(ch)-1;

    if (max_heal<10) {
	send_to_char("You cannot possibly assist in your condition!\n\r",ch);
	return;
    }

    reqd_heal=GET_MAX_HIT(victim)-GET_HIT(victim);
    if (reqd_heal>max_heal)
	will_heal=max_heal;
    else
	will_heal=reqd_heal;

    send_to_char("Healing power courses through you.\n\r",victim);
    act("$n uses empathic heal on $N.", TRUE, ch, 0, victim, TO_ROOM);
    act("You use empathic healing to aid $N.", FALSE, ch, 0, victim, TO_CHAR);
    use_hp(victim, -will_heal);
    spell_cure_blind(level, ch, type, victim, obj);
    spell_remove_poison(level, ch, type, victim, obj);
    update_pos(victim);

    if (!IS_IMMORTAL(ch))
    {
	use_hp(ch, will_heal);
	if (GET_HIT(ch)<200) {
	    act("You collapse from the great physical and mental effort of healing.",FALSE, ch, 0, 0, TO_CHAR);
            act("$n collapses from the great physical and mental effort of healing.", TRUE, ch, 0, 0, TO_ROOM);
	    WAIT_STATE(ch, PULSE_VIOLENCE*6);
	    ch->position = POSITION_STUNNED;
	}
    }
    
    GET_ALIGNMENT(ch) = MIN(1000, GET_ALIGNMENT(ch)+20);
}

/****************************************/
/*** transportation and summon spells ***/
/****************************************/

void spell_astral_walk(byte level, struct char_data *ch, int type,
  struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim);

  if(!travel_check(ch, victim))
  {
    send_to_char("You failed.\n\r", ch);
    return;
  }

  act("$n opens a rift in space and steps in!!",TRUE,ch,0,0,TO_ROOM);
  char_from_room(ch);
  char_to_room(ch, victim->in_room);
  act("You are blinded for a moment as $n appears in a flash of light!",TRUE,ch,0,0,TO_ROOM);
  do_look(ch, "",15);
}

void spell_word_of_recall(byte level, struct char_data *ch, int type,
			  struct char_data *victim, struct obj_data *obj)
{
  int location;
  struct room_data* rp;
  
  assert(ch);

  if (!IS_PC(ch)) {
    send_to_char("Monsters cannot recall!\n\r", ch);
    return;
  }

  if (GET_HOME(ch))
    location = GET_HOME(ch);
  else
    location = ROOM_RECALL;

  if ((rp = real_roomp(location)) == NULL)
  {
    send_to_char("You are completely lost!\n\r", victim);
    return;
  }

  if((IS_SET(rp->room_flags, IMMORT_RM) && !IS_GOD(ch)) ||
     (IS_SET(rp->room_flags, GOD_RM) && GET_TRUST(ch) < TRUST_LORD))
  {
    send_to_char("An unknown force keeps you where you are.\n\r", ch);
    return;
  }

  if(!(rp = real_roomp(ch->in_room)) || IS_SET(rp->room_flags, NO_RECALL))
  {
    send_to_char("An unknown force keeps you here.\n\r", ch);
    return;
  }
    
  if(MOUNTED(ch))
  {
      send_to_char("Better get off this beast first.\n\r", ch);
      return;
  }
  
  if(RIDDEN(ch))
  {
      send_to_char("Better lose the deadweight first.\n\r", ch);
      return;
  }
  
  act("$n disappears in a puff of smoke!", TRUE, ch, 0, 0, TO_ROOM);
  char_from_room(ch);
  char_to_room(ch, location);
  act("$n suddenly appears in a puff of smoke!", TRUE, ch, 0, 0, TO_ROOM);
  do_look(ch, "",15);
}

void spell_nature_walk(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  struct room_data *rp;

  assert(ch && victim);

  if (!wilderness(ch)) {
    send_to_char("You must be outdoors to go on a nature walk.\n\r",ch);
    return;
  }

  rp = real_roomp(victim->in_room);
  if (!wilderness(victim)) {
    send_to_char("You cannot walk there since it is not outdoors.\n\r",ch);
    return;
  }

  if(!travel_check(ch, victim))
  {
    send_to_char("You failed.\n\r", ch);
    return;
  }

  act("Nature comes to the assistance of $n and whisks them away!",
      TRUE,ch,0,0,TO_ROOM);
  char_from_room(ch);
  char_to_room(ch, victim->in_room);

  act("You feel a rush of wind as $n suddenly appears!",TRUE,ch,0,0,TO_ROOM);
  do_look(ch, "",15);
}

void spell_teleport(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  int to_room;
  struct room_data *room;

  assert(ch && victim);

  if (victim != ch) {
    if (saves_spell(victim,SAVING_SPELL, IMM_HOLD) || IS_IMMORTAL(victim)) {
      send_to_char("Your spell has no effect.\n\r",ch);
      return;
    } else
      send_to_char("You feel momentarily disoriented.\n\r",victim);
  } else
    victim=ch;			/* the caster is the actual target then */

  if(!(room = real_roomp(ch->in_room)) ||
     IS_SET(room->room_flags, NO_TRAVEL_OUT))
  {
    send_to_char("Nothing happens.\n", ch);
    return;
  }
  
  /*** find a non-private room to dump them in ***/
  do {
    to_room = number(0, top_of_world);
    room = real_roomp(to_room);
  } while (!room || IS_SET(room->room_flags, NO_TRAVEL_IN));

  act("$n slowly fades out of existence.", TRUE, victim,0,0,TO_ROOM);
  char_from_room(victim);
  char_to_room(victim, to_room);

  act("$n slowly fades in to existence.", TRUE, victim,0,0,TO_ROOM);
  do_look(victim, "", 0);

  if (IS_SET(real_roomp(to_room)->room_flags, DEATH) &&
      !IS_IMMORTAL(victim))
    do_death_trap(victim);
}

void spell_summon(byte level, struct char_data *ch, int type,
		  struct char_data *victim, struct obj_data *obj)
{
    assert(ch && victim);

    if (victim->in_room == NOWHERE) 
    {
	send_to_char("You failed.\n\r", ch);
	return;
    }

    if(!travel_check(victim, ch))
    {
	send_to_char("An unseen presence in the room stops you from calling others here.\n\r", ch);
	return;
    }

    if (IS_PC(victim) && !IS_IMMORTAL(victim)) 
	RawSummon(victim, ch);
}

void RawSummon(struct char_data *victim, struct char_data *ch)
{
    struct obj_data *obj, *n;
    int j;

    if (IS_IMMORTAL(victim)) 
    {
	send_to_char("You failed.\n\r", ch);
	return;
    }

    if(NewSkillSave(ch, victim, SPELL_SUMMON, 0, IMM_HOLD)) 
    {
	send_to_char("You failed.\n\r", ch);
	return;
    }

    if(!IS_PC(victim)) 
    {
	if(GET_MAX_LEVEL(victim) > (GET_MAX_LEVEL(ch) + 3)) 
	{
	    /*** destroy any items the mob has on them ***/
	    act("$N struggles violently, and all of $S items are destroyed!",
		TRUE,ch,0,victim,TO_CHAR);

	    for (j=0; j<MAX_WEAR; j++) 
	    {
		if (victim->equipment[j]) {
		    obj=unequip_char(victim, j);
		    extract_obj(obj);
		}
	    }
	    for (obj=victim->carrying; obj; obj=n) 
	    {
		n=obj->next_content;
		obj_from_char(obj);
		extract_obj(obj);
	    }

	    /* our mob is not happy being summoned by such a lowly mortal */
	    AddHated(victim, ch);
	}

	if(IS_SET(victim->mob_act, ACT_AGGRESSIVE) ||
	   IS_SET(victim->mob_act, ACT_META_AGG)) 
	{
	    print_log("%s summoned aggressive : %s",
		    GET_IDENT(ch), GET_NAME(victim));
	}
    }

    if(!IS_PC(ch) && !IS_IMMORTAL(ch))
    {
	send_to_char("A wave of nausea overcomes you.  You collapse!\n\r",ch);
	WAIT_STATE(ch, PULSE_VIOLENCE*6);
	use_hp(ch, number(1, 10) * 2);
	if (GET_HIT(ch) < 0)
	    GET_HIT(ch) = 0;
	GET_POS(ch) = POSITION_STUNNED;
    }

    act("$n disappears suddenly.",TRUE,victim,0,0,TO_ROOM);
    char_from_room(victim);

    char_to_room(victim, ch->in_room);
    act("$n arrives suddenly.",TRUE,victim,0,0,TO_ROOM);
    act("$n has summoned you!",FALSE,ch,0,victim,TO_VICT);
    do_look(victim,"",15);
}

/***********************/
/*** follower spells ***/
/***********************/

void fix_mob_bits(struct char_data *mob)
{
    /* remove any nasty bits the pet may have set */
    if (IS_SET(mob->mob_act, ACT_AGGRESSIVE))
	REMOVE_BIT(mob->mob_act, ACT_AGGRESSIVE);
    if (IS_SET(mob->mob_act, ACT_META_AGG))
	REMOVE_BIT(mob->mob_act, ACT_META_AGG);
    if (!IS_SET(mob->mob_act, ACT_SENTINEL))
	SET_BIT(mob->mob_act, ACT_SENTINEL);
}

void spell_monsum(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
    assert(ch);
    assert(level >= 0);

    char_to_room(victim, ch->in_room);

    act("$n waves $s hand, and $N appears!", FALSE, ch, 0, victim, TO_ROOM);
    act("You wave your hand, and $N appears!", FALSE, ch, 0, victim, TO_CHAR);

    fix_mob_bits(victim);
    add_follower(victim, ch);

    /* make the pet charmed */
    MakeCharmed(ch, victim, level, SPELL_MONSUM, -4);

    victim->exp = 0;
}

void spell_ansum(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
  assert(ch);
    assert(level >= 0);

  char_to_room(victim, ch->in_room);

  act("$n waves $s hand, and summons $N from the wilds!",
      FALSE,ch,0,victim,TO_ROOM);
  act("You summon $N from the wilds!",FALSE,ch,0,victim,TO_CHAR);

  fix_mob_bits(victim);
  add_follower(victim, ch);

  /* make the pet charmed */
  MakeCharmed(ch, victim, level, SPELL_ANSUM, -4);

  victim->exp = 0;
}

void spell_animate_dead(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *corpse)
{
    struct char_data *mob;
    struct obj_data *obj_object, *next_obj;
    char buf[MAX_STRING_LENGTH];

    /* make sure it's a corpse */
    if (!IS_CORPSE(corpse)) {
	send_to_char("That is not a corpse!\n\r",ch);
	return;
    }

    if(!CountFollowers(ch, NULL))
	return;

    /* load up a zombie and set some things on it */
    if(!(mob=make_mobile(ZOMBIE_PET, VIRTUAL))) {
	log ("screwup in animate dead.");
	send_to_char("This spell is experiencing technical difficulty.\n\r",
		     ch);
	return;
    }

    act("With mystic power, $n animates a corpse.",TRUE,ch,0,0,TO_ROOM);
    act("$N slowly rises from the ground.", TRUE, ch, 0, mob, TO_ROOM);

    char_to_room(mob, ch->in_room);
    fix_mob_bits(mob);
    add_follower(mob, ch);

    sprintf(buf,"%s is here, slowly animating\n\r",OBJ_SHORT(corpse));
    ss_free(mob->long_descr);
    mob->long_descr = ss_make(buf);

    mob->max_hit = dice((level+1),8);
    mob->hit = (int)(mob->max_hit/2);
    mob->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
    mob->exp = 0;

    GET_RACE(mob) = RACE_UNDEAD;
    mob->sex = 0;
    SET_BIT(mob->affected_by, AFF_CHARM);

    /* transfer items from the corpse to the zombie */
    IS_CARRYING_W(mob) = 0;
    IS_CARRYING_N(mob) = 0;
    for (obj_object=corpse->contains; obj_object; obj_object=next_obj) {
	next_obj = obj_object->next_content;
	obj_from_obj(obj_object);
	obj_to_char(obj_object, mob);
    }

    /* get rid of corpse */
    corpse->char_vnum = 0; // prevent zombification
    extract_obj(corpse);
}

void spell_possession(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *corpse)
{
  struct char_data *mob;
  struct obj_data *obj_object, *next_obj;
  char buf[256];

  /* make sure it's a corpse */
  if (!IS_CORPSE(corpse)) {
    send_to_char("That is not a corpse!\n\r",ch);
    return;
  }

  if(!CountFollowers(ch, NULL))
    return;

  /* load up a possessor and set some things on it */
  if(!(mob=make_mobile(POSSESS_PET, VIRTUAL))) {
    log ("screwup in possession.");
    send_to_char("This spell is experiencing technical difficulty.\n\r",
		 ch);
    return;
  }

  act("$n summons a spirit from another plane to possess the corpse.",
      TRUE,ch,0,0,TO_ROOM);
  act("$N rises and lets out a furiously insane shriek.",
      FALSE,ch,0,mob,TO_ROOM);

  char_to_room(mob, ch->in_room);
  fix_mob_bits(mob);
  add_follower(mob, ch);

  sprintf(buf,"%s is here, grinning evilly\n\r",OBJ_SHORT(corpse));
  ss_free(mob->long_descr);
  mob->long_descr = ss_make(buf);

  mob->alignment = MIN(mob->alignment, -750);
  mob->max_hit = dice((level+1),16);
  mob->hit = mob->max_hit/2; /* one half hp to start */
  mob->hitroll=mob->damroll=GET_MAX_LEVEL(ch)/5;
  mob->damnodice=mob->damsizedice=GET_MAX_LEVEL(ch)/10;
  mob->mult_att=MAX(1, GET_MAX_LEVEL(ch)/10);
  mob->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
  mob->exp = 0;
  
  GET_RACE(mob) = RACE_UNDEAD;
  mob->sex = 0;
  SET_BIT(mob->affected_by, AFF_CHARM);

  /* transfer items from the corpse to the possesser */
  IS_CARRYING_W(mob) = 0;
  IS_CARRYING_N(mob) = 0;
  for (obj_object=corpse->contains; obj_object; obj_object=next_obj) {
    next_obj = obj_object->next_content;
    obj_from_obj(obj_object);
    obj_to_char(obj_object, mob);
  }

  /* get rid of corpse */
  extract_obj(corpse);
}

/*** victim is the type of elemental, obj is the stone used ***/
void spell_conjure_elemental(byte level, struct char_data *ch, int type,
                             struct char_data *victim, struct obj_data *obj)
{
  assert(ch && victim && obj);

  /*** stone:	elemental:
    red      	fire
    pale blue	water
    grey	earth
    clear	air	***/

  act("$n gestures, and $p dissolves into a large cloud of smoke!",
      TRUE,ch,obj,0,TO_ROOM);
  act("You gesture, and $p dissolves into a large cloud of smoke!",
      TRUE,ch,obj,0,TO_CHAR);

  obj_from_char(obj);
  extract_obj(obj);
  char_to_room(victim, ch->in_room);
  act("The cloud quickly dissipates revealing $n!",TRUE,victim,0,0,TO_ROOM);
  fix_mob_bits(victim);
  victim->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
  GET_MAX_LEVEL(victim) = GetMaxLevel(victim);
  victim->max_hit = victim->hit = dice(GET_MAX_LEVEL(ch), 20);
  victim->exp = 0;
  add_follower(victim, ch);

  /* charm elemental for a while */
  MakeCharmed(ch, victim, level, SPELL_CONJURE_ELEMENTAL, -4);
}

void spell_golem(byte level, struct char_data *ch, int type,
		 struct char_data *victim, struct obj_data *obj)
{
  struct char_data *gol;
  struct obj_data *helm, *jacket, *leggings, *sleeves, *gloves, *boots, *o;
  struct room_data *rp;
  int armor, count=0;
  
  if (!wilderness(ch)) {
    send_to_char("You have to be in the wilderness to use mother nature's creation power!", ch);
    return;
  }

  helm=jacket=leggings=sleeves=gloves=boots=0;
  rp=real_roomp(ch->in_room);

  for (o=rp->contents; o; o=o->next_content) {
    if (ITEM_TYPE(o) == ITEM_ARMOR) {
      if (IS_SET(o->wear_flags, ITEM_WEAR_HEAD)) {
	if (!helm) {
	  count++;
	  helm = o;
	  continue;/* next item */
	}
      }
      if (IS_SET(o->wear_flags, ITEM_WEAR_FEET)) {
	if (!boots) {
	  count++;
	  boots = o;
	  continue;/* next item */
	}
      }
      if (IS_SET(o->wear_flags, ITEM_WEAR_BODY)) {
	if (!jacket) {
	  count++;
	  jacket = o;
	  continue;/* next item */
	}
      }
      if (IS_SET(o->wear_flags, ITEM_WEAR_LEGS)) {
	if (!leggings) {
	  count++;
	  leggings = o;
	  continue;/* next item */
	}
      }
      if (IS_SET(o->wear_flags, ITEM_WEAR_ARMS)) {
	if (!sleeves) {
	  count++;
	  sleeves = o;
	  continue;/* next item */
	}
      }
      if (IS_SET(o->wear_flags, ITEM_WEAR_HANDS)) {
	if (!gloves) {
	  count++;
	  gloves = o;
	  continue;/* next item */
	}
      }
    }
  }

  if (!boots || !sleeves || !gloves || !helm || !jacket || !leggings) {
    send_to_char("You don't have all the correct pieces of armor!\n\r", ch);
    return;
  }

  if(!(gol=make_mobile(GOLEM, VIRTUAL))) {
    log ("screwup in golem.");
    send_to_char("This spell is experiencing technical difficulty.\n\r",ch);
    return;
  }
  char_to_room(gol, ch->in_room);

  /* add up the armor values in the pieces */
  armor = boots->value[0] + helm->value[0] +
          gloves->value[0] + (leggings->value[0]*2) +
          (sleeves->value[0]*2) + (jacket->value[0]*3);

  GET_AC(gol)-=armor;
  gol->max_hit=gol->hit=dice(armor/5, GET_MAX_LEVEL(ch));
  gol->hitroll=gol->damroll=armor/10;
  gol->damnodice=gol->damsizedice=GET_MAX_LEVEL(ch)/10;
  gol->mult_att=MAX(1, GET_MAX_LEVEL(ch)/15);
  gol->level[WARRIOR_LEVEL_IND]=GET_MAX_LEVEL(ch);
  gol->exp = 0;
  
  act("$n waves $s hands over a pile of armor on the ground...",TRUE,ch,0,0,TO_ROOM);
  act("You wave your hands over a pile of armor...", TRUE, ch, 0, 0, TO_CHAR);
  act("The armor flys together to form a humanoid figure!",TRUE,ch,0,0,TO_ROOM);
  act("$N is quickly assembled from the pieces of armor!",TRUE,ch,0,gol,TO_CHAR);

  AddAffects(gol,boots);
  AddAffects(gol,gloves);
  AddAffects(gol,jacket);
  AddAffects(gol,sleeves);
  AddAffects(gol,leggings);
  AddAffects(gol,helm);
  extract_obj(helm);
  extract_obj(boots);
  extract_obj(gloves);
  extract_obj(leggings);
  extract_obj(sleeves);
  extract_obj(jacket);

  fix_mob_bits(gol);
  SET_BIT(gol->affected_by, AFF_CHARM);
  add_follower(gol, ch);
}

void spell_charm(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  int levels = 0;
  struct follow_type *k;
  
  assert(ch && victim);

  if (victim == ch) {
    send_to_char("You like yourself even better!\n\r", ch);
    return;
  }

  if (IS_AFFECTED(ch, AFF_CHARM)) {
    send_to_char("They are already charmed!\n\r", ch);
    return;
  }

  if (GET_POS(victim)<=POSITION_SLEEPING) {
    send_to_char("They are not paying any attention to you.\n\r", ch);
    return;
  }

  if (circle_follow(victim, ch)) {
    send_to_char("Sorry, following in circles cannot be allowed.\n\r", ch);
    return;
  }

  if(!CountFollowers(ch, victim))
    return;

  if(check_peaceful(ch, "It's way to serene here for that.\n\r"))
      return;
  
  if(NewSkillSave(ch, victim, SPELL_CHARM, 0, IMM_CHARM))
  {
    if(!NewSkillSave(victim, ch, 0, 0, 0)) {
      act("You fail to charm the now angry $N!",FALSE,ch,0,victim,TO_CHAR);
      act("You are angered by $n's attempt to charm you!",TRUE,ch,0,victim,TO_VICT);
      act("$n fails to charm the now angry $N!",TRUE,ch,0,victim,TO_ROOM);
      AddHated(victim, ch);
      StartFight(ch, victim, 0);
    } else {
      act("You fail to charm $N.",FALSE,ch,0,victim,TO_CHAR);
      act("$n attempts to charm you.",TRUE,ch,0,victim,TO_VICT);
      act("$n fails to charm $N.",TRUE,ch,0,victim,TO_ROOM);
    }
    return;
  }

  act("You are just overwhelmed by $n's charming personality.",FALSE,ch,0,victim,TO_VICT);
  act("$n is just charmed to pieces.", FALSE, victim, 0, 0, TO_ROOM);

  if (!IS_PC(victim))
    fix_mob_bits(victim);
  if (victim->master)
    stop_follower(victim, NULL, 0);
  add_follower(victim, ch);

  MakeCharmed(ch, victim, level, SPELL_CHARM, 0);
}

/**************************/
/*** electricity spells ***/
/**************************/

void spell_shocking_grasp(byte level, struct char_data *ch, int type,
                          struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam = level + dice(1, 8);
  if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
    dam /=2;
  damage(ch, victim, dam, SPELL_SHOCKING_GRASP, NULL);
}

void spell_electrocute(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 6);
  if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
    dam /=2;
  damage(ch, victim, dam, SPELL_ELECTROCUTE, NULL);
}

void spell_electric_fire(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 9);
  if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
    dam /=2;
  damage(ch, victim, dam, SPELL_ELECTRIC_FIRE, NULL);
}

void spell_chain_electrocution(byte level, struct char_data *ch, int type,
                               struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
    assert(level >= 0);

  dam=dice(level, 9);
  area_affect (level, dam, ch, SPELL_CHAIN_ELECTROCUTION, IMM_ELEC,
    "Blinding bursts of electricity fly wildly everywhere!",
    "You hear the loud crackle of intense electricity nearby!");
}

/*******************/
/*** fire spells ***/
/*******************/

int web_fire_affect(struct char_data *ch, struct char_data *target)
{
  if(affected_by_spell(target, SPELL_WEB)) {
    affect_from_char(target, SPELL_WEB);
    act("$N howls in pain as their webbing is incinerated about them!",FALSE,ch,0,target,TO_NOTVICT);
    act("Your flames incinerate the webbing surrounding $N, burning them severely!",FALSE,ch,0,target,TO_CHAR);
    act("$n's flames incinerate the webbing surrounding you, burning you severely!",FALSE,ch,0,target,TO_VICT);
    return(TRUE);
  }
  return(FALSE);

}

void spell_burning_hands(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 6);
  web_fire_affect(ch, victim);
  damage(ch, victim, dam, SPELL_BURNING_HANDS, NULL);
}

void spell_fire_wind(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 9);
  web_fire_affect(ch, victim);
  damage(ch, victim, dam, SPELL_FIRE_WIND, NULL);
}

void spell_flamestrike(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 12);
  web_fire_affect(ch, victim);
  damage(ch, victim, dam, SPELL_FLAMESTRIKE, NULL);
}

void spell_fireball(byte level, struct char_data *ch, int type,
                    struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 15);
  web_fire_affect(ch, victim);
  damage(ch, victim, dam, SPELL_FIREBALL, NULL);
}

void spell_lava_storm(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
    assert(level >= 0);

  dam=dice(level, 15);
  area_affect (level, dam, ch, SPELL_LAVA_STORM, IMM_FIRE,
    "The skies rain molten rock!",
    "You feel a blast of hot air as the temperature rises dramatically!");
}

/*******************/
/*** cold spells ***/
/*******************/

void spell_chill_touch(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam = dice(level, 3);
  if(!damage(ch, victim, dam, SPELL_CHILL_TOUCH, NULL))
      cold_effect (level, victim);
}

void spell_frost_cloud(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
    assert(level >= 0);

  dam = dice(level, 6);
  if(!damage(ch, victim, dam, SPELL_FROST_CLOUD, NULL))
      cold_effect (level, victim);
}

void spell_ice_storm(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
    assert(level >= 0);

  dam=dice(level, 6);
  area_affect (level, dam, ch, SPELL_ICE_STORM, IMM_COLD,
    "The air freezes as the surroundings are blasted with ice!",
    "You feel a blast of cold air as the temperature drops dramatically!");
}

/*********************/
/*** energy spells ***/
/*********************/

void spell_harmful_touch(byte level, struct char_data *ch, int type,
                         struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 3);
  damage(ch, victim, dam, SPELL_HARMFUL_TOUCH, NULL);
}

void spell_decay(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 5);
  damage(ch, victim, dam, SPELL_WITHER, NULL);
}

void spell_rupture(byte level, struct char_data *ch, int type,
                   struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 7);
  damage(ch, victim, dam, SPELL_RUPTURE, NULL);
}

void spell_implode(byte level, struct char_data *ch, int type,
                   struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch && victim);
    assert(level >= 0);

  dam=dice(level, 9);
  damage(ch, victim, dam, SPELL_IMPLODE, NULL);
}

void spell_disintegrate(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
    assert(level >= 0);

  dam=dice(level, 11);
  damage(ch, victim, dam, SPELL_DISINTEGRATE, NULL);
}

/*******************/
/*** acid spells ***/
/*******************/

void spell_acid_blast(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
    assert(level >= 0);

  dam = dice(level, 6);
  damage(ch, victim, dam, SPELL_ACID_BLAST, NULL);
}

void spell_acid_rain(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
    assert(level >= 0);

  dam=dice(level, 9);
  area_affect (level, dam, ch, SPELL_ACID_RAIN, IMM_ACID,
    "The surroundings are blackened and scarred by a downpour of acid!",
    "You are nearly overwhelmed by the pungent stench of acid nearby!");
}

/********************/
/*** drain spells ***/
/********************/

void spell_energy_drain(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
    assert(level >= 0);

  dam=dice(level,8);

  /*** check for immunity and backfire spell if set ***/
  if (IsImmune(victim, IMM_DRAIN) && !IsImmune(ch, IMM_DRAIN) &&
      !IS_IMMORTAL(ch)) {
    if (number(1,4)==1) {
      send_to_char("Your energy drain backfires causing you excrutiating pain!\n\r",ch);
      damage(ch, ch, dam, SPELL_ENERGY_DRAIN, NULL);
    } else {
      send_to_char("Your energy drain backfires and almost hits you!\n\r",ch);
    }
    return;
  }

  damage(ch, victim, dam, SPELL_ENERGY_DRAIN, NULL);
}

/*** drains hp from the victim and adds them to the caster ***/
void spell_vampyric_touch(byte level, struct char_data *ch, int type,
                          struct char_data *victim, struct obj_data *obj)
{
  int dam, hp_before, hp_after, hp_gain;

  assert(victim && ch);
    assert(level >= 0);

  dam = dice(level,6);

  hp_before=GET_HIT(victim);
  if(!damage(ch, victim, dam, SPELL_VAMPYRIC_TOUCH, NULL))
      hp_after=GET_HIT(victim);
  else
      hp_after = 0;

  hp_gain=MIN(GET_MAX_LEVEL(victim), (hp_before-hp_after)/2);
  if (hp_gain <= 0)
    return;

  GET_ALIGNMENT(ch) = MAX(-1000, GET_ALIGNMENT(ch)-20);
  equip_align_update(ch);
  use_hp(ch, -hp_gain);
}

/*********************/
/*** poison spells ***/
/*********************/

void spell_poison(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
  assert(victim || obj);
    assert(level >= 0);

  if (obj) { /* object */
    if ((obj->type_flag == ITEM_DRINKCON) ||
        (obj->type_flag == ITEM_FOOD)) {
      send_to_char("You poison it!\n\r",ch);
      obj->value[3] = 1;
    } else {
      send_to_char("You cannot poison that.\n\r",ch);
    }
    return;
  }

  poison_effect (level, ch, victim);
}

/*** new spell ***/
/*** poison gas is an area affect poison spell ***/
void spell_poison_gas(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
    struct char_data *vict;
    struct char_data* nch;
    struct room_data* rp;
    
    assert(ch);
    assert(level >= 0);

    act("A billowing green cloud of poison gas envelops the area!",
	FALSE, ch, 0, 0, TO_CHAR);
    act("A billowing green cloud of poison gas envelops the area!",
	TRUE, ch, 0, 0, TO_ROOM);

    rp = real_roomp(ch->in_room);
    for(nch = rp->people ; nch ; )
    {
	vict = nch;
	nch = vict->next_in_room;
	
	if (ch!=vict && !in_group(ch,vict))
	{
	    if(IS_IMMORTAL(vict))
		send_to_char( "Some puny mortal tries to hurt you.\n\r", vict);
	    else
	    {
		poison_effect (level, ch, vict);
	    }
	}
    }

    act("You feel nauseated as you catch the scent of poison gas!",
	FALSE, ch, 0, 0, ACT_TO_ZONE);
}

/*********************/
/*** nature spells ***/
/*********************/

void spell_wind_storm(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
    int dam;

    assert(ch);
    assert(level >= 1);

    dam=dice(level, 3);

    area_affect (level, dam, ch, SPELL_WIND_STORM, 0,
        "A windstorm quickly builds and unleashes its fury!",
        "You feel a sudden blast of wind!");
}

void spell_geyser(byte level, struct char_data *ch, int type,
                  struct char_data *victim, struct obj_data *obj)
{
    int dam;

    assert(ch);
    assert(level >= 1);

    if (!OUTSIDE(ch)) 
       dam=dice(level, 6);
    else
       dam=dice(level, 8);

    area_affect (level, dam, ch, SPELL_GEYSER, 0,
		 "A Geyser erupts from the ground in a huge column of searing steam!",
		 "You feel a blast of hot humid air!");
}

void spell_earthquake(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
    int dam;

    assert(ch);
    assert(level >= 0);

    if (!OUTSIDE(ch))
      dam=dice(level, 9);
    else
      dam=dice(level+5, 9);

    area_affect (level, dam, ch, SPELL_EARTHQUAKE, 0,
		 "Debris flies as the earth cracks and heaves beneath your feet!",
		 "You almost lose your balance as violent tremors rock you!");
}

void spell_call_lightning(byte level, struct char_data *ch, int type,
                          struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
    assert(level >= 0);

  assert(ch && victim);

  if (weather_info.sky<SKY_RAINING) {
    send_to_char("There is not enough static electricity in the air to call lightning in this good weather.\n\r", ch);
    return;
  }

  if(!OUTSIDE(ch))
    dam = dice(level, 6);
  else
    dam = dice(level, 18);

  damage(ch, victim, dam, SPELL_CALL_LIGHTNING, NULL);
}

void spell_thorn(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  assert(ch && victim);

  if (!wilderness(ch)) {
      send_to_char("You must be in the wilderness to call upon thorns.\n\r",ch);
      return;
  }

  dam = dice(level, 6);

  damage(ch, victim, dam, SPELL_THORN, NULL);
}

void spell_vine(byte level, struct char_data *ch, int type,
                struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  assert(ch && victim);

  if (!wilderness(ch)) {
      send_to_char("You must be in the wilderness to call upon vines.\n\r",ch);
      return;
  }

  act("Vines erupt from the ground, grasping violently at $n!",TRUE,victim,0,0,TO_ROOM);
  send_to_char("Vines erupt from the ground, grasping at you!\n\r",victim);

  dam = dice(level, 9);

  use_move(victim, dam / 3);
  
  damage(ch, victim, dam, SPELL_VINE, NULL);
}

void spell_creep(byte level, struct char_data *ch, int type,
                 struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(ch);
  assert(level >= 0);

  if (!wilderness(ch)) {
      send_to_char ("You must be in the wilderness to call upon your insect friends.\n\r",ch);
      return;
  }

  dam=MAX(100, GET_HIT(ch));
  if(!OUTSIDE(ch))
      dam /= 2;
  
  area_affect (level, dam, ch, SPELL_CREEPING_DOOM, 0,
    "A huge swarm of voracious insects descend upon the unwary!",
    "You hear the buzzing of millions of insects nearby!");
}

void spell_control_weather(byte level, struct char_data *ch, int type,
                           struct char_data *victim, struct obj_data *obj)
{
  /* bummer! we're not set up to pass "better" or "worse" */
  /* to spell routines. the spell is defined in spells.c  */
}

/********************/
/*** group spells ***/
/********************/

void spell_fly_group(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_flying(level, ch, type, tch, obj);
    }
  }
}

void spell_armor_group(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_armor (level, ch, type, tch, obj);
    }
  }
}

void spell_invis_group(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_invisibility (level, ch, type, tch, obj);
    }
  }
}

void spell_dinvis_group(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_detect_invisibility (level, ch, type, tch, obj);
    }
  }
}

void spell_true_seeing_group(byte level, struct char_data *ch, int type,
                             struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_true_seeing(level, ch, type, tch, obj);
    }
  }
}

void spell_cure_light_group(byte level, struct char_data *ch, int type,
                            struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_cure_light (level, ch, type, tch, obj);
    }
  }
}

void spell_waterbreath_group(byte level, struct char_data *ch, int type,
                             struct char_data *victim, struct obj_data *obj)
{
  struct char_data *tch;

  assert(ch);

  if (!real_roomp(ch->in_room))
    return;

  for (tch=real_roomp(ch->in_room)->people; tch; tch=tch->next_in_room) {
    if (in_group(ch, tch)) {
      spell_water_breath (level, ch, type, tch, obj);
    }
  }
}

void spell_recall_group(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
    int location;
    struct char_data *tch, *next;
    struct room_data* rp;
    
    assert(ch);

    if (GET_HOME(ch))
	location = GET_HOME(ch);
    else
	location = ROOM_RECALL;

    if((rp = real_roomp(location)) == NULL)
    {
	send_to_char("You are completely lost!\n\r", ch);
	return;
    }

    if((IS_SET(rp->room_flags, IMMORT_RM) && !IS_GOD(ch)) ||
       (IS_SET(rp->room_flags, GOD_RM) && GET_TRUST(ch) < TRUST_LORD))
    {
	send_to_char("An unknown force keeps you where you are.\n\r", ch);
	return;
    }
    
    for (tch=real_roomp(ch->in_room)->people; tch; tch=next)
    {
	next = tch->next_in_room;
	if (ch!=tch && in_group(ch, tch))
	{
	    if(!tch->fighting)
	    {
		act("$n disappears in a puff of smoke!",
		    TRUE, tch, 0, 0, TO_ROOM);
		char_from_room(tch);
		char_to_room(tch, location);
		act("$n suddenly appears in a puff of smoke!",
		    TRUE, tch, 0, 0, TO_ROOM);
		do_look(tch, "",15);
	    }
	}
    }

    if(!ch->fighting)
    {
	act("$n disappears in a puff of smoke!", TRUE, ch, 0, 0, TO_ROOM);
	char_from_room(ch);
	char_to_room(ch, location);
	act("$n suddenly appears in a puff of smoke!",
	    TRUE, ch, 0, 0, TO_ROOM);
	do_look(ch, "",15);
    }
}

/*********************/
/*** breath spells ***/
/*********************/

int breath_damage (byte level, struct char_data *ch,
                   struct char_data *victim, struct obj_data *obj)
{
  int dam;

  dam=GET_HIT(ch);

  if(IS_PC(ch))
      dam = dam * 2 / 3;
 
  return dam;
}

void spell_fire_breath(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  dam = breath_damage (level, ch, victim, obj);

  area_affect (level, dam, ch, SPELL_FIRE_BREATH, IMM_FIRE,
    "Searing flames scorch everyone and everything!",
    "You feel a blast of hot air as the temperature rises dramatically!");
}

void spell_frost_breath(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  dam = breath_damage (level, ch, victim, obj);

  area_affect (level, dam, ch, SPELL_FROST_BREATH, IMM_COLD,
    "Numbing frost blasts everyone and everything!",
    "You feel a blast of cold air as the temperature drops dramatically!");
}

void spell_acid_breath(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  dam = breath_damage (level, ch, victim, obj);

  area_affect (level, dam, ch, SPELL_ACID_BREATH, IMM_ACID,
    "Scorching acid burns everyone and everything!",
    "You are nearly overwhelmed by the pungent stench of acid nearby!");
}

void spell_poison_gas_breath(byte level, struct char_data *ch, int type,
                             struct char_data *victim, struct obj_data *obj)
{
  assert(victim && ch);
  assert(level >= 0);

  spell_poison_gas(level, ch, type, victim, obj);
}

void spell_lightning_breath(byte level, struct char_data *ch, int type,
                            struct char_data *victim, struct obj_data *obj)
{
  int dam;

  assert(victim && ch);
  assert(level >= 0);

  dam = breath_damage (level, ch, victim, obj);

  area_affect (level, dam, ch, SPELL_LIGHTNING_BREATH, IMM_ELEC,
    "Blinding bursts of electricity hit everyone and everything!",
    "You hear the loud crackle of intense electricity nearby!");
}

/************/

void spell_dispel_magic(byte level, struct char_data *ch, int type,
                        struct char_data *victim, struct obj_data *obj)
{
    int remove[] = {
	SPELL_ARMOR, SPELL_BLESS, SPELL_SENSE_AURA, SPELL_INVISIBLE,
	SPELL_SANCTUARY, SPELL_STRENGTH, SPELL_SENSE_LIFE,
	SPELL_INFRAVISION, SPELL_WEAKNESS, SPELL_WATER_BREATH,
	SPELL_FIRESHIELD, SPELL_STONE_SKIN, SPELL_PETRIFY,
	SPELL_TRUE_SIGHT, SPELL_FAERIE_FIRE, SPELL_WEB,
	SPELL_DETECT_INVISIBLE, SPELL_SLEEP,
	SPELL_SHIELD, SPELL_FLY, SPELL_WARD_FIRE, SPELL_WARD_COLD,
        SPELL_WARD_ELEC, SPELL_WARD_ENERGY, SPELL_WARD_ACID,
        SPELL_REGEN, SPELL_STONE_FIST,
	0};
    struct affected_type *af, *naf;
    int i, flag, agg, trust;

    assert(victim);

    agg = FALSE;

    if(IS_PC(victim) &&
       check_peaceful(ch, "Impolite magic is banned here.\n\r"))
	return;
    
    if(GET_TRUST(victim) > GET_TRUST(ch))
    {
	send_to_char("They probably wouldn't approve.\n\r", ch);
	return;
    }
    
    flag = GET_MAX_LEVEL(victim) <= level;

    for (af=victim->affected; af; af=naf) {
	for(naf = af->next ; naf && naf->type == af->type ; naf = naf->next)
	    ;
	
	if(GET_TRUST(victim) < TRUST_LORD)
	{
	    for(i = 0 ; remove[i] ; ++i)
		if (af->type==remove[i])
		    break;
	    if(!remove[i])
		continue;
	    if(af->type==SPELL_SANCTUARY || af->type==SPELL_FIRESHIELD)
		agg = TRUE;
	}
	
	if ((flag || !saves_spell(victim, SAVING_SPELL, 0)) &&
           !af->expire_proc_pointer) { 
	    act("Some of the magic around $n's body fades.",
		TRUE,victim,0,0,TO_ROOM);
	    if((af->type >= 0) &&
	       (af->type < MAX_SKILLS) &&
	       *spell_wear_off_msg[af->type])
	    {
		send_to_char(spell_wear_off_msg[af->type], victim);
		send_to_char("\n\r", victim);
	    }
            affect_from_char(victim, af->type);
	}
    }

    if (IS_AFFECTED(victim, AFF_SANCTUARY)) {
	if (flag || !saves_spell(victim, SAVING_SPELL, 0)) {
	    REMOVE_BIT(victim->affected_by, AFF_SANCTUARY);
	    send_to_char("You don't feel so invulnerable anymore.\n\r",victim);
	    act("The white glow around $n's body fades.",
		FALSE,victim,0,0,TO_ROOM);
	}
	agg=TRUE;
    }

    if (IS_AFFECTED(victim, AFF_FIRESHIELD)) {
	if (flag || !saves_spell(victim, SAVING_SPELL, 0) ) {
	    REMOVE_BIT(victim->affected_by, AFF_FIRESHIELD);
	    send_to_char("You don't feel so fiery anymore.\n\r",victim);
	    act("The red glow around $n's body fades.",
		FALSE,victim,0,0,TO_ROOM);
	}
	agg=TRUE;
    }

    if (agg && !IS_PC(victim) && !victim->fighting)
	StartFight(ch, victim, 0);
}

/***************************/
/*** wards of protection ***/
/***************************/

void spell_ward_fire(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int leech;
  long apply;

  assert(victim);
  assert(level >= 0);

  if (IsImmune(victim, IMM_FIRE))
    return;
  apply=APPLY_IMMUNE; leech=10;
  if (affected_by_spell(victim, SPELL_WARD_FIRE)) {
    affect_from_char(victim, SPELL_WARD_FIRE);
    apply=APPLY_M_IMMUNE; leech=40;
  }

  MakeAffect(ch, victim, type,
             SPELL_WARD_FIRE, IMM_FIRE, apply, 0,
             3, leech, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are protected by a fire ward.\n\r",victim);
  act("$n is protected by a fire ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_cold(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int leech;
  long apply;

  assert(victim);
  assert(level >= 0);

  if (IsImmune(victim, IMM_COLD))
    return;
  apply=APPLY_IMMUNE; leech=10;
  if (affected_by_spell(victim, SPELL_WARD_COLD)) {
    affect_from_char(victim, SPELL_WARD_COLD);
    apply=APPLY_M_IMMUNE; leech=40;
  }

  MakeAffect(ch, victim, type,
             SPELL_WARD_COLD, IMM_COLD, apply, 0,
             3, leech, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are protected by a cold ward.\n\r",victim);
  act("$n is protected by a cold ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_elec(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int apply, leech;

  assert(victim);
  assert(level >= 0);

  if (IsImmune(victim, IMM_ELEC))
    return;
  apply=APPLY_IMMUNE; leech=10;
  if (affected_by_spell(victim, SPELL_WARD_ELEC)) {
    affect_from_char(victim, SPELL_WARD_ELEC);
    apply=APPLY_M_IMMUNE; leech=40;
  }

  MakeAffect(ch, victim, type,
             SPELL_WARD_ELEC, IMM_ELEC, apply, 0,
             3, leech, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are protected by an electric ward.\n\r",victim);
  act("$n is protected by an electric ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_energy(byte level, struct char_data *ch, int type,
                       struct char_data *victim, struct obj_data *obj)
{
  int leech;
  long apply;

  assert(victim);
  assert(level >= 0);

  if (IsImmune(victim, IMM_ENERGY))
    return;
  apply=APPLY_IMMUNE; leech=10;
  if (affected_by_spell(victim, SPELL_WARD_ENERGY)) {
    affect_from_char(victim, SPELL_WARD_ENERGY);
    apply=APPLY_M_IMMUNE; leech=40;
  }

  MakeAffect(ch, victim, type,
             SPELL_WARD_ENERGY, IMM_ENERGY, apply, 0,
             3, leech, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are protected by an energy ward.\n\r",victim);
  act("$n is protected by an energy ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_acid(byte level, struct char_data *ch, int type,
                     struct char_data *victim, struct obj_data *obj)
{
  int leech;
  long apply;

  assert(victim);
  assert(level >= 0);

  if (IsImmune(victim, IMM_ACID))
    return;
  apply=APPLY_IMMUNE; leech=10;
  if (affected_by_spell(victim, SPELL_WARD_ACID)) {
    affect_from_char(victim, SPELL_WARD_ACID);
    apply=APPLY_M_IMMUNE; leech=40;
  }

  MakeAffect(ch, victim, type,
             SPELL_WARD_ACID, IMM_ACID, apply, 0,
             3, leech, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("You are protected by an acid ward.\n\r",victim);
  act("$n is protected by an acid ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_stone_fist(byte level, struct char_data *ch, int type,
                      struct char_data *victim, struct obj_data *obj)
{
  int mod_amt =0;

  assert(victim);
  assert(level >= 0);

  if (affected_by_spell(victim, SPELL_STONE_FIST))
    return;

  if (!HasHands(victim)) {
    send_to_char("That has no fists to turn to stone!\n\r",ch);
    return;
  }

  mod_amt = MIN(GET_MAX_LEVEL(victim)/10,GET_MAX_LEVEL(ch)/10);
  mod_amt = MAX(1,(mod_amt - 1));

  MakeAffect(ch, victim, type,
             SPELL_STONE_FIST, mod_amt, APPLY_BHD, 0,
             3, 10, FALSE, FALSE, FALSE, NULL, NULL);

  send_to_char("Your fists become lethally hard and stone like.\n\r", victim);
  act("$n's fists become lethally hard and stone like.",TRUE,victim,0,0,TO_ROOM);
}
