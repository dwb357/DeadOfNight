/* ************************************************************************
 *  file: handler.c , Handler module.                      Part of DIKUMUD *
 *  Usage: Various routines for moving about objects/players               *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 ************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cctype>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "db.h"
#include "handler.h"
#include "spells.h"
#include "utility.h"
#include "modify.h"
#include "multiclass.h"
#include "constants.h"
#include "spell_util.h"
#include "act.h"
#include "fight.h"
#include "opinion.h"
#include "race.h"
#include "track.h"
#include "interp.h"
#include "newsaves.h"
#include "actor.h"
#include "spelltab.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "periodic.h"
#include <cstdarg>

void game_data::affect_modify(byte loc, long mod, long bitv, bool add) {
    // If this gets called it almost certainly means someone has applied
    // an affect to something after its died.  
    log("affect_modify stub called - see code for details.");
}

void char_data::affect_modify(byte loc, long mod,
                   long bitv, bool add) {
        switch(loc) {
        case APPLY_RESIST:
            if (add)
                SET_BIT(resist, mod);
            else
                REMOVE_BIT(resist, mod);
            break;

        case APPLY_SUSC:
            if (add)
                SET_BIT(susc, mod);
            else
                REMOVE_BIT(susc, mod);
            break;

        case APPLY_IMMUNE:
            if (add)
                SET_BIT(immune, mod);
            else
                REMOVE_BIT(immune, mod);
            break;

        case APPLY_SPELL:
            if (add)
                SET_BIT(affected_by, mod);
            else
                REMOVE_BIT(affected_by, mod);
            break;

        case APPLY_SEX:
            GET_SEX(this) = (!(sex-1))+1;
            break;

        case APPLY_ATTACK_TYPE:
            attack_type = add ? mod : 0;
            break;

        case APPLY_SKILL: {
                int skill, amt;

                if(skills.empty())
                    return;
                skill = (mod >> 16) & 0xffff;
                amt = mod & 0xffff;
                if(skill < 0 || skill > MAX_SKILLS) {
                    print_log("bad skill apply: %d %d", skill, mod);
                } else if(add)
                    skills[skill].learned += amt;
                else
                    skills[skill].learned -= amt;
            }
            break;

        default:
            if (add) {
                SET_BIT(affected_by, bitv);
            }
            else {
                REMOVE_BIT(affected_by, bitv);
                mod = -mod;
            }

            if(bitv & AFF_PARALYSIS)
                update_pos(this);

            switch(loc) {
            case APPLY_NONE:
            case APPLY_WEAPON_SPELL:
            case APPLY_EAT_SPELL:
            case APPLY_CLASS:
            case APPLY_LEVEL:
            case APPLY_GOLD:
            case APPLY_EXP:
                break;

            case APPLY_STR:
                abilities.str += mod;
                break;

            case APPLY_DEX:
                abilities.dex += mod;
                break;

            case APPLY_INT:
                abilities.intel += mod;
                break;

            case APPLY_WIS:
                abilities.wis += mod;
                break;

            case APPLY_CON:
                abilities.con += mod;
                break;

            case APPLY_AGE:
                birth -= SECS_PER_MUD_YEAR*mod;
                break;

            case APPLY_CHAR_WEIGHT:
                GET_WEIGHT(this) += mod;
                break;

            case APPLY_CHAR_HEIGHT:
                GET_HEIGHT(this) += mod;
                break;

            case APPLY_MANA:
                max_mana += mod;
                if(mana > GET_MAX_MANA(this))
                    mana = GET_MAX_MANA(this);
                break;

            case APPLY_HIT:
                max_hit += mod;
                if(hit > GET_MAX_HIT(this))
                    hit = GET_MAX_HIT(this);
                if(mod < 0 && add) {
                        update_pos(this);
                        if(GET_POS(this) == POSITION_DEAD) {
                            die(this);
                            return;
                        }
                    }
                else if(hit < -10)
                    hit = -9;
                update_pos(this);
                break;

            case APPLY_MOVE:
                max_move += mod;
                if(move > GET_MAX_MOVE(this))
                    move = GET_MAX_MOVE(this);
                break;

            case APPLY_AC:
                armor += mod;
                break;

            case APPLY_HITROLL:
                GET_HITROLL(this) += mod;
                break;

            case APPLY_DAMROLL:
                damroll += mod;
                break;

            case APPLY_SAVING_PARA:
                apply_saving_throw[0] += mod;
                break;

            case APPLY_SAVING_ROD:
                apply_saving_throw[1] += mod;
                break;

            case APPLY_SAVING_PETRI:
                apply_saving_throw[2] += mod;
                break;

            case APPLY_SAVING_BREATH:
                apply_saving_throw[3] += mod;
                break;

            case APPLY_SAVING_SPELL:
                apply_saving_throw[4] += mod;
                break;

            case APPLY_SAVE_ALL: {
                    for (int i=0;i<=4;i++)
                        apply_saving_throw[i] += mod;
                }
                break;

            case APPLY_HITNDAM:
                GET_HITROLL(this) += mod;
                damroll += mod;
                break;

            case APPLY_BACKSTAB:
                if (skills.empty())
                    return;
                skills[SKILL_BACKSTAB].learned += mod;
                break;

            case APPLY_KICK:
                if (skills.empty())
                    return;
                skills[SKILL_KICK].learned += mod;
                break;

            case APPLY_SNEAK:
                if (skills.empty())
                    return;
                skills[SKILL_SNEAK].learned += mod;
                break;

            case APPLY_HIDE:
                if (skills.empty())
                    return;
                skills[SKILL_HIDE].learned += mod;
                break;

            case APPLY_BASH:
                if (skills.empty())
                    return;
                skills[SKILL_BASH].learned += mod;
                break;

            case APPLY_PICK:
                if (skills.empty())
                    return;
                skills[SKILL_PICK_LOCK].learned += mod;
                break;

            case APPLY_STEAL:
                if (skills.empty())
                    return;
                skills[SKILL_STEAL].learned += mod;
                break;

            case APPLY_TRACK:
                if (skills.empty())
                    return;
                skills[SKILL_HUNT].learned += mod;
                break;

            case APPLY_RIDE:
                if (skills.empty())
                    return;
                skills[SKILL_RIDE].learned += mod;
                break;

            case APPLY_NUM_DICE:
                damnodice += mod;
                break;

            case APPLY_SIZE_DICE:
                damsizedice += mod;
                break;

            case APPLY_BHD:
                damnodice += mod;
                damsizedice += mod;
                break;

            case APPLY_SPEED:
                mult_att += mod;
                break;

            case APPLY_MANA_REGEN:
                regen_mana += mod;
                update_regens(this, updateMana);
                break;

            case APPLY_HIT_REGEN:
                regen_hit += mod;
                update_regens(this, updateHP);
                break;

            case APPLY_MOVE_REGEN:
                regen_move += mod;
                update_regens(this, updateMove);
                break;

            case APPLY_THIRST:
                if(add)
                    conditions[THIRST] = mod;
                else
                    conditions[THIRST] = 0;
                break;

            case APPLY_HUNGER:
                if(add)
                    conditions[FULL] = mod;
                else
                    conditions[FULL] = 0;
                break;

            case APPLY_DRUNK:
                if(add)
                    conditions[DRUNK] = mod;
                else
                    conditions[DRUNK] = 0;
                break;

            default: {
                    print_log("bad apply: %s: %d", GET_NAME(this), loc);
                }
                break;
            } /* switch */
        }
}

