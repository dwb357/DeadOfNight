/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: sedmonds $
*  $Date: 2002/12/10 22:38:21 $
*  $Revision: 1.43 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include <cctype>

#include "structs.h"
#include "config.h"
#include "race.h"
#include "spells.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "interp.h"
#include "fight.h"
#include "utility.h"
#include "multiclass.h"
#include "skills.h"
#include "act.h"
#include "magicutils.h"
#include "newsaves.h"
#include "util_str.h"
#include "find.h"
#include "multiclass.h"
#include "utils.h"
#include "occur.h"
#include "periodic.h"
#include "timers.h"
#include "vnum.h"
#include "channels.h"
#include "util_num.h"
#include "spell_util.h"

void do_bleed(COMMAND_ARGS) {
    // use the social if they don't have the skill
    if(ch->skills.empty() || GET_SKILL(ch, SKILL_BLEED) == 0) {
        do_action(ch, argument, cmd);
        return;
    }

    // get victim's name
    char	vict_name[MAX_INPUT_LENGTH];
    argument = one_argument(argument, vict_name);

    // find victim
    char_data*	vict = NULL;
    obj_data*	corpse = NULL;

    if(generic_find(vict_name,
                    FIND_CHAR_ROOM | FIND_OBJ_INV |
                    FIND_OBJ_ROOM | FIND_OBJ_EQUIP,
                    ch, &vict, &corpse) == 0) {
        send_to_char("They don't seem to be around.\n\r", ch);
        return;
    }

    // see if we can this here
    if(!can_do(ch, SKILL_BLEED, false))
        return;

    // gotta be hungry and thirsty
    if(GET_COND(ch, THIRST) > 23) {
        send_to_char("You are too full to bleed anybody.\n\r", ch);
        return;
    }

    // check if we're bleeding a corpse
    if(corpse) {
        if(GET_MAX_LEVEL(ch) > 10) {
            send_to_char("You're too proud to drink from something dead.\n\r",
                         ch);
            return;
        }

        if(!IsCorpse(corpse)) {
            send_to_char("You can only bleed corpses.\n\r", ch);
            return;
        }

        if(corpse->value[3] > 1) {
            send_to_char("That one's already been bled.\n\r", ch);
            return;
        }

	if( IS_SET( corpse->value[1] , CONT_BLOODLESS ) ) {
            act("Try as you might, there seems to be nothing to suck from $p.", true, ch, corpse, NULL, TO_CHAR);
            return;
        }
        act("You drain the blood from $p.", true, ch, corpse, NULL, TO_CHAR);
        act("$n drains the blood from $p.", true, ch, corpse, NULL, TO_ROOM);

        // flag the corpse drained
        corpse->value[3]++;

        // feed us up some
        gain_condition(ch, THIRST, 1);
        gain_condition(ch, FULL, 1);

	if( IS_SET( corpse->value[1] , CONT_POISONED | CONT_BADBLOOD | CONT_COLDBLOOD ) ) {
            act("Yuck! That didn't taste right!", false, ch, NULL, NULL, TO_CHAR);
            MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                     SPELL_POISON, GET_MAX_LEVEL(ch) * 2, 0,
                     APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
        } else {
            // give us a little bit of healing
            int heal = dice(GET_MAX_LEVEL(ch), 2);
            use_hp(ch, -heal);
            use_move(ch, -heal);
        }

        return;
    }

    if(vict == ch) {
        send_to_char("You can't reach your neck.\n\r", ch);
        return;
    }

    // can't bleed immortals...
    if(!CanHurt(ch, vict)) {
        send_to_char("Leave the gods alone.\n\r", ch);
        return;
    }

    // if victim ain't charmed this is an aggressive action
    bool aggr = !IS_AFFECTED(vict, AFF_CHARM) || (vict->master != ch->Ident());

    // check saving throw
    if(NewSkillSave(ch, vict, SKILL_BLEED, aggr ? 0 : -4, 0)) {
        act("You fail to bleed $M.", false, ch, NULL, vict, TO_CHAR);
        act("$n fails to bleed $N.", false, ch, NULL, vict, TO_ROOM);
        act("$n fails to bleed you.", false, ch, NULL, vict, TO_VICT);
        aggr = true;

        // learn a little
        LearnFromMistake(ch, SKILL_BLEED, false);
    } else if(IsUndead(vict) && !IsVampire(vict)) {
        act("You remember that undead have no blood.",
            false, ch, NULL, NULL, TO_CHAR);
        act("$n nibbles daintily on $N's neck.",
            false, ch, NULL, vict, TO_ROOM);
        act("$n nibbles daintily on your neck.",
            false, ch, NULL, vict, TO_VICT);

        aggr = true;
    } else if(!parry_check(ch, vict, SKILL_BLEED)) {
        int	bleed = dice(GET_MAX_LEVEL(ch), 6);
        bool drank=true;

	if( IsBloodless(vict) ) {
            drank=false;
            bleed = IMMUNE_DAMAGE(bleed);
            act("You sink your teeth into $M.",false,ch,NULL,vict,TO_CHAR);
            act("There is nothing there to sate your thirst.",
                false,ch,NULL,NULL,TO_CHAR);
            act("$n frowns at $N's neck.",
                false,ch,NULL,vict,TO_ROOM);
            act("$n's nibbling causes a slight irritation on your neck.",
                false,ch,NULL,vict, TO_VICT);
        } else if( IsColdBlooded(vict) ) {
            act("You drain blood from $M.",false,ch,NULL,vict,TO_CHAR);
            act("$N's cold blood makes you feel queasy.",
                false,ch,NULL,vict,TO_CHAR);
            act("$n grimmaces as they nibble on $N's neck.",
                false,ch,NULL,vict,TO_ROOM);
            act("$n's nibbling on your neck seems to have weakened them.",
                false,ch,NULL,vict,TO_VICT);
            MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                     SPELL_POISON, GET_MAX_LEVEL(ch) * 2, 0,
                     APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
	} else if( IsBadBlooded(vict) ) {
            act("You drain something from $M.",false,ch,NULL,vict,TO_CHAR);
            act("Yuck!  That tasted terrible!",
                false,ch,NULL,NULL,TO_CHAR);
            act("$n grimmaces as they nibble on $N's neck.",
                false,ch,NULL,vict,TO_ROOM);
            act("$n's nibbling on your neck seems to have weakened them.",
                false,ch,NULL,vict,TO_VICT);
            MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                     SPELL_POISON, GET_MAX_LEVEL(ch) * 2, 0,
                     APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
        }  else {
            act("You drain blood from $M.", false, ch, NULL, vict, TO_CHAR);
            act("$n drains blood from $N.", false, ch, NULL, vict, TO_ROOM);
            act("$n drains your blood.", false, ch, NULL, vict, TO_VICT);
            use_hp(ch, -bleed / 2);	// heal us
            use_move(ch, -bleed / 2);
        }

        if (IS_AFFECTED(vict,AFF_POISON)) {
            MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                     SPELL_POISON, GET_MAX_LEVEL(ch) * 2, 0,
                     APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
        }

        if(bleed > GET_HIT(vict))
            bleed = GET_HIT(vict) + 10;

        use_hp(vict, bleed);	// drain them
        update_pos(vict);
        if(DamageEpilog(ch, vict, DEATH_NORMAL))
            vict = 0;
        
        if (drank)
            gain_condition(ch, THIRST, 1);
    }

    // if they're still here and it was an aggressive act start a fight
    if(vict && aggr) {
        set_fighting(ch, vict);
        StartFight(vict, ch, true, false);
    }

    ch->alignment -= 25;
    if(ch->alignment < -1000)
        ch->alignment = -1000;

    WAIT_STATE(ch, PULSE_VIOLENCE / 2);
}

