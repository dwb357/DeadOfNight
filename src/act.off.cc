/**************************************************************************
 *  file: act.offensive.c , Implementation of commands.    Part of DIKUMUD *
 *  Usage : Offensive commands.                                            *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: egreen $
*  $Date: 1996/03/26 05:10:10 $
*  $Revision: 1.9 $
 ************************************************************************* */

#include "config.h"

#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "limits.h"
#include "opinion.h"
#include "race.h"
#include "multiclass.h"
#include "fight.h"
#include "utility.h"
#include "act.h"
#include "spell_util.h"
#include "constants.h"
#include "spec.h"
#include "spell_proc.h"
#include "find.h"
#include "util_str.h"
#include "utils.h"

void do_hit(struct char_data *ch, char *argument, int cmd)
{
    char arg[MAX_INPUT_LENGTH];
    struct char_data *victim;

    if (check_peaceful(ch,
		       "You feel too peaceful to contemplate violence.\n\r"))
	return;

    only_argument(argument, arg);
  
    if (!*arg) {
	send_to_char("Hit who?\n\r", ch);
    }
    else if(!(victim = get_char_room_vis(ch, arg)))
    {
	send_to_char("They aren't here.\n\r", ch);
    }
    else if (victim == ch) 
    {
	send_to_char("You hit yourself..OUCH!.\n\r", ch);
	act("$n hits $mself, and says OUCH!", FALSE, ch, 0, victim, TO_ROOM);
    }
    else if (IS_PC(victim) && (GET_MAX_LEVEL(ch) < 5)) 
    {
	send_to_char("You can not attack players until you reach level 5.\n\r", ch);
    }
    else if (IS_AFFECTED(ch, AFF_CHARM) && (ch->master == victim)) 
    {
	act("$N is just such a good friend, you simply can't hit $M.",
	    FALSE, ch,0,victim,TO_CHAR);
    }
    else if(FIGHTING(ch))
    {
	send_to_char("You do the best you can!\n\r",ch);
    }
    else
    {
	hit(ch, victim, TYPE_UNDEFINED);
	WAIT_STATE(ch, PULSE_VIOLENCE);
    }
}

void do_kill(struct char_data *ch, char *argument, int cmd)
{
    char arg[MAX_INPUT_LENGTH];
    struct char_data *victim;

    if ((GET_TRUST(ch) < TRUST_LRGOD) || IS_NPC(ch))
    {
	do_hit(ch, argument, 0);
	return;
    }

    only_argument(argument, arg);

    if (!*arg)
	send_to_char("Kill who?\n\r", ch);
    else if (!(victim = get_char_room_vis(ch, arg)))
	send_to_char("They aren't here.\n\r", ch);
    else if (ch == victim)
	send_to_char("Your mother would be so sad.. :(\n\r", ch);
    else if (GET_TRUST(victim) > GET_TRUST(ch))
	send_to_char("Leave your betters alone\n\r", ch);
    else
    {
	act("You chop $M to pieces! Ah! The blood!", 
	    FALSE, ch, 0, victim, TO_CHAR);
	act("$N chops you to pieces!", FALSE, victim, 0, ch, TO_CHAR);
	act("$n brutally slays $N", FALSE, ch, 0, victim, TO_NOTVICT);
	raw_kill(victim);
    }
}

