/**************************************************************************
*  file: newmagic.c , Implementation of spells.  Forbidden Lands *
*  Usage : The actual effect of magic.  (DIKUMUD) *
*
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1995-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/29 08:06:20 $
*  $Revision: 1.162 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "spells.h"
#include "handler.h"
#include "db.h"
#include "utility.h"
#include "fight.h"
#include "spell_util.h"
#include "multiclass.h"
#include "act.h"
#include "trap.h"
#include "magicutils.h"
#include "opinion.h"
#include "constants.h"
#include "newsaves.h"
#include "spelltab.h"
#include "util_str.h"
#include "recept.h"
#include "race.h"
#include "periodic.h"
#include "spell_proc.h"
#include "find.h"
#include "vnum.h"
#include "utils.h"
#include "hero.h"
#include "values.h"
#include "skills.h"
#include "engine.h"
#include "util_num.h"

/************************/
/*** support routines ***/
/************************/

void fix_mob_bits(char_data *mob);
int fire_affect(char_data *ch, char_data *target, int dam);

affected_type* MakeAffect(game_data* caster,
			  game_data* target,
			  int spell_type,
			  int aff_type,
			  int duration,
			  int mana_cost,
			  int affect_count,
			  affected_type::raw_affect* affects)
{
    affected_type*	aff;

    aff = new affected_type(target, caster, spell_type,
                            aff_type,  duration, mana_cost,
			    affect_count, affects);

    aff->requeue();

    return aff;
}

affected_type* MakeAffect(game_data* caster,
                          game_data* target,
                          int spell_type,
			  int aff_type,
                          int duration,
			  int mana_cost,
                          // int location, int modifier, int bitvector,
                          ...) 
{
    affected_type*	aff;
    va_list		args;

    va_start(args, mana_cost);
    aff = new affected_type(target, caster, spell_type,
                            aff_type,  duration, mana_cost,
                            args);
    va_end(args);

    aff->requeue();

    return aff;
}

class charm_affect : public affected_type {
public:
    charm_affect(char_data* caster, char_data* victim,
                 int level, int spell_type, int bonus,
                 int mana_cost, bool summoned)
            : affected_type(victim, caster, SPELL_TYPE_SPELL, spell_type,
                            0, mana_cost,
                            APPLY_NONE, 0, AFF_CHARM,
                    APPLY_LAST) {
        m_save_bonus = bonus;
        m_duration = ((GET_MAX_LEVEL(caster) + GET_INT(caster)) -
                      (GET_MAX_LEVEL(victim) + GET_INT(victim)) - bonus);
        if(m_duration < 0)
            m_duration = 1;
        m_summoned = summoned;
    }

    void	process(int) {
        pay_costs();

        /* charm is special, the duration is just a delay until
           we start getting saves, we should probably find a better
           way of dealing with this, but for now it works */
        if(m_duration == 0 && m_type != SONG_SUGAR_PLUM) {
            char_data*	h = dynamic_cast<char_data*>(holder());
            char_data*	c = dynamic_cast<char_data*>(caster());

            // if the mob is immune charm we don't want to bother with
            // the saving throw, apparently we're not supposed to
            if(!IsImmune(h, IMM_CHARM) &&
                    NewSkillSave(c, h, m_type, m_save_bonus, IMM_CHARM))
                m_duration = -1;
            else {
                m_save_bonus--;
                m_duration = 1;
            }
        }

        if(m_duration < 0)
            expire();
        else
            requeue();
    }

    void	do_expire(void) {
        char_data* h = dynamic_cast<char_data*>(holder());

        if(h) {
            stop_follower(h, true);

            if(m_summoned && h && GET_POS(h) != POSITION_DEAD) {
                switch(GET_RACE(h)) {
                case RACE_UNDEAD:
                    act("$n howls and sinks into the ground.",
                        FALSE, h, NULL, NULL, TO_ROOM);
                    break;

                case RACE_GOLEM:
                    act("$n falls into dust on the ground.",
                        TRUE, h, NULL, NULL, TO_ROOM);
                    break;

                default:
                    act("With a loud POP! $n disappears.",
                        FALSE, h, NULL, NULL, TO_ROOM);
                    break;
                }

                remove();

                extract_char(h);
            }
        }
    }

protected:
    int m_save_bonus;
    bool m_summoned;
};

void MakeCharmed(char_data* caster, char_data* victim,
                 int level, int spell_type, int bonus,
                 int mana_cost, bool summoned) {
    if(IS_PC(caster) && IS_PC(victim))
        print_log("%s charming %s",
                  GET_REAL_NAME(caster), GET_REAL_NAME(victim));

    /* make sure they're not following no more */
    stop_follower(victim, false);

    // set-up to charge mana or just flag as charmed...
    if(mana_cost) {
        charm_affect* aff = new charm_affect(caster, victim, level,
                                             spell_type, bonus,
                                             mana_cost,
                                             summoned);
        aff->requeue();
    } else
        SET_BIT(victim->affected_by, AFF_CHARM);

    /* make sure the charmee doesn't still hate the charmer */
    if(!IS_PC(victim))
        RemHated(victim, caster);

    // and they shouldn't be fighting them any more either
    if(victim->fighting == caster->Ident())
        stop_fighting(victim);

    /* make sure they're following */
    add_follower(victim, caster, false);

    // make sure they're not aggressive no more
    fix_mob_bits(victim);
}

/*** all successful poison spells have the extra capacity of stunning ***/
/*** the target, besides just poisoning them.                         ***/
void poison_effect(byte	level, char_data *ch, char_data *victim) {
    if (NewSkillSave(ch, victim, SPELL_POISON, 0, IMM_POISON))
        return;

    send_to_char("Deadly poison runs through your body!\n\r",victim);
    act("$n is poisoned!",TRUE,victim,0,0,TO_ROOM);

    MakeAffect(0, victim, SPELL_TYPE_POTION, SPELL_POISON, level, 0,
               APPLY_STR, -1, AFF_POISON, APPLY_LAST);

    if (!IS_AFFECTED(victim, AFF_PARALYSIS)) {
        if (!saves_spell(victim, SAVING_SPELL, IMM_HOLD | IMM_POISON)) {
            send_to_char("The poison overcomes you!\n\r", victim);
            act("$n is paralyzed by the poison!",TRUE,victim,0,0,TO_ROOM);
            stun_opponent(ch, victim, SPELL_POISON, 0, IMM_POISON);
        }
    }
}

/*** all successful cold spells have the extra capacity of freezing the ***/
/*** target this is simulated by reducing the strength of the victim by ***/
/*** one point. ***/
void cold_effect(byte level, char_data *victim) {
    if (saves_spell(victim, SAVING_SPELL, IMM_COLD))
        return;

    send_to_char("You are frozen by the biting cold!\n\r", victim);
    act("$n's strength is sapped by the biting cold!",TRUE,victim,0,0,TO_ROOM);

    MakeAffect(0, victim, SPELL_TYPE_POTION, SPELL_WEAKNESS, level, 0,
               APPLY_STR, -3, 0, APPLY_LAST);
}

void wind_effect(byte level, char_data *victim) {
    if (saves_spell(victim, SAVING_SPELL, 0))
        return;

    send_to_char("You're knocked to the ground by a blast of wind!\n\r", victim);
    act ("$n is knocked to the ground by a blast of wind!",TRUE,victim,0,0,TO_ROOM);

    SET_POS(victim, POSITION_SITTING);
}

/***************************/
/*** generic area affect ***/
/***************************/

void area_affect(int level, int dam, char_data *ch,
                 long spell, long imm_type,
                 char mes1[MAX_STRING_LENGTH], char mes2[MAX_STRING_LENGTH]) {
    char_data* vict;
    room_data* rp;
    vector<GAMEDATA> targets;
    vector<GAMEDATA>::iterator	it;

    act(mes1, FALSE, ch, 0, 0, TO_CHAR);
    act(mes1, TRUE, ch, 0, 0, TO_ROOM);

    rp = real_roomp(ch->in_room);

    CHAR_IN_GDLIST(vict, rp->people)
    if(ch != vict && !in_group(ch, vict))
        targets.push_back(vict->Ident());
    END;

    for(it = targets.begin() ; it != targets.end() ; ++it) {
        if(NULL == (vict = FindChar(*it)))
            ;
        else if(!CanHurt(ch, vict))
            send_to_char("Some puny mortal tries to hurt you.\n\r", vict);
        //liquids don't get the beatdown  YAY for liquids!
        else if( IS_SET(vict->mob_act, ACT_LIQUID) )
            send_to_char("Your state saves you from certain doom.\n\r", vict );
        else {
            StartFight(ch, vict, 0, false);

            int done = dam;

            if(spell == SPELL_LAVA_STORM)
                done = fire_affect(ch, vict, dam);

            if(!damage(ch, vict, done, spell, NULL)) {
                switch(spell) {
                case SPELL_ICE_STORM:
                    cold_effect(level, vict);
                    break;
                case SPELL_WIND_STORM:
                    wind_effect(level, vict);
                    break;
                }
            }
        }
    }

    act(mes2, FALSE, ch, 0, 0, ACT_TO_ZONE);
}

/*********************/
/*** create spells ***/
/*********************/

void spell_light (SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);

    if(target && typeid(*target) == typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        if(IS_SET(obj->extra_flags, ITEM_GLOW) ||
                IS_SET(obj->extra_flags, ITEM_MAGIC)) {
            act("$n waves their hands over $p.",
                TRUE,ch,obj,0,TO_ROOM);
            act("You wave your hands over $p.",
                FALSE,ch,obj,0,TO_CHAR);
        } else {
            obj->extra_flags |= ITEM_GLOW;

            act("$n waves $s hands and $p begins to glow.",
                TRUE,ch,obj,0,TO_ROOM);
            act("You wave your hands and $p begins to glow.",
                FALSE,ch,obj,0,TO_CHAR);
        }
    } else if (target && typeid(*target)==typeid(room_data)){
        room_data* rp = (room_data*) target;
        if (affected_by_spell(target, SPELL_LIGHT)) {
            send_to_char("This room is already brightened.",ch);
            return;
        }
        MakeAffect(ch, rp, SPELL_TYPE_SPELL, SPELL_LIGHT, 0, 5, APPLY_LIGHT, 100, 0, APPLY_LAST);
    } else {
        if (!(tmp_obj = make_object(BALL_OF_LIGHT, VIRTUAL))) {
            log ("screwup in create light spell.");
            send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
            return;
        }

        tmp_obj->value[2] = -1;  /* eternal light */
        obj_to_char(tmp_obj,ch);

        act("$n waves $s hands and $p suddenly appears.",
            TRUE,ch,tmp_obj,0,TO_ROOM);
        act("You wave your hands and $p suddenly appears.",
            FALSE,ch,tmp_obj,0,TO_CHAR);
    }
}

void spell_darkness (SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);

    if(target && typeid(*target)==typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        if(!IS_SET(obj->extra_flags, ITEM_GLOW) ||
                IS_SET(obj->extra_flags, ITEM_MAGIC)) {
            act("$n waves their hands over $p.",
                TRUE,ch,obj,0,TO_ROOM);
            act("You wave your hands over $p.",
                FALSE,ch,obj,0,TO_CHAR);
        } else {
            obj->extra_flags &= ~ITEM_GLOW;

            act("$n waves $s hands and $p stops glowing.",
                TRUE,ch,obj,0,TO_ROOM);
            act("You wave your hands and $p stops glowing.",
                FALSE,ch,obj,0,TO_CHAR);
        }
    } else if (target && typeid(*target)==typeid(room_data)){
        room_data* rp = (room_data*) target;
        if (affected_by_spell(target, SPELL_DARKNESS)) {
            send_to_char("This room is already darkened.",ch);
            return;
        }
        MakeAffect(ch, rp, SPELL_TYPE_SPELL, SPELL_DARKNESS, 0, 5, APPLY_LIGHT, -100, 0, APPLY_LAST);
    } else {
        if (!(tmp_obj = make_object(BALL_OF_DARK, VIRTUAL))) {
            log ("screwup in create light spell.");
            send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
            return;
        }

        tmp_obj->value[2] = -1;  /* eternal light */
        obj_to_char(tmp_obj,ch);

        act("$n waves $s hands and $p suddenly appears.",
            TRUE,ch,tmp_obj,0,TO_ROOM);
        act("You wave your hands and $p suddenly appears.",
            FALSE,ch,tmp_obj,0,TO_CHAR);
    }
}

void spell_moonbeam(SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);

    if (!OUTSIDE(ch)) {
        send_to_char("You must be outdoors to call upon the moon.\n\r",ch);
        return;
    }

    if (!weather_info.sunlight==SUN_DARK) {
        send_to_char("The moon is not out to help you.\n\r",ch);
        return;
    }

    if (!(tmp_obj = make_object(MOONBEAM_LIGHT, VIRTUAL))) {
        log ("screwup in moonbeam spell.");
        send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
        return;
    }

    tmp_obj->value[2] = -1;  /* eternal light */
    obj_to_char(tmp_obj,ch);

    send_to_char("You create a lantern from beams of moonlight.\n\r",ch);
    act("$n creates a lantern from beams of moonlight.",TRUE,ch,0,0,TO_ROOM);
}

