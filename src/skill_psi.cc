/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/11/09 06:58:21 $
*  $Revision: 1.65 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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
#include "handler.h"
#include "magicutils.h"
#include "util_str.h"
#include "find.h"
#include "db.h"
#include "spelltab.h"
#include "vnum.h"
#include "act.h"
#include "constants.h"
#include "util_mem.h"
#include "spec.h"
#include "multiclass.h"
#include "util_num.h"
#include "periodic.h"

int PsiDamageSave(char_data* att, char_data* vict, int damage) {
    if(IsImmune(vict, IMM_PSIONIC))
        damage = IMMUNE_DAMAGE(damage);

    if(IsResist(vict, IMM_PSIONIC))
        damage /= 2;

    if(IsSusc(vict, IMM_PSIONIC))
        damage *= 2;

    int save = GET_INT(vict) + GET_WIS(vict) + GET_MAX_LEVEL(vict);

    save -= GET_INT(att) + GET_WIS(att) + GET_MAX_LEVEL(att);

    save = min(95, max(save, 5));

    if(number(1, 101) < save)
        damage /= 2;

    return damage;
}

/*** psionist skills ***/

void do_hypnosis (COMMAND_ARGS) {
    char_data *victim;

    if (!can_do(ch, SKILL_HYPNOSIS, false))
        return;

    if (!(victim=set_target(ch, argument, SKILL_HYPNOSIS)))
        return;

    if (circle_follow(victim, ch)) {
        send_to_char("Sorry, following in circles cannot be allowed.\n\r", ch);
        return;
    }

    if(victim == ch) {
        send_to_char("Self-hypnosis only works in the movies.\n\r", ch);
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

    charge_mana(ch, SKILL_HYPNOSIS, true);

    if(NewSkillSave(ch, victim, SKILL_HYPNOSIS, 0, IMM_CHARM | IMM_PSIONIC)) {
        if(!NewSkillSave(victim, ch, 0, 0, 0)) {
            act ("$n fails to hypnotize a now angry $N!",
                 true,ch,0,victim,TO_ROOM);
            act ("You are angered by $n's attempt to hypnotize you!",
                 true,ch,0,victim,TO_VICT);
            act ("You fail to hypnotize a now angry $N!",
                 true,ch,0,victim,TO_CHAR);
            AddHated(victim, ch);
            if (!victim->fighting)
                StartFight(ch, victim, 0, true);
        } else {
            act("You fail to hypnotize $N.",false,ch,0,victim,TO_CHAR);
            act("$n attempts to hypnotize you.",true,ch,0,victim,TO_VICT);
            act("$n fails to hypnotize $N.",true,ch,0,victim,TO_ROOM);
        }
        LearnFromMistake(ch, SKILL_HYPNOSIS, 0);
    } else {
        act ("$n hypnotizes $N.",true,ch,0,victim,TO_ROOM);
        act ("You are hypnotized by $n.",true,ch,0,victim,TO_VICT);
        act ("You hypnotize $N.",true,ch,0,victim,TO_CHAR);

        MakeCharmed(ch, victim, GET_MAX_LEVEL(ch), SKILL_HYPNOSIS, 0, false);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}


void do_meditation (COMMAND_ARGS) {
    if (!can_do(ch, SKILL_MEDITATE, false))
        return;

    if(GET_COND(ch, THIRST) == 0 ||
            IsStarved(ch) || IsParched(ch) ||
            ch->conditions[DRUNK] > 7) {
        send_to_char(
            "You cannot meditate while your body needs sustenance.\n\r",ch);
    } else if(IS_AFFECTED(ch,AFF_MEDITATE)) {
        send_to_char(
            "You are already in a meditative state of mind.\n\r", ch);
    } else if( GET_SKILL(ch, SKILL_MEDITATE) < dice (1,101) ) {
        send_to_char("You can't clear your mind at this time.\n\r",ch);
        LearnFromMistake(ch, SKILL_MEDITATE, 0);
    } else {
        ch->position=POSITION_RESTING;/* is meditating */

        send_to_char(
            "You sit down and start resting and clear your mind of all thoughts.\n\r",ch);
        act("$n sits down and starts chanting relaxing mantras.",
            true,ch,0,0,TO_ROOM);

        MakeAffect(ch, ch, SPELL_TYPE_SCROLL, SKILL_MEDITATE, 2, 0,
                   APPLY_NONE, 0, AFF_MEDITATE, APPLY_LAST);
        update_regens(ch, updateAll);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_scry (COMMAND_ARGS) {
    char target_name[MAX_INPUT_LENGTH];
    char_data *target;
    int location,old_location;
    room_data *rp;

    if (!can_do(ch, SKILL_SCRY, false))
        return;

    only_argument(argument,target_name);
    if ( !(target=get_char_vis_world(ch,target_name,NULL)) ) {
        send_to_char ("You can't sense that person anywhere.\n\r",ch);
        return;
    }

    if(ch == target) {
        send_to_char("Why don't you just look around?\n\r", ch);
        return;
    }

    old_location = ch->in_room;
    location = target->in_room;
    rp = real_roomp(location);

    if (IS_IMMORTAL(target) || !rp) {
        send_to_char("Your mind is not strong enough.\n\r", ch);
        return;
    }

    if (dice(1,101) > GET_SKILL(ch, SKILL_SCRY)) {
        send_to_char("You cannot open a window at this time.\n\r", ch);
        charge_mana(ch, SKILL_SCRY, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_SCRY, 0);
    } else {
        charge_mana(ch, SKILL_SCRY, true);
        send_to_char("You close your eyes and envision your target...\n\r",ch);
        look_room(ch, rp);
    }
    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_thought_fortress (COMMAND_ARGS) {
    int leech=10;
    long apply=APPLY_RESIST;
    char_data *target;

    if (!can_do(ch, SKILL_THOUGHT_FORTRESS, false))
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
        apply = APPLY_IMMUNE;
    }

    act("$n concentrates intensely for a moment...",true,ch,0,target,TO_NOTVICT);
    if(!(ch == target))
        act("$n concentrates intensely for a moment...",true,ch,0,target,TO_VICT);
    send_to_char("You concentrate intensely for a moment and begin focusing your psionic energy.\n\r",ch);

    if(number(1,101) > GET_SKILL(ch, SKILL_THOUGHT_FORTRESS)) {
        act("Your psionic energy is lost and your defenses disipate",true,ch,0,target,TO_CHAR);
        act("$n suddenly exhales and gets a look of frustration on $s face.",true,ch,0,target,TO_ROOM);
        LearnFromMistake(ch, SKILL_THOUGHT_FORTRESS, 0);
        charge_mana(ch, SKILL_THOUGHT_FORTRESS, false);
    } else {
        charge_mana(ch, SKILL_THOUGHT_FORTRESS, true);
        MakeAffect(ch, target, SPELL_TYPE_SPELL, SKILL_THOUGHT_FORTRESS,
                   3, leech, apply, IMM_PSIONIC, 0, APPLY_LAST);

        if(ch==target) {
            if(leech == 30)
                send_to_char("You reinforce your thought fortress and redouble your psionic defenses!\n\r",ch);
            else
                send_to_char("You focus your energies and are protected by a powerful thought fortress!\n\r",ch);
            act("You hear a great whoosh as $n gestures in a circle about $s head!",false,ch,0,target,TO_ROOM);
        } else {
            if (leech == 40)
                act("You focus your energies and reinforce $N's psychic defenses!",true,ch,0,target,TO_CHAR);
            else
                act("You focus your energies and protect $N with a powerful thought fortress!",true,ch,0,target,TO_CHAR);
            act("You hear a great whoosh as $n erects a psionic defense!",true,ch,0,target,TO_NOTVICT);
            act("$n shifts $s gaze to you...",true,ch,0,target,TO_VICT);
            act("$n shifts $s gaze to $N...",true,ch,0,target,TO_NOTVICT);
            act("Your mind is suddenly wracked with a searing pain as $n makes a strange circular motion with $s hands...",false,ch,0,target,TO_VICT);
            act("As $n makes a circular motion with $s hands, $N grabs $S head and winces.",true,ch,0,target,TO_NOTVICT);
            act("The pain dissipates and your thoughts become clear and ordered.",true,ch,0,target,TO_VICT);
        }
    }

    if(!IS_IMMORTAL(ch))
        WAIT_STATE(ch, 2 *PULSE_VIOLENCE);
}

void do_adrenalize (COMMAND_ARGS) {
    char_data *target;

    if (!can_do(ch, SKILL_ADRENALIZE, false))
        return;

    if (!(target=set_target(ch, argument, SKILL_ADRENALIZE)))
        return;

    if(affected_by_spell(target, SKILL_ADRENALIZE)) {
        if (ch==target)
            send_to_char("You are already adrenalized.\n\r", ch);
        else
            act("$N is already adrenalized.",true,ch,0,target,TO_CHAR);
        return;
    }

    if (GET_SKILL(ch, SKILL_ADRENALIZE) < dice (1,101)) {
        act("You try to adrenalize but fail.",false,ch,0,0,TO_CHAR);
        act("$n gets an intense look on their face for a moment and then exhales in frustration.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_ADRENALIZE, false);
        LearnFromMistake(ch, SKILL_ADRENALIZE, 0);
    } else {
        charge_mana(ch, SKILL_ADRENALIZE, true);

        MakeAffect(ch, target, SPELL_TYPE_SPELL, SKILL_ADRENALIZE, 0, 4,
                   APPLY_HITNDAM, GET_MAX_LEVEL(ch)/10, 0, APPLY_LAST);

        if (ch==target) {
            act ("You adrenalize yourself!",true,ch,0,target,TO_CHAR);
            act ("$n concentrates and gets a wild look in $s eyes!",true,ch,0,target,TO_ROOM);
        } else {
            act ("You adrenalize $N!",true,ch,0,target,TO_CHAR);
            act ("$n concentrates and looks at $N...",true,ch,0,target,TO_NOTVICT);
            act ("$N suddenly gets a wild look in $S eyes!",true,ch,0,target,TO_NOTVICT);
            act ("$n adrenalizes you!",true,ch,0,target,TO_VICT);
        }
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_levitate (COMMAND_ARGS) {
    char_data *target;

    if (!can_do(ch, SKILL_LEVITATE, false))
        return;

    if (!(target=set_target(ch, argument, SKILL_LEVITATE)))
        return;

    if (IS_AFFECTED(target, AFF_FLYING)) {
        if (ch==target)
            send_to_char ("You are already levitating.\n\r",ch);
        else
            act("$N is already levitating.",false,ch,0,target,TO_CHAR);
        return;
    }

    if (GET_SKILL(ch, SKILL_LEVITATE)<number(1,101)) {
        send_to_char ("You try to levitate but fail.\n\r",ch);
        act("$n attempts to levitate but fails.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_LEVITATE, false);
    } else {
        charge_mana(ch, SKILL_LEVITATE, true);
        send_to_char("You concentrate intensely for a moment...\n\r", ch);
        act("$n concentrates intensely for a moment...",true,ch,0,0,TO_ROOM);
        send_to_char("You slowly levitate above the ground.\n\r", target);
        act("$n slowly rises above the ground.",true,target,0,0,TO_ROOM);
        MakeAffect(ch, target, SPELL_TYPE_SPELL, SKILL_LEVITATE, 0, 1,
                   APPLY_NONE, 0, AFF_FLYING, APPLY_LAST);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_invisibility (COMMAND_ARGS) {
    if (!can_do(ch, SKILL_INVIS, false))
        return;

    if (IS_AFFECTED(ch, AFF_INVISIBLE)) {
        send_to_char ("You're already invisible.\n\r",ch);
        return;
    }

    if (GET_SKILL(ch, SKILL_INVIS)<number(1,101)) {
        send_to_char ("You try to vanish but only fade for a moment.\n\r",ch);
        act("$n attempts to vanish, but only fades for a moment.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_INVIS, false);
    } else {
        charge_mana(ch, SKILL_INVIS, true);
        act ("$n suddenly vanishes from sight!",true,ch,0,0,TO_ROOM);
        send_to_char ("You fade from everyone's sight.\n\r",ch);
        MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_INVIS, 0, 1,
                   APPLY_NONE, 0, AFF_INVISIBLE, APPLY_LAST);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_canibalize (COMMAND_ARGS) {
    int hit_points,mana_points;
    const char* next = argument;

    if (!can_do(ch, SKILL_CANIBALIZE, false))
        return;

    if((hit_points = strtol(argument, (char**) &next, 10)) <= 0) {
        if(next == argument)
            send_to_char("How many hitpoints do you want to take?\n\r", ch);
        else
            send_to_char("nice try bozo\n\r", ch);
        return;
    }

    if (GET_HIT(ch) < (hit_points+5)) {
        send_to_char("You aren't that healthy!\n\r", ch);
        return;
    }

    mana_points = hit_points / 2;
    if(HowManyClasses(ch) > 1)
        mana_points = mana_points * 2 / 3;

    if((GET_MANA(ch)+mana_points) > (GET_MAX_MANA(ch))) {
        send_to_char("Your mind cannot handle that much extra energy.\n\r",
                     ch);
        return;
    }

    use_hp(ch, hit_points);

    if (GET_SKILL(ch, SKILL_CANIBALIZE) < dice(1,101)) {
        send_to_char(
            "You try to canibalize your stamina but are unable to harness it.\n\r", ch);
        LearnFromMistake(ch, SKILL_CANIBALIZE, 0);
    } else {
        send_to_char(
            "You successfully convert your stamina to Mental power.\n\r", ch);
        use_mana(ch, -mana_points);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_illusionary_shroud(COMMAND_ARGS) {
    if (!can_do(ch, SKILL_ILLUSIONARY_SHROUD, false))
        return;

    if (IS_AFFECTED(ch, AFF_ILLUSION)) {
        send_to_char ("You are already enveloped in an illusionary shroud.\n\r",ch);
        return;
    }

    charge_mana(ch, SKILL_ILLUSIONARY_SHROUD, false);

    if (GET_SKILL(ch, SKILL_ILLUSIONARY_SHROUD) < number(1,101)) {
        send_to_char ("You blink in and out of reality for a moment but it does not last.\n\r",ch);
        act("$n seems to blink in and out of reality for a moment.",true,ch,0,0,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_ILLUSIONARY_SHROUD, 0);
    } else {
        send_to_char ("You begin blinking in and out of reality!\n\r",ch);
        act ("$n suddenly begins blinking in and out of reality!",true,ch,0,0,TO_ROOM);
        MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_ILLUSIONARY_SHROUD, 5, 10,
                   APPLY_NONE, 0, AFF_ILLUSION, APPLY_LAST);
    }
    WAIT_STATE (ch,PULSE_VIOLENCE*2);
}

void do_phantasmal_killer (COMMAND_ARGS) {
    char_data *killer;

    if(!can_do(ch,SKILL_PHANTASMAL, false))
        return;

    if(!CountFollowers(ch, NULL))
        return;

    if (GET_SKILL(ch, SKILL_PHANTASMAL)<dice(1,101)) {
        send_to_char ("You attempt to summon a ghost but you fail.\n\r",ch);
        charge_mana(ch, SKILL_PHANTASMAL, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_PHANTASMAL, 0);
    } else {
        charge_mana(ch, SKILL_PHANTASMAL, true);
        if(!(killer=make_mobile(MOB_KILLER, VIRTUAL))) {
            log ("screwup in phantasmal killer.");
            send_to_char("This skill is experiencing technical difficulty.\n\r",ch);
            return;
        }

        char_to_room (killer,ch->in_room);

        act ("You've summoned $N from the spirit world!\n\r",false,ch,0,killer,TO_CHAR);
        act ("$n summons $N from the spirit world!",true,ch,0,killer,TO_ROOM);

        MakeCharmed(ch, killer, GET_MAX_LEVEL(ch), SKILL_PHANTASMAL, -4, true);

        killer->hitroll =
            killer->damroll = (GET_MAX_LEVEL(ch) + 4) / 5;
        killer->damnodice =
            killer->damsizedice = min(10, (GET_MAX_LEVEL(ch) + 9) / 10);
        killer->mult_att = min((GET_MAX_LEVEL(ch) + 9) / 10, 6);
        killer->exp = 0;
        SET_LEVEL(killer,WARRIOR_LEVEL_IND, GET_MAX_LEVEL(ch));
        SetRacialAttribs(killer);
        // they ain't got no mana so they can't be drained
        killer->max_mana -= GET_MAX_MANA(killer);
        killer->mana = GET_MAX_MANA(killer);
    }
    WAIT_STATE (ch,PULSE_VIOLENCE*2);
}

void do_drain_mana(COMMAND_ARGS) {
    int dam, mana_before, mana_diff;
    char_data *target;

    if (!can_do(ch, SKILL_DRAIN_MANA, false))
        return;

    if (!(target=set_target(ch, argument, SKILL_DRAIN_MANA)))
        return;

    if(!StartFight(ch, target, 1, false))
        return;

    dam = PsiDamageSave(ch, target, dice(GET_MAX_LEVEL(ch), 2));

    mana_before=GET_MANA(target);
    use_mana(target, dam);
    mana_diff=mana_before-GET_MANA(target);

    act("$n suddenly stares at you with an insane look!",true,ch,0,target,TO_VICT);
    act("$n suddenly stares at $N with an insane look in their eyes!",true,ch,0,target,TO_ROOM);

    if (!mana_diff) {
        act("You try to drain mana from $N but utterly fail!",false,ch,0,target,TO_CHAR);
        LearnFromMistake(ch, SKILL_DRAIN_MANA, 0);
    } else {
        act("You drain precious mana from $N!",false,ch,0,target,TO_CHAR);
        act("You scream in pain as $n drains raw mana from you!",true,ch,0,target,TO_VICT);
        do_action(target,"", cmdScream);
        use_mana(ch, -mana_diff / 2);
    }

    WAIT_STATE(ch, 4);
}

void do_great_sight(COMMAND_ARGS) {
    if (!can_do(ch, SKILL_GREAT_SIGHT, false))
        return;

    if (IS_AFFECTED(ch, AFF_GREAT_SIGHT)) {
        send_to_char ("You have already achieved great sight.\n\r",ch);
        return;
    }

    if (GET_SKILL(ch, SKILL_GREAT_SIGHT) < dice (1,101)) {
        act("You try to achieve great sight but fail.",false,ch,0,0,TO_CHAR);
        act("$n's eyes flare brightly for a moment but then fade.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_GREAT_SIGHT, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_GREAT_SIGHT, 0);
    } else {
        charge_mana(ch, SKILL_GREAT_SIGHT, true);
        act("Your eyes flare brightly as you achieve great sight.",false,ch,0,0,TO_CHAR);
        act("$n's eyes flare brightly for a moment!",true,ch,0,0,TO_ROOM);
        MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_GREAT_SIGHT,
                   GET_MAX_LEVEL(ch)/2, 5,
                   APPLY_NONE, 0, AFF_GREAT_SIGHT, APPLY_LAST);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_spell_shield (COMMAND_ARGS) {
    if (!can_do(ch, SKILL_SPELL_SHIELD, false))
        return;

    if (affected_by_spell(ch,SKILL_SPELL_SHIELD)) {
        send_to_char ("You already have spell shield in operation.\n\r",ch);
        return;
    }

    if (GET_SKILL(ch, SKILL_SPELL_SHIELD) < dice(1,101)) {
        send_to_char ("You failed to errect a spell barrier!\n\r",ch);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_SPELL_SHIELD, 0);
        charge_mana(ch, SKILL_SPELL_SHIELD, false);
    } else {
        charge_mana(ch, SKILL_SPELL_SHIELD, true);
        send_to_char ("You erect a transparent anti-magic sphere about your person.\n\r",ch);
        act ("$n is suddenly surrounded by a transparent globe of mental force!",true,ch,0,0,TO_ROOM);

        MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_SPELL_SHIELD, 0, 5,
                   APPLY_RESIST,
                   IMM_FIRE | IMM_ELEC | IMM_DRAIN | IMM_SLEEP | IMM_HOLD |
                   IMM_COLD | IMM_ACID | IMM_ENERGY,
                   0,
                   APPLY_LAST);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

class gate_event : public event_t {
public:
    gate_event(char_data* gate1, char_data* gate2)
            : event_t("gate:") {
        m_gate1 = gate1->Ident();
        m_gate2 = gate2->Ident();
    }

    void process(int now) {
        extern void		destroy_gate(char_data*);
        char_data*	ch;

        if((ch = FindChar(m_gate1)) != NULL)
            destroy_gate(ch);
        else if((ch = FindChar(m_gate2)) != NULL)
            destroy_gate(ch);

        delete this;
    }

private:
    GAMEDATA		m_gate1, m_gate2;
};

void do_gateway(COMMAND_ARGS) {
    char tar_name[MAX_INPUT_LENGTH];
    char_data *target, *gate1, *gate2 = 0;
    int skill;
    gate_event*	event;


    if (cmd==cmdLgate)
        skill=SKILL_LESSER_GATE;
    else
        skill=SKILL_GREATER_GATE;

    if (!can_do(ch, skill, false))
        return;

    only_argument(argument,tar_name);
    if (!(target=get_char_vis_world(ch,tar_name,NULL))) {
        send_to_char ("You cannot open a gateway to someone that does not exist.\n\r",ch);
        return;
    }

    if (ch->in_room == target->in_room) {
        act("That would be a waste of energy, $N is right here.",false,ch,0,target,TO_CHAR);
        return;
    }

    if(!travel_check(ch, target)) {
        send_to_char("An unseen force prevents you from opening a gateway.\n\r", ch);
        charge_mana(ch, skill, false);
        return;
    }

    act("$n raises their arms skyward and begins concentrating intensely!",true,ch,0,0,TO_ROOM);
    act("You raise your arms skyward and begin concentrating intensely!",true,ch,0,0,TO_CHAR);

    if (number(1,101) > GET_SKILL(ch, skill)) {
        act("You fail to harness the astral!",false,ch,0,0,TO_CHAR);
        act("$n throws their arms down in exasperation..",true,ch,0,0,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, skill, 0);
        charge_mana(ch, skill, false);
        return;
    }

    if(!(gate1=make_mobile(GATE_MOB, VIRTUAL)) || !(gate2=make_mobile(GATE_MOB, VIRTUAL))) {
        log("screwup in gateway.");
        send_to_char("Gateways are currently experiencing technical difficulty.\n\r", ch);
        return;
    }

    charge_mana(ch, skill, true);

    ProcInList(gate1->specials, (void*) gate_proc)->extra = skill;
    ProcInList(gate2->specials, (void*) gate_proc)->extra = skill;

    gate1->other_gate = gate2->Ident();
    gate2->other_gate = gate1->Ident();

    event = new gate_event(gate1, gate2);
    event->queue(next_pulse(skill == SKILL_LESSER_GATE ? 100 : 200), true);

    char_to_room(gate1, ch->in_room);
    char_to_room(gate2, target->in_room);

    act("Your entire body begins to shake!",
        false,ch,0,0,TO_CHAR);
    act("$n's entire body suddenly begins to shake!",
        true,ch,0,0,TO_ROOM);
    act("In a blinding flash of light a dimensional gateway appears!",
        false,gate1,0,0,TO_ROOM);
    act("In a blinding flash of light a dimensional gateway appears!",
        false,gate2,0,0,TO_ROOM);

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_psi_attack (COMMAND_ARGS) {
    char_data *victim;
    int dam, skill;

    switch (cmd) {
    case cmdBlast:
        skill=SKILL_PSIONIC_BLAST;
        dam=dice(GET_MAX_LEVEL(ch),9);
        break;
    case cmdCombust:
        skill=SKILL_COMBUSTION;
        dam=dice(GET_MAX_LEVEL(ch),7);
        break;
    case cmdThought:
        skill=SKILL_THOUGHT_THROW;
        dam=dice(GET_MAX_LEVEL(ch),5);
        break;
    case cmdConstrict:
        skill=SKILL_CONSTRICT;
        dam=dice(GET_MAX_LEVEL(ch),3);
        break;
    default:
        return;
    }

    if (!can_do(ch, skill, false))
        return;

    if (!(victim=set_target(ch, argument, skill)))
        return;

    if(!StartFight(ch, victim, 1, false))
        return;

    act("You stare at $N intensely for a moment...",true,ch,0,victim,TO_CHAR);
    act("$n stares at you intensely for a moment...",true,ch,0,victim,TO_VICT);
    act("$n stares intensely at $N for a moment...",true,ch,0,victim,TO_ROOM);

    charge_mana(ch, skill, true);
    if (number(1,101) > GET_SKILL(ch, skill)) {
        LearnFromMistake(ch, skill, 0);
        dam=0;
    }

    WAIT_STATE(ch, 4);

    dam = PsiDamageSave(ch, victim, dam);

    if (!damage(ch, victim, dam, skill, NULL) && dam) {
        if (skill==SKILL_THOUGHT_THROW && number(1, 101) < ((GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(victim))/2 + 10) && !IS_IMMORTAL(victim) ) {
            send_to_char("You land in a heap on the ground!\n\r", victim);
            act("Your mental attack flings $N to the ground!\n\r",true,ch,0,victim,TO_CHAR);
            act("$n lands in a crumpled heap on the ground!\n\r",true,victim,0,ch,TO_ROOM);
            SET_POS(victim, POSITION_SITTING);
        }


        if (skill==SKILL_PSIONIC_BLAST &&
                number(1, 101) <
                ((GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(victim))/3 + (GET_INT(ch) - GET_INT(victim)) + 15) && !IS_IMMORTAL(victim)) {
            act("$N locks eyes with you for a moment..",true,ch,0,victim,TO_CHAR);
            act("$N locks eyes with $n for a moment...",true,ch,0,victim,TO_ROOM);
            if(IsImmune(victim, IMM_PSIONIC))
                do_action(victim,"", cmdLaugh);
            else if(IsResist(victim, IMM_PSIONIC) && number(1,2) == 1) {
                act("You smash through $N's feeble psionic barrier and crush $N sanity!",true,ch,0,victim,TO_CHAR);
                if(IsHumanoid(victim))
                    act("$N suddenly grabs $S head in pain!",true,ch,0,victim,TO_ROOM);
                else
                    act("$N suddenly crumples to the ground, $S body convulsing",true,ch,0,victim,TO_ROOM);
                stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, 0, IMM_PSIONIC);
            } else if(IsResist(victim, IMM_PSIONIC)) {
                act("$N grunts as $S deflects your attack.",true,ch,0,victim,TO_CHAR);
                if(IsHumanoid(victim))
                    act("$N grunts for a moment and then wipes some sweat from $S brow",true,ch,0,victim,TO_ROOM);
                else
                    act("$N shivers for a moment...",true,ch,0,victim,TO_ROOM);
            } else if(IsSusc(victim, IMM_PSIONIC)) {
                do_action(victim,"", cmdScream);
                stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, 0, IMM_PSIONIC);
            } else {
                do_action(victim,"", cmdGrimace);
                stun_opponent(ch, victim, SKILL_PSIONIC_BLAST, 0, IMM_PSIONIC);
            }
        }
    }
}

void do_brainstorm (COMMAND_ARGS) {
    room_data* rp;

    int dam;

    if (!can_do(ch, SKILL_BRAINSTORM, false))
        return;

    charge_mana(ch, SKILL_BRAINSTORM, true);

    if (number(1,101)>GET_SKILL(ch, SKILL_BRAINSTORM)) {
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_BRAINSTORM, 0);
        dam=0;
    } else
        dam=dice(GET_MAX_LEVEL(ch), 9);

    act("You close your eyes and muster a blast of enormous psychic energy...",
        true,ch,0,0,TO_CHAR);
    act("$n closes $s eyes and suddenly flings $s hands outward!!",
        true,ch,0,0,TO_ROOM);

    rp = real_roomp(ch->in_room);
    CHAR_IN_GDLIST(vict, rp->people) {
        if(ch!=vict && !in_group(ch,vict)) {
            if(!CanHurt(ch, vict))
                send_to_char( "Some puny mortal tries to hurt you.\n\r", vict);
            else if( IS_SET( vict->mob_act, ACT_LIQUID ) )
                send_to_char( "You twitch uncontrollably, but escape harm.\n\r", vict );
            else
                damage(ch, vict, PsiDamageSave(ch, vict, dam),
                       SKILL_BRAINSTORM, NULL);
        }
    } END;

    act("Your head reels as intense pain shoots through your mind!",
        false,ch,0,0,ACT_TO_ZONE);

    WAIT_STATE(ch, 12);
}

