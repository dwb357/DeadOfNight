/*
 * Copyright 1995-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/06/08 05:23:30 $
*  $Revision: 1.262.2.5.2.2 $
*/

#include "system.h"

#include <cstdio>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "fight.h"
#include "utility.h"
#include "recept.h"
#include "magicutils.h"
#include "opinion.h"
#include "multiclass.h"
#include "act.h"
#include "spec.h"
#include "spell_util.h"
#include "constants.h"
#include "mobact.h"
#include "spelltab.h"
#include "channels.h"
#include "util_str.h"
#include "interp.h"
#include "race.h"
#include "hero.h"
#include "ringlog.h"
#include "newsaves.h"
#include "actor.h"
#include "skills.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "timers.h"
#include "periodic.h"
#include "newsaves.h"
#include "vnum.h"
#include "craft.h"
#include "db.events.h"
#include "util_num.h"

/* forward declarations */
void DamageStuff(char_data *v, int type, int dam);
void BreakLifeSaverObj(char_data *ch);
int BrittleCheck(char_data *ch, int dam);
int Getw_type(int type);
int Getw_type(obj_data* obj);
void MakeScrap(char_data *ch, obj_data *obj, int dam_type);
int WeaponSpell(char_data *c, char_data *v,
                int type, obj_data* w);
int DamagedByAttack(char_data* ch, obj_data *i, int dam_type);
int DamageItem(char_data *ch, obj_data *o, int num);
int GetItemDamageType(int type);
void FireShieldCheck(char_data* ch, char_data* v,
                     int type, int dam);
void death_exp(char_data* ch, char_data* victim);
int IsWeaponTooHeavy(char_data *ch, obj_data* wpn);
int get_speed(char_data* ch);
void deal_bound(char_data* attacker);
void deal_binding(char_data* attacker);
void set_charging(char_data* ch, char_data* targ, int dir);

/* Structures */
typedef int (*damage_func)(char_data *ch, char_data *v,
                           int dam, int type, obj_data* wpn);

char PeacefulFlag = 1;




/* The Fight related routines */


void load_messages(void) {
    FILE *f1;
    int i,type;
    message_type *messages;
    char chk[100];

    if(!(f1 = fopen(MESS_FILE, "r"))) {
        perror("read messages");
        exit(0);
    }

    /*
      find the memset way of doing this...
      */

    for (i = 0; i < MAX_MESSAGES; i++)	{
        fight_messages[i].a_type = 0;
        fight_messages[i].number_of_attacks=0;
        fight_messages[i].msg = 0;
    }

    fscanf(f1, " %s \n", chk);

    i = 0;

    while(*chk == 'M')	{
        fscanf(f1," %d\n", &type);

        if(i>=MAX_MESSAGES) {
            log("Too many combat messages.");
            exit(0);
        }

        CREATE(messages,message_type,1);
        fight_messages[i].number_of_attacks++;
        fight_messages[i].a_type=type;
        messages->next=fight_messages[i].msg;
        fight_messages[i].msg=messages;

        messages->die_msg.attacker_msg      = fread_string(f1);
        messages->die_msg.victim_msg        = fread_string(f1);
        messages->die_msg.room_msg          = fread_string(f1);
        messages->miss_msg.attacker_msg     = fread_string(f1);
        messages->miss_msg.victim_msg       = fread_string(f1);
        messages->miss_msg.room_msg         = fread_string(f1);
        messages->hit_msg.attacker_msg      = fread_string(f1);
        messages->hit_msg.victim_msg        = fread_string(f1);
        messages->hit_msg.room_msg          = fread_string(f1);
        messages->god_msg.attacker_msg      = fread_string(f1);
        messages->god_msg.victim_msg        = fread_string(f1);
        messages->god_msg.room_msg          = fread_string(f1);
        fscanf(f1, " %s \n", chk);
        i++;
    }

    fclose(f1);
}

void kill_messages(void) {
    int				i;
    message_list*	list;

    for(list = fight_messages, i = MAX_MESSAGES ; i > 0 ; --i, ++list) {
        message_type*	msg = list->msg;

        if(msg) {
            FREE(msg->die_msg.attacker_msg);
            FREE(msg->die_msg.victim_msg);
            FREE(msg->die_msg.room_msg);
            FREE(msg->miss_msg.attacker_msg);
            FREE(msg->miss_msg.victim_msg);
            FREE(msg->miss_msg.room_msg);
            FREE(msg->hit_msg.attacker_msg);
            FREE(msg->hit_msg.victim_msg);
            FREE(msg->hit_msg.room_msg);
            FREE(msg->god_msg.attacker_msg);
            FREE(msg->god_msg.victim_msg);
            FREE(msg->god_msg.room_msg);
            FREE(list->msg);
        }
    }
}

class CombatEvent : public event_t {
public:
    CombatEvent(char_data* ch)
            : event_t("combat: %s", GET_NAME(ch)) {
        m_char = ch->Ident();
        ch->timers[COMBAT_TIMER] = this;
    }
    ~CombatEvent(void) {
        char_data* ch = FindChar(m_char);
        if(ch)
            ch->timers[COMBAT_TIMER] = 0;
    }

    void		process(int when) {
        char_data*	attacker = FindChar(m_char);
        char_data*	victim = 0;
        BEGIN_ACTOR(attacker) {
            room_data*	rp = real_roomp(attacker->in_room);

            if(!rp) {
                print_log("combat_func: %s fighting in NULL room.",
                          GET_IDENT(attacker));
                stop_fighting(attacker);
            } else if(rp->room_flags & PEACEFUL) {
                print_log("combat_func: %s fighting in PEACEFUL room.",
                          GET_IDENT(attacker));
                stop_fighting(attacker);
            } else if(attacker->binded_by)
                deal_bound(attacker);
            else if(!AWAKE(attacker) || IS_AFFECTED(attacker, AFF_PARALYSIS))
                stop_fighting(attacker);
            else if(attacker->binding) {
                deal_binding(attacker);
                if ((victim = FindChar(attacker->binding)))
                    OccurToMob(attacker, victim, occurBindAction, 0, NULL );
            } else if((victim = FindChar(attacker->fighting))) {
                if(!IS_PC(attacker))
                    DevelopHatred(attacker, victim);

                if(attacker->in_room != victim->in_room) {
                    print_log("%s: found fighting absent opponent %s",
                              GET_IDENT(attacker),
                              GET_IDENT(victim));
                    stop_fighting(attacker);
                } else if(GET_POS(attacker) < POSITION_STANDING) {
                    StandUp(attacker);
                } else if(!OccurToMob(attacker, victim, occurCombat, 0, NULL)) {
                    int			skill = 0;
                    obj_data*	weapon = 0;

                    hit(attacker, victim, TYPE_MELEE);

                    if((victim = FindChar(attacker->fighting)) &&
                            (weapon = FindObject(attacker->equipment[WEAR_OFFHAND])) &&
                            (weapon->type_flag == ITEM_WEAPON) &&
                            can_do(attacker, SKILL_DUAL_WIELD, TRUE) &&
                            (skill = attacker->skills[SKILL_DUAL_WIELD].learned)) {
                        if(number(0, MAX_STAT) < (GET_DEX(attacker) * skill / 100)) {
                            hit(attacker, victim, SKILL_DUAL_WIELD);
                        } else {
                            LearnFromMistake(attacker, SKILL_DUAL_WIELD, 0);
                        }
                    }
                }
            } else if((victim = FindAHatee(attacker)) && victim->attackers < 6)
                hit(attacker, victim, TYPE_MELEE);
            else if((victim = FindAnAttacker(attacker)) && victim->attackers < 6)
                hit(attacker, victim, TYPE_MELEE);
            else			/* nobody left to fight */
                stop_fighting(attacker);
        }
        ACTOR_FAILED {
             attacker = 0;
        }
        END_ACTOR;

        /* if we're still alive and kicking, schedule us to come back soon */
        if(attacker && attacker->timers[COMBAT_TIMER]) {
            int		  next = next_combat(attacker);
            descriptor_data* tmp_desc = FindDescriptor(attacker->desc);
            if(tmp_desc)
                tmp_desc->wait = next;
            
            /* really annoying that we need to do this but - theres no 
               guarantee that this is actually the attackers timer anymore */
            if(!(attacker->timers[COMBAT_TIMER]->queued()))
                attacker->timers[COMBAT_TIMER]->queue(next_pulse(next), TRUE);
        }
    }

protected:
    GAMEDATA		m_char;
};

class ChargeEvent : public event_t {
public:
    ChargeEvent(char_data* charger, char_data* chargee, int dir)
            : event_t("charge: %s->%s", GET_NAME(charger), GET_NAME(chargee)) {
        m_charger = charger->Ident();
        m_chargee = chargee->Ident();
        m_dir = dir;
        charger->timers[CHARGE_TIMER] = this;
    }
    ~ChargeEvent(void) {
        char_data* ch = FindChar(m_charger);
        if(ch)
            ch->timers[CHARGE_TIMER] = 0;
    }

    bool		charging(char_data* ch) const {
        return ch->Ident() == m_chargee;
    }

    void		process(int when) {
        char_data*	charger = FindChar(m_charger);
        char_data*	victim = FindChar(m_chargee);

        if(!charger || !victim) {
            delete this;
            return;
        }

        BEGIN_ACTOR(charger) {
            if(charger->in_room == victim->in_room) {
                stop_charging(charger);
                act("$n sees $N, and attacks!",
                    TRUE,charger,0,victim,TO_NOTVICT);
                act("$n sees you, and attacks!",
                    TRUE,charger,0,victim,TO_VICT);
                hit(charger, victim, TYPE_MELEE);
            } else if(clearpath(charger, charger->in_room, m_dir)) {
                do_move(charger, "\0", m_dir + 1);
            } else {
                stop_charging(charger);
                act("$n growls and starts searching for $N.",
                    TRUE, charger, 0, victim, TO_ROOM);
                SetHunting(charger, victim);
            }
        }
        ACTOR_FAILED
        {
            charger = 0;
        }
        END_ACTOR;

        if(charger && charger->timers[CHARGE_TIMER])
            queue(next_pulse(next_combat(charger)), TRUE);
    }


protected:
    GAMEDATA		m_charger;
    GAMEDATA		m_chargee;
    int			m_dir;
};

class suffer_event : public event_t {
public:
    suffer_event(char_data* target)
            : event_t("suffer: %s", GET_NAME(target)) {
        m_target = target->Ident();
        target->timers[SUFFER_TIMER] = this;
    }

    ~suffer_event(void) {
        char_data* target = FindChar(m_target);

        if(target)
            target->timers[SUFFER_TIMER] = 0;
    }

    void process(int now) {
        char_data*	victim = FindChar(m_target);

        if(victim) {
            BEGIN_ACTOR(victim) {
                damage(victim, victim, 1, TYPE_SUFFERING, NULL);
                queue(next_pulse(PULSE_PER_MUD_HOUR - 50 +
                                 number(0, 100)),
                      TRUE);
            }
            END_ACTOR;
        } else
            delete this;
    }

protected:
    GAMEDATA		m_target;
};

void update_pos(char_data *victim ) {
    bool			suffering = true;

    if(GET_HIT(victim) > 0 ) {
        suffering = false;

        if(IS_AFFECTED(victim, AFF_PARALYSIS))
            SET_POS(victim, POSITION_STUNNED);
        else if(GET_POS(victim) < POSITION_SLEEPING)
            SET_POS(victim, POSITION_RESTING);
    } else if(GET_HIT(victim) <= -10) {
        suffering = false;
        SET_POS(victim, POSITION_DEAD);
    } else if(GET_HIT(victim) <= -6)
        SET_POS(victim, POSITION_MORTALLYW);
    else if(GET_HIT(victim) <= -3)
        SET_POS(victim, POSITION_INCAP);
    else {
        suffering = false;
        SET_POS(victim, POSITION_STUNNED);
    }

    if(suffering) {
        if(!victim->timers[SUFFER_TIMER])
            new suffer_event(victim);
    } else if(victim->timers[SUFFER_TIMER])
        delete victim->timers[SUFFER_TIMER];
}


int check_peaceful(char_data *ch, const char *msg) {
    room_data *rp;

    if(!PeacefulFlag)
        return 0;
    rp = real_roomp(ch->in_room);
    if(rp && rp->room_flags&PEACEFUL) {
        if(msg)
            send_to_char(msg, ch);
        return 1;
    }
    return 0;
}


int first_combat(char_data* ch) {
    int	delay = number(1, PULSE_VIOLENCE) - dex_app[GET_DEX(ch)].reaction;

    if(delay < 1)
        delay = 1;

    if(delay > PULSE_VIOLENCE)
        delay = PULSE_VIOLENCE;
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(tmp_desc && delay < tmp_desc->wait)
        delay = tmp_desc->wait;

    return delay;
}

int next_combat(char_data* ch) {
    int	delays[12][12] =
        {
            /* 1   2   3   4   5   6   7   8   9  10  11  12 */
            { 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1, 12 },	/*  1 */
            {  5,  4,  3,  2,  1,  6,  5,  4,  3,  2,  1,  6 },	/*  2 */
            {  3,  2,  1,  4,  3,  2,  1,  4,  3,  2,  1,  4 },	/*  3 */
            {  2,  1,  3,  2,  1,  3,  2,  1,  3,  2,  1,  3 },	/*  4 */
            {  2,  1,  2,  1,  3,  2,  1,  2,  1,  2,  1,  3 },	/*  5 */
            {  1,  2,  1,  2,  1,  2,  1,  2,  1,  2,  1,  2 },	/*  6 */
            {  1,  2,  1,  2,  1,  1,  2,  1,  2,  1,  1,  2 },	/*  7 */
            {  1,  1,  2,  1,  1,  2,  1,  1,  2,  1,  1,  2 },	/*  8 */
            {  1,  1,  1,  2,  1,  1,  1,  2,  1,  1,  1,  2 },	/*  9 */
            {  1,  1,  1,  1,  1,  2,  1,  1,  1,  1,  1,  2 },	/* 10 */
            {  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2 },	/* 11 */
            {  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1 }	/* 12 */
        };
    int speed = ch->mult_att;
    int	delay;

    speed = bound(1, speed, PULSE_VIOLENCE) - 1;
    delay = pulse % PULSE_VIOLENCE;
    delay = delays[speed][delay];

    assert(delay > 0);
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);    
    if(tmp_desc && delay < tmp_desc->wait)
        delay = tmp_desc->wait;

    return delay;
}


byte backstab_mult(int level) {
    return bound(2, level / 5, 12);
}