void spell_create_food(SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);
    assert(level >= 0);

    if(!(tmp_obj=make_object(MUSHROOM, VIRTUAL))) {
        log ("screwup in create food.");
        send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
        return;
    }

    tmp_obj->value[0]=max(10, level/2); /* 5 to 25 hours */
    tmp_obj->value[3]=0; /* not poisoned */
    obj_to_char(tmp_obj,ch);

    act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
    act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_goodberry(SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);
    assert(level >= 0);

    if (!wilderness(ch)) {
        send_to_char ("You are not near any fruit bearing plants.\n\r",ch);
        return;
    }

    if(!(tmp_obj=make_object(GOODBERRY, VIRTUAL))) {
        log ("screwup in goodberry.");
        send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
        return;
    }

    tmp_obj->value[0]=max((byte) 5, level); /* 5 to 50 hours */
    tmp_obj->value[3]=0; /* not poisoned */
    obj_to_char(tmp_obj,ch);

    send_to_char("You wave your hands and receive a special berry from a fruit bearing plant.\n\r",ch);
    act("$n waves $s hands and a fruit bearing plant offers a special berry.",TRUE,ch,0,0,TO_ROOM);
}

void spell_create_water(SPELL_ARGS) {
    obj_data *tmp_obj = 0;
    int		room;

    assert(ch);
    assert(level >= 0);

    if(target && typeid(*target)==typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        if(obj->type_flag != ITEM_DRINKCON) {
            send_to_char("You can't put water in that.\n\r", ch);
            return;
        }

        tmp_obj = obj;

        act("$n waves $s hands over $p.",
            TRUE,ch,tmp_obj,0,TO_ROOM);
        act("You wave your hands over $p.",
            FALSE,ch,tmp_obj,0,TO_CHAR);

        if(tmp_obj->value[2] != LIQ_WATER)
            tmp_obj->value[2] = LIQ_SLIME;
    } else if(!(tmp_obj=make_object(WATER_BARREL, VIRTUAL))) {
        log ("screwup in create water.");
        send_to_char("This spell is experiencing technical difficulty.\n\r",
                     ch);
        return;
    } else {
        act("$n waves $s hands and $p suddenly appears.",
            TRUE,ch,tmp_obj,0,TO_ROOM);
        act("You wave your hands and $p suddenly appears.",
            FALSE,ch,tmp_obj,0,TO_CHAR);

        tmp_obj->value[2] =  LIQ_WATER;

        obj_to_char(tmp_obj,ch);
    }

    room = tmp_obj->value[0] - tmp_obj->value[1];
    if(level > room)
        level = room;
    if (tmp_obj->value[1]==0)
        name_to_drinkcon(tmp_obj);
    tmp_obj->value[1] += level;
}

void spell_succor(SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);

    if(!(tmp_obj=make_object(SCROLL_RECALL, VIRTUAL))) {
        log ("screwup in succor.");
        send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
        return;
    }

    obj_to_char(tmp_obj,ch);

    act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
    act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_knowledge(SPELL_ARGS) {
    obj_data *tmp_obj;

    assert(ch);

    if(!(tmp_obj=make_object(SCROLL_IDENTIFY, VIRTUAL))) {
        log ("screwup in knowledge.");
        send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
        return;
    }

    obj_to_char(tmp_obj,ch);

    act("$n waves $s hands and $p suddenly appears.",TRUE,ch,tmp_obj,0,TO_ROOM);
    act("You wave your hands and $p suddenly appears.",FALSE,ch,tmp_obj,0,TO_CHAR);
}

void spell_clone(SPELL_ARGS) {
    static FILE* clone_log = 0;
    int success, limit, count;

    assert(ch && target);
    assert(level >= 0);

    if (typeid(*target)==typeid(obj_data)) {

        obj_data* clone;
        obj_data* obj=(obj_data*)target;

        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
            send_to_char("This spell can't be cast while polied.\n\r", ch);
            return;
        }

        if(GET_HIT(ch)<GET_MAX_HIT(ch) || GET_MANA(ch)<GET_MAX_MANA(ch)) {
            send_to_char("You must be at full health for this spell.\n\r", ch);
            return;
        }

        if(get_raw_con(ch) <= 3) {
            send_to_char("You aren't healthy enough for this spell.\n\r", ch);
            return;
        }

        limit = obj_index[obj->item_number].limit;
        count = obj_index[obj->item_number].number;
        if(limit == -1)
            success = 5;
        else if(limit == ONCE_PER_REBOOT)
            success = 25;
        else if(limit < count)
            success = 5;
        else
            success = (limit - count) * 70 / limit;

        GET_HIT(ch) = 1;
        GET_MANA(ch) = 1;
        update_regens(ch, updateHP | updateMana);

        ch->abilities.con--;

        if(number(1,100) > success) {
            if(clone_log)
                fprintf(clone_log, "Clone: %s destroys %s, %d/%d=%d%%\n",
                        GET_NAME(ch), OBJ_NAME(obj),
                        count, limit, success);

            act("$n takes out some twine and bubble gum and destroys $p!",
                TRUE, ch, obj, 0, TO_ROOM);
            act("You fail to clone $p and destroy it!",
                TRUE, ch, obj, 0, TO_CHAR);

            extract_obj(obj);

        } else {

            if(clone_log)
                fprintf(clone_log, "Clone: %s clones %s, %d/%d=%d%%\n",
                        GET_NAME(ch), OBJ_NAME(obj),
                        count, limit, success);

            if(!(clone = new obj_data(obj))) {
                send_to_char("Serious error in clone_object\n\r", ch);
                return;
            }

            act("Out of twine and bubble gum, $n duplicates $p!",
                TRUE, ch, obj, 0, TO_ROOM);
            act("You clone $p!", TRUE, ch, obj, 0, TO_CHAR);

            obj_to_world(clone);
            obj_to_char(clone, ch);
        }

    } else if (typeid(*target)==typeid(char_data)) {
        char_data* vict = (char_data*) target;

        print_log("%s tried to clone %s", GET_NAME(ch), GET_NAME(vict));
        send_to_char("Sorry, can't clone people yet.\n\r", ch);
    }
}

void spell_creation(SPELL_ARGS) {
    assert(ch);

}

/*********************************************/
/*** vision, detect, and associated spells ***/
/*********************************************/

void spell_infravision(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_INFRAVISION)) {
        send_to_char("Nothing seems to happen.\n\r", ch);
        return;
    }

    MakeAffect(ch, victim, type, SPELL_INFRAVISION, level, 1,
               APPLY_NONE, 0, AFF_INFRAVISION, APPLY_LAST);

    send_to_char("Your eyes glow red.\n\r", victim);
    act("$n's eyes glow red.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_invisibility(SPELL_ARGS) {

    assert(ch && target);
    assert(level >= 0);

    if (typeid(*target)==typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        if ( !IS_SET(obj->extra_flags, ITEM_INVISIBLE) ) {
            act("$p turns invisible.",FALSE,ch,obj,0,TO_CHAR);
            act("$p turns invisible.",TRUE,ch,obj,0,TO_ROOM);
            SET_BIT(obj->extra_flags, ITEM_INVISIBLE);
        }
        return;
    }
    assert(typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    if (IS_AFFECTED(victim, AFF_INVISIBLE)) {
        send_to_char("Nothing seems to happen.\n\r", ch);
        return;
    }

    act("$n slowly fades out of existence.", TRUE, victim,0,0,TO_ROOM);
    send_to_char("You vanish.\n\r", victim);

    MakeAffect(ch, victim, type, SPELL_INVISIBLE, level * 2, 1,
               APPLY_NONE, 0, AFF_INVISIBLE, APPLY_LAST);
}

void spell_holy_veil(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    
    assert(ch && victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_HOLY_VEIL)) {
        send_to_char("Nothing seems to happen.\n\r", ch);
        return;
    }

    act("$n begins to glow with holy essence.", TRUE, victim, 0, 0, TO_ROOM);
    send_to_char("You begin to glow with holy essence.\n\r", victim);

    MakeAffect(ch, victim, type, SPELL_HOLY_VEIL, level * 2, 1,
               APPLY_NONE, 0, AFF_HOLY_VEIL, APPLY_LAST);
}

void spell_detect_invisibility(SPELL_ARGS) {
    assert(target&& typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_DETECT_INVISIBLE)) {
        act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
        return;
    }

    act("$n's eyes briefly glow yellow", FALSE, victim, 0, 0, TO_ROOM);
    send_to_char("Your eyes tingle.\n\r", victim);

    MakeAffect(ch, victim, type, SPELL_DETECT_INVISIBLE, level / 2, 1,
               APPLY_NONE, 0, AFF_DETECT_INVISIBLE, APPLY_LAST);
}

void spell_sense_life(SPELL_ARGS) {
    assert(target&& typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_SENSE_LIFE)) {
        act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
        return;
    }

    MakeAffect(ch, victim, type, SPELL_SENSE_LIFE, level / 2, 1,
               APPLY_NONE, 0, AFF_SENSE_LIFE, APPLY_LAST);

    send_to_char("You feel your awareness improve.\n\r", victim);
    act("$n seems to be more aware.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_true_seeing(SPELL_ARGS) {
    assert(target&& typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_TRUE_SIGHT)) {
        act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
        return;
    }

    MakeAffect(ch, victim, type, SPELL_TRUE_SIGHT, level / 2, 2,
               APPLY_NONE, 0, AFF_TRUE_SIGHT, APPLY_LAST);

    send_to_char("Your eyes glow silver.\n\r", victim);
    act("$n's eyes glow silver.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_sense_aura(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_SENSE_AURA)) {
        act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
        return;
    }

    MakeAffect(ch, victim, type, SPELL_SENSE_AURA, level / 2, 1,
               APPLY_NONE, 0, AFF_SENSE_AURA, APPLY_LAST);

    send_to_char("Your eyes blur and then refocus.\n\r", victim);
    act("$n's eyes blur and then refocus.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_detect_poison(SPELL_ARGS) {
    assert(ch && target);

    if (typeid(*target)==typeid(char_data)) {
        char_data* victim=(char_data*) target;
        if (victim == ch)
            if (IS_AFFECTED(victim, AFF_POISON))
                send_to_char("You can sense poison in your blood!\n\r", ch);
            else
                send_to_char("You sense no poison.\n\r", ch);
        else
            if (IS_AFFECTED(victim, AFF_POISON)) {
                act("You sense that $N is poisoned.",FALSE,ch,0,victim,TO_CHAR);
            } else {
                act("You sense that $N is not poisoned.",FALSE,ch,0,victim,TO_CHAR);
            }
        return;
    }
    assert(typeid(*target)==typeid(obj_data));
    obj_data* obj = (obj_data*) target;
    

    if ((obj->type_flag == ITEM_DRINKCON) ||
            (obj->type_flag == ITEM_FOOD)) {
        if (obj->value[3])
            send_to_char("Poisonous properties are revealed!",ch);
        else
            send_to_char("You sense nothing harmful.\n\r", ch);
    }
}

/***************************/
/*** non-castable spells ***/
/***************************/

void spell_identify(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(obj_data));
    obj_data* obj = (obj_data*) target;
    assert(ch);

    if (!obj) {
        send_to_char("This spell requires and object to identify.\n\r", ch);
        return;
    }

    identify(ch, obj);
}

void spell_mana(SPELL_ARGS) {
    assert(ch);

    use_mana(ch, -100);
}

/*****************************/
/*** misc defensive spells ***/
/*****************************/

void spell_armor(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_ARMOR) ||
	affected_by_spell(victim, SKILL_BLESSING))
        return;

    MakeAffect(ch, victim, type, SPELL_ARMOR, (level + 4) / 5, 2,
               APPLY_AC, -10 - level, 0,
               APPLY_LAST);

    send_to_char("You feel less vulnerable now.\n\r", victim);
    act("$n is less vulnerable now.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_fireshield(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_FIRESHIELD))
        return;

    send_to_char("You start glowing red.\n\r", victim);
    act("$n is surrounded by a flaming red aura.",TRUE,victim,0,0,TO_ROOM);

    MakeAffect(ch, victim, type, SPELL_FIRESHIELD, 3, 10,
               APPLY_NONE, 0, AFF_FIRESHIELD, APPLY_LAST);
}

void spell_sanctuary(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_SANCTUARY))
        return;

    send_to_char("You start glowing white.\n\r", victim);
    act("$n is surrounded by a glowing white aura.",TRUE,victim,0,0,TO_ROOM);

    MakeAffect(ch, victim, type, SPELL_SANCTUARY, 3, 10,
               APPLY_NONE, 0, AFF_SANCTUARY, APPLY_LAST);
}

