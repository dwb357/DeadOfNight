/*
 * Copyright 1998-2002 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 16:38:40 $
*  $Revision: 1.78 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include <cctype>

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "util_str.h"
#include "handler.h"
#include "comm.h"
#include "utils.h"
#include "skills.h"
#include "utility.h"
#include "util_num.h"
#include "act.h"
#include "db.h"
#include "magicutils.h"
#include "fight.h"
#include "find.h"
#include "newsaves.h"
#include "spell_util.h"
#include "periodic.h"
#include "vnum.h"
#include "act.h"
#include "ringlog.h"

/*** shapeshifter skills ***/

void do_form(COMMAND_ARGS) {
    static class form_stuff {
    public:
        const char* name;
        int att_type;
    }
    forms[] =
        {
            { "hammers", TYPE_CRUSH },
            { "blades",  TYPE_SLASH },
            { "lances",  TYPE_PIERCE },
            { "claws",   TYPE_CLAW },
            { "axes",    TYPE_CLEAVE },
            { "whips",   TYPE_WHIP },
            { (const char*) 0,         0 }
        };

    int i;
    char name[MAX_INPUT_LENGTH];
    form_stuff* ptr;

    only_argument(argument,name);

    if (!argument || (!*name && affected_by_spell(ch, SKILL_FORM))) {
        send_to_char("Your arms and hands melt and shift, returning to normal.\n\r", ch);
        act("$n's arms and hands melt and shift, returning to normal.",true,ch,0,0,TO_ROOM);
        affect_from_char(ch, SKILL_FORM);
        ch->attack_type=TYPE_HIT;
        return;
    }

    if (!can_do(ch, SKILL_FORM, false))
        return;

    if(is_abbrev(name, "help")) {
        send_to_char("The following forms are possible:\n\r",ch);
        for(ptr = forms ; ptr->name ; ptr++) {
            print_ch(ch, "%s\n\r", (const char*) ptr->name);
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
        act("$n grows some arms and hands to form into weapons...",true,ch,0,0,TO_ROOM);
    }

    if (number(1,101)>GET_SKILL(ch, SKILL_FORM)) {
        send_to_char("You try to form your arms and hands but lose your concentration.\n\r",ch);
        act("$n tries to form $s arms and hands but loses $s concentration.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_FORM, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_FORM, 0);
        return;
    }

    charge_mana(ch, SKILL_FORM, true);

    if (affected_by_spell(ch, SKILL_FORM)) {
        do_form(ch, "", cmd_fake);
    }

    for (i=1; i<MAX_WEAR; i++) {
        if (shifter_form_test(i) && ch->equipment[i])
            obj_to_char(unequip_char(ch, i), ch);
    }

    enable_affects(ch, false);

    int dice = GET_MAX_LEVEL(ch) / 10 - ch->damnodice;
    int size = GET_MAX_LEVEL(ch) / 10;

    enable_affects(ch, true);

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_FORM, 0, 5,
	       APPLY_NUM_DICE, dice, 0,
	       APPLY_SIZE_DICE, size, 0,
               APPLY_HITNDAM, max(1, GET_MAX_LEVEL(ch)/10), 0,
               APPLY_ATTACK_TYPE, ptr->att_type, 0,
               APPLY_LAST);

    print_ch(ch, "Your arms and hands melt and shift, reforming as deadly %s!\n\r", (const char*) ptr->name);
    act("$n's arms and hands melt and shift, reforming as deadly $T!",
        true,ch,0,ptr->name,TO_ROOM);

    WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_chameleon(COMMAND_ARGS) {
    int hmod, gmod;

    if (!argument || affected_by_spell(ch, SKILL_CHAMELEON)) {
        send_to_char("Your skin melds and stops assuming the look of your surroundings.\n\r", ch);
        act("Suddenly the wall comes alive, and $n appears in its place!",
            true,ch,0,0,TO_ROOM);
        affect_from_char(ch, SKILL_CHAMELEON);
        return;
    }

    if (!can_do(ch, SKILL_CHAMELEON, false))
        return;

    CountChBits(ch, ITEM_HUM, CHAM_NOISE_LIMIT, &hmod);
    if(hmod >= CHAM_NOISE_LIMIT) {
        send_to_char("Your equipment is making so much noise that it disrupts your attempts!\n\r", ch);
        return;
    }
    CountChBits(ch, ITEM_GLOW, CHAM_GLOW_LIMIT, &gmod);
    if(gmod >= CHAM_GLOW_LIMIT) {
        send_to_char("You are unable to properly conceal the intensity of your equipment's glow!\n\r", ch);
        return;
    }

    hmod *= CHAM_NOISE_PENALTY;
    gmod *= CHAM_GLOW_PENALTY;

    charge_mana(ch, SKILL_CHAMELEON, true);

    send_to_char("You attempt to take on the properties of your surroundings...\n\r",ch);

    WAIT_STATE(ch, PULSE_VIOLENCE*2);

    if(number(1,101) > (GET_SKILL(ch, SKILL_CHAMELEON) - gmod - hmod)) {
        act("$n's skin changes colors as they attempt to fade into the walls.",
            true,ch,0,0,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_CHAMELEON, 1);
        return;
    }

    act("$n's skin suddenly changes colors and they fade into the walls.",
        true,ch,0,0,TO_ROOM);

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_CHAMELEON, 0, 5,
               APPLY_NONE, 0, AFF_HIDE,
               APPLY_LAST);
}

void do_melt(COMMAND_ARGS) {
    char_data *mob, *temp_ch;
    obj_data* obj;
    int room = ch->in_room;
    bool dropped_stuff=false;

    if (!IS_PC(ch))
        return;

    if (!can_do(ch, SKILL_MELT, false))
        return;

    if (IS_SET(ch->mob_act, ACT_LIQUID)) {
        send_to_char("You are already in a liquid state.\n\r", ch);
        return;
    }

    if (number(1,101) > GET_SKILL(ch, SKILL_MELT)) {
        send_to_char("You attempt to liquify but lose your concentration.\n\r", ch);
        act("$n tries to liquify but loses $s concentration.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_MELT, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_MELT, 0);
        WAIT_STATE(ch, PULSE_VIOLENCE*2);
        return;
    }

    if (!(mob=make_mobile(MOB_MELT, VIRTUAL))) {
        log ("screwup in melt skill.");
        send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
        return;
    }

    if (ch->fighting)
        stop_fighting(ch);

    if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
        temp_ch=FindChar(ch->orig);
        if (!temp_ch) {
            print_log("BAD!! Melt skill called on %s with invalid original char",GET_NAME(ch).c_str());
            abort();
        }
        do_return(ch, "", cmd_fake_quiet);  /* cmd=-1 indicates no messages from do_return */
        ch=temp_ch;
    }

    charge_mana(ch, SKILL_MELT, true);

    if (ch->master)
        stop_follower(ch, false);
    stop_all_followers(ch);

    SwitchStuff(ch, mob);

    while(!mob->carrying.empty()) {
        obj = FindObject(mob->carrying.back());
        if (obj) {
            obj_from_char(obj);
            obj_to_room(obj, ch->in_room);
            dropped_stuff = true;
        } else {
            print_log("Bad stuff happening with mob inventory in do_melt");
            mob->carrying.pop_back();
        }
    }

    if (GET_GOLD(mob)>0) {
        obj_to_room(create_money(GET_GOLD(mob)), ch->in_room);
        GET_GOLD(mob)=0;
        dropped_stuff = true;
    }

    /* put the char's original form in storage */
    char_from_room(ch);
    char_to_room(ch, ROOM_STORAGE);

    /* switch into the pool */
    push_character(ch, mob);

    /* combine names of pool and player */
    mob->name += ' ';
    mob->name += GET_IDENT(ch);

    /* set the polymorphed flag on the player */
    SET_BIT(mob->mob_act, ACT_POLYSELF);
    SET_BIT(mob->mob_act, ACT_SHIFTER);
    mob->flags = ch->flags;

    mob->mana=GET_MANA(ch);
    mob->max_mana=ch->max_mana;
    mob->move=GET_MOVE(ch);
    mob->max_move=ch->max_move;
    mob->hit=GET_HIT(ch);
    mob->max_hit=GET_MAX_HIT(ch);
    update_regens(mob, updateAll);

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

    char_to_room(mob, room);
    send_to_char("Your flesh liquifies and melts into a formless pool!\n\r",ch);
    //let them know they lost their things
    if( dropped_stuff )
        send_to_char("You lose your grip on your belongings.\n\r",ch);

    act("$n's flesh liquifies and melts into a formless pool!",true,ch,0,0,TO_ROOM);

    WAIT_STATE(mob, PULSE_VIOLENCE*2);
}

void do_cocoon(COMMAND_ARGS) {
    char_data *mob, *temp_ch;
    int room = ch->in_room;

    if (!IS_PC(ch))
        return;

    if (!can_do(ch, SKILL_REGEN, false))
        return;

    if (IS_SET(ch->mob_act, ACT_LIQUID)) {
        send_to_char("You are already in a regenerative state.\n\r", ch);
        return;
    }

    if (number(1,101) > GET_SKILL(ch, SKILL_REGEN)) {
        send_to_char("You attempt to cocoon but lose your concentration.\n\r", ch);
        act("$n tries to cocoon but loses $s concentration.",true,ch,0,0,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_REGEN, 0);
        charge_mana(ch, SKILL_REGEN, false);
        WAIT_STATE(ch, PULSE_VIOLENCE);
        return;
    }

    if (!(mob=make_mobile(MOB_COCOON, VIRTUAL))) {
        log ("screwup in cocoon skill.");
        send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
        return;
    }

    if (ch->fighting)
        stop_fighting(ch);

    if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
        temp_ch=FindChar(ch->orig);
        if (!temp_ch) {
            print_log("BAD!! Cocoon called on %s with invalid original character",GET_NAME(ch).c_str());
            abort();
        }
        do_return(ch, "", cmd_fake_quiet);
        ch=temp_ch;
    }

    charge_mana(ch, SKILL_REGEN, true);

    if (ch->master)
        stop_follower(ch, false);
    stop_all_followers(ch);
    // moved this up so that any spells which affect these attributes
    // don't get confused when affects wear off
    mob->abilities.str=ch->abilities.str;
    mob->abilities.wis=ch->abilities.wis;
    mob->abilities.intel=ch->abilities.intel;
    mob->abilities.dex=ch->abilities.dex;
    mob->abilities.con=ch->abilities.con;


    SwitchStuff(ch, mob);

    /* put the char's original form in storage */
    char_from_room(ch);
    char_to_room(ch, ROOM_STORAGE);

    /* switch into the pool */
    push_character(ch, mob);

    /* combine names of pool and player */
    mob->name += ' ';
    mob->name += GET_IDENT(ch);

    /* set the polymorphed flag on the player */
    SET_BIT(mob->mob_act, ACT_POLYSELF);
    SET_BIT(mob->mob_act, ACT_SHIFTER);
    mob->flags = ch->flags;

    mob->mana=GET_MANA(ch);
    mob->max_mana=ch->max_mana;
    mob->move=GET_MOVE(ch);
    mob->max_move=ch->max_move;
    mob->hit=GET_HIT(ch);
    mob->max_hit=GET_MAX_HIT(ch);
    GET_RACE(mob)=GET_RACE(ch);
    update_regens(mob, updateAll);
    mob->sex=ch->sex;
    mob->birth = ch->birth;
    mob->logon = ch->logon;
    mob->played = ch->played;
    /* Moved this upward, before switchstuff so that affects transfer properly
      mob->abilities.str=ch->abilities.str;
      mob->abilities.wis=ch->abilities.wis;
      mob->abilities.intel=ch->abilities.intel;
      mob->abilities.dex=ch->abilities.dex;
      mob->abilities.con=ch->abilities.con;
    */
    mob->birth=ch->birth;

    char_to_room(mob, room);
    send_to_char("You liquify and withdraw into an opaque cocoon!\n\r",ch);
    act("$n liquifies and withdraws into an opaque cocoon!",true,ch,0,0,TO_ROOM);

    WAIT_STATE(mob, PULSE_VIOLENCE*2);
}