int thaco(char_data *ch) {
    int thaco = 35;

    if(HasClass(ch, CLASS_MAGIC_USER))
        thaco = min(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_MAGIC_USER)) / 9));
    if(HasClass(ch, CLASS_CLERIC))
        thaco = min(thaco, 35 - (GET_LEVEL(ch, CLASS_CLERIC) / 3));
    if(HasClass(ch, CLASS_WARRIOR))
        thaco = min(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_WARRIOR)) / 3));
    if(HasClass(ch, CLASS_THIEF))
        thaco = min(thaco, 35 - ((4 * GET_LEVEL(ch, CLASS_THIEF)) / 9));
    if(HasClass(ch, CLASS_BARD))
        thaco = min(thaco, 35 - ((4 * GET_LEVEL(ch, CLASS_BARD)) / 9));
    if(HasClass(ch, CLASS_PALADIN))
        thaco = min(thaco, 35 - (GET_LEVEL(ch, CLASS_PALADIN) / 2));
    if(HasClass(ch, CLASS_DRUID))
        thaco = min(thaco, 35 - (GET_LEVEL(ch, CLASS_DRUID) / 3));
    if(HasClass(ch, CLASS_PSI))
        thaco = min(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_PSI)) / 9));
    if(HasClass(ch, CLASS_RANGER))
        thaco = min(thaco, 35 - (GET_LEVEL(ch, CLASS_RANGER) / 2));
    if(HasClass(ch, CLASS_SHIFTER))
        thaco = min(thaco, 35 - (GET_LEVEL(ch, CLASS_SHIFTER) / 2));

    return max(0, thaco);
}


int StartFight(char_data* ch, char_data* opp,
               bool verbose, bool attack, char_data* bad_guy) {
    room_data*	rp = real_roomp(ch->in_room);

    if(!rp || IS_SET(rp->room_flags, PEACEFUL)) {
        if(verbose) {
            act("$n growls at $N.", TRUE, ch, 0, opp, TO_ROOM);
            act("You growl at $N.", TRUE, ch, 0, opp, TO_CHAR);
            act("$n growls at you.", TRUE, ch, 0, opp, TO_VICT);
        }
        return 0;
    }

    if(opp == ch) {
        print_log("StartFight: %s hitting themselves",
                  GET_NAME(ch));
        return 0;
    }

    if(opp->attackers > 5 && (ch->fighting != opp->Ident())) {
        if(verbose)
            send_to_char("You can't find room.\n\r", ch);
        return 0;
    }

    if(ch->attackers > 5 && (opp->fighting != ch->Ident())) {
        if(verbose)
            send_to_char("You're way too busy with your own problems.\n\r", ch);
        return 0;
    }

    // break any charm when combat starts not when something get's hit
    if(in_group(ch, opp))
        stop_follower(opp, FALSE);

    if(!ch->fighting)
        set_fighting(ch, opp, bad_guy);

    if(!opp->fighting)
        set_fighting(opp, ch, bad_guy);

    if(attack && !IS_PC(ch) && ch->fighting == opp->Ident())
        do_attack(ch, opp);

    return 1;
}

/* start one char fighting another (yes, it is horrible, I know... )  */
void set_fighting(char_data *ch, char_data *vict, char_data* bad_guy) {
    if(!ch || !vict)
        return;

    if(ch->in_room != vict->in_room)
        return;

    if(GET_POS(ch) <= POSITION_STUNNED)
        return;

    if(affected_by_spell(ch, SKILL_CHAMELEON)) {
        affect_from_char(ch, SKILL_CHAMELEON);
        send_to_char("You reveal yourself...\n\r", ch);
        act("$n reveals $mself...",TRUE,ch,0,0,TO_ROOM);
    }

    if(affected_by_spell(vict, SKILL_CHAMELEON)) {
        affect_from_char(vict, SKILL_CHAMELEON);
        send_to_char("You reveal yourself...\n\r", vict);
        act("$n reveals $mself...",TRUE,vict,0,0,TO_ROOM);
    }

    if(affected_by_spell(ch, SKILL_CAMOUFLAGE)) {
        affect_from_char(ch, SKILL_CAMOUFLAGE);
        send_to_char("You reveal yourself...\n\r", ch);
        act("$n reveals $mself...",TRUE,ch,0,0,TO_ROOM);
    }

    if(affected_by_spell(vict, SKILL_CAMOUFLAGE)) {
        affect_from_char(vict, SKILL_CAMOUFLAGE);
        send_to_char("You reveal yourself...\n\r", vict);
        act("$n reveals $mself...",TRUE,vict,0,0,TO_ROOM);
    }

    if(IS_AFFECTED(ch, AFF_HIDE)) {
        REMOVE_BIT(ch->affected_by, AFF_HIDE);
        send_to_char("You come out of hiding...\n\r", ch);
        act("$n comes out of hiding...",TRUE,ch,0,0,TO_ROOM);
    }

    if(affected_by_spell(vict, SONG_DANCING)) {
        REMOVE_BIT(vict->affected_by, AFF_DANCING);
        act("$n stops dancing.", TRUE, vict, 0, 0, TO_ROOM);
    }

    if(IS_AFFECTED(vict, AFF_HIDE)) {
        REMOVE_BIT(vict->affected_by, AFF_HIDE);
        send_to_char("You come out of hiding...\n\r", vict);
        act("$n comes out of hiding...",TRUE,vict,0,0,TO_ROOM);
    }

    if(IS_AFFECTED(ch, AFF_SNEAK)) {
        REMOVE_BIT(ch->affected_by, AFF_SNEAK);
        send_to_char("You stop sneaking...\n\r", ch);
        act("$n stops sneaking...",TRUE,ch,0,0,TO_ROOM);
    }

    if(IS_AFFECTED(vict, AFF_SNEAK)) {
        REMOVE_BIT(vict->affected_by, AFF_SNEAK);
        send_to_char("You stop sneaking...\n\r", vict);
        act("$n stops sneaking...",TRUE,vict,0,0,TO_ROOM);
    }


    // we and all our masters lose holy veil, presumably they ordered
    // to this unfriendly act
    if(IsUndead(vict)) {
        for(char_data* m = ch ; m ; ) {
            if(IS_AFFECTED(m, AFF_HOLY_VEIL)) {
                bit_affect_from_char(m, AFF_HOLY_VEIL);
                send_to_char("You abandon your holy protection.\n\r", m);
            }

            m = IS_AFFECTED(m, AFF_CHARM) ? FindChar(m->master) : 0;
        }
    }

    if(ch->fighting) {
        print_log("Fighting %s set to fighting another.",
                  GET_NAME(ch));
        return;
    }

    if(vict->attackers > 5)
        return;
    vict->attackers++;

    // break any charm when combat starts not when something get's hit
    if(ch->master == vict->Ident())
        stop_follower(vict, FALSE);
    if(vict->master == ch->Ident())
        stop_follower(ch, FALSE);

    if(IS_AFFECTED(ch,AFF_SLEEP))
        affect_from_char(ch,SPELL_SLEEP);

    if(GET_POS(ch) == POSITION_SLEEPING)
        SET_POS(ch, POSITION_RESTING);

    ch->fighting = vict->Ident();

    player_attack(ch, vict, bad_guy);

    if(!ch->timers[COMBAT_TIMER])
        ch->timers[COMBAT_TIMER] = new CombatEvent(ch);

    if(!ch->timers[COMBAT_TIMER]->queued()) {
        int wait = first_combat(ch);
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        if(tmp_desc)
            tmp_desc->wait = wait;

        ch->timers[COMBAT_TIMER]->queue(next_pulse(wait), TRUE);
    }

    update_regens(ch, updateAll);
}

void deal_binding(char_data* attacker) {
    char_data*	victim = FindChar(attacker->binding);

    if (!victim) {
        print_log("%s binding non-existant character.",GET_NAME(attacker));
        attacker->binding=0;
        return;
    }

    if(attacker->in_room != victim->in_room ||
            attacker->fighting != attacker->binding ||
            victim->binded_by != attacker->Ident()) {
        victim->binded_by = 0;
        attacker->binding = 0;
    }
}

void deal_bound(char_data* attacker) {
    char_data*	victim = FindChar(attacker->binded_by);

    if (!victim) {
        print_log("%s bound by non existant character",GET_NAME(attacker));
        attacker->binded_by=0;
        return;
    }

    if(attacker->in_room != victim->in_room ||
            attacker->fighting != attacker->binded_by ||
            victim->binding != attacker->Ident()) {
        victim->binding = 0;
        attacker->binded_by = 0;
    } else if(IS_AFFECTED(attacker, AFF_PARALYSIS) || !AWAKE(attacker)) {}
    else if(NewSkillSave(victim,attacker,
                         SKILL_BIND,0,IMM_HOLD)) {
        act("You are thrown to the ground as $N struggles free!",
            FALSE,victim,0,attacker,TO_CHAR);
        act("$n is thrown to the ground as you struggle free!",
            FALSE,victim,0,attacker,TO_VICT);
        act("$n is thrown to the ground as $N struggles free!",
            TRUE,victim,0,attacker,TO_ROOM);
        SET_POS(victim, POSITION_SITTING);
        victim->binding=0;
        attacker->binded_by=0;
    } else {
        act("$N thrashes violently to free $Mself from you...",
            FALSE,victim,0,attacker,TO_CHAR);
        act("You thrash violently to free yourself from $n...",
            FALSE,victim,0,attacker,TO_VICT);
        act("$N thrashes violently to free $Mself from $n...",
            TRUE,victim,0,attacker,TO_ROOM);
        damage(attacker, victim,
               dice(3, GET_MAX_LEVEL(attacker))/BIND_THRASH_REDUCTION_FACTOR, TYPE_MELEE, NULL);
    }
}

/* stop_opponents - stop anybody that's fighting this character */
void stop_opponents(char_data* ch, int was_room) {
    room_data* rp;

    if(!(rp = real_roomp(was_room)))
        return;

    CHAR_IN_GDLIST(pers, rp->people)
    if(pers->fighting == ch->Ident())
        stop_fighting(pers);
    END;
}

void stop_attacks(char_data* ch) {
    list<ATTACKDATA>::iterator point2;
    for (list<ATTACKDATA>::iterator point=ch->p_attacks.begin();point!=ch->p_attacks.end();point=point2) {
        point2=point;
        ++point2;
        attack_data* temp = attack_data::FindAttack(*point);
        if (temp) {
            temp->stopped(ch->Ident());
        } else 
            ch->p_attacks.erase(point);
    }

}
void died_attacks(char_data* ch) {
    list<ATTACKDATA>::iterator point2;
    for (list<ATTACKDATA>::iterator point=ch->p_attacks.begin();point!=ch->p_attacks.end();point=point2) {
        point2=point;
        ++point2;
        attack_data* temp = attack_data::FindAttack(*point);
        if (temp) {
            temp->died(ch->Ident());
        } else 
            ch->p_attacks.erase(point);
    }

}

void switch_fighting(char_data* ch, char_data* victim, char_data* bad_guy) {
    char_data*	t = FindChar(ch->fighting);

    if(t) {
        if(--t->attackers < 0) {
            log("too few people attacking");
            t->attackers = 0;
        }
    }
    ch->fighting = 0;
    stop_attacks(ch);
    set_fighting(ch, victim, bad_guy);
}

/* remove a char from the list of fighting chars */
void stop_fighting(char_data *ch) {
    char_data*	victim;

    if(IS_AFFECTED(ch, AFF_BERSERK)) {
        REMOVE_BIT(ch->affected_by, AFF_BERSERK);
        if(GET_POS(ch) > POSITION_INCAP) {
            send_to_char("You come to your senses.\n\r", ch);
            if(ch->in_room > 0)
                act("$n comes to $s senses.", FALSE, ch, 0, 0, TO_ROOM);
        }
    }

    if((victim = FindChar(ch->fighting))) {
        if(--victim->attackers < 0) {
            log("too few people attacking");
            victim->attackers = 0;
        }
    }
    ch->fighting = 0;
    stop_attacks(ch);

    if((victim = FindChar(ch->binding))) {
        victim->binded_by=0;
        ch->binding=0;
    }

    if((victim = FindChar(ch->binded_by))) {
        victim->binding=0;
        ch->binded_by=0;
    }

    if(ch->timers[COMBAT_TIMER]) {
        delete ch->timers[COMBAT_TIMER];
        ch->timers[COMBAT_TIMER] = 0;
    }

    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(tmp_desc)
        tmp_desc->wait = 0;

    if(GET_POS(ch) == POSITION_SITTING)
        SET_POS(ch, POSITION_STANDING);
    if(GET_POS(ch) == POSITION_STUNNED)
        SET_POS(ch, POSITION_STANDING);

    update_pos(ch);

    if(GET_POS(ch) != POSITION_DEAD)
        REMOVE_BIT(ch->mob_act, ACT_PATTACK);

    update_regens(ch, updateAll);
}

#define MAX_NPC_CORPSE_TIME 3
#define MAX_PC_CORPSE_TIME 15

class corpse_timer : public object_event {
public:
    corpse_timer(obj_data* object)
            : object_event(object, "corpse") {
        object->corpse_timer = this;
    }

    ~corpse_timer(void) {
        obj_data* c = obj();

        if(c)
            c->corpse_timer = 0;
    }

    void		process(int now) {
        obj_data* j = obj();

        if(--(j->timer) <= 0) {
            char_data* carrier;
            if((carrier=FindChar(j->carried_by)))
                act("$p dissolves.",
                    FALSE, carrier, j, 0, TO_CHAR);
            else if((j->in_room != NOWHERE) &&
                    (!real_roomp(j->in_room)->people.empty())) {
                act("$p dissolves.",
                    TRUE, FindChar(real_roomp(j->in_room)->people.back()),
                    j, 0, ACT_TO_CHAR | TO_ROOM);
            }
            delete this;
            ObjFromCorpse(j);
        } else {
            requeue();
        }
    }

    void		requeue(void) {
        queue(next_pulse(PULSE_PER_MUD_HOUR), TRUE);
    }
};

void make_corpse(char_data *ch) {
    obj_data *corpse, *o;
    obj_data *money, *misc = NULL;
    char buf[MAX_INPUT_LENGTH];
    int i;

    corpse = new obj_data;

    corpse->item_number = NOWHERE;
    corpse->in_room = NOWHERE;

    if(IsUndead(ch)) {
        corpse->name = "dust pile";
        corpse->description = "A pile of dust is here.\n\r";
        corpse->short_description = "a pile of dust";
        corpse->weight = 1;
    } else if(IsOoze(ch)) {
        corpse->name = "slime slimey ooze";
        corpse->description = "A strange slimey ooze covers the ground.\n\r";
        corpse->short_description = "a pile of goopy ooze";

        corpse->weight = 1;
    } else {
        snprintf(buf, sizeof(buf), "corpse %s",GET_REAL_NAME(ch));
        corpse->name = buf;

        snprintf(buf, sizeof(buf), "The corpse of %s is lying here.\n\r", GET_NAME(ch));
        corpse->description = buf;

        snprintf(buf, sizeof(buf), "the corpse of %s", GET_NAME(ch));
        corpse->short_description = buf;

        corpse->weight = GET_WEIGHT(ch);

        corpse->char_name = ch->name;
    }

    if(GET_GOLD(ch)>0 &&
            ((money = create_money(GET_GOLD(ch))) != NULL)) {
        GET_GOLD(ch)=0;
        obj_to_obj(money,corpse);
    }

    if(IsFeathered(ch) &&
            ((misc = make_object(OBJ_FEATHERS, VIRTUAL))) != NULL)
        obj_to_obj(misc, corpse);

    corpse->type_flag = ITEM_CONTAINER;
    corpse->wear_flags = ITEM_TAKE;
    corpse->value[0] = 0;	/* You can't store stuff in a corpse */
    corpse->value[3] = 1;	/* corpse identifyer */
    corpse->cost_per_day = -1;
    if(IS_NPC(ch))
        corpse->timer = MAX_NPC_CORPSE_TIME;
    else
        corpse->timer = MAX_PC_CORPSE_TIME;

    for (i=1; i<MAX_WEAR; i++)
        if(ch->equipment[i])
            obj_to_obj(unequip_char(ch, i), corpse);

    while(!ch->carrying.empty()) {
        o = FindObject(ch->carrying.back());
        if (o) {
            obj_from_char(o);
            obj_to_obj(o, corpse);
        } else {
            print_log("Bad stuff happening with character inventory in make_corpse");
            ch->carrying.pop_back();
        }
    }

    corpse->char_vnum = MobVnum(ch);
    corpse->carried_by = 0;
    corpse->equipped_by = 0;

    snprintf(buf, sizeof(buf), "corpse %s", OBJ_NAME(corpse));
    (new corpse_timer(corpse))->requeue();

    obj_to_world(corpse);

    obj_to_room(corpse, ch->in_room);
}