void spell_stone_skin(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_STONE_SKIN))
        return;

    MakeAffect(ch, victim, type, SPELL_STONE_SKIN, 6, 4,
               APPLY_AC, -10 - level, 0,		/* improve armor class */
               APPLY_RESIST, IMM_PIERCE, 0,	/* resistance to pierce */
               APPLY_LAST);

    send_to_char("Your skin hardens into a stone like substance.\n\r",victim);
    act("$n's skin hardens into a stone like substance.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_petrify(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_PETRIFY))
        return;

    MakeAffect(ch, victim, type, SPELL_PETRIFY, 6, 4,
               APPLY_AC, -10 - level, 0,		// improve ac
               APPLY_RESIST, IMM_PIERCE, 0,	// resist pierce
               APPLY_LAST);

    send_to_char("Your skin becomes very hard and petrifies.\n\r",victim);
    act("$n's skin becomes very hard and petrifies.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_shield(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim && ch);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_SHIELD))
        return;

    MakeAffect(ch, victim, type, SPELL_SHIELD, 10, 1,
               APPLY_AC, -10 - level, 0, APPLY_LAST);

    send_to_char("You are surrounded by a force shield.\n\r",victim);
    act("$n is surrounded by a force shield.",TRUE,victim,0,0,TO_ROOM);
}

void spell_fear(SPELL_ARGS) {
    int i, diff;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (!victim->fighting) {
        player_attack(ch, victim);
        set_fighting(victim, ch);
    }

    if (IsUndead(victim) || GET_MAX_LEVEL(victim)>level)
        return;

    diff=level-GET_MAX_LEVEL(victim)+1;

    for (i=1; i<=diff; i++) {
        if (!saves_spell(victim, SAVING_SPELL, IMM_FEAR)) {
            act("$n flees in terror!", TRUE, victim, 0, 0, TO_ROOM);
            send_to_char("You flee in terror!\n\r",victim);
            do_flee(victim,"",0);
            return;
        }
    }
}

void spell_turn(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    int i, diff;

    assert(ch && victim);
    assert(level >= 0);

    if (!IsUndead(victim) || GET_MAX_LEVEL(victim)>level)
        return;

    diff=level-GET_MAX_LEVEL(victim)+1;

    for (i=1; i<=diff; i++) {
        if (!saves_spell(victim, SAVING_SPELL, IMM_FEAR)) {
            act("$n flees in terror!", TRUE, victim, 0, 0, TO_ROOM);
            send_to_char("You flee in terror!\n\r",victim);
            do_flee(victim,"",0);
            return;
        }
    }
}

/***************************/
/*** misc helpful spells ***/
/***************************/

void spell_flying(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if(IS_AFFECTED(victim, AFF_FLYING))
        return;

    MakeAffect(ch, victim, type, SPELL_FLY, level, 2,
               APPLY_NONE, 0, AFF_FLYING, APPLY_LAST);

    send_to_char("Your feet rise up off the ground.\n\r", victim);
    act("$n's feet rise off the ground.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_windwalk(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch);
    assert(level >= 0);

    if (!OUTSIDE(victim)) {
        send_to_char("You must be outdoors to call upon the winds.\n\r",ch);
        return;
    }

    send_to_char("You call upon the winds for assistance!\n\r",victim);
    act("$n calls upon the winds for assistance!",TRUE,victim,0,0,TO_ROOM);

    if(IS_AFFECTED(victim, AFF_FLYING))
        return;

    MakeAffect(ch, victim, type, SPELL_WINDWALK, level, 2,
               APPLY_NONE, 0, AFF_FLYING, APPLY_LAST);

    send_to_char("You rise up off the ground.\n\r", victim);
    act("$n rises off the ground.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_water_breath(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if(IS_AFFECTED(victim, AFF_WATERBREATH))
        return;

    MakeAffect(ch, victim, type, SPELL_WATER_BREATH, level, 1,
               APPLY_NONE, 0, AFF_WATERBREATH, APPLY_LAST);

    send_to_char("You make a face like a fish.\n\r",victim);
    act("$n makes a face like a fish.",TRUE,victim,0,0,TO_ROOM);
}

void spell_bless(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(level >= 0);

    if (victim->fighting || 
	affected_by_spell(victim, SPELL_BLESS) ||
	affected_by_spell(victim, SKILL_BLESSING))
        return;

    MakeAffect(ch, victim, type, SPELL_BLESS, level, 1,
               APPLY_SAVING_SPELL, -(max(1, level/10)), 0, APPLY_LAST);

    send_to_char("You feel truly blessed.\n\r", victim);
    act("$n is truly blessed.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_strength(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    int mod;

    assert(victim);
    assert(level >= 0);

    if(affected_by_spell(victim,SPELL_STRENGTH) ||
	affected_by_spell(victim, SKILL_BLESSING)) 
    {
        act("Nothing seems to happen.", FALSE, ch,0,0,TO_CHAR);
        return;
    }

    if (HasClass(victim, CLASS_WARRIOR) ||
            HasClass(victim, CLASS_PALADIN) ||
            HasClass(victim, CLASS_RANGER))
        mod = max(level/6,1);
    else
        mod = max(level/11,1);

    MakeAffect(ch, victim, type, SPELL_STRENGTH, max(level, (byte) 10), 1,
               APPLY_STR, mod, 0, APPLY_LAST);

    act("You feel stronger.", FALSE, victim,0,0,TO_CHAR);
    act("$n seems stronger.\n\r", FALSE, victim, 0, 0, TO_ROOM);
}

void spell_cure_blind(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (!affected_by_spell(victim, SPELL_BLINDNESS))
        return;

    affect_from_char(victim, SPELL_BLINDNESS);

    send_to_char("Your clarity of vision returns.\n\r", victim);
    act("$n's clarity of vision returns.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_remove_curse(SPELL_ARGS) {
    assert(ch && target);

    if(typeid(*target)==typeid(obj_data)) {
        obj_data* obj=(obj_data*) target;
        if(IS_SET(obj->extra_flags, ITEM_NODROP)) {
            REMOVE_BIT(obj->extra_flags, ITEM_NODROP);
            act("$p briefly glows blue for a moment.",
                FALSE, ch, obj, 0, TO_CHAR);
            act("$p briefly glows blue for a moment.",
                FALSE, ch, obj, 0, TO_ROOM);
        } else
            act("$p is not cursed!", FALSE, ch, obj, 0, TO_CHAR);
        return;
    } else {
        assert(typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
    
        int cursed = 0;
        obj_data* eq;

        if(affected_by_spell(victim, SPELL_CURSE) ) {
            affect_from_char(victim, SPELL_CURSE);
            send_to_char("You feel better now.\n\r",victim);
            act("$n is not cursed anymore.",TRUE, victim, 0, 0, TO_ROOM);
            cursed++;
        }

        if(IS_PC(victim)) {
            for(int i = 1 ; i < MAX_WEAR ; ++i) {
                if(((eq = FindObject(victim->equipment[i])) != 0) &&
                        IS_SET(eq->extra_flags, ITEM_NODROP)) {
                    eq = unequip_char(victim, i);
                    act("$p glows with a pink light and $n throws it down.",
                        TRUE, victim, eq, 0, TO_ROOM);
                    act("$p glows with a pink light and you throw it down.",
                        TRUE, victim, eq, 0, TO_CHAR);
                    obj_to_room(eq, victim->in_room);
                    cursed++;
                }
            }

            OBJ_IN_GDLIST(eq, victim->carrying)
            if(IS_SET(eq->extra_flags, ITEM_NODROP)) {
                act("$p glows with a pink light and $n throws it down.",
                    TRUE, victim, eq, 0, TO_ROOM);
                act("$p glows with a pink light and you throw it down.",
                    TRUE, victim, eq, 0, TO_CHAR);
                obj_from_char(eq);
                obj_to_room(eq, victim->in_room);
                cursed++;
            }
            END;
        }

        if(!cursed) {
            if(ch != victim)
                act("$n does not seem to be afflicted.",
                    TRUE, victim, 0, 0, TO_CHAR);
            else
                send_to_char("You do not seem to be afflicted.\n\r", ch);
        }
    }
}

void spell_remove_poison(SPELL_ARGS) {
    assert(ch && target);

    if (typeid(*target)==typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        if ((obj->type_flag == ITEM_DRINKCON) ||
                (obj->type_flag == ITEM_FOOD)) {
            obj->value[3] = 0;
            act("$p steams briefly.",FALSE,ch,obj,0,TO_CHAR);
            act("$p steams briefly.",FALSE,ch,obj,0,TO_ROOM);
        }
        return;
    }
    assert(typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    if(IS_AFFECTED(victim,AFF_POISON)) {
        affect_from_char(victim,SPELL_POISON);

        send_to_char("A pleasant feeling runs through your body.\n\r",victim);
        act("$n looks much healthier.",TRUE, victim, 0, 0, TO_ROOM);
    }

    if(IsDrunk(victim)) {
        victim->conditions[DRUNK] = 0;
        send_to_char("You are no longer drunk.\n\r", victim);
        act("$n stops stumbling around.", TRUE, victim, 0, 0, TO_ROOM);
    }
}

void spell_remove_paralysis(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);

    if (!IS_AFFECTED(victim, AFF_PARALYSIS))
        return;

    bit_affect_from_char(victim, AFF_PARALYSIS);

    send_to_char(
        "A warm feeling penetrates your body and you are able to move again.", victim);
    act("$n is able to move again.",TRUE,victim,0,0,TO_ROOM);
}

/*
 **   requires the sacrifice of 150k coins, victim loses a con point, and
 **   caster is knocked down to 1 hp, 1 mp, 1 mana, and sits for a LONG
 **   time (if a pc)
 */
void spell_resurrection(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(obj_data));
    obj_data* obj = (obj_data*) target;
    obj_data* obj_object;
    char_data* tmp_ch;
    char_data* victim;

    if (!obj)
        return;

    if (!CountFollowers(ch, NULL))
        return;

    if (IS_CORPSE(obj)) {
        if (obj->char_vnum) {	/* corpse is a npc */
            victim = make_mobile(obj->char_vnum, VIRTUAL);

            if(!IS_GOD(ch)) {
                int cost = GET_MAX_LEVEL(victim) * 2000;

                if (GET_GOLD(ch) < cost) {
                    send_to_char(
                        "The gods are not happy with your sacrifice.\n\r",
                        ch);
                    extract_char(victim);
                    return;
                }

                GET_GOLD(ch) -= cost;
            }

            char_to_room(victim, ch->in_room);
            GET_GOLD(victim)=0;
            GET_EXP(victim)=0;
            GET_HIT(victim)=1;
            update_regens(victim, updateHP);
            SET_POS(victim, POSITION_STUNNED);

            act("With mystic power, $n resurrects a corpse.", TRUE, ch,
                0, 0, TO_ROOM);

            act("$N slowly rises from the ground.",
                FALSE, ch, 0, victim, TO_ROOM);

            /*
              should be charmed and follower ch
            */

            if(NewSkillSave(ch, victim, SPELL_RESURRECTION, -7, IMM_CHARM)) {
                do_say(victim, "Thank you very much!", 0);
                GET_HIT(victim) = GET_MAX_HIT(victim) / 2;
                update_regens(victim, updateHP);
                update_pos(victim);
            } else {
                MakeCharmed(ch, victim, level, SPELL_RESURRECTION, -4,
                            FALSE);
            }

            IS_CARRYING_W(victim) = 0;
            IS_CARRYING_N(victim) = 0;

            /*
              take all from corpse, and give to person
            */

            while(!obj->contains.empty()) {
                obj_object = FindObject(obj->contains.back());
                if (obj_object) {
                    obj_from_obj(obj_object);
                    obj_to_char(obj_object, victim);
                } else {
                    print_log("Bad stuff happening in spell_ressurrection with object contents");
                    obj->contains.pop_back();
                }
            }

            /*
              get rid of corpse
            */
            extract_obj(obj);
        } else {			/* corpse is a pc  */
            int	in_game = 0;

            /* find them already playing */
            if((tmp_ch = get_player(NULL, obj->char_name)) != 0)
                in_game = 1;
            else if(!ALLOW_RES_NOT_PLAYING || !(tmp_ch = LoadChar(0, obj->char_name, READ_ALL))) {
                print_log("Ressing non existent char: %s",
                          obj->char_name.data());
                send_to_char("That's doesn't appear to be possible.\n\r", ch);
                return;
            }

            if(!tmp_ch->res_info.valid) {
                send_to_char("The gods like him dead...\n\r", ch);
                goto done;
            }

            if(!IS_GOD(ch) || GET_TRUST(ch) < TRUST_DEMIGOD) {
                if (GET_GOLD(ch) < 150000) {
                    send_to_char(
                        "The gods are not happy with your sacrifice.\n\r",
                        ch);
                    goto done;
                }

                GET_GOLD(ch) -= 150000;
            }

            GET_MANA(ch) = 1;
            GET_MOVE(ch) = 1;
            GET_HIT(ch) = 1;
            update_regens(ch, updateAll);

            SET_POS(ch, POSITION_STUNNED);
            act("$n collapses from the effort!",TRUE, ch, 0, 0, TO_ROOM);
            send_to_char("You collapse from the effort\n\r",ch);

            if(get_raw_con(tmp_ch) <= 3) {
                send_to_char(
                    "The body does not have the strength to be recreated.\n\r", ch);
                goto done;
            }

            tmp_ch->exp = tmp_ch->res_info.exp;
            GET_LEVEL(tmp_ch, (int) tmp_ch->res_info.clss) =
                tmp_ch->res_info.level;
            tmp_ch->res_info.valid = 0;
            SET_MAX_LEVEL(tmp_ch);
            SET_MOB_LEVEL(tmp_ch);
            add_char_to_hero_list(tmp_ch);

            tmp_ch->abilities.con -= 1;
            SaveChar(NULL, tmp_ch, AUTO_RENT, 0);

            act("A clear bell rings throughout the heavens",
                TRUE, ch, 0, 0, TO_CHAR);
            act("A ghostly spirit smiles, and says 'Thank you'",
                TRUE, ch, 0, 0, TO_CHAR);
            act("A clear bell rings throughout the heavens",
                TRUE, ch, 0, 0, TO_ROOM);
            act("A ghostly spirit smiles, and says 'Thank you'",
                TRUE, ch, 0, 0, TO_ROOM);
            act("$p dissappears in the blink of an eye.",
                TRUE, ch, obj, 0, TO_ROOM);
            act("$p dissappears in the blink of an eye.",
                TRUE, ch, obj, 0, TO_ROOM);

            ObjFromCorpse(obj);
            descriptor_data* tmp_desc;
            if(in_game &&
                    (tmp_desc = FindDescriptor(tmp_ch->desc)) &&
                    tmp_desc->connected == CON_PLAYING &&
                    tmp_ch != ch) {
                char_from_room(tmp_ch);
                char_to_room(tmp_ch, ch->in_room);

                send_to_char(
                    "You feel strangely disembodied as your world spins around you.\n\r", tmp_ch);
            }

done:
            if(!in_game)
                extract_char(tmp_ch);
        }
    }
}

void spell_refresh(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = 50 * max(1, level/10);

    use_move(victim, -dam);

    send_to_char("You feel refreshed.\n\r", victim);
    act("$n feels refreshed.",TRUE, victim, 0, 0, TO_ROOM);
}


class SPELL_CLASS(spell_track) : public SpellInfo {
public:
    SPELL_CLASS(spell_track)(const char* name, int skill,
                             int mana, byte* levels)
            : SpellInfo(name, skill, 12, mana,
                        WHILE_STANDING, TAR_SELF_ONLY | TAR_DEFAULT_SELF,
                levels) {}

    void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        assert(ch && victim);
        assert(level >= 0);

        // can't improve on major track
        if(affected_by_spell(victim, SPELL_MAJOR_TRACK))
            return;

        // they're trying to overwrite minor track
        if(affected_by_spell(victim, SPELL_MINOR_TRACK)) {
            // overwrite minor with minor is a no-op
            if(skill == SPELL_MINOR_TRACK)
                return;

            // if they're replacing minor track with major track, nuke
            // the minor tracking first
            affect_from_char(victim, SPELL_MINOR_TRACK);
        }

        MakeAffect(ch, victim, type, skill,
                   level / 10, min_usesmana / 2,
                   APPLY_NONE, 0, 0, APPLY_LAST);

        send_to_char("You feel your awareness grow!\n\r", victim);
        act("$n's eyes become brighter and more alert!",
            FALSE,victim,0,0,TO_NOTVICT);
    }
};
static byte minor_levels[NCLASS] = { 17, 0, 0, 0, 0, 18, 0, 0, 0, 0 };
static SPELL_CLASS(spell_track)
minor_track_register("minor track", SPELL_MINOR_TRACK, 2, minor_levels);

static byte major_levels[NCLASS] = { 37, 0, 0, 0, 0, 38, 0, 0, 0, 0 };
static SPELL_CLASS(spell_track)
major_track_register("major track", SPELL_MAJOR_TRACK, 4, major_levels);


/* really only practical for a poly to cast, but oh well */
void spell_calm(SPELL_ARGS) {
    int i, diff;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    if (victim->fighting)
        return;

    if (!IS_SET(victim->mob_act, ACT_AGGRESSIVE)) {
        act("$N is not aggressive to begin with.",FALSE,ch,0,victim,TO_CHAR);
        return;
    }

    if (GET_MAX_LEVEL(victim)>level ||
            IS_SET(victim->mob_act, ACT_META_AGG)) {
        act("You have no hope of calming $N.",FALSE,ch,0,victim,TO_CHAR);
        return;
    }

    diff=level-GET_MAX_LEVEL(victim)+1;

    for (i=1; i<=diff; i++) {
        if (!saves_spell(victim, SAVING_SPELL, 0)) {
            REMOVE_BIT(victim->mob_act, ACT_AGGRESSIVE);
            send_to_char("You feel much more calm.\n\r", victim);
            act("$n is not aggressive anymore.",TRUE,victim,0,0,TO_ROOM);
            return;
        }
    }

}

void give_feast(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    send_to_char("You partake of a magnificent feast!\n\r", victim);

    if (GET_HIT(victim) < GET_MAX_HIT(victim))
        spell_cure_light(level, ch, type, victim);
    if (GET_MOVE(victim) < GET_MAX_MOVE(victim))
        spell_refresh(level, ch, type, victim);

    if(IsVampire(victim))
        return;

    if (GET_COND(victim, FULL) != -1)
        gain_condition(victim,FULL,24);
    if (GET_COND(victim, THIRST) != -1)
        gain_condition(victim,THIRST,24);
}

void spell_heroes_feast(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch);
    assert(level >= 0);

    if(victim == ch) {
        if (!real_roomp(ch->in_room))
            return;

        CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
        if ((in_group(tch, ch)) && (GET_POS(ch) > POSITION_SLEEPING))
            give_feast(level, ch, type, target);
        END;
    } else
        give_feast(level, ch, type, target);
}

void spell_mount(SPELL_ARGS) {
    int mount=MOUNT_ONE;
    char_data *m;

    assert(ch);
    assert(level >= 0);

    if(summon_check(ch))
        return;

    if (level < 12)
        mount = MOUNT_ONE;
    else if (level < 18)
        mount = MOUNT_ONE + 1;
    else if (level < 24)
        mount = MOUNT_ONE + 2;
    else if(level < 30)
        mount = MOUNT_ONE + 3;
    else if (IS_EVIL(ch))
        mount = MOUNT_EVIL;
    else if (IS_GOOD(ch))
        mount = MOUNT_GOOD;
    else
        mount = MOUNT_NEUT;

    if (!(m=make_mobile(mount, VIRTUAL))) {
        print_log("mount can't find mob #%d", mount);
        send_to_char("This spell is experiencing technical difficulty.\n\r",
                     ch);
        return;
    }

    char_to_room(m, ch->in_room);
    act("In a flash of light, $n appears.", FALSE, m, 0, 0, TO_ROOM);

    if(IsHumanoid(ch)) {
        send_to_char("You hop on your mount's back.\n\r", ch);

        MOUNTED(ch) = m->Ident();
        RIDDEN(m)   = ch->Ident();
    }

    m->exp = 0;
}

/*******************/
/*** item spells ***/
/*******************/

bool can_locate(char_data* ch, obj_data* obj) {
    char_data* vict;

    while(obj) {
        if(IS_SET(obj->extra_flags, ITEM_NO_LOCATE))
            return false;

        if((vict = FindChar(obj->carried_by)) || (vict = FindChar(obj->equipped_by))) {
            if(GET_TRUST(vict) > GET_TRUST(ch))
                return false;
        }

        obj = FindObject(obj->in_obj);
    }

    return true;
}

class SPELL_CLASS(locate_object) : public SpellInfo {
private:
    static byte levels[NCLASS];

public:
    SPELL_CLASS(locate_object)(void)
            : SpellInfo("locate object", SPELL_LOCATE_OBJECT, 12, 20,
                WHILE_STANDING, TAR_IGNORE, levels) {}

    void cast(SPELL_CLASS_CAST_ARGS) {
        obj_data *i;
        int j;
        char name[MAX_INPUT_LENGTH];
        arg = one_argument(arg, name);

        assert(ch);

        j=level>>1;

        EACH_OBJECT(i) {
            if(isname(name, OBJ_NAME(i)) &&
                    CAN_SEE_OBJ(ch, i) &&
                    can_locate(ch, i)) {
                char_data* carrier;
                obj_data* container;
                if((carrier=FindChar(i->carried_by))) {
                    if (strlen(PERS(carrier, ch))>0) {
                        print_ch(ch,"%s carried by %s.\n\r",
                                 OBJ_SHORT(i),PERS(carrier,ch));
                    }
                } else if((carrier=FindChar(i->equipped_by))) {
                    if (strlen(PERS(carrier, ch))>0) {
                        print_ch(ch,"%s equipped by %s.\n\r",
                                 OBJ_SHORT(i),PERS(carrier,ch));
                    }
                } else if ((container=FindObject(i->in_obj))) {
                    print_ch(ch,"%s in %s.\n\r",
                             OBJ_SHORT(i), OBJ_SHORT(container));
                } else {
                    print_ch(ch,"%s in %s.\n\r",OBJ_SHORT(i),
                             (i->in_room == NOWHERE ?
                              "use but uncertain." :
                              real_roomp(i->in_room)->name.data()));
                }
                if(--j <= 0)
                    break;
            }
        }
        END;

        if(j<=0)
            send_to_char("You are very confused.\n\r",ch);
        if(j==level>>1)
            send_to_char("No such object.\n\r",ch);
    }
};
REGISTER_SPELL(locate_object,  0, 36, 0, 0, 0, 0, 0, 0, 0, 0);

void spell_enchant_weapon(SPELL_ARGS) {
    int i;
    assert(target && typeid(*target)==typeid(obj_data));
    obj_data* obj = (obj_data*) target;

    assert(ch && obj);
    assert(MAX_OBJ_AFFECT >= 1);

    if (GET_ITEM_TYPE(obj) != ITEM_WEAPON) {
        send_to_char("You can't enchant that!\n\r", ch);
        return;
    }

    if (IS_SET(obj->extra_flags, ITEM_MAGIC)) {
        send_to_char("This weapon is already enchanted!\n\r", ch);
        return;
    }

    /* make sure there is a free slot */
    i=getFreeAffSlot(obj);
    if (i==-1) {
        send_to_char("This weapon already has too many effects!\n\r", ch);
        return;
    }

    SET_BIT(obj->extra_flags, ITEM_MAGIC);

    obj->affected[i].location = APPLY_HITNDAM;
    obj->affected[i].modifier = 1;
    if (level > 20)
        obj->affected[i].modifier += 1;
    if (level > 40)
        obj->affected[i].modifier += 1;
    if (IS_GOD(ch))
        obj->affected[i].modifier += 1;
    if (GET_TRUST(ch) >= TRUST_IMP)
        obj->affected[i].modifier += 1;

    if (IS_GOOD(ch)) {
        SET_BIT(obj->rest_flags, REST_ANTI_EVIL);
        act("$p glows briefly with a light aura!",FALSE,ch,obj,0,TO_CHAR);
        act("$p glows briefly with a light aura!",TRUE,ch,obj,0,TO_ROOM);
    } else if (IS_EVIL(ch)) {
        SET_BIT(obj->rest_flags, REST_ANTI_GOOD);
        act("$p glows briefly with a dark aura!",FALSE,ch,obj,0,TO_CHAR);
        act("$p glows briefly with a dark aura!",TRUE,ch,obj,0,TO_ROOM);
    } else {
        act("$p glows for a brief moment!",FALSE,ch,obj,0,TO_CHAR);
        act("$p glows for a brief moment!",TRUE,ch,obj,0,TO_ROOM);
    }
}

/*****************************/
/*** misc offensive spells ***/
/*****************************/

void blindness_stuff(SPELL_ARGS, int spellNo) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_BLINDNESS))
        return;

    if (saves_spell(victim,SAVING_SPELL,0))
        return;

    MakeAffect(ch, victim, type, spellNo, 10, 1,
               APPLY_HITROLL, -max(level/10, 1), AFF_BLIND, APPLY_LAST);

    send_to_char("You have been blinded!\n\r", victim);
    act("$n seems to be blinded!", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_blindness(SPELL_ARGS) {
    blindness_stuff(level, ch, type, target, SPELL_BLINDNESS);
}

void spell_sunray(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);
    dam = 0;

    if (!OUTSIDE(ch)) {
        send_to_char("You must be outdoors to call upon the sun.\n\r",ch);
        return;
    }

    room_data* rp = real_roomp(ch->in_room);

    if((weather_info.sunlight == SUN_DARK) ||
            (weather_info.sky != SKY_CLOUDLESS &&
             weather_info.sky != SKY_CLOUDY) ||
            (rp == 0) ||
            IS_SET(rp->room_flags, DARK)) {
        send_to_char("The sun is not out to help you.\n\r",ch);
        return;
    }

    send_to_char("You call upon the sun for assistance!\n\r",ch);
    act("$n calls upon the sun for assistance!",TRUE,ch,0,0,TO_ROOM);

    blindness_stuff(level, ch, type, target, SPELL_SUNRAY);

    if(IsUndead(victim)) {
        dam = level * 4;
        damage(ch, victim, dam, SPELL_SUNRAY, NULL);
    }
}

void spell_paralyze(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);

    if (IS_AFFECTED(victim, AFF_PARALYSIS))
        return;

    if (IsUndead(victim))
        return;

    if (NewSkillSave(ch, victim, SPELL_PARALYSIS, 0, IMM_HOLD))
        return;

    act("Your limbs freeze in place!",FALSE,victim,0,0,TO_CHAR);
    act("$n is paralyzed!",TRUE,victim,0,0,TO_ROOM);

    stun_opponent(ch, victim, SPELL_PARALYSIS, 0, 0);
}