char_data* shift_mob(char_data* ch, char_data* target) {
    char_data* mob;

    if (IS_PC(target)) {
        send_to_char("Shifting into players is not permitted.\n\r",ch);
        return NULL;
    }
    if (IS_SET(target->mob_act, ACT_HUGE) ||
            (GET_WEIGHT(target) > 2*GET_WEIGHT(ch))) {
        send_to_char("You do not have the mass to shift into such a massive being.\n\r",ch);
        return NULL;
    }
    if (IsOoze(target)) {
        send_to_char("Why not just melt, moron???\n\r",ch);
        return NULL;
    }
    if (target->fighting) {
        send_to_char("They are moving too much for you to get a proper sample.\n\r",ch);
        return NULL;
    }
    if (check_peaceful(target,"")) {
        send_to_char("Now that would be rude!\n\r",ch);
        return NULL;
    }

    if(IS_SET(target->affected_by, AFF_FIRESHIELD)) {
        act("You plunge your hand through $N's wall of flame...",
            true, ch, 0, target, TO_CHAR);
        act("$n plunges $s hand through $N's wall of flame...",
            true, ch, 0, target, TO_ROOM);

        if(!IsImmune(ch, IMM_FIRE) && !IS_IMMORTAL(ch)) {
            int dam = number (6, 36);
            if(IsResist(ch, IMM_FIRE))
                dam /= 2;
            else if (IsSusc(ch, IMM_FIRE))
                dam *= 2;

            use_hp(ch, dam);
            update_pos(ch);
            if(GET_POS(ch) == POSITION_DEAD) {
                DamageEpilog(target, ch, DEATH_NORMAL);
                return NULL;
            }
        }
    }

    if(IS_SET(real_roomp(target->in_room)->room_flags, NO_DEATH) ||
            (GET_MAX_LEVEL(target) > GET_LEVEL(ch, SHIFTER_LEVEL_IND)) ||
            NewSkillSave(ch, target, SKILL_SHIFT, 0, IMM_SHIFT)) {
        act("You attempt to assume $N's form and fail.",
            false, ch, NULL, target, TO_CHAR);
        act("$n reaches out and touches you.",
            true, ch, NULL, target, TO_VICT);
        act("$n reaches out and touches $N.",
            true, ch, NULL, target, TO_ROOM);

        LearnFromMistake(ch, SKILL_SHIFT, false);
        charge_mana(ch, SKILL_SHIFT, false);

        ShifterTargetReaction(ch, target);

        return NULL;
    }

    act("You reach out and touch $N, melding your form to mimic $M!",
        true,ch,0,target,TO_CHAR);
    act("$n reaches out and touches you, melding $s form to mimic you!",
        true,ch,0,target,TO_VICT);
    act("$n reaches out and touches $N, melding $s form to mimic $M!",
        true,ch,0,target,TO_ROOM);

    if((mob = new char_data(target)) != NULL)
        char_to_world(mob);

    return mob;
}