void room_data::affect_modify(byte loc, long mod,
                   long bitv, bool add) {
    switch(loc) {
    default:
        if (add) {
            SET_BIT(room_flags, bitv);
        } else {
            REMOVE_BIT(room_flags, bitv);
            mod = -mod;
        }
        switch(loc) {
            case APPLY_NONE:
                break;
            case APPLY_LIGHT:
                light += mod;
                break;
            default: {
                    print_log("bad apply: %s: %d", GetName(), loc);
                }
                break;
         }
     }
}

void obj_data::affect_modify(byte loc, long mod,
                   long bitv, bool add) {
}
void descriptor_data::affect_modify(byte loc, long mod,
                   long bitv, bool add) {
}

/* Call affect_remove with every spell of spelltype "skill" */
void affect_from_char(char_data *ch, short skill) {
    list<affected_type*>::iterator blah;
    list<affected_type*>::iterator blah2;
    for(blah=ch->affected.begin(); blah != ch->affected.end(); blah=blah2) {
        blah2=blah;
        blah2++;
        if ((*blah)->type() == skill) {
            delete *blah;
        }
    }
}

void bit_affect_from_char(char_data* ch, long bits) {
    list<affected_type*>::iterator blah;
    list<affected_type*>::iterator blah2;
    for(blah=ch->affected.begin(); blah != ch->affected.end(); blah=blah2) {
        blah2=blah;
        blah2++;
        for(int i = 0 ; i < (*blah)->count() ; ++i)
            if((*blah)->bitvector(i) & bits) {
                delete (*blah);
                break;
            }
    }

    REMOVE_BIT(ch->affected_by, bits);
}