void spell_curse(SPELL_ARGS) {
    assert(ch && target);
    assert(level >= 0);

    if (typeid(*target)==typeid(obj_data)) {
        obj_data* obj = (obj_data*) target;
        SET_BIT(obj->extra_flags, ITEM_NODROP);
        act("$p briefly glows with a red aura.", FALSE, ch, obj, 0, TO_CHAR);
        act("$p briefly glows with a red aura.", TRUE, ch, obj, 0, TO_ROOM);
        return;
    }
    assert(typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    if (affected_by_spell(victim, SPELL_CURSE))
        return;

    if (saves_spell(victim, SAVING_SPELL, 0))
        return;

    MakeAffect(ch, victim, type, SPELL_CURSE, 10, 1,
               APPLY_SAVING_SPELL, max(level/10, 1), 0, APPLY_LAST);

    send_to_char("You feel very uncomfortable!\n\r", victim);
    act("$n is cursed!", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_faerie_fire (SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_FAERIE_FIRE))
        return;

    if (saves_spell(victim, SAVING_SPELL, 0))
        return;

    MakeAffect(ch, victim, 0, SPELL_FAERIE_FIRE, 10, 1,
               APPLY_AC, 10 + level, 0, APPLY_LAST);

    send_to_char("You are briefly surrounded by a redish glow!\n\r",victim);
    act("$n is briefly surrounded by a redish glow!",TRUE,victim,0,0,TO_ROOM);
}

void spell_faerie_fog (SPELL_ARGS) {
    int found;

    assert(ch);
    assert(level >= 0);

    if (!real_roomp(ch->in_room))
        return;

    send_to_char("A redish glowing fog envelops the area.\n\r",ch);
    act("A redish glowing fog envelops the area.",FALSE,ch,0,0,TO_ROOM);

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (!in_group(tch, ch) && !IS_IMMORTAL(tch)) {
        found=FALSE;
        if (affected_by_spell(tch,SPELL_INVISIBLE)) {
            affect_from_char(tch,SPELL_INVISIBLE);
            found=TRUE;
        }
        if (IS_AFFECTED(tch, AFF_INVISIBLE)) {
            REMOVE_BIT(tch->affected_by, AFF_INVISIBLE);
            found=TRUE;
        }
        if (affected_by_spell(tch,SKILL_CHAMELEON)) {
            affect_from_char(tch,SKILL_CHAMELEON);
            found=TRUE;
        }
        if (affected_by_spell(tch,SKILL_CAMOUFLAGE)) {
            affect_from_char(tch,SKILL_CAMOUFLAGE);
            found=TRUE;
        }
        if (IS_AFFECTED(tch, AFF_HIDE)) {
            REMOVE_BIT(tch->affected_by, AFF_HIDE);
            found=TRUE;
        }
        if (affected_by_spell(tch,SKILL_SNEAK)) {
            affect_from_char(tch,SKILL_SNEAK);
            found=TRUE;
        }
        if (IS_AFFECTED(tch, AFF_SNEAK)) {
            REMOVE_BIT(tch->affected_by, AFF_SNEAK);
            found=TRUE;
        }
        if (found)
            send_to_char("You are revealed!\n\r", tch);
        act("$n is revealed!",TRUE,tch,0,0,TO_ROOM);
    }
    END;
}

void spell_weakness(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    if (affected_by_spell(victim,SPELL_WEAKNESS))
        return;

    if (saves_spell(victim, SAVING_SPELL, 0))
        return;

    MakeAffect(ch, victim, type, SPELL_WEAKNESS, 10, 1,
               APPLY_STR, -max(1, level / 10), 0, APPLY_LAST);

    send_to_char("You feel weakened!\n\r",victim);
    act("$n is weakened!",TRUE, victim, 0, 0, TO_ROOM);
}

void spell_web(SPELL_ARGS) {
    int dam;
    list<affected_type*>::iterator aff;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 3);

    if (saves_spell(victim, SAVING_SPELL, IMM_HOLD))
        dam /= 2;

    if(affected_by_spell(victim, SPELL_WEB)) {
        dam /= 2;
        for(aff = victim->affected.begin(); aff != victim->affected.end(); aff++)
            if((*aff)->type() == SPELL_WEB)
                (*aff)->modifier(0, (*aff)->modifier(0) - dam / 2);
    } else
        MakeAffect(ch, victim, type, SPELL_WEB, level, 2,
                   APPLY_MOVE, -dam / 2, 0,
                   APPLY_SUSC, IMM_FIRE, 0,
                   APPLY_SPEED, -1, 0,
                   APPLY_LAST);

    use_move(victim, dam);

    send_to_char("You are encased in a sticky webbing!\n\r",victim);
    act("$n is encased in a sticky webbing!",TRUE,victim,0,0,TO_ROOM);
}

