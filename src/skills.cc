/*
*  $Author: dwb $
*  $Date: 1995/10/28 01:44:56 $
*  $Revision: 1.17 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <strings.h>

#include "structs.h"
#include "race.h"
#include "spells.h"
#include "comm.h"
#include "handler.h"
#include "hash.h"
#include "db.h"
#include "interp.h"
#include "fight.h"
#include "utility.h"
#include "constants.h"
#include "multiclass.h"
#include "skills.h"
#include "parse.h"
#include "spell_util.h"
#include "act.h"
#include "magicutils.h"
#include "spelltab.h"
#include "newsaves.h"
#include "spell_proc.h"
#include "trap.h"
#include "util_str.h"
#include "find.h"
#include "track.h"
#include "vnum.h"
#include "opinion.h"
#include "multiclass.h"
#include "utils.h"
#include "occur.h"

/*** forward declarations ***/
void fix_mob_bits(struct char_data *mob);
void stun_opponent(struct char_data* ch,
		   struct char_data* victim,
		   int skill,
		   int duration);

/*** support routines ***/
bool SkillSave (int clss,struct char_data *ch,struct char_data *target)
{
  int rand,border;

  if (ch->level[clss]>GET_MAX_LEVEL(target))
     border = 70;
  else
    if (ch->level[clss]<GET_MAX_LEVEL(target))
      border = 40;
    else
      border = 60;

  if (GET_INT(ch)>GET_WIS(target))
     border += 5;
  else
    if (GET_INT(ch)<GET_WIS(target))
      border -= 10;

  rand = dice (1,MAX_STAT);
  if (rand>GET_DEX(target))
    border += 5;
  else
    if (rand<GET_DEX(target))
      border -=5;


  if (dice(1,101)<border)
    return (TRUE);
  else
    return (FALSE);
}

int can_do(struct char_data *ch, int skill, bool quiet)
{
    struct spell_info *ability;
    int x, flag=FALSE;
 
    if (IS_AFFECTED(ch, AFF_CHARM) && (skill != SKILL_DUAL_WIELD))
    {
	if(!quiet)
	    send_to_char("You are too indecisive to do it.\n\r",ch);
	return(FALSE);
    }

    if (!ch->skills || !ch->skills[skill].learned) {
	if(!quiet)
	    send_to_char("You lack the training to do it.\n\r",ch);
	return(FALSE);
    }

    ability=spell_by_number(skill);
    for (x=0; x<=MAX_LEVEL_IND && !flag; x++) {
	if (GET_LEVEL(ch, x)>=ability->min_level[x])
	    flag=TRUE;
    }

    if (!flag) {
	if(!quiet)
	    send_to_char("You've lost the ability to do this skill.\n\r", ch);
	return (FALSE);
    }

    if (IS_SET(ability->targets,TAR_VIOLENT) && check_peaceful(ch,"")) {
	if(!quiet)
	    send_to_char("It is too peaceful here for such an action.\n\r", ch);
	return (FALSE);
    }

    if (GET_MANA(ch) < ability->min_usesmana) {
	if(!quiet)
	    send_to_char("You don't have the mental strength to do it.\n\r",ch);
	return (FALSE);
    }

    return(TRUE);
}

struct char_data *set_target(struct char_data *ch, char *arg, int skill)
{
  struct char_data *victim;
  struct obj_data *obj;
  struct spell_info *ability;
  char name[MAX_INPUT_LENGTH];

  only_argument(arg,name);

  ability=spell_by_number(skill);
  if (!spell_target(ch, ability->targets, name, &victim, &obj))
    return (NULL);

  if (victim->in_room != ch->in_room) {
    send_to_char("Your victim is no longer here.\n\r", ch);
    return (NULL);
  }

  return (victim);
}

void charge_mana(struct char_data *ch, int skill, int success)
{
  struct spell_info *ability;

  ability=spell_by_number(skill);

  if (success)
    GET_MANA(ch) -= ability->min_usesmana;
  else
    GET_MANA(ch) -= (ability->min_usesmana/2);
}

/*** skill procs ***/ 
 
void do_bash(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    int mods;
    char* verb = cmd == 157 ? "bash" : "trip";
    int skill = cmd == 157 ? SKILL_BASH : SKILL_TRIP;

    if (!can_do(ch, skill, FALSE))
      return;

    if (!(victim=set_target(ch, argument, skill)))
      return;

    if (ch->attackers > 3) {
        act("There's no room to $T!",
            TRUE, ch, 0, verb, TO_CHAR);
        return;
    }

    if (victim->attackers >= 6) {
        act("You can't get close enough to them to $T!",
            TRUE, ch, 0, verb, TO_CHAR);
        return;
    }

    if (MOUNTED(ch)) {
        act("You can't $T someone while you are mounted.",
            TRUE, ch, 0, verb, TO_CHAR);
        return;
    }

    if (MOUNTED(victim)) {
        act("You can't $T someone while they are mounted.",TRUE,ch,0,verb,TO_CHAR);
        return;
    }

    if (IS_SET(victim->mob_act, ACT_HUGE)) {
        act("You can't possibly $T such a huge being.",TRUE,ch,0,verb,TO_CHAR);
        return;
    }

    if (GET_MOVE(ch) < 10) {
        act("You don't have enough mobility to try and $T.",TRUE,ch,0,verb,TO_CHAR);
        return;
    }

    SetVictFighting(ch, victim);
    SetCharFighting(ch, victim);

    mods = dex_app[GET_DEX(victim)].reaction - dex_app[GET_DEX(ch)].reaction;
    mods += (GET_STR(victim) - GET_STR(ch));
    if (IS_IMMORTAL(victim) || NewSkillSave(ch, victim, skill, mods, 0)) {
     /* GET_MOVE(ch) -= 5; */
        if (GET_POS(victim) > POSITION_DEAD) {
            DamageMessages(ch, victim, 0, skill);
            ch->position=POSITION_SITTING;
            update_pos(victim);
            LearnFromMistake(ch, skill, 0);
        }
    } else {
     /* GET_MOVE(ch) -= 10; */
        if (GET_POS(victim) > POSITION_DEAD) {
            DamageMessages(ch, victim, 1, skill);
            victim->position=POSITION_SITTING;
            update_pos(victim);
            WAIT_STATE(victim, PULSE_VIOLENCE*2);
        }
    }
    WAIT_STATE(ch, 5);
}

void do_rescue(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim, *tmp_ch;
 
  if (!can_do(ch, SKILL_RESCUE, FALSE))
    return;

  if (!(victim=set_target(ch, argument, SKILL_RESCUE)))
    return;

  if (ch->fighting == victim->myIdent) {
    send_to_char("How can you rescue someone you are trying to kill?\n\r",ch);
    return;
  }

  if (victim->attackers >= 3) {
    send_to_char("You can't get close enough to them to rescue!\n\r", ch);
    return;
  }

  for (tmp_ch=real_roomp(ch->in_room)->people; tmp_ch &&
       (tmp_ch->fighting != victim->myIdent); tmp_ch=tmp_ch->next_in_room)  ;
 
  if (!tmp_ch) {
    act("But nobody is fighting $M?", FALSE, ch, 0, victim, TO_CHAR);
    return;
  }

  if (GET_MOVE(ch) < 10) {
    act("You don't have enough mobility to attempt a rescue.",TRUE,ch,0,0,TO_CHAR);
    return;
  }

  if (number(1, 101) > ch->skills[SKILL_RESCUE].learned) {
    GET_MOVE(ch) -= 5;
    act("You try to rescue $N but fail utterly.",FALSE,ch,0,victim,TO_CHAR);
    act("$n tries to rescue you but fails utterly.",TRUE,ch,0,victim,TO_VICT);
    act("$n tries to rescue $N but fails utterly.",TRUE,ch,0,victim,TO_ROOM);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_RESCUE, 0);
    return;
  }

  GET_MOVE(ch) -= 10;
  send_to_char("Banzai! To the rescue...\n\r", ch);
  act("You are rescued by $N, you are confused!", FALSE, victim, 0, ch, TO_CHAR);
  act("$n heroically rescues $N.", FALSE, ch, 0, victim, TO_NOTVICT);

  if (victim->fighting == tmp_ch->myIdent)
    stop_fighting(victim);
  if (tmp_ch->fighting)
    stop_fighting(tmp_ch);
  if (ch->fighting)
    stop_fighting(ch);

  set_fighting(ch, tmp_ch);
  set_fighting(tmp_ch, ch);

  WAIT_STATE(victim, 6);
}