void make_head(char_data* ch) {
    char buf[256];
    obj_data* o;

    if((o = make_object(OBJ_HEAD,VIRTUAL)) != NULL) {
        snprintf(buf,sizeof(buf),"the bloody head of %s",GET_NAME(ch));
        o->short_description = buf;
        o->action_description = buf;

        strn_cat(buf, " is lying on the ground.\n\r", sizeof(buf));
        o->description = buf;

        o->value[0] = 0;
        o->value[3] = 1;

        o->timer = 15;
        obj_to_room(o, ch->in_room);

        (new corpse_timer(o))->requeue();
    }
}

/* When ch kills victim */
void change_alignment(char_data *ch, char_data *victim) {
    int  align;

    if(!IS_PC(ch) || !GET_MAX_LEVEL(ch))
        return;

    align = (GET_ALIGNMENT(victim) * GET_MAX_LEVEL(victim) /
             GET_MAX_LEVEL(ch) / 100);

    if((IS_EVIL(ch) && IS_GOOD(victim)) ||
            (IS_GOOD(ch) && IS_EVIL(victim)))
        align /= 2;

    if(IS_GOOD(victim) && HasClass(ch, CLASS_PALADIN))
        align = align * 3 / 2;

    GET_ALIGNMENT(ch) -= align;
    if(GET_ALIGNMENT(ch) < -1000)
        GET_ALIGNMENT(ch) = -1000;
    else if(GET_ALIGNMENT(ch) > 1000)
        GET_ALIGNMENT(ch) = 1000;
}


void death_cry(char_data *ch) {
    // use actionnum to makesure surrounding sounds match sound in room
    // also that each surrounding room gets same sound - Smith
    int door, was_in, actionNum;
    room_data* rp;

    if(ch->in_room == -1)
        return;
    actionNum = number(0, 13);
    switch (actionNum) {
    case 0:
        act("$n falls to the ground, splattering blood on your armor.", FALSE, ch,0,0,TO_ROOM);
        break;
    case 1:
        act("You freeze as $n wails a death cry.", FALSE, ch,0,0,TO_ROOM);
        break;
    case 2:
        act("Your blood becomes cold as $n dies.", FALSE, ch,0,0,TO_ROOM);
        break;
    case 3:
        act("Your heart races as you see $n fall to the ground... dead.", FALSE, ch,0,0,TO_ROOM);
        break;
    case 4:
        act("Blood spurts out of $n's chest as they hit the ground... dead.", FALSE, ch,0,0,TO_ROOM);
        break;
    case 5:
        act("$n's head is severed and falls to the ground with a clunk.  $n is dead.",FALSE,ch,0,0,TO_ROOM);
        /* make a head! */
        make_head(ch);
        break;
    case 6:
        act("Death carries $n to the afterlife!",FALSE,ch,0,0,TO_ROOM);
        break;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        act("Your blood freezes as you hear $n's death cry.",FALSE,ch,0,0,TO_ROOM);
        break;
    }
    was_in = ch->in_room;
    rp = real_roomp(was_in);

    for (door = 0; door <= 5; door++) {
        if(CAN_GO(rp, door))	{
            ch->in_room = rp->dir_option[door]->to_room;
            switch (actionNum) {
            case 0:
                act("Blood splatters into the room.", FALSE, ch,0,0,TO_ROOM);
                break;
            case 1:
                act("Death cackles with glee... nearby!!", FALSE, ch,0,0,TO_ROOM);
                break;
            case 2:
                act("What was that...a death scream?", FALSE, ch,0,0,TO_ROOM);
                break;
            case 3:
                act("Death claims another victim...", FALSE, ch,0,0,TO_ROOM);
                break;
            case 4:
                act("Nearby...a body falls to the ground!", FALSE, ch,0,0,TO_ROOM);
                break;
            case 5:
                act("You hear a loud thud, nearby!",FALSE,ch,0,0,TO_ROOM);
                break;
            case 6:
                act("You hear a fierce struggle, nearby.",FALSE,ch,0,0,TO_ROOM);
                break;
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                act("Your blood freezes as someone dies!",FALSE,ch,0,0,TO_ROOM);
                break;
            }
            ch->in_room = was_in;
        }
    }
}



void raw_kill(char_data *ch) {
    if(ch->fighting)
        stop_fighting(ch);

    death_cry(ch);

    if(IS_PC(ch)) {
        char_data*	pud;

        EACH_CHARACTER(pud) {
            RemHated(pud, ch);
            RemFeared(pud, ch);
        }
        END;
    }

    // prevent removing +HP EQ from killing them again
    GET_HIT(ch) = 1;

    // make the corpse and stuff it with all our belongings
    make_corpse(ch);

    // really shouldn't be anything left, but paranoia reigns supreme
    StuffToRoom(ch, ch->in_room);

    if(IS_PC(ch)) {
        /*
          remove the problem with poison, and other spells
        */
        affect_remove_all(ch);

        // heal them up a bit (or a lot if CHAOS is set)
        if(CHAOS==1) {
            GET_HIT(ch) = GET_MAX_HIT(ch);
            GET_MANA(ch) = GET_MAX_MANA(ch);
            GET_MOVE(ch) = GET_MAX_MOVE(ch);
        } else
            GET_HIT(ch) = 1;
        update_pos(ch);
        update_regens(ch, updateAll);

        /*
          give them some food and water so they don't whine.
        */
        if(GET_COND(ch,THIRST) != -1)
            GET_COND(ch,THIRST) = 12;
        if(GET_COND(ch,FULL) != -1)
            GET_COND(ch,FULL) = 12;

        char_from_room(ch);
        char_to_room(ch, ROOM_PORTAL);
        act("$n appears in a puff of greasy smoke.", TRUE, ch, 0, 0, TO_ROOM);
        send_to_char("Your soul is wrenched away as reality shifts.\n\r", ch);
        REMOVE_BIT(ch->mob_act, ACT_PATTACK);

        // and finally save them to avoid duplication issues
        SaveChar(NULL, ch, AUTO_RENT, TRUE);

        actor_died(ch);
    } else
        extract_char(ch);
}

void die(char_data *ch) {
    char_data *pers;
    int i, clss;

    REMOVE_BIT(ch->flags, PLR_PKILLER);
    REMOVE_BIT(ch->flags, PLR_THIEF);

    act("$n is dead! R.I.P.", TRUE, ch, 0, 0, TO_ROOM);
    act("You are dead!  Sorry...", FALSE, ch, 0, 0, TO_CHAR);

    if((pers = pop_character(ch)) != 0) {
        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
            char_from_room(pers);
            char_to_room(pers, ch->in_room);
            SwitchStuff(ch, pers);
            extract_char(ch);
            ch = pers;
        }
    }

    if(IS_PC(ch) && (GET_MAX_LEVEL(ch) >= 5) && !IS_IMMORTAL(ch)) {
        int lev;

        for(i = 0, clss = -1, lev = 0 ; i <= MAX_LEVEL_IND ; ++i) {
            if(GET_LEVEL(ch, i) > lev) {
                clss = i;
                lev = GET_LEVEL(ch, i);
            }
        }

        /* store away info for a res */
        ch->res_info.valid = 1;
        ch->res_info.clss = clss;
        ch->res_info.level = lev;
        ch->res_info.exp = GET_EXP(ch);

        /* lose a level */
        GET_LEVEL(ch, clss) = lev - 1;
        SET_MAX_LEVEL(ch);
        SET_MOB_LEVEL(ch);

        /* if we could gain before, set exp to 1 shy of gaining, otherwise 0 */
        if(GET_EXP(ch) > EXP_TO_LEVEL(ch, lev))
            GET_EXP(ch) = EXP_TO_LEVEL(ch, lev) - 1;
        else
            GET_EXP(ch) = 0;

        /* reset title */
        add_char_to_hero_list(ch);

        update_speed(ch);
    }

    raw_kill(ch);
}

int exp_level(char_data* ch, bool promote) {
    int lev = GET_MAX_LEVEL(ch);

    if(promote &&
            !IS_PC(ch) &&
            IS_AFFECTED(ch, AFF_CHARM) &&
            (ch = FindChar(ch->master)))
        lev = GET_MAX_LEVEL(ch);

    return lev * lev;
}

void group_gain(char_data *ch, char_data *victim) {
    int no_members;
    double share;
    char_data *k;

    if(!(k= FindChar(ch->master)))
        k = ch;

    /* can't get exp for killing players */
    if(IS_AFFECTED(k, AFF_GROUP) && (k->in_room == ch->in_room))
        no_members = exp_level(k, true);
    else
        no_members = 0;

    EACH_FOLLOWER(k, f)
	if(IS_AFFECTED(f, AFF_GROUP) && (f->in_room == ch->in_room))
	    no_members += exp_level(f, true);
    END;

    if(no_members >= 1)
	// calculate how much exp each level involved is worth
        share = (double) GET_EXP(victim) / (double) no_members;
    else
        share = 0.;

    // since half the exp was awarded for the combat/damage, only half
    // is available for the kill itself
    share /= 2.;

    if(IS_AFFECTED(k, AFF_GROUP) && (k->in_room == ch->in_room)) {
	double exp = (double) exp_level(k, false) * share;
        gain_exp(k, (experience_t) exp, FALSE);
        change_alignment(k, victim);
    }

    EACH_FOLLOWER(k, f)
	if(IS_AFFECTED(f, AFF_GROUP) && (f->in_room == ch->in_room)) {
	    double exp = (double) exp_level(f, false) * share;
	    gain_exp(f, (experience_t) exp, FALSE);
	    change_alignment(f, victim);
	}
    END;
}

char *replace_string(char *str, char *weapon, char *weapon_s) {
    static char buf[256];
    char *cp;

    cp = buf;

    for (; *str; str++) {
        if(*str == '#') {
            switch(*(++str)) {
            case 'W' :
                for (; *weapon; *(cp++) = *(weapon++))
                    ;
                break;
            case 'w' :
                for (; *weapon_s; *(cp++) = *(weapon_s++))
                    ;
                break;
            default :
                *(cp++) = '#';
                break;
            }
        } else {
            *(cp++) = *str;
        }

        *cp = 0;
    } /* For */

    return(buf);
}



void dam_message(int dam, char_data *ch, char_data *victim,
                 int w_type) {
    obj_data *wield;
    char *buf;
    int factor;

    static struct dam_weapon_type {
        int max_dam;		/* max damage for which to use this message */
        char *to_room;
        char *to_char;
        char *to_victim;
    }
    dam_weapons[] = {

                        {
                            1,
                            "$n bruises $N with $s #w.",
                            "You bruise $N as you #w $M.",
                            "$n bruises you as $e #W you." },

                        {
                            2,
                            "$N flinches as $n #W $M.",
                            "$N flinches as you #w $M.",
                            "You flinch as $n #W you."},

                        {
                            4,
                            "$n #W $N.",
                            "You #w $N.",
                            "$n #W you."},

                        {
                            8,
                            "$n #W $N hard.",
                            "You #w $N hard.",
                            "$n #W you hard."},

                        {
                            16,
                            "$n #W $N extremely well.",
                            "You #w $N extremely well.",
                            "$n #W you extremely well."},

                        {
                            32,
                            "$n massacres $N with $s #w.",
                            "You massacre $N with your #w.",
                            "$n massacres you with $s #w."},

                        {
                            64,
                            "$n pulverizes $N with an amazing #w.",
                            "You pulverize $N with your amazing #w.",
                            "$n pulverizes you with an amazing #w."},

                        {
                            72,
                            "$n annihilates $N with an astounding #w.",
                            "You annihilate $N with your astounding #w.",
                            "$n annihilates you with an astounding #w."},

                        {
                            80,
                            "$n obliterates $N.",
                            "You obliterate $N.",
                            "$n obliterates you!"},

                        {
                            88,
                            "$N staggers under $n's powerful #w!",
                            "You stagger $N with your powerful #w!",
                            "You stagger from $n's powerful #w!"},

                        {
                            96,
                            "$n brutally mauls $N!",
                            "You brutally maul $N!",
                            "$n brutally mauls you!"},

                        {
                            100,
                            "$n destroys $N with $s #w!",
                            "You destroy $N with your #w!",
                            "$n #W you and you cry out from the pain!"},

                        {
                            101,
                            "$n #W through $N's head in a horrific spray of blood!!",
                            "You #w through $N's head in a horrific spray of blood!!",
                            "The last thing you see is $n deliver a horrific #w to your head.."}

                    };
    dam_weapon_type misses[] = {
                                          {
                                              0,
                                              "$n misses $N.",
                                              "You miss $N.",
                                              "$n misses you."
                                          },

                                          {
                                              0,
                                              "$n swings in the direction of $N.",
                                              "You swing at $N.",
                                              "$n swings at you."	},

                                          {
                                              0,
                                              "$n aims for $N but misses!",
                                              "You aim for $N but miss!",
                                              "$n aims for you but misses!"   },

                                          {
                                              0,
                                              "$n tries to #w $N, but just misses.",
                                              "You try to #w $N, but just miss $M.",
                                              "You feel a slight breeze as $n barely misses you."    }

                                      }
                                      ;
    dam_weapon_type *ptr;

    w_type -= FIRST_WEAPON_DAMAGE; /* Change to base of table with text */
    wield = FindObject(ch->equipment[WEAR_ONHAND]);

    if(dam == 0)
        ptr = &misses[number(0, (sizeof(misses) / sizeof(*misses)) - 1)];
    else {
        if(GET_HIT(victim) <= -9)
            factor = 101;
        else if(GET_HIT(victim) <= 0)
            factor = 100;
        else
            factor = min(100, dam * 100/GET_HIT(victim));
        ptr=dam_weapons;
        while (factor > ptr->max_dam)
            ptr++;
    }

    buf = replace_string(ptr->to_room,
                         attack_hit_text[w_type].plural,
                         attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_NOTVICT);
    buf = replace_string(ptr->to_char,
                         attack_hit_text[w_type].plural,
                         attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_CHAR);
    buf = replace_string(ptr->to_victim,
                         attack_hit_text[w_type].plural,
                         attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_VICT);
}