class SPELL_CLASS(sleep) : public SpellInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(sleep)(void)
            : SpellInfo(
                "sleep", SPELL_SLEEP, 12, 15,
                WHILE_STANDING,
                TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_SELF_NONO,
                levels
    ) {}

    void do_spell(SPELL_ARGS) {
        if(type == SPELL_TYPE_SONG || type == SPELL_TYPE_STAFF)
            do_area_attack(level, ch, type);
        else
            SpellInfo::do_spell(level, ch, type, target);
    }

    void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        assert(ch && victim);
        assert(level >= 0);

        if (GET_POS(victim)<=POSITION_SLEEPING)
            return;

        if(IS_PC(ch) && IS_PC(victim))
            print_log("%s sleeping %s in %d",
                      GET_REAL_NAME(ch), GET_REAL_NAME(victim),
                      victim->in_room);

        if(saves_spell(victim, SAVING_SPELL, IMM_SLEEP))
            return;

        MakeAffect(ch, victim, type, SPELL_SLEEP, min(5, level), 0,
                   APPLY_NONE, 0, AFF_SLEEP, APPLY_LAST);

        send_to_char("You suddenly feel very sleepy... zzz...\n\r",victim);
        act("$n lets out a big yawn and goes to sleep.",
            TRUE,victim,0,0,TO_ROOM);
        victim->position=POSITION_SLEEPING;
    }

    /* smart mob procs */
    int logic(char_data *ch, char_data *vict) {
        if (GET_POS(ch)>=POSITION_STANDING)
            return (logic_saves(vict, SAVING_SPELL, IMM_SLEEP));
        return (0);
    }

    void pre_call(char_data *ch, char_data *vict) {
        act("With a soothing and relaxed voice, $n utters the word 'sleep'.",
            TRUE, ch, 0, 0, TO_ROOM);
        spell(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
    }
};
REGISTER_SPELL(sleep, 4, 0, 0, 0, 0, 0, 4, 0, 0, 0);

/**********************/
/*** healing spells ***/
/**********************/

void spell_cure_light(SPELL_ARGS) {
    int healpoints;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim);
    assert(level >= 0);

    healpoints = dice(3,4);

    if(IsUndead(victim))
        healpoints /= 2;

    use_hp(victim, -healpoints);

    update_pos(victim);

    send_to_char("You feel a little better.\n\r", victim);
    act("$n feels a little better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_cure_serious(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if(IsUndead(victim))
        use_hp(victim, -13);
    else
        use_hp(victim, -25);

    update_pos(victim);

    send_to_char("You feel better.\n\r", victim);
    act("$n feels better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_cure_critic(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if(IsUndead(victim))
        use_hp(victim, -25);
    else
        use_hp(victim, -50);

    update_pos(victim);

    send_to_char("You feel much better.\n\r", victim);
    act("$n feels much better.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_heal(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);

    spell_cure_blind(level, ch, type, target);
    spell_remove_poison(level, ch, type, target);

    if(IsUndead(victim))
        use_hp(victim, -50);
    else
        use_hp(victim, -100);

    update_pos(victim);

    send_to_char("A warm feeling fills your body.\n\r", victim);
    act("$n is healed.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_regen(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IS_AFFECTED(victim, AFF_REGENERATE))
        return;

    send_to_char("You feel a regenerative force enter your body.\n\r", victim);
    act("A regenerative force is channeled into $n.",TRUE,victim,0,0,TO_ROOM);

    MakeAffect(ch, victim, type, SPELL_REGEN, 3, 15,
               APPLY_NONE, 0, AFF_REGENERATE, APPLY_LAST);

    update_regens(victim, updateAll);
}

void spell_empathic_heal(SPELL_ARGS) {
    int max_heal, reqd_heal, will_heal;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    max_heal=GET_HIT(ch)-1;

    if (max_heal<10) {
        send_to_char("You cannot possibly assist in your condition!\n\r",ch);
        return;
    }

    reqd_heal=GET_MAX_HIT(victim)-GET_HIT(victim);
    if (reqd_heal>max_heal)
        will_heal=max_heal;
    else
        will_heal=reqd_heal;

    if(will_heal <= 0) {
        send_to_char("You can't help them.\n\r", ch);
        return;
    }

    send_to_char("Healing power courses through you.\n\r",victim);
    act("$n uses empathic heal on $N.", TRUE, ch, 0, victim, TO_ROOM);
    act("You use empathic healing to aid $N.", FALSE, ch, 0, victim, TO_CHAR);

    if(IsUndead(victim))
        use_hp(victim, -will_heal / 2);
    else
        use_hp(victim, -will_heal);

    spell_cure_blind(level, ch, type, victim);
    spell_remove_poison(level, ch, type, victim);
    update_pos(victim);

    if (!IS_IMMORTAL(ch)) {
        use_hp(ch, will_heal);
        if (GET_HIT(ch)<200) {
            act("You collapse from the great physical and mental effort of healing.",FALSE, ch, 0, 0, TO_CHAR);
            act("$n collapses from the great physical and mental effort of healing.", TRUE, ch, 0, 0, TO_ROOM);
            WAIT_STATE(ch, PULSE_VIOLENCE*6);
            ch->position = POSITION_STUNNED;
        }
    }

    if(ch != victim) {
        if(IS_GOOD(victim) || IS_NEUTRAL(victim)) {
            GET_ALIGNMENT(ch) += (30 * will_heal) / GET_MAX_HIT(ch);
            if(GET_ALIGNMENT(ch) > 1000)
                GET_ALIGNMENT(ch) = 1000;
        } else if(IS_EVIL(victim)) {
            GET_ALIGNMENT(ch) -= (30 * will_heal) / GET_MAX_HIT(ch);
            if(GET_ALIGNMENT(ch) < -1000)
                GET_ALIGNMENT(ch) = -1000;
        }
    }
}

/****************************************/
/*** transportation and summon spells ***/
/****************************************/


void spell_astral_walk(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);

    if(ch == victim) {
        send_to_char("POOF!  You're there!\n\r", ch);
        return;
    }

    if(!travel_check(ch, victim)) {
        send_to_char("You failed.\n\r", ch);
        return;
    }

    act("$n opens a rift in space and steps in!!",TRUE,ch,0,0,TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, victim->in_room);
    act("You are blinded for a moment as $n appears in a flash of light!",TRUE,ch,0,0,TO_ROOM);
    do_look(ch, "",15);
}

void spell_word_of_recall(SPELL_ARGS) {
    int location;
    room_data* rp;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch);

    if (!IS_PC(victim)) {
        send_to_char("Monsters cannot recall!\n\r", victim);
        return;
    }

    if(!(location = GET_HOME(victim)) || !real_roomp(location))
        location = ROOM_RECALL;

    if ((rp = real_roomp(location)) == NULL) {
        send_to_char("You are completely lost!\n\r", victim);
        return;
    }

    if((IS_SET(rp->room_flags, IMMORT_RM) && !IS_GOD(ch)) ||
            (IS_SET(rp->room_flags, GOD_RM) && GET_TRUST(ch) < TRUST_LORD)) {
        send_to_char("An unknown force keeps you where you are.\n\r", victim);
        return;
    }

    if(!(rp = real_roomp(victim->in_room)) || IS_SET(rp->room_flags, NO_RECALL)) {
        send_to_char("An unknown force keeps you here.\n\r", victim);
        return;
    }

    if(MOUNTED(victim)) {
        send_to_char("Better get off this beast first.\n\r", victim);
        return;
    }

    if(RIDDEN(victim)) {
        send_to_char("Better lose the deadweight first.\n\r", victim);
        return;
    }

    act("$n disappears in a puff of smoke!", TRUE, victim, 0, 0, TO_ROOM);
    char_from_room(victim);
    char_to_room(victim, location);
    act("$n suddenly appears in a puff of smoke!", TRUE, victim, 0, 0, TO_ROOM);
    do_look(victim, "",15);
}

void spell_nature_walk(SPELL_ARGS) {
    room_data *rp;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);

    if(ch == victim) {
        send_to_char("POOF!  You're there!\n\r", ch);
        return;
    }

    if (!wilderness(ch)) {
        send_to_char("You must be outdoors to go on a nature walk.\n\r",ch);
        return;
    }

    rp = real_roomp(victim->in_room);
    if (!wilderness(victim)) {
        send_to_char("You cannot walk there since it is not outdoors.\n\r",ch);
        return;
    }

    if(!travel_check(ch, victim)) {
        send_to_char("You failed.\n\r", ch);
        return;
    }

    act("Nature comes to the assistance of $n and whisks them away!",
        TRUE,ch,0,0,TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, victim->in_room);

    act("You feel a rush of wind as $n suddenly appears!",TRUE,ch,0,0,TO_ROOM);
    do_look(ch, "",15);
}