char_data* shift_corpse(char_data* ch, obj_data* corpse) {
    char_data*	mob = 0;

    if (corpse && (!IS_CORPSE(corpse) || !corpse->char_vnum)) {
        send_to_char("That's not a shiftable corpse.\n\r", ch);
        return NULL;
    }

    if((mob = make_mobile(corpse->char_vnum, VIRTUAL)) == NULL) {
        send_to_char("This spell is experiencing technical problems.\n\r", ch);
        return NULL;
    }

    if (GET_MAX_LEVEL(mob)>GET_MAX_LEVEL(ch)) {
        send_to_char("Your skill is not yet great enough.\n\r", ch);
        act("$n attempts to shift but is not powerful enough.",
            true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_SHIFT, false);
        extract_char(mob);
        return NULL;
    }

    if(IS_SET(mob->immune, IMM_SHIFT) ||
            (number(1, 100) > (IS_SET(mob->resist, IMM_SHIFT) ?
                               GET_SKILL(ch, SKILL_SHIFT) / 2 :
                               GET_SKILL(ch, SKILL_SHIFT)))) {
        send_to_char("You attempt to shift but lose your concentration.\n\r",
                     ch);
        act("$n attempts to shift but loses $s concentration.",
            true,ch,0,0,TO_ROOM);

        charge_mana(ch, SKILL_SHIFT, false);

        LearnFromMistake(ch, SKILL_SHIFT, 0);

        if(corpse->corpse_timer) {
            event_t* temp;
            if (FindTypedEvent(corpse->corpse_timer, temp))
                temp->process(pulse);
        } else
            extract_obj(corpse);

        extract_char(mob);

        return NULL;
    }

    act("You liquify and flow over $p, absorbing and reforming!",
        true,ch,corpse,0,TO_CHAR);
    act("$n liquifies and flows over $p, absorbing and reforming!",
        true,ch,corpse,0,TO_ROOM);

    extract_obj(corpse);

    return mob;
}