int DamCheckDeny(char_data *ch, char_data *victim, int type) {
    room_data *rp;

    if((ch != victim) &&
            (rp = real_roomp(ch->in_room)) &&
            (rp->room_flags & PEACEFUL) &&
            type != SPELL_POISON &&
            type != TYPE_SUFFERING) {
        print_log("damage(%d) to %s from %s called in PEACEFUL room",
                  type, GET_REAL_NAME(victim), GET_REAL_NAME(ch));
        return(TRUE); /* true, they are denied from fighting */
    }

    return(FALSE);
}

int DamDetailsOk(char_data *ch, char_data *v, int dam, int type) {

    if(dam < 0)
        return(FALSE);

    if(type != TYPE_RANGEWEAPON && ch->in_room != v->in_room)
        return(FALSE);

    if(type != TYPE_SUFFERING && ch == v)
        return(FALSE);

    if(MOUNTED(ch)) {
        if(MOUNTED(ch) == v->Ident()) {
            FallOffMount(ch, v);
            Dismount(ch, POSITION_SITTING);
        }
    }

    return(TRUE);

}


int SetCharFighting(char_data *ch, char_data *v) {
    player_attack(ch, v, ch);

    if(GET_POS(ch) > POSITION_STUNNED) {
        if(!(ch->fighting))
            set_fighting(ch, v, ch);
        else
            return(FALSE);
    }
    return(TRUE);

}


int SetVictFighting(char_data *ch, char_data *v) {
    player_attack(v, ch, ch);

    if(v == ch ||
            GET_POS(v) <= POSITION_STUNNED ||
            v->fighting ||
            ch->attackers >= 6 ||
            ch->in_room != v->in_room)
        return FALSE;

    set_fighting(v, ch, ch);

    return(TRUE);
}

bool is_avoidable(int type) {
    switch(type) {
        // parryable spells
    case SPELL_CHILL_TOUCH:
    case SPELL_HARMFUL_TOUCH:
    case SPELL_ENERGY_DRAIN:
    case SPELL_SHOCKING_GRASP:
    case SPELL_VAMPYRIC_TOUCH:
    case SPELL_LIFE_DRAIN:

        // parryable skills
    case SKILL_KICK:
    case SKILL_BASH:
    case SKILL_TRIP:
    case SKILL_BIND:
    case SKILL_DIRT_THROW:
    case SKILL_BLEED:
    case SKILL_DISARM:
        break;

    default:
        if(type < FIRST_WEAPON_DAMAGE || type > LAST_WEAPON_DAMAGE)
            return false;
    }

    return true;
}

bool dance_check(char_data* attack, char_data* vict, int type) {
    int mod = (dex_app[GET_DEX(vict)].reaction -
               dex_app[GET_DEX(attack)].reaction);

    if(!NewSkillSave(vict, attack, SKILL_DANCE, mod, 0)) {
        if(!NewSkillSave(vict, attack, SKILL_DANCE, mod, 0)
                && vict->in_room==attack->in_room) {
            ring_log(NULL, "dance: %s return %s\n", GET_NAME(vict), GET_NAME(attack));
            act("You skillfully return $N's attack.",
                FALSE, vict, NULL, attack, TO_CHAR);
            act("$n skillfully returns your attack.",
                FALSE, vict, NULL, attack, TO_VICT);
            act("$n skillfully returns $N's attack.",
                FALSE, vict, NULL, attack, TO_ROOM);

            hit(vict, attack, TYPE_UNDEFINED);
        } else {
            ring_log(NULL, "dance: %s dance %s\n", GET_NAME(vict), GET_NAME(attack));
            act("You dance away from $N's attack.",
                FALSE, vict, NULL, attack, TO_CHAR);
            act("$n dances away from your attack.",
                FALSE, vict, NULL, attack, TO_VICT);
            act("$n dances away from $N's attack.",
                FALSE, vict, NULL, attack, TO_ROOM);
        }

        return true;
    } else if(number(1, 6) == 1) {
        if(number(10, 110) > GET_SKILL(vict, SKILL_DANCE)) {
            ring_log(NULL, "dance: %s trip\n", GET_NAME(vict));

            send_to_char("You trip as you try to dance away.\n\r", vict);
            act("$n trips as they try to dance.",
                FALSE, vict, NULL, attack, TO_ROOM);
            act("$n trips as they try to dance.",
                FALSE, vict, NULL, attack, TO_VICT);

            vict->position = POSITION_SITTING;
        }

        LearnFromMistake(vict, SKILL_DANCE, 1);
    }

    return false;
}

bool parry_check(char_data* attack, char_data* vict, int type) {
    obj_data*		shield;

    if(!(shield = FindObject(vict->equipment[WEAR_OFFHAND]))) {
        if(!(shield = FindObject(vict->equipment[WEAR_ONHAND])) ||
                !IS_SET(shield->extra_flags, ITEM_TWO_HANDED))
            return false;
    }

    if(ITEM_TYPE(shield) != ITEM_ARMOR &&
            ITEM_TYPE(shield) != ITEM_WEAPON)
        return false;

    int mod = dex_app[GET_DEX(vict)].reaction - dex_app[GET_DEX(attack)].reaction;

    if(!NewSkillSave(vict, attack, SKILL_PARRY, mod, 0)) {
        act("You parry $N's attack.", FALSE, vict, NULL, attack, TO_CHAR);
        act("$n parries your attack.", FALSE, vict, NULL, attack, TO_VICT);
        act("$n parries $N's attack.", FALSE, vict, NULL, attack, TO_ROOM);
        return true;
    } else if(number(1, 6) == 1)
        LearnFromMistake(vict, SKILL_PARRY, 1);

    return false;
}

bool dance_or_parry(char_data* attack, char_data* vict, int type) {
    int which = 0;

    if(!is_avoidable(type))
        return false;

    if(GET_POS(vict) < POSITION_STANDING)
        return false;

    if(can_do(vict, SKILL_DANCE, true))
        which |= 1;

    if(can_do(vict, SKILL_PARRY, true))
        which |= 2;

    if(which == 0)
        return false;

    if(vict->parry > pulse)
        return false;

    vict->parry = next_pulse(next_combat(vict));

    switch(which) {
    case 1:
        return dance_check(attack, vict, type);
    case 2:
        return parry_check(attack, vict, type);
    case 3:
        return (number(0, 1)
                ? dance_check(attack, vict, type)
                : parry_check(attack, vict, type));
    }

    return false;
}

int DamageTrivia(char_data *ch, char_data *v,
                 int dam, int type, obj_data* wpn) {
    if(ch->in_room == v->in_room) {
        SetVictFighting(ch, v);
        SetCharFighting(ch, v);
    }

    if(v->master == ch->Ident())
        stop_follower(v, false);

    unmeditate(ch);
    appear(ch);
    unsneak(ch);

    if(dance_or_parry(ch, v, type))
        dam = 0;

    if(IS_AFFECTED(v, AFF_SANCTUARY))
        dam = max((int)(dam/2), 0); /* sanc = 1/2 damage */

    if(IsWeaponTooHeavy(ch, wpn))
        dam = max((int)(dam * 2 / 3), 0);

    if(GET_MOVE(ch)<(GET_MAX_MOVE(ch)*15/100)) {
        dam = dam * 2 / 3;	/* low mv = 2/3's normal damage */
        if(number(1,2)==2)
            send_to_char("You're exhausted! You don't hit as hard.\n\r", ch);
    }
    if((GET_HIT(ch)<(GET_MAX_HIT(ch)*15/100)) && (GET_HIT(ch)<100)) {
        dam = dam * 3 / 2;	/* low HPs = 3/2's damage */
        if(number(1,2)==2)
            send_to_char("You feel a rush of adrenaline as you realize you might die!\n\r", ch);
    }

    if(IS_AFFECTED(ch, AFF_PARALYSIS))
        weaken_stun(ch, dam);

    if(IS_PC(v) &&
            ((!v->desc) && !IS_IMMORTAL(v))) {
        v->was_fighting = ch->Ident();
        act("$n is rescued by divine forces.", FALSE, v, 0, 0, TO_ROOM);
        v->was_in_room = v->in_room;
        if(v->in_room != NOWHERE)
            char_from_room(v);
        char_to_room(v, ROOM_COMBAT_STORAGE);
        if(IS_NPC(v)) {
            do_return(v, "", 0);
        }
        experience_t exp = GET_MAX_LEVEL(v) * 30000;
        if(GET_MAX_LEVEL(v)<6)
            exp = 1000;
	int lvls = HowManyClasses(v);
        if(lvls != 0)
            exp /= lvls;
        GET_EXP(v) -= exp;
        if(GET_EXP(v) < 0)
            GET_EXP(v) = 0;
        return(0);
    }

    dam = PreProcDam(v,type,dam);

    dam = WeaponCheck(ch, v, type, dam, wpn);

    DamageStuff(v, type, dam);

    dam = max(dam,0);
    char_data* tmp;
    if((tmp = FindChar(MOUNTED(v)))) {
        if(!RideCheck(v, -(dam/2))) {
            FallOffMount(v, tmp);
            WAIT_STATE(v, PULSE_VIOLENCE*2);
            Dismount(v, POSITION_SITTING);
        }
    } else if((tmp = FindChar(RIDDEN(v)))) {
        if(!RideCheck(tmp, -dam)) {
            FallOffMount(tmp, v);
            WAIT_STATE(tmp, PULSE_VIOLENCE*2);
            ThrowRider(v, POSITION_SITTING);
        }
    }

    return(dam);
}


int DoDamage(char_data *ch, char_data *v, int dam, int type) {
    if((number(1, 20) == 20) && dam > 0)
        dam *= 2;

    if(ch && IS_PC(ch) && GET_MAX_HIT(v) && !IS_PC(v)) {
        double exp = min((double) GET_EXP(v) * (double) dam /
                         2. / (double) GET_MAX_HIT(v),
                         10000.);
        gain_exp(ch, (experience_t) exp, TRUE);
    }

    use_hp(v, dam);
    update_pos(v);

    if(GET_POS(v) == POSITION_DEAD) {
        ring_log(0, "%s: killed by %s (attype = %d)\n",
                 GET_NAME(v), GET_NAME(ch), type);
    }

    FireShieldCheck(v, ch, type, dam);

    if(IS_SET(v->mob_act, ACT_INTER) &&
            number(0, 25) > (GET_CON(v) - dam)) {
        send_to_char("Your concentration is broken.\n\r", v);
        abort_craft(v);
    }

    return FALSE;
}

void FireShieldCheck(char_data* ch, char_data* v,
                     int type, int dam) {
    switch(type) {
    case TYPE_RANGEWEAPON:
    case TYPE_SUFFERING:
        return;

    default:
        if(!IsPhysicalDamage(type))
            return;

    case SKILL_BACKSTAB:
    case SKILL_BASH:
    case SKILL_THROW:
    case SKILL_STUN:
    case SKILL_CONSTRICT:
    case SKILL_BIND:
    case SKILL_CONTRACT:
    case SKILL_DUAL_WIELD:
    case SKILL_TRIP:
    case SKILL_KICK:
    case SKILL_THRUST:
        break;
    }

    if(!IS_AFFECTED(ch, AFF_FIRESHIELD) || !dam)
        return;

    dam = SkipImmortals(v, ch, dam);

    dam = PreProcDam(v, SPELL_FIRESHIELD, dam);

    if(!dam) {
        act("You laugh as $n's shield of fire engulfs you!",
            FALSE, ch, 0, v, TO_VICT);
        act("$N laughs as $n's fireshield envelops $M.",
            FALSE, ch, 0, v, TO_NOTVICT);
        act("Your shield of fire activates and $N laughs.",
            FALSE, ch, 0, v, TO_CHAR);
        return;
    } else {
        act("$n's shield of fire engulfs you!",
            FALSE, ch, 0, v, TO_VICT);
        act("$n's fireshield envelops $N.",
            FALSE, ch, 0, v, TO_NOTVICT);
        act("Your shield of fire activates.",
            FALSE, ch, 0, v, TO_CHAR);
    }

    DamageStuff(v, SPELL_FIRESHIELD, dam);

    use_hp(v, dam);
    update_pos(v);
    if(GET_POS(v) == POSITION_DEAD) {
        ring_log(0, "%s: killed by fireshield on %s\n",
                 GET_NAME(v), GET_NAME(ch));
    }
}


void DamageMessages(char_data *ch, char_data *v, int dam,
                    int attacktype) {
    int nr, max_hit, i, j;
    message_type *messages;

    if(attacktype == 0)
        attacktype = TYPE_HIT;

    if((attacktype >= FIRST_WEAPON_DAMAGE) &&
            (attacktype <= LAST_WEAPON_DAMAGE)) {
        dam_message(dam, ch, v, attacktype);
        if(ch->equipment[WEAR_ONHAND])
            BrittleCheck(ch, dam);
    } else {				/* spell attack */
        for(i = 0; i < MAX_MESSAGES; i++)
            if(fight_messages[i].a_type == attacktype)
                break;

        if(i < MAX_MESSAGES) {
            obj_data* weapon = FindObject(ch->equipment[WEAR_ONHAND]);

            nr = number(0, fight_messages[i].number_of_attacks - 1);

            for(j=1,messages=fight_messages[i].msg;(j<nr)&&(messages);j++)
                messages=messages->next;


            if(!CanHurt(ch, v)) {
                if(v != ch)
                    act(messages->god_msg.attacker_msg,
                        FALSE, ch, weapon, v, TO_CHAR);
                act(messages->god_msg.victim_msg,
                    FALSE, ch, weapon, v, TO_VICT);
                act(messages->god_msg.room_msg,
                    FALSE, ch, weapon, v, TO_NOTVICT);
            } else if(dam == 0) {
                if(v != ch)
                    act(messages->miss_msg.attacker_msg,
                        FALSE, ch, weapon, v, TO_CHAR);
                act(messages->miss_msg.victim_msg,
                    FALSE, ch, weapon, v, TO_VICT);
                act(messages->miss_msg.room_msg,
                    FALSE, ch, weapon, v, TO_NOTVICT);
            } else if(GET_POS(v) == POSITION_DEAD) {
                if(v != ch)
                    act(messages->die_msg.attacker_msg,
                        FALSE, ch, weapon, v, TO_CHAR);
                act(messages->die_msg.victim_msg,
                    FALSE, ch, weapon, v, TO_VICT);
                act(messages->die_msg.room_msg,
                    FALSE, ch, weapon, v, TO_NOTVICT);
            } else {
                if(v != ch)
                    act(messages->hit_msg.attacker_msg,
                        FALSE, ch, weapon, v, TO_CHAR);
                act(messages->hit_msg.victim_msg,
                    FALSE, ch, weapon, v, TO_VICT);
                act(messages->hit_msg.room_msg,
                    FALSE, ch, weapon, v, TO_NOTVICT);
            }
        }
    }

    switch (GET_POS(v)) {
    case POSITION_MORTALLYW:
        act("$n is mortally wounded.",
            TRUE, v, 0, 0, TO_ROOM);
        act("You are mortally wounded.",
            FALSE, v, 0, 0, TO_CHAR);
        break;
    case POSITION_INCAP:
        act("$n is incapacitated.",
            TRUE, v, 0, 0, TO_ROOM);
        act("You are incapacitated.",
            FALSE, v, 0, 0, TO_CHAR);
        break;
    case POSITION_STUNNED:
        act("$n is stunned.",
            TRUE, v, 0, 0, TO_ROOM);
        act("You're stunned.",
            FALSE, v, 0, 0, TO_CHAR);
        break;
    case POSITION_DEAD:
        break;

    default:			/* >= POSITION SLEEPING */

        max_hit=hit_limit(v);

        if(dam > (max_hit/5)) {
            act("That Really HURT!",FALSE, v, 0, 0, TO_CHAR);
        }
        if(GET_HIT(v) < GET_FLEE(v) && GET_HIT(v) > 0) {
            if(number(1,2)==2)
                act("You wish that your wounds would stop BLEEDING so much!",
                    FALSE,v,0,0,TO_CHAR);

            // Add condition where berserk mob ought not to stand/flee
            // add condition where attack type bash and trip should not cause stand/flee
            // 9/26/2001
            if( ( (IS_SET(v->mob_act, ACT_WIMPY) && !IS_AFFECTED(v, AFF_BERSERK) ) ||
                    (IS_SET(v->flags, PLR_WIMPY) && !IS_AFFECTED(v, AFF_BERSERK) ) ) &&
                    !(attacktype == SKILL_BASH || attacktype == SKILL_TRIP ) ) {
                if(GET_POS(v) != POSITION_STANDING)
                    StandUp(v);
                else
                    do_flee(v, "", 0);
            }
        }
        if(MOUNTED(v)) {
            /* chance they fall off */
            RideCheck(v, -dam/2);
        }
        char_data* rider;
        if((rider = FindChar(RIDDEN(v)))) {
            /* chance the rider falls off */
            RideCheck(rider, -dam);
        }
        break;
    }
}

