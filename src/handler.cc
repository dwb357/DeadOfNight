/* ************************************************************************
 *  file: handler.c , Handler module.                      Part of DIKUMUD *
 *  Usage: Various routines for moving about objects/players               *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:16 $
*  $Revision: 1.70 $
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

void affect_modify(struct char_data *ch,byte loc, long mod,
                   long bitv, bool add) {
    int i;

    switch(loc) {
    case APPLY_RESIST:
        if (add)
            SET_BIT(ch->resist, mod);
        else
            REMOVE_BIT(ch->resist, mod);
        break;

    case APPLY_SUSC:
        if (add)
            SET_BIT(ch->susc, mod);
        else
            REMOVE_BIT(ch->susc, mod);
        break;

    case APPLY_IMMUNE:
        if (add)
            SET_BIT(ch->immune, mod);
        else
            REMOVE_BIT(ch->immune, mod);
        break;

    case APPLY_SPELL:
        if (add)
            SET_BIT(ch->affected_by, mod);
        else
            REMOVE_BIT(ch->affected_by, mod);
        break;

    case APPLY_SEX:
        GET_SEX(ch) = (!(ch->sex-1))+1;
        break;

    case APPLY_ATTACK_TYPE:
        ch->attack_type = add ? mod : 0;
        break;

    case APPLY_SKILL: {
            int skill, amt;

            if(!ch->skills)
                return;
            skill = (mod >> 16) & 0xffff;
            amt = mod && 0xffff;
            if(skill < 0 || skill > MAX_SKILLS) {
                print_log("bad skill apply: %d %d", skill, mod);
            } else if(add)
                ch->skills[skill].learned += amt;
            else
                ch->skills[skill].learned -= amt;
        }
        break;

    default:
        if (add) {
            SET_BIT(ch->affected_by, bitv);
        } else {
            REMOVE_BIT(ch->affected_by, bitv);
            mod = -mod;
        }

        if(bitv & AFF_PARALYSIS)
            update_pos(ch);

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
            ch->abilities.str += mod;
            break;

        case APPLY_DEX:
            ch->abilities.dex += mod;
            break;

        case APPLY_INT:
            ch->abilities.intel += mod;
            break;

        case APPLY_WIS:
            ch->abilities.wis += mod;
            break;

        case APPLY_CON:
            ch->abilities.con += mod;
            break;

        case APPLY_AGE:
            ch->birth -= SECS_PER_MUD_YEAR*mod;
            break;

        case APPLY_CHAR_WEIGHT:
            GET_WEIGHT(ch) += mod;
            break;

        case APPLY_CHAR_HEIGHT:
            GET_HEIGHT(ch) += mod;
            break;

        case APPLY_MANA:
            ch->max_mana += mod;
            if(ch->mana > GET_MAX_MANA(ch))
                ch->mana = GET_MAX_MANA(ch);
            break;

        case APPLY_HIT:
            ch->max_hit += mod;
            if(ch->hit > GET_MAX_HIT(ch))
                ch->hit = GET_MAX_HIT(ch);
            if(mod < 0 && add) {
                update_pos(ch);
                if(GET_POS(ch) == POSITION_DEAD) {
                    die(ch);
                    return;
                }
            } else if(ch->hit < -10)
                ch->hit = -9;
            update_pos(ch);
            break;

        case APPLY_MOVE:
            ch->max_move += mod;
            if(ch->move > GET_MAX_MOVE(ch))
                ch->move = GET_MAX_MOVE(ch);
            break;

        case APPLY_AC:
            ch->armor += mod;
            break;

        case APPLY_HITROLL:
            GET_HITROLL(ch) += mod;
            break;

        case APPLY_DAMROLL:
            ch->damroll += mod;
            break;

        case APPLY_SAVING_PARA:
            ch->apply_saving_throw[0] += mod;
            break;

        case APPLY_SAVING_ROD:
            ch->apply_saving_throw[1] += mod;
            break;

        case APPLY_SAVING_PETRI:
            ch->apply_saving_throw[2] += mod;
            break;

        case APPLY_SAVING_BREATH:
            ch->apply_saving_throw[3] += mod;
            break;

        case APPLY_SAVING_SPELL:
            ch->apply_saving_throw[4] += mod;
            break;

        case APPLY_SAVE_ALL: {
                for (i=0;i<=4;i++)
                    ch->apply_saving_throw[i] += mod;
            }
            break;

        case APPLY_HITNDAM:
            GET_HITROLL(ch) += mod;
            ch->damroll += mod;
            break;

        case APPLY_BACKSTAB:
            if (!ch->skills)
                return;
            ch->skills[SKILL_BACKSTAB].learned += mod;
            break;

        case APPLY_KICK:
            if (!ch->skills)
                return;
            ch->skills[SKILL_KICK].learned += mod;
            break;

        case APPLY_SNEAK:
            if (!ch->skills)
                return;
            ch->skills[SKILL_SNEAK].learned += mod;
            break;

        case APPLY_HIDE:
            if (!ch->skills)
                return;
            ch->skills[SKILL_HIDE].learned += mod;
            break;

        case APPLY_BASH:
            if (!ch->skills)
                return;
            ch->skills[SKILL_BASH].learned += mod;
            break;

        case APPLY_PICK:
            if (!ch->skills)
                return;
            ch->skills[SKILL_PICK_LOCK].learned += mod;
            break;

        case APPLY_STEAL:
            if (!ch->skills)
                return;
            ch->skills[SKILL_STEAL].learned += mod;
            break;

        case APPLY_TRACK:
            if (!ch->skills)
                return;
            ch->skills[SKILL_HUNT].learned += mod;
            break;

        case APPLY_RIDE:
            if(!ch->skills)
                return;
            ch->skills[SKILL_RIDE].learned += mod;
            break;

        case APPLY_NUM_DICE:
            ch->damnodice += mod;
            break;

        case APPLY_SIZE_DICE:
            ch->damsizedice += mod;
            break;

        case APPLY_BHD:
            ch->damnodice += mod;
            ch->damsizedice += mod;
            break;

        case APPLY_SPEED:
            ch->mult_att += mod;
            break;

        case APPLY_MANA_REGEN:
            ch->regen_mana += mod;
            update_regens(ch, updateMana);
            break;

        case APPLY_HIT_REGEN:
            ch->regen_hit += mod;
            update_regens(ch, updateHP);
            break;

        case APPLY_MOVE_REGEN:
            ch->regen_move += mod;
            update_regens(ch, updateMove);
            break;

        case APPLY_THIRST:
            if(add)
                ch->conditions[THIRST] = mod;
            else
                ch->conditions[THIRST] = 0;
            break;

        case APPLY_HUNGER:
            if(add)
                ch->conditions[FULL] = mod;
            else
                ch->conditions[FULL] = 0;
            break;

        case APPLY_DRUNK:
            if(add)
                ch->conditions[DRUNK] = mod;
            else
                ch->conditions[DRUNK] = 0;
            break;

        default: {
                print_log("bad apply: %s: %d", GET_NAME(ch), loc);
            }
            break;
        } /* switch */
    }
}

