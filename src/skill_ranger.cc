/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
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
#include "comm.h"
#include "utils.h"
#include "util_str.h"
#include "find.h"
#include "db.h"
#include "track.h"
#include "util_num.h"
#include "constants.h"
#include "newsaves.h"
#include "fight.h"
#include "utility.h"
#include "handler.h"
#include "magicutils.h"
#include "multiclass.h"
#include "act.h"
#include "opinion.h"
#include "spell_util.h"
#include "timers.h"
#include "util_mem.h"
#include "craft.h"
#include "vnum.h"
#include "ringlog.h"

/*** ranger skills ***/

void do_thrust (COMMAND_ARGS) {
    char_data *target;
    int dam,w_type;
    obj_data *wielded;

    if (!can_do(ch, SKILL_THRUST, FALSE))
        return;

    if (!(target=set_target(ch, argument, SKILL_THRUST)))
        return;

    if(ch->in_room != target->in_room) {
        send_to_char("They aren't here any more.\n\r", ch);
        return;
    }

    WAIT_STATE(ch, 4);

    if(NewSkillSave(ch, target, SKILL_THRUST, 0, 0)) {
        send_to_char ("You've botched the thrust, watch out!\n\r",ch);
        act ("$n takes a wild lunge at $N but falls on $s face!",TRUE,ch,0,target,TO_NOTVICT);
        act ("$n lunges at you but falls on $s face!",TRUE,ch,0,target,TO_VICT);
        StartFight(ch, target, false, false);
        SET_POS(ch, POSITION_SITTING);
        if (GET_POS(target)>POSITION_SLEEPING) {
            act ("$n returns the attack!",TRUE,target,0,ch,TO_ROOM);
            w_type = GetWeaponType (target,&wielded);
            dam = GetWeaponDam (target,ch,wielded,w_type);
            player_attack(ch, target);
            damage(target, ch, dam, w_type, wielded);
        }
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_THRUST, 0);
    } else {
        act ("You take a wild lunge at $N!",TRUE,ch,0,target,TO_CHAR);
        act ("$n takes a wild lunge at $N!",TRUE,ch,0,target,TO_ROOM);
        act ("$n lunges at you!",TRUE,ch,0,target,TO_VICT);
        w_type = GetWeaponType (ch,&wielded);
        dam = GetWeaponDam (ch,target,wielded,w_type) * 2;
        damage(ch, target, dam, w_type, wielded);
    }
}

void do_ration(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char buffer[MAX_STRING_LENGTH];
    obj_data *corpse;
    obj_data *food;
    int i;

    if (!can_do(ch, SKILL_RATION, FALSE))
        return;

    half_chop(argument,arg1,arg2);
    corpse=get_obj_in_list_vis(ch,arg1,(real_roomp(ch->in_room)->contents));
    if(!corpse) {
        send_to_char("That's not here.\n\r",ch);
        return;
    }
    if (!IS_CORPSE(corpse)) {
        send_to_char("You can't carve that!\n\r",ch);
        return;
    }
    if(corpse->weight<70) {
        send_to_char("There is no good meat left on it.\n\r",ch);
        return;
    }

    if (GET_SKILL(ch, SKILL_RATION) < dice(1,101)) {
        send_to_char ("You can't seem to locate the choicest parts of the corpse.\n\r",ch);
        charge_mana(ch, SKILL_RATION, FALSE);
        LearnFromMistake(ch, SKILL_RATION, 0);
    } else {
        charge_mana(ch, SKILL_RATION, TRUE);
        act("$n carves up the $p and creates a healthy ration.",FALSE,ch,corpse,0,TO_ROOM);
        send_to_char("You carve up a fat ration.\n\r",ch);
        if(!(food=make_object(OBJ_RATION,1))) {
            send_to_char("Sorry, I can't create a ration\n\r", ch);
            return;
        }

        snprintf(buffer,sizeof(buffer),"a ration%s",OBJ_SHORT(corpse).c_str()+10);
        food->short_description = buffer;
        food->action_description = buffer;
        snprintf(buffer,sizeof(buffer),"ration%s",OBJ_SHORT(corpse).c_str()+10);
        snprintf(arg2,sizeof(arg2),"A %s is lying on the ground.\n\r",buffer);
        food->description = arg2;
        corpse->weight = corpse->weight-50;
        i=number(1,12);
        if(i==6)
            food->value[3]=1;

        obj_to_room(food,ch->in_room);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE);
}

