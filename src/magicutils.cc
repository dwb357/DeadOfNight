/*
**  magicutils -- stuff that makes the magic files easier to read.
*
* Copyright 1995-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/10/12 09:32:50 $
*  $Revision: 1.35 $
*/

#include "system.h"

#include <cstdio>
#include <cassert>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "spells.h"
#include "handler.h"
#include "multiclass.h"
#include "utility.h"
#include "fight.h"
#include "db.h"
#include "act.h"
#include "utils.h"
#include "periodic.h"
#include "util_str.h"
#include "spelltab.h"

void SwitchStuff( char_data *giver, char_data *taker) {
    obj_data *obj;
    int j;

    /*
     *  take all the stuff from the giver, put in on the
     *  taker
     */

    while(!giver->carrying.empty()) {
        obj = FindObject(giver->carrying.back());
        if (obj) {
            obj_from_char(obj);
            obj_to_char(obj, taker);
        } else {
            print_log("Bad stuff happening with mob inventories in SwitchStuff");
            giver->carrying.pop_back();
        }
    }

    for (j = 1; j< MAX_WEAR; j++) {
        if (giver->equipment[j]) {
            obj = unequip_char(giver, j);
            obj_to_char(obj, taker);
        }
    }

    // if the target isn't sexless, transfer their sex
    if(IS_NPC(taker) && taker->sex != SEX_NEUTRAL)
        taker->sex = giver->sex;

    /*
     *    gold...
     */

    GET_GOLD(taker) = GET_GOLD(giver);

    /*
     *   hit point, mana, movement, experience, align
     */

    GET_MANA(taker)=GET_MANA(giver);
    GET_MOVE(taker)=GET_MOVE(giver);
    GET_HIT(taker)=GET_HIT(giver);

    update_regens(taker, updateAll);

    GET_EXP(taker) = GET_EXP(giver);
    GET_ALIGNMENT(taker) = GET_ALIGNMENT(giver);

    /*
     *  set savings throws, etc, if going into a mob
     */

    /*
     *  transfer class, level, spells/skills
     */
    taker->trust = giver->trust;
    taker->god_cmds = giver->god_cmds;

#if 0
    /* transfer skills backwards so they learn as well */
    if (IS_NPC(taker))
#endif

    {
        // copy over class and levels
        taker->clss = giver->clss;
        for (j = 0;j<=MAX_LEVEL_IND;j++) {
            taker->level[j] = giver->level[j];
            taker->high_level[j] = giver->high_level[j];
        }
        SET_MAX_LEVEL(taker);

        // reset racial abilities, some may be level-specific
        SetRacialAttribs(taker);

        // copy skills
        if (taker->skills.empty())
            SpaceForSkills(taker);
        for (j = 0; j< MAX_SKILLS; j++) {
            taker->skills[j].learned = giver->skills[j].learned;
            taker->skills[j].recognize = giver->skills[j].recognize;
        }
    }

    /*
     *  aliases
     */
    taker->aliases = giver->aliases;

    /*
     *  transfer hunger/thirst conditions
     */
    taker->conditions[FULL] = max(giver->conditions[FULL], (byte) 1);
    taker->conditions[THIRST] = max(giver->conditions[THIRST], (byte) 1);
    taker->conditions[DRUNK] = max(giver->conditions[DRUNK], (byte) 0);

    /*
     *  set the timer to 0 to avoid any autorent timer conflictions...
     */
    if (!IS_NPC(taker))
        taker->timer=0;

    taker->birth=giver->birth;

    /*
     *  transfer special flags and all affects
     */
    taker->flags = giver->flags;
    taker->guild = giver->guild;
    taker->guild_level = giver->guild_level;

    trans_affects(giver, taker);

    /*
     * transfer some ACT_* flags
     */
#define PORT_FLAGS	ACT_IT

    taker->mob_act = ((taker->mob_act & ~PORT_FLAGS) |
                      (giver->mob_act & PORT_FLAGS));
}


void FailCharm(char_data *victim, char_data *ch) {
    if (IS_NPC(victim)) {
        StartFight(ch, victim, 0, true);
    } else {
        send_to_char("You feel charmed, but the feeling fades.\n\r",victim);
    }
}

void FailSleep(char_data *victim, char_data *ch) {

    send_to_char("You feel sleepy for a moment,but then you recover\n\r",victim);
    if (IS_NPC(victim))
        if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
            StartFight(ch, victim, 0, true);
}


void FailPara(char_data *victim, char_data *ch) {
    send_to_char("You feel frozen for a moment,but then you recover\n\r",victim);
    if (IS_NPC(victim))
        if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
            StartFight(ch, victim, 0, true);
}

void FailCalm(char_data *victim, char_data *ch) {
    send_to_char("You feel happy and easygoing, but the effect soon fades.\n\r",victim);
    if (IS_NPC(victim))
        StartFight(ch, victim, 0, true);
}

int summon_check(char_data* ch) {
    room_data* rp = real_roomp(ch->in_room);

    if(IS_SET(rp->room_flags, NO_SUMMON)) {
        send_to_char("A mysterious force prevents your summoning\n\r", ch);
        return 1;
    }

    return 0;
}