void do_shapeshift(COMMAND_ARGS) {
    int vnum;
    bool dropped_stuff = false;

    if(!can_do(ch, SKILL_SHAPESHIFT, false))
        return;

    if(GET_MANA(ch) < 30) {
        send_to_char("You don't have enough mana.\n\r", ch);
        return;
    }

    if(ch->orig) {
        send_to_char("You must return before assuming another shape.\n\r", ch);
        return;
    }

    while(isspace(*argument))
        argument++;

    if(is_abbrev(argument, "wolf"))
        vnum = VAMPIRE_WOLF;
    else if(is_abbrev(argument, "bat"))
        vnum = VAMPIRE_BAT;
    else if(is_abbrev(argument, "mist"))
        vnum = VAMPIRE_MIST;
    else {
        send_to_char("You must shift into a wolf, bat, or mist.\n\r", ch);
        return;
    }

    if(FIGHTING(ch) && vnum != VAMPIRE_MIST) {
        send_to_char("During combat you can only shapeshift to mist.\n\r", ch);
        return;
    }

    if(number(1, 100) > GET_SKILL(ch, SKILL_SHAPESHIFT)) {
        send_to_char("You fail to change your form.\n\r", ch);
        LearnFromMistake(ch, SKILL_SHAPESHIFT, false);

        use_mana(ch, 15);
        WAIT_STATE(ch, PULSE_VIOLENCE);

        return;
    }

    char_data*		mob = make_mobile(vnum, REAL);
    int			room = ch->in_room;

    SwitchStuff(ch, mob);

    start_eating(mob);

    mob->name += ' ';
    mob->name += GET_IDENT(ch);

    SetAttributes(mob);

    SET_BIT(mob->mob_act, ACT_ISNPC | ACT_POLYSELF);

    mob->max_hit = ch->max_hit;
    mob->hit = ch->hit;
    mob->max_mana = ch->max_mana;
    mob->mana = ch->mana;
    mob->max_move = ch->max_move;
    mob->move = ch->move;
    if (ch->master) {
        stop_follower(ch, false);
    }

    stop_all_followers(ch);
    char_to_room(mob, room);

    if(vnum == VAMPIRE_MIST) {
        while(!mob->carrying.empty()) {
            obj_data* obj = FindObject(mob->carrying.back());
            if (obj) {
                obj_from_char(obj);
                obj_to_room(obj, ch->in_room);
                dropped_stuff = true;
            } else {
                print_log("Bad stuff happening in do_shapeshift with mob inventory");
                mob->carrying.pop_back();
            }
        }

        if (GET_GOLD(mob)>0) {
            obj_to_room(create_money(GET_GOLD(mob)), ch->in_room);
            GET_GOLD(mob)=0;
            dropped_stuff = true;
        }
    }

    act("Your form blurs into that of $N.", true, ch, 0, mob, TO_CHAR);
    if( dropped_stuff)
        send_to_char("You lose your grip on your belongings.\n\r",ch);
    act("$n's form blurs into that of $N.", true, ch, 0, mob, TO_ROOM);

    push_character(ch, mob);

    char_from_room(ch);
    char_to_room(ch, ROOM_STORAGE);

    use_mana(mob, 30);
    WAIT_STATE(mob, PULSE_VIOLENCE * 2);
}