void do_fire(COMMAND_ARGS) {
    obj_data *weapon, *missile;
    char arg[MAX_INPUT_LENGTH];
    int rng, dr;
    char_data *targ;

    if (!can_do(ch, SKILL_ARCHERY, FALSE))
        return;

    only_argument(argument, arg);
    if (!*arg) {
        send_to_char("Fire at whom?\n\r", ch);
        return;
    }

    weapon=FindObject(ch->equipment[WEAR_ONHAND]);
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

    if(targ == ch) {
        send_to_char("Self-abuse is widely frowned upon.\n\r", ch);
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

    if (number(1,101) < GET_SKILL(ch, SKILL_ARCHERY)) {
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

class stun_event : public affected_type {
public:
    stun_event(char_data* stuner, char_data* stunee, int skill,
               int bonus = 0, int immunities = 0)
            : affected_type(stunee, stuner, SPELL_TYPE_SPELL, skill, 0, 0,
                    APPLY_NONE, 0, AFF_PARALYSIS, APPLY_LAST) {
        m_save_bonus = bonus;
        m_immunities = immunities | IMM_HOLD;
    }

    void process(int now) {
        char_data*	stuner = dynamic_cast<char_data*>(caster());
        char_data*	stunee = dynamic_cast<char_data*>(holder());

        if(!stuner || !stunee)
            expire();
        else if(NewSkillSave(stuner, stunee, m_type,
                             m_save_bonus, m_immunities))
            expire();
        else {
            m_save_bonus++;
            requeue();
        }
    }

    void weaken(int damage) {
        char_data*	stuner = dynamic_cast<char_data*>(caster());
        char_data*	stunee = dynamic_cast<char_data*>(holder());
        if (!stuner|| !stunee)
            expire();
        else {
             m_save_bonus += damage * 100 / GET_MAX_HIT(stunee);
            if(NewSkillSave(stuner, stunee, m_type,
                            m_save_bonus, m_immunities))
                expire();
        }
    }

    void requeue(void) {
        queue(next_pulse(PULSE_VIOLENCE), TRUE);
    }

    // override so that all causes of stunning show this message
    void show_expire(void) {
        char_data*	stunee = dynamic_cast<char_data*>(holder());

        if(stunee)
            send_to_char("You shake off your inaction.\n\r", stunee);
    }

    void do_expire(void) {
        char_data*	stuner = dynamic_cast<char_data*>(caster());
        char_data*	stunee = dynamic_cast<char_data*>(holder());
        char_data*	opp;

        if(stunee) {
            act("$n shakes $s head and looks around furiously.",
                TRUE, stunee, NULL, NULL, TO_ROOM);

            if(stuner && (stuner->in_room == stunee->in_room)) {
                player_attack(stuner, stunee);
                set_fighting(stunee, stuner);
            } else if ((opp = FindAnAttacker(stunee)) != 0)
                set_fighting(stunee, opp);

            update_pos(stunee);
        }
    }

private:
    int m_save_bonus;
    int m_immunities;
};

void weaken_stun(char_data* ch, int damage) {
    for(list<affected_type*>::iterator hjp = ch->affected.begin() ; hjp !=ch->affected.end(); hjp++) {
        for(int i = 0 ; i < (*hjp)->count() ; ++i) {
            if((*hjp)->bitvector(i) & AFF_PARALYSIS) {
                stun_event* evt = (stun_event*) (*hjp);
                evt->weaken(damage);
                break;
            }
        }
    }
}

void stun_opponent(char_data* ch,
                   char_data* victim,
                   int skill,
                   int bonus,
                   int immunities) {
    affected_type *af;

    // break up the fight
    if(IS_PC(ch) && ch->fighting == victim->Ident())
        stop_fighting(ch);
    stop_fighting(victim);

    // victim isn't going to appreciate this in the least...
    AddHated(ch, victim);

    /* if already paralyzed, ignore all this */
    if(IS_SET(victim->affected_by, AFF_PARALYSIS))
        return;

    /* create and initialize the affect */
    af = new stun_event(ch, victim, skill, bonus, immunities);
    af->requeue();
}

void do_camouflage(COMMAND_ARGS) {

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

    act("$n suddenly disappears into the wilderness in an attempt to camouflage $mself.",TRUE,ch,0,0,TO_ROOM);
    send_to_char("You step off the beaten path and attempt to camouflage yourself...\n\r",ch);
    charge_mana(ch, SKILL_CAMOUFLAGE, TRUE);

    if (number(1,101) > (GET_SKILL(ch, SKILL_CAMOUFLAGE) - gmod - hmod)) {
        LearnFromMistake(ch, SKILL_CAMOUFLAGE, 1);
        return;
    }

    MakeAffect(ch, ch, SPELL_TYPE_SPELL, SKILL_CAMOUFLAGE, 0, 4,
               APPLY_NONE, 0, AFF_HIDE, APPLY_LAST);

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

void do_stun(COMMAND_ARGS) {
    char_data *target;
    int x;

    if (!can_do(ch, SKILL_STUN, FALSE))
        return;

    if (!(target=set_target(ch, argument, SKILL_STUN)))
        return;

    if(!StartFight(ch, target, 1, false))
        return;

#define MOVE_STUN	10

    if (GET_MOVE(ch) < MOVE_STUN) {
        send_to_char ("You're too exhausted to attempt stunning anyone.\n\r",ch);
        return;
    }

    use_move(ch, MOVE_STUN);
    WAIT_STATE(ch, 4);

    if(NewSkillSave(ch, target, SKILL_STUN, 0, IMM_HOLD)) {
        act("You fail to stun $N.",
            TRUE,ch,0,target,TO_CHAR);
        act("$n tries to stun $N!",TRUE,ch,0,target,TO_ROOM);
        if(IS_PC(target))
            act ("$n tries to stun you!",TRUE,ch,0,target,TO_VICT);
        LearnFromMistake(ch, SKILL_STUN, 0);
    } else {
        x = number (1,3);

        obj_data* item;
        if (!(item=FindObject(ch->equipment[WEAR_ONHAND]))) {
            act("You drive your fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_CHAR);
            act("$n drives $s fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_ROOM);
            act("$n smashes your face in with a wicked blow to the head, stunning you!",TRUE,ch,0,target,TO_VICT);
        } else if ( (item->value[3]==11) ||
                    (item->value[3]==1)  ||
                    (item->value[3]==10)  ) {
            switch (x) {
            case 1:
                act("You lunge forward and stun $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_CHAR);
                act("$n lunges forward and stuns $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_ROOM);
                act("$n lunges forward and stuns you by stabbing you in the eye!",TRUE,ch,0,target,TO_VICT);
#if 0

                if(number(1, 2) == 1) {
                    SET_BIT(target->affected_by, AFF_BLIND);
                    act("$N was blinded by your strike!",TRUE,ch,0,target,TO_CHAR);
                    act("$N suddenly grabs $S now bleeding eye!",TRUE,ch,0,target,TO_ROOM);
                    do_action(target,"",32);
                }
#endif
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
        } else if ( (item->value[3]==2) ||
                    (item->value[3]==3) ||
                    (item->value[3]==5) ||
                    (item->value[3]==8) ||
                    (item->value[3]==9) ) {
            switch (x) {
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
        } else {
            switch (x) {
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

        stun_opponent(ch, target, SKILL_STUN, -4, 0);
        SET_POS(target, POSITION_STUNNED);
    }
}

void do_animal_friendship(COMMAND_ARGS) {
    char_data *target;

    if (!can_do(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE))
        return;

    if (!(target=set_target(ch, argument, SKILL_ANIMAL_FRIENDSHIP)))
        return;

    if (circle_follow(target, ch)) {
        send_to_char("Sorry, following in circles can not be allowed.\n\r", ch);
        return;
    }

    if(!CountFollowers(ch, target))
        return;

    if (!IsAnimal(target)) {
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

    if(!CanHurt(ch, target)) {
        send_to_char("Leave the gods alone\n\r", ch);
        return;
    }

    if(check_peaceful(ch, "It's way to serene here for that.\n\r"))
        return;

    if (IS_AFFECTED(target,AFF_CHARM)) {
        send_to_char ("That creature is already someone's friend!\n\r",ch);
        return;
    }

    if(NewSkillSave(ch, target, SKILL_ANIMAL_FRIENDSHIP, 0, IMM_CHARM)) {
        charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE);
        if(!NewSkillSave(target, ch, 0, 0, 0)) {
            act("You try to make friends with $N but get attacked for your efforts!",
                TRUE,ch,0,target,TO_CHAR);
            act("$n puts out $s hands to make friends with $N but gets attacked!",
                TRUE,ch,0,target,TO_ROOM);
            AddHated(target, ch);
            StartFight(ch, target, 0, true);
        } else {
            act ("You try to make friends with $N but are unsuccessful.",
                 TRUE,ch,0,target,TO_CHAR);
            act ("$n puts out $s hands to make friends with $N but is unsuccessful.",
                 TRUE,ch,0,target,TO_ROOM);
        }
        LearnFromMistake(ch, SKILL_ANIMAL_FRIENDSHIP, 0); /* No pain...heh */
        WAIT_STATE(ch, PULSE_VIOLENCE*2);
        return;
    }

    charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, TRUE);
    act ("You make friends with $N!",TRUE,ch,0,target,TO_CHAR);
    act ("$n puts out $s hands to make friends with $N and is successful!",TRUE,ch,0,target,TO_ROOM);

    MakeCharmed(ch, target, GET_MAX_LEVEL(ch), SKILL_ANIMAL_FRIENDSHIP, 0, FALSE);

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_track(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    int dist = 0;
    int flags;
    bool magic_track=true;

    if(NOTRACK) {
        send_to_char("Sorry, tracking is disabled. Try again after reboot.\n\r",ch);
        return;
    }

    only_argument(argument, name);

    if(!IS_LIGHT(ch->in_room) && !IS_AFFECTED(ch, AFF_TRUE_SIGHT) && !IS_AFFECTED(ch, AFF_GREAT_SIGHT)) {
        send_to_char("It's much too dark in here to track...\n\r", ch);
        return;
    }

    if(!get_char_vis(ch, name)) {
        /* Lets not give away the fact the mob exists or not */
        if(OUTSIDE(ch) && weather_info.sky >= SKY_RAINING && IS_PC(ch)) {
            send_to_char("The horrible weather blurs the marks on the ground.\n\r",
                         ch);
        }
        send_to_char("You are unable to find traces of one.\n\r", ch);
        /* Lets not give away the fact the mob exists or not */
        WAIT_STATE(ch, PULSE_VIOLENCE*1);
        return;
    }

    if (IS_IMMORTAL(ch))
        dist = MAX_ROOMS;
    else if (affected_by_spell(ch, SPELL_MAJOR_TRACK))
        dist = GET_MAX_LEVEL(ch) * 20;
    else if (affected_by_spell(ch, SPELL_MINOR_TRACK))
        dist = GET_MAX_LEVEL(ch) * 5;
    else if(!can_do(ch, SKILL_HUNT, false))
        return;
    else {
        magic_track=false;
        if (IS_SET(ch->clss, CLASS_RANGER))
            dist = 10 * GET_LEVEL(ch, RANGER_LEVEL_IND);
        else if(IS_SET(ch->clss, CLASS_DRUID))
            dist = 5 * GET_LEVEL(ch, DRUID_LEVEL_IND);
        else if (IS_SET(ch->clss, CLASS_BARD))
            dist = 4 * GET_LEVEL(ch, BARD_LEVEL_IND);
        else if (IS_SET(ch->clss, CLASS_THIEF))
            dist = 3 * GET_LEVEL(ch, THIEF_LEVEL_IND);
        else if (IS_SET(ch->clss, CLASS_WARRIOR))
            dist = 2 * GET_LEVEL(ch, WARRIOR_LEVEL_IND);
        else if (IS_SET(ch->clss, CLASS_PALADIN))
            dist = 2 * GET_LEVEL(ch, PALADIN_LEVEL_IND);
        else
            dist = 0;

        switch(GET_RACE(ch)) {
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
        send_to_char("The horrible weather blurs the marks on the ground.\n\r",
                     ch);
    }

    flags = HUNT_THRU_DOORS;
    if((GET_MAX_LEVEL(ch) >= MIN_GLOB_TRACK_LEV) ||
            affected_by_spell(ch, SPELL_MAJOR_TRACK))
        flags |= HUNT_GLOBAL;

    ClearHunt(ch);

    ch->hunt_info = path_to_name(ch->in_room, name, dist, flags);
    char_data* tmp_ch;
    if(ch->hunt_info && (tmp_ch=FindChar(ch->hunt_info->victim)) && IS_AFFECTED(tmp_ch, AFF_SNEAK) &&
            !IS_IMMORTAL(ch))
        ClearHunt(ch);

    if(!ch->hunt_info) {
        send_to_char("You are unable to find traces of one.\n\r", ch);
    }
    // Changed to True - already checked unless by spell/imm then we dont
    // need to tell the player they cant do it - Smith
    else if(!magic_track && can_do(ch, SKILL_HUNT, TRUE) &&
            !ch->skills.empty() &&
            number(1, 100) > GET_SKILL(ch, SKILL_HUNT)) {
        send_to_char("You are unable to find traces of one.\n\r", ch);
        LearnFromMistake(ch, SKILL_HUNT, false);
        ClearHunt(ch);
    } else {
        char_data* tmp_ch = FindChar(ch->hunt_info->victim);
        if(tmp_ch &&IsHumanoid(tmp_ch))
            print_ch(ch, "You see a faint trail of footprints leading %s\n\r",
                     (const char*) dirs[path_dir(ch->in_room, ch->hunt_info)]);
        else if(tmp_ch && IsOoze(tmp_ch))
            print_ch(ch, "You see a faint slime trail leading %s\n\r",
                     (const char*) dirs[path_dir(ch->in_room, ch->hunt_info)]);
        else
            print_ch(ch, "You see a faint trail leading %s\n\r",
                     (const char*) dirs[path_dir(ch->in_room, ch->hunt_info)]);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*1);
}

#define	TRACK_CHECK(ch) \
	ring_log(NULL, "Track(%s): Line %d\n", GET_NAME(ch).c_str(), __LINE__)
	
#define TRACK_SUCCESS(ch)	{\
	send_to_char("##You have found your target!\n\r", ch); \
	ring_log(NULL, "Track Success: Line %d\n", __LINE__); \
	ClearHunt(ch); \
	return -1; \
}
#define TRACK_FAILURE(ch)	{\
	send_to_char("##You have lost the trail!\n\r", ch); \
	ring_log(NULL, "Track Failure: Line %d\n", __LINE__); \
	ClearHunt(ch); \
	return -1; \
}

int track(char_data *ch) 
{
    char_data*  vict = NULL;
    const char*	mesg;
    int code;

    // error checking
    TRACK_CHECK(ch);
    if(!ch || !ch->hunt_info)
    {
	ring_log(NULL, "Track Failure: Line %d\n", __LINE__);
	return -1;
    }

    // if we're tracking somebody, make sure they still exist
    TRACK_CHECK(ch);
    if(0 != ch->hunt_info->victim)
    {
	// if they no longer exist, or they don't exist on this plane,
	// the trail's been lost
	TRACK_CHECK(ch);
	if((NULL == (vict = FindChar(ch->hunt_info->victim))) ||
	   (vict->mob_act & ACT_LURKER))
	    TRACK_FAILURE(ch);
	
	// if we're in the room with our victim, we've got success
	TRACK_CHECK(ch);
	if(ch->in_room == vict->in_room)
	    TRACK_SUCCESS(ch);
    }

    // if we're just moving to a room, see if we've gotten there
    else if(ch->in_room == ch->hunt_info->dest) 
	TRACK_SUCCESS(ch);

    // check the cached path info to see if we can figure out an
    // appropriate direction to head
    TRACK_CHECK(ch);
    if(-1 == (code = path_dir(ch->in_room, ch->hunt_info)))
	TRACK_FAILURE(ch);

    // we have a direction, figure out what kind of trail it is 
    TRACK_CHECK(ch);
    if(0 != vict)
    {
	if(IsHumanoid(vict))
	    mesg = "trail of footprints";
	else if(IsOoze(vict))
	    mesg = "slime trail";
	else
	    mesg = "trail";

	// mumble something about which way to go
	print_ch(ch, "##You see a faint %s to the %s\n\r", mesg, (const char*) dirs[code]);
    }
    else
	print_ch(ch, "##Your destination lies to the %s\n\r", (const char*) dirs[code]);

    // return the appropriate direction
    ring_log(NULL, "Track: Return %d\n", code);
    return code;
}

class fletchery : public craft_event {
    static craft_stage	stages[];

public:
    fletchery(char_data* player)
            : craft_event(player, stages) {}

    void complete(bool success) {
        obj_data*	obj;
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            /* build the final result */
            if(!(obj = make_object(OBJ_ARROW, VIRTUAL))) {
                log("Serious screwup in do_fletchery");
                return;
            }

            obj->cost_per_day = GET_MAX_LEVEL(ch);
            obj->cost = GET_MAX_LEVEL(ch);
            obj->value[0] = 70 -
                            GET_MAX_LEVEL(ch) * GET_SKILL(ch, SKILL_FLETCHERY) / 100;
            if(obj->value[0] < 5)
                obj->value[0] = 5;
            obj->value[1] = 3 +
                            GET_MAX_LEVEL(ch) * GET_SKILL(ch, SKILL_FLETCHERY) / 1000;
            obj->value[2] = obj->value[1];
            obj->value[3] = 1;
            obj->level = GET_MAX_LEVEL(ch) - 10;
            if(obj->level < 1)
                obj->level = 1;
            obj_to_char(obj, ch);
        } else {
            LearnFromMistake(ch, SKILL_FLETCHERY, false);
        }
    }
};

craft_stage	fletchery::stages[] =
    {
        {
            PULSE_VIOLENCE * 2,	SKILL_FLETCHERY,	10,

            "You look for something sturdy with which to make arrows.\n\r",
            "$n begins looking carefully at the surrounding trees",

            "You can't seem to find anything sturdy enough.\n\r",
            "$n grunts and places $s hands on $s hips in exasperation.",

            "You find an acceptable branch and begin crafting your arrow.\n\r",
            "$n picks a long, slender branch and begins crafting $s arrow.",

            TRUE
        },
        {
            PULSE_VIOLENCE,		SKILL_FLETCHERY,	10,

            "You try to attach the fletching to the shaft...\n\r",
            "$n begins binding the fletching to the shaft...",

            "You break your carefully picked shaft.\n\r",
            "$n breaks the shaft, and throws the broken stick to the ground.",

            "You craft a fine arrow.\n\r",
            "$n smoothes the feathers and inspects $s newly made arrow.",

            TRUE
        },
        {
            0,			0,			0
        }
    };

void craft_arrow(char_data *ch, const craft_types_t* details) {
    obj_data *obj;

    if (!can_do(ch, SKILL_FLETCHERY, FALSE))
        return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) {
        send_to_char("You think you'd have better luck in a forest.\n\r", ch);
        return;
    }

    /* Let's force the people to have "components" for the arrow */
    if (!(obj = FindObject(ch->equipment[WEAR_OFFHAND])) || ObjVnum(obj) != OBJ_FEATHERS) {
        send_to_char("You need to hold some feathers to make arrows.\n\r",ch);
        return;
    }

    extract_obj(obj);

    // drag out the actual construction
    (new fletchery(ch))->process(0);
}

class bowyery : public craft_event {
    static craft_stage	stages[];

public:
    bowyery(char_data* player)
            : craft_event(player, stages) {}

    void complete(bool success) {
        obj_data*	obj;
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            /* build the final result */
            if(!(obj = make_object(OBJ_BOW, VIRTUAL))) {
                log("Serious screwup in do_bowyery.");
                return;
            }

            obj->cost_per_day = GET_MAX_LEVEL(ch) * 100;
            obj->value[0] = GET_STR(ch);
            obj->value[1] = min(GET_STR(ch),
                                GET_MAX_LEVEL(ch) *
                                GET_SKILL(ch, SKILL_BOWYERY)
                                / 500);
            if(obj->value[1] > 10)
                obj->value[1] = 10;
            obj->value[2] = obj->value[1];
            obj->value[3] = 1;

            obj->weight = 7 + number(1, 3);

            obj_to_char(obj, ch);
        } else
            LearnFromMistake(ch, SKILL_BOWYERY, false);
    }
};

craft_stage	bowyery::stages[] =
    {
        {
            PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

            "You begin to search for an appropriate tree.\n\r",
            "$n begins searching through the woods for something.",

            "You can't seem to find an appropriate tree.\n\r",
            "$n stomps around in disgust.",

            "You carefully look around and pick out an appropriate limb.\n\r",
            "$n carefully cuts a long limb from its trunk.",

            TRUE
        },

        {
            PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

            "You begin bending the wood into the proper shape...\n\r",
            "$n carefully wets the wood and begins bending it.",

            "The wood shatters into splinters!\n\r",
            "$n gasps in suprise as the limb suddenly shatters!",

            "You slowly bend the limb into the proper shape.\n\r",
            "$n smiles broadly as they bend the limb into the proper shape.",

            TRUE
        },

        {
            PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

            "You take a length of catgut and begin stringing the bow...\n\r",
            "$n takes a length of catgut and begins stringing the bow.",

            "The string snaps and the bow is ruined!\n\r",
            "The string suddenly snaps and the bow is ruined!",

            "You carefully string the bow and admire your craftsmanship!\n\r",
            "$n slowly runs $s hands over the bow, feeling its quality.",

            TRUE
        },
        {
            0,			0,			0
        }
    };

void craft_bow(char_data *ch, const craft_types_t* details) {
    if (!can_do(ch, SKILL_BOWYERY, FALSE))
        return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) {
        send_to_char("What are you going to do, make a stone bow?\n\r", ch);
        return;
    }

    (new bowyery(ch))->process(0);
}