void spell_teleport(SPELL_ARGS) {
    int to_room;
    room_data *room;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);

    if (victim != ch) {
        if (saves_spell(victim,SAVING_SPELL, IMM_HOLD) || IS_IMMORTAL(victim)) {
            send_to_char("Your spell has no effect.\n\r",ch);
            return;
        } else
            send_to_char("You feel momentarily disoriented.\n\r",victim);
    } else
        victim = ch;		/* the caster is the actual target then */

    if(!(room = real_roomp(ch->in_room)) ||
            IS_SET(room->room_flags, NO_TRAVEL_OUT)) {
        send_to_char("Nothing happens.\n\r", ch);
        return;
    }

    /*** find a non-private room to dump them in ***/
    do {
        to_room = number(0, top_of_world);
        room = real_roomp(to_room);
    } while (!room || IS_SET(room->room_flags, NO_TRAVEL_IN));

    act("$n slowly fades out of existence.", TRUE, victim,0,0,TO_ROOM);
    char_from_room(victim);
    char_to_room(victim, to_room);

    act("$n slowly fades in to existence.", TRUE, victim,0,0,TO_ROOM);
    do_look(victim, "", 0);

    if (IS_SET(real_roomp(to_room)->room_flags, DEATH) &&
            !IS_IMMORTAL(victim))
        do_death_trap(victim);
}

void spell_summon(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);

    if (victim->in_room == NOWHERE) {
        send_to_char("You failed.\n\r", ch);
        return;
    }

    if(!travel_check(victim, ch)) {
        send_to_char("An unseen presence in the room stops you from calling others here.\n\r", ch);
        return;
    }

    if (IS_PC(victim) && !IS_IMMORTAL(victim))
        RawSummon(victim, ch);
}

void RawSummon(char_data *victim, char_data *ch) {
    obj_data* obj;
    int j;

    if (IS_IMMORTAL(victim)) {
        send_to_char("You failed.\n\r", ch);
        return;
    }

    if(NewSkillSave(ch, victim, SPELL_SUMMON, 0, IMM_HOLD)) {
        send_to_char("You failed.\n\r", ch);
        return;
    }

    if(!IS_PC(victim)) {
        if(GET_MAX_LEVEL(victim) > (GET_MAX_LEVEL(ch) + 3)) {
            /*** destroy any items the mob has on them ***/
            act("$N struggles violently, and all of $S items are destroyed!",
                TRUE,ch,0,victim,TO_CHAR);

            for (j=1; j<MAX_WEAR; j++) {
                if (victim->equipment[j]) {
                    obj=unequip_char(victim, j);
                    extract_obj(obj);
                }
            }

            OBJ_IN_GDLIST(obj, victim->carrying)
            obj_from_char(obj);
            extract_obj(obj);
            END;

            /* our mob is not happy being summoned by such a lowly mortal */
            AddHated(victim, ch);
        }

        if(IS_SET(victim->mob_act, ACT_AGGRESSIVE) ||
                IS_SET(victim->mob_act, ACT_META_AGG)) {
            print_log("%s summoned aggressive : %s",
                      GET_IDENT(ch), GET_NAME(victim));
        }
    }

    if(!IS_PC(ch) && !IS_IMMORTAL(ch)) {
        send_to_char("A wave of nausea overcomes you.  You collapse!\n\r",ch);
        WAIT_STATE(ch, PULSE_VIOLENCE*6);
        use_hp(ch, number(1, 10) * 2);
        if (GET_HIT(ch) < 0)
            GET_HIT(ch) = 0;
        SET_POS(ch, POSITION_STUNNED);
    }

    act("$n disappears suddenly.",TRUE,victim,0,0,TO_ROOM);
    char_from_room(victim);

    char_to_room(victim, ch->in_room);
    act("$n arrives suddenly.",TRUE,victim,0,0,TO_ROOM);
    act("$n has summoned you!",FALSE,ch,0,victim,TO_VICT);
    do_look(victim,"",15);
}

/***********************/
/*** follower spells ***/
/***********************/

void fix_mob_bits(char_data *mob) {
    /* remove any nasty bits the pet may have set */
    if (IS_SET(mob->mob_act, ACT_AGGRESSIVE))
        REMOVE_BIT(mob->mob_act, ACT_AGGRESSIVE);
    if (IS_SET(mob->mob_act, ACT_META_AGG))
        REMOVE_BIT(mob->mob_act, ACT_META_AGG);
    if (!IS_SET(mob->mob_act, ACT_SENTINEL))
        SET_BIT(mob->mob_act, ACT_SENTINEL);
}

void spell_animate_dead(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(obj_data));
    obj_data* corpse = (obj_data*) target;
    char_data *mob;
    obj_data *obj_object;
    char buf[MAX_STRING_LENGTH];
    room_data* room;

    /* make sure it's a corpse */
    if (!IS_CORPSE(corpse)) {
        send_to_char("That is not a corpse!\n\r",ch);
        return;
    }

    if(!CountFollowers(ch, NULL))
        return;

    // take an alignment hit
    ch->alignment = max(-1000, ch->alignment - 25);
    equip_align_update(ch);

    if((room = real_roomp(ch->in_room)) &&
            IS_SET(room->room_flags, SACRED)) {
        send_to_char("Your evil powers just don't seem to hack it here.\n\r",
                     ch);
        return;
    }

    /* load up a zombie and set some things on it */
    if(!(mob=make_mobile(ZOMBIE_PET, VIRTUAL))) {
        log ("screwup in animate dead.");
        send_to_char("This spell is experiencing technical difficulty.\n\r",
                     ch);
        return;
    }

    act("With mystic power, $n animates a corpse.",TRUE,ch,0,0,TO_ROOM);
    act("$N slowly rises from the ground.", TRUE, ch, 0, mob, TO_ROOM);

    char_to_room(mob, ch->in_room);

    snprintf(buf, sizeof(buf),
             "%s is here, slowly animating\n\r",OBJ_SHORT(corpse));
    mob->long_descr = buf;

    mob->max_hit = dice((level+1),8);
    mob->hit = (int)(mob->max_hit/2);
    mob->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
    SET_MAX_LEVEL(mob);
    SET_MOB_LEVEL(mob);
    mob->exp = 0;

    GET_RACE(mob) = RACE_UNDEAD;
    mob->sex = 0;

    // Level Dependence so recheck.
    SetRacialAttribs(mob);

    MakeCharmed(ch, mob, level, SPELL_ANIMATE_DEAD, -4, TRUE);

    /* transfer items from the corpse to the zombie */
    IS_CARRYING_W(mob) = 0;
    IS_CARRYING_N(mob) = 0;
    while(!corpse->contains.empty()) {
        obj_object = FindObject(corpse->contains.back());
        if (obj_object) {
            obj_from_obj(obj_object);
            obj_to_char(obj_object, mob);
        } else {
            print_log("Bad things happening with object contents in spell_animate_dead");
            corpse->contains.pop_back();
        }
    }

    /* get rid of corpse */
    corpse->char_vnum = 0; // prevent zombification
    extract_obj(corpse);
}

void spell_possession(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(obj_data));
    obj_data* corpse = (obj_data*) target;
    char_data *mob;
    obj_data *obj_object;
    char buf[256];
    room_data* room;

    /* make sure it's a corpse */
    if (!IS_CORPSE(corpse)) {
        send_to_char("That is not a corpse!\n\r",ch);
        return;
    }

    if(!CountFollowers(ch, NULL))
        return;

    // take an alignment hit
    ch->alignment = max(-1000, ch->alignment - 50);
    equip_align_update(ch);

    if((room = real_roomp(ch->in_room)) &&
            IS_SET(room->room_flags, SACRED)) {
        send_to_char("Your evil powers just don't seem to hack it here.\n\r",
                     ch);
        return;
    }

    /* load up a possessor and set some things on it */
    if(!(mob=make_mobile(POSSESS_PET, VIRTUAL))) {
        log ("screwup in possession.");
        send_to_char("This spell is experiencing technical difficulty.\n\r",
                     ch);
        return;
    }

    act("$n summons a spirit from another plane to possess the corpse.",
        TRUE,ch,0,0,TO_ROOM);
    act("$N rises and lets out a furiously insane shriek.",
        FALSE,ch,0,mob,TO_ROOM);

    char_to_room(mob, ch->in_room);

    snprintf(buf, sizeof(buf),
             "%s is here, grinning evilly\n\r",OBJ_SHORT(corpse));
    mob->long_descr = buf;

    mob->alignment = min(mob->alignment, -750);
    mob->max_hit = dice((level+1),16);
    mob->hit = mob->max_hit/2; /* one half hp to start */
    mob->hitroll=mob->damroll=GET_MAX_LEVEL(ch)/5;
    mob->damnodice=mob->damsizedice=GET_MAX_LEVEL(ch)/10;
    mob->mult_att=max(1, GET_MAX_LEVEL(ch)/10);
    mob->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
    mob->max_level = GET_MAX_LEVEL(ch);
    mob->exp = 0;

    // level dependence so redone.
    SetRacialAttribs(mob);

    GET_RACE(mob) = RACE_UNDEAD;
    mob->sex = 0;

    MakeCharmed(ch, mob, level, SPELL_POSSESSION, -4, TRUE);

    /* transfer items from the corpse to the possesser */
    IS_CARRYING_W(mob) = 0;
    IS_CARRYING_N(mob) = 0;
    while(!corpse->contains.empty()) {
        obj_object = FindObject(corpse->contains.back());
        if (obj_object) {
            obj_from_obj(obj_object);
            obj_to_char(obj_object, mob);
        } else {
            print_log("Bad things happening in spell_possession with corpse contents");
            corpse->contains.pop_back();
        }
    }

    /* get rid of corpse */
    extract_obj(corpse);
}

void spell_golem(SPELL_ARGS) {
    char_data *gol;
    obj_data *helm, *jacket, *leggings, *sleeves, *gloves, *boots;

    room_data *rp;
    int armor, count=0;

    if (!wilderness(ch)) {
        send_to_char("You have to be in the wilderness to use mother nature's creation power!\n\r", ch);
        return;
    }

    helm=jacket=leggings=sleeves=gloves=boots=0;
    rp=real_roomp(ch->in_room);

    OBJ_IN_GDLIST(o, rp->contents)
    if (ITEM_TYPE(o) == ITEM_ARMOR) {
        if (IS_SET(o->wear_flags, ITEM_WEAR_HEAD)) {
            if (!helm) {
                count++;
                helm = o;
                continue;/* next item */
            }
        }
        if (IS_SET(o->wear_flags, ITEM_WEAR_FEET)) {
            if (!boots) {
                count++;
                boots = o;
                continue;/* next item */
            }
        }
        if (IS_SET(o->wear_flags, ITEM_WEAR_BODY)) {
            if (!jacket) {
                count++;
                jacket = o;
                continue;/* next item */
            }
        }
        if (IS_SET(o->wear_flags, ITEM_WEAR_LEGS)) {
            if (!leggings) {
                count++;
                leggings = o;
                continue;/* next item */
            }
        }
        if (IS_SET(o->wear_flags, ITEM_WEAR_ARMS)) {
            if (!sleeves) {
                count++;
                sleeves = o;
                continue;/* next item */
            }
        }
        if (IS_SET(o->wear_flags, ITEM_WEAR_HANDS)) {
            if (!gloves) {
                count++;
                gloves = o;
                continue;/* next item */
            }
        }
    }
    END;

    if (!boots || !sleeves || !gloves || !helm || !jacket || !leggings) {
        send_to_char("You don't have all the correct pieces of armor!\n\r", ch);
        return;
    }

    if(!(gol=make_mobile(GOLEM, VIRTUAL))) {
        log ("screwup in golem.");
        send_to_char("This spell is experiencing technical difficulty.\n\r",ch);
        return;
    }
    char_to_room(gol, ch->in_room);

    /* add up the armor values in the pieces */
    armor = boots->value[0] + helm->value[0] +
            gloves->value[0] + (leggings->value[0]*2) +
            (sleeves->value[0]*2) + (jacket->value[0]*3);

    gol->armor -= armor;
    gol->max_hit=gol->hit=dice(armor/5, GET_MAX_LEVEL(ch));
    gol->hitroll=gol->damroll=armor/10;
    gol->damnodice=gol->damsizedice=GET_MAX_LEVEL(ch)/10;
    gol->mult_att=max(1, GET_MAX_LEVEL(ch)/15);
    gol->level[WARRIOR_LEVEL_IND]=GET_MAX_LEVEL(ch);
    gol->exp = 0;
    SET_MAX_LEVEL(gol);
    SET_MOB_LEVEL(gol);
    SetRacialAttribs(gol);

    act("$n waves $s hands over a pile of armor on the ground...",TRUE,ch,0,0,TO_ROOM);
    act("You wave your hands over a pile of armor...", TRUE, ch, 0, 0, TO_CHAR);
    act("The armor flys together to form a humanoid figure!",TRUE,ch,0,0,TO_ROOM);
    act("$N is quickly assembled from the pieces of armor!",TRUE,ch,0,gol,TO_CHAR);

    AddAffects(gol,boots);
    AddAffects(gol,gloves);
    AddAffects(gol,jacket);
    AddAffects(gol,sleeves);
    AddAffects(gol,leggings);
    AddAffects(gol,helm);
    extract_obj(helm);
    extract_obj(boots);
    extract_obj(gloves);
    extract_obj(leggings);
    extract_obj(sleeves);
    extract_obj(jacket);

    fix_mob_bits(gol);

    MakeCharmed(ch, gol, level, SPELL_GOLEM, -4, TRUE);
}