void do_kick(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim;
  int percent;

  if (!can_do(ch, SKILL_KICK, FALSE))
    return;

  if (!(victim=set_target(ch, argument, SKILL_KICK)))
    return;

  if (ch->attackers > 3) {
    send_to_char("There's no room to kick!\n\r",ch);
    return;
  }

  if (victim->attackers > 3) {
    send_to_char("You can't get close enough to them to kick!\n\r", ch);
    return;
  }

  if (MOUNTED(ch)) {
    send_to_char("You can't kick someone while you are mounted.\n\r", ch);
    return;
  }

  if (MOUNTED(victim) && !IS_AFFECTED(ch, AFF_FLYING)) {
    send_to_char("What are you going to do?  Jump up in the air, and kick them o
ff their mount?\n\r", ch);
    return;
  }

  if (GET_MOVE(ch) < 30) {
    act("You don't have enough mobility to kick.",TRUE,ch,0,0,TO_CHAR);
    return;
  }

  percent = (10-(GET_AC(victim)/10)) + number(1,101);

  if (percent > ch->skills[SKILL_KICK].learned) {
/*  GET_MOVE(ch) -= 5; we dont need this with round move penalty */
    damage(ch, victim, 0, SKILL_KICK, NULL);
    if(IS_PC(ch))
      LearnFromMistake(ch, SKILL_KICK, 0);
  } else {
/*  GET_MOVE(ch) -= 10; */
    damage(ch, victim, dice(GET_MAX_LEVEL(ch),3), SKILL_KICK, NULL);
  }

  WAIT_STATE(ch, 6);
}

void push_message(struct char_data *ch, struct char_data *victim, int cmd, bool succeed)
{

   char buf[MAX_STRING_LENGTH];
   if (succeed) {
      sprintf(buf,"$n throws $mself against you, pushing you %s!",
	      dir_desc[cmd]);
      act(buf,FALSE,ch,0,victim,TO_VICT);
      sprintf(buf,"You throw yourself against $N and push $M %s!",
	      dir_desc[cmd]);
      act(buf,FALSE,ch,0,victim,TO_CHAR);
      sprintf(buf,"$n throws $mself against $N and pushes $M out of the room %s!",dir_desc[cmd]);
      act(buf,FALSE,ch,0,victim,TO_NOTVICT);
   } else {
      sprintf(buf,"$n throws $mself against you, but fails to accomplish anything.");
      act(buf,FALSE,ch,0,victim,TO_VICT);
      sprintf(buf,"You throw yourself against $N and fail to push $M anywhere.");
      act(buf,FALSE,ch,0,victim,TO_CHAR);
      sprintf(buf,"$n throws $mself against $N and bounces off.");
      act(buf,FALSE,ch,0,victim,TO_NOTVICT);
   }
}

void do_push(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim;
  char name[MAX_INPUT_LENGTH], dir[MAX_INPUT_LENGTH];
  int dr, ch_str, ch_wt, vi_wt;
  struct room_data* rp;
  
  if (!can_do(ch, SKILL_PUSH, FALSE))
    return;

  half_chop(argument, name, dir);

  if (!(victim=set_target(ch, name, SKILL_PUSH)))
    return;

  if (ch->fighting) {
    send_to_char("You're too busy fighting to try and push someone!\n\r", ch);
    return;
  }

  if (victim->attackers > 0) {
    send_to_char("You can't get close enough to them to push!\n\r", ch);
    return;
  }

  if (MOUNTED(ch)) {
    send_to_char("You can't push someone while you are mounted.\n\r", ch);
    return;
  }

  if (GET_MOVE(ch) < 10) {
    act("You don't have enough mobility to push.",TRUE,ch,0,0,TO_CHAR);
    return;
  }

  if (IS_SET(real_roomp(ch->in_room)->room_flags, NO_PUSH)) {
    send_to_char("Some mystical force prevents you from pushing here.\n\r", ch);
    return;
  }

  if (GET_POS(victim)!=POSITION_STANDING) {
    send_to_char("That person is not in any position to be pushed.\n\r", ch);
    return;
  }

  if (victim->ridden_by) {
    send_to_char("That creature is being ridden, and is unpushable.\n\r", ch);
    return;
  }

  if (!*dir) {
    send_to_char("Which direction do you wish to push them in?\n\r", ch);
    return;
  }

  dr=search_block(dir, dirs, FALSE);
  if (dr==-1) {
    send_to_char("Push which way?\n\r", ch);
    return;
  }

  rp = real_roomp(ch->in_room);
  
  if (!CAN_GO(rp, dr) || EXIT(rp, dr)->to_room==NOWHERE)
  {
    send_to_char("There's no exit in that direction.\n\r", ch);
    return;
  }

  GET_MOVE(ch)-=10;

  if (!IS_PC(victim)) {
    if (GET_MAX_LEVEL(victim)>GET_MAX_LEVEL(ch) ||
       number(1,101)>ch->skills[SKILL_PUSH].learned) {
      send_to_char("You try to push, but just manage to annoy your victim!\n\r", ch);
      act("You become very angry as $n tries to push you around!",TRUE,ch,0,victim,TO_VICT);
      act("$n tries to push $N but only manages to anger $M!", TRUE,ch,0,victim,TO_ROOM);
      AddHated(victim, ch);
      if (!victim->fighting)
        set_fighting(victim, ch);
      return;
    }
  }

  ch_str = GET_STR(ch);
  ch_wt = GET_WEIGHT(ch);
  vi_wt = GET_WEIGHT(victim);
  if ((ch_wt/30)>ch_str)
    ch_str = ch_wt/30;

  if (number(1,30)<((15+ch_str-vi_wt/30))) {
    if (number(1,9)<4 && !IS_PC(victim)) {
      act("$n is tired of being pushed around and attacks!",TRUE,victim,0,0,TO_ROOM);
      send_to_char("You're tired of being pushed around and attack!\n\r", victim);
      AddHated(victim, ch);
      if (!victim->fighting)
        set_fighting(victim, ch);
      return;
    }
    push_message(ch,victim,dr,TRUE);
    MoveOne(victim,dr);
    AddHated(victim, ch);
    return;
  }


  push_message(ch,victim,dr,FALSE);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_berserk(struct char_data *ch, char *argument, int cmd)
{
    struct char_data*	victim = FindChar(ch->fighting);
    
    if (!can_do(ch, SKILL_BERSERK, FALSE))
	return;

    if(IS_AFFECTED(ch, AFF_BERSERK)) {
	send_to_char("You are already berserk!\n\r", ch);
	return;
    }

    if (!victim)
    {
	send_to_char("That would be a waste since you are not fighting.\n\r",
		     ch);
	return;
    }

    if (victim->in_room != ch->in_room)
    {
	char buf[256];
	sprintf(buf, "do_berserk found %s fighting mob that's gone",
		GET_NAME(ch));
	log(buf);
	send_to_char("Your opponent isn't here anymore...\n\r", ch);
	return;
    }

    if (GET_MOVE(ch)<10)
    {
	send_to_char("You are too low on movement to berserk.\n\r", ch);
	return;
    }

    if (number(1, 101) > ch->skills[SKILL_BERSERK].learned) {
	act("$n tries to go berserk but only succeeds in tiring $mself.",TRUE,ch,0,0,TO_ROOM);
	send_to_char(
"You try to go berserk but only succeed in tiring yourself.\n\r", ch);
	charge_mana(ch, SKILL_BERSERK, FALSE);
	GET_MOVE(ch) -= 5;
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_BERSERK, 0);
    } else {
	charge_mana(ch, SKILL_BERSERK, TRUE);
	GET_MOVE(ch)-=10;
	SET_BIT(ch->affected_by, AFF_BERSERK);
	send_to_char("You go BERSERK!\n\r", ch);
	act("$n's eyes glow madly, as he starts foaming at the mouth!",
	    TRUE,ch,0,0,TO_ROOM);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

void do_retreat(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *fighting;
    char direction[MAX_INPUT_LENGTH];
    int dir;
    int did, was_room;
  
    if (!can_do(ch, SKILL_RETREAT, FALSE))
	return;

    if (!(fighting = FindChar(ch->fighting)))
    {
	send_to_char("Why would you need to retreat? You're not fighting.\n\r",
		     ch);
	return;
    }

    if (IS_AFFECTED(ch, AFF_BERSERK)) {
	send_to_char("Retreat like a coward?! Never!\n\r", ch);
	return;
    }

    if (ch->binded_by || affected_by_spell(ch, SPELL_WEB)) {
	send_to_char("You can't retreat, you're all tied up!\n\r", ch);
	return;
    }

    only_argument(argument, direction);
    if (!direction) {
	send_to_char("Retreat yes, but which way?\n\r", ch);
	return;
    }

    if (number(1, 101) > ch->skills[SKILL_RETREAT].learned) {
	act("You try to make a hasty retreat but $N cuts you off!",FALSE,ch,0,fighting,TO_CHAR);
	act("$n tries to make a hasty retreat but you cut $m off!",FALSE,ch,0,fighting,TO_VICT);
	act("$n tries to make a hasty retreat but $N cuts $m off!",TRUE,ch,0,fighting,TO_ROOM);
	WAIT_STATE(ch, PULSE_VIOLENCE);
	return;
    }

    if((dir = search_block(direction, dirs, 0)) == -1)
    {
	send_to_char("Retreat yes, but which way?\n\r", ch);
	return;
    }

    if (!ValidMove(ch, dir))
	return;

    act("You make a strategic retreat...",FALSE,ch,0,0,TO_CHAR);
    act("$n makes a strategic retreat...",TRUE,ch,0,0,TO_ROOM);

    was_room = ch->in_room;
  
    if (RIDDEN(ch))
	did = MoveOne(RIDDEN(ch), dir);
    else
	did = MoveOne(ch, dir);

    if(did)
    {
	stop_opponents(ch, was_room);
	stop_fighting(ch);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

/*** thief skills ***/

void do_backstab(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    int mods;

    if (cmd==154) {
	if (!can_do(ch, SKILL_BACKSTAB, FALSE))
	    return;
    } else {
	if (!can_do(ch, SKILL_CIRCLE, FALSE))
	    return;
    }

    if (!(victim=set_target(ch, argument, SKILL_BACKSTAB)))
	return;

    if (cmd != 376) {
	if (ch->attackers) {
	    send_to_char("There's no way to reach that back while you're fighting!\n\r", ch);
	    return;
	}
	if (ch->fighting) {
	    send_to_char("You're too busy to backstab.\n\r", ch);
	    return;
	}
	if (GET_MOVE(ch)<10) {
	    send_to_char("You are too low on movement to sneak up and backstab.\n\r", ch);
	    return;
	}
    } else {
	if (victim->fighting == ch->myIdent)
	{
	    act("$E's paying far too much attention to you.",FALSE,ch,0,victim,TO_CHAR);
	    return;
	}
	if (!ch->fighting) {
	    send_to_char("You would be better off to backstab first.\n\r", ch);
	    return;
	}
	if (GET_MOVE(ch)<15) {
	    send_to_char("You are too low on movement to circle around for another backstab.\n\r", ch);
	    return;
	}
    }

    /* Note: will need to add a check for giant size pc's later when we add the
       enlarge spell - Rob and James */

    if (IS_SET(victim->mob_act, ACT_HUGE) && !IS_AFFECTED(ch, AFF_FLYING))
    {
	act("$N is MUCH too large to backstab.",FALSE,ch,0,victim,TO_CHAR);
	return;
    }
    else if (IS_SET(victim->mob_act, ACT_HUGE)) 
        act("You glide up quietly behind $N...",FALSE,ch,0,victim,TO_CHAR);

    if (!ch->equipment[WIELD])
    {
	send_to_char("You poke him in the ribs with your finger.\n\r", ch);
        act("$n just poked you in the ribs in a most violent fashion!",
	    TRUE,ch,0,victim,TO_VICT);
	return;
    }

    if (MOUNTED(ch))
    {
	send_to_char("You couldn't possibly sneak up on someone while riding this beast!\n\r", ch);
	return;
    }

    if (MOUNTED(victim) && !IS_AFFECTED(ch, AFF_FLYING))
    {
	send_to_char("You can't possibly jump over their mount and backstab!\n\r", ch);
	return;
    }
 
    if (victim->attackers >= 3)
    {
        send_to_char("You can't get close enough to them to backstab!\n\r", ch);
        return;
    }
 
    if (ch->equipment[WIELD]->value[3] != 11 &&
        ch->equipment[WIELD]->value[3] != 1  &&
        ch->equipment[WIELD]->value[3] != 10) {
        send_to_char("Only piercing or stabbing weapons can be used to backstab.\n\r", ch);
        return;
    }

    if (cmd == 376)
    {
	act("$n circles around behind $N for a backstab...",
	    TRUE,ch,0,victim,TO_NOTVICT);
	act("You circle around behind $N for a backstab...",
	    TRUE,ch,0,victim,TO_CHAR);
	send_to_char("You notice some movement out of the corner of your eye.\n\r", victim);
    }
    
    if (IsUndead(victim)) {
	act("You place your weapon in the back of $N, piercing their vital organs\n\r...when they had some.",TRUE,ch,0,victim,TO_CHAR);
	act("$n viciously places their weapon in the back of $N, with little effect.",TRUE,ch,0,victim,TO_ROOM);
	act("$n tried to pierce your non-existent vital organs...",
	    TRUE,ch,0,victim,TO_VICT);
	GET_MOVE(ch) -= 10;
	if (victim->fighting)
	    stop_fighting(victim);
	set_fighting(victim, ch);
	hit(ch, victim, TYPE_UNDEFINED);
	return;
    }

    if (GET_RACE(victim) == RACE_SLIME) {
	act("You deftly plunge your weapon into the center of $N\n\r",TRUE,ch,0,victim,TO_CHAR);
	act("$n viciously lunges at $N with reckless abandon, they must be brave!",TRUE,ch,0,victim,TO_ROOM);
	act("$n leaps out of the shadows, trying to surprise you!\n\rAren't they amusing?",TRUE,ch,0,victim,TO_VICT);
	if (victim->fighting)
	    stop_fighting(victim);
	set_fighting(victim, ch);
	act("You've been slimed!!!\n\rYou feel sick....you feel very sick.",TRUE,ch,0,victim,TO_CHAR);
	act("$n has been slimed! Eeeew! They smell!",TRUE,ch,0,victim,TO_ROOM);
	SET_BIT(ch->affected_by, AFF_POISON);
	return;
    }

    mods = 0;

    if (IS_AFFECTED(ch, AFF_HIDE) || IS_AFFECTED(ch, AFF_SNEAK)) 
	if(!IS_AFFECTED(ch, AFF_FLYING))
	    mods -= 2;

    if (victim->fighting)
        mods += 4;

    if (GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(victim) <= -15)
        mods += 8;

    /* Later on, a smooth curve can replace this one - Rob & James */

    if (!CAN_SEE(victim, ch))
        mods -= 4;

    if ((cmd != 376) ||
	!NewSkillSave(ch, victim, SKILL_CIRCLE,2+victim->attackers, 0))
    {
	if (ch->skills && ch->skills[SKILL_BACKSTAB].learned &&
	    (!AWAKE(victim) || !NewSkillSave(ch,victim,SKILL_BACKSTAB,mods,0))) {
            GET_MOVE(ch) -= 10;
            hit(ch,victim,SKILL_BACKSTAB);
	} else {
            GET_MOVE(ch) -= 5;
            if(IS_PC(ch))
		LearnFromMistake(ch, SKILL_BACKSTAB, 0);
            if(number(1,2) == 1)
		act("Damnit! You knew you should have inserted a little more to the left.",FALSE,ch,0,victim,TO_CHAR);
            else
		act("Damnit! You knew you should have inserted a little more to the right.",FALSE,ch,0,victim,TO_CHAR);
            hit(ch, victim, TYPE_UNDEFINED);
	}
    }

    /* check to make sure we didn't already kill them... */
    if(ch->fighting == victim->myIdent)
    {
	if (!victim->binded_by &&
	    AWAKE(victim) &&
	    number(1,99) <= (100/MAX(1, victim->attackers)))
	{
	    act("$N is infuriated by your attack and turns to face you!",
		FALSE, ch, 0, victim, TO_CHAR);
	    act("$N is infuriated and turns to face $n!",
		TRUE, ch, 0, victim, TO_NOTVICT);
	    act("You are infuriated by $N's attack and turn to face them!",
		FALSE, victim, 0, ch, TO_CHAR);
	    if (victim->fighting)
		stop_fighting(victim);
	    set_fighting(victim, ch);
	}
	AddHated(victim, ch);
    }
    
    WAIT_STATE(ch, PULSE_VIOLENCE);
}
  
void do_throw(struct char_data *ch, char *argument, int cmd)
{
  struct obj_data *obj;
  char arg1[MAX_INPUT_LENGTH],arg2[MAX_INPUT_LENGTH];
  int rng, dr;
  struct char_data *targ;

  if (!can_do(ch, SKILL_THROW, FALSE))
    return;

  half_chop(argument, arg1, arg2);
  if ((!*arg1)||(!*arg2)) {
    send_to_char("Throw what at whom?\n\r", ch);
    return;
  }

  if(!(obj=get_obj_in_list_vis(ch, arg1, ch->carrying))) {
    send_to_char("You can't throw what you don't have.\n\r", ch);
    return;
  }

  if(!(targ=get_char_linear(ch, arg2, &rng, &dr))) {
    send_to_char("There's nobody around by that name.\n\r", ch);
    return;
  }

  if(rng!=1) {
    send_to_char("You can only throw into adjacent rooms.\n\r", ch);
    return;
  }

  if(!IS_SET(obj->wear_flags,ITEM_THROW)) {
    send_to_char("You can't throw that.\n\r",ch);
    return;
  }

  if(check_peaceful(targ,"")) {
    send_to_char("You can't throw into a peaceful room.\n\r", ch);
    return;
  }

  obj_from_char(obj);
  if (number(1,101) < ch->skills[SKILL_THROW].learned) {
    act("You throw $p!",FALSE,ch,obj,0,TO_CHAR);
    act("$n throws $p!",TRUE,ch,obj,0,TO_ROOM);
    throw_weapon(obj,dr,targ,ch, SKILL_THROW);
  } else {
    act("You try to throw $p but clumsily drop it.",FALSE,ch,obj,0,TO_CHAR);
    act("$n tries to throw $p but clumsily drops it.",TRUE,ch,obj,0,TO_ROOM);
    obj_to_room(obj, ch->in_room);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_THROW, 0);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_pick(struct char_data *ch, char *argument, int cmd)
{
  byte percent;
  int door;
  char type[MAX_INPUT_LENGTH], dir[MAX_INPUT_LENGTH];
  struct room_direction_data *back = 0, *exitp ;
  struct obj_data *obj;
  struct char_data *victim;
  struct room_data      *rp = real_roomp(ch->in_room);

  if (!can_do(ch, SKILL_PICK_LOCK, FALSE))
    return;

  argument_interpreter(argument, type, dir);
  percent=number(1,101); /* 101% is a complete failure */

  if (percent > ch->skills[SKILL_PICK_LOCK].learned) {
    charge_mana(ch, SKILL_PICK_LOCK, FALSE);
    send_to_char("You failed to pick the lock.\n\r", ch);
    return;
  }

  if (!*type) {
    send_to_char("Pick what?\n\r", ch);
  } else if (generic_find(argument, FIND_OBJ_INV | FIND_OBJ_ROOM,
                          ch, &victim, &obj)) {

    /* this is an object */
    if (obj->type_flag != ITEM_CONTAINER)
      send_to_char("That's not a container.\n\r", ch);
    else if (!IS_SET(obj->value[1], CONT_CLOSED))
      send_to_char("Silly - it ain't even closed!\n\r", ch);
    else if (obj->value[2] < 0)
      send_to_char("Odd - you can't seem to find a keyhole.\n\r", ch);
    else if (!IS_SET(obj->value[1], CONT_LOCKED))
      send_to_char("Oho! This thing is NOT locked!\n\r", ch);
    else if (IS_SET(obj->value[1], CONT_PICKPROOF))
      send_to_char("It resists your attempts at picking it.\n\r", ch);
    else
      {
        REMOVE_BIT(obj->value[1], CONT_LOCKED);
        send_to_char("*Click*\n\r", ch);
        act("$n fiddles with $p.", FALSE, ch, obj, 0, TO_ROOM);
      }
  } else if ((door = find_door(ch, type, dir)) >= 0) {
    exitp = EXIT(rp, door);
    if (!IS_SET(exitp->exit_info, EX_ISDOOR))
      send_to_char("That's absurd.\n\r", ch);
    else if (!IS_SET(exitp->exit_info, EX_CLOSED))
      send_to_char("You realize that the door is already open.\n\r", ch);
    else if (exitp->key < 0)
      send_to_char("You can't seem to spot any lock to pick.\n\r", ch);
    else if (!IS_SET(exitp->exit_info, EX_LOCKED))
      send_to_char("Oh.. it wasn't locked at all.\n\r", ch);
    else if (IS_SET(exitp->exit_info, EX_PICKPROOF))
      send_to_char("You seem to be unable to pick this lock.\n\r", ch);
    else {
      REMOVE_BIT(exitp->exit_info, EX_LOCKED);
      if (exitp->keyword)
        act("$n skillfully picks the lock of the $F.", 0, ch, 0,
            exitp->keyword, TO_ROOM);
      else
        act("$n picks the lock.",TRUE,ch,0,0,TO_ROOM);
      charge_mana(ch, SKILL_PICK_LOCK, TRUE);
      send_to_char("The lock quickly yields to your skills.\n\r", ch);
      /* now for unlocking the other side, too */
      rp = real_roomp(exitp->to_room);
      if (rp &&
          (back = rp->dir_option[rev_dir[door]]) &&
          back->to_room == ch->in_room )
        REMOVE_BIT(back->exit_info, EX_LOCKED);
    }
  }
}

void FailSteal(struct char_data* ch, struct char_data* victim, int percent,
               char* mVict, char* mOthers)
{
    act("Oops..", FALSE, ch,0,0,TO_CHAR);

    if(IS_PC(victim))
	SET_BIT(ch->flags, PLR_THIEF);
    
    switch(GET_POS(victim))
    {
    case POSITION_STUNNED:
        if(percent > (ch->skills[SKILL_STEAL].learned + 40))
        {
            update_pos(victim);
            if(GET_POS(victim) > POSITION_STUNNED)
                act("In your clumsiness, you arouse $N!",
                    TRUE, ch, 0, victim, TO_CHAR);
        }
        break;

    case POSITION_SLEEPING:
        if(percent > (ch->skills[SKILL_STEAL].learned + 20))
        {
            if(IS_AFFECTED(victim, SPELL_SLEEP))
                affect_from_char(victim, SPELL_SLEEP);
            GET_POS(victim) = POSITION_SITTING;
            act("In your clumsiness, you awaken $N!",
                TRUE, ch, 0, victim, TO_CHAR);
        }

        break;
    }

    act(mOthers, FALSE, ch, 0, victim, TO_NOTVICT);

    if(AWAKE(victim))
    {
        act(mVict, FALSE, ch, 0, victim, TO_VICT);

        if(IS_SET(ch->mob_act, ACT_POLYSELF))
        {
            struct char_data* o = real_character(ch);

            if(GET_NAME(o) && IS_PC(victim))
            {
                char buf[256];
                sprintf(buf,"You recognize that mobile as %s!\n\r",
                        GET_NAME(o));
                send_to_char(buf,victim);
            }
        }
        if (IS_SET(victim->mob_act, ACT_NICE_THIEF)) {
            char buf[256];
            sprintf(buf, "%s is a bloody thief.", GET_NAME(ch));
            do_shout(victim, buf, 0);
            send_to_char("Don't you ever do that again!\n\r", ch);
        } else if(IS_NPC(victim)) {
            hit(victim, ch, TYPE_UNDEFINED);
        }
    }
}

void do_steal(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    struct obj_data *obj;
    char obj_name[MAX_INPUT_LENGTH];
    char buf[240];
    int percent;
    int gold, eq_pos = -1;

    if (!can_do(ch, SKILL_STEAL, FALSE))
      return;

    argument = one_argument(argument, obj_name);

    if (!(victim=set_target(ch, argument, SKILL_STEAL)))
       return;

    if(MOUNTED(ch)) {
        send_to_char("You couldn't steal candy from a baby while mounted on this
 beast.\n\r", ch);
        return;
    }

    if (GET_MOVE(ch)<10) {
      send_to_char("You are too low on movement to try and steal.\n\r", ch);
      return;
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*2); /* they're gonna have to wait. */
 
    if ((GET_MAX_LEVEL(ch) < 5) && (IS_PC(victim))) {
        send_to_char("Due to misuse of steal, you can't steal from other players\n\r",ch);
        send_to_char("unless you are at least 5th level. \n\r", ch);
        return;
    }
 
    if ((!victim->desc) && (!IS_NPC(victim)))
        return;
 
    /* 101% is a complete failure */
    percent=number(1,101) - dex_app_skill[GET_DEX(ch)].p_pocket;
 
    if(AWAKE(victim))
        percent += GetTotLevel(victim);
 
    if (GET_MAX_LEVEL(victim)>MAX_MORT)
        percent = 101;          /* Failure */
 
    if (str_cmp(obj_name, "coins") && str_cmp(obj_name,"gold")) {

        if (!(obj = get_obj_in_list_vis(victim, obj_name, victim->carrying)))
        {
            for (eq_pos = 0; (eq_pos < MAX_WEAR); eq_pos++)
                if (victim->equipment[eq_pos] &&
                    (isname(obj_name, OBJ_NAME(victim->equipment[eq_pos]))) &&
                    CAN_SEE_OBJ(ch,victim->equipment[eq_pos])) {
                    obj = victim->equipment[eq_pos];
                    break;
                }

            if (!obj) {
                act("$E has not got that item.",FALSE,ch,0,victim,TO_CHAR);
                return;
            } else if ((GET_POS(victim) > POSITION_STUNNED)) {
                send_to_char("Steal the equipment now? Impossible!\n\r", ch);
                return;
            }
        }

        if (IS_OBJ_STAT(obj, ITEM_NODROP)) {
            send_to_char("You can't steal it, it must be CURSED!\n\r", ch);
            return;
        }

        percent += GET_OBJ_WEIGHT(obj); /* Make heavy harder */

        if(percent > ch->skills[SKILL_STEAL].learned)
        {
            FailSteal(ch, victim, percent,
                      "$n tried to steal something from you!",
                      "$n tried to steal something from $N!");
            if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_STEAL, 0);
        } else {                /* Steal the item */
            if ((IS_CARRYING_N(ch) + 1 < CAN_CARRY_N(ch)) &&
                ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) < CAN_CARRY_W(ch)))
            {
		if(OccurToObj(obj, ch, occurSteal, 0, NULL))
		    return;
                if(eq_pos > -1)
                    obj = unequip_char(victim, eq_pos);
                else
                    obj_from_char(obj);
                obj_to_char(obj, ch);
                send_to_char("Got it!\n\r", ch);
                if(eq_pos==WIELD && victim->equipment[LOADED]) {
                  obj=unequip_char(victim, LOADED);
                  obj_to_char(obj, ch);
                }
		if(NODUPLICATES)
		{
		    do_save(ch, "", 0);
		    do_save(victim, "", 0);
		}
            } else
                send_to_char("You cannot carry that much.\n\r", ch);
        }
    } else {                    /* Steal some coins */
        if(percent > ch->skills[SKILL_STEAL].learned)
        {
            FailSteal(ch, victim, percent,
                      "You discover that $n has $s hands in your wallet.",
                      "$n tries to steal gold from $N.");
            if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_STEAL, 0);
        }
        else
        {
            /* Steal some gold coins */
            gold = (int) ((GET_GOLD(victim)*number(1,10))/100);
            gold = MIN(1782, gold);
            if (gold > 0) {
                GET_GOLD(ch) += gold;
                GET_GOLD(victim) -= gold;
                sprintf(buf, "Bingo! You got %d gold coins.\n\r", gold);
                send_to_char(buf, ch);
            } else {
                send_to_char("You couldn't get any gold...\n\r", ch);
            }
        }
    }
}

void do_hide(struct char_data *ch, char *argument, int cmd)
{
  int mod;

  mod = 0;
  if (!can_do(ch, SKILL_HIDE, FALSE))
    return;

  if(MOUNTED(ch)) {
    send_to_char("You can't possibly hide while riding this beast.\n\r", ch);
    return;
  }

  CountChBits(ch, ITEM_HUM, HIDE_NOISE_LIMIT, &mod);
  if(mod >= HIDE_NOISE_LIMIT) {
    send_to_char("Are you daft? How can you possibly hide making that much noise?\n\r",ch);
    return;  
  }
  mod *= HIDE_NOISE_PENALTY;


  if (IS_AFFECTED(ch, AFF_HIDE)) {
    REMOVE_BIT(ch->affected_by, AFF_HIDE);
    act("You quietly step out the shadows.",TRUE,ch,0,0,TO_CHAR);
    act("$n quietly steps out the shadows.",TRUE,ch,0,0,TO_ROOM);
    return;
  }
        
  act("You try to conceal yourself as best as possible...",TRUE,ch,0,0,TO_CHAR);
  if (number(1,101) > (ch->skills[SKILL_HIDE].learned - mod)) {
    WAIT_STATE(ch, PULSE_VIOLENCE*2);
    return; 
  }

  SET_BIT(ch->affected_by, AFF_HIDE);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_sneak(struct char_data *ch, char *arg, int cmd)
{
  
  int mod;
 
  mod = 0;
  if (!can_do(ch, SKILL_SNEAK, FALSE))
    return;

  if(MOUNTED(ch)) {
    send_to_char("You can't possibly sneak while riding this beast?\n\r", ch);
    return;
  }

  CountChBits(ch, ITEM_HUM, SNEAK_NOISE_LIMIT, &mod);
  if(mod >= SNEAK_NOISE_LIMIT) {
    send_to_char("Attempting to move silently when you are making that much noise?\n\r", ch);
    return;
  }
  
  mod *= SNEAK_NOISE_PENALTY;
  

  if (IS_AFFECTED(ch, AFF_SNEAK)) {
    REMOVE_BIT(ch->affected_by, AFF_SNEAK);
    act("Your nerves calm a bit as you stop sneaking about.",TRUE,ch,0,0,TO_CHAR);
    return;
  }

  act("You try to move as silently as possible...",TRUE,ch,0,0,TO_CHAR);
  if (number(1,101) > (ch->skills[SKILL_SNEAK].learned - mod)) {
    WAIT_STATE(ch, PULSE_VIOLENCE*2);
    return;
   } 

  SET_BIT(ch->affected_by, AFF_SNEAK);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

int search_object(struct char_data* ch, struct obj_data* obj, int chance);
void search_room(struct char_data* ch, int chance);
int search_exit(struct char_data* ch, struct room_data* rp,
                int dir, int chance);

void do_search(struct char_data *ch, char *arg, int cmd)
{
    char                item[MAX_INPUT_LENGTH];
    struct obj_data*    obj;
    struct room_data*   rp;
    int                 chance;
    int                 dir;

    if (!can_do(ch, SKILL_SEARCH, FALSE))
      return;

    only_argument(arg, item);

    if(IS_IMMORTAL(ch))
        chance = 200;
    else
    {
        chance = ((50 + GET_MAX_LEVEL(ch)) *
                  ch->skills[SKILL_SEARCH].learned / 100);
        chance += dex_app_skill[GET_DEX(ch)].traps;
    }

    if(!*item)
        search_room(ch, chance);
    else if((dir = search_block(item, dirs, 0)) >= 0)
    {
        if((rp = real_roomp(ch->in_room)) == NULL)
            send_to_char("Where are you anyway?\n\r", ch);
        else if(!search_exit(ch, rp, dir, chance))
            send_to_char("You find nothing.\n\r", ch);
    }
    else if((obj = get_obj_vis(ch, item)) == NULL)
        send_to_char("You can't find it!\n\r", ch);
    else if(!search_object(ch, obj, chance))
        send_to_char("It appears to be safe!\n\r", ch);

    charge_mana(ch, SKILL_SEARCH, TRUE);

    WAIT_STATE(ch, 2 * PULSE_VIOLENCE);
}

int search_object(struct char_data* ch, struct obj_data* obj, int chance)
{
    if(!CAN_SEE_OBJ(ch, obj))
        return 0;

    if((obj->type_flag == ITEM_TRAP) &&
       (number(1, 100) < chance))
    {
        act("$p is trapped!", TRUE, ch, obj, NULL, TO_CHAR);
        return 1;
    } else if((obj->type_flag == ITEM_TRAP) && (number(1, 100) >= chance))
        if(IS_PC(ch))
        LearnFromMistake(ch, SKILL_SEARCH, 1);
  
    return 0;
}

void search_room(struct char_data* ch, int chance)
{
    struct room_data*   rp;
    struct obj_data*    obj;
    int                 dir;
    int                 found = 0;

    if((rp = real_roomp(ch->in_room)) == NULL)
    {
        send_to_char("Where are you anyway?\n\r", ch);
        return;
    }

    if((rp->tele_targ > 0) &&
       (rp->tele_time > 0) &&
       (number(1, 100) < chance))
        send_to_char("This room appears to have shifting panels!\n\r", ch);

    chance = chance / 2;        /* reduce chance if not search a specific */

    for(dir = 0 ; dir < 6 ; ++dir)
        if(search_exit(ch, rp, dir, chance))
            found++;

    for(obj = rp->contents ; obj ; obj = obj->next_content)
        if(search_object(ch, obj, chance))
            found++;

    if(!found)
        send_to_char("You find nothing!\n\r", ch);
}

int search_exit(struct char_data* ch, struct room_data* rp,
                int dir, int chance)
{
    char                        buf[256];
    int                         found = 0;
    struct room_direction_data* exit;

    if((exit = rp->dir_option[dir]) != NULL)
    {
        struct room_data*       dest;
        int                     seen = 1;

        /* is the exit secret? */
        if(IS_SET(exit->exit_info, EX_SECRET))
        {
            seen = number(1,100) < chance;
	    if(seen)
            {
                sprintf(buf, "You find a secret exit to the %s.\n\r",
                        dirs[dir]);
                send_to_char(buf, ch);
                found++;
            }
        }

        /* what's on the other side? */
        if(seen && !(exit->exit_info & EX_CLOSED))
        {
            if((dest = real_roomp(exit->to_room)) == NULL)
                send_to_char("It leads to the void!\n\r", ch);
            else if((dest->room_flags & DEATH) &&
                    (number(1, 100) < chance))
            {
                sprintf(buf, "You find a fatal trap to the %s.\n\r",
                        dirs[dir]);
                send_to_char(buf, ch);
                found++;
            }
            else if((dest->tele_targ > 0) &&
                    (dest->tele_time > 0) &&
                    (number(1, 100) < chance))
            {
                sprintf(buf, "You find a shifting mechanism near the %s.\n\r",
                        dirs[dir]);
                send_to_char(buf, ch);
                found++;
            }
        }
    }

    return found;
}

/*** druid skills ***/

void do_brew (struct char_data *ch, char *argument, int cmd)
{
  static struct brew_stuff
  {
    char *name;
    int index;
    int reagent;
    int level;
    char* desc;
  } brews[] = 
  {
      { "light",	0,	8718,	1,	"cure light" },
      { "serious",	2,	8719,	10,	"cure serious" },
      { "critic",	1,	8727,	20,	"cure critic" },
      { "heal",	3,	8729,	30,	"heal" },
      { "poison",	4,	8730,	9,	"remove poison" },
      { "blind",	5,	8721,	4,	"cure blindness" },
      { "strength",	6,	8722,	18,	"strength" },
      { "refresh",	7,	8724,	19,	"refresh" },
      { 0,		0,	0,	0,      0 }
  };
  int compnum;
  struct obj_data *obj, *reagent;
  char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
  struct brew_stuff* ptr;

  if (!can_do(ch, SKILL_BREW, FALSE))
    return;

  only_argument(argument,name);

  if(is_abbrev(name, "help")) {
    send_to_char("The following brews are available at listed levels:\n\r",ch);
    for(ptr = brews ; ptr->name ; ptr++) {
      sprintf(buf, "%2d %8s  %s\r\n", ptr->level, ptr->name, ptr->desc);
      send_to_char(buf, ch);
    }
    return;
  }

  for(ptr=brews ; ptr->name ; ptr++) {
    if(is_abbrev(name, ptr->name))
      break;
  }
  
  if(!ptr->name) {
    send_to_char("Have you been drinking your messed up brews?\n\r",ch);
    send_to_char("Try typing \"brew help\" to get a listing.\n\r",ch);
    return;
  }

  if(ch->level[DRUID_LEVEL_IND] < ptr->level) {
    send_to_char("You can't make that potion yet.\n\r", ch);
    return;
  }
  
  compnum=real_object(ptr->reagent);
  reagent=get_obj_in_list_num(compnum,ch->carrying);
  if (!reagent) {
    send_to_char("You don't seem to have the right reagent to brew this potion.\n\r",ch);
    return;
  }

  obj_from_char(reagent);
  extract_obj(reagent);
 
  if (number(1,101)>ch->skills[SKILL_BREW].learned && !IS_IMMORTAL(ch)) {
    charge_mana(ch, SKILL_BREW, FALSE);
    send_to_char("Oops... you really messed it up this time.\n\r",ch);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_BREW, 0);
    if (number(1,10)==1) {
      send_to_char("In fact, it blows up right in your face!\n\r",ch);
      act("$n brews a volatile potion which blows up!",TRUE,ch,0,0,TO_ROOM);
      damage(ch, ch, dice(1, GET_MAX_LEVEL(ch)), SKILL_BREW, NULL);
      if(ch->position>POSITION_STUNNED)
	ch->position=POSITION_STUNNED;
        update_pos(ch);
    }
    WAIT_STATE(ch,PULSE_VIOLENCE*2);
  }

  charge_mana(ch, SKILL_BREW, TRUE);
  if(!(obj=make_object(ptr->index + BREW_INDEX, VIRTUAL))) {
    send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
    sprintf(buf, "screwup in brew, potion #%d", ptr->index);
    log(buf);
    return;
  }

  obj->value[0]=GET_MAX_LEVEL(ch);    
  obj_to_char(obj,ch);
  act("$n mixes some reagents together and brews $p!",TRUE,ch,obj,0,TO_ROOM);
  act("You mix some reagents together and brew $p!\n\r",FALSE,ch,obj,0,TO_CHAR);

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_tan (struct char_data *ch, char *argument, int cmd) 
{
  struct obj_data *obj, *corpse;
  char name[MAX_INPUT_LENGTH];
  char buffer[MAX_STRING_LENGTH];
  char buffer2[MAX_STRING_LENGTH];
  int level;
  int item=-1;
  int count=0;
 
  bool type_found=FALSE; 
  bool char_corpse=FALSE;
  bool room_corpse=FALSE;
  
  const char *tan_types[]={
    "leggings",
    "sleeves",
    "helm",
    "gauntlets",
    "boots",
    "hauberk",
    "shield",
    "whip",
    "\n"
  };

  if (!can_do(ch, SKILL_TAN, FALSE))
    return;

  only_argument(argument,name);
  if (!name) {
    send_to_char("Tan what?\n\r",ch);
    return;
  }
  
  while (!type_found && (count<8)) {
    if (!strcmp(name,tan_types[count])) {
      type_found=TRUE;
      item=count;
    } else
      count++;
  }
  
  if (item==-1) {
    send_to_char("The following are your choices:\n\r",ch);
    send_to_char("leggings, sleeves, helm, gauntlets, boots, hauberk, shield, or whip\n\r",ch);
    return;
  }
  
  /*search room*/
  corpse=get_obj_in_list_vis(ch,"corpse",(real_roomp(ch->in_room)->contents));
  if (corpse)
    room_corpse=TRUE;
  else {
    /* search char */
    corpse=get_obj_in_list_vis(ch,"corpse",ch->carrying);
    if (!corpse) {
      send_to_char("You need a corpse to tan hides, bub.\n\r",ch);
      return;
    }
    char_corpse=TRUE;
  }
  
  sprintf(buffer ,"%s made out of %s hide",tan_types[item],
	  OBJ_SHORT(corpse)+14);
  sprintf(buffer2,"A %s made of %s hide is lying on the ground.",
	  tan_types[item],OBJ_SHORT(corpse)+14);
  
  ObjFromCorpse(corpse);	/* loot the corpse 920306 - DWB */
  
  if (number(1,101) > ch->skills[SKILL_TAN].learned) {
    charge_mana(ch, SKILL_TAN, FALSE);
    LearnFromMistake(ch, SKILL_TAN, 0);
    send_to_char("You botch the effort miserably.\n\r",ch);
  } else {
    charge_mana(ch, SKILL_TAN, TRUE);
    level = GET_MAX_LEVEL(ch) / 5 + dice(1,4) + 1;
  
    item+=6641;
    obj=make_object(item,VIRTUAL);
    if(!obj) {
	send_to_char("Error occurred in tan.\n", ch);
	return;
    }
    obj->cost_per_day = level*100;
    if (item<6648) {
	obj->value[0]=level;
	obj->value[1]=level;
    } else if (item==6648) {
        obj->value[1]=3;
        obj->value[2]=MIN(( (int) (level/2)-2),4);
    }
  
    ss_free(obj->short_description);
    obj->short_description=ss_make(buffer);
    ss_free(obj->action_description);
    obj->action_description=ss_make(buffer);
    ss_free(obj->description);
    obj->description=ss_make(buffer2);
  
    obj_to_char(obj,ch);
    act("$n carefully crafts $p out of flesh.", TRUE, ch, obj, 0, TO_ROOM);
    act("You ply your trade, and the result is $p.", TRUE, ch, obj, 0, TO_CHAR);
  }
  if(!IS_IMMORTAL(ch))
    WAIT_STATE(ch,PULSE_VIOLENCE*4);
}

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

    if (IsImmune(victim, IMM_PSIONIC)) {
	send_to_char("Your pathetic psionic skills cannot match their defenses.\n\r", ch);
	return;
    }

    if(!CountFollowers(ch))
	return;
 
    if(NewSkillSave(ch, victim, SKILL_HYPNOSIS, 0, IMM_CHARM))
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
		SetVictFighting(ch, victim);
	} else {
	    act("You fail to hypnotize $N.",FALSE,ch,0,victim,TO_CHAR);
	    act("$n attempts to hypnotize you.",TRUE,ch,0,victim,TO_VICT);
	    act("$n fails to hypnotize $N.",TRUE,ch,0,victim,TO_ROOM);
	}
	LearnFromMistake(ch, SKILL_HYPNOSIS, 0);
    } else {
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
    GET_HIT(ch) -= hit_points;
    LearnFromMistake(ch, SKILL_CANIBALIZE, 0);
  }
  else
  {
    send_to_char ("You successfully convert your stamina to Mental power.\n\r",ch);
    GET_HIT(ch) -= hit_points;
    GET_MANA(ch) += mana_points;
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

  if(!CountFollowers(ch))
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
    killer->level[WARRIOR_LEVEL_IND] = MIN (GET_MAX_LEVEL(ch), MAX_MORT);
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

  dam=dice(2, GET_MAX_LEVEL(ch)+GET_MAX_LEVEL(target));
  if (IsImmune(target, IMM_PSIONIC) || ch->skills[SKILL_DRAIN_MANA].learned<dice(1,101))
    dam=0;
  else if (IsResist(target, IMM_PSIONIC))
    dam /=2;

  mana_before=GET_MANA(target);
  GET_MANA(target)=MAX(0, GET_MANA(target)-dam);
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
    GET_MANA(ch)=MIN(GET_MANA(ch)+(mana_diff/2), GET_MAX_MANA(ch));
  }

  if (!target->fighting)
    set_fighting(target, ch);

  WAIT_STATE(ch, 6);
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

void do_gateway(struct char_data *ch, char *argument, int cmd)
{
  char tar_name[MAX_INPUT_LENGTH];
  struct char_data *target, *gate1, *gate2 = 0;
  int skill;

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
  GET_EXP(gate1)=GET_EXP(gate2)=skill; /* yes, it's a kludge - but act_ptr is already being */
  gate1->act_ptr=gate2->act_ptr=0; /* used to time collapse of the gate */
  gate1->other_gate=gate2;
  gate2->other_gate=gate1;
  char_to_room(gate1, ch->in_room);
  char_to_room(gate2, target->in_room);

  act("Your entire body begins to shake!",FALSE,ch,0,0,TO_CHAR);
  act("$n's entire body suddenly begins to shake!",TRUE,ch,0,0,TO_ROOM);
  act("In a blinding flash of light a dimensional gateway appears!",FALSE,gate1,0,0,TO_ROOM);
  act("In a blinding flash of light a dimensional gateway appears!",FALSE,gate2,0,0,TO_ROOM);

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
    if(!victim->fighting)
      set_fighting(victim, ch);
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

  WAIT_STATE(ch, 6);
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

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

/*** ranger skills ***/ 
 
void do_hunt (struct char_data *ch, char *argument, int command)
{
  char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
  int dist;
 
  if(NOTRACK)
  {
      send_to_char("Sorry, tracking is disabled. Try again after reboot.\n\r",
		   ch);
      return;
  }

  if (!can_do(ch, SKILL_HUNT, FALSE))
    return;

  only_argument(argument, name);
  if(!get_char(name)) {
    send_to_char("You are unable to find traces of one.\n\r", ch);
    return;
  }
 
  if (!IS_LIGHT(ch->in_room) && !IS_AFFECTED(ch, AFF_TRUE_SIGHT) && !IS_AFFECTED(ch, AFF_GREAT_SIGHT))
  {
      path_kill(ch->hunt_info);
      ch->hunt_info = NULL;
      send_to_char("It's too dark in here to track...\n\r",ch);
      return;
  }

  if(number(1,101) > ch->skills[SKILL_HUNT].learned && IS_PC(ch)) {
    send_to_char("You are unable to find traces of one.\n\r",ch);
  }

  if (GET_MAX_LEVEL(ch) >= IMMORTAL)
    dist = MAX_ROOMS;
  else
  {
      dist = ch->level[RANGER_LEVEL_IND]*15;
 
      switch(GET_RACE(ch))
      {
      case RACE_HALFELF:
	  dist = dist * 3 / 2;
	  break;
      case RACE_ELF:
	  dist *= 2;		/* even better */
	  break;
      case RACE_UNDERWORLD:
	  dist = MAX_ROOMS;	/* as good as can be */
	  break;
      default:
	  break;
      }
  } 

  if(OUTSIDE(ch) && weather_info.sky >=SKY_RAINING && IS_PC(ch)) {
    switch(weather_info.sky) {
      case SKY_RAINING:
        dist /= 5;
        break;
      case SKY_LIGHTNING:
        dist /= 10;
        break;
      default:
        break;
      }
      send_to_char("The horrible weather blurs the marks on the ground.\n\r", ch);
   } 

  ch->hunt_info =
      path_to_name(ch->in_room, name, dist, HUNT_THRU_DOORS | HUNT_GLOBAL);
  
  WAIT_STATE(ch, PULSE_VIOLENCE*1);

  if (ch->hunt_info && IS_AFFECTED(ch->hunt_info->victim, AFF_SNEAK) &&
     !IS_IMMORTAL(ch))
  {
      path_kill (ch->hunt_info);
      ch->hunt_info = NULL;
  }
 
  if(!ch->hunt_info)
  {
    send_to_char("You are unable to find traces of one.\n\r", ch);
  }
  else
  {
      sprintf(buf, "You see traces of your quarry to the %s\n\r",
	      dirs[path_dir(ch->in_room, ch->hunt_info)]);
      send_to_char(buf,ch);
  }
}
 
void do_thrust (struct char_data *ch, char *argument, int command)
{
    struct char_data *target;
    int dam,w_type;
    struct obj_data *wielded;

    if (!can_do(ch, SKILL_THRUST, FALSE))
	return;

    if (!(target=set_target(ch, argument, SKILL_THRUST)))
	return;

    if(ch->in_room != target->in_room)
    {
	send_to_char("They aren't here any more.\n\r", ch);
	return;
    }
  
    if(NewSkillSave(ch, target, 0, SKILL_THRUST, 0))
    {
	send_to_char ("You've botched the thrust, watch out!\n\r",ch);
	act ("$n takes a wild lunge at $N but falls on $s face!",TRUE,ch,0,target,TO_NOTVICT);
	act ("$n lunges at you but falls on $s face!",TRUE,ch,0,target,TO_VICT);
	GET_POS(ch)=POSITION_SITTING;
	if (GET_POS(target)>POSITION_SLEEPING) {
	    act ("$n returns the attack!",TRUE,target,0,ch,TO_ROOM);
	    w_type = GetWeaponType (target,&wielded);
	    dam = GetWeaponDam (target,ch,wielded,w_type);
	    damage(target, ch, dam, w_type, wielded);
	}
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_THRUST, 0);
    }
    else
    {
	act ("You take a wild lunge at $N!",TRUE,ch,0,target,TO_CHAR);
	act ("$n takes a wild lunge at $N!",TRUE,ch,0,target,TO_ROOM);
	act ("$n lunges at you!",TRUE,ch,0,target,TO_VICT);
	w_type = GetWeaponType (ch,&wielded);
	dam = GetWeaponDam (ch,target,wielded,w_type) *2;
	if (SkillSave (RANGER_LEVEL_IND,ch,target))
	    dam /= 2; 
	damage(ch, target, dam, w_type, wielded);
    }
   
    WAIT_STATE (ch, 5);
}
 
void do_ration(struct char_data *ch, char *argument, int cmd)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  char buffer[MAX_STRING_LENGTH];
  struct obj_data *corpse;
  struct obj_data *food;
  int i;

  if (!can_do(ch, SKILL_RATION, FALSE))
    return;
  
  half_chop(argument,arg1,arg2);
  corpse=get_obj_in_list_vis(ch,arg1,(real_roomp(ch->in_room)->contents));
  if(!corpse)
  {
    send_to_char("That's not here.\n\r",ch);
    return;
  }
  if (!IS_CORPSE(corpse))
  {
    send_to_char("You can't carve that!\n\r",ch);
    return;
  }
  if(corpse->weight<70)
  {
    send_to_char("There is no good meat left on it.\n\r",ch);
    return;
  }
  
  if (ch->skills[SKILL_RATION].learned < dice(1,101)) {
    send_to_char ("You can't seem to locate the choicest parts of the corpse.\n\r",ch);
    charge_mana(ch, SKILL_RATION, FALSE);
    LearnFromMistake(ch, SKILL_RATION, 0);
  } else {
    charge_mana(ch, SKILL_RATION, TRUE);
    act("$n carves up the $p and creates a healthy ration.",FALSE,ch,corpse,0,TO_ROOM);
    send_to_char("You carve up a fat ration.\n\r",ch);
    if(!(food=make_object(544,1))) {
	send_to_char("Sorry, I can't create a ration\n\r", ch);
	return;
    }
    
    ss_free(food->name);
    food->name = ss_make("ration slice filet");
    sprintf(buffer,"a Ration%s",OBJ_SHORT(corpse)+10);
    ss_free(food->short_description);
    food->short_description=ss_make(buffer);
    ss_free(food->action_description);
    food->action_description=ss_make(buffer);
    sprintf(arg2,"A %s is lying on the ground.",buffer);
    ss_free(food->description);
    food->description=ss_make(arg2);
    corpse->weight=corpse->weight-50;
    i=number(1,12);
    if(i==6)
      food->value[3]=1;
  
    obj_to_room(food,ch->in_room);
  }
 
  WAIT_STATE(ch,PULSE_VIOLENCE);
}  
 
void do_fire(struct char_data *ch, char *argument, int cmd)
{
  struct obj_data *weapon, *missile;
  char arg[MAX_INPUT_LENGTH];
  int rng, dr;
  struct char_data *targ;

  if (!can_do(ch, SKILL_ARCHERY, FALSE))
    return;

  only_argument(argument, arg);
  if (!*arg) {
    send_to_char("Fire at whom?\n\r", ch);
    return;
  }

  weapon=ch->equipment[WIELD];
  if (!weapon || weapon->type_flag!=ITEM_FIREWEAPON) {
    send_to_char("You must be using a projectile weapon to fire.\n\r",ch);
    return;
  }

  if (!ch->equipment[LOADED]) {
    act("$p is not loaded.",TRUE,ch,weapon,0,TO_CHAR);
    return;
  }

  if(!(targ=get_char_linear(ch, arg, &rng, &dr))) {
    send_to_char("There's nobody around by that name.\n\r", ch);
    return;
  }

  if(rng==0) {
    send_to_char("You can only fire at distant targets.\n\r", ch);
    return;
  }

  if(check_peaceful(targ,"")) {
    send_to_char("You can't fire into a peaceful room.\n\r", ch);
    return;
  }

  missile=unequip_char(ch, LOADED);

  if (number(1,101) < ch->skills[SKILL_ARCHERY].learned) {
    act("You fire $p!",FALSE,ch,weapon,0,TO_CHAR);
    act("$n fires $p!",TRUE,ch,weapon,0,TO_ROOM);
    throw_weapon(missile,dr,targ,ch, SKILL_ARCHERY);
  } else {
    act("You try to fire but clumsily drop $p.",FALSE,ch,missile,0,TO_CHAR);
    act("$n tries to fire but clumsily drops $p.",TRUE,ch,missile,0,TO_ROOM);
    obj_to_room(missile, ch->in_room);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_ARCHERY, 0);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}

int stun_event(AffectTimer* timer, int now)
{
    struct affected_type* aff = timer->affect;
    struct char_data *t;
    struct char_data*	caster = FindChar(aff->caster);
    
    if(!aff->caster || TRUE || /* always recover for now */
       NewSkillSave(caster, aff->holder, aff->type,
		    aff->save_bonus, IMM_HOLD))
    {
	struct char_data* opp;
	
	send_to_char("You shake off your inaction.\n\r", aff->holder);
	act("$n shakes $s head and looks around furiously.",
	    TRUE, aff->holder, NULL, NULL, TO_ROOM);

        t = aff->holder;

        if ((opp = FindAnAttacker(aff->holder)) != 0)
            set_fighting(aff->holder, opp);

        affect_remove(aff->holder, aff);

	update_pos(t);
    }
    else
    {
      aff->save_bonus++;
      event_queue_pulse(aff->timer,
			next_pulse(PULSE_VIOLENCE),
			(event_func) stun_event,
			NULL);
    }

    return 0;
}

void stun_opponent(struct char_data* ch,
		   struct char_data* victim,
		   int skill,
		   int bonus)
{
    struct affected_type *af;

    /* if already paralyzed, ignore all this */
    if(IS_SET(victim->affected_by, AFF_PARALYSIS))
    {
	/* slapping around at this point only wakes him up... */
	for(af = victim->affected ; af ; af = af->next)
	{
	    if(af->bitvector & AFF_PARALYSIS)
		af->duration--;
	}
	return;
    }
    
    /* create and initialize the affect */
    af = MakeAffect(ch, victim, SPELL_TYPE_SPELL,
		    skill, APPLY_NONE, 0, AFF_PARALYSIS,
		    0, 0, FALSE, FALSE, FALSE,
		    NULL, (event_func) stun_event);
}

void do_camouflage(struct char_data *ch, char *argument, int cmd)
{
  
  int hmod, gmod;
  
  hmod = 0;
  gmod = 0;
  if (!argument || affected_by_spell(ch, SKILL_CAMOUFLAGE)) {
    send_to_char("You remove your camouflage and step into view.\n\r", ch);
    act("Suddenly, a plant falls to the ground and $n appears!",
	TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_CAMOUFLAGE);
    return;
  }

  if (!wilderness(ch)) {
      send_to_char ("With what foliage in what wilderness do you intend to blend into?\n\r",ch);
      return;
  }
  
  if(MOUNTED(ch)) {
    send_to_char("Your mount is too big for you to camouflage.\n\r", ch);
    return;
  }

  if (!can_do(ch, SKILL_CAMOUFLAGE, FALSE))
    return;

  CountChBits(ch, ITEM_HUM, CAMO_NOISE_LIMIT, &hmod);
  if(hmod >= CAMO_NOISE_LIMIT) {
    send_to_char("You are making so much noise that you dont think you can camouflage yourself.\n\r", ch);
    return;
  }
  
  CountChBits(ch, ITEM_GLOW, CAMO_GLOW_LIMIT, &gmod);
  if(gmod >= CAMO_GLOW_LIMIT) {
    send_to_char("You are giving off so much light that you dont think you can camouflage yourself.\n\r", ch);
    return;
  }
  
  hmod *=CAMO_NOISE_PENALTY;
  gmod *=CAMO_GLOW_PENALTY;

  act("$n suddenly disappears into the wilderness in an attempt to camouflage themselves.",TRUE,ch,0,0,TO_ROOM);
  send_to_char("You step off the beaten path and attempt to camouflage yourself...",ch);
  charge_mana(ch, SKILL_CAMOUFLAGE, TRUE);
  
  if (number(1,101) > (ch->skills[SKILL_CAMOUFLAGE].learned - gmod - hmod)) {
    LearnFromMistake(ch, SKILL_CAMOUFLAGE, 1); 
    return;
  }

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
	     SKILL_CAMOUFLAGE, 0, APPLY_NONE, AFF_HIDE,
	     0, 4, FALSE, FALSE, FALSE, do_camouflage, NULL);

}

void do_craft(struct char_data *ch, char *arg, int cmd)
{
  char buf[40];

  one_argument(arg,buf);

  if(!buf) {
    send_to_char("What craft? Have you been neglecting your thorazine lately?\n\r",ch);
    return;
  }

  if (!str_cmp(buf, "arrow")) 
    do_fletchery(ch,arg,cmd);
  else if (!str_cmp(buf, "bow"))
    do_bowyery(ch,arg,cmd);
  else {
    send_to_char("Cmon chief, select between: arrow & bow.\n\r",ch);
    return;
  }

}   

void do_fletchery(struct char_data *ch, char *argument, int command)
{

  struct obj_data *obj, *temp;
  int item =-1;

  if (!can_do(ch, SKILL_FLETCHERY, FALSE))
    return;

  if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) {
    send_to_char("Yeah, and while your at it go play a nice merc MUD...try a forest dope.\n\r", ch);
    return;
  }

  if(MOUNTED(ch)) {
    send_to_char("You don't want to try that while mounted...it would play havoc with the construction of a long, straight shaft.\n\r", ch);
    return;
  }

  /* Let's force the people to have "components" for the arrow */
  if (!ch->equipment[HOLD]) {
    send_to_char("You need to hold some feathers to make arrows.",ch);
    return;
  }
  
  temp = unequip_char(ch, HOLD);
  if (temp) {
    obj_to_char(temp, ch);
    if (ObjVnum(temp) != 6658) {
      send_to_char("Feathers usually work best...try holding feathers so you can use them.", ch);
      return;
    }
    obj_from_char(temp);
    extract_obj(temp);
  } else {
    log("Serious screwup in do_fletchery");
    return;
  }

  /* Stage one: finding and crafting the shaft */
  charge_mana(ch, SKILL_FLETCHERY, TRUE);
  send_to_char("You look around, trying to find something sturdy with which to make arrows.\n\r",ch);
  act("$n begins looking carefully at the surrounding trees, searching for something.",TRUE,ch,0,0,TO_ROOM);
  if(number(1,101) > ch->skills[SKILL_FLETCHERY].learned) {
    send_to_char("You can't seem to find anything sturdy enough to construct the shaft.\n\r",ch);
    act("$n grunts and places $s hands on $s hips in exasperation.",TRUE,ch,0,0,TO_ROOM);
    LearnFromMistake(ch, SKILL_FLETCHERY, 0);
    return;
  } else {
    send_to_char("You find an acceptable branch and begin crafting your arrow.\n\r",ch);
    act("$n picks a long, slender branch off the ground and begins crafting $s arrow.",TRUE,ch,0,0,TO_ROOM);
   }    
    /* Stage two: finishing off the arrow */
    charge_mana(ch, SKILL_FLETCHERY, TRUE);
    send_to_char("You try to attach the fletching to the shaft...",ch);
    act("$n begins binding the fletching to the shaft...",TRUE,ch,0,0,TO_ROOM);
    if(number(1,101) > ch->skills[SKILL_FLETCHERY].learned) {
      send_to_char("and end up breaking it instead.\n\r",ch);
      act("$n fumbles, breaking the shaft, and throws the broken stick to the ground.",TRUE,ch,0,0,TO_ROOM);
      LearnFromMistake(ch,SKILL_FLETCHERY,1);
      return;
    } else {
      send_to_char("and do a jolly good job of it.\n\r",ch);
      act("$n smoothes the feathers lightly and inspects $s newly made arrow.",TRUE,ch,0,0,TO_ROOM);
    }

    item = 6659;
    obj = make_object(item, VIRTUAL);
    if(!obj) {
      log("Serious screwup in do_fletchery");
      return; 
    }

    obj->cost_per_day = GET_MAX_LEVEL(ch);
    obj->cost = GET_MAX_LEVEL(ch);
    obj->value[0] = (70 - (GET_MAX_LEVEL(ch)*(ch->skills[SKILL_FLETCHERY].learned/100)));
    obj->value[1] = 3 + ((GET_MAX_LEVEL(ch)/10) * (ch->skills[SKILL_FLETCHERY].learned/100));
    obj->value[2] = obj->value[1];
    obj->value[3] = 1;
    if(number(1,3) == 1) {
      obj->value[1] -=number(1,2);
      obj->value[2] -=number(1,2);
      send_to_char("Suddenly you notice that the arrow is slightly warped.\n\r",ch);
      act("$n growls in anger as they seem to notice something about the arrow.",TRUE,ch,0,0,TO_ROOM);
    }

  obj_to_char(obj, ch);
  WAIT_STATE(ch, PULSE_VIOLENCE*3);
}