int LifeSavers(char_data* ch) {
    room_data* rp = real_roomp(ch->in_room);

    if(IS_AFFECTED(ch, AFF_LIFE_PROT)) {
        BreakLifeSaverObj(ch);
    } else if(rp && IS_SET(rp->room_flags, NO_DEATH)) {
        int	location;

        GET_HIT(ch) = 1;
        update_pos(ch);

        act("$n disappears in a searing burst of flame.",
            TRUE, ch, NULL, NULL, TO_ROOM);
        send_to_char("Your world shifts in a burst of flame.\n\r", ch);

        if(!(location = GET_HOME(ch)) || !real_roomp(location))
            location = ROOM_RECALL;

        if(!IS_PC(ch))
            extract_char(ch);
        else {

            // force poly/shift to return
            if(IS_NPC(ch)) {
                char_data* real = real_character(ch);

                do_return(ch, "", 0);

                ch = real;
            }

            // get rid of all affects and spells on 'em
            affect_remove_all(ch);

            char_from_room(ch);
            char_to_room(ch, location);
            act("$n suddenly appears in a puff of smoke!",
                TRUE, ch, 0, 0, TO_ROOM);
            do_look(ch, "", 15);
        }
    } else
        return 0;

    return 1;
}

int DamageEpilog(char_data *ch, char_data *victim, int death_type) {
    int dead = 0;

    if(IS_PC(victim)&&GET_POS(victim) == POSITION_DEAD)
        died_attacks(victim);

    if(!AWAKE(victim))
        if(victim->fighting)
            stop_fighting(victim);

    if(GET_POS(victim) == POSITION_DEAD)
        LifeSavers(victim);

    if(ch && GET_POS(ch) == POSITION_DEAD)
        LifeSavers(ch);

    if(ch && (ch != victim) && victim) {
        if(GET_POS(victim) == POSITION_DEAD) {
            if(!IS_PC(victim)) {
                OccurToMob(victim, ch, occurDeath, 0, NULL);
                OccurToMob(ch, victim, occurKill, 0, NULL);

                death_exp(ch, victim);
            }
            //	    else
            //		death_cries(ch, victim, death_type);
        }

        if(GET_POS(ch) == POSITION_DEAD) {
            if(!IS_PC(ch)) {
                OccurToMob(ch, victim, occurDeath, 0, NULL);
                OccurToMob(victim, ch, occurKill, 0, NULL);

                death_exp(victim, ch);
            } else
                death_cries(victim, ch, death_type);
        }
    }

    if(victim && GET_POS(victim) == POSITION_DEAD) {
        if(IS_PC( victim ))
            if(ch && ch != victim)
                death_cries(ch, victim, death_type);
            else
                death_cries( victim, victim, death_type);
        die(victim);
        dead = 1;
    }

    if(ch && GET_POS(ch) == POSITION_DEAD && ch != victim)
        die(ch);

    return dead;
}

void death_exp(char_data* ch, char_data* victim) {
    if(IS_PC(victim))
        return;

    if(IS_AFFECTED(ch, AFF_GROUP)) {
        group_gain(ch, victim);
    } else {
	// award exp to a single person, divide it by two because half
	// was already awarded for the combat itself
        gain_exp(ch, GET_EXP(victim) / 2, FALSE);
        change_alignment(ch, victim);
    }
}

void death_cries(char_data* ch, char_data* victim, int death_type) {
    room_data* room = real_roomp(victim->in_room);
    const char* name;
    char namebuf[256];
    char* pkill;
    const char* where = room ? room->name.data() : "nowhere";
    const char* vict;
    char victbuf[256];
    const char* message;

    static char* death_messages[] =
        {
            ACT_RED "### $N was just killed by $n in cold blood." ACT_NORMAL,
            ACT_RED "### $N was just killed by $n mercilessly." ACT_NORMAL,
            ACT_RED "### $N was just killed by $n mercilessly in cold blood." ACT_NORMAL,
            ACT_RED "### $n just massacred $N." ACT_NORMAL,
            ACT_RED "### $N was just massacred to death by $n." ACT_NORMAL,
            ACT_RED "### $N just became vitality impaired." ACT_NORMAL
        };

    died_attacks(victim);
    REMOVE_BIT(victim->flags, PLR_PKILLER);
    REMOVE_BIT(victim->flags, PLR_THIEF);

    if( !death_type ) {

        if( ch != victim && IS_PC(ch)) {
            pkill = " -- <Player kill>";

            if(IS_NPC(ch)) {
                snprintf(namebuf, sizeof(namebuf), "%s (%s)",
                         GET_NAME(ch), GET_NAME(real_character(ch)));
                name = namebuf;
            } else
                name = GET_NAME(ch);
        } else {
            pkill = "";
            name = GET_NAME(ch);
        }
    } else {
        pkill = "";
        switch( death_type ) {
        case DEATH_SUN:
            name = "the sun";
            break;
        case DEATH_SACRED:
            name = "a SACRED room";
            break;
        case DEATH_EARTHQUAKE:
            name = "an earthquake";
            break;
        case DEATH_GOD_PROT:
            name = "a god protected room";
            break;
        default:
            name = "an UNDEFINED death type";
            break;
        }
    }

    if(IS_NPC(victim)) {
        snprintf(victbuf, sizeof(victbuf), "%s (%s)",
                 GET_NAME(victim),
                 GET_NAME(real_character(victim)));
        vict = victbuf;
    } else
        vict = GET_NAME(victim);

    print_log("%s killed by %s at %s(%d)%s",
              vict, name, where, victim->in_room, pkill);

    switch( death_type ) {
    case DEATH_NORMAL:
        if( ch == victim )
            message = ACT_RED "### $N passed away in their sleep" ACT_NORMAL;
        else
            message = death_messages[number(0, sizeof(death_messages) /
                                            sizeof(*death_messages) - 1)];
        break;
    case DEATH_SUN:
        message = ACT_RED "### $n was just burned to a crisp by the sun." ACT_NORMAL;
        break;
    case DEATH_SACRED:
        message = ACT_RED "### $n was just burned to death by holy power." ACT_NORMAL;
        break;
    case DEATH_EARTHQUAKE:
        message = ACT_RED "### $n was just killed in the earthquake." ACT_NORMAL;
        break;
    case DEATH_GOD_PROT:
        message = ACT_RED "### $n incurred the wrath of the gods." ACT_NORMAL;
        break;
    default:
        message = ACT_RED "### $n was just killed." ACT_NORMAL;
        break;
    }
    act(message,
        FALSE, ch, NULL, victim, TO_WORLD | ACT_TO_ROOM | TO_CHAR);
}

int damage(char_data *ch, char_data *victim,
           int dam, int attacktype, obj_data* wpn) {
    ring_log(NULL, "damage: %s deals %d to %s\n",
             GET_NAME(ch), dam, GET_NAME(victim));

    if(DamCheckDeny(ch, victim, attacktype))
        return FALSE;

    dam = SkipImmortals(victim, ch, dam);

    if(!DamDetailsOk(ch, victim, dam, attacktype))
        return FALSE;

    dam = DamageTrivia(ch, victim, dam, attacktype, wpn);

    if(DoDamage(ch, victim, dam, attacktype)) {
        return TRUE;
    }

    DamageMessages(ch, victim, dam, attacktype);

    if(WeaponSpell(ch, victim, attacktype, wpn))
        return TRUE;

    if(DamageEpilog(ch, victim, DEATH_NORMAL))
        return(TRUE);

    return FALSE;		/* not dead */
}

int GetWeaponType(char_data *ch, obj_data **wielded) {
    int w_type;

    obj_data* item;
    if((item =FindObject(ch->equipment[WEAR_ONHAND])) &&
            (item->type_flag == ITEM_WEAPON)) {

        *wielded = item;
        w_type = Getw_type(*wielded);

    } else {
        if(ch->attack_type > TYPE_HIT)
            w_type = ch->attack_type;
        else
            w_type = RacialAttackType(ch);

        *wielded = 0;  /* no weapon */
    }

    return w_type;
}

int Getw_type(obj_data* obj) {
    if(!obj)
        return TYPE_HIT;

    return Getw_type(obj->value[3]);
}

bool IsPiercing(obj_data* weapon) {
    if(!weapon || weapon->type_flag != ITEM_WEAPON)
        return false;

    return IsPiercing(Getw_type(weapon));
}

bool IsPiercing(int dam_type) {
    switch(dam_type) {
    case TYPE_STAB:
    case TYPE_STING:
    case TYPE_PIERCE:
    case TYPE_SPEAR:
        return true;
    }

    return false;
}

int Getw_type(int type) {
    int w_type;

    if(type >= FIRST_WEAPON_DAMAGE && type <= LAST_WEAPON_DAMAGE)
        return type;

    switch (type) {
    case WEAPON_SMITE:
        w_type = TYPE_SMITE;
        break;
    case WEAPON_STAB:
        w_type = TYPE_STAB;
        break;
    case WEAPON_WHIP:
        w_type = TYPE_WHIP;
        break;
    case WEAPON_SLASH:
        w_type = TYPE_SLASH;
        break;
    case WEAPON_SMASH:
        w_type = TYPE_SMASH;
        break;
    case WEAPON_CLEAVE:
        w_type = TYPE_CLEAVE;
        break;
    case WEAPON_CRUSH:
        w_type = TYPE_CRUSH;
        break;
    case WEAPON_BLUDGEON:
        w_type = TYPE_BLUDGEON;
        break;
    case WEAPON_CLAW:
        w_type = TYPE_CLAW;
        break;
    case WEAPON_BITE:
        w_type = TYPE_BITE;
        break;
    case WEAPON_STING:
        w_type = TYPE_STING;
        break;
    case WEAPON_PIERCE:
        w_type = TYPE_PIERCE;
        break;
    case WEAPON_RANGED:
        w_type = TYPE_RANGEWEAPON;
        break;
    case WEAPON_SPEAR:
        w_type = TYPE_SPEAR;
        break;
    default:
        w_type = TYPE_HIT;
        break;
    }

    return(w_type);
}

int HitCheckDeny(char_data *ch, char_data *victim, int type) {
    room_data *rp;

    rp = real_roomp(ch->in_room);
    if(rp && rp->room_flags&PEACEFUL) {
        print_log("hit() called in PEACEFUL room [%ld]", ch->in_room);
        stop_fighting(ch);
        return(TRUE);
    }

    if(ch->in_room != victim->in_room) {
        print_log("NOT in same room when fighting : %s, %s, [%ld, %ld]",
                  GET_NAME(ch), GET_NAME(victim),
                  ch->in_room, victim->in_room);
        stop_fighting(ch);
        return(TRUE);
    }

    if(victim->attackers >= 6 && ch->fighting != victim->Ident()) {
        send_to_char("You can't attack them,  no room!\n\r", ch);
        return(TRUE);
    }

    /*
       if the character is already fighting several opponents, and he wants
       to hit someone who is not currently attacking him, then deny them.
       if he is already attacking that person, he can continue, even if they
       stop fighting him.
       */
    if((ch->attackers >= 6) && (victim->fighting != ch->Ident()) &&
            ch->fighting != victim->Ident()) {
        send_to_char("There are too many other people in the way.\n\r", ch);
        return(TRUE);
    }

    if(victim == ch) {
        if(Hates(ch,victim)) {
            RemHated(ch, victim);
        }
        return(TRUE);
    }

#if 0
    if(GET_POS(victim) == POSITION_DEAD)
        return(TRUE);
#endif

    char_data* tmp;
    if((tmp = FindChar(MOUNTED(ch)))) {
        if(!RideCheck(ch, -5)) {
            FallOffMount(ch, tmp);
            Dismount(ch, POSITION_SITTING);
            return(TRUE);
        }
    } else {
        if((tmp = FindChar(RIDDEN(ch)))) {
            if(!RideCheck(tmp,-10)) {
                FallOffMount(tmp, ch);
                ThrowRider(ch, POSITION_SITTING);
                return(TRUE);
            }
        }
    }

    if(!IS_AFFECTED(ch, AFF_BERSERK)) {
        if((GET_RACE(ch) != RACE_HALFORC && !IsLarge(ch)) &&
                (GET_MAX_MOVE(ch) < -10 || GET_MOVE(ch) < -10)) {
            send_to_char("You are too exhausted to fight any more.\n\r",ch);
            stop_fighting(ch);
            return(TRUE);
        } else if(GET_MOVE(ch) < -30 || GET_MAX_MOVE(ch) < -30) {
            send_to_char("You are too exhausted to fight any more.\n\r",ch);
            stop_fighting(ch);
            return(TRUE);
        }
    }

    return(FALSE);

}

int IsWeaponTooHeavy(char_data *ch, obj_data* wpn) {
    return wpn && (GET_OBJ_WEIGHT(wpn) > str_app[GET_STR(ch)].wield_w);
}

/* calculate thaco. the lower the better */

int CalcThaco(char_data *ch, obj_data* wpn) {
    int calc_thaco;

    if(!IS_NPC(ch))
        calc_thaco=thaco(ch);
    else
        calc_thaco = 30;	/* mob thaco is in their hitroll */

    if(IsWeaponTooHeavy(ch, wpn)) {
        calc_thaco += 3*(GET_OBJ_WEIGHT(wpn) - str_app[GET_STR(ch)].wield_w);
        if(number(1,2) == 1)
            send_to_char(
                "You grunt with effort as you try to manage that overbearing weapon.\n\r",ch);
    }

    calc_thaco -= str_app[GET_STR(ch)].tohit;
    calc_thaco -= GET_HITROLL(ch);

    if(GET_POS(ch) != POSITION_STANDING)
        calc_thaco += 4;

    if(IS_SET(ch->affected_by, AFF_BLIND))
        calc_thaco += 4;

    return(calc_thaco);
}