bool vampire_mist(char_data* targ, char_data* ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int legal[]=
        { 1, 2, 3, 4, 5, 6,		// movement
          204,			/*return*/
          16,			/*score*/
          38,			/*help*/
          39,			/*who*/
          54,			/*news*/
          69,			/*save*/
          76,			/*time*/
          168,			/*info*/
          174,			/*levels*/
          200,			/*wizlist*/
          212,			/*credits*/
          215,			/*deafen*/
          236,			/*attribute*/
          237,			/*world*/
          238,			/*allspells*/
          259,			/*spells*/
          320,			/*commands*/
          341,			/*color*/
          347,			/*notell*/
          348,			/*flags*/
          351,			/*helptopics*/
          400,			/*motd*/
          404,			/*page*/
          417,			/*channels*/
          234,			/*whozone*/
          41,			/*echo*/
          15,			// look
          42,			// stand
          0};
    int *x;

    if(targ != ch)
        return false;

    for(x = legal ; *x ; ++x)
        if(*x == cmd)
            return false;

    send_to_char("You can't do much in this form.\n\r", targ);

    return true;
}

class vampire_timer : public event_t {
public:
    vampire_timer(char_data* player)
            : event_t("vampire: %s", GET_REAL_NAME(player).c_str())	{
        m_player = player->Ident();
        player->timers[VAMPIRE_TIMER] = this->EventIdent();
        requeue();
    }