void do_bowyery(struct char_data *ch, char *argument, int command)
{
  struct obj_data *obj;
  int item =-1;
  int num =0;

  if (!can_do(ch, SKILL_BOWYERY, FALSE))
    return;

  if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) {
    send_to_char("What are you going to do, make a bow out of stone?\n\r", ch);
    return;
  }

  if (MOUNTED(ch)) {
    send_to_char("Boy, that would be some bow you would make bouncing around on that beast.\n\r",ch);
    return;
  }

  /* Let's break this up into stages and make them succeed a number of times
     to actually craft this bow. */
  
  /* Stage one: finding the wood */
  charge_mana(ch, SKILL_BOWYERY, TRUE);
  num += 2;
  if (number(1,101) > ch->skills[SKILL_BOWYERY].learned) {
    send_to_char("You can't seem to find any materials to craft the bow from.\n\r", ch);
    act("$n looks around at the trees and shrugs $s shoulders in confusion.",TRUE, ch, 0, 0, TO_ROOM);
    LearnFromMistake(ch, SKILL_BOWYERY, 0);
    WAIT_STATE(ch, PULSE_VIOLENCE*num);
    return;
  } else {
      send_to_char("You carefully look around and pick out an appropriate limb.\n\r", ch);
      act("$n slides $s hands lovingly over a nearby tree and carefully cuts off a long limb from its trunk.",TRUE,ch,0,0,TO_ROOM);
    }

  /* Stage two: bending and crafting the wood */
  charge_mana(ch, SKILL_BOWYERY, TRUE);
  num +=2;
  send_to_char("You begin bending the wood into the proper shape...\n\r",ch);
  act("$n carefully wets the wood with some water from $s canteen.",TRUE,ch,0,0,TO_ROOM);
  act("$n begins bending the limb into shape.",TRUE,ch,0,0,TO_ROOM);
  if (number(1,101) > ch->skills[SKILL_BOWYERY].learned) {
    send_to_char("The wood shatters into splinters!\n\r",ch);
    act("$n gasps in suprise as the limb suddenly shatters during $s effort!",TRUE,ch,0,0,TO_ROOM);
    LearnFromMistake(ch, SKILL_BOWYERY, 0);
    WAIT_STATE(ch, PULSE_VIOLENCE*num);
    return;
  } else {
      send_to_char("You slowly bend the limb into the proper shape.\n\r",ch);
      act("$n smiles broadly as they bend the supple limb into the proper shape.",TRUE,ch,0,0,TO_ROOM);
    }

  /* Stage three: stringing the bow */
  charge_mana(ch, SKILL_BOWYERY, TRUE);
  num +=2;
  send_to_char("You draw a length of catgut from your belt pouch and begin stringing the bow...\n\r", ch);
  act("$n draws a length of catgut from $s belt pouch and begins stringing the bow.",TRUE,ch,0,0,TO_ROOM);
  if (number(1,101) > ch->skills[SKILL_BOWYERY].learned) {
    send_to_char("The string snaps and the bow is ruined!\n\r",ch);
    act("The string suddenly snaps and the bow is ruined!",TRUE,ch,0,0,TO_ROOM);
    LearnFromMistake(ch, SKILL_BOWYERY, 0);
    WAIT_STATE(ch, PULSE_VIOLENCE*num);
    return;
  } else {
      send_to_char("You carefully string the bow and admire your craftsmanship!\n\r", ch);
      act("$n slowly runs $s hands over the bow, feeling its quality and shape.",TRUE,ch,0,0,TO_ROOM);
    }

  WAIT_STATE(ch, PULSE_VIOLENCE*num);
  item = 6657;
  obj = make_object(item, VIRTUAL);
  if (!obj) {
    log("Serious screwup in do_bowyery.");
    return;
  }

  obj->cost_per_day = GET_MAX_LEVEL(ch) * 100;
  obj->value[0] = GET_STR(ch);
  obj->value[1] = MIN(GET_STR(ch),(GET_MAX_LEVEL(ch) / 5) * (ch->skills[SKILL_BOWYERY].learned / 100));
  obj->value[2] = MIN(GET_STR(ch),(GET_MAX_LEVEL(ch) / 5) * (ch->skills[SKILL_BOWYERY].learned / 100));
  obj->value[3] = 1;
  obj->weight = 7 + number(1, 3);
  if (number(1,3) == 1) {
    obj->value[1] = MIN(1, (obj->value[1] - number(1,3)));
    obj->value[2] = MIN(1, (obj->value[2] - number(1,3)));
    send_to_char("You seem to notice a small knot in the wood that looks like it weakens the bow.\n\r", ch); 
    act("$n peers closely at the bow and grumbles as they seem to notice something.",TRUE,ch,0,0,TO_ROOM);
  }

  obj_to_char(obj, ch);
  
}  


