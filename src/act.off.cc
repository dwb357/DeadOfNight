/**************************************************************************
 *  file: act.offensive.c , Implementation of commands.    Part of DIKUMUD *
 *  Usage : Offensive commands.                                            *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/10/13 10:48:30 $
*  $Revision: 1.39 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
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
#include "actor.h"
#include "util_num.h"

void do_hit(COMMAND_ARGS) {
    char arg[MAX_INPUT_LENGTH];
    char_data *victim;

    if (check_peaceful(ch,
                       "You feel too peaceful to contemplate violence.\n\r"))
        return;

    only_argument(argument, arg);

    if (!*arg) {
        send_to_char("Hit who?\n\r", ch);
    } else if(!(victim = get_char_room_vis(ch, arg))) {
        send_to_char("They aren't here.\n\r", ch);
    } else if (victim == ch) {
        send_to_char("You hit yourself..OUCH!.\n\r", ch);
        act("$n hits $mself, and says OUCH!", FALSE, ch, 0, victim, TO_ROOM);
    } else if (IS_PC(victim) && (GET_MAX_LEVEL(ch) < 5)) {
        send_to_char("You can not attack players until you reach level 5.\n\r", ch);
    } else if(!CanHurt(ch, victim)) {
        send_to_char("Leave the gods alone.\n\r", ch);
    } else if (IS_AFFECTED(ch, AFF_CHARM) && (ch->master == victim->Ident())) {
        act("$N is just such a good friend, you simply can't hit $M.",
            FALSE, ch,0,victim,TO_CHAR);
    } else if(FIGHTING(ch)) {
        send_to_char("You do the best you can!\n\r",ch);
    } else {
        hit(ch, victim, TYPE_UNDEFINED);
        WAIT_STATE(ch, 3);
    }
}

void do_kill(COMMAND_ARGS) {
    char arg[MAX_INPUT_LENGTH];
    char_data *victim;

    if ((GET_TRUST(ch) < TRUST_LRGOD) || IS_NPC(ch)) {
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
    else {
        act("You chop $M to pieces! Ah! The blood!",
            FALSE, ch, 0, victim, TO_CHAR);
        act("$N chops you to pieces!", FALSE, victim, 0, ch, TO_CHAR);
        act("$n brutally slays $N", FALSE, ch, 0, victim, TO_NOTVICT);
        raw_kill(victim);
    }
}

static void order_follower(char_data* ch,
                           char_data* victim,
                           char* command) {
    char buf[MAX_STRING_LENGTH];

    if(check_soundproof(victim) ||
            (victim->master!=ch->Ident()) ||
            !IS_AFFECTED(victim, AFF_CHARM))
        act("$n has an indifferent look.", FALSE, victim, 0, 0, TO_ROOM);
    else {
        snprintf(buf, sizeof(buf), "$N orders you to '%s'", command);
        act(buf, FALSE, victim, 0, ch, TO_CHAR);
        victim->ordered_by=ch->Ident();
        BEGIN_ACTOR(victim) {
            command_interpreter(victim, command, 1);
        }
        END_ACTOR
    }
}

void do_order(COMMAND_ARGS) {
    char namebuf[MAX_INPUT_LENGTH];
    char message[MAX_INPUT_LENGTH];
    char buf[MAX_INPUT_LENGTH];
    char* name = namebuf;
    bool found = false;
    int org_room;
    char_data* victim = 0;
    int all_f = 0;

    if (apply_soundproof(ch))
        return;

    half_chop(argument, name, message);

    if (!*name || !*message)
        send_to_char("Order who to do what?\n\r", ch);
    else if(IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char(
            "Your superior would not aprove of you giving orders.\n\r",ch);
        return;
    } else if(!str_cmp("follower", name) ||
              !str_cmp("followers", name) ||
              !str_cmp("all", name) ||
              (all_f = !strncmp("all.", name, 4))) {
        if(all_f)
            name += 4;
        else
            name = 0;

        snprintf(buf, sizeof(buf), "$n issues the order '%s'.", message);
        act(buf, FALSE, ch, 0, victim, TO_ROOM);

        org_room = ch->in_room;

        EACH_FOLLOWER(ch, dude)
            if( dude != 0 )
                if(org_room == dude->in_room &&
                        IS_AFFECTED(dude, AFF_CHARM) &&
                        (!name || isname(name, GET_IDENT(dude)))) {
                    found = true;
                    order_follower(ch, dude, message);
                }
        END;

        if (found)
            send_to_char("Ok.\n\r", ch);
        else
            send_to_char("Nobody here is a loyal subject of yours!\n\r", ch);
    } else if(!(victim = get_char_room_vis(ch, name)))
        send_to_char("That person isn't here.\n\r", ch);
    else if(ch == victim) {
        send_to_char(
            "You obviously suffer from Multiple Personality Disorder.\n\r",
            ch);
    } else {
        act("$n gives $N an order.", FALSE, ch, 0, victim, TO_ROOM);
        order_follower(ch, victim, message);
    }
}

void do_flee(COMMAND_ARGS) {
    int i, attempt, die, percent, was_room;
    room_data*	rp;

    if (!ch->fighting) {
        send_to_char("You're not fighting, why flee?\n\r", ch);
        return;
    }

    if(IS_AFFECTED(ch, AFF_BERSERK) && cmd) {
        send_to_char("Flee ??? NEVER !\n\r", ch);
        return;
    }

    if (IS_AFFECTED(ch, AFF_PARALYSIS))
        return;
    if (GET_POS(ch)<POSITION_SLEEPING)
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
        SET_POS(ch, POSITION_STANDING);
        return;
    }

    rp = real_roomp(ch->in_room);

    for(i = number(2,4) ; i > 0 ; --i) {
        attempt = number(0, 5);	/* Select a random direction */
        if (CAN_GO(rp, attempt) &&
                !IS_SET(real_roomp(EXIT(rp, attempt)->to_room)->room_flags, DEATH)) {
            act("$n panics, and attempts to flee.", TRUE, ch, 0, 0, TO_ROOM);
            was_room = ch->in_room;
            char_data* rider;
            if ((rider = FindChar(RIDDEN(ch)))) {
                die = MoveOne(rider, attempt);
            } else {
                die = MoveOne(ch, attempt);
            }
            if (die == 1) {
                char_data*	opp = FindChar(ch->fighting);

                /* The escape has succeded. We'll be nice. */
                if(opp) {
                    experience_t loose = GET_MAX_LEVEL(ch) * GET_MAX_LEVEL(opp);
                    loose = min(loose, GET_EXP(ch));

                    if(!IS_PC(ch)) {
                        if (!IS_SET(ch->mob_act, ACT_AGGRESSIVE)) {
                            AddFeared(ch, opp);
                        } else {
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
                    } else
                        gain_exp(ch, -loose, TRUE);
                }

                send_to_char("You flee head over heels.\n\r", ch);
            } else {
                act("$n tries to flee, but is too exhausted!",
                    TRUE, ch, 0, 0, TO_ROOM);
            }
            return;
        }
    } /* for */

    /* No exits were found */
    send_to_char("PANIC! You couldn't escape!\n\r", ch);
}

void do_assist(COMMAND_ARGS) {
    char_data *victim, *tmp_ch;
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

    if (ch->fighting == victim->Ident()) {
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

    WAIT_STATE(victim, 3); /* same as hit */
}

void do_wimp(COMMAND_ARGS) {
    send_to_char("use \"set wimpy\" instead\n\r", ch);
}