/*
 * return: 0 for a miss with a miss message
 *         1 for a miss with no miss message
 *         2 for a hit
 */
int HitOrMiss(char_data *ch, char_data *victim, int calc_thaco) {
    int diceroll, victim_ac, scoot;

    if(!AWAKE(victim) || IS_AFFECTED(victim, AFF_PARALYSIS) ||
            affected_by_spell(victim, SPELL_WEB))
        return (2);

    if(IS_AFFECTED(victim,AFF_ILLUSION) &&
            !IS_AFFECTED(ch, AFF_TRUE_SIGHT) &&
            !IS_AFFECTED(ch, AFF_GREAT_SIGHT) &&
            victim->fighting == ch->Ident()) {
        int images = (GET_MAX_LEVEL(victim) + 9) / 10;

        images = min(images, 9);
        if(!OnlyClass(victim, CLASS_PSI))
            images /= 2;
        images = max(images, 2);

        if(number(1, images) != 1) {
            act("$N's blow lands on an illusion of $n.",FALSE,victim,0,ch,TO_NOTVICT);
            act("$N's blow lands on an illusion.",FALSE,victim,0,ch,TO_CHAR);
            act("Your blow lands on an illusion of $n.",FALSE,victim,0,ch,TO_VICT);
            return (1);
        }
    }

    scoot = (number(0, 20) + GET_DEX(victim)/6);

    if(IS_SET(ch->mob_act, ACT_HUGE)
            && (GET_RACE(victim) == RACE_GNOME))
        if(number(0, 100) < scoot) {
            act("$n squirts around $N's big, clumsy attack!",FALSE,victim,0,ch,TO_NOTVICT);
            act("You quickly scoot out of the way of $N's big, clumsy swipe!",FALSE,victim,0,ch,TO_CHAR);
            act("That little shit $n quickly scoots out of the way of your swing!",FALSE,victim,0,ch,TO_VICT);
            return (1);
        }

    if(IS_SET(victim->affected_by, AFF_BLIND))
        calc_thaco -= 4;

    // more attackers makes it much easier to hit
    calc_thaco -= (victim->attackers - 1) * 4;

    diceroll  = number(1,40 /*30*/); /* a little more random */
    victim_ac = GET_AC(victim);
    victim_ac /= 10;
    if(diceroll<30 && (diceroll==1 || (calc_thaco-diceroll)>victim_ac))
        return(0); /* missed */
    else {
        double dodge = 0.;

        // npcs that have AFF_DODGE automatically get some skill
        if(!IS_PC(victim) && IS_AFFECTED(victim, AFF_DODGE))
            dodge = (double) MaxSkill / 100.;

        // if they have skills, use their dodge skill
        else if(0 != victim->skills)
            dodge = (double) victim->skills[SKILL_DODGE].learned / 100.;

        // if they have no dodge skill, they get hit
        if(0. == dodge)
            return 2;

        // if they're bound or sleeping they can't dodge
        if(victim->binded_by || GET_POS(victim) <= POSITION_SITTING)
            return 2;

        dodge = (double)(GET_DEX(victim)-GET_DEX(ch)+15) * dodge;

        if(number(1, 40) < (int)(dodge)) {
            act("$n dodges $N's blow.", FALSE, victim, 0, ch, TO_NOTVICT);
            act("You dodge $N's blow.", FALSE, victim, 0, ch, TO_CHAR);
            act("$n dodges your blow.", FALSE, victim, 0, ch, TO_VICT);
            return(1);
        } else if(number(1,10) <= 3)
            LearnFromMistake(victim, SKILL_DODGE, 0);
    }

    return(2);
}

void MissVictim(char_data *ch, char_data *v, int type,
                int w_type, obj_data* w) {
    if(type <= 0)
        type = w_type;
    damage(ch, v, 0, w_type, NULL);
}


int GetWeaponDam(char_data *ch, char_data *v,
                 obj_data *wielded, int w_type) {
    list<affected_type*>::iterator aff;
    int dam, typemod;
    obj_data *obj;

    typemod = 0;

    if(!wielded) {
        if(affected_by_spell(ch, SPELL_STONE_FIST) &&
                !affected_by_spell(ch, SKILL_FORM)      &&
                (w_type == TYPE_BITE || w_type == TYPE_STING    ||
                 w_type == TYPE_PIERCE || w_type == TYPE_CLEAVE ||
                 w_type == TYPE_STAB || w_type == TYPE_WHIP ||
                 w_type == TYPE_SLASH)  ) {
            for(aff = ch->affected.begin(); aff != ch->affected.end(); aff++)
                if((*aff)->type() == SPELL_STONE_FIST)
                    typemod = (*aff)->modifier(0);
        }
    }

    dam  = str_app[GET_STR(ch)].todam;
    dam += GET_DAMROLL(ch);

    if(!wielded)
        dam += dice(max(ch->damnodice - typemod, 1),
                    max(ch->damsizedice - typemod, 1));
    else {
        if(wielded->value[2] > 0 && wielded->value[1] > 0) {
            int wdam = dice(wielded->value[1], wielded->value[2]);
            for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i) {
                switch(wielded->affected[i].location) {
                case APPLY_RACE_SLAYER:
                    if(wielded->affected[i].modifier == GET_RACE(v))
                        wdam *= 2;
                    break;

                case APPLY_ALIGN_SLAYER:
                    switch(wielded->affected[i].modifier) {
                    case 2:
                        if(IS_GOOD(v))
                            wdam *= 2;
                        break;
                    case 1:
                        if(IS_NEUTRAL(v))
                            wdam *= 2;
                        break;
                    case 0:
                        if(IS_EVIL(v))
                            wdam *= 2;
                        break;
                    }
                    break;
                }
            }

            dam += wdam;
        } else {
            act("$p snaps into pieces!", TRUE, ch, wielded, 0, TO_CHAR);
            act("$p snaps into pieces!", TRUE, ch, wielded, 0, TO_ROOM);
            if((obj = unequip_char(ch, wielded->eq_pos))!=NULL) {
                MakeScrap(ch, obj, BLOW_DAMAGE);
                dam += 1;
            }
        }
    }

    if(IS_AFFECTED(ch, AFF_BERSERK) && ch->skills)
        dam += dam * ch->skills[SKILL_BERSERK].learned / 250;
    /* Gimhael made the above / 100 at first, this could mean DOUBLE damage! */

    dam *= 1 + (POSITION_STANDING - GET_POS(v)) / 3;
    /* Position  sitting  x 1.33 */
    /* Position  resting  x 1.66 */
    /* Position  sleeping x 2.00 */
    /* Position  stunned  x 2.33 */
    /* Position  incap    x 2.66 */
    /* Position  mortally x 3.00 */

    if(GET_POS(v) <= POSITION_DEAD)
        return(0);

    dam = max(1, dam);  /* Not less than 0 damage */

    return(dam);

}

void HitVictim(char_data *ch, char_data *v, int dam,
               int type, int w_type, obj_data* w) {
    if(type == SKILL_BACKSTAB) {
        dam -= GET_DAMROLL(ch);
        if(dam > 0)
            dam *= backstab_mult(GET_LEVEL(ch, THIEF_LEVEL_IND));
        dam += GET_DAMROLL(ch);
        damage(ch, v, dam, type, w);
    } else {
        damage(ch, v, dam, w_type, w);
    }
}


void hit(char_data *ch, char_data *victim, int type) {
    int w_type, thaco = 0, dam;
    obj_data *wielded;	/* this is rather important. */

    if(GET_POS(ch) <= POSITION_STUNNED) {
        print_log("hit: attacker (%s) is stunned", GET_NAME(ch));
        return;
    }

    ring_log(NULL, "hit: %s->%s (%d)\n", GET_NAME(ch), GET_NAME(victim), type);

    if(HasClass(ch, CLASS_WARRIOR) ||
            HasClass(ch, CLASS_PALADIN) ||
            HasClass(ch, CLASS_RANGER)) {
        if(number(1,101) >
                (GET_MAX_LEVEL(ch) / 2 + GET_CON(ch) * 2 + number(1,10)))
            use_move(ch, 1);
    } else
        use_move(ch, 1);


    if(HitCheckDeny(ch, victim, type))
        return;

    wielded = FindObject(ch->equipment[WEAR_ONHAND]);
    if(type == SKILL_DUAL_WIELD) {
        wielded = FindObject(ch->equipment[WEAR_OFFHAND]);
        if(!wielded) {
            print_log("%s: using dual wield without a weapon...",
                      GET_REAL_NAME(ch));
            return;
        }
        if(!HasClass(ch, CLASS_RANGER))
            thaco = +5;		/* offhand has a -5 penalty */
    }

    if(!wielded)
        w_type = ch->attack_type;
    else if(wielded->type_flag != ITEM_WEAPON)	// not a weapon,
        // they're just smashing away
    {
        w_type = TYPE_SMASH;
        wielded = NULL;
    } else {
        w_type = Getw_type(wielded);
        thaco += CalcThaco(ch, wielded);
    }

    StartFight(ch, victim, 0, false, ch);

    switch (HitOrMiss(ch, victim, thaco)) {
    case 0:
        ring_log(NULL, "hit: %s miss(2)\n", GET_NAME(ch));
        MissVictim(ch, victim, type, w_type, wielded);
        break;

    case 1:
        ring_log(NULL, "hit: %s miss(1)\n", GET_NAME(ch));
        break;

    default:
        ring_log(NULL, "hit: %s hits\n", GET_NAME(ch));
        if((dam = GetWeaponDam(ch, victim, wielded, w_type)) > 0)
            HitVictim(ch, victim, dam, type, w_type, wielded);
        else
            MissVictim(ch, victim, type, w_type, wielded);

        break;
    }
}

void range_hit(char_data *ch, char_data *targ,
               obj_data *missile, int dir, int range) {
    int calc_thaco, victim_ac, dam, cdir, cdr, rng;
    char buf[MAX_STRING_LENGTH];

    ring_log(NULL, "range_hit: %s->%s\n", GET_NAME(ch), GET_NAME(targ));

    calc_thaco = CalcThaco(ch, missile);
    calc_thaco -= GET_HITROLL(ch);
    calc_thaco += 2*range;
    if(GET_POS(targ)<=POSITION_SITTING)
        calc_thaco += 5;

    victim_ac  = GET_AC(targ) / 10;

    if((calc_thaco-number(1,20))>victim_ac || IsImmune(ch,IMM_PIERCE)) {
        obj_to_room(missile, targ->in_room);
        act("You missed $N!", TRUE,ch,0,targ,TO_CHAR);
        act("$n narrowly misses $N!", TRUE,ch,0,targ,TO_ROOM);
        snprintf(buf,sizeof(buf),"$p from %s narrowly misses you!\n\r",dir_from[dir]);
        act(buf, TRUE,targ,missile,0,TO_CHAR);
        snprintf(buf,sizeof(buf),"$p from %s narrowly misses $n!",dir_from[dir]);
        act(buf, TRUE,targ,missile,0,TO_ROOM);

        if(!IS_PC(targ)) {
            AddHated(targ,ch);
            cdir = can_see_linear(targ,ch,&rng,&cdr);
            if(cdir!=-1 && GET_POS(targ)>POSITION_SLEEPING && !targ->fighting) {
                StandUp(targ);
                act("$n roars angrily and charges!",TRUE,targ,0,0,TO_ROOM);
                set_charging(targ, ch, cdir);
            }
        }
        return;
    }

    obj_to_char(missile, targ);
    dam = dice(missile->value[1],missile->value[2]);
    snprintf(buf,sizeof(buf),"$p %s hits you!\n\r",dir_from[dir]);
    act(buf, TRUE,targ,missile,0,TO_CHAR);
    snprintf(buf,sizeof(buf),"$p %s hits $n!",dir_from[dir]);
    act(buf, TRUE,targ,missile,0,TO_ROOM);
    snprintf(buf, sizeof(buf), "%s is dead! R.I.P.\n\r", GET_NAME(targ));

    if(!damage(ch, targ, dam, TYPE_RANGEWEAPON, missile)) {
        if(!IS_PC(targ)) {
            AddHated(targ,ch);
            cdir = can_see_linear(targ,ch,&rng,&cdr);
            if(cdir!=-1 && GET_POS(targ)>POSITION_SLEEPING && !targ->fighting) {
                StandUp(targ);
                act("$n roars angrily and charges!",TRUE,targ,0,0,TO_ROOM);
                set_charging(targ, ch, cdir);
            }
        }
    } else {
        send_to_room(buf, ch->in_room);
    }

    return;
}

void set_charging(char_data* ch, char_data* targ, int dir) {
    if(!ch->timers[CHARGE_TIMER]) {
        ChargeEvent*	event = new ChargeEvent(ch, targ, dir);
        event->queue(next_pulse(first_combat(ch)), TRUE);
    }
}

void stop_charging(char_data* charger) {
    if(charger->timers[CHARGE_TIMER])
        delete charger->timers[CHARGE_TIMER];
}

int is_charging(char_data* charger, char_data* chargee) {
    return (charger->timers[CHARGE_TIMER] &&
            ((ChargeEvent*) charger->timers[CHARGE_TIMER])->charging(chargee));
}

/* control the fights going on */
struct attack_counts_t {
    int clss, level, count;
}
attack_counts[] =
    {
        {	WARRIOR_LEVEL_IND,	50,	5 },
        {	WARRIOR_LEVEL_IND,	33,	4 },
        {	WARRIOR_LEVEL_IND,	22,	3 },
        {	WARRIOR_LEVEL_IND,	11,	2 },

        {	RANGER_LEVEL_IND,	50,	4 },
        {	RANGER_LEVEL_IND,	32,	3 },
        {	RANGER_LEVEL_IND,	16,	2 },

        {	PALADIN_LEVEL_IND,	50,	4 },
        {	PALADIN_LEVEL_IND,	32,	3 },
        {	PALADIN_LEVEL_IND,	16,	2 },

        {	SHIFTER_LEVEL_IND,	50,	4 },
        {	SHIFTER_LEVEL_IND,	32,	3 },
        {	SHIFTER_LEVEL_IND,	16,	2 },

        {	BARD_LEVEL_IND,		50,	4 },
        {	BARD_LEVEL_IND,		32,	3 },
        {	BARD_LEVEL_IND,		16,	2 },

        {	THIEF_LEVEL_IND,	50,	3 },
        {	THIEF_LEVEL_IND,	25,	2 },

        {	CLERIC_LEVEL_IND,	50,	2 },

        {	DRUID_LEVEL_IND,	50,	2 },

        {	-1 }
    };

int get_speed(char_data* ch) {
    attack_counts_t *ptr;

    if(IS_NPC(ch)) {
        if(IS_PC(ch))
            return min(ch->mult_att, 5);

        return ch->mult_att;
    }

    if(GET_TRUST(ch) >= TRUST_IMP)
        return PULSE_VIOLENCE;

    for(ptr = attack_counts ; ptr->clss != -1 ; ptr++) {
        if(HasClass(ch, 1 << ptr->clss) &&
                (GET_LEVEL(ch, ptr->clss) >= ptr->level)) {
            return ptr->count;
        }
    }

    return (GET_MAX_LEVEL(ch) > 49) ? 2 : 1;
}