void do_stun(struct char_data *ch, char *argument, int command)
{
  struct char_data *target;
  int x,num;

  if (!can_do(ch, SKILL_STUN, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_STUN)))
    return;

  if (GET_MOVE(ch) < 20)
  {
    send_to_char ("You're too exhausted to attempt stunning anyone.\n\r",ch);
    return;
  }

  GET_MOVE(ch) -= 20;

  num = 13;
  num -= GET_STR(target) - GET_STR(ch);

  if(GET_RACE(ch) == RACE_HALFORC)
    num += 2;    
  if(IsUndead(target))
    num = 1;
  if(IsOoze(target))
    num -= 5;
  num = MAX(1, num);

  if(NewSkillSave(ch, target, SKILL_STUN, GET_MAX_LEVEL(ch)/num, IMM_HOLD))    
  {
    act("You fail to stun $N.",
	TRUE,ch,0,target,TO_CHAR);
    act("$n tries to stun $N!",TRUE,ch,0,target,TO_ROOM);
    if(IS_PC(target))
      act ("$n tries to stun you!",TRUE,ch,0,target,TO_VICT);
    LearnFromMistake(ch, SKILL_STUN, 0);
  } else {
    x = number (1,3);

    if (!ch->equipment[WIELD])
    {
       act("You drive your fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_CHAR);
       act("$n drives $s fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_ROOM);
       act("$n smashes your face in with a wicked blow to the head, stunning you!",TRUE,ch,0,target,TO_VICT);
    }
    else if ( (ch->equipment[WIELD]->value[3]==11) ||
              (ch->equipment[WIELD]->value[3]==1)  ||
              (ch->equipment[WIELD]->value[3]==10)  )
    {
      switch (x)
      {
        case 1:
          act("You lunge forward and stun $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_CHAR);
          act("$n lunges forward and stuns $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_ROOM);
          act("$n lunges forward and stuns you by stabbing you in the eye!",TRUE,ch,0,target,TO_VICT);
          if(number(1, 2) == 1) {
            SET_BIT(target->affected_by, AFF_BLIND);
            act("$N was blinded by your strike!",TRUE,ch,0,target,TO_CHAR);
            act("$N suddenly grabs $S now bleeding eye!",TRUE,ch,0,target,TO_ROOM);
            do_action(target,"",32);
          }
          break;
        case 2:
          act("With a lightning fast strike, you stun $N with a stab to their groin!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly lashes out at $N's groin and stuns $M with a wicked strike!",TRUE,ch,0,target,TO_ROOM);
          act("Suddenly your mind is filled with pain as $n delivers a wicked strike to your groin!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",32);
          break;
        default:
          act("You deliver a nasty strike to $N's torso, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n delivers a wicked strike to $N's torso, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("Your mind is filled with pain as $n delivers you a wicked strike!",TRUE,ch,0,target,TO_VICT);
          break;
      }
    }
    else if ( (ch->equipment[WIELD]->value[3]==2) ||
              (ch->equipment[WIELD]->value[3]==3) ||
              (ch->equipment[WIELD]->value[3]==5) ||
              (ch->equipment[WIELD]->value[3]==8) ||
              (ch->equipment[WIELD]->value[3]==9) )
    {
      switch (x)
      {
        case 1:
          act("You smash $N with the flat of your weapon, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n smashes $N with the flat of their weapon, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("$n smashes you with the flat of their weapon, stunning you!",TRUE,ch,0,target,TO_VICT);
          break;
        case 2:
          
          act("$N is stunned by your wicked slash to $S face!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly delivers a wicked slash to $N face!",TRUE,ch,0,target,TO_ROOM);
          act("Your mind is filled with pain as $n delivers a wicked slash to your face!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",32);
          break;
        default:
          act("$N writhes in pain as $n stuns them with a slash to the knee!",TRUE,ch,0,target,TO_ROOM);
          act("$N writhes in pain as you stun them with a slash to the knee!",TRUE,ch,0,target,TO_CHAR);
          act("$n slashes at your knee, stunning you in pain!",TRUE,ch,0,target,TO_VICT);
          break;
      }
    }
    else
    {
      switch (x)
      {
        case 1:
          act("You bring your weapon down on $N's head, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly smashes $N over the head, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("$n smashes you over the head, stunning you!",TRUE,ch,0,target,TO_VICT);
          break;
        case 2:
          act("$N's eyes flare with pain as you crush their leg, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$N's eyes widen in pain as $n crushes their leg, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("Your eyes widen in pain as $n crushes your leg!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",272);
          break;
        default:
          act("$N staggers as you deliver a tremendous blow to $S torso!",TRUE,ch,0,target,TO_CHAR);
          act("$n hammers $N's torso with a tremendous blow, stunning $S!",TRUE,ch,0,target,TO_ROOM);
          act("$n spanks you so hard that you are stunned in ectasy!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",274);
          break;
      }
    }

    stop_fighting(target);
    if(!IS_PC(target))
      AddHated(target, ch);
    stun_opponent(ch, target, SKILL_STUN, -4);
    GET_POS(target) = POSITION_STUNNED;
  }

  if(!ch->fighting )
    set_fighting (ch,target);

  WAIT_STATE(ch, PULSE_VIOLENCE);
}
 
void do_animal_friendship(struct char_data *ch, char *argument,int command)
{
  struct char_data *target;

  if (!can_do(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_ANIMAL_FRIENDSHIP)))
    return;

  if (circle_follow(target, ch)) {
    send_to_char("Sorry, following in circles can not be allowed.\n\r", ch);
    return;
  }

  if(!CountFollowers(ch))
    return;

  if (!IsAnimal(target))
  {
    send_to_char ("Sorry, that's not an animal.\n\r",ch);
    return;
  }

  if (GET_POS(target)<=POSITION_SLEEPING) {
    send_to_char("They are not paying any attention to you.\n\r", ch);
    return;
  }

  if (GET_MAX_LEVEL(ch)<GET_MAX_LEVEL(target)) {
    send_to_char ("This beast is too powerful for you to befriend!\n\r",ch);
    return;
  }

  if (IS_AFFECTED(target,AFF_CHARM)) {
    send_to_char ("That creature is already someone's friend!\n\r",ch);
    return;
  }
 
  if(NewSkillSave(ch, target, SKILL_ANIMAL_FRIENDSHIP, 0, IMM_CHARM))
  {
    charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE);
    if(!NewSkillSave(target, ch, 0, 0, 0))
    {
      act ("You try to make friends with $N but get attacked for your efforts!",TRUE,ch,0,target,TO_CHAR);
      act ("$n puts out $s hands to make friends with $N but gets attacked!",TRUE,ch,0,target,TO_ROOM);
      AddHated(target, ch);
      if (!target->fighting)
        set_fighting(target, ch);
    } else {
      act ("You try to make friends with $N but are unsuccesful.",TRUE,ch,0,target,TO_CHAR);
      act ("$n puts out $s hands to make friends with $N but is unsuccesful.",TRUE,ch,0,target,TO_ROOM);
    }
    LearnFromMistake(ch, SKILL_ANIMAL_FRIENDSHIP, 0); /* No pain...heh */
    WAIT_STATE(ch, PULSE_VIOLENCE*2);
    return;
  }  

  charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, TRUE);
  act ("You make friends with $N!",TRUE,ch,0,target,TO_CHAR);
  act ("$n puts out $s hands to make friends with $N and is successful!",TRUE,ch,0,target,TO_ROOM);
 
  if (target->master)
    stop_follower(target, NULL, 0);

  add_follower (target,ch);
  fix_mob_bits (target);
  SET_BIT(target->affected_by, AFF_CHARM);

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}
 
/*** paladin skills ***/

void do_heroic_rescue(struct char_data *ch, char *arguement, int command)
{
    struct char_data *dude, *enemy;

    if (!can_do(ch, SKILL_HEROIC_RESCUE, FALSE))
      return;

    for (dude=real_roomp(ch->in_room)->people;dude && !(dude->fighting);dude=dude->next_in_room);
    if (!dude)
    {
	send_to_char("But there is no battle here!?!?\n\r",ch);
	return;
    }
 
    if (GET_MOVE(ch)<10) {
      send_to_char("You are too low on mobility to attempt a rescue.\n\r", ch);
      return;
    }
 
    if (ch->skills[SKILL_HEROIC_RESCUE].learned<number(1,101)) {
        GET_MOVE(ch) -= 5;
	send_to_char ("You try to plow your way to the front of the battle but fall flat on your ass.\n\r",ch);
        LearnFromMistake(ch, SKILL_HEROIC_RESCUE, 0);
    } else {
        GET_MOVE(ch) -= 10;
	act("$n leaps heroically to the front of the battle!",FALSE,ch,0,0,TO_ROOM);
	send_to_char("You heroically leap to the front of the battle!\n\r", ch);
 
	for (enemy=real_roomp(ch->in_room)->people;enemy;enemy=enemy->next_in_room)
	    if(enemy != ch && 			/* if it isn't me */
	       (dude = FindChar(enemy->fighting)) &&	/* is fighting */
	       (dude != ch) &&			/* isn't fighting me */
	       !in_group(ch, enemy) &&		/* not in my group */
	       in_group(dude, ch))		/* fighting my group */
	    {
		int align;
		
		act("$n leaps to your rescue, you are confused!",
		    TRUE,ch,0,dude,TO_VICT);
		act("You rescue $N!",TRUE,ch,0,dude,TO_CHAR);
		act("$n rescues $N!",TRUE,ch,0,dude,TO_NOTVICT);
		stop_fighting(dude);
		stop_fighting(enemy);
		set_fighting (enemy,ch);

		/* figure relative alignments */
		align = GET_ALIGNMENT(dude) - GET_ALIGNMENT(enemy) / 2;
		GET_ALIGNMENT(ch) =
		    MAX(-1000, MIN(1000, GET_ALIGNMENT(ch) + (align / 50)));

		WAIT_STATE (dude,PULSE_VIOLENCE);
	    }
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_blessing(struct char_data *ch, char *argument, int cmd)
{
    int rating,level,mana;
    struct char_data *dude;

    if (!can_do(ch, SKILL_BLESSING, FALSE))
      return;

    if (!(dude=set_target(ch, argument, SKILL_BLESSING)))
      return;

    mana = GET_MAX_LEVEL(ch);

    if (ch->alignment<350) {
        send_to_char ("You are despised by your deity.\n\r",ch);
        return;
    }

    if (dude->alignment<0) {
        send_to_char ("That person is too evil to deserve blessing.\n\r",ch);
        return;
    }

    if (GET_MANA(ch) < mana) {
        send_to_char("You haven't the spiritual resources to do that now.\n\r",ch);
        return;
    }

    level = GET_MAX_LEVEL(ch);
    rating = level * ch->alignment / 1000;
    rating = MIN(MAX(0, rating), 50);

    if (number(1,101)>ch->skills[SKILL_BLESSING].learned || rating == 0)
    {
        send_to_char ("You fail in the bestowal of your blessing\n\r",ch);
        GET_MANA(ch) -= (mana/2);
        LearnFromMistake(ch, SKILL_BLESSING, 1);
    }
    else
    {

    GET_MANA(ch) -= mana;

    if (!(affected_by_spell(dude,SPELL_BLESS)))
      spell_bless(level,ch,SPELL_TYPE_SPELL,dude,0);

    if (rating>=10)
       spell_refresh(level,ch,SPELL_TYPE_SPELL, dude,0);

    if (rating>=20)
      if (!(affected_by_spell(dude,SPELL_ARMOR)))
      spell_armor(level,ch,SPELL_TYPE_SPELL,dude,0);

    if (rating>=30)
       if (!(affected_by_spell(dude,SPELL_STRENGTH)))
       spell_strength(level,ch,SPELL_TYPE_SPELL,dude,0);

    if (rating>=40) {
       if (!(affected_by_spell(dude,SPELL_SANCTUARY)))
       spell_sanctuary(level,ch,SPELL_TYPE_SPELL,dude,0);
       if (ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch)/2)
       spell_cure_critic(level,ch,SPELL_TYPE_SPELL,dude,0);
     }
  
    if (rating>=50)
       if (ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch)/5)
       spell_heal(level,ch,SPELL_TYPE_SPELL,dude,0);

    if (ch == dude)
    {
        send_to_char("You bless yourself.\n\r", ch);
        act("$n blesses $mself.",TRUE,ch,0,0,TO_ROOM);
    }
    else
    {
        act ("$n blesses $N!",TRUE,ch,0,dude,TO_ROOM);
        act ("You bless $N!",TRUE,ch,0,dude,TO_CHAR);
        act ("$n blesses you!",TRUE,ch,0,dude,TO_VICT);
    }

    send_to_char ("An awesome feeling of holy power overcomes you!\n\r",dude);
    update_pos (dude);
    }

     WAIT_STATE(ch,PULSE_VIOLENCE*2);
}
 
void do_lay_on_hands (struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim;
  int healing;

  if (!can_do(ch, SKILL_LAY_ON_HANDS, FALSE))
    return;

  if (!(victim=set_target(ch, argument, SKILL_LAY_ON_HANDS)))
    return;

  if (ch->alignment < 350) {
    send_to_char("You better shape up or no help from your diety.\n\r",ch);
    return;
  }
  
  if (GET_HIT(victim) >= GET_MAX_HIT(victim)) {
    send_to_char("Don't try to heal what ain't hurt!\n\r",ch);
    return;
  }
  
  if (ch->skills[SKILL_LAY_ON_HANDS].learned<number(1,101)) {
    send_to_char("You never did get First Aid Merit Badge did you?\n\r",ch);
    charge_mana(ch, SKILL_LAY_ON_HANDS, FALSE);
    LearnFromMistake(ch, SKILL_LAY_ON_HANDS, 0);
  } else {
    charge_mana(ch, SKILL_LAY_ON_HANDS, TRUE);

    if (ch == victim)
    {
      send_to_char ("You lay hands on yourself.\n\r", ch);
      act ("$n lays hands on $mself.",TRUE, ch, 0, 0, TO_ROOM);
    }
    else
    {
      act ("$n lays hands on $N.",FALSE,ch,0,victim, TO_ROOM);
      act ("You lay hands on $N.",FALSE,ch,0,victim,TO_CHAR);
      act ("$n lays hands on you.",FALSE,ch,0,victim,TO_VICT);
    }
  
    if (victim->alignment<0)
    {
      act ("You are too evil to benefit from this treatment.",FALSE,ch,0,victim,TO_VICT);
      act ("$n is too evil to benefit from this treatment.",FALSE,victim,0,0,TO_ROOM);
      return;
    }

    healing = GET_MAX_LEVEL(ch) * 2 * (ch->alignment * 900 / 1000);
    GET_HIT(victim)=MIN(GET_HIT(victim)+healing, GET_MAX_HIT(victim));
    update_pos (victim);
  }

  WAIT_STATE (ch,PULSE_VIOLENCE*2);
}

void do_holy_warcry (struct char_data *ch, char *argument, int cmd)
{
  int dam;
  struct char_data *dude;

  if (!can_do(ch, SKILL_HOLY_WARCRY, FALSE))
    return;

  if (!(dude=set_target(ch, argument, SKILL_HOLY_WARCRY)))
    return;

  if(GET_ALIGNMENT(ch) < 350) {
    send_to_char("You're too ashamed of your behavior to warcry.\n\r",ch);
    return;
  }

  if (ch->skills[SKILL_HOLY_WARCRY].learned<number(1,101)) {
    charge_mana(ch, SKILL_HOLY_WARCRY, FALSE);
    send_to_char("Your mighty warcry emerges from your throat as a tiny squeak.\n\r",ch);
    act("$n squeaks like a little mouse...how cute!",TRUE,ch,0,0,TO_ROOM);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_HOLY_WARCRY, 0);
  } else {
    charge_mana(ch, SKILL_HOLY_WARCRY, TRUE);

    /* dam has a range of 0 to 200 depending on level and aligns */
    dam =  (int)((double)GET_MAX_LEVEL(ch)*2.0*(double)GET_ALIGNMENT(ch)/900.0);
    dam -= (int)((double)GET_ALIGNMENT(dude)/10.0);
    dam =  MAX(0, dam);

    act ("You are blasted by $n's warcry!",TRUE,ch,0,dude,TO_VICT);
    act ("$n hammers $N with a tremendous war cry!",TRUE,ch,0,dude,TO_ROOM);
    act ("You blast $n with your cry of holy fury!",TRUE,dude,0,ch,TO_VICT);
    damage(ch, dude, dam, SKILL_HOLY_WARCRY, NULL);
  }

  WAIT_STATE (ch, 6);
}

/*** skills learnable by multiple classes ***/

void do_disarm(struct char_data *ch, char *argument, int cmd)
{
  int percent;
  struct char_data *victim;
  struct obj_data *w;

  if (!can_do(ch, SKILL_DISARM, FALSE))
    return;

  if (!(victim=set_target(ch, argument, SKILL_DISARM)))
    return;

  if (GET_MOVE(ch) < 10) {
    send_to_char("You don't have enough mobility to try and disarm.",ch);
    return;
  }

  if (ch->attackers > 3) {
    send_to_char("There is no room to disarm!\n\r", ch);
    return;
  }

  if (MOUNTED(ch)) {
    send_to_char("That would be funny to see while you are mounted.\n\r", ch);
    return;
  }

  percent=number(1,101); /* 101% is a complete failure */
  percent -= dex_app[GET_DEX(ch)].reaction*10;
  percent += dex_app[GET_DEX(victim)].reaction*10;
  if (!ch->equipment[WIELD]) {
    percent -= 50;
  }
  if (GET_MAX_LEVEL(victim) > 20) {
    percent += ((GET_MAX_LEVEL(victim)-18) * 5);
  }
  if (percent > ch->skills[SKILL_DISARM].learned) {
    GET_MOVE(ch) -= 5;
    act("You try to disarm $N, but fail miserably.",
        TRUE, ch, 0, victim, TO_CHAR);
    act("$n does a nifty fighting move, but then falls on $s butt.",
        TRUE, ch, 0, 0, TO_ROOM);
    GET_POS(ch) = POSITION_SITTING;
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_DISARM, 0);
    if ((IS_NPC(victim)) && (GET_POS(victim) > POSITION_SLEEPING) &&
        (!victim->fighting)) {
      set_fighting(victim, ch);
    }
    WAIT_STATE(ch, 6);
  } else {
    GET_MOVE(ch) -= 10;
    if (victim->equipment[WIELD]) {
      w = unequip_char(victim, WIELD);
      act("$n makes an impressive fighting move.", TRUE, ch, 0, 0, TO_ROOM);
      act("You send $p flies from $N's grasp.", TRUE, ch, w, victim, TO_CHAR);
      act("$p flies from your grasp.", TRUE, ch, w, victim, TO_VICT);
      obj_to_room(w, victim->in_room);
      if (victim->equipment[LOADED]) {
        w=unequip_char(victim, LOADED);
        obj_to_room(w, victim->in_room);
      }
    } else {
      act("You try to disarm $N, but $E doesn't have a weapon.",
          TRUE, ch, 0, victim, TO_CHAR);
      act("$n makes an impressive fighting move, but does little more.",
          TRUE, ch, 0, 0, TO_ROOM);
    }
    if ((IS_NPC(victim)) && (GET_POS(victim) > POSITION_SLEEPING) &&
        (!victim->fighting)) {
      set_fighting(victim, ch);
    }
    WAIT_STATE(ch, PULSE_VIOLENCE);

  } 
}

void do_track(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
    int dist;
    int flags;
    
    if(NOTRACK)
    {
	send_to_char("Sorry, tracking is disabled. Try again after reboot.\n\r",ch);
	return;
    }

    only_argument(argument, name);

    if(!get_char(name))
    {
	send_to_char("You are unable to find traces of one.\n\r", ch);
	return;
    }

    if(!IS_LIGHT(ch->in_room) && !IS_AFFECTED(ch, AFF_TRUE_SIGHT) && !IS_AFFECTED(ch, AFF_GREAT_SIGHT))
    {
	send_to_char("It's much too dark in here to track...\n\r", ch);
	return;
    }
    
    if (GET_MAX_LEVEL(ch) >= IMMORTAL)
	dist = MAX_ROOMS;
    else if (affected_by_spell(ch, SPELL_MINOR_TRACK))
	dist = GET_MAX_LEVEL(ch) * 50;
    else if (affected_by_spell(ch, SPELL_MAJOR_TRACK))
	dist = GET_MAX_LEVEL(ch) * 100;
    else
    {
	if (!ch->skills)
	    dist = 10;
	else
	    dist = ch->skills[SKILL_HUNT].learned;

	if (IS_SET(ch->clss, CLASS_THIEF))
	    dist *= 3;
	else if (IS_SET(ch->clss, CLASS_RANGER))
	    dist *= 10;
	else if (IS_SET(ch->clss, CLASS_WARRIOR))
	    dist *= 2;
	else if (IS_SET(ch->clss, CLASS_MAGIC_USER))
	    dist += GET_LEVEL(ch, MAGE_LEVEL_IND);
	else if (IS_SET(ch->clss, CLASS_DRUID))
	    dist *= 2;
	
	switch(GET_RACE(ch)){
	case RACE_HALFELF:
	    dist = dist * 3 / 2;
	    break;
	case RACE_ELF:
	    dist *= 2;		/* even better */
	    break;
	case RACE_UNDERWORLD:
	    dist = MAX_ROOMS;	/* as good as can be */
	    break;
	default:
	    break;
	}
    }
  
    /* Lets give them penalties for bad weather - Rob */
    if(OUTSIDE(ch) && weather_info.sky >= SKY_RAINING && IS_PC(ch)) {
      switch(weather_info.sky) {
      case SKY_RAINING:
        dist /= 5;
        break;
      case SKY_LIGHTNING:
        dist /= 10;
        break;
      default:
        break;
      }
      send_to_char("The horrible weather blurs the marks on the ground.\n\r", ch);
    } 

    flags = ((GET_MAX_LEVEL(ch) >= MIN_GLOB_TRACK_LEV) ||
	     affected_by_spell(ch, SPELL_MINOR_TRACK) ||
	     affected_by_spell(ch, SPELL_MAJOR_TRACK)) & HUNT_GLOBAL;
    
    ch->hunt_info =
	path_to_name(ch->in_room, name, dist, flags | HUNT_THRU_DOORS);

    if (ch->hunt_info && IS_AFFECTED(ch->hunt_info->victim, AFF_SNEAK) &&
       !IS_IMMORTAL(ch))
    {
        path_kill (ch->hunt_info);
        ch->hunt_info = NULL;
    }

    if(!ch->hunt_info)
    {
	send_to_char("You are unable to find traces of one.\n\r", ch);
	LearnFromMistake(ch, SKILL_HUNT, 0);
    }
    else
    {
       if(IsHumanoid(ch->hunt_info->victim))
	sprintf(buf, "You see a faint trail of footprints leading %s\n\r",
		dirs[path_dir(ch->in_room, ch->hunt_info)]);
       else if(IsOoze(ch->hunt_info->victim))
              sprintf(buf, "You notice a faint slime trail leading %s\n\r",
                      dirs[path_dir(ch->in_room, ch->hunt_info)]);
       else
           sprintf(buf, "You notice a faint trail leading %s\n\r",
                   dirs[path_dir(ch->in_room, ch->hunt_info)]);
	send_to_char(buf,ch);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*1);
}

int track(struct char_data *ch)
{
    char buf[256];
    struct char_data* vict;
    int code;
    
    if(!ch)
	return -1;

    if(!ch->hunt_info)
	return -1;

    vict = ch->hunt_info->victim;
    
    if (vict ? ch->in_room == vict->in_room
	: ch->in_room == ch->hunt_info->dest)
    {
	send_to_char("##You have found your target!\n\r",ch);
    killtrack:
	if(ch->hunt_info)
	{
	    path_kill(ch->hunt_info);
	    ch->hunt_info = 0;
	}
	return -1;
    }

    if((code = path_dir(ch->in_room, ch->hunt_info)) == -1)
    {
	send_to_char("##You have lost the trail.\n\r",ch);
	goto killtrack;
    }

    if(vict)
    {
	if(IsHumanoid(vict))
	    sprintf(buf, "##You see a faint trail of footprints to the %s\n\r",
		    dirs[code]);
	else if(IsOoze(vict))
	    sprintf(buf, "##You see a faint slime trail to the %s\n\r",
		    dirs[code]);
	else
	    sprintf(buf, "##You see a faint trail to the %s\n\r",
		    dirs[code]);
	send_to_char(buf, ch);
    }

    return code;
}


int go_direction(struct char_data *ch, int dir, int tracking)
{
    struct room_data *rp = real_roomp(ch->in_room);
    struct room_data *new_room;
    
    if (ch->fighting)
	return 0;
    if (!IS_PC(ch))
    {
	new_room=real_roomp(rp->dir_option[dir]->to_room);
	if(!tracking)
	{
	    if(IS_SET(new_room->room_flags, NO_MOB))
		return 0;
	}
	if(IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
	   new_room->zone != rp->zone)
	    return 0;
    }
    if (!IS_SET(EXIT(rp,dir)->exit_info, EX_CLOSED))
    {
	do_move(ch, "", dir+1);
	return 1;
    }
    else if ( IsHumanoid(ch) && !IS_SET(EXIT(rp,dir)->exit_info, EX_LOCKED) )
    {
	open_door(ch, dir);
	return 1;
    }
    return 0;
}

/*** doorbash procs ***/

void raw_unlock_door( struct char_data *ch, 
		     struct room_direction_data *exitp, int door)
{
  struct room_data *rp;
  struct room_direction_data *back = 0;
  char buf[128];

  REMOVE_BIT(exitp->exit_info, EX_LOCKED);
  /* now for unlocking the other side, too */
  rp = real_roomp(exitp->to_room);
  if (rp &&
      (back = rp->dir_option[rev_dir[door]]) &&
      back->to_room == ch->in_room) {
    REMOVE_BIT(back->exit_info, EX_LOCKED);
  } else {
    sprintf(buf, "Inconsistent door locks in rooms %ld->%d", 
	    ch->in_room, exitp->to_room);
    log(buf);
  }
}

void raw_open_door(struct char_data *ch, int dir)
     /* remove all necessary bits and send messages */
{
  struct room_direction_data *exitp, *back = 0;
  struct room_data	*rp;
  char	buf[MAX_INPUT_LENGTH];
  
  rp = real_roomp(ch->in_room);
  if (rp==NULL) {
    sprintf(buf, "NULL rp in open_door() for %s.", PERS(ch,ch));
    log(buf);
  }
  
  exitp = rp->dir_option[dir];
  
  REMOVE_BIT(exitp->exit_info, EX_CLOSED);
  /* now for opening the OTHER side of the door! */
  if (exit_ok(exitp, &rp) &&
      (back = rp->dir_option[rev_dir[dir]]) &&
      (back->to_room == ch->in_room))    {
    REMOVE_BIT(back->exit_info, EX_CLOSED);
    if (back->keyword && !IS_SET(back->exit_info, EX_SECRET))
    {
      sprintf(buf, "The %s is opened from the other side.\n\r",
	      fname(back->keyword));
      send_to_room(buf, exitp->to_room);
    } else {
      send_to_room("The door is opened from the other side.\n\r",
		   exitp->to_room);
    }
  }						 
}

void slam_into_wall( struct char_data *ch, struct room_direction_data *exitp)
{
  char doorname[128];
  char buf[256];
  
  if (exitp->keyword && *exitp->keyword) {
    if (IS_SET(exitp->exit_info, EX_SECRET)) {
      strcpy(doorname, "wall");
    } else {
      strcpy(doorname, fname(exitp->keyword));
    }
  } else {
    strcpy(doorname, "barrier");
  }
  sprintf(buf, "You slam against the %s with no effect\n\r", doorname);
  send_to_char(buf, ch);
  send_to_char("OUCH!  That REALLY Hurt!\n\r", ch);
  sprintf(buf, "$n crashes against the %s with no effect\n\r", doorname);
  act(buf, FALSE, ch, 0, 0, TO_ROOM);
  GET_HIT(ch) -= number(1, 10)*2;
  if (GET_HIT(ch) < 0)
    GET_HIT(ch) = 0;
  GET_POS(ch) = POSITION_STUNNED;
  return;
}

void do_doorbash( struct char_data *ch, char *arg, int cmd)
{
  int dir;
  struct room_direction_data *exitp;
  int was_in, roll;
  char buf[256], type[128], direction[128];
  struct room_data* rp = real_roomp(ch->in_room);
  
  if (!can_do(ch, SKILL_DOORBASH, FALSE))
    return;

  if (GET_MOVE(ch) < 10) {
    send_to_char("You don't have enough mobility to doorbash.\n\r", ch);
    return;
  }

  if (MOUNTED(ch)) {
    send_to_char("Yeah right... while mounted.\n\r", ch);
    return;
  }

  for (;*arg == ' '; arg++);
  argument_interpreter(arg, type, direction);

  if ((dir = find_door(ch, type, direction)) < 0) {
    act("$n looks around, bewildered.", FALSE, ch, 0, 0, TO_ROOM);
    return;
  }

  exitp = EXIT(rp, dir);
  if (!exitp) {
    send_to_char("You shouldn't have gotten here.\n\r", ch);
    return;
  }

  if (dir == UP) {
    if (real_roomp(exitp->to_room)->sector_type == SECT_AIR &&
	!IS_AFFECTED(ch, AFF_FLYING)) {
      send_to_char("You have no way of getting there!\n\r", ch);
      return;
    }
  }
  
  sprintf(buf, "$n charges %swards.", dirs[dir]);
  act(buf, FALSE, ch, 0, 0, TO_ROOM);
  sprintf(buf, "You charge %swards.\n\r", dirs[dir]);
  send_to_char(buf, ch);

  if (!IS_SET(exitp->exit_info, EX_CLOSED)) {
    was_in = ch->in_room;
    char_from_room(ch);
    char_to_room(ch, exitp->to_room);
    do_look(ch, "", 0);

    DisplayMove(ch, dir, was_in, 1);
    if (IS_SET(RM_FLAGS(ch->in_room), DEATH) && 
	GET_MAX_LEVEL(ch) < LOW_IMMORTAL) {
      do_death_trap(ch);
      return;
    } else {
      WAIT_STATE(ch, PULSE_VIOLENCE*3);
      GET_MOVE(ch) -= 10;
    }
    WAIT_STATE(ch, PULSE_VIOLENCE*3);
    GET_MOVE(ch) -= 10;
    return;
  }

  GET_MOVE(ch) -= 10;

  if (IS_SET(exitp->exit_info, EX_LOCKED) &&
      IS_SET(exitp->exit_info, EX_PICKPROOF)) {
    slam_into_wall(ch, exitp);
    return;
  }

  /*
    now we've checked for failures, time to check for success;
    */
  if (ch->skills) {
    if (ch->skills[SKILL_DOORBASH].learned) {
      roll = number(1, 100);
      if (roll > ch->skills[SKILL_DOORBASH].learned) {
	slam_into_wall(ch, exitp);
	if(IS_PC(ch))
        LearnFromMistake(ch, SKILL_DOORBASH, 0);
      } else {
	/*
	  unlock and open the door
	  */
	sprintf(buf, "$n slams into the %s, and it bursts open!", 
		fname(exitp->keyword));
	act(buf, FALSE, ch, 0, 0, TO_ROOM);
	sprintf(buf, "You slam into the %s, and it bursts open!\n\r", 
		fname(exitp->keyword));
	send_to_char(buf, ch);
	raw_unlock_door(ch, exitp, dir);
	raw_open_door(ch, dir);
	GET_HIT(ch) -= number(1,5);
	/*
	  Now a dex check to keep from flying into the next room
	  */
	roll = number(1, MAX_STAT);
	if (roll > GET_DEX(ch)) {
	  was_in = ch->in_room;

	  char_from_room(ch);
	  char_to_room(ch, exitp->to_room);
	  do_look(ch, "", 0);
	  DisplayMove(ch, dir, was_in, 1);
	  if (IS_SET(RM_FLAGS(ch->in_room), DEATH) && 
	      GET_MAX_LEVEL(ch) < LOW_IMMORTAL) {
	    do_death_trap(ch);
	    return;
	  }
	  WAIT_STATE(ch, PULSE_VIOLENCE*3);
	  GET_MOVE(ch) -= 10;
	  return;	  
	} else {
	  WAIT_STATE(ch, PULSE_VIOLENCE*1);
	  GET_MOVE(ch) -= 5;
	  return;
	}
      }
    } else {
      send_to_char("You just don't know the nuances of door-bashing.\n\r", ch);
      slam_into_wall(ch, exitp);
      return;
    }
  } else {
    send_to_char("You're just a goofy mob.\n\r", ch);
    return;
  }
}

/*** shapeshifter skills ***/

void do_form(struct char_data *ch, char *argument, int cmd)
{
  static struct form_stuff
  {
    char *name;
    int att_type;
  } forms[] =
  {
      { "hammers", TYPE_CRUSH },
      { "blades",  TYPE_SLASH },
      { "lances",  TYPE_PIERCE },
      { "claws",   TYPE_CLAW },
      { "axes",    TYPE_CLEAVE },
      { "whips",   TYPE_WHIP },
      { 0,         0 }
  };
  int i;
  char name[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
  struct form_stuff* ptr;

  only_argument(argument,name);

  if (!argument || (!*name && affected_by_spell(ch, SKILL_FORM))) {
    send_to_char("Your arms and hands melt and shift, returning to normal.\n\r", ch);
    act("$n's arms and hands melt and shift, returning to normal.",TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_FORM);
    ch->attack_type=TYPE_HIT;
    return;
  }

  if (!can_do(ch, SKILL_FORM, FALSE))
    return;

  if(is_abbrev(name, "help")) {
    send_to_char("The following forms are possible:\n\r",ch);
    for(ptr = forms ; ptr->name ; ptr++) {
      sprintf(buf, "%s\n\r", ptr->name);
      send_to_char(buf, ch);
    }
    return;
  }

  for(ptr=forms ; ptr->name ; ptr++) {
    if(is_abbrev(name, ptr->name))
      break;
  }

  if(!ptr->name) {
    send_to_char("Sorry, that is not an available form.\n\r",ch);
    send_to_char("Try typing \"form help\" to get a listing.\n\r",ch);
    return;
  }

  if (!HasHands(ch)) {
    send_to_char("You grow some arms and hands to form into weapons...\n\r", ch);
    act("$n grows some arms and hands to form into weapons...",TRUE,ch,0,0,TO_ROOM);
  }

  if (number(1,101)>ch->skills[SKILL_FORM].learned) {
    send_to_char("You try to form your arms and hands but lose your concentration.\n\r",ch);
    act("$n tries to form $s arms and hands but loses $s concentration.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_FORM, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_FORM, 0);
    return;
  } 

  charge_mana(ch, SKILL_FORM, TRUE);

  if (affected_by_spell(ch, SKILL_FORM)) {
    do_form(ch, "", -1);
  }

  for (i=0; i<MAX_WEAR; i++) {
    if (shifter_form_test(i) && ch->equipment[i])
      obj_to_char(unequip_char(ch, i), ch);
  }

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_FORM, MAX(1, GET_MAX_LEVEL(ch)/10), APPLY_BHD, 0,
    0, 2, FALSE, FALSE, FALSE, do_form, NULL);
  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_FORM, MAX(1, GET_MAX_LEVEL(ch)/10), APPLY_HITNDAM, 0,
    0, 2, TRUE, FALSE, FALSE, do_form, NULL);
  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_FORM, ptr->att_type, APPLY_ATTACK_TYPE, 0,
    0, 1, TRUE, FALSE, FALSE, do_form, NULL);

  sprintf(buf, "Your arms and hands melt and shift, reforming as deadly %s!\n\r", ptr->name);
  send_to_char(buf, ch);
  sprintf(buf, "$n's arms and hands melt and shift, reforming as deadly %s!", ptr->name);
  act(buf,TRUE,ch,0,0,TO_ROOM);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_chameleon(struct char_data *ch, char *argument, int cmd)
{
  int gmod, hmod;

  gmod = 0;
  hmod = 0;
  if (!argument || affected_by_spell(ch, SKILL_CHAMELEON)) {
    send_to_char("Your skin melds and stops assuming the look of your surroundings.\n\r", ch);
    act("Suddenly the wall comes alive, and $n appears in its place!",TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_CHAMELEON);
    return;
  }

  if (!can_do(ch, SKILL_CHAMELEON, FALSE))
    return;

  CountChBits(ch, ITEM_HUM, CHAM_NOISE_LIMIT, &hmod);
  if(hmod >= CHAM_NOISE_LIMIT) {
    send_to_char("Your equipment is making so much noise that it disrupts your attempts!", ch);
    return;
  }
  CountChBits(ch, ITEM_GLOW, CHAM_GLOW_LIMIT, &gmod);
  if(gmod >= CHAM_GLOW_LIMIT) {
    send_to_char("You are unable to properly conceal the intensity of your equipment's glow!", ch);
    return;
  }
  
  hmod *= CHAM_NOISE_PENALTY;
  gmod *= CHAM_GLOW_PENALTY;

  charge_mana(ch, SKILL_CHAMELEON, TRUE);

  send_to_char("You attempt to take on the properties of your surroundings...\n\r",ch);
  act("$n's skin suddenly begins trying to emulate $s surroundings...",TRUE,ch,0,0,TO_ROOM);

  if(number(1,101) > (ch->skills[SKILL_CHAMELEON].learned - gmod - hmod)) {
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_CHAMELEON, 1);
    return;
  }

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_CHAMELEON, 0, 0, AFF_HIDE,
    0, 5, FALSE, FALSE, FALSE, do_chameleon, NULL);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_melt(struct char_data *ch, char *arg, int cmd)
{
  struct char_data *mob, *temp_ch;
  struct obj_data *obj, *nextobj;
  char buf[256];

  if (!IS_PC(ch))
    return;

  if (!can_do(ch, SKILL_MELT, FALSE))
    return;

  if (IS_SET(ch->mob_act, ACT_LIQUID)) {
    send_to_char("You are already in a liquid state.\n\r", ch);
    return;
  }

  if (number(1,101) > ch->skills[SKILL_MELT].learned) {
    send_to_char("You attempt to liquify but lose your concentration.\n\r", ch);
    act("$n tries to liquify but loses $s concentration.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_MELT, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_MELT, 0);
    return;
  }

  if (!(mob=make_mobile(29901, VIRTUAL))) {
    log ("screwup in melt skill.");
    send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
    return;
  }

  if (ch->fighting)
    stop_fighting(ch);

  if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
    temp_ch=ch->orig;
    do_return(ch, "", -1);  /* cmd=-1 indicates no messages from do_return */
    ch=temp_ch;
  }

  charge_mana(ch, SKILL_MELT, TRUE);

  if (ch->master)
    stop_follower(ch, NULL, 0);
  stop_all_followers(ch);

  char_to_room(mob, ch->in_room);
  SwitchStuff(ch, mob);

  send_to_char("Your flesh liquifies and melts into a formless pool!\n\r",ch);
  act("$n's flesh liquifies and melts into a formless pool!",TRUE,ch,0,0,TO_ROOM);

  for(obj = mob->carrying; obj; obj = nextobj) { /* dump any items on  */
    nextobj = obj->next_content;                 /* the player in room */
    obj_from_char(obj);
    obj_to_room(obj, mob->in_room);
  }
  if (GET_GOLD(mob)>0) {
    obj_to_room(create_money(GET_GOLD(mob)), mob->in_room);
    GET_GOLD(mob)=0;
  }

  /* put the char's original form in storage */
  char_from_room(ch);
  char_to_room(ch, 3);

  /* switch into the pool */
  push_character(ch, mob);

  /* combine names of pool and player */
  sprintf(buf,"%s %s", GET_IDENT(mob), GET_IDENT(ch));
  ss_free(mob->name);
  mob->name = ss_make(buf);

  /* set the polymorphed flag on the player */
  SET_BIT(mob->mob_act, ACT_POLYSELF);
  SET_BIT(mob->mob_act, ACT_SHIFTER);
  mob->flags = ch->flags;

  GET_MANA(mob)=GET_MANA(ch);
  mob->max_mana=ch->max_mana;
  GET_MOVE(mob)=GET_MOVE(ch);
  mob->max_move=ch->max_move;
  GET_HIT(mob)=GET_HIT(ch);
  mob->max_hit=GET_MAX_HIT(ch);
  GET_RACE(mob)=GET_RACE(ch);
  mob->sex=ch->sex;
  mob->birth = ch->birth;
  mob->logon = ch->logon;
  mob->played = ch->played;
  mob->abilities.str=ch->abilities.str;
  mob->abilities.wis=ch->abilities.wis;
  mob->abilities.intel=ch->abilities.intel;
  mob->abilities.dex=ch->abilities.dex;
  mob->abilities.con=ch->abilities.con;
  mob->birth=ch->birth;

  WAIT_STATE(mob, PULSE_VIOLENCE*2);
}

void do_cocoon(struct char_data *ch, char *arg, int cmd)
{
  struct char_data *mob, *temp_ch;
  char buf[256];

  if (!IS_PC(ch))
    return;

  if (!can_do(ch, SKILL_REGEN, FALSE))
    return;

  if (IS_SET(ch->mob_act, ACT_LIQUID)) {
    send_to_char("You are already in a regenerative state.\n\r", ch);
    return;
  }

  if (number(1,101) > ch->skills[SKILL_REGEN].learned) {
    send_to_char("You attempt to cocoon but lose your concentration.\n\r", ch);
    act("$n tries to cocoon but loses $s concentration.",TRUE,ch,0,0,TO_ROOM);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_REGEN, 0);
    charge_mana(ch, SKILL_REGEN, FALSE);
    return;
  }

  if (!(mob=make_mobile(29902, VIRTUAL))) {
    log ("screwup in cocoon skill.");
    send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
    return;
  }

  if (ch->fighting)
    stop_fighting(ch);

  if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
    temp_ch=ch->orig;
    do_return(ch, "", -1);
    ch=temp_ch;
  }

  charge_mana(ch, SKILL_REGEN, TRUE);

  if (ch->master)
    stop_follower(ch, NULL, 0);
  stop_all_followers(ch);

  char_to_room(mob, ch->in_room);
  SwitchStuff(ch, mob);

  send_to_char("You liquify and withdraw into an opaque cocoon!\n\r",ch);
  act("$n liquifies and withdraws into an opaque cocoon!",TRUE,ch,0,0,TO_ROOM);

  /* put the char's original form in storage */
  char_from_room(ch);
  char_to_room(ch, 3);

  /* switch into the pool */
  push_character(ch, mob);

  /* combine names of pool and player */
  sprintf(buf,"%s %s", GET_IDENT(mob), GET_IDENT(ch));
  ss_free(mob->name);
  mob->name = ss_make(buf);

  /* set the polymorphed flag on the player */
  SET_BIT(mob->mob_act, ACT_POLYSELF);
  SET_BIT(mob->mob_act, ACT_SHIFTER);
  mob->flags = ch->flags;

  GET_MANA(mob)=GET_MANA(ch);
  mob->max_mana=ch->max_mana;
  GET_MOVE(mob)=GET_MOVE(ch);
  mob->max_move=ch->max_move;
  GET_HIT(mob)=GET_HIT(ch);
  mob->max_hit=GET_MAX_HIT(ch);
  GET_RACE(mob)=GET_RACE(ch);
  mob->sex=ch->sex;
  mob->birth = ch->birth;
  mob->logon = ch->logon;
  mob->played = ch->played;
  mob->abilities.str=ch->abilities.str;
  mob->abilities.wis=ch->abilities.wis;
  mob->abilities.intel=ch->abilities.intel;
  mob->abilities.dex=ch->abilities.dex;
  mob->abilities.con=ch->abilities.con;
  mob->birth=ch->birth;

  WAIT_STATE(mob, PULSE_VIOLENCE*2);
}