    ~vampire_timer(void) {
        char_data*	player = FindChar(m_player);

        if(player)
            player->timers[VAMPIRE_TIMER] = 0;
    }

    void process(int now) {
        char_data*	ch;
        room_data*	rp;
        const char*	what = NULL;
        char		buf[MAX_STRING_LENGTH];
        bool		redo = false;
        int		death_type = 0;

        if((ch = FindChar(m_player)) == NULL) {
            delete this;
            return;
        }

        if((rp = real_roomp(ch->in_room)) == NULL) {
            delete this;
            return;
        }

        if(IS_SET(rp->room_flags, SACRED)) {
            act("This place is killing you!  Oh the pain!",
                true, ch, NULL, NULL, TO_CHAR);
            act("The flesh seems to melt from $n's body.",
                true, ch, NULL, NULL, TO_ROOM);
            use_hp(ch, dice(GET_MAX_LEVEL(ch), 3));
            update_pos(ch);
            what = "a SACRED room";
            snprintf(buf, sizeof(buf),
                     "### %s was just burned to death by holy power.",
                     GET_NAME(ch).c_str());
            death_type = DEATH_SACRED;
            redo = true;
        }

        if(!indoors(ch)) {
            if((time_info.hours > 5 && time_info.hours < 20) && is_light(rp)) {
                act("The sun burns your flesh away!",
                    true, ch, NULL, NULL, TO_CHAR);
                act("The sun burns the flesh from $n's body.",
                    true, ch, NULL, NULL, TO_ROOM);
                use_hp(ch, dice(GET_MAX_LEVEL(ch), 3));
                update_pos(ch);
                what = "the sun";
                snprintf(buf, sizeof(buf),
                         "### %s was just burned to a crisp by the sun.",
                         GET_NAME(ch).c_str());
                death_type = DEATH_SUN;
            }

            redo = true;
        }

        if(what && DamageEpilog(NULL, ch, death_type)) {
            /*	    print_log("%s killed by %s at %s",
            		      GET_REAL_NAME(ch), what, rp->name.c_str());
            
            	    EACH_DESCRIPTOR(i) {
            		if(i->character != ch &&
            		   i->connected == CON_PLAYING &&
            		   !IS_SET(i->character->channels, COM_SHOUT) &&
            		   !check_soundproof(i->character))
            		{
            		    if(CheckColor(i->character))
            			send_to_char(ANSI_RED, i->character);
            		    send_to_char(buf, i->character);
            		    if(CheckColor(i->character))
            			send_to_char(ANSI_NORMAL, i->character);
            		    send_to_char("\n\r", i->character);
            		}
		    } END;
            */
            redo = false;
        }

        if(this->EventIdent() == ch->timers[VAMPIRE_TIMER]) {
            if(redo)
                requeue();
            else
                delete this;
        }
    }

    void requeue(void) {
        queue(next_pulse(PULSE_VIOLENCE), true);
    }

private:
    GAMEDATA	m_player;
};


void StartVampire(room_data* rp) {
    if(!rp)
        return;

    CHAR_IN_GDLIST(ch, rp->people) {
        StartVampire(ch);
    } END;
}

void StartVampire(char_data* ch) {
    // they aren't a vampire don't worry about it
    if(!IsVampire(ch))
        return;

    room_data*	rp = real_roomp(ch->in_room);

    // if they're indoors and it's not a SACRED room kill the timer
    if(!rp || (indoors(ch) && !IS_SET(rp->room_flags, SACRED))) {
        if(ch->timers[VAMPIRE_TIMER]) {
            event_t* temp;
            if (FindTypedEvent(ch->timers[VAMPIRE_TIMER], temp))
                delete temp;
        }
    }

    // otherwise, start the timer up
    else if(!ch->timers[VAMPIRE_TIMER]) {
        new vampire_timer(ch);
    }
}