class shift_event : public affected_type {
public:
    shift_event(char_data* holder_in, char_data* caster_in,
                int spell_type, word aff_type,
                word duration_in, int mana_cost_in)
            : affected_type(holder_in, caster_in,
                            spell_type, aff_type,
                            duration_in, mana_cost_in,
                    APPLY_NONE, 0, 0, APPLY_LAST) {}

    void expire(void) {
        char_data*	h = dynamic_cast<char_data*>(holder());

        delete this;
        if (h)
            do_return(h, "", cmd_fake);
    }
};

void do_shift(COMMAND_ARGS) {
    obj_data  *corpse;
    char_data *mob, *target;
    int room = ch->in_room;

    ring_log(NULL, "do_shift: %s: \"%s\"\n", GET_NAME(ch).c_str(), argument);

    if (!IS_PC(ch)) {
        ring_log(NULL, "do_shift: not a pc\n");
        return;
    }

    if (!can_do(ch, SKILL_SHIFT, false)) {
        ring_log(NULL, "do_shift: can't shift\n");
        return;
    }

    while(isspace(*argument))
        argument++;

    if (!*argument) {
        ring_log(NULL, "do_shift: no argument\n");
        send_to_char("What do you wish to shift into?\n\r", ch);
        return;
    }

    // give up any current shape change first
    if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
        ring_log(NULL, "do_shift: shifted\n");
        send_to_char("You should return to your own shape first.\n\r", ch);
        return;
    }

    // get rid of formed weapons
    affect_from_char(ch, SKILL_FORM);

    // force 'em back visible in case they're camouflaged or chameleoned
    ring_log(NULL, "do_shift: unhide\n");
    unhide(ch);

    ring_log(NULL, "do_shift: find\n");
    generic_find(argument, FIND_CHAR_ROOM | FIND_OBJ_INV | FIND_OBJ_ROOM,
                 ch, &target, &corpse);

    if (corpse) {
        ring_log(NULL, "do_shift: corpse %s", OBJ_NAME(corpse).c_str());
        mob = shift_corpse(ch, corpse);
    } else if(!target) {
        ring_log(NULL, "do_shift: no target\n");
        send_to_char("Shift into what?\n\r",ch);
        return;
    } else if(!CanHurt(ch, target)) {
        ring_log(NULL, "do_shift: can't hurt target\n");
        send_to_char("Leave the gods alone\n\r", ch);
        return;
    } else {
        ring_log(NULL, "do_shift: mob %s", GET_NAME(target).c_str());
        mob = shift_mob(ch, target);
    }

    if(!mob) {
        WAIT_STATE(ch, PULSE_VIOLENCE * 4);
        return;
    } else
        WAIT_STATE(mob, PULSE_VIOLENCE * 2);

    ring_log(NULL, "do_shift: %s becoming %s\n", GET_NAME(ch).c_str(), GET_NAME(mob).c_str());

    charge_mana(ch, SKILL_SHIFT, true);

    if (ch->master) {
        stop_follower(ch, false);
    }

    stop_all_followers(ch);

    SwitchStuff(ch, mob);

    /* put the char's original form in storage */
    char_from_room(ch);
    char_to_room(ch, ROOM_STORAGE);
    push_character(ch, mob);

    /* make sure they eat */
    start_eating(mob);

    /* combine names, etc... */
    mob->name += ' ';
    mob->name += GET_IDENT(ch);

    /* set the polymorphed flag on the player */
    mob->mob_act=0;
    SET_BIT(mob->mob_act, ACT_ISNPC);
    SET_BIT(mob->mob_act, ACT_POLYSELF);
    SET_BIT(mob->mob_act, ACT_SHIFTER);

    /* give the shifter his mental stats */
    mob->abilities.intel=ch->abilities.intel;
    mob->abilities.wis=ch->abilities.wis;

    /* and he gets to keep his hp/mana */
    mob->max_mana = ch->max_mana;
    mob->mana = ch->mana;
    mob->max_hit = ch->max_hit;
    mob->hit = ch->hit;
    mob->max_move = ch->max_move;
    mob->move = ch->move;

    // turn off any spells on the mob
    enable_affects(mob, false);

    // they inherit inherent resists from both original and shift and
    // inherent immunities as resists
    mob->i_resist |= mob->i_immune | ch->i_resist;
    mob->resist = mob->i_resist;

    // they inherit inherent immunities from the original only
    mob->i_immune = ch->i_immune;
    mob->immune = mob->i_immune;

    // and they keep inherent susc from both the original and the shift
    mob->i_susc |= ch->i_susc;
    mob->susc = mob->i_susc;

    // turn the spells back on now that we done mucking with resists
    // and such
    enable_affects(mob, true);

    SET_POS(mob, POSITION_STANDING);

    char_to_room(mob, room);

    /* Lets check the targets reaction to this fiasco */
    if(target)
        ShifterTargetReaction (mob, target);

    shift_event* evt = new shift_event(mob, mob,
                                       SPELL_TYPE_SPELL, SKILL_SHIFT,
                                       0, 10);
    evt->requeue();

    ring_log(NULL, "do_shift: done");
}