void BreakLifeSaverObj(char_data *ch) {

    int found=FALSE, i, j;
    obj_data *o;
    int location;

    /*
     *  check eq for object with the effect
     */
    for (i = 1; i< MAX_WEAR && !found; i++) {
        if((o = FindObject(ch->equipment[i]))) {
            for (j=0; j<MAX_OBJ_AFFECT; j++) {
                if(o->affected[j].location == APPLY_SPELL) {
                    if(IS_SET(o->affected[j].modifier, AFF_LIFE_PROT)) {
                        found = i;
                    }
                }
            }
        }
    }
    if(found) {
        /*
         *  break the fucker.
         */

        act("$N disappears as $p shatters with a blinding flash of light!",
            TRUE, ch, o, ch, TO_NOTVICT);
        act("Your world shifts as $p shatters with a blinding flash of light!",
            TRUE, ch, o, ch, TO_CHAR);

        if((o = unequip_char(ch, found)) != NULL) {
            MakeScrap(ch, o, BLOW_DAMAGE);
        }

        /* now recall them */
        if(GET_HOME(ch))
            location = GET_HOME(ch);
        else
            location = ROOM_RECALL;

        if(!real_roomp(location)) {
            print_log("Recalling %s to non-exist room %d",
                      GET_NAME(ch), location);
            location = ROOM_RECALL;
        }

        /* zap 'em */
        GET_HIT(ch) = 1;
        update_pos(ch);

        /* a location has been found. */

        char_from_room(ch);
        char_to_room(ch, location);
        act("$n appears in the middle of the room.", TRUE, ch, 0, 0, TO_ROOM);
        do_look(ch, "",15);
    } else {
        print_log("%s has AFF_LIFE_PROT but no life saver", GET_NAME(ch));
    }
}

int BrittleCheck(char_data *ch, int dam) {
    obj_data *obj;

    if(dam <= 0)
        return(FALSE);

    if((obj=FindObject(ch->equipment[WEAR_ONHAND]))) {
        if(IS_OBJ_STAT(obj, ITEM_BRITTLE)) {
            if((obj = unequip_char(ch,WEAR_ONHAND))!=NULL) {
                print_ch(ch, "%s shatters and falls to pieces.\n\r",
                         OBJ_SHORT(obj));
                MakeScrap(ch, obj, BLOW_DAMAGE);
                if ((ch->equipment[LOADED])&&
                        0!=(obj=unequip_char(ch,LOADED))) {
                    print_ch(ch, "%s falls out and onto the ground.\n\r",
                             OBJ_SHORT(obj));
                    obj_to_room(obj,ch->in_room);
                }
                return(TRUE);
            }
        }
    }

    return FALSE;
}

int PreProcDam(char_data *ch, int type, int dam) {
    unsigned	Our_Bit = 0;

    /*
       long, intricate list, with the various bits and the various spells and
       such determined
       */

    switch (type) {
    case SPELL_FEAR:
        Our_Bit = IMM_FEAR;
        break;

        /*  Already getting a save
            case SKILL_COMBUSTION:
            case SKILL_DRAIN_MANA:
            case SKILL_CONSTRICT:
            case SKILL_PSIONIC_BLAST:
            case SKILL_BRAINSTORM:
            case SKILL_THOUGHT_THROW:
        	Our_Bit = IMM_PSIONIC;
        	break;
        */

    case SPELL_FIRESHIELD:
    case SPELL_BURNING_HANDS:
    case SPELL_FIRE_WIND:
    case SPELL_FLAMESTRIKE:
    case SPELL_FIREBALL:
    case SPELL_LAVA_STORM:
    case SPELL_FIRE_BREATH:
        Our_Bit = IMM_FIRE;
        break;

    case SPELL_CALL_LIGHTNING:
    case SPELL_SHOCKING_GRASP:
    case SPELL_ELECTROCUTE:
    case SPELL_ELECTRIC_FIRE:
    case SPELL_CHAIN_ELECTROCUTION:
    case SPELL_LIGHTNING_BREATH:
        Our_Bit = IMM_ELEC;
        break;

    case SPELL_CHILL_TOUCH:
    case SPELL_FROST_CLOUD:
    case SPELL_ICE_STORM:
    case SPELL_FROST_BREATH:
        Our_Bit = IMM_COLD;
        break;

    case SPELL_SUNRAY:
    case SPELL_HARMFUL_TOUCH:
    case SPELL_WITHER:
    case SPELL_RUPTURE:
    case SPELL_IMPLODE:
    case SPELL_DISINTEGRATE:
        Our_Bit = IMM_ENERGY;
        break;

    case SPELL_ENERGY_DRAIN:
    case SPELL_VAMPYRIC_TOUCH:
        Our_Bit = IMM_DRAIN;
        break;

    case SPELL_ACID_BLAST:
    case SPELL_ACID_RAIN:
    case SPELL_ACID_BREATH:
        Our_Bit = IMM_ACID;
        break;

    case SPELL_THORN:
    case SPELL_CREEPING_DOOM:
    case SKILL_BACKSTAB:
    case TYPE_PIERCE:
    case TYPE_STING:
    case TYPE_RANGEWEAPON:
    case TYPE_STAB:
    case TYPE_SPEAR:
        Our_Bit = IMM_PIERCE;
        break;

    case TYPE_SLASH:
    case TYPE_WHIP:
    case TYPE_CLEAVE:
    case TYPE_CLAW:
        Our_Bit = IMM_SLASH;
        break;

    case TYPE_BLUDGEON:
    case TYPE_HIT:
    case SKILL_KICK:
    case TYPE_CRUSH:
    case TYPE_BITE:
    case TYPE_SMASH:
    case TYPE_SMITE:
        Our_Bit = IMM_BLUNT;
        break;

    case SPELL_POISON:
    case SPELL_POISON_GAS:
        Our_Bit = IMM_POISON;
        break;

    case SONG_BRAIN_DAMAGE:
    case SONG_WABBIT:
        /*    case SKILL_HOLY_WARCRY: Already getting a save */
        Our_Bit = IMM_SONIC;
        break;

    case SPELL_EARTHQUAKE:
    case SPELL_VINE:
    case SPELL_GEYSER:
        break;

    default:
        return(dam);
        break;
    }

    // if immune, they take little or no damage
    if(IsImmune(ch, Our_Bit))
        return IMMUNE_DAMAGE(dam);

    // Physical damage
    if(IsPhysicalDamage(type)) {
        // double damage if susceptible
        if(IsSusc(ch, Our_Bit))
            dam *= 2;

        // half damage if resistant
        if(IsResist(ch, Our_Bit))
            dam /= 2;
    }

    // otherwise they get a save for half damage
    else if(saves_spell(ch, SAVING_SPELL, Our_Bit))
        dam /= 2;

    return dam;
}


int DamageOneItem(char_data *ch, int dam_type, obj_data *obj) {
    int num;

    num = DamagedByAttack(ch, obj, dam_type);
    if(num != 0) {
        print_ch(ch, "%s is %s.\n\r",OBJS(obj, ch),
                 ItemDamType[dam_type-1]);
        if(num == -1)		/* destroy object*/
            return(TRUE);
        else if(DamageItem(ch, obj, num))
            return(TRUE);
    }
    return(FALSE);

}


void MakeScrap(char_data *ch, obj_data *obj, int dam_type) {
    char buf[256];
    obj_data* t;

    if(GET_ITEM_TYPE(obj)==ITEM_CONTAINER) {
        if(!obj->contains.empty()) {
            act("The contents of $p spill out.",TRUE,ch,obj,0,TO_CHAR);
            act("The contents of $p spill out.",TRUE,ch,obj,0,TO_ROOM);

            OBJ_IN_GDLIST(obj2, obj->contains)
            if(DamageOneItem(ch, dam_type, obj2))
                MakeScrap(ch, obj2, dam_type);
            else {
                act("$p falls to the ground.",TRUE,ch,obj2,0,TO_CHAR);
                act("$p falls to the ground.",TRUE,ch,obj2,0,TO_ROOM);

                obj_from_obj(obj2);
                obj_to_room(obj2, ch->in_room);
            }
            END;
        }
    }

    act("$p falls to the ground in scraps.", TRUE, ch, obj, 0, TO_CHAR);
    act("$p falls to the ground in scraps.", TRUE, ch, obj, 0, TO_ROOM);

    if(obj->carried_by)
        obj_from_char(obj);
    else if(obj->equipped_by)
        obj = unequip_char(ch, obj->eq_pos);
    else if(obj->in_obj)
        obj_from_obj(obj);
    extract_obj(obj);

    if(!(t = make_object(OBJ_SCRAPS, VIRTUAL)))
        return;

    snprintf(buf, sizeof(buf), "%s scraps lie here.", OBJ_SHORT(obj));
    t->description = buf;

    obj_to_room(t, ch->in_room);
}

void DamageAllStuff(char_data *ch, int dam_type) {
    int j;
    obj_data* obj;

    /* this procedure takes all of the items in equipment and inventory
       and damages the ones that should be damaged */

    /* equipment */
    for (j = 1; j < MAX_WEAR; j++) {
        if((obj=FindObject(ch->equipment[j])) && obj->item_number>=0) {
            if(DamageOneItem(ch, dam_type, obj)) { /* TRUE == destroyed */
                if((obj = unequip_char(ch,j))!=NULL) {
                    MakeScrap(ch, obj, dam_type);
                    if (j==WEAR_ONHAND &&  (ch->equipment[LOADED]) &&
                            0 != (obj = unequip_char(ch,LOADED)))
                        if (DamageOneItem(ch, dam_type, obj))
                            MakeScrap(ch, obj, dam_type);
                        else {
                            act("$p falls to the ground.", TRUE, ch, obj,0, TO_CHAR);
                            act("$p falls to the ground.", TRUE, ch, obj,0, TO_ROOM);
                            obj_to_room(obj,ch->in_room);
                        }
                } else {
                    log("hmm, really wierd!");
                }
            }
        }
    }

    /* inventory */
    OBJ_IN_GDLIST(obj, ch->carrying)
    if(obj->item_number >= 0) {
        if(DamageOneItem(ch, dam_type, obj)) {
            MakeScrap(ch, obj, dam_type);
        }
    }
    END;
}

int DamageItem(char_data *ch, obj_data *o, int num) {
    /*  damage weapons or armor */
    if(ITEM_TYPE(o) == ITEM_ARMOR) {
        ch->armor += apply_ac(o);
        o->value[0] -= num;
        ch->armor -= apply_ac(o);

        if(o->value[0] < 0)
            return TRUE;
    } else if(ITEM_TYPE(o) == ITEM_WEAPON) {
        o->value[2] -= num;
        if(o->value[2] <= 0)
            return TRUE;
    }

    return FALSE;
}

int ItemSave(char_data* ch, obj_data *i, int dam_type) {
    int num, j, tries;

    if(IsImmune(ch, damage_immunities[dam_type]))
        return TRUE;

    if(IS_OBJ_STAT(i, ITEM_IMMUNE))
        return TRUE;

    if(IS_OBJ_STAT(i,ITEM_BRITTLE))
        return(FALSE);

    tries = 1;
    if(IsResist(ch, damage_immunities[dam_type]))
        tries++;

    if(IsSusc(ch, damage_immunities[dam_type]))
        tries--;

    while(tries-- > 0) {
        num = number(1,20);

        if(num <= 1)
            continue;
        if(num >= 20)
            return(TRUE);

        for(j=0; j<MAX_OBJ_AFFECT; j++) {
            if((i->affected[j].location == APPLY_SAVING_SPELL) ||
                    (i->affected[j].location == APPLY_SAVE_ALL)) {
                num -= i->affected[j].modifier;
            }
            if(i->affected[j].location != APPLY_NONE) {
                num += 1;
            }
            if(i->affected[j].location == APPLY_HITROLL) {
                num += i->affected[j].modifier;
            }
            if(i->affected[j].location == APPLY_HITNDAM) {
                num += i->affected[j].modifier;
            }
        }
        if(ITEM_TYPE(i) != ITEM_ARMOR)
            num += 1;

        if(num <= 1)
            continue;
        if(num >= 20)
            return(TRUE);

        if(num >= ItemSaveThrows[(int)GET_ITEM_TYPE(i)-1][dam_type-1])
            return(TRUE);
    }

    return FALSE;
}



int DamagedByAttack(char_data* ch, obj_data *i, int dam_type) {
    int num = 0;

    if((ITEM_TYPE(i) == ITEM_ARMOR) || (ITEM_TYPE(i) == ITEM_WEAPON)) {
        while (!ItemSave(ch, i, dam_type)) {
            num+=1;
            if(num > 75)
                return(num);  /* 10+ ac points = !destroyed */
        }
        return(num);
    } else {
        if(ItemSave(ch, i, dam_type)) {
            return(0);
        } else {
            return(-1);
        }
    }
}

int WeaponCheck(char_data *ch, char_data *v,
                int type, int dam, obj_data* wpn) {
    int Immunity, Resist, Suscept;

    Immunity = -1;
    Resist = -1;
    Suscept = -1;

    if(IS_SET(v->immune, IMM_NONMAG))
        Immunity = 0;
    if(IS_SET(v->immune, IMM_PLUS1))
        Immunity = 1;
    if(IS_SET(v->immune, IMM_PLUS2))
        Immunity = 2;
    if(IS_SET(v->immune, IMM_PLUS3))
        Immunity = 3;
    if(IS_SET(v->immune, IMM_PLUS4))
        Immunity = 4;

    if(IS_SET(v->resist, IMM_NONMAG))
        Resist=0;
    if(IS_SET(v->resist, IMM_PLUS1))
        Resist=1;
    if(IS_SET(v->resist, IMM_PLUS2))
        Resist=2;
    if(IS_SET(v->resist, IMM_PLUS3))
        Resist=3;
    if(IS_SET(v->resist, IMM_PLUS4))
        Resist=4;

    if(IS_SET(v->susc, IMM_NONMAG))
        Suscept=0;
    if(IS_SET(v->susc, IMM_PLUS1))
        Suscept=1;
    if(IS_SET(v->susc, IMM_PLUS2))
        Suscept=2;
    if(IS_SET(v->susc, IMM_PLUS3))
        Suscept=3;
    if(IS_SET(v->susc, IMM_PLUS4))
        Suscept=4;


    // no immunity, why bother
    if(Immunity < 0 && Resist < 0 && Suscept < 0)
        return dam;

    // spells do full damage
    if(!IsPhysicalDamage(type))
        return dam;

    // npcs get to pretend they have a magic weapon, they can hit
    // non-magic at level 10, and then they get a further +1 for each
    // 10 levels they advance
    int total = 0;
    if(IS_NPC(ch)) {
        total = GET_MAX_LEVEL(ch) / 10 ;
        if( total <= Suscept )
            dam = dam*2;
        if( total <= Resist )
            dam = dam/2;
        if( total > Immunity )
            return dam;
        return IMMUNE_DAMAGE(dam);
    }

    // no weapon, obviously it's not magic
    if(0 == wpn) {
        if(Resist > -1)
            dam=dam/2;
        if(Suscept > -1)
            dam=dam*2;
        if (Immunity > -1)
            dam=IMMUNE_DAMAGE(dam);
        return dam;
    }
    // if they are immune to non-magic, then the item must have
    // a MAGIC flag
    if(IS_SET(v->immune, IMM_NONMAG) &&
            !IS_SET(wpn->extra_flags, ITEM_MAGIC))
        return IMMUNE_DAMAGE(dam);

    // add up all the plusses to hit on the weapon
    for(int j = 0 ; j < MAX_OBJ_AFFECT ; j++)
        if((wpn->affected[j].location == APPLY_HITROLL) ||
                (wpn->affected[j].location == APPLY_HITNDAM))
            total += wpn->affected[j].modifier;

    // half damage against resists, double damage with susceptability
    // 9/26/2001
    if( total <= Resist )
        dam = dam/2;
    if( total <= Suscept )
        dam = dam*2;

    // immunity flag overrides resist or suscept
    // they get to do damage if the pluses are at least as much as the
    // immunity
    return (total > Immunity) ? dam : IMMUNE_DAMAGE(dam);
}