void spell_charm(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);

    if (victim == ch) {
        send_to_char("You like yourself even better!\n\r", ch);
        return;
    }

    if (IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("They are already charmed!\n\r", ch);
        return;
    }

    if (GET_POS(victim)<=POSITION_SLEEPING) {
        send_to_char("They are not paying any attention to you.\n\r", ch);
        return;
    }

    if (circle_follow(victim, ch)) {
        send_to_char("Sorry, following in circles cannot be allowed.\n\r", ch);
        return;
    }

    if(!CountFollowers(ch, victim))
        return;

    if(check_peaceful(ch, "It's way too serene here for that.\n\r"))
        return;

    if(NewSkillSave(ch, victim, SPELL_CHARM, 0, IMM_CHARM)) {
        if(!IS_PC(victim) && !NewSkillSave(victim, ch, 0, 0, 0)) {
            act("You fail to charm the now angry $N!",FALSE,ch,0,victim,TO_CHAR);
            act("You are angered by $n's attempt to charm you!",TRUE,ch,0,victim,TO_VICT);
            act("$n fails to charm the now angry $N!",TRUE,ch,0,victim,TO_ROOM);
            AddHated(victim, ch);
            StartFight(ch, victim, 0, true);
        } else {
            act("You fail to charm $N.",FALSE,ch,0,victim,TO_CHAR);
            act("$n attempts to charm you.",TRUE,ch,0,victim,TO_VICT);
            act("$n fails to charm $N.",TRUE,ch,0,victim,TO_ROOM);
        }
        return;
    }

    act("You are just overwhelmed by $n's charming personality.",FALSE,ch,0,victim,TO_VICT);
    act("$n is just charmed to pieces.", FALSE, victim, 0, 0, TO_ROOM);

    MakeCharmed(ch, victim, level, SPELL_CHARM, 0, FALSE);
}

/**************************/
/*** electricity spells ***/
/**************************/

void spell_shocking_grasp(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = level + dice(1, 8);
    if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
        dam /=2;
    damage(ch, victim, dam, SPELL_SHOCKING_GRASP, NULL);
}

void spell_electrocute(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 6);
    if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
        dam /=2;
    damage(ch, victim, dam, SPELL_ELECTROCUTE, NULL);
}

void spell_electric_fire(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 9);
    if (saves_spell(victim, SAVING_SPELL, IMM_ELEC))
        dam /=2;
    damage(ch, victim, dam, SPELL_ELECTRIC_FIRE, NULL);
}

void spell_chain_electrocution(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = dice(level, 9);
    area_affect (level, dam, ch, SPELL_CHAIN_ELECTROCUTION, IMM_ELEC,
                 "Blinding bursts of electricity fly wildly everywhere!",
                 "You hear the loud crackle of intense electricity nearby!");
}

/*******************/
/*** fire spells ***/
/*******************/

int fire_affect(char_data *ch, char_data *target, int dam) {
    if(affected_by_spell(target, SPELL_WEB)) {
        affect_from_char(target, SPELL_WEB);
        act("$N howls in pain as their webbing is incinerated about them!",
            FALSE,ch,0,target,TO_NOTVICT);
        act("Your flames incinerate the webbing surrounding $N!",
            FALSE,ch,0,target,TO_CHAR);
        act("$n's flames incinerate the webbing surrounding you!",
            FALSE,ch,0,target,TO_VICT);

        // do 20% more damage
        return dam * 120 / 100;
    }

    return dam;
}

void spell_burning_hands(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 6);
    dam = fire_affect(ch, victim, dam);

    damage(ch, victim, dam, SPELL_BURNING_HANDS, NULL);
}

void spell_fire_wind(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 9);
    dam = fire_affect(ch, victim, dam);
    damage(ch, victim, dam, SPELL_FIRE_WIND, NULL);
}

void spell_flamestrike(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 12);
    dam = fire_affect(ch, victim, dam);
    damage(ch, victim, dam, SPELL_FLAMESTRIKE, NULL);
}

void spell_fireball(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 15);
    dam = fire_affect(ch, victim, dam);
    damage(ch, victim, dam, SPELL_FIREBALL, NULL);
}

void spell_lava_storm(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = dice(level, 15);
    area_affect (level, dam, ch, SPELL_LAVA_STORM, IMM_FIRE,
                 "The skies rain molten rock!",
                 "You feel a blast of hot air as the temperature rises dramatically!");
}

/*******************/
/*** cold spells ***/
/*******************/

void spell_chill_touch(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 3);
    if(!damage(ch, victim, dam, SPELL_CHILL_TOUCH, NULL))
        cold_effect (level, victim);
}

void spell_frost_cloud(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim && ch);
    assert(level >= 0);

    dam = dice(level, 6);
    if(!damage(ch, victim, dam, SPELL_FROST_CLOUD, NULL))
        cold_effect (level, victim);
}

void spell_ice_storm(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = dice(level, 6);
    area_affect (level, dam, ch, SPELL_ICE_STORM, IMM_COLD,
                 "The air freezes as the surroundings are blasted with ice!",
                 "You feel a blast of cold air as the temperature drops dramatically!");
}

/*********************/
/*** energy spells ***/
/*********************/

void spell_harmful_touch(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 3);
    damage(ch, victim, dam, SPELL_HARMFUL_TOUCH, NULL);
}

void spell_decay(SPELL_ARGS) {
    int dam;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 5);
    damage(ch, victim, dam, SPELL_WITHER, NULL);
}

void spell_rupture(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 7);
    damage(ch, victim, dam, SPELL_RUPTURE, NULL);
}

void spell_implode(SPELL_ARGS) {
    int dam;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(ch && victim);
    assert(level >= 0);

    dam = dice(level, 9);
    damage(ch, victim, dam, SPELL_IMPLODE, NULL);
}

void spell_disintegrate(SPELL_ARGS) {
    int dam;
    
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(ch);
    assert(level >= 0);

    dam = dice(level, 11);
    damage(ch, victim, dam, SPELL_DISINTEGRATE, NULL);
}

/*******************/
/*** acid spells ***/
/*******************/

void spell_acid_blast(SPELL_ARGS) {
    int dam;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim && ch);
    assert(level >= 0);

    dam = dice(level, 6);
    damage(ch, victim, dam, SPELL_ACID_BLAST, NULL);
}

void spell_acid_rain(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = dice(level, 9);
    area_affect (level, dam, ch, SPELL_ACID_RAIN, IMM_ACID,
                 "The surroundings are blackened and scarred by a downpour of acid!",
                 "You are nearly overwhelmed by the pungent stench of acid nearby!");
}

/********************/
/*** drain spells ***/
/********************/

void spell_energy_drain(SPELL_ARGS) {
    int dam;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim && ch);
    assert(level >= 0);

    dam = dice(level,8);

    /*** check for immunity and backfire spell if set ***/
    if (IsImmune(victim, IMM_DRAIN) && !IsImmune(ch, IMM_DRAIN) &&
            !IS_IMMORTAL(ch)) {
        if (number(1,4)==1) {
            send_to_char("Your energy drain backfires causing you excrutiating pain!\n\r",ch);
            damage(ch, ch, dam, SPELL_ENERGY_DRAIN, NULL);
        } else {
            send_to_char("Your energy drain backfires and almost hits you!\n\r",ch);
        }
        return;
    }

    damage(ch, victim, dam, SPELL_ENERGY_DRAIN, NULL);
}

/*** drains hp from the victim and adds them to the caster ***/
void spell_vampyric_touch(SPELL_ARGS) {
    int dam, hp_before, hp_after, hp_gain;

    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim && ch);
    assert(level >= 0);

    dam = dice(level,6);

    hp_before=GET_HIT(victim);
    if(!damage(ch, victim, dam, SPELL_VAMPYRIC_TOUCH, NULL))
        hp_after=GET_HIT(victim);
    else
        hp_after = 0;

    hp_gain = (hp_before - hp_after) / 2;
    if (hp_gain <= 0)
        return;

    GET_ALIGNMENT(ch) = max(-1000, GET_ALIGNMENT(ch)-20);
    equip_align_update(ch);
    use_hp(ch, -hp_gain);
}

/*********************/
/*** poison spells ***/
/*********************/

void spell_poison(SPELL_ARGS) {
    assert(target);
    assert(level >= 0);

    if (typeid(*target)==typeid(obj_data)) { /* object */
        obj_data* obj=(obj_data*) target;
        if ((obj->type_flag == ITEM_DRINKCON) ||
                (obj->type_flag == ITEM_FOOD)) {
            send_to_char("You poison it!\n\r",ch);
            obj->value[3] = 1;
        } else {
            send_to_char("You cannot poison that.\n\r",ch);
        }
        return;
    }
    assert(typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    poison_effect (level, ch, victim);
}

/*** new spell ***/
/*** poison gas is an area affect poison spell ***/
void spell_poison_gas(SPELL_ARGS) {
    assert(ch);
    assert(level >= 0);

    act("A billowing green cloud of poison gas envelops the area!",
        FALSE, ch, 0, 0, TO_CHAR);
    act("A billowing green cloud of poison gas envelops the area!",
        TRUE, ch, 0, 0, TO_ROOM);

    CHAR_IN_GDLIST(vict, real_roomp(ch->in_room)->people)
    if (ch!=vict && !in_group(ch,vict)) {
        if(!CanHurt(ch, vict))
            send_to_char( "Some puny mortal tries to hurt you.\n\r", vict);
        else if( IS_SET(vict->mob_act, ACT_LIQUID ) )
            send_to_char( "You absorb some of the cloud, but escape harm.\n\r", vict );
        else {
            player_attack(ch, vict);
            StartFight(vict, ch, false, false);
            poison_effect (level, ch, vict);
        }
    }
    END;

    act("You feel nauseated as you catch the scent of poison gas!",
        FALSE, ch, 0, 0, ACT_TO_ZONE);
}

/*********************/
/*** nature spells ***/
/*********************/

void spell_wind_storm(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 1);

    dam = dice(level, 3);

    area_affect (level, dam, ch, SPELL_WIND_STORM, 0,
                 "A windstorm quickly builds and unleashes its fury!",
                 "You feel a sudden blast of wind!");
}

void spell_geyser(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 1);

    if (!OUTSIDE(ch))
        dam = dice(level, 6);
    else
        dam = dice(level, 8);

    area_affect (level, dam, ch, SPELL_GEYSER, 0,
                 "A Geyser erupts from the ground in a huge column of searing steam!",
                 "You feel a blast of hot humid air!");
}

void spell_earthquake(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    if (!OUTSIDE(ch))
        dam = dice(level, 9);
    else
        dam = dice(level+5, 9);

    area_affect (level, dam, ch, SPELL_EARTHQUAKE, 0,
                 "Debris flies as the earth cracks and heaves beneath your feet!",
                 "You almost lose your balance as violent tremors rock you!");
}

void spell_call_lightning(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim && ch);
    assert(level >= 0);

    assert(ch && victim);

    if (weather_info.sky<SKY_RAINING) {
        send_to_char("There is not enough static electricity in the air to call lightning in this good weather.\n\r", ch);
        return;
    }

    if(!OUTSIDE(ch))
        dam = dice(level, 6);
    else
        dam = dice(level, 18);

    damage(ch, victim, dam, SPELL_CALL_LIGHTNING, NULL);
}