void do_bind (COMMAND_ARGS) {
    char_data *victim;

    if (!can_do(ch, SKILL_BIND, false))
        return;

    if (ch->fighting && ch->binding) {
        if ((victim = FindChar(ch->binding))) {
            act("You release $N from your binding grip!",false,ch,0,victim,TO_CHAR);
            act("$n releases you from $s binding grip!",false,ch,0,victim,TO_VICT);
            act("$n releases $N from $s binding grip!",true,ch,0,victim,TO_ROOM);
            victim->binded_by=0;
        } else
            print_log("%s releasing bind on non-existant character.",GET_NAME(ch).c_str());
        ch->binding=0;
        return;
    }

    if (ch->binded_by) {
        send_to_char("You're a little too tied up yourself to try that.\n\r", ch);
        return;
    }

    if (!(victim=set_target(ch, argument, SKILL_BIND)))
        return;

    if (victim->binded_by) {
        act("$N is already bound.",false,ch,0,victim,TO_CHAR);
        return;
    }

    if(!StartFight(ch, victim, 1, true))
        return;

    charge_mana(ch, SKILL_BIND, true);
    WAIT_STATE(ch, 4);

    if (number(1, 101) > GET_SKILL(ch, SKILL_BIND) && IS_PC(ch))
        LearnFromMistake(ch, SKILL_BIND, 1);

    if (NewSkillSave(ch, victim, SKILL_BIND, 0, IMM_HOLD)) {
        act("You try to bind $N but $E throws you off!",false,ch,0,victim,TO_CHAR);
        act("$n tries to bind you but you throw $m off!",false,ch,0,victim,TO_VICT);
        act("$n tries to bind $N but gets thrown off!",true,ch,0,victim,TO_ROOM);
        SET_POS(ch, POSITION_SITTING);
    } else {
        act("You pounce on $N and bind $M in a crushing grip!",false,ch,0,victim,TO_CHAR);
        act("$n pounces on you and binds you in a crushing grip!",false,ch,0,victim,TO_VICT);
        act("$n pounces on $N and binds $M in a crushing grip!",true,ch,0,victim,TO_ROOM);

        ch->binding=victim->Ident();
        victim->binded_by=ch->Ident();
    }
}