/* Call affect_remove with every spell of spelltype "skill" */
void affect_from_char( struct char_data *ch, short skill) {
    struct affected_type *hjp, *naf;

    for(hjp = ch->affected; hjp; hjp = naf) {
        naf = hjp->next();
        if (hjp->type() == skill)
            delete hjp;
    }
}

void bit_affect_from_char(struct char_data* ch, long bits) {
    struct affected_type *hjp, *naf;

    for(hjp = ch->affected; hjp; hjp = naf) {
        naf = hjp->next();
        for(int i = 0 ; i < hjp->count() ; ++i)
            if(hjp->bitvector(i) & bits) {
                delete hjp;
                break;
            }
    }

    REMOVE_BIT(ch->affected_by, bits);
}


/* Return if a char is affected by a spell (SPELL_XXX), NULL indicates
   not affected                                                        */
bool affected_by_spell( struct char_data *ch, short skill ) {
    struct affected_type *hjp;

    for (hjp = ch->affected; hjp; hjp = hjp->next())
        if ( hjp->type() == skill )
            return( TRUE );

    return( FALSE );
}

void enable_affects(struct char_data* ch, bool enable) {
    affected_type* aff;

    for(aff = ch->affected ; aff ; aff = aff->next())
        if(enable)
            aff->affect();
        else
            aff->unaffect();
}