void bit_affect_from_room(room_data* ch, long bits) {
    list<affected_type*>::iterator blah;
    list<affected_type*>::iterator blah2;
    for(blah=ch->affected.begin(); blah != ch->affected.end(); blah=blah2) {
        blah2=blah;
        blah2++;
        for(int i = 0 ; i < (*blah)->count() ; ++i)
            if((*blah)->bitvector(i) & bits) {
                delete (*blah);
                break;
            }
    }

    REMOVE_BIT(ch->room_flags, bits);    
}


/* Return if a char is affected by a spell (SPELL_XXX), NULL indicates
   not affected                                                        */
bool affected_by_spell(game_data *ch, short skill ) {
    list<affected_type*>::iterator blah;
    for(blah=ch->affected.begin(); blah != ch->affected.end(); blah++)
        if ((*blah)->type() == skill )
            return TRUE;

    return FALSE;
}

void enable_affects(game_data* ch, bool enable) {
    list<affected_type*>::iterator aff;

    for(aff = ch->affected.begin() ; aff != ch->affected.end(); aff++)
        if(enable)
            (*aff)->affect();
        else
            (*aff)->unaffect();
}

void affect_remove_all(game_data* ch) {
    while(!ch->affected.empty())
        delete ch->affected.front();
}


/* Return the effect of a piece of armor in position eq_pos */
int apply_ac(obj_data* obj) {
    assert(obj);

    if(GET_ITEM_TYPE(obj) != ITEM_ARMOR)
        return 0;

    switch (obj->eq_pos) {
    case WEAR_BODY:
        return 3*obj->value[0];		/* 30% */
    case WEAR_HEAD:
        return 2*obj->value[0];		/* 20% */
    case WEAR_LEGS:
        return 2*obj->value[0];		/* 20% */
    case WEAR_FEET:
        return obj->value[0];		/* 10% */
    case WEAR_HANDS:
        return obj->value[0];		/* 10% */
    case WEAR_ARMS:
        return obj->value[0];		/* 10% */
    case WEAR_OFFHAND:
        return obj->value[0];		/* 10% */
    }
    return 0;
}

/* Cycles through the equipped gear and checks to see if anything is of
   the wrong alignment or of the wrong power level. - Rob */