void DamageStuff(char_data *v, int type, int dam) {
    int threshold = 0;

    // no damage done, can't scrap
    if(dam <= 0)
        return;

    // type of damage determines minimum damage necessary to scrap
    switch(type) {
    case TYPE_SMITE:
        threshold = 5;
        break;

    case TYPE_BLUDGEON:
    case TYPE_CRUSH:
    case TYPE_CLEAVE:
        threshold = 10;
        break;

    case TYPE_SMASH:
        threshold = 15;
        break;

    case TYPE_BITE:
        threshold = 20;
        break;

    case TYPE_CLAW:
        threshold = 25;
        break;

    case TYPE_HIT:
        threshold = 30;
        break;

    case TYPE_SLASH:
        threshold = 40;
        break;

    case TYPE_STAB:
    case TYPE_WHIP:
    case TYPE_STING:
    case TYPE_PIERCE:
    case TYPE_RANGEWEAPON:
    case TYPE_SPEAR:
        return;

    default:
        // other weapons don't scrap
        if(IsPhysicalDamage(type))
            return;

        // spells have a chance of scrapping everything
        int dam_type = GetItemDamageType(type);
        if(dam_type && !IsImmune(v, damage_immunities[dam_type]))
            DamageAllStuff(v, dam_type);
        return;
    }

    // if not enough damage was done, nothing's hurt
    if(dam < threshold)
        return;

    // find an equipment slot neck through held
    int num = number(3,17);

    // attempt to damage the item, if it's broken, scrap it
    obj_data* obj = FindObject(v->equipment[num]);
    if(0 != obj &&
            DamageOneItem(v, BLOW_DAMAGE, obj) &&
            0 != (obj = unequip_char(v,num))) {
        MakeScrap(v, obj, BLOW_DAMAGE);
        if (num==WEAR_ONHAND && v->equipment[LOADED] &&
                0 != (obj = unequip_char(v,LOADED)))
            if (DamageOneItem(v, BLOW_DAMAGE, obj))
                MakeScrap(v, obj, BLOW_DAMAGE);
            else {
                act("$p falls to the ground.", TRUE, v, obj,0, TO_CHAR);
                act("$p falls to the ground.", TRUE, v, obj,0, TO_ROOM);
                obj_to_room(obj,v->in_room);
            }
    }
}



int GetItemDamageType(int type) {
    switch(type) {
    case SPELL_BURNING_HANDS:
    case SPELL_FIRE_WIND:
    case SPELL_FLAMESTRIKE:
    case SPELL_FIREBALL:
    case SPELL_LAVA_STORM:
    case SPELL_FIRE_BREATH:
        return(FIRE_DAMAGE);
        break;

    case SPELL_CALL_LIGHTNING:
    case SPELL_SHOCKING_GRASP:
    case SPELL_ELECTROCUTE:
    case SPELL_ELECTRIC_FIRE:
    case SPELL_CHAIN_ELECTROCUTION:
    case SPELL_LIGHTNING_BREATH:
        return(ELEC_DAMAGE);
        break;

    case SPELL_ACID_BLAST:
    case SPELL_ACID_RAIN:
    case SPELL_ACID_BREATH:
        return(ACID_DAMAGE);
    default:
        return(0);
        break;
    }

}

int SkipImmortals(char_data *v, char_data* ch, int amnt) {
    return (ch ? CanHurt(ch, v) : IS_IMMORTAL(v)) ? amnt : 0;
}


int WeaponSpell(char_data *c, char_data *v,
                int type, obj_data* w) {
    int j, num;

    if(!w)
        w = FindObject(c->equipment[WEAR_ONHAND]);

    if((c->in_room != v->in_room) ||
            (GET_POS(v) == POSITION_DEAD) ||
            !w ||
            check_nomagic(c, false))
        return FALSE;

    switch(type) {
    case TYPE_SMITE:
    case TYPE_STAB:
    case TYPE_WHIP:
    case TYPE_SLASH:
    case TYPE_SMASH:
    case TYPE_CLEAVE:
    case TYPE_CRUSH:
    case TYPE_BLUDGEON:
        //    case TYPE_CLAW:
        //    case TYPE_BITE:
        //    case TYPE_STING:
    case TYPE_PIERCE:
    case TYPE_RANGEWEAPON:
    case TYPE_SPEAR:
        //    case TYPE_HIT:
        break;

    default:
        return false;
    }


    for(j=0; j<MAX_OBJ_AFFECT ; j++) {
        if(w->affected[j].location == APPLY_WEAPON_SPELL) {
            spell_info* spell;

            num = w->affected[j].modifier;

            if(!(spell = spell_by_number(num))) {
                print_log("Illegal weapon spell: %d on %s",
                          num, OBJ_NAME(w));
                continue;
            }

            if(number(0, 100) < PercentWeaponSpell) {
                GAMEDATA	id = v->Ident();

                spell->cast(6, c, "", SPELL_TYPE_WAND, v);

                if(!FindChar(id))		// if they aren't around
                    return TRUE;		// they must be dead
            }
        }
    }

    return FALSE;
}

/* returns FALSE if the looker has seen the sneaker   */
/*         TRUE  if the sneaker has eluded the looker */
int sneak_test (char_data *looker, char_data *ch) {
    int i;

    if(!IS_AFFECTED(ch, AFF_SNEAK))
        return (FALSE);

    if(IS_AFFECTED(looker, AFF_GREAT_SIGHT))
        return (FALSE);

    if(!ch->skills)
        i = number (50, 90);
    else
        i = ch->skills[SKILL_SNEAK].learned;

    if(i < number(1,101))
        return (FALSE);

    return (TRUE);
}

char_data *FindVictim(char_data *ch, bool metaAgg) {
    char_data *vict;
    int total = -1;
    int fjump, cjump, mjump, tjump;
    room_data* rp;

    /* if we're already fighting somebody use them */
    if((vict = FindChar(ch->fighting)))
        return vict;

    /* if we aren't in a room, obviously no other victims */
    if(!(rp = real_roomp(ch->in_room)))
        return (NULL);

    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
        return NULL;

    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
        return NULL;

    /* if we aren't aggressive punt */
    if(IS_PC(ch) || !IS_SET(ch->mob_act, ACT_AGGRESSIVE) ||
            IS_AFFECTED(ch, AFF_CHARM))
        return (NULL);

    /* if we don't have special vision and rooms dark, punt */
    if(!IS_AFFECTED(ch, AFF_TRUE_SIGHT | AFF_GREAT_SIGHT | AFF_INFRAVISION)
            && is_dark(rp))
        return NULL;

    /* choose best target based on int and multipliers */
    if(ch->abilities.intel <= 3) {
        fjump=6;
        cjump=1;
        tjump=4;
        mjump=1;
    } else if(ch->abilities.intel <= 9) {
        fjump=5;
        cjump=2;
        tjump=3;
        mjump=2;
    } else if(ch->abilities.intel <= 12) {
        fjump=3;
        cjump=3;
        tjump=3;
        mjump=3;
    } else if(ch->abilities.intel <= 15) {
        fjump=2;
        cjump=4;
        tjump=2;
        mjump=4;
    } else {
        fjump=1;
        cjump=5;
        tjump=1;
        mjump=5;
    }

    // loop over everybody in the room and pick a likely suspect
    CHAR_IN_GDLIST(tmp_ch, rp->people) {
        // skip if it's ourselves or in our group
        if(tmp_ch == ch || in_group(ch, tmp_ch))
            continue;

        // skip immortals and those who can't be attacked
        if(IS_SET(tmp_ch->flags, PLR_NOHASSLE) ||
                IS_SET(tmp_ch->mob_act, ACT_IMMORTAL) ||
                IS_SET(tmp_ch->mob_act, ACT_LIQUID))
            continue;

        // skip those we can't see
        if(!CAN_SEE(ch, tmp_ch))
            continue;

        // meta agg won't attack only the same race
        if(metaAgg) {
            // skip those of the same race
            if(SameRace(ch, tmp_ch))
                continue;
        }
        // non-meta agg just skips those that aren't pc's or polied
        else if(IS_NPC(tmp_ch))
            continue;

        // skip anybody sneaking
        if(sneak_test(ch, tmp_ch))
            continue;

        // undead won't attack vamps
        if(IsVampire(tmp_ch) && IsUndead(ch))
            continue;

        /* beat on the annoying guy first */
        if(IS_SET(tmp_ch->mob_act, ACT_ANNOYING))
            return (tmp_ch);

        // if they're masq'ed and we aren't undead ignore them
        if(IS_AFFECTED(tmp_ch, AFF_MASQUERADE) && !IsUndead(ch))
            continue;

        /* priority to those with agg set AND READY */
        if(IS_SET(tmp_ch->flags, PLR_AGGR) &&
                GET_POS(tmp_ch) >= POSITION_STANDING)
            return tmp_ch;

        /* pick the easy fight */
        if(IS_SET(ch->mob_act, ACT_WIMPY) && !AWAKE(tmp_ch))
            return tmp_ch;

        // set up vals for our victim to compare to others in the
        // room, note that this really stacks the deck against
        // multi's, they're much more likely to be attacked than a
        // single-classed character
        int tmp_total = 0;
        if(HasClass(tmp_ch, CLASS_WARRIOR))
            tmp_total += fjump;
        if(HasClass(tmp_ch, CLASS_PALADIN))
            tmp_total += fjump;
        if(HasClass(tmp_ch, CLASS_RANGER))
            tmp_total += fjump;
        if(HasClass(tmp_ch, CLASS_BARD))
            tmp_total += fjump;
        if(HasClass(tmp_ch, CLASS_CLERIC))
            tmp_total += cjump;
        if(HasClass(tmp_ch,CLASS_MAGIC_USER))
            tmp_total += mjump;
        if(HasClass(tmp_ch,CLASS_PSI))
            tmp_total += mjump;
        if(HasClass(tmp_ch,CLASS_SHIFTER))
            tmp_total += mjump;
        if(HasClass(tmp_ch,CLASS_DRUID))
            tmp_total += mjump;
        if(HasClass(tmp_ch, CLASS_THIEF))
            tmp_total += tjump;

        /* do we have a better candidate? */
        if(tmp_total > total) {
            total = tmp_total;
            vict = tmp_ch;
        }
    }
    END;

    return IS_SET(ch->mob_act, ACT_WIMPY) ? 0 : vict;
}

char_data *FindAnAttacker(char_data *ch) {
    char_data *vict=NULL;
    int ftot, ttot, ctot, mtot;
    int total=0, tmp_total;
    int fjump, cjump, mjump, tjump=0;

    if(ch->in_room<0)
        return (NULL);

    /* if we're already fighting somebody use them */
    if((vict = FindChar(ch->fighting)))
        return vict;

    /* choose best target based on int and multipliers */
    if(ch->abilities.intel <= 3) {
        fjump=6;
        cjump=1;
        tjump=4;
        mjump=1;
    } else if(ch->abilities.intel <= 9) {
        fjump=5;
        cjump=2;
        tjump=3;
        mjump=2;
    } else if(ch->abilities.intel <= 12) {
        fjump=3;
        cjump=3;
        tjump=3;
        mjump=3;
    } else if(ch->abilities.intel <= 15) {
        fjump=2;
        cjump=4;
        tjump=2;
        mjump=4;
    } else {
        fjump=1;
        cjump=5;
        tjump=1;
        mjump=5;
    }

    /* loop through those in the room */
    CHAR_IN_GDLIST(tmp_ch, real_roomp(ch->in_room)->people)
    if(tmp_ch->fighting==ch->Ident() && tmp_ch!=ch) {

        /* priority to those with aggressive set */
        if(IS_SET(tmp_ch->flags, PLR_AGGR))
            return(tmp_ch);

        ftot=ttot=ctot=mtot=0;

        /* set up vals for our victim to compare to others in the room */
        vict=tmp_ch;
        if(HasClass(tmp_ch, CLASS_WARRIOR) ||
                HasClass(tmp_ch, CLASS_PALADIN))
            ftot=2;
        else if(HasClass(tmp_ch, CLASS_RANGER) ||
                HasClass(tmp_ch, CLASS_BARD))
            ftot=1;

        if(HasClass(tmp_ch, CLASS_CLERIC))
            ctot=1;

        if(HasClass(tmp_ch,CLASS_MAGIC_USER) ||
                HasClass(tmp_ch,CLASS_PSI))
            mtot=2;
        else if(HasClass(tmp_ch,CLASS_SHIFTER) ||
                HasClass(tmp_ch,CLASS_DRUID))
            mtot=1;

        if(HasClass(tmp_ch, CLASS_THIEF))
            ttot=1;

        tmp_total=(fjump*ftot)+(cjump*ctot)+(tjump*ttot)+(mjump*mtot);

        /* do we have a better candidate? */
        if( tmp_total>=total) {
            total=tmp_total;
            vict=tmp_ch;
        }
    }
    END;

    return(vict);
}

void player_attack(char_data* ch, char_data* vict, char_data* bad_guy) {
    room_data* rp = real_roomp(ch->in_room);
    
    if (rp && IS_SET(rp->room_flags, CIVILIZED) && (IS_PC(vict)||IS_PC(ch))) {
        char_data* master;
        char_data* real_bad_guy=bad_guy;
        if (!ch->p_bads.empty()&&vict->p_bads.empty())
            real_bad_guy=ch;
        else if (ch->p_bads.empty()&&!vict->p_bads.empty())
            real_bad_guy=vict;
        else if (!ch->p_bads.empty()&&!vict->p_bads.empty())
            return;
        if (IS_PC(real_bad_guy)&&!IS_AFFECTED(real_bad_guy, AFF_CHARM))
            real_bad_guy=real_bad_guy;
        else if((master = FindChar(real_bad_guy->master)) && IS_PC(master))
            real_bad_guy=master;
        else
            return;
        if (!IS_PC(vict)&& real_bad_guy==ch)
            return;
        if (!IS_PC(ch)&& real_bad_guy==vict)
            return;
        new attack_data(ch->Ident(), vict->Ident(), real_bad_guy->Ident(), real_bad_guy->GetName());
    }
}

