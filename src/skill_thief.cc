#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "race.h"
#include "spells.h"
#include "skills.h"
#include "utils.h"
#include "comm.h"
#include "fight.h"
#include "constants.h"
#include "utility.h"
#include "newsaves.h"
#include "db.h"
#include "handler.h"
#include "util_str.h"
#include "act.h"
#include "opinion.h"
#include "find.h"
#include "interp.h"
#include "multiclass.h"
#include "occur.h"
 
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
	use_move(ch, 5);
        if (GET_POS(victim) > POSITION_DEAD) {
            DamageMessages(ch, victim, 0, skill);
            ch->position=POSITION_SITTING;
            update_pos(victim);
            LearnFromMistake(ch, skill, 0);
        }
    } else {
	use_move(ch, 10);
        if (GET_POS(victim) > POSITION_DEAD) {
            DamageMessages(ch, victim, 1, skill);
            victim->position=POSITION_SITTING;
            update_pos(victim);
            WAIT_STATE(victim, PULSE_VIOLENCE / 2);
        }
    }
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
	LearnFromMistake(ch, SKILL_RETREAT, 1);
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

    if (!ch->equipment[WEAR_ONHAND])
    {
	send_to_char("You poke him in the ribs with your finger.\n\r", ch);
        act("$n just poked you in the ribs in a most violent fashion!",
	    TRUE,ch,0,victim,TO_VICT);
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
 
    if (ch->equipment[WEAR_ONHAND]->value[3] != 11 &&
        ch->equipment[WEAR_ONHAND]->value[3] != 1  &&
        ch->equipment[WEAR_ONHAND]->value[3] != 10) {
        send_to_char("Only piercing or stabbing weapons can be used to backstab.\n\r", ch);
        return;
    }

    if(!StartFight(ch, victim, 1))
	return;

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
	use_move(ch, 10);
	hit(ch, victim, TYPE_UNDEFINED);
	return;
    }

    if (GET_RACE(victim) == RACE_SLIME) {
	act("You deftly plunge your weapon into the center of $N\n\r",TRUE,ch,0,victim,TO_CHAR);
	act("$n viciously lunges at $N with reckless abandon, they must be brave!",TRUE,ch,0,victim,TO_ROOM);
	act("$n leaps out of the shadows, trying to surprise you!\n\rAren't they amusing?",TRUE,ch,0,victim,TO_VICT);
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
	!NewSkillSave(ch, victim, SKILL_CIRCLE,2 - victim->attackers, 0))
    {
	if (ch->skills && ch->skills[SKILL_BACKSTAB].learned &&
	    (!AWAKE(victim) || !NewSkillSave(ch,victim,SKILL_BACKSTAB,mods,0))) {
	    use_move(ch, 10);
            hit(ch,victim,SKILL_BACKSTAB);
	} else {
	    use_move(ch, 5);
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
    int percent;
    int door;
    struct room_direction_data *back = 0, *exitp ;
    struct obj_data *obj;
    struct room_data      *rp = real_roomp(ch->in_room);
    const char* error;
    
    if (!can_do(ch, SKILL_PICK_LOCK, FALSE))
	return;

    percent=number(1,101);	/* 101% is a complete failure */

    if((error = find_container(ch, argument, &obj, &door)) != NULL)
    {
	send_to_char(error, ch);
    }
    else if(obj)
    {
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
	else if (percent > ch->skills[SKILL_PICK_LOCK].learned)
	{
	    send_to_char("You fail.\n\r", ch);
	    LearnFromMistake(ch, SKILL_PICK_LOCK, false);
	    charge_mana(ch, SKILL_PICK_LOCK, false);
	}
	else
	{
	    charge_mana(ch, SKILL_PICK_LOCK, true);
	    REMOVE_BIT(obj->value[1], CONT_LOCKED);
	    send_to_char("*Click*\n\r", ch);
	    act("$n fiddles with $p.", FALSE, ch, obj, 0, TO_ROOM);
	}
    }
    else if(door >= 0)
    {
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
	else if (percent > ch->skills[SKILL_PICK_LOCK].learned)
	{
	    send_to_char("You fail.\n\r", ch);
	    LearnFromMistake(ch, SKILL_PICK_LOCK, false);
	    charge_mana(ch, SKILL_PICK_LOCK, false);
	}
	else 
	{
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
    else
    {
	print_ch(ch, "Ack!  error here\n\r");
	print_log("find_container returned unexpected success");
    }
}

bool IsCivilized(int room)
{
    room_data*	rp = real_roomp(room);

    return rp && IS_SET(rp->room_flags, CIVILIZED);
}

void FailSteal(struct char_data* ch, struct char_data* victim, int percent,
               char* mVict, char* mOthers)
{
    act("Oops..", FALSE, ch,0,0,TO_CHAR);

    if(IS_PC(ch) && IS_PC(victim) && IsCivilized(ch->in_room))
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
                print_ch(victim,"You recognize that mobile as %s!\n\r",
			 GET_NAME(o));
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
    int percent;
    int gold, eq_pos = -1;

    if (!can_do(ch, SKILL_STEAL, FALSE))
      return;

    argument = one_argument(argument, obj_name);

    if (!(victim=set_target(ch, argument, SKILL_STEAL)))
       return;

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
 
    if (IS_IMMORTAL(victim))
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
                if(eq_pos==WEAR_ONHAND && victim->equipment[LOADED]) {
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
                print_ch(ch, "Bingo! You got %d gold coins.\n\r", gold);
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
	{
	    LearnFromMistake(ch, SKILL_SEARCH, false);
            send_to_char("You find nothing.\n\r", ch);
	}
    }
    else if((obj = get_obj_vis(ch, item)) == NULL)
        send_to_char("You can't find it!\n\r", ch);
    else if(!search_object(ch, obj, chance))
    {
	LearnFromMistake(ch, SKILL_SEARCH, false);
        send_to_char("It appears to be safe!\n\r", ch);
    }
    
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
    {
	LearnFromMistake(ch, SKILL_SEARCH, false);
        send_to_char("You find nothing!\n\r", ch);
    }
}

int search_exit(struct char_data* ch, struct room_data* rp,
                int dir, int chance)
{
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
                print_ch(ch, "You find a secret exit to the %s.\n\r",
                        dirs[dir]);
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
                print_ch(ch, "You find a fatal trap to the %s.\n\r",
                        dirs[dir]);
                found++;
            }
            else if((dest->tele_targ > 0) &&
                    (dest->tele_time > 0) &&
                    (number(1, 100) < chance))
            {
                print_ch(ch, "You find a shifting mechanism near the %s.\n\r",
                        dirs[dir]);
                found++;
            }
        }
    }

    return found;
}