void equip_align_update(char_data *ch) {
    int pos;
    obj_data* item;
    for (pos = 1; pos < MAX_WEAR; pos++)
        if ((item=FindObject(ch->equipment[pos])))
            if (equip_align_fail(ch, item)) {
                act("You feel sickened at the thought of wearing $p, and throw it to the ground!",FALSE, ch, item, 0, TO_CHAR);
                act("$n scowls in disgust, removes $p and throws it to the ground!",FALSE, ch, item, 0, TO_ROOM);
                obj_to_room(unequip_char(ch, pos), ch->in_room);
            } else
                if (!IsLevelOk(ch, item, false))
                    if (ch->in_room != NOWHERE ) {
                        act("You hear insane laughter in your mind as $p is filled with the spirit of Loki and falls from your grasp!", FALSE, ch, item, 0, TO_CHAR);
                        act("$n suddenly looks very sheepish and insecure...\n\r$n removes $p and stows it away.", FALSE, ch, item, 0, TO_ROOM);
                        obj_to_char(unequip_char(ch, pos), ch);
                    } else {
                        log("MAJOR ERROR: ch->in_room = NOWHERE when level drained and humming show tunes.");
                        extract_obj(item);
                    }
}

int equip_align_fail(char_data *ch, obj_data *obj) {
    if (((IS_SET(obj->rest_flags, REST_ANTI_EVIL) && IS_EVIL(ch)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_GOOD) && IS_GOOD(ch)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_NEUTRAL) && IS_NEUTRAL(ch))) &&
            !IS_GOD(ch)) {
        if (ch->in_room != NOWHERE) {
            return(TRUE);
        } else {
            log("MAJOR ERROR: DANGER WILL ROBINSON! DANGER! ch->in_room = NOWHERE when equipping char.");
            extract_obj(obj);
            return(TRUE);
        }
    }
    return(FALSE);

}


void equip_char(char_data *ch, obj_data *obj, int pos) {
    assert(pos>0 && pos<MAX_WEAR);
    assert(!(ch->equipment[pos]));

    if (obj->carried_by) {
        log("EQUIP: Obj is carried_by when equip.");
        abort();
    }

    if (obj->in_room!=NOWHERE) {
        log("EQUIP: Obj is in_room when equip.");
        abort();
        return;
    }

    if(GET_ITEM_TYPE(obj) == ITEM_WEAPON &&
            (pos == WEAR_ONHAND || pos == WEAR_OFFHAND)) {
        if(IsRacialWeapon(ch, obj))
            send_to_char("Your confidence swells as you wield the weaponry of your ancestors.\n\r", ch);
    }

    if (equip_align_fail(ch, obj)) {
        act("You feel sickened at the thought of wearing $p and throw it to the ground!", FALSE, ch, obj, 0, TO_CHAR);
        act("$n scowls in disgust, removes $p and throws it to the ground!", FALSE, ch, obj, 0, TO_ROOM);
        obj_to_room(obj, ch->in_room);
    } else
        raw_equip(ch, obj, pos);
}