void do_shift(struct char_data *ch, char *argument, int cmd)
{
    struct obj_data  *corpse;
    struct char_data *mob, *target, *temp_ch;
    char buf[256];
    int num, faildice, lag, dam;
  
    faildice = 101;
    num = 0;
    lag = 2;

    if (!IS_PC(ch))
	return;

    if (!can_do(ch, SKILL_SHIFT, FALSE))
	return;

    if (!*argument) {
	send_to_char("What do you wish to shift into?\n\r", ch);
	return;
    }

    corpse=NULL;
    target=NULL;

    corpse=get_obj_in_list_vis(ch, argument,
			       real_roomp(ch->in_room)->contents);
    if (!corpse)
	target=get_char_room_vis(ch, argument);
  
    if(!corpse && !target) {
	send_to_char("Shift into what?\n\r",ch);
	return;
    }
    else if (target) {
	if (IS_PC(target)) {
	    send_to_char("Shifting into players is not permitted.\n\r",ch);
	    return;
	}
	if (IS_SET(target->mob_act, ACT_HUGE) || (GET_WEIGHT(target) > 5*GET_WEIGHT(ch))) {
	    send_to_char("You do not have the mass to shift into such a massive being.\n\r",ch);
	    return;
	}
	if (IsOoze(target)) {
	    send_to_char("Why not just melt, moron???\n\r",ch);
	    return;
	}
	if (target->fighting) {
	    send_to_char("They are moving too much for you to get a proper sample.\n\r",ch);
	    return;
	}
	if (check_peaceful(target,"")) {
	    send_to_char("Now that would be rude!\n\r",ch);
	    return;
	}
	lag = 3;
	num = mob_index[target->nr].virt;
	if(IsImmune(target, IMM_CHARM))
	    faildice +=900;
	else if (IsResist(target, IMM_CHARM))
	    faildice +=200;
	if(IS_SET(target->affected_by, AFF_FIRESHIELD))
	{
	    act("You plunge your hand through $N's wall of flame...",TRUE, ch, 0, target, TO_CHAR);
	    act("$n plunges $s hand through $N's wall of flame...", TRUE, ch, 0, target, TO_ROOM);
	    if(!IsImmune(ch, IMM_FIRE) && !IS_IMMORTAL(ch))
	    {
		dam = number (6, 36);
		if(IsResist(ch, IMM_FIRE)) 
		    dam /= 2;
		else if (IsSusc(ch, IMM_FIRE))
		    dam *= 2;

		if (!damage(target, ch, dam, SPELL_FIRESHIELD, NULL))
		{
		    if (ch->fighting == target->myIdent)
			stop_fighting(ch);
		    if (target->fighting == ch->myIdent)
			stop_fighting(target);
		}
		else
		    return;
	    }
	}
    }
    else if (corpse) 
	num = corpse->char_vnum;
  
    if (corpse && (!IS_CORPSE(corpse) || !corpse->char_vnum)) {
	send_to_char("That's not a shiftable corpse.\n\r", ch);
	return;
    }

    if (number(1, faildice)>ch->skills[SKILL_SHIFT].learned) {
	send_to_char("You attempt to shift but lose your concentration.\n\r", ch);
	act("$n atempts to shift but loses $s concentration.",TRUE,ch,0,0,TO_ROOM);
	charge_mana(ch, SKILL_SHIFT, FALSE);
	WAIT_STATE(ch, PULSE_VIOLENCE*2);
	if (target) 
	    ShifterTargetReaction(ch, target);
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_SHIFT, 0);
	return;
    }

    if (!(mob=make_mobile(num, VIRTUAL))) {
	log ("screwup in shift skill.");
	send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
	return;
    }

    char_to_room(mob, ch->in_room);

    if (GET_MAX_LEVEL(mob)>GET_MAX_LEVEL(ch)) {
	send_to_char("You skill is not powerful enough, yet.\n\r", ch);
	act("$n attempts to shift but is not powerful enough.",TRUE,ch,0,0,TO_ROOM);
	charge_mana(ch, SKILL_SHIFT, FALSE);
	extract_char(mob);
	return;
    }

    charge_mana(ch, SKILL_SHIFT, TRUE);

    if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
	temp_ch=ch->orig;
	do_return(ch, "", -1);
	ch=temp_ch;
    }

    if (ch->master)
	stop_follower(ch, NULL, 0);
    stop_all_followers(ch);

    if (!target)  {
	act("You liquify and flow over $p, absorbing and reforming!",TRUE,ch,corpse,0,TO_CHAR);
	act("$n liquifies and flows over $p, absorbing and reforming!",TRUE,ch,corpse,0,TO_ROOM);
	extract_obj(corpse);
    } else {
	act("You reach out and touch $N, melding your form to mimic $M!",TRUE,ch,0,target,TO_CHAR);
	act("$n reaches out and touches you, melding $s form to mimic you!", TRUE,ch,0,target,TO_VICT);
	act("$n reaches out and touches $N, melding $s form to mimic $M!",TRUE,ch,0,target,TO_ROOM);
    }

    SwitchStuff(ch, mob);

    /* put the char's original form in storage */ 
    char_from_room(ch);
    char_to_room(ch, 3);
    push_character(ch, mob);

    /* combine names, etc... */
    sprintf(buf,"%s %s", GET_IDENT(mob), GET_IDENT(ch));
    ss_free(mob->name);
    mob->name = ss_make(buf);

    /* set the polymorphed flag on the player */
    mob->mob_act=0;
    SET_BIT(mob->mob_act, ACT_ISNPC);
    SET_BIT(mob->mob_act, ACT_POLYSELF);
    SET_BIT(mob->mob_act, ACT_SHIFTER);
  
    /* give the shifter his mental stats */
    mob->abilities.intel=ch->abilities.intel;
    mob->abilities.wis=ch->abilities.wis;
 
    GET_POS(mob)=POSITION_STANDING;

    /* Lets check the targets reaction to this fiasco */
    if(target)
	ShifterTargetReaction (mob, target);

    MakeAffect(mob, mob, SPELL_TYPE_SPELL,
	       SKILL_SHIFT, 0, 0, 0,
	       0, 10, FALSE, FALSE, FALSE, do_return, NULL);

    WAIT_STATE(mob, PULSE_VIOLENCE*lag);
}