void affect_remove_all(struct char_data* ch) {
    struct affected_type* aff;

    while((aff = ch->affected) != 0)
        delete aff;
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

void equip_align_update(struct char_data *ch) {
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

int equip_align_fail(struct char_data *ch, struct obj_data *obj) {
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


void equip_char(struct char_data *ch, struct obj_data *obj, int pos) {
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
void extract_char(struct char_data *ch) {
    struct affected_type *af;
    struct char_data *k;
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

    if(ch->desc) {
        /* Forget snooping */
        char_data* snoop_targ;
        if ((snoop_targ=FindChar(ch->desc->snoop.snooping)) && (snoop_targ->desc))
            snoop_targ->desc->snoop.snoop_by = 0;

        if ((snoop_targ=FindChar(ch->desc->snoop.snoop_by))) {
            send_to_char("Your victim is no longer among us.\n\r",
                         snoop_targ);
            if (snoop_targ->desc)
                snoop_targ->desc->snoop.snooping = 0;
        }

        ch->desc->snoop.snooping = ch->desc->snoop.snoop_by = 0;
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
    while((af = ch->affected) != 0)
        delete af;

    if(IS_PC(ch))
        count_objects = TRUE;

    stop_fighting(ch);
    stop_charging(ch);

    if (MOUNTED(ch))
        Dismount(ch, POSITION_STANDING);

    if (RIDDEN(ch))
        ThrowRider(ch, POSITION_STANDING);

    /* pull the char from the list */
    char_from_world(ch);

    affect_remove_all(ch);

    /* make sure we don't leave events dangling around */
    for(j = 0 ; j < MAX_CHAR_TIMERS ; ++j)
        if(ch->timers[j]) {
            delete ch->timers[j];
            ch->timers[j] = 0;
        }

    if (!IS_PC(ch) || !ch->desc)
        ch->kill();
    else
        ch->desc->connected = CON_DISCONNECT;

    actor_died(ch);		/* if we were the currently acting */
    /* character, make sure everybody knows */
    /* we're dead now */
}


void AddAffects( struct char_data *ch, struct obj_data *o) {
    int i;

    for (i=0;i<MAX_OBJ_AFFECT;i++) {
        if (o->affected[i].location != APPLY_NONE) {
            affect_modify(ch, o->affected[i].location,
                          o->affected[i].modifier, 0, TRUE);
        } else {
            return;
        }
    }
}

void update_speed(struct char_data* ch) {
    affected_type*	aff;

    if(!IS_PC(ch))
        return;

    // figure base speed for class, etc.
    ch->mult_att = get_speed(ch);

    // update for direct affects
    for(aff = ch->affected ; aff ; aff = aff->next())
        for(int i = 0 ; i < aff->count() ; ++i)
            if(aff->location(i) == APPLY_SPEED)
                ch->mult_att += aff->modifier(i);

    // update for object affects
    for(int i = 1 ; i < MAX_WEAR ; ++i) {
        struct obj_data* obj	= FindObject(ch->equipment[i]);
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

affected_type* find_affect(char_data* ch, short skill) {
    affected_type *hjp;

    for (hjp = ch->affected; hjp; hjp = hjp->next())
        if ( hjp->type() == skill )
            return hjp;

    return NULL;
}

