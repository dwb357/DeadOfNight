/*
*  $Author: dwb $
*  $Date: 1997/06/10 03:45:07 $
*  $Revision: 1.12.2.1 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "race.h"
#include "skills.h"
#include "spells.h"
#include "utils.h"
#include "spell_util.h"
#include "comm.h"
#include "utility.h"
#include "newsaves.h"
#include "opinion.h"
#include "fight.h"
#include "magicutils.h"
#include "util_str.h"
#include "find.h"
#include "db.h"
#include "spelltab.h"
#include "handler.h"
#include "vnum.h"
#include "act.h"
#include "constants.h"
#include "util_mem.h"
#include "spec.h"
#include "multiclass.h"

/*** psionist skills ***/ 

void do_hypnosis (struct char_data *ch, char *argument, int command)
{
    struct char_data *victim;
    
    if (!can_do(ch, SKILL_HYPNOSIS, FALSE))
	return;

    if (!(victim=set_target(ch, argument, SKILL_HYPNOSIS)))
	return;

    if (circle_follow(victim, ch)) {
	send_to_char("Sorry, following in circles cannot be allowed.\n\r", ch);
	return;
    }

    if (GET_POS(victim)<=POSITION_SLEEPING) {
	send_to_char("They are not paying any attention to you.\n\r", ch);
	return;
    }

    if(!CountFollowers(ch, victim))
	return;
 
    if(check_peaceful(ch, "It's way to serene here for that.\n\r"))
	return;
  
    if(NewSkillSave(ch, victim, SKILL_HYPNOSIS, 0, IMM_CHARM | IMM_PSIONIC))
    {
	charge_mana(ch, SKILL_HYPNOSIS, TRUE);
	if(!NewSkillSave(victim, ch, 0, 0, 0))
	{
	    act ("$n fails to hypnotize a now angry $N!",
		 TRUE,ch,0,victim,TO_ROOM);
	    act ("You are angered by $n's attempt to hypnotize you!",
		 TRUE,ch,0,victim,TO_VICT);
	    act ("You fail to hypnotize a now angry $N!",
		 TRUE,ch,0,victim,TO_CHAR);
	    AddHated(victim, ch);
	    if (!victim->fighting)
		StartFight(ch, victim, 0);
	}
	else 
	{
	    act("You fail to hypnotize $N.",FALSE,ch,0,victim,TO_CHAR);
	    act("$n attempts to hypnotize you.",TRUE,ch,0,victim,TO_VICT);
	    act("$n fails to hypnotize $N.",TRUE,ch,0,victim,TO_ROOM);
	}
	LearnFromMistake(ch, SKILL_HYPNOSIS, 0);
    } 
    else
    {
	act ("$n hypnotizes $N.",TRUE,ch,0,victim,TO_ROOM);
	act ("You are hypnotized by $n.",TRUE,ch,0,victim,TO_VICT);
	act ("You hypnotize $N.",TRUE,ch,0,victim,TO_CHAR);
	if (!IS_PC(victim))
	    fix_mob_bits(victim);
	if (victim->master)
	    stop_follower(victim, NULL, 0);
	add_follower (victim,ch);
	MakeCharmed(ch, victim, GET_MAX_LEVEL(ch), SKILL_HYPNOSIS, 0);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}
 
 
void do_meditation (struct char_data *ch, char *argument, int command)
{
  if (!can_do(ch, SKILL_MEDITATE, FALSE))
    return;

  if ( ch->skills[SKILL_MEDITATE].learned < dice (1,101) ) {
    send_to_char ("You can't clear your mind at this time.\n\r",ch);
    LearnFromMistake(ch, SKILL_MEDITATE, 0);
  } else {
    if (  ch->conditions[1] == 0/*hungry or*/
	| ch->conditions[2] == 0/*thirsty or*/
	| ch->conditions[0] > 7)/*alcohol in blood*/
    {
      send_to_char("You cannot meditate while your body needs sustenance.\n\r",ch);
      return;
    }
    if(IS_AFFECTED(ch,AFF_MEDITATE)) {
      send_to_char("You are already in a meditative state of mind.\n\r", ch);
      return;
    }
    ch->position=POSITION_RESTING;/* is meditating */
    send_to_char ("You sit down and start resting and clear your mind of all thoughts.\n\r",ch);
    act ("$n sits down and starts chanting relaxing mantras.",TRUE,ch,0,0,TO_ROOM);
    MakeAffect(ch, ch, SPELL_TYPE_SCROLL,
               SKILL_MEDITATE, 0, 0, AFF_MEDITATE,
               2, 0, FALSE, FALSE, FALSE, NULL, NULL);
  }
  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}
 
void do_scry (struct char_data *ch, char *argument, int command)
{
  char target_name[MAX_INPUT_LENGTH];
  struct char_data *target;
  int location,old_location;
  struct room_data *rp;

  if (!can_do(ch, SKILL_SCRY, FALSE))
    return;

  only_argument(argument,target_name);
  if ( !(target=get_char_vis_world(ch,target_name,NULL)) ) {
    send_to_char ("You can't sense that person anywhere.\n\r",ch);
    return;
  }
 
  old_location = ch->in_room;
  location = target->in_room;
  rp = real_roomp(location);
 
  if (IS_IMMORTAL(target) || !rp) {
    send_to_char("Your mind is not strong enough.\n\r", ch);
    return;
  }
 
  if (dice(1,101) > ch->skills[SKILL_SCRY].learned) {
    send_to_char("You cannot open a window at this time.\n\r", ch);
    charge_mana(ch, SKILL_SCRY, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_SCRY, 0);
  } else {
    charge_mana(ch, SKILL_SCRY, TRUE);
    send_to_char("You close your eyes and envision your target...\n\r",ch);
    char_from_room(ch);
    char_to_room(ch, location);
    do_look(ch, "",15);
    char_from_room(ch);
    char_to_room(ch, old_location);
  }
  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_thought_fortress (struct char_data *ch, char *argument, int commands)
{
  int leech=10;
  long apply=APPLY_IMMUNE;
  struct char_data *target;

  if (!can_do(ch, SKILL_THOUGHT_FORTRESS, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_THOUGHT_FORTRESS))) 
    return;

  if(IsImmune(target, IMM_PSIONIC)) {
     if(ch == target)
       send_to_char("Your psionic defenses cannot be strengthened any further.\n\r",ch);
     else
       send_to_char("You cannot hope to supplement their psionic defenses any further.\n\r",ch);
     return;
   }

  if(ch == target)
    leech = 5;

  if(affected_by_spell(target, SKILL_THOUGHT_FORTRESS) && 
     IsResist(target, IMM_PSIONIC)) {
      affect_from_char(target, SKILL_THOUGHT_FORTRESS);
      if(ch == target)
        leech = 30;
      else
        leech = 40;
      apply = APPLY_M_IMMUNE;
    } 

  act("$n concentrates intensely for a moment...",TRUE,ch,0,target,TO_NOTVICT);
  if(!(ch == target))
    act("$n concentrates intensely for a moment...",TRUE,ch,0,target,TO_VICT);
  send_to_char("You concentrate intensely for a moment and begin focusing your psionic energy.\n\r",ch);

  if(number(1,101) > ch->skills[SKILL_THOUGHT_FORTRESS].learned) {
     act("Your psionic energy is lost and your defenses disipate",TRUE,ch,0,target,TO_CHAR);
     act("$n suddenly exhales and gets a look of frustration on $s face.",TRUE,ch,0,target,TO_ROOM);
     LearnFromMistake(ch, SKILL_THOUGHT_FORTRESS, 0);
     charge_mana(ch, SKILL_THOUGHT_FORTRESS, FALSE);
   } else { 
      charge_mana(ch, SKILL_THOUGHT_FORTRESS, TRUE);
      MakeAffect(ch, target, SPELL_TYPE_SPELL,
          SKILL_THOUGHT_FORTRESS, IMM_PSIONIC, apply, 0,
          3, leech, FALSE, FALSE, FALSE, NULL, NULL);

      if(ch==target) {
        if(leech == 30) 
          send_to_char("You reinforce your thought fortress and redouble your psionic defenses!\n\r",ch);
        else
          send_to_char("You focus your energies and are protected by a powerful thought fortress!\n\r",ch);
        act("You hear a great whoosh as $n gestures in a circle about $s head!",FALSE,ch,0,target,TO_ROOM);
      } else {
        if (leech == 40) 
          act("You focus your energies and reinforce $N's psychic defenses!",TRUE,ch,0,target,TO_CHAR);
        else 
          act("You focus your energies and protect $N with a powerful thought fortress!",TRUE,ch,0,target,TO_CHAR);
        act("You hear a great whoosh as $n erects a psionic defense!",TRUE,ch,0,target,TO_NOTVICT);
        act("$n shifts $s gaze to you...",TRUE,ch,0,target,TO_VICT);
        act("$n shifts $s gaze to $N...",TRUE,ch,0,target,TO_NOTVICT);
        act("Your mind is suddenly wracked with a searing pain as $n makes a strange circular motion with $s hands...",FALSE,ch,0,target,TO_VICT);
        act("As $n makes a circular motion with $s hands, $N grabs $S head and winces.",TRUE,ch,0,target,TO_NOTVICT);
        act("The pain dissipates and your thoughts become clear and ordered.",TRUE,ch,0,target,TO_VICT);
      }
    }

  if(!IS_IMMORTAL(ch))
    WAIT_STATE(ch, 2 *PULSE_VIOLENCE);
}

void do_adrenalize (struct char_data *ch, char *argument, int command)
{
  struct char_data *target;

  if (!can_do(ch, SKILL_ADRENALIZE, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_ADRENALIZE)))
    return;

  if(affected_by_spell(target, SKILL_ADRENALIZE))
  {
    if (ch==target)
      send_to_char("You are already adrenalized.\n\r", ch);
    else
      act("$N is already adrenalized.",TRUE,ch,0,target,TO_CHAR);
    return;
  }

  if (ch->skills[SKILL_ADRENALIZE].learned < dice (1,101)) {
    act("You try to adrenalize but fail.",FALSE,ch,0,0,TO_CHAR);
    act("$n gets an intense look on their face for a moment and then exhales in frustration.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_ADRENALIZE, FALSE);
    LearnFromMistake(ch, SKILL_ADRENALIZE, 0);
  } else {
    charge_mana(ch, SKILL_ADRENALIZE, TRUE);

    MakeAffect(ch, target, SPELL_TYPE_SPELL,
      SKILL_ADRENALIZE, GET_MAX_LEVEL(ch)/10, APPLY_HITNDAM, 0,
      0, 4, FALSE, FALSE, FALSE, NULL, NULL);

    if (ch==target) {
      act ("You adrenalize yourself!",TRUE,ch,0,target,TO_CHAR);
      act ("$n concentrates and gets a wild look in $s eyes!",TRUE,ch,0,target,TO_ROOM);
    } else {
      act ("You adrenalize $N!",TRUE,ch,0,target,TO_CHAR);
      act ("$n concentrates and looks at $N...",TRUE,ch,0,target,TO_NOTVICT);
      act ("$N suddenly gets a wild look in $s eyes!",TRUE,ch,0,target,TO_NOTVICT);
      act ("$n adrenalizes you!",TRUE,ch,0,target,TO_VICT);
    }
  }

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_levitate (struct char_data *ch, char *argument, int command)
{
  struct char_data *target;

  if (!can_do(ch, SKILL_LEVITATE, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_LEVITATE)))
    return;

  if (IS_AFFECTED(target, AFF_FLYING)) {
    if (ch==target)
      send_to_char ("You are already levitating.\n\r",ch);
    else
      act("$N is already levitating.",FALSE,ch,0,target,TO_CHAR);
    return;
  }

  if (ch->skills[SKILL_LEVITATE].learned<number(1,101)) {
    send_to_char ("You try to levitate but fail.\n\r",ch);
    act("$n attempts to levitate but fails.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_LEVITATE, FALSE);
  } else {
    charge_mana(ch, SKILL_LEVITATE, TRUE);
    send_to_char("You concentrate intensely for a moment...\n\r", ch);
    act("$n concentrates intensely for a moment...",TRUE,ch,0,0,TO_ROOM);
    send_to_char("You slowly levitate above the ground.\n\r", target);
    act("$n slowly rises above the ground.",TRUE,target,0,0,TO_ROOM);
    MakeAffect(ch, target, SPELL_TYPE_SPELL,
               SKILL_LEVITATE, 0, 0, AFF_FLYING,
               0, 1, FALSE, FALSE, FALSE, NULL, NULL);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_invisibility (struct char_data *ch, char *argument, int command)
{
  if (!can_do(ch, SKILL_INVIS, FALSE))
    return;

  if (IS_AFFECTED(ch, AFF_INVISIBLE)) {
    send_to_char ("You're already invisible.\n\r",ch);
    return;
  }

  if (ch->skills[SKILL_INVIS].learned<number(1,101)) {
    send_to_char ("You try to vanish but only fade for a moment.\n\r",ch);
    act("$n attempts to vanish, but only fades for a moment.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_INVIS, FALSE);
  } else {
    charge_mana(ch, SKILL_INVIS, TRUE);
    act ("$n suddenly vanishes from sight!",TRUE,ch,0,0,TO_ROOM);
    send_to_char ("You fade from everyone's sight.\n\r",ch);
    MakeAffect(ch, ch, SPELL_TYPE_SPELL,
               SKILL_INVIS, 0, 0, AFF_INVISIBLE,
               0, 1, FALSE, FALSE, FALSE, NULL, NULL); 
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}
 
void do_canibalize (struct char_data *ch, char *argument, int command)
{
  
  int hit_points,mana_points;
  char number[MAX_INPUT_LENGTH];
  int count;
  bool num_found=FALSE;

  if (!can_do(ch, SKILL_CANIBALIZE, FALSE))
    return;

  only_argument (argument,number);
  for (count=0;(!num_found) && (count<9);count++)
    if ((number[count]>='1') && (number[count]<='9'))
      num_found=TRUE;
  if (!num_found)
  {
    send_to_char ("Please include a number after the command.\n\r",ch);
    return;
  }
  sscanf (number,"%d",&hit_points);
  if(hit_points < 0)
  {
    send_to_char("nice try bozo\n\r", ch);
    return;
  }

  if(HowManyClasses(ch) > 1)
      mana_points = hit_points / 2;
  else
      mana_points = (hit_points * 3) / 2;

  if (GET_HIT(ch) < (hit_points+5)) {
    send_to_char ("You don't have enough physical stamina to canibalize.\n\r",ch);
    return;
  }
  if ( (GET_MANA(ch)+mana_points) > (GET_MAX_MANA(ch)) )
  {
    send_to_char ("Your mind cannot handle that much extra energy.\n\r",ch);
    return;
  }
  if (ch->skills[SKILL_CANIBALIZE].learned < dice(1,101)) {
    send_to_char ("You try to canibalize your stamina but the energy escapes before you can harness it.\n\r",ch);
    use_hp(ch, hit_points);
    LearnFromMistake(ch, SKILL_CANIBALIZE, 0);
  }
  else
  {
    send_to_char ("You successfully convert your stamina to Mental power.\n\r",ch);
    use_hp(ch, hit_points);
    use_mana(ch, -mana_points);
  }
  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}
 
void do_illusionary_shroud(struct char_data *ch, char *argument, int command)
{
  if (!can_do(ch, SKILL_ILLUSIONARY_SHROUD, FALSE))
    return; 

  if (IS_AFFECTED(ch, AFF_ILLUSION)) {
    send_to_char ("You are already enveloped in an illusionary shroud.\n\r",ch);
    return;
  }

  if (ch->skills[SKILL_ILLUSIONARY_SHROUD].learned < number(1,101)) {
    send_to_char ("You blink in and out of reality for a moment but it does not last.\n\r",ch);
    act("$n seems to blink in and out of reality for a moment.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_ILLUSIONARY_SHROUD, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_ILLUSIONARY_SHROUD, 0);
  } else {
    send_to_char ("You begin blinking in and out of reality!\n\r",ch);
    act ("$n suddenly begins blinking in and out of reality!",TRUE,ch,0,0,TO_ROOM);
    MakeAffect(ch, ch, SPELL_TYPE_SPELL,
               SKILL_ILLUSIONARY_SHROUD, 0, APPLY_NONE, AFF_ILLUSION,
               5, 10, FALSE, FALSE, FALSE, NULL, NULL);
  }
  WAIT_STATE (ch,PULSE_VIOLENCE*2);
}
 
void do_phantasmal_killer (struct char_data *ch, char *argument, int command)
{
  struct char_data *killer;

  if(!can_do(ch,SKILL_PHANTASMAL, FALSE))
    return;

  if(!CountFollowers(ch, NULL))
    return;

  if (ch->skills[SKILL_PHANTASMAL].learned<dice(1,101)) {
    send_to_char ("You attempt to summon a ghost but you fail.\n\r",ch);
    charge_mana(ch, SKILL_PHANTASMAL, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_PHANTASMAL, 0);
  } else {
    charge_mana(ch, SKILL_PHANTASMAL, TRUE);
    if(!(killer=make_mobile(MOB_KILLER, VIRTUAL))) {
      log ("screwup in phantasmal killer.");
      send_to_char("This skill is experiencing technical difficulty.\n\r",ch);
      return;
    }
 
    char_to_room (killer,ch->in_room);
    fix_mob_bits(killer);

    act ("You've summoned $N from the spirit world!\n\r",FALSE,ch,0,killer,TO_CHAR);
    act ("$n summons $N from the spirit world!",TRUE,ch,0,killer,TO_ROOM);

    
    add_follower (killer,ch);
    MakeCharmed(ch, killer, GET_MAX_LEVEL(ch), SKILL_PHANTASMAL, -4);

    killer->hitroll=killer->damroll=GET_MAX_LEVEL(ch)/5;
    killer->damnodice=killer->damsizedice=GET_MAX_LEVEL(ch)/10;
    killer->mult_att=1;
    killer->exp = 0;
    killer->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
  }
  WAIT_STATE (ch,PULSE_VIOLENCE*2);
}

void do_drain_mana(struct char_data *ch, char *argument, int command)
{
  int dam, mana_before, mana_diff;
  struct char_data *target;

  if (!can_do(ch, SKILL_DRAIN_MANA, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_DRAIN_MANA)))
    return;

  if(!StartFight(ch, target, 1))
      return;
  
  dam=dice(2, GET_MAX_LEVEL(ch)+GET_MAX_LEVEL(target));
  if (IsImmune(target, IMM_PSIONIC) || ch->skills[SKILL_DRAIN_MANA].learned<dice(1,101))
    dam=0;
  else if (IsResist(target, IMM_PSIONIC))
    dam /=2;

  mana_before=GET_MANA(target);
  use_mana(target, dam);
  mana_diff=mana_before-GET_MANA(target);

  act("$n suddenly stares at you with an insane look!",TRUE,ch,0,target,TO_VICT);
  act("$n suddenly stares at $N with an insane look in their eyes!",TRUE,ch,0,target,TO_ROOM);

  if (!mana_diff) {
    act("You try to drain mana from $N but utterly fail!",FALSE,ch,0,target,TO_CHAR);
    LearnFromMistake(ch, SKILL_DRAIN_MANA, 0);
  } else {
    act("You drain precious mana from $N!",FALSE,ch,0,target,TO_CHAR);
    act("You scream in pain as $n drains raw mana from you!",TRUE,ch,0,target,TO_VICT);
    do_action(target,"",32);
    use_mana(ch, -mana_diff / 2);
  }
}

void do_great_sight(struct char_data *ch, char *argument, int command)
{
  if (!can_do(ch, SKILL_GREAT_SIGHT, FALSE))
    return;

  if (IS_AFFECTED(ch, AFF_GREAT_SIGHT)) {
    send_to_char ("You have already achieved great sight.\n\r",ch);
    return;
  }

  if (ch->skills[SKILL_GREAT_SIGHT].learned < dice (1,101)) {
    act("You try to achieve great sight but fail.",FALSE,ch,0,0,TO_CHAR);
    act("$n's eyes flare brightly for a moment but then fade.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_GREAT_SIGHT, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_GREAT_SIGHT, 0);
  } else {
    charge_mana(ch, SKILL_GREAT_SIGHT, TRUE);
    act("Your eyes flare brightly as you achieve great sight.",FALSE,ch,0,0,TO_CHAR);
    act("$n's eyes flare brightly for a moment!",TRUE,ch,0,0,TO_ROOM);
    MakeAffect(ch, ch, SPELL_TYPE_SPELL,
               SKILL_GREAT_SIGHT, 0, APPLY_NONE, AFF_GREAT_SIGHT,
               GET_MAX_LEVEL(ch)/2, 5, FALSE, FALSE, FALSE, NULL, NULL);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_spell_shield (struct char_data *ch, char *argument, int command)
{
  if (!can_do(ch, SKILL_SPELL_SHIELD, FALSE))
    return;
 
  if (affected_by_spell(ch,SKILL_SPELL_SHIELD)) {
    send_to_char ("You already have spell shield in operation.\n\r",ch);
    return;
  }

  if (ch->skills[SKILL_SPELL_SHIELD].learned < dice(1,101)) {
    send_to_char ("You failed to errect a spell barrier!\n\r",ch);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_SPELL_SHIELD, 0);
    charge_mana(ch, SKILL_SPELL_SHIELD, FALSE);
  } else {
    charge_mana(ch, SKILL_SPELL_SHIELD, TRUE);
    send_to_char ("You erect a transparent anti-magic sphere about your person.\n\r",ch);
    act ("$n is suddenly surrounded by a transparent globe of mental force!",TRUE,ch,0,0,TO_ROOM);

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_SPELL_SHIELD,
      IMM_FIRE | IMM_ELEC | IMM_DRAIN | IMM_SLEEP | IMM_HOLD | IMM_COLD | IMM_ACID | IMM_ENERGY, 
      APPLY_IMMUNE, 0,
      0, 5, FALSE, FALSE, FALSE, NULL, NULL);
  }
     
  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

struct gate_event
{
    event_t		event;
    CHARACTER		gate1, gate2;
};

void gate_expiration(event_t* event, long now)
{
    extern void		destroy_gate(struct char_data*);

    gate_event*		e = (gate_event*) event;
    struct char_data*	ch;
    
    if((ch = FindChar(e->gate1)) != NULL)
	destroy_gate(ch);
    else if((ch = FindChar(e->gate2)) != NULL)
	destroy_gate(ch);

    event_free(event);
}

void do_gateway(struct char_data *ch, char *argument, int cmd)
{
    char tar_name[MAX_INPUT_LENGTH];
    struct char_data *target, *gate1, *gate2 = 0;
    int skill;
    gate_event*	event;
    

    if (cmd==383)
	skill=SKILL_LESSER_GATE;
    else
	skill=SKILL_GREATER_GATE;

    if (!can_do(ch, skill, FALSE))
	return;

    only_argument(argument,tar_name);
    if (!(target=get_char_vis_world(ch,tar_name,NULL))) {
	send_to_char ("You cannot open a gateway to someone that does not exist.\n\r",ch);
	return;
    }

    if (ch->in_room == target->in_room) {
	act("That would be a waste of energy, $N is right here.",FALSE,ch,0,target,TO_CHAR);
	return;
    }

    if(!travel_check(ch, target))
    {
	send_to_char("An unseen force prevents you from opening a gateway.\n\r", ch);
	charge_mana(ch, skill, FALSE);
	return;
    }

    act("$n raises their arms skyward and begins concentrating intensely!",TRUE,ch,0,0,TO_ROOM);
    act("You raise your arms skyward and begin concentrating intensely!",TRUE,ch,0,0,TO_CHAR);

    if (number(1,101) > ch->skills[skill].learned) {
	act("You fail to harness the astral!",FALSE,ch,0,0,TO_CHAR);
	act("$n throws their arms down in exasperation..",TRUE,ch,0,0,TO_ROOM);
	if(IS_PC(ch))
	    LearnFromMistake(ch, skill, 0);
	charge_mana(ch, skill, FALSE);
	return;
    }

    if(!(gate1=make_mobile(GATE_MOB, VIRTUAL)) || !(gate2=make_mobile(GATE_MOB, VIRTUAL))) {
	log("screwup in gateway.");
	send_to_char("Gateways are currently experiencing technical difficulty.\n\r", ch);
	return;
    }

    charge_mana(ch, skill, TRUE);

    ProcInList(gate1->specials, gate_proc)->extra = skill;
    ProcInList(gate2->specials, gate_proc)->extra = skill;
    
    gate1->other_gate = gate2->myIdent;
    gate2->other_gate = gate1->myIdent;

    CREATE(event, gate_event, 1);
    event->gate1 = gate1->myIdent;
    event->gate2 = gate2->myIdent;
    
    event_queue_pulse((event_t*) event,
		      next_pulse(skill == SKILL_LESSER_GATE ? 100 : 200),
		      gate_expiration,
		      "gate:");

    char_to_room(gate1, ch->in_room);
    char_to_room(gate2, target->in_room);

    act("Your entire body begins to shake!",
	FALSE,ch,0,0,TO_CHAR);
    act("$n's entire body suddenly begins to shake!",
	TRUE,ch,0,0,TO_ROOM);
    act("In a blinding flash of light a dimensional gateway appears!",
	FALSE,gate1,0,0,TO_ROOM);
    act("In a blinding flash of light a dimensional gateway appears!",
	FALSE,gate2,0,0,TO_ROOM);

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_psi_attack (struct char_data *ch, char *arg, int cmd)
{
  struct char_data *victim;
  int dam, skill;

  switch (cmd) {
    case 389: skill=SKILL_PSIONIC_BLAST;
              dam=dice(GET_MAX_LEVEL(ch),9);
              break;
    case 422: skill=SKILL_COMBUSTION;
              dam=dice(GET_MAX_LEVEL(ch),7);
              break;
    case 423: skill=SKILL_THOUGHT_THROW;
              dam=dice(GET_MAX_LEVEL(ch),5);
              break;
    default:  skill=SKILL_CONSTRICT;
              dam=dice(GET_MAX_LEVEL(ch),3);
              break;
  }

  if (!can_do(ch, skill, FALSE))
    return;

  if (!(victim=set_target(ch, arg, skill)))
    return;

  if(!StartFight(ch, victim, 1))
      return;
  
  act("You stare at $N intensely for a moment...",TRUE,ch,0,victim,TO_CHAR);
  act("$n stares at you intensely for a moment...",TRUE,ch,0,victim,TO_VICT);
  act("$n stares intensely at $N for a moment...",TRUE,ch,0,victim,TO_ROOM);

  charge_mana(ch, skill, TRUE);
  if (number(1,101) > ch->skills[skill].learned) {
    LearnFromMistake(ch, skill, 0);
    dam=0;
  }

  if(IsMindless(victim)) {
    send_to_char("Too bad they dont have a mind to attack..perhaps you dont either..\n\r",ch);
    return;
  }

  if (IsImmune(victim, IMM_PSIONIC))
    dam =0;
  else if (IsResist(victim, IMM_PSIONIC))
    dam /=2;
  else if (IsSusc(victim, IMM_PSIONIC))
    dam *= 2;

  if(DoPsiSaveCheck(victim))
    dam /= 2;

  if (!damage(ch, victim, dam, skill, NULL) && dam)
  {
    if (skill==SKILL_THOUGHT_THROW && number(1, 101) < ((GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(victim))/2 + 10) && !IS_IMMORTAL(victim) )
    {
      send_to_char("You land in a heap on the ground!\n\r", victim);
      act("Your mental attack flings $N to the ground!\n\r",TRUE,ch,0,victim,TO_CHAR);
      act("$n lands in a crumpled heap on the ground!\n\r",TRUE,victim,0,ch,TO_ROOM);
      GET_POS(victim)=POSITION_SITTING;
    }

 
    if (skill==SKILL_PSIONIC_BLAST &&
	number(1, 101) <
	((GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(victim))/3 + (GET_INT(ch) - GET_INT(victim)) + 15) && !IS_IMMORTAL(victim))
    {
      act("$N locks eyes with you for a moment..",TRUE,ch,0,victim,TO_CHAR);
      act("$N locks eyes with $n for a moment...",TRUE,ch,0,victim,TO_ROOM); 
      if(IsImmune(victim, IMM_PSIONIC))
        do_action(victim,"",27); 
      else if(IsResist(victim, IMM_PSIONIC) && number(1,2) == 1) {
        act("You smash through $N's feeble psionic barrier and crush $N sanity!",TRUE,ch,0,victim,TO_CHAR);
        if(IsHumanoid(victim))
          act("$N suddenly grabs $S head in pain!",TRUE,ch,0,victim,TO_ROOM);
        else
          act("$N suddenly crumples to the ground, $S body convulsing",TRUE,ch,0,victim,TO_ROOM);
        stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, 0);
      } else if(IsResist(victim, IMM_PSIONIC)) {
        act("$N grunts as $S deflects your attack.",TRUE,ch,0,victim,TO_CHAR);
        if(IsHumanoid(victim))
          act("$N grunts for a moment and then wipes some sweat from $S brow",TRUE,ch,0,victim,TO_ROOM);
        else
          act("$N shivers for a moment...",TRUE,ch,0,victim,TO_ROOM);
      } else if(IsSusc(victim, IMM_PSIONIC)) {
        do_action(victim,"",32);
        stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, -8);
      } else {
        do_action(victim,"",272);
        stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, -4);
      }
    }
  }      
}

void do_brainstorm (struct char_data *ch, char *arg, int cmd)
{
    struct char_data *vict;
    struct char_data* nch;
    struct room_data* rp;
  
    int dam;

    if (!can_do(ch, SKILL_BRAINSTORM, FALSE))
	return;

    charge_mana(ch, SKILL_BRAINSTORM, TRUE);

    if (number(1,101)>ch->skills[SKILL_BRAINSTORM].learned) {
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_BRAINSTORM, 0);
	dam=0;
    }
    else
	dam=dice(GET_MAX_LEVEL(ch), 9);

    act("You close your eyes and muster a blast of enormous psychic energy...",
	TRUE,ch,0,0,TO_CHAR);
    act("$n closes $s eyes and suddenly flings $s hands outward!!",
	TRUE,ch,0,0,TO_ROOM);

    rp = real_roomp(ch->in_room);
    for(nch = rp->people ; nch ; )
    {
	vict = nch;
	nch = vict->next_in_room;
      
	if(ch!=vict && !in_group(ch,vict)) {
	    if(IS_IMMORTAL(vict))
		send_to_char( "Some puny mortal tries to hurt you.\n\r", vict);
	    else {
		if (IsImmune(ch, IMM_PSIONIC))
		    dam = 0;
		else if(IsResist(ch, IMM_PSIONIC))
		    dam /=2;
		else if(IsSusc(ch, IMM_PSIONIC))
		    dam *=2;
		if(DoPsiSaveCheck(vict))
		    dam /=2;
		if(IsMindless(vict))
		    dam = 0;
		damage(ch, vict, dam, SKILL_BRAINSTORM, NULL);
	    }
	}
    }

    act("Your head reels as intense pain shoots through your mind!",
	FALSE,ch,0,0,ACT_TO_ZONE);
}