void do_bind (struct char_data *ch, char *arg, int cmd)
{
  struct char_data *victim;

  if (!can_do(ch, SKILL_BIND, FALSE))
    return;

  if (ch->fighting && ch->binding) {
    act("You release $N from your binding grip!",FALSE,ch,0,ch->binding,TO_CHAR);
    act("$n releases you from $s binding grip!",FALSE,ch,0,ch->binding,TO_VICT);
    act("$n releases $N from $s binding grip!",TRUE,ch,0,ch->binding,TO_ROOM);
    ch->binding->binded_by=0;
    ch->binding=0;
    WAIT_STATE(ch,PULSE_VIOLENCE);
    return;
  }

  if (ch->binded_by) {
    send_to_char("You're a little too tied up yourself to try that.\n\r", ch);
    return;
  }

  if (!(victim=set_target(ch, arg, SKILL_BIND)))
    return;

  if (victim->binded_by) {
    act("$N is already bound.",FALSE,ch,0,victim,TO_CHAR);
    return;
  }

  charge_mana(ch, SKILL_BIND, TRUE);

  if (ch->fighting)
    stop_fighting(ch);
  set_fighting(ch, victim);

  if (number(1, 101) > ch->skills[SKILL_BIND].learned && IS_PC(ch))
      LearnFromMistake(ch, SKILL_BIND, 1);

  if (NewSkillSave(ch, victim, SKILL_BIND, 0, IMM_HOLD)) {
    act("You try to bind $N but $E throws you off!",FALSE,ch,0,victim,TO_CHAR);
    act("$n tries to bind you but you throw $m off!",FALSE,ch,0,victim,TO_VICT);
    act("$n tries to bind $N but gets thrown off!",TRUE,ch,0,victim,TO_ROOM);
    GET_POS(ch)=POSITION_SITTING;
  } else {
    act("You pounce on $N and bind $M in a crushing grip!",FALSE,ch,0,victim,TO_CHAR);
    act("$n pounces on you and binds you in a crushing grip!",FALSE,ch,0,victim,TO_VICT);
    act("$n pounces on $N and binds $M in a crushing grip!",TRUE,ch,0,victim,TO_ROOM);

    if (victim->fighting)
      stop_fighting(victim);
    set_fighting(victim, ch);

    ch->binding=victim;
    victim->binded_by=ch;
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_contract (struct char_data *ch, char *arg, int cmd)
{
  struct char_data *victim;
  int dam;

  if (!can_do(ch, SKILL_CONTRACT, FALSE))
    return;

  if (!ch->binding) {
    send_to_char("You need to be binding your victim first.\n\r", ch);
    return;
  }

  victim=ch->binding;

  charge_mana(ch, SKILL_CONTRACT, TRUE);

  dam=dice(GET_MAX_LEVEL(ch), 10);

  send_to_char("You contract...\n\r", ch);
  act("$n contracts...",TRUE,ch,0,0,TO_ROOM);

  if (number(1,101) > ch->skills[SKILL_CONTRACT].learned) {
    dam=0;
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_CONTRACT, 1);
  }
  if (saves_spell(victim, SAVING_SPELL, 0))
    dam/=2;

  damage(ch, victim, dam, SKILL_CONTRACT, NULL);

  WAIT_STATE(ch, 6);
}

void do_plate(struct char_data *ch, char *arg, int cmd)
{
  int i;

  if (!arg || affected_by_spell(ch, SKILL_PLATE)) {
    send_to_char("Your armor plating returns to normal skin.\n\r", ch);
    act("$n's armor plating return to normal skin.",TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_PLATE);
    return;
  }

  if (!can_do(ch, SKILL_PLATE, FALSE))
    return;

  if (number(1,101)>ch->skills[SKILL_PLATE].learned) {
    send_to_char("You try to form your skin into armor plating but lose your concentration.\n\r",ch);
    act("$n tries to form $s skin into armor plating but $s loses concentration.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_PLATE, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_PLATE, 0);
    return;
  }

  charge_mana(ch, SKILL_PLATE, TRUE);

  for (i=0; i<MAX_WEAR; i++) {
    if (shifter_plate_test(i) && ch->equipment[i])
      obj_to_char(unequip_char(ch, i), ch);
  }

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_PLATE, -25*MAX(1, (GET_MAX_LEVEL(ch)/10)), APPLY_AC, 0,
    0, 5, FALSE, FALSE, FALSE, do_plate, NULL);

  send_to_char("You form your skin into defensive armor plating.\n\r", ch);
  act("$n forms $s skin into defensive armor plating.",TRUE,ch,0,0,TO_ROOM);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}


void do_wings(struct char_data *ch, char *argument, int cmd)
{
  if (!argument || affected_by_spell(ch, SKILL_WINGS)) {
    send_to_char("You settle back to the ground as your wings meld away.\n\r", ch);
    act("$n settles back to the ground as $s wings meld away.",TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_WINGS);
    return;
  }

  if (!can_do(ch, SKILL_WINGS, FALSE))
    return;

  if (number(1,101)>ch->skills[SKILL_WINGS].learned) {
    send_to_char("You try form wings but fail.\n\r",ch);
    act("$n concentrates intently for a moment and forms a single, useless feather.",TRUE,ch,0,0,TO_ROOM);
    charge_mana(ch, SKILL_WINGS, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_WINGS, 0);
    return;
  }

  charge_mana(ch, SKILL_WINGS, TRUE);

  send_to_char("You form a pair of great wings and take to the air.\n\r",ch);
  act("$n forms a pair of great wings and takes to the air.",TRUE,ch,0,0,TO_ROOM);

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_WINGS, 0, 0, AFF_FLYING,
    0, 2, FALSE, FALSE, FALSE, do_wings, NULL);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_gills(struct char_data *ch, char *argument, int cmd)
{
  if (!argument || affected_by_spell(ch, SKILL_GILLS)) {
    send_to_char("Your gills melt and disappear.\n\r", ch);
    act("$n's gills melt and disappear.",TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_GILLS);
    return;
  }

  if (!can_do(ch, SKILL_GILLS, FALSE))
    return;

  if (number(1,101)>ch->skills[SKILL_GILLS].learned) {
    send_to_char("You try to form gills but the ability escapes you.\n\r",ch);
    charge_mana(ch, SKILL_GILLS, FALSE);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_GILLS, 0);
    return;
  }

  charge_mana(ch, SKILL_GILLS, TRUE);

  send_to_char("You concentrate for a moment and form gills.\n\r",ch);
  act("$n concentrates for a moment and suddenly $e forms gills.",TRUE,ch,0,0,TO_ROOM);

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
    SKILL_GILLS, 0, 0, AFF_WATERBREATH,
    0, 2, FALSE, FALSE, FALSE, do_gills, NULL);

  WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