void do_order(struct char_data *ch, char *argument, int cmd)
{
  char name[MAX_INPUT_LENGTH], message[MAX_INPUT_LENGTH];
  char buf[256];
  bool found = FALSE;
  int org_room;
  struct char_data *victim;
  struct follow_type *k;
  

  if (apply_soundproof(ch))
    return;

  half_chop(argument, name, message);
  
  if (!*name || !*message)
    send_to_char("Order who to do what?\n\r", ch);
  else if (!(victim = get_char_room_vis(ch, name)) &&
	   str_cmp("follower", name) && str_cmp("followers", name))
    send_to_char("That person isn't here.\n\r", ch);
  else if (ch == victim)
  {
    send_to_char(
"You obviously suffer from Multiple Personality Disorder.\n\r", ch);
  }
  else if (IS_AFFECTED(ch, AFF_CHARM)) {
    send_to_char(
"Your superior would not aprove of you giving orders.\n\r",ch);
    return;
  } else if(victim) {
    if (check_soundproof(victim))
      return;
    sprintf(buf, "$N orders you to '%s'", message);
    act(buf, FALSE, victim, 0, ch, TO_CHAR);
    act("$n gives $N an order.", FALSE, ch, 0, victim, TO_ROOM);
      
    if ( (victim->master!=ch) || !IS_AFFECTED(victim, AFF_CHARM) )
    {
#if 0
      if (RIDDEN(victim) == ch) {
	int check;
	check = MountEgoCheck(ch, victim);
	if (check > 5) {
	  if (RideCheck(ch, -5)) {
	    act("$n has an indifferent look.", FALSE, victim, 0, 0, TO_ROOM);
	  } else {
	    Dismount(ch, victim, POSITION_SITTING);
	    act("$n gets pissed and $N falls on $S butt!", 
		FALSE, victim, 0, ch, TO_NOTVICT);
	    act("$n gets pissed you fall off!", 
		FALSE, victim, 0, ch, TO_VICT);
	  }
	} else if ((check > 0) || IsImmune(victim, IMM_CHARM)){
	  act("$n has an indifferent look.", FALSE, victim, 0, 0, TO_ROOM);
	} else {
	  send_to_char("Ok.\n\r", ch);
	  command_interpreter(victim, message, 1);
	}
      } else {
	act("$n has an indifferent look.", FALSE, victim, 0, 0, TO_ROOM);
      }
#else
      act("$n has an indifferent look.", FALSE, victim, 0, 0, TO_ROOM);
#endif
    }
    else {
      send_to_char("Ok.\n\r", ch);
      command_interpreter(victim, message, 1);
    }
  } else {/* This is order "followers" */
    sprintf(buf, "$n issues the order '%s'.", message);
    act(buf, FALSE, ch, 0, victim, TO_ROOM);
      
    org_room = ch->in_room;
      
    for (k = ch->followers; k; k = k->next) {
      if (org_room == k->follower->in_room)
	if (IS_AFFECTED(k->follower, AFF_CHARM)) {
	  found = TRUE;
	  command_interpreter(k->follower, message, 1);
	}
    }
    if (found)
      send_to_char("Ok.\n\r", ch);
    else
      send_to_char("Nobody here is a loyal subject of yours!\n\r", ch);
  }
}

void do_flee(struct char_data *ch, char *argument, int cmd)
{
  int i, attempt, loose, die, percent, was_room;
  struct room_data*	rp;
 
  if (!ch->fighting)
  {
    send_to_char("You're not fighting, why flee?\n\r", ch);
    return;
  }

  if(IS_AFFECTED(ch, AFF_BERSERK) && cmd) {
    send_to_char("Flee ??? NEVER !\n\r", ch);
    return;
  }

  if (IS_AFFECTED(ch, AFF_PARALYSIS))
    return;

  if (ch->binded_by) {
    send_to_char("You struggle to flee but can't!\n\r", ch);
    return;
  }

  if (affected_by_spell(ch, SPELL_WEB)) {
    if (!saves_spell(ch, SAVING_SPELL, 0)) {
      WAIT_STATE(ch, PULSE_VIOLENCE);
      send_to_char("You are ensnared in webs, you cannot move!\n\r", ch);
      act("$n struggles against the webs that hold $m",TRUE,ch,0,0,TO_ROOM);
      return;
    } else {
      send_to_char("You pull free from the sticky webbing!\n\r", ch);
      act("$n manages to pull free from the sticky webbing!",TRUE,ch,0,0,TO_ROOM);
    }
  }
  
  if (GET_POS(ch)<POSITION_STANDING) {
    act("$n scrambles madly to $s feet!",TRUE,ch,0,0,TO_ROOM);
    act("Panic-stricken, you scramble to your feet!",TRUE,ch,0,0,TO_CHAR);
    GET_POS(ch) = POSITION_STANDING;
    return;
  }
 
  rp = real_roomp(ch->in_room);

  for(i = number(2,4) ; i > 0 ; --i)
  {
    attempt = number(0, 5);	/* Select a random direction */
    if (CAN_GO(rp, attempt) &&
	!IS_SET(real_roomp(EXIT(rp, attempt)->to_room)->room_flags, DEATH)) {
      act("$n panics, and attempts to flee.", TRUE, ch, 0, 0, TO_ROOM);
      was_room = ch->in_room;
      if (RIDDEN(ch)) {
	die = MoveOne(RIDDEN(ch), attempt);
      } else {
	die = MoveOne(ch, attempt);
      }
      if (die == 1)
      {
	  struct char_data*	opp = FindChar(ch->fighting);
	  
	/* The escape has succeded. We'll be nice. */
	if(opp)
	{
	  loose = GET_MAX_LEVEL(ch) * GET_MAX_LEVEL(opp);
	  loose = MIN(loose, GET_EXP(ch));
	
	  if(!IS_PC(ch))
	  {
	    if (!IS_SET(ch->mob_act, ACT_AGGRESSIVE))
	    {
	      AddFeared(ch, opp);
	    }
	    else
	    {
	      percent=(int)(100. * (double) GET_HIT(opp) /
			    (double) GET_MAX_HIT(opp));
	      if (number(1,101) < percent) {
		if ((Hates(opp, ch)) ||
		    (IS_GOOD(ch) && (IS_EVIL(opp))) ||
		    (IS_EVIL(ch) && (IS_GOOD(opp)))) {
		  SetHunting(opp, ch);
		}
	      }
	    }
	  }
	  else
	    gain_exp(ch, -loose);
	}
	
	send_to_char("You flee head over heels.\n\r", ch);
      }
      else
      {
	act("$n tries to flee, but is too exhausted!",
	    TRUE, ch, 0, 0, TO_ROOM);
      }
      return;
    }
  } /* for */
  
  /* No exits were found */
  send_to_char("PANIC! You couldn't escape!\n\r", ch);
}