void do_contract (COMMAND_ARGS) {
    char_data *victim;
    int dam;

    if (!can_do(ch, SKILL_CONTRACT, false))
        return;

    if (!ch->binding) {
        send_to_char("You need to be binding your victim first.\n\r", ch);
        return;
    }

    if (!(victim=FindChar(ch->binding))) {
        print_log("%s trying to contract on non-existant character.",GET_NAME(ch).c_str());
        ch->binding=0;
        return;
    }

    charge_mana(ch, SKILL_CONTRACT, true);
    WAIT_STATE(ch, 4);

    dam=dice(GET_MAX_LEVEL(ch), 10);

    send_to_char("You contract...\n\r", ch);
    act("$n contracts...",true,ch,0,0,TO_ROOM);

    if (number(1,101) > GET_SKILL(ch, SKILL_CONTRACT)) {
        dam=0;
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_CONTRACT, 1);
    }
    if (saves_spell(victim, SAVING_SPELL, 0))
        dam/=2;

    damage(ch, victim, dam, SKILL_CONTRACT, NULL);
}

void do_plate(COMMAND_ARGS) {
    int i;

    if (!argument || affected_by_spell(ch, SKILL_PLATE)) {
        send_to_char("Your armor plating returns to normal skin.\n\r", ch);
        act("$n's armor plating returns to normal skin.",true,ch,0,0,TO_ROOM);
        affect_from_char(ch, SKILL_PLATE);
        return;
    }

    if (!can_do(ch, SKILL_PLATE, false))
        return;

    WAIT_STATE(ch, PULSE_VIOLENCE*2);

    if (number(1,101)>GET_SKILL(ch, SKILL_PLATE)) {
        send_to_char("You try to form your skin into armor plating but lose your concentration.\n\r",ch);
        act("$n tries to form $s skin into armor plating but loses $s concentration.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_PLATE, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_PLATE, 0);
        return;
    }

    charge_mana(ch, SKILL_PLATE, true);

    for (i=0; i<MAX_WEAR; i++) {
        if (shifter_plate_test(i) && ch->equipment[i])
            obj_to_char(unequip_char(ch, i), ch);
    }

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_PLATE, 0, 5,
               APPLY_AC, -25*max(1, (GET_MAX_LEVEL(ch)/10)), 0,
               APPLY_LAST);

    send_to_char("You form your skin into defensive armor plating.\n\r", ch);
    act("$n forms $s skin into defensive armor plating.",true,ch,0,0,TO_ROOM);
}


