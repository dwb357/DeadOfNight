/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/10 09:59:30 $
*  $Revision: 1.67 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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
#include "util_num.h"

void do_bash(COMMAND_ARGS) {
    char_data *victim;
    int mods;
    const char* verb = (cmd == cmdBash) ? "bash" : "trip";
    int skill = (cmd == cmdBash) ? SKILL_BASH : SKILL_TRIP;

    if (!can_do(ch, skill, false))
        return;

    if (!(victim=set_target(ch, argument, skill)))
        return;

    if (ch->attackers > 3) {
        act("There's no room to $T!",
            true, ch, 0, verb, TO_CHAR);
        return;
    }

    if (victim->attackers >= 6) {
        act("You can't get close enough to them to $T!",
            true, ch, 0, verb, TO_CHAR);
        return;
    }

    if (MOUNTED(victim)) {
        act("You can't $T someone while they are mounted.",true,ch,0,verb,TO_CHAR);
        return;
    }

    if (IS_SET(victim->mob_act, ACT_HUGE)) {
        act("You can't possibly $T such a huge being.",true,ch,0,verb,TO_CHAR);
        return;
    }

    if (GET_MOVE(ch) < 10) {
        act("You don't have enough mobility to try and $T.",true,ch,0,verb,TO_CHAR);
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

    WAIT_STATE(ch, 4);
}

void do_retreat(COMMAND_ARGS) {
    char_data *fighting;
    char direction[MAX_INPUT_LENGTH];
    int dir;
    int was_room;
    bool did;

    if (!can_do(ch, SKILL_RETREAT, false))
        return;

    if (!(fighting = FindChar(ch->fighting))) {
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

    if((dir = search_block(direction, dirs, 0)) == -1) {
        send_to_char("Retreat yes, but which way?\n\r", ch);
        return;
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);

    if (!ValidMove(ch, dir)) {
        send_to_char("You try to retreat, but theres no way out!!\n\r",ch);
        return;
    }

    if (GET_POS(fighting)<POSITION_STANDING) {
        if (number(1, 101) > min(100,ch->skills[SKILL_RETREAT].learned+10)) {
            LearnFromMistake(ch, SKILL_RETREAT, 1);;
            act("You try to make a hasty retreat but trip over $N!",false,ch,0,fighting,TO_CHAR);
            act("$n tries to make a hasty retreat but $e trips over you!",false,ch,0,fighting,TO_VICT);
            act("$n tries to make a hasty retreat but $e trips over $N!",true,ch,0,fighting,TO_ROOM);
            return;
        }            
    } else {
        if (number(1, 101) > min(100,ch->skills[SKILL_RETREAT].learned)) {
            LearnFromMistake(ch, SKILL_RETREAT, 1);
            act("You try to make a hasty retreat but $N cuts you off!",false,ch,0,fighting,TO_CHAR);
            act("$n tries to make a hasty retreat but you cut $m off!",false,ch,0,fighting,TO_VICT);
            act("$n tries to make a hasty retreat but $N cuts $m off!",true,ch,0,fighting,TO_ROOM);
            return;
        }
    }


    act("You make a strategic retreat...",false,ch,0,0,TO_CHAR);
    act("$n makes a strategic retreat...",true,ch,0,0,TO_ROOM);

    was_room = ch->in_room;
    char_data* rider;
    if ((rider = FindChar(RIDDEN(ch))))
        did = MoveOne(rider, dir);
    else
        did = MoveOne(ch, dir);

    if(did) {
        stop_opponents(ch, was_room);
        stop_fighting(ch);
    }
}

/*** thief skills ***/

void do_backstab(COMMAND_ARGS) {
    char_data *victim;
    int mods;
    obj_data* wielded;
    int w_type;
    int skill = (cmd == cmdBackstab) ? SKILL_BACKSTAB : SKILL_CIRCLE;

    if (!can_do(ch, skill, false))
        return;

    if (NULL == (victim = set_target(ch, argument, skill)))
        return;

    if (cmd != cmdCircle) {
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
        if (victim->fighting == ch->Ident() && CAN_SEE(victim, ch)) {
            act("$E's paying far too much attention to you.",false,ch,0,victim,TO_CHAR);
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

    if (IS_SET(victim->mob_act, ACT_HUGE) && !IS_AFFECTED(ch, AFF_FLYING)) {
        act("$N is MUCH too large to backstab.",false,ch,0,victim,TO_CHAR);
        return;
    } else if (IS_SET(victim->mob_act, ACT_HUGE))
        act("You glide up quietly behind $N...",false,ch,0,victim,TO_CHAR);

    if (MOUNTED(victim) && !IS_AFFECTED(ch, AFF_FLYING)) {
        send_to_char("You can't possibly jump over their mount and backstab!\n\r", ch);
        return;
    }

    if (victim->attackers >= 3) {
        send_to_char("You can't get close enough to them to backstab!\n\r", ch);
        return;
    }

    if((wielded = FindObject(ch->equipment[WEAR_ONHAND])) != NULL)
        w_type = Getw_type(wielded);
    else
        w_type = ch->attack_type;

    if(w_type == 0) {
        send_to_char("You poke him in the ribs with your finger.\n\r", ch);
        act("$n just poked you in the ribs in a most violent fashion!",
            true,ch,0,victim,TO_VICT);
        return;
    } else if(!IsPiercing(w_type)) {
        send_to_char("Only piercing or stabbing weapons can be used to backstab.\n\r", ch);
        return;
    } else if(wielded && IS_SET(wielded->extra_flags, ITEM_TWO_HANDED)) {
        send_to_char("This thing is too big and unwieldy to finesse.\n\r", ch);
        return;
    }

    if(!StartFight(ch, victim, 1, false))
        return;

    if (cmd == cmdCircle) {
        act("$n circles around behind $N for a backstab...",
            true,ch,0,victim,TO_NOTVICT);
        act("You circle around behind $N for a backstab...",
            true,ch,0,victim,TO_CHAR);
        send_to_char("You notice some movement out of the corner of your eye.\n\r", victim);
    }

    if (IsUndead(victim)) {
        act("You place your weapon in the back of $N, piercing their vital organs\n\r...when they had some.",true,ch,0,victim,TO_CHAR);
        act("$n viciously places their weapon in the back of $N, with little effect.",true,ch,0,victim,TO_ROOM);
        act("$n tried to pierce your non-existent vital organs...",
            true,ch,0,victim,TO_VICT);
        use_move(ch, 10);
        hit(ch, victim, TYPE_UNDEFINED);
        return;
    }

    if (GET_RACE(victim) == RACE_SLIME) {
        act("You deftly plunge your weapon into the center of $N\n\r",true,ch,0,victim,TO_CHAR);
        act("$n viciously lunges at $N with reckless abandon, they must be brave!",true,ch,0,victim,TO_ROOM);
        act("$n leaps out of the shadows, trying to surprise you!\n\rAren't they amusing?",true,ch,0,victim,TO_VICT);
        act("You've been slimed!!!\n\rYou feel sick....you feel very sick.",true,ch,0,victim,TO_CHAR);
        act("$n has been slimed! Eeeew! They smell!",true,ch,0,victim,TO_ROOM);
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

    if ((cmd != cmdCircle) ||
            !NewSkillSave(ch, victim, SKILL_CIRCLE,2 - victim->attackers, 0)) {
        if (!ch->skills.empty() && GET_SKILL(ch, SKILL_BACKSTAB) &&
                (!AWAKE(victim) || !NewSkillSave(ch,victim,SKILL_BACKSTAB,mods,0))) {
            use_move(ch, 10);
            hit(ch,victim,SKILL_BACKSTAB);
        } else {
            use_move(ch, 5);
            if(IS_PC(ch))
                LearnFromMistake(ch, SKILL_BACKSTAB, 0);
            if(number(1,2) == 1)
                act("Damnit! You knew you should have inserted a little more to the left.",false,ch,0,victim,TO_CHAR);
            else
                act("Damnit! You knew you should have inserted a little more to the right.",false,ch,0,victim,TO_CHAR);
            hit(ch, victim, TYPE_UNDEFINED);
        }
    }

    /* check to make sure we didn't already kill them... */
    if(ch->fighting == victim->Ident()) {
        if (!victim->binded_by &&
                AWAKE(victim) &&
                number(1,99) <= (100/max((byte) 1, victim->attackers))) {
            act("$N is infuriated by your attack and turns to face you!",
                false, ch, 0, victim, TO_CHAR);
            act("$N is infuriated and turns to face $n!",
                true, ch, 0, victim, TO_NOTVICT);
            act("You are infuriated by $N's attack and turn to face them!",
                false, victim, 0, ch, TO_CHAR);
            switch_fighting(victim, ch);
        }
        AddHated(victim, ch);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

void do_throw(COMMAND_ARGS) {
    obj_data *obj;
    char arg1[MAX_INPUT_LENGTH],arg2[MAX_INPUT_LENGTH];
    int rng, dr;
    char_data *targ;

    if (!can_do(ch, SKILL_THROW, false))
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
    if (number(1,101) < GET_SKILL(ch, SKILL_THROW)) {
        act("You throw $p!",false,ch,obj,0,TO_CHAR);
        act("$n throws $p!",true,ch,obj,0,TO_ROOM);
        throw_weapon(obj,dr,targ,ch, SKILL_THROW);
    } else {
        act("You try to throw $p but clumsily drop it.",false,ch,obj,0,TO_CHAR);
        act("$n tries to throw $p but clumsily drops it.",true,ch,obj,0,TO_ROOM);
        obj_to_room(obj, ch->in_room);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_THROW, 0);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_pick(COMMAND_ARGS) {
    int percent;
    int door;
    room_direction_data *back = 0, *exitp ;
    obj_data *obj;
    room_data      *rp = real_roomp(ch->in_room);
    const char* error;

    if (!can_do(ch, SKILL_PICK_LOCK, false))
        return;

    percent=number(1,101);	/* 101% is a complete failure */

    if((error = find_container(ch, argument, &obj, &door)) != NULL) {
        send_to_char(error, ch);
    } else if(obj) {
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
        else if (percent > GET_SKILL(ch, SKILL_PICK_LOCK)) {
            send_to_char("You fail.\n\r", ch);
            LearnFromMistake(ch, SKILL_PICK_LOCK, false);
            charge_mana(ch, SKILL_PICK_LOCK, false);
        } else {
            charge_mana(ch, SKILL_PICK_LOCK, true);
            REMOVE_BIT(obj->value[1], CONT_LOCKED);
            send_to_char("*Click*\n\r", ch);
            act("$n fiddles with $p.", false, ch, obj, 0, TO_ROOM);
        }
    } else if(door >= 0) {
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
        else if (percent > GET_SKILL(ch, SKILL_PICK_LOCK)) {
            send_to_char("You fail.\n\r", ch);
            LearnFromMistake(ch, SKILL_PICK_LOCK, false);
            charge_mana(ch, SKILL_PICK_LOCK, false);
        } else {
            REMOVE_BIT(exitp->exit_info, EX_LOCKED);
            if (exitp->keyword)
                act("$n skillfully picks the lock of the $F.", 0, ch, 0,
                    exitp->keyword, TO_ROOM);
            else
                act("$n picks the lock.",true,ch,0,0,TO_ROOM);
            charge_mana(ch, SKILL_PICK_LOCK, true);
            send_to_char("The lock quickly yields to your skills.\n\r", ch);
            /* now for unlocking the other side, too */
            rp = real_roomp(exitp->to_room);
            if (rp &&
                    (back = rp->dir_option[rev_dir[door]]) &&
                    back->to_room == ch->in_room )
                REMOVE_BIT(back->exit_info, EX_LOCKED);
        }
    } else {
        print_ch(ch, "Ack!  error here\n\r");
        print_log("find_container returned unexpected success");
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

bool IsCivilized(int room) {
    room_data*	rp = real_roomp(room);

    return rp && IS_SET(rp->room_flags, CIVILIZED);
}

void FailSteal(char_data* ch, char_data* victim, int percent,
               const char* mVict, const char* mOthers) {

    send_to_char("Oops...\n\r", ch);

    // should really update all this code to give each individual in
    // the room that's not otherwise occupied a chance of noticing the
    // failed attempt
    switch(GET_POS(victim)) {
    case POSITION_DEAD:		// incapacitate or worse there's no
    case POSITION_MORTALLYW:	// chance you'll get caught
    case POSITION_INCAP:
        return;

    default:			// victims alert, see if they caught us
        if(!NewSkillSave(ch, victim, SKILL_STEAL, percent, 0))
            return;		// didn't notice
        break;

    case POSITION_STUNNED:	// victim's stunned, it's a bit
        // tougher for them to notice
        if(!NewSkillSave(ch, victim, SKILL_STEAL, percent - 4, 0))
            return;		// didn't notice
        update_pos(victim);
        if(GET_POS(victim) > POSITION_STUNNED)
            act("In your clumsiness, you arouse $N!",
                true, ch, 0, victim, TO_CHAR);
        break;

    case POSITION_SLEEPING:	// if they're sleeping they're real
        // unlikely to notice
        if(!NewSkillSave(ch, victim, SKILL_STEAL, percent - 8, 0))
            return;		// didn't notice
        if(IS_AFFECTED(victim, SPELL_SLEEP))
            affect_from_char(victim, SPELL_SLEEP);
        SET_POS(victim, POSITION_SITTING);
        act("In your clumsiness, you awaken $N!",
            true, ch, 0, victim, TO_CHAR);
        break;

    }

    // unhide/holy veil them if they got caught
    if(IsUndead(victim))
	bit_affect_from_char(ch, AFF_HOLY_VEIL);
    bit_affect_from_char(ch, AFF_HIDE);

    // don't flag 'em a thief unless they actually get caught
    if(IS_PC(ch) && IS_PC(victim) && IsCivilized(ch->in_room)) {
        SET_BIT(ch->flags, PLR_THIEF);
        room_data* room = real_roomp(victim->in_room);
        const char* placename = room ? room->name.c_str() : "nowhere";
        print_log("%s noticed %s's attempted steal in room %s(%ld) - flagged THIEF.",
                  GET_NAME(victim).c_str(), GET_NAME(ch).c_str(),
                  placename, victim->in_room);
    }

    act(mOthers, false, ch, 0, victim, TO_NOTVICT);

    if(AWAKE(victim)) {
        act(mVict, false, ch, 0, victim, TO_VICT);

        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
            char_data* o = real_character(ch);

            if(GET_NAME(o) && IS_PC(victim))
                print_ch(victim,"You recognize that mobile as %s!\n\r",
                         GET_NAME(o).c_str());
        }
        if (IS_SET(victim->mob_act, ACT_NICE_THIEF)) {
            char buf[256];
            snprintf(buf, sizeof(buf),  "%s is a bloody thief.", GET_NAME(ch).c_str());
            do_shout(victim, buf, cmd_fake);
            send_to_char("Don't you ever do that again!\n\r", ch);
        } else if(!IS_PC(victim)) {
            //safe because victim isnt PC.
            hit(victim, ch, TYPE_UNDEFINED);
        }
    }
}

void do_steal(COMMAND_ARGS) {
    char_data *victim;
    obj_data *obj = 0;
    char obj_name[MAX_INPUT_LENGTH];
    int percent = 0;
    int gold, eq_pos = -1;
    room_data* rp;

    if (!can_do(ch, SKILL_STEAL, false))
        return;

    if((rp = real_roomp(ch->in_room)) && IS_SET(rp->room_flags, NOSTEAL)) {
        send_to_char("You think you oughtn't do that here.\n\r", ch);
        return;
    }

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

    if (str_cmp(obj_name, "coins") && str_cmp(obj_name,"gold")) {
        if (!(obj = get_obj_in_list_vis(ch, obj_name, victim->carrying))) {
            obj_data* obj_tmp;
            for (eq_pos = 1; (eq_pos < MAX_WEAR); eq_pos++)
                if ((obj_tmp = FindObject(victim->equipment[eq_pos])) &&
                        (isname(obj_name, OBJ_NAME(obj_tmp))) &&
                        CAN_SEE_OBJ(ch,obj_tmp)) {
                    obj = obj_tmp;
                    break;
                }

            if (!obj) {
                act("$E has not got that item.",false,ch,0,victim,TO_CHAR);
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
    }

    /* 101% is a complete failure */
    percent -= dex_app_skill[GET_DEX(ch)].p_pocket;

    percent /= 5;

    if(NewSkillSave(ch, victim, SKILL_STEAL, percent, 0)) {
        unhide(ch);
        if(obj)
            FailSteal(ch, victim, percent,
                      "$n tried to steal something from you!",
                      "$n tried to steal something from $N!");
        else
            FailSteal(ch, victim, percent,
                      "You catch $n with their hands in your pocket.",
                      "$n tried to steal from $N.");
        LearnFromMistake(ch, SKILL_STEAL, 0);
    } else if(obj) {
        if(((IS_CARRYING_N(ch) + 1) >= CAN_CARRY_N(ch)) ||
                ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) >= CAN_CARRY_W(ch))) {
            send_to_char("You cannot carry that much.\n\r", ch);
        } else {
            if(OccurToObj(obj, ch, occurSteal, cmd_fake, NULL))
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
            if(NODUPLICATES) {
                do_save(ch, "", cmd_fake);
                do_save(victim, "", cmd_fake);
            }
        }
    } else {
        /* Steal some gold coins */
        gold = (int) ((GET_GOLD(victim)*number(1,10))/100);
        if (gold > 0) {
            GET_GOLD(ch) += gold;
            GET_GOLD(victim) -= gold;
            print_ch(ch, "Bingo! You got %d gold coins.\n\r", gold);
        } else {
            send_to_char("You couldn't get any gold...\n\r", ch);
        }
    }
}

void do_hide(COMMAND_ARGS) {
    int mod;

    mod = 0;
    if (!can_do(ch, SKILL_HIDE, false))
        return;

    CountChBits(ch, ITEM_HUM, HIDE_NOISE_LIMIT, &mod);
    if(mod >= HIDE_NOISE_LIMIT) {
        send_to_char("Are you daft? How can you possibly hide making that much noise?\n\r",ch);
        return;
    }
    mod *= HIDE_NOISE_PENALTY;


    if (IS_AFFECTED(ch, AFF_HIDE)) {
        REMOVE_BIT(ch->i_affected_by, AFF_HIDE);
	bit_affect_from_char(ch, AFF_HIDE);
        act("You quietly step out the shadows.",true,ch,0,0,TO_CHAR);
        act("$n quietly steps out the shadows.",true,ch,0,0,TO_ROOM);
        return;
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*2);
    act("You try to conceal yourself as best as possible...",true,ch,0,0,TO_CHAR);
    if (number(1,101) <= (GET_SKILL(ch, SKILL_HIDE) - mod))
        SET_BIT(ch->affected_by, AFF_HIDE);
    else
	LearnFromMistake(ch, SKILL_HIDE, true);
}

void do_sneak(COMMAND_ARGS) {

    int mod;

    mod = 0;
    if (!can_do(ch, SKILL_SNEAK, false))
        return;

    CountChBits(ch, ITEM_HUM, SNEAK_NOISE_LIMIT, &mod);
    if(mod >= SNEAK_NOISE_LIMIT) {
        send_to_char("Attempting to move silently when you are making that much noise?\n\r", ch);
        return;
    }

    mod *= SNEAK_NOISE_PENALTY;


    if (IS_AFFECTED(ch, AFF_SNEAK)) {
        REMOVE_BIT(ch->affected_by, AFF_SNEAK);
        REMOVE_BIT(ch->i_affected_by, AFF_SNEAK);
        act("Your nerves calm a bit as you stop sneaking about.",true,ch,0,0,TO_CHAR);
        return;
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*2);

    act("You try to move as silently as possible...",true,ch,0,0,TO_CHAR);
    if (number(1,101) <= (GET_SKILL(ch, SKILL_SNEAK) - mod))
        SET_BIT(ch->affected_by, AFF_SNEAK);
    else
	LearnFromMistake(ch, SKILL_SNEAK, true);
}

bool search_object(char_data* ch, obj_data* obj, int chance);
void search_room(char_data* ch, int chance);
int search_exit(char_data* ch, room_data* rp,
                int dir, int chance);

void do_search(COMMAND_ARGS) {
    char                item[MAX_INPUT_LENGTH];
    obj_data*    obj;
    room_data*   rp;
    int                 chance;
    int                 dir;

    if (!can_do(ch, SKILL_SEARCH, false))
        return;

    only_argument(argument, item);

    if(IS_IMMORTAL(ch))
        chance = 200;
    else {
        chance = ((50 + GET_MAX_LEVEL(ch)) *
                  GET_SKILL(ch, SKILL_SEARCH) / 100);
        chance += dex_app_skill[GET_DEX(ch)].traps;
    }

    if(!*item)
        search_room(ch, chance);
    else if((dir = search_block(item, dirs, 0)) >= 0) {
        if((rp = real_roomp(ch->in_room)) == NULL)
            send_to_char("Where are you anyway?\n\r", ch);
        else if(!search_exit(ch, rp, dir, chance)) {
            LearnFromMistake(ch, SKILL_SEARCH, false);
            send_to_char("You find nothing.\n\r", ch);
        }
    } else if((obj = get_obj_vis(ch, item)) == NULL)
        send_to_char("You can't find it!\n\r", ch);
    else if(!search_object(ch, obj, chance)) {
        LearnFromMistake(ch, SKILL_SEARCH, false);
        send_to_char("It appears to be safe!\n\r", ch);
    }

    charge_mana(ch, SKILL_SEARCH, true);

    WAIT_STATE(ch, 2 * PULSE_VIOLENCE);
}

bool search_object(char_data* ch, obj_data* obj, int chance) {
    if(!CAN_SEE_OBJ(ch, obj))
        return false;

    if((obj->type_flag == ITEM_TRAP) &&
            (number(1, 100) < chance)) {
        act("$p is trapped!", true, ch, obj, NULL, TO_CHAR);
        return true;
    } else if((obj->type_flag == ITEM_TRAP) && (number(1, 100) >= chance))
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_SEARCH, 1);

    return false;
}

void search_room(char_data* ch, int chance) {
    room_data*   rp;
    int                 dir;
    int                 found = 0;

    if((rp = real_roomp(ch->in_room)) == NULL) {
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

    OBJ_IN_GDLIST(obj, rp->contents) {
        if(search_object(ch, obj, chance))
            found++;
    } END;

    if(!found) {
        LearnFromMistake(ch, SKILL_SEARCH, false);
        send_to_char("You find nothing!\n\r", ch);
    }
}

int search_exit(char_data* ch, room_data* rp,
                int dir, int chance) {
    int                         found = 0;
    room_direction_data* exit;

    if((exit = rp->dir_option[dir]) != NULL) {
        room_data*       dest;
        int                     seen = 1;

        /* is the exit secret? */
        if(IS_SET(exit->exit_info, EX_SECRET)) {
            seen = number(1,100) < chance;
            if(seen) {
                print_ch(ch, "You find a secret exit to the %s.\n\r",
                         (const char*) dirs[dir]);
                found++;
            }
        }

        /* what's on the other side? */
        if(seen && !(exit->exit_info & EX_CLOSED)) {
            if((dest = real_roomp(exit->to_room)) == NULL)
                send_to_char("It leads to the void!\n\r", ch);
            else if((dest->room_flags & DEATH) &&
                    (number(1, 100) < chance)) {
                print_ch(ch, "You find a fatal trap to the %s.\n\r",
                         (const char*) dirs[dir]);
                found++;
            } else if((dest->tele_targ > 0) &&
                      (dest->tele_time > 0) &&
                      (number(1, 100) < chance)) {
                print_ch(ch, "You find a shifting mechanism near the %s.\n\r",
                         (const char*) dirs[dir]);
                found++;
            }
        }
    }

    return found;
}

void do_appraise(COMMAND_ARGS) {
    char item[MAX_INPUT_LENGTH];
    obj_data* it;
    int diff;

    if(!can_do(ch, SKILL_APPRAISE, false))
        return;

    argument = get_quoted(argument, item);

    if(!*item)
        send_to_char("Appraise what?\n\r", ch);
    else if(!(it = get_obj_vis_accessible(ch, item)))
        send_to_char("You can't seem to find it.\n\r", ch);
    else if((diff = GET_SKILL(ch, SKILL_APPRAISE) - number(1, 100)) > 0) {				// success
        print_ch(ch, "You'd guess it's value at %ld coins.\n\r",
                 it->cost * 100 / (98 + number(1, 3)));
    } else {				// failure
        LearnFromMistake(ch, SKILL_APPRAISE, true);
        print_ch(ch, "You'd guess it's value at %ld coins.\n\r",
                 it->cost * 100 / (100 - diff + number(1, -2 * diff)));
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}


void do_climb(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    int dir;
    room_direction_data* exit;
    room_data* dest;

    if(!can_do(ch, SKILL_CLIMB, false))
        return;

    argument = get_quoted(argument, name);

    if(!*name)
        send_to_char("Climb what?\n\r", ch);
    else if((dir = find_exit(ch, name)) < 0)
        send_to_char("You can't seem to find it.\n\r", ch);
    else if(!(exit = EXIT(real_roomp(ch->in_room), dir)))
        send_to_char("You see no where to climb there.\n\r", ch);
    else if(!IS_SET(exit->exit_info, EX_ISDOOR) ||
            !IS_SET(exit->exit_info, EX_CLOSED))
        send_to_char("Why don't you just walk through?\n\r", ch);
    else if(!IS_SET(exit->exit_info, EX_CLIMB))
        send_to_char("You see no way to scale that.\n\r", ch);
    else if(number(1, 100) >= GET_SKILL(ch, SKILL_CLIMB)) {
        send_to_char("You fail in your attempt.\n\r", ch);
        LearnFromMistake(ch, SKILL_CLIMB, false);
    } else if(!(dest = real_roomp(exit->to_room))) {
        send_to_char("Internal Error\n\r", ch);
        print_log("%s in room #%ld with bad exits",
                  GET_REAL_NAME(ch).c_str(), ch->in_room);
    } else {
        const char* desc;
        char buf[256];

        if(exit->keyword)
            desc = exit->keyword;
        else {
            desc = buf;
            snprintf(buf, sizeof(buf), "the exit to the %s", (const char*) dirs[dir]);
        }

        act("You scale $T.", false, ch, NULL, desc, TO_CHAR);
        act("$n scales $T.", true, ch, NULL, desc, TO_ROOM);

        char_from_room(ch);
        char_to_room(ch, exit->to_room);

        if(!(exit = EXIT(dest, rev_dir[dir])))
            act("$n drops in from out of nowhere.",
                true, ch, NULL, desc, TO_ROOM);
        else {
            if(exit->keyword)
                desc = exit->keyword;
            else {
                desc = buf;
                snprintf(buf, sizeof(buf), "the exit to the %s", (const char*) dirs[dir]);
            }

            act("$n drops down from $T.", true, ch, NULL, desc, TO_ROOM);
        }

        do_look(ch, "", cmd_fake);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

class blinded_by_dirt : public affected_type {
public:
    blinded_by_dirt(char_data* ch, char_data* vict)
            : affected_type(vict, ch,
                            SPELL_TYPE_SPELL, SKILL_DIRT_THROW,
                            0, 0,
                            APPLY_NONE, 0, AFF_BLIND,
                    APPLY_LAST) {}

    void show_expire(void) {
        char_data* holdtemp = dynamic_cast<char_data*>(holder());
        if (holdtemp) {
            send_to_char("You rub the dirt from your eyes.\n\r", holdtemp);
            act("$n rubs the dirt from their eyes.",
                true, holdtemp, NULL, NULL, TO_ROOM);
        }
    }

    void requeue(void) {
        queue(next_pulse(PULSE_VIOLENCE / 2 + number(1, PULSE_VIOLENCE)),
              true);
    }

    void process(int when_in) {
        if(!holder() || !caster()) {
            delete this;
            return;
        }

        expire();
    }
};

void do_dirt_throw(COMMAND_ARGS) {
    char_data* opp = 0;

    if(!can_do(ch, SKILL_DIRT_THROW, false))
        return;

    if(NULL == (opp = set_target(ch, argument, SKILL_DIRT_THROW)))
        return;

    if(NewSkillSave(ch, opp, SKILL_DIRT_THROW, 0, 0)) {
        send_to_char("You ineffectually toss dirt around.\n\r", ch);
        act("$n tosses some dirt at $N.",
            false, ch, NULL, opp, TO_ROOM);
        act("$n tosses some dirt at you.",
            false, ch, NULL, opp, TO_VICT);

        if(ch != opp) {
            LearnFromMistake(ch, SKILL_DIRT_THROW, false);
            player_attack(ch, opp);
            StartFight(opp, ch, false, false);
        }
    } else if(!parry_check(ch, opp, SKILL_DIRT_THROW)) {
        send_to_char("You toss dirt in their eyes.\n\r", ch);
        act("$n tosses dirt in $N's eyes.",
            false, ch, NULL, opp, TO_ROOM);
        act("$n tosses dirt in your eyes.",
            false, ch, NULL, opp, TO_VICT);

        affected_type*	affect = find_affect(opp, SKILL_DIRT_THROW);

        if(0 == affect)
            affect = new blinded_by_dirt(ch, opp);
        affect->requeue();

        if(ch != opp) {
            player_attack(ch, opp);
            StartFight(opp, ch, false, false);
        }
    }

    WAIT_STATE(ch, 4);
}

void do_palm(COMMAND_ARGS) {
    char	arg1[MAX_INPUT_LENGTH];
    char	arg2[MAX_INPUT_LENGTH];
    obj_data*	targ = NULL;
    obj_data*	cont = NULL;
    bool	succ;

    if(!can_do(ch, SKILL_SLEIGHT, false))
        return;

    argument_interpreter(argument, arg1, arg2);

    if(!*arg1) {
        send_to_char("Palm what?\n\r", ch);
        return;
    }

    if(*arg2)			// palm <targ> <cont>
    {
        if(!(cont = get_obj_vis_accessible(ch, arg2))) {
            print_ch(ch, "You can't find %s\n\r", arg2);
            return;
        }

        if(!(targ = get_obj_in_list_vis(ch, arg1, cont->contains))) {
            print_ch(ch, "The %s isn't in %s\n\r", arg1, OBJ_NAME(cont).c_str());
            return;
        }
    } else if(!(targ = get_obj_in_list_vis(ch, arg1,
                                           real_roomp(ch->in_room)->contents))) {
        print_ch(ch, "You can't find %s\n\r", arg1);
        return;
    }

    if(!(succ = (number(1, 100) < GET_SKILL(ch, SKILL_SLEIGHT)))) {
        LearnFromMistake(ch, SKILL_SLEIGHT, true);
        // failed palm unhides you
        unhide(ch);
    }

    get_object(ch, targ, cont, succ);

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

void do_place(COMMAND_ARGS) {
    char	arg1[MAX_INPUT_LENGTH];
    char	arg2[MAX_INPUT_LENGTH];
    obj_data*	targ = NULL;
    obj_data*	cont = NULL;
    char_data*	vict = NULL;
    bool	succ;

    if(!can_do(ch, SKILL_SLEIGHT, false))
        return;

    argument_interpreter(argument, arg1, arg2);

    if(!*arg1) {
        send_to_char("Place what?\n\r", ch);
        return;
    }

    if(!(targ = get_obj_in_list_vis(ch, arg1, ch->carrying))) {
        send_to_char("You can't seem to find it.\n\r", ch);
        return;
    }

    succ = number(1, 100) < GET_SKILL(ch, SKILL_SLEIGHT);

    if(*arg2)			// place <object> <dest>
    {
        int bits = (FIND_CHAR_ROOM | FIND_OBJ_INV |
                    FIND_OBJ_ROOM | FIND_OBJ_EQUIP);

        if(!(bits = generic_find(arg2, bits, ch, &vict, &cont))) {
            send_to_char("You can't seem to find it.\n\r", ch);
            return;
        }

        if(vict == ch) {
            send_to_char("You barely notice you giving it to yourself.\n\r",
                         ch);
            return;
        } else if(vict)		// place <object> <person>
        {
            give_object(ch, targ, vict, succ);
        } else if(cont == targ) {
            send_to_char("You can't seem to fold it in on itself.\n\r", ch);
            return;
        } else			// place <object> <container>
        {
            put_object(ch, targ, cont, succ);
        }
    } else			// place <object>
    {
        drop_object(ch, targ, succ);
    }

    if(!succ) {
        LearnFromMistake(ch, SKILL_SLEIGHT, true);
        // failed place unhides you
        unhide(ch);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE);
}