void do_assist(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim, *tmp_ch;
  char victim_name[MAX_INPUT_LENGTH];
  
  if (check_peaceful(ch,"No one should need assistance here.\n\r"))
    return;
  
  only_argument(argument, victim_name);
  
  if (!(victim = get_char_room_vis(ch, victim_name))) {
    send_to_char("Who do you want to assist?\n\r", ch);
    return;
  }
  
  if (victim == ch) {
    send_to_char("Oh, by all means, help yourself...\n\r", ch);
    return;
  }
  
  if (ch->fighting == victim->myIdent) {
    send_to_char("That would be counterproductive?\n\r",ch);
    return;
  }
  
  if (ch->fighting) {
    send_to_char("You have your hands full right now\n\r",ch);
    return;
  }

  if (victim->attackers >= 6) {
    send_to_char("You can't get close enough to them to assist!\n\r", ch);
    return;
  }

  
  tmp_ch = FindChar(victim->fighting);
  if (!tmp_ch) {
    act("But $E's not fighting anyone.", FALSE, ch, 0, victim, TO_CHAR);
    return;
  }
  
  hit(ch, tmp_ch, TYPE_UNDEFINED);
  
  WAIT_STATE(victim, PULSE_VIOLENCE+2); /* same as hit */
}

void do_wimp(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set wimpy\" instead\n\r", ch);
}

/* 5 breath types ranked in ascending order of strength */
static struct breaths bweapons[] = {    /* func, mana cost */
  { cast_poison_gas_breath, 10 },
  { cast_frost_breath, 20 }, 
  { cast_lightning_breath, 30 }, 
  { cast_acid_breath, 40 }, 
  { cast_fire_breath, 50 }
};

void do_breath(struct char_data *ch, char *argument, int cmd)
{
    use_breath(ch, argument, cmd);

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

bool use_breath(struct char_data* ch, char* argument, int cmd)
{
    int i, index, mana_cost;
    breath_func func = NULL;

    if (check_peaceful(ch,"That wouldn't be nice at all.\n\r"))
	return FALSE;

    if (GET_RACE(ch) != RACE_DRAGON) {
	send_to_char("You aren't a dragon. Try not brushing for a while if you want killer breath.\n\r", ch);
	return FALSE;
    }

    if (IS_AFFECTED(ch, AFF_CHARM)) {
	send_to_char("You are too indecisive to do it.\n\r",ch);
	return FALSE;
    }

    /* choose best of the 5 breath weapons based on level */
    index = MAX(MIN(GET_MAX_LEVEL(ch)/10, 4), 0); /* 0 - 4 */

    /* if we don't have the mana for it, then try next lower one */
    for (i=index; i>=0; i--) {
	if (GET_MANA(ch) >= bweapons[i].mana_cost) {
	    func = bweapons[i].func;
	    mana_cost = bweapons[i].mana_cost;
	    breath_weapon(ch, mana_cost, func);
	    return TRUE;
	}
    }

    return FALSE;
}

void do_shoot(struct char_data *ch, char *argument, int cmd)
{
  char arg[MAX_INPUT_LENGTH];
  struct char_data *victim;
  
  if (check_peaceful(ch,"You feel too peaceful to contemplate violence.\n\r"))
    return;

  only_argument(argument, arg);
  
  if (*arg) {
    victim = get_char_room_vis(ch, arg);
    if (victim) {
      if (victim == ch) {
	send_to_char("You can't shoot things at yourself!", ch);
	return;
      } else {
	if (IS_AFFECTED(ch, AFF_CHARM) && (ch->master == victim)) {
	  act("$N is just such a good friend, you simply can't shoot at $M.",
	      FALSE, ch,0,victim,TO_CHAR);
	  return;
	}
	if (ch->fighting) {
	  send_to_char("You're at too close range to fire a weapon!\n\r", ch);
	  return;
	}
	shoot(ch, victim);
	WAIT_STATE(ch, PULSE_VIOLENCE);
      }
    } else {
      send_to_char("They aren't here.\n\r", ch);
    }
  } else {
    send_to_char("Shoot who?\n\r", ch);
  }
}