int prayer_event(struct affected_type* aff, int now)
{
  struct char_data *ch;
  int amt, flag = 0;

  ch = aff->holder;
  if (ch->fighting || GET_POS(ch)!=POSITION_RESTING ||
     !IS_AFFECTED(ch, AFF_MEDITATE))
    flag = 1;

  affect_remove(aff->holder, aff);

  if (flag)
    return 0;

/* The idea here is to make prayer more stat based and to reward characters for being truer to their alignment. - Rob */

    if (abs(GET_ALIGNMENT(ch)) > 350)  
       {
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (abs(GET_ALIGNMENT(ch)/100)) + (GET_WIS(ch)/3) );
        GET_HIT(ch) = MIN(GET_HIT(ch) + amt, GET_MAX_HIT(ch));
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (abs(GET_ALIGNMENT(ch)/100)) + (GET_WIS(ch)/3) );
        GET_MANA(ch) = MIN(GET_MANA(ch) + amt, GET_MAX_MANA(ch));
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (abs(GET_ALIGNMENT(ch)/100)) + (GET_WIS(ch)/3) );
        GET_MOVE(ch) = MIN(GET_MOVE(ch) + amt, GET_MAX_MOVE(ch));
      } else {
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (10 - abs(GET_ALIGNMENT(ch))/35) + (GET_WIS(ch)/3) );
        GET_HIT(ch) = MIN(GET_HIT(ch) + amt, GET_MAX_HIT(ch));
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (10 - abs(GET_ALIGNMENT(ch))/35) + (GET_WIS(ch)/3) );
        GET_MANA(ch) = MIN(GET_MANA(ch) + amt, GET_MAX_MANA(ch));
        amt = (number(1, GET_MAX_LEVEL(ch)/2) + (10 - abs(GET_ALIGNMENT(ch))/35) + (GET_WIS(ch)/3) );
        GET_MOVE(ch) = MIN(GET_MOVE(ch) + amt, GET_MAX_MOVE(ch));
      }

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