/* Extract a ch completely from the world, and leave his stuff behind */
void extract_char(char_data *ch) {
    char_data *k;
    int was_in, j;

    if(ch!=FindChar(ch->Ident())) {
        print_log("Extracting %s not in world!",GET_NAME(ch));
        print_log("Bringing %s to world temporarily",GET_NAME(ch));
        char_to_world(ch);
    }

    if (!ch->followers.empty() || ch->master)
        die_follower(ch);

    /* eliminate the character and all of it's polies... */
    while((k = pop_character(ch)) != 0) {
        if(IS_SET(ch->mob_act, ACT_POLYSELF))
            extract_char(ch);
        ch = k;
    }
    descriptor_data* tmp_desc;
    descriptor_data* tmp_desc2;
    if((tmp_desc=FindDescriptor(ch->desc))) {
        /* Forget snooping */
        char_data* snoop_targ;
        if ((snoop_targ=FindChar(tmp_desc->snoop.snooping)) && (tmp_desc2=FindDescriptor(snoop_targ->desc)))
            tmp_desc2->snoop.snoop_by = 0;

        if ((snoop_targ=FindChar(tmp_desc->snoop.snoop_by))) {
            send_to_char("Your victim is no longer among us.\n\r",
                         snoop_targ);
            if ((tmp_desc2=FindDescriptor(snoop_targ->desc)))
                tmp_desc2->snoop.snooping = 0;
        }

        tmp_desc->snoop.snooping = tmp_desc->snoop.snoop_by = 0;
    }

    /* Must remove from room before removing the equipment! */
    was_in = ch->in_room;
    if(real_roomp(was_in))
        char_from_room(ch);

    if(IS_PC(ch))
        count_objects = FALSE;

    /* purge carried objects */
    obj_data* item;
    while (!ch->carrying.empty())
        if ((item=FindObject(ch->carrying.back())))
            extract_obj(item);
        else {
            print_log("Bad stuff happening with inventory in extract_char");
            ch->carrying.pop_back();
        }

    /*
      equipment too
      */

    for (j=1; j<MAX_WEAR; j++)
        if ((ch->equipment[j]))
            extract_obj(unequip_char(ch, j));

    /* and affects */
    affect_remove_all(ch);

    if(IS_PC(ch))
        count_objects = TRUE;

    stop_fighting(ch);
    stop_charging(ch);

    // we dont really want to change the position of the character
    // at this time.
    if (MOUNTED(ch))
        Dismount(ch, GET_POS(ch));

    if (RIDDEN(ch))
        ThrowRider(ch, POSITION_STANDING);

    /* pull the char from the list */
    char_from_world(ch);

    affect_remove_all(ch);

    /* make sure we don't leave events dangling around */
    for(j = 0 ; j < MAX_CHAR_TIMERS ; ++j)
        if(ch->timers[j]) {
            event_t* temp = FindTypedEvent(ch->timers[j], temp);
            if (temp)
                delete temp;
            ch->timers[j] = 0;
        }
    if (!IS_PC(ch) || !(tmp_desc=FindDescriptor(ch->desc)))
        ch->kill();
    else
        tmp_desc->connected = CON_DISCONNECT;

    actor_died(ch);		/* if we were the currently acting */
    /* character, make sure everybody knows */
    /* we're dead now */
}


void AddAffects( char_data *ch, obj_data *o) {
    int i;

    for (i=0;i<MAX_OBJ_AFFECT;i++) {
        if (o->affected[i].location != APPLY_NONE) {
            ch->affect_modify(o->affected[i].location,
                          o->affected[i].modifier, 0, TRUE);
        } else {
            return;
        }
    }
}

void update_speed(char_data* ch) {
    list<affected_type*>::iterator	aff;

    if(!IS_PC(ch))
        return;

    // figure base speed for class, etc.
    ch->mult_att = get_speed(ch);

    // update for direct affects
    for(aff = ch->affected.begin() ; aff != ch->affected.end() ; aff++)
        for(int i = 0 ; i < (*aff)->count() ; ++i)
            if((*aff)->location(i) == APPLY_SPEED)
                ch->mult_att += (*aff)->modifier(i);

    // update for object affects
    for(int i = 1 ; i < MAX_WEAR ; ++i) {
        obj_data* obj	= FindObject(ch->equipment[i]);
        if(obj) {
            for(int j = 0 ; j < MAX_OBJ_AFFECT ; ++j) {
                if(obj->affected[j].location == APPLY_SPEED)
                    ch->mult_att += obj->affected[j].modifier;
            }
        }
    }
}

void disable_equipment(char_data* ch, obj_data** char_eq) {
    for(int i = 1 ; i < MAX_WEAR ; i++) {
        if (ch->equipment[i])
            char_eq[i] = unequip_char(ch, i);
        else
            char_eq[i] = 0;
    }
}

void enable_equipment(char_data* ch, obj_data** char_eq) {
    for(int i = 1 ; i < MAX_WEAR ; i++)
        if(char_eq[i])
            raw_equip(ch, char_eq[i], i);
}

affected_type* find_affect(game_data* ch, short skill) {
    list<affected_type*>::iterator hjp;

    for (hjp = ch->affected.begin(); hjp != ch->affected.end(); hjp++)
        if ((*hjp)->type() == skill )
            return (*hjp);

    return NULL;
}