void do_wings(COMMAND_ARGS) {
    if (!argument || affected_by_spell(ch, SKILL_WINGS)) {
        send_to_char("You settle back to the ground as your wings melt away.\n\r",
                     ch);
        act("$n settles back to the ground as $s wings melt away.",
            true,ch,0,0,TO_ROOM);
        affect_from_char(ch, SKILL_WINGS);
        return;
    }

    if (!can_do(ch, SKILL_WINGS, false))
        return;

    WAIT_STATE(ch, PULSE_VIOLENCE*2);

    if (number(1,101)>GET_SKILL(ch, SKILL_WINGS)) {
        send_to_char("You try to form wings but fail.\n\r",ch);
        act("$n concentrates intently for a moment and forms a single, useless feather.",true,ch,0,0,TO_ROOM);
        charge_mana(ch, SKILL_WINGS, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_WINGS, 0);
        return;
    }

    charge_mana(ch, SKILL_WINGS, true);

    send_to_char("You form a pair of great wings and take to the air.\n\r",ch);
    act("$n forms a pair of great wings and takes to the air.",true,ch,0,0,TO_ROOM);

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_WINGS, 0, 2,
               APPLY_NONE, 0, AFF_FLYING,
               APPLY_LAST);
}

void do_gills(COMMAND_ARGS) {
    if (!argument || affected_by_spell(ch, SKILL_GILLS)) {
        send_to_char("Your gills melt and disappear.\n\r", ch);
        act("$n's gills melt and disappear.",true,ch,0,0,TO_ROOM);
        affect_from_char(ch, SKILL_GILLS);
        return;
    }

    if (!can_do(ch, SKILL_GILLS, false))
        return;

    WAIT_STATE(ch, PULSE_VIOLENCE*2);

    if (number(1,101)>GET_SKILL(ch, SKILL_GILLS)) {
        send_to_char("You try to form gills but the ability escapes you.\n\r",ch);
        charge_mana(ch, SKILL_GILLS, false);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_GILLS, 0);
        return;
    }

    charge_mana(ch, SKILL_GILLS, true);

    send_to_char("You concentrate for a moment and form gills.\n\r",ch);
    act("$n concentrates for a moment and suddenly $e forms gills.",true,ch,0,0,TO_ROOM);

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_GILLS, 0, 2,
               APPLY_NONE, 0, AFF_WATERBREATH,
               APPLY_LAST);
}