void identify(char_data* ch, obj_data* obj) {
    bool found = false;
    obj_affected_type *aff;
    time_info_data age(char_data *ch);
    int i;
    char buf[MAX_STRING_LENGTH],
    buf2[MAX_STRING_LENGTH],
    buf3[MAX_STRING_LENGTH];


    send_to_char("You feel informed:\n\r", ch);

    print_ch(ch, "Object '%s', Item type: ", OBJ_NAME(obj).c_str());
    snprinttype(GET_ITEM_TYPE(obj),item_types,buf,sizeof(buf));
    send_to_char(buf, ch);
    send_to_char("\n\r", ch);

    send_to_char("Item is: ", ch);
    snprintbit( obj->extra_flags,extra_bits,buf,sizeof(buf));
    send_to_char(buf, ch);
    send_to_char("\n\r", ch);

    print_ch(ch, "Level: %d  Rest: ", obj->level);
    if(!obj->rest_flags)
        send_to_char("NONE\n\r", ch);
    else {
        snprintbit(obj->rest_flags, rest_bits, buf, sizeof(buf));
        send_to_char(buf, ch);
        send_to_char("\n\r", ch);
    }

    print_ch(ch,"Weight: %ld, Value: %ld, Rent cost: %ld\n\r",
             obj->weight, obj->cost,
             obj->cost_per_day);

    switch (GET_ITEM_TYPE(obj)) {
    case ITEM_SCROLL:
    case ITEM_POTION:
        print_ch(ch, "Level %ld spells of:\n\r",   obj->value[0]);
        if (obj->value[1] >= 1) {
            print_ch(ch, "  %s\n\r", spell_name(obj->value[1]));
        }
        if (obj->value[2] >= 1) {
            print_ch(ch, "  %s\n\r", spell_name(obj->value[2]));
        }
        if (obj->value[3] >= 1) {
            print_ch(ch, "  %s\n\r", spell_name(obj->value[3]));
        }
        break;

    case ITEM_WAND:
    case ITEM_STAFF:
        print_ch(ch, "Has %ld charges, with %ld charges left.\n\r",
                 obj->value[1],
                 obj->value[2]);

        print_ch(ch, "Level %ld spell of:\n\r",    obj->value[0]);

        if (obj->value[3] >= 1) {
            print_ch(ch, "  %s\n\r", spell_name(obj->value[3]));
        }
        break;

    case ITEM_WEAPON:
        print_ch(ch, "Damage: %s for %ldd%ld\n\r",
                 (const char*) attack_hit_text[obj->value[3]].plural,
                 obj->value[1], obj->value[2]);
        break;

    case ITEM_FIREWEAPON:
        print_ch(ch, "Max range is %ld rooms\n\rType of bow [must match arrow type #] is %ld\n\r",
                 obj->value[2],
                 obj->value[3]);
        break;

    case ITEM_MISSILE:
        print_ch(ch,
                 "Change of breaking on impact is %ld%%\n\r"
                 "Damage is %ldD%ld\n\r"
                 "Type of arrow [must match bow type #] is %ld\n\r",
                 obj->value[0],
                 obj->value[1],
                 obj->value[2],
                 obj->value[3]);
        break;

    case ITEM_ARMOR:
        print_ch(ch, "AC-apply is %ld\n\r", obj->value[0]);
        break;

    case ITEM_INSTRUMENT:
        snprinttype(obj->value[0], instrument_types, buf,sizeof(buf));
        print_ch(ch, "Instrument type is: %s\n\r", buf);
        break;
    }

    for (aff = obj->affected, i=0 ; i<MAX_OBJ_AFFECT ; aff++, i++) {
        if((aff->location != APPLY_NONE) && (aff->modifier != 0)) {
            if (!found) {
                send_to_char("Can affect you as:\n\r", ch);
                found = TRUE;
            }
            spell_info* applyspell;
            snprinttype(aff->location,apply_types,buf2,sizeof(buf2));
            switch(aff->location) {
            case APPLY_SPELL:
                snprintbit(aff->modifier, affected_bits, buf3,sizeof(buf3));
                print_ch(ch, "    Affects: %s By %s\n\r", buf2, buf3);
                break;

            case APPLY_WEAPON_SPELL:
            case APPLY_EAT_SPELL:
                print_ch(ch, "    Affects: %s By %s\n\r", buf2,
                         spell_name(aff->modifier));
                break;

            case APPLY_RESIST:
            case APPLY_IMMUNE:
            case APPLY_SUSC:
                snprintbit(aff->modifier, immunity_names, buf3,sizeof(buf3));
                print_ch(ch, "    Affects: %s By %s\n\r", buf2, buf3);
                break;
            case APPLY_SKILL:
                applyspell=spell_by_number((aff->modifier>>16) & 0xffff);
                if (applyspell)
                    print_ch(ch, "    Affects: %s %s by %d\n\r", buf2, (const char*) applyspell->name, aff->modifier & 0xffff);
                else 
                    print_ch(ch, "    Affects: %s no. %d by %d\n\r", buf2, (aff->modifier >> 16) & 0xffff, aff->modifier & 0xffff);
                break;

            default:
                print_ch(ch, "    Affects: %s By %ld\n\r", buf2,aff->modifier);
            }
        }
    }
}