void spell_thorn(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim && ch);
    assert(level >= 0);

    assert(ch && victim);

    if (!wilderness(ch)) {
        send_to_char("You must be in the wilderness to call upon thorns.\n\r",ch);
        return;
    }

    dam = dice(level, 6);

    damage(ch, victim, dam, SPELL_THORN, NULL);
}

void spell_vine(SPELL_ARGS) {
    int dam;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim && ch);
    assert(level >= 0);

    assert(ch && victim);

    if (!wilderness(ch)) {
        send_to_char("You must be in the wilderness to call upon vines.\n\r",ch);
        return;
    }

    act("Vines erupt from the ground, grasping violently at $n!",TRUE,victim,0,0,TO_ROOM);
    send_to_char("Vines erupt from the ground, grasping at you!\n\r",victim);

    dam = dice(level, 9);

    use_move(victim, dam / 3);

    damage(ch, victim, dam, SPELL_VINE, NULL);
}

void spell_creep(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    if (!wilderness(ch)) {
        send_to_char ("You must be in the wilderness to call upon your insect friends.\n\r",ch);
        return;
    }

    dam=max((word) 100, GET_HIT(ch));
    if(!OUTSIDE(ch))
        dam /= 2;

    area_affect (level, dam, ch, SPELL_CREEPING_DOOM, 0,
                 "A huge swarm of voracious insects descend upon the unwary!",
                 "You hear the buzzing of millions of insects nearby!");
}

void spell_control_weather(SPELL_ARGS) {
    /* bummer! we're not set up to pass "better" or "worse" */
    /* to spell routines. the spell is defined in spells.c  */
}

/********************/
/*** group spells ***/
/********************/

void spell_fly_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_flying(level, ch, type, tch);
    }
    END;
}

void spell_armor_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_armor (level, ch, type, tch);
    }
    END;
}

void spell_invis_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_invisibility (level, ch, type, tch);
    }
    END;
}

void spell_dinvis_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_detect_invisibility (level, ch, type, tch);
    }
    END;
}

void spell_true_seeing_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_true_seeing(level, ch, type, tch);
    }
    END;
}

void spell_cure_light_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_cure_light (level, ch, type, tch);
    }
    END;
}

void spell_waterbreath_group(SPELL_ARGS) {
    assert(ch);

    if (!real_roomp(ch->in_room))
        return;

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (in_group(ch, tch)) {
        spell_water_breath (level, ch, type, tch);
    }
    END;
}

void spell_recall_group(SPELL_ARGS) {
    int location;
    room_data* rp = NULL;
    room_data* tp = NULL;

    assert(ch);

    if (!(location = GET_HOME(ch)) || !real_roomp(location))
        location = ROOM_RECALL;

    if((rp = real_roomp(location)) == NULL ||
            (tp = real_roomp(ch->in_room)) == NULL) {
        send_to_char("You are completely lost!\n\r", ch);
        return;
    }

    if((IS_SET(tp->room_flags, NO_RECALL)) ||
            (IS_SET(rp->room_flags, IMMORT_RM) && !IS_GOD(ch)) ||
            (IS_SET(rp->room_flags, GOD_RM) && GET_TRUST(ch) < TRUST_LORD)) {
        send_to_char("An unknown force keeps you where you are.\n\r", ch);
        return;
    }

    CHAR_IN_GDLIST(tch, real_roomp(ch->in_room)->people)
    if (ch!=tch && in_group(ch, tch)) {
        if(!tch->fighting) {
            act("$n disappears in a puff of smoke!",
                TRUE, tch, 0, 0, TO_ROOM);
            char_from_room(tch);
            char_to_room(tch, location);
            act("$n suddenly appears in a puff of smoke!",
                TRUE, tch, 0, 0, TO_ROOM);
            do_look(tch, "",15);
        }
    }
    END;

    if(!ch->fighting) {
        act("$n disappears in a puff of smoke!", TRUE, ch, 0, 0, TO_ROOM);
        char_from_room(ch);
        char_to_room(ch, location);
        act("$n suddenly appears in a puff of smoke!",
            TRUE, ch, 0, 0, TO_ROOM);
        do_look(ch, "",15);
    }
}

/*********************/
/*** breath spells ***/
/*********************/

int breath_damage (byte level, char_data *ch) {
    int dam;

    dam=GET_HIT(ch);

    if(IS_PC(ch))
        dam = dam * 2 / 3;

    return dam;
}

void spell_fire_breath(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = breath_damage (level, ch);

    area_affect (level, dam, ch, SPELL_FIRE_BREATH, IMM_FIRE,
                 "Searing flames scorch everyone and everything!",
                 "You feel a blast of hot air as the temperature rises dramatically!");
}

void spell_frost_breath(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = breath_damage (level, ch);

    area_affect (level, dam, ch, SPELL_FROST_BREATH, IMM_COLD,
                 "Numbing frost blasts everyone and everything!",
                 "You feel a blast of cold air as the temperature drops dramatically!");
}

void spell_acid_breath(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = breath_damage (level, ch);

    area_affect (level, dam, ch, SPELL_ACID_BREATH, IMM_ACID,
                 "Scorching acid burns everyone and everything!",
                 "You are nearly overwhelmed by the pungent stench of acid nearby!");
}

void spell_poison_gas_breath(SPELL_ARGS) {
    assert(ch);
    assert(level >= 0);

    spell_poison_gas(level, ch, type, NULL);
}

void spell_lightning_breath(SPELL_ARGS) {
    int dam;

    assert(ch);
    assert(level >= 0);

    dam = breath_damage (level, ch);

    area_affect (level, dam, ch, SPELL_LIGHTNING_BREATH, IMM_ELEC,
                 "Blinding bursts of electricity hit everyone and everything!",
                 "You hear the loud crackle of intense electricity nearby!");
}

/************/

void spell_dispel_magic(SPELL_ARGS) {
    int remove[] = {
                       SPELL_ARMOR, SPELL_BLESS, SPELL_SENSE_AURA, SPELL_INVISIBLE,
                       SPELL_SANCTUARY, SPELL_STRENGTH, SPELL_SENSE_LIFE,
                       SPELL_INFRAVISION, SPELL_WEAKNESS, SPELL_WATER_BREATH,
                       SPELL_FIRESHIELD, SPELL_STONE_SKIN, SPELL_PETRIFY,
                       SPELL_TRUE_SIGHT, SPELL_FAERIE_FIRE, SPELL_WEB,
                       SPELL_DETECT_INVISIBLE, SPELL_SLEEP,
                       SPELL_SHIELD, SPELL_FLY, SPELL_WARD_FIRE, SPELL_WARD_COLD,
                       SPELL_WARD_ELEC, SPELL_WARD_ENERGY, SPELL_WARD_ACID,
                       SPELL_REGEN, SPELL_STONE_FIST,
                       SPELL_HASTE, SPELL_SLOW,
                       0};
    list<affected_type*>::iterator af, naf;
    int i, flag, agg;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim);

    agg = FALSE;

    if(!IS_PC(victim) &&
            check_peaceful(ch, "Impolite magic is banned here.\n\r"))
        return;

    if(GET_TRUST(victim) > GET_TRUST(ch)) {
        send_to_char("They probably wouldn't approve.\n\r", ch);
        return;
    }

    flag = GET_MAX_LEVEL(victim) <= level;

    for (af=victim->affected.begin(); af != victim->affected.end(); af=naf) {
        naf = af;
        naf++;

        if(GET_TRUST(victim) < TRUST_LORD) {
            for(i = 0 ; remove[i] ; ++i)
                if ((*af)->type()==remove[i])
                    break;
            if(!remove[i])
                continue;
            if((*af)->type()==SPELL_SANCTUARY || (*af)->type()==SPELL_FIRESHIELD)
                agg = TRUE;
        }

        if (flag || !saves_spell(victim, SAVING_SPELL, 0))
            (*af)->expire();
    }

    if (IS_AFFECTED(victim, AFF_SANCTUARY)) {
        if (flag || !saves_spell(victim, SAVING_SPELL, 0)) {
            REMOVE_BIT(victim->affected_by, AFF_SANCTUARY);
            send_to_char("You don't feel so invulnerable anymore.\n\r",victim);
            act("The white glow around $n's body fades.",
                FALSE,victim,0,0,TO_ROOM);
        }
        agg=TRUE;
    }

    if (IS_AFFECTED(victim, AFF_FIRESHIELD)) {
        if (flag || !saves_spell(victim, SAVING_SPELL, 0) ) {
            REMOVE_BIT(victim->affected_by, AFF_FIRESHIELD);
            send_to_char("You don't feel so fiery anymore.\n\r",victim);
            act("The red glow around $n's body fades.",
                FALSE,victim,0,0,TO_ROOM);
        }
        agg=TRUE;
    }

    if (agg && !IS_PC(victim) && !victim->fighting)
        StartFight(ch, victim, 0, true);
}

/***************************/
/*** wards of protection ***/
/***************************/

static void ward(char_data* ch, char_data* victim,
                 int type, int spell, FLAGS bits) {
    int apply, leech;

    if(affected_by_spell(victim, spell)) {
        affect_from_char(victim, spell);
        apply = APPLY_IMMUNE;
        leech = 40;
    } else {
        apply = APPLY_RESIST;
        leech = 10;
    }

    MakeAffect(ch, victim, type, spell, 3, leech, apply, bits, 0, APPLY_LAST);
}

void spell_ward_fire(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IsImmune(victim, IMM_FIRE))
        return;

    ward(ch, victim, type, SPELL_WARD_FIRE, IMM_FIRE);

    send_to_char("You are protected by a fire ward.\n\r",victim);
    act("$n is protected by a fire ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_cold(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IsImmune(victim, IMM_COLD))
        return;

    ward(ch, victim, type, SPELL_WARD_COLD, IMM_COLD);

    send_to_char("You are protected by a cold ward.\n\r",victim);
    act("$n is protected by a cold ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_elec(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IsImmune(victim, IMM_ELEC))
        return;

    ward(ch, victim, type, SPELL_WARD_ELEC, IMM_ELEC);

    send_to_char("You are protected by an electric ward.\n\r",victim);
    act("$n is protected by an electric ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_energy(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IsImmune(victim, IMM_ENERGY))
        return;

    ward(ch, victim, type, SPELL_WARD_ENERGY, IMM_ENERGY);

    send_to_char("You are protected by an energy ward.\n\r",victim);
    act("$n is protected by an energy ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_ward_acid(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    assert(victim);
    assert(level >= 0);

    if (IsImmune(victim, IMM_ACID))
        return;

    ward(ch, victim, type, SPELL_WARD_ACID, IMM_ACID);

    send_to_char("You are protected by an acid ward.\n\r",victim);
    act("$n is protected by an acid ward.", TRUE, victim, 0, 0, TO_ROOM);
}

void spell_stone_fist(SPELL_ARGS) {
    int mod_amt =0;
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;

    assert(victim);
    assert(level >= 0);

    if (affected_by_spell(victim, SPELL_STONE_FIST))
        return;

    if (!HasHands(victim)) {
        send_to_char("That has no fists to turn to stone!\n\r",ch);
        return;
    }

    mod_amt = GET_MAX_LEVEL(victim);
    if(mod_amt > GET_MAX_LEVEL(ch))
        mod_amt = GET_MAX_LEVEL(ch);
    mod_amt = (mod_amt + 9) / 10;
    if(mod_amt < 1)
        mod_amt = 1;

    MakeAffect(ch, victim, type, SPELL_STONE_FIST, 3, 10,
               APPLY_BHD, mod_amt, 0, APPLY_LAST);

    send_to_char("Your fists become lethally hard and stone like.\n\r", victim);
    act("$n's fists become lethally hard and stone like.",TRUE,victim,0,0,TO_ROOM);
}

void spell_haste(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    if(affected_by_spell(victim, SPELL_HASTE))
        return;

    MakeAffect(ch, victim, type, SPELL_HASTE, 3, 10,
               APPLY_SPEED, 1, 0,
               APPLY_LAST);

    send_to_char("Your nerves get all jittery\n\r", victim);
    act("$n's eyes momentarily glaze over and $s hands begin to shake",
        TRUE, victim, 0, 0, TO_ROOM);
}

void spell_slow(SPELL_ARGS) {
    assert(target && typeid(*target)==typeid(char_data));
    char_data* victim = (char_data*) target;
    if(affected_by_spell(victim, SPELL_SLOW))
        return;

    MakeAffect(ch, victim, type, SPELL_SLOW, 3, 10,
               APPLY_SPEED, -1, 0,
               APPLY_LAST);

    send_to_char("You feel like your limbs are encased in stone\n\r", victim);
    act("$n's eyes glaze over, it looks like they're really happy.",
        TRUE, victim, 0, 0, TO_ROOM);

    if (!victim->fighting) {
        player_attack(ch, victim);
        set_fighting(victim, ch);
    }
}
