/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:17 $
*  $Revision: 1.21 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "skills.h"
#include "spells.h"
#include "utils.h"
#include "race.h"
#include "util_str.h"
#include "comm.h"
#include "db.h"
#include "find.h"
#include "handler.h"
#include "util_num.h"
#include "utility.h"
#include "fight.h"
#include "vnum.h"
#include "act.h"

/*** druid skills ***/

void do_brew(COMMAND_ARGS) {
    static struct brew_stuff {
        char *name;
        int index;
        int reagent;
        int level;
        char* desc;
    }
    brews[] =
        {
            { "light",    OBJ_POTION_CL,   OBJ_REAGENT_CL,   1,  "cure light" },
            { "serious",  OBJ_POTION_CS,   OBJ_REAGENT_CS,   10, "cure serious" },
            { "critic",   OBJ_POTION_CC,   OBJ_REAGENT_CC,   20, "cure critic" },
            { "heal",	    OBJ_POTION_HEAL, OBJ_REAGENT_HEAL, 30, "heal" },
            { "poison",   OBJ_POTION_CP,   OBJ_REAGENT_CP,   9,  "remove poison" },
            { "blind",    OBJ_POTION_CB,   OBJ_REAGENT_CB,   4,  "cure blindness" },
            { "strength", OBJ_POTION_STR,  OBJ_REAGENT_STR,  18, "strength" },
            { "refresh",  OBJ_POTION_REFR, OBJ_REAGENT_REFR, 19, "refresh" },
            { 0,	    0,	0,	0,      0 }
        };
    int compnum;
    obj_data *obj, *reagent;
    char name[MAX_INPUT_LENGTH];
    brew_stuff* ptr;

    if(!can_do(ch, SKILL_BREW, FALSE))
        return;

    only_argument(argument,name);

    if(is_abbrev(name, "help")) {
        send_to_char("The following brews are available at listed levels:\n\r",
                     ch);
        for(ptr = brews ; ptr->name ; ptr++)
            print_ch(ch, "%2d %8s  %s\n\r", ptr->level, ptr->name, ptr->desc);
        return;
    }

    for(ptr=brews ; ptr->name ; ptr++)
        if(is_abbrev(name, ptr->name))
            break;

    if(!ptr->name) {
        send_to_char("Have you been drinking your messed up brews?\n\r",ch);
        send_to_char("Try typing \"brew help\" to get a listing.\n\r",ch);
        return;
    }

    if(ch->level[DRUID_LEVEL_IND] < ptr->level) {
        send_to_char("You can't make that potion yet.\n\r", ch);
        return;
    }

    compnum=real_object(ptr->reagent);
    reagent=get_obj_in_list_num(compnum,ch->carrying);
    if(!reagent) {
        send_to_char("You don't seem to have the right reagent to brew this potion.\n\r",ch);
        return;
    }

    obj_from_char(reagent);
    extract_obj(reagent);

    if(number(1,101)>ch->skills[SKILL_BREW].learned && !IS_IMMORTAL(ch)) {
        charge_mana(ch, SKILL_BREW, FALSE);
        send_to_char("Oops... you really messed it up this time.\n\r",ch);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_BREW, 0);
        WAIT_STATE(ch,PULSE_VIOLENCE*2);
        if(number(1,10)==1) {
            send_to_char("In fact, it blows up right in your face!\n\r",ch);
            act("$n brews a volatile potion which blows up!",
                TRUE,ch,0,0,TO_ROOM);
            use_hp(ch, dice(1, GET_MAX_LEVEL(ch)));
            update_pos(ch);
            if(GET_POS(ch)>POSITION_STUNNED)
                ch->position = POSITION_STUNNED;
            if(GET_POS(ch) == POSITION_DEAD)
                die(ch);
        }
        return;
    }

    charge_mana(ch, SKILL_BREW, TRUE);
    if(!(obj=make_object(ptr->index, VIRTUAL))) {
        send_to_char("This skill is experiencing technical difficulty.\n\r", ch);
        print_log("screwup in brew, potion #%d", ptr->index);
        return;
    }

    obj->value[0]=GET_MAX_LEVEL(ch);
    obj_to_char(obj,ch);
    act("$n mixes some reagents together and brews $p!",
        TRUE,ch,obj,0,TO_ROOM);
    act("You mix some reagents together and brew $p!\n\r",
        FALSE,ch,obj,0,TO_CHAR);

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_tan(COMMAND_ARGS) {
    obj_data *obj, *corpse;
    char name[MAX_INPUT_LENGTH];
    char buffer[MAX_STRING_LENGTH];
    char buffer2[MAX_STRING_LENGTH];
    int level;
    struct tan_type_t {
        const char*	name;
        int		vnum;
    };
    const tan_type_t tan_types[]= {
                                      { "leggings",	OBJ_TANNED_LEGGINGS
                                      },
                                      { "sleeves",	OBJ_TANNED_SLEEVES },
                                      { "helm",	OBJ_TANNED_HELM },
                                      { "gauntlets",	OBJ_TANNED_GAUNTLETS },
                                      { "boots",	OBJ_TANNED_BOOTS },
                                      { "hauberk",	OBJ_TANNED_HAUBERK },
                                      { "shield",	OBJ_TANNED_SHIELD },
                                      { "whip",	OBJ_TANNED_WHIP },
                                      { "backpack",	OBJ_TANNED_BACKPACK },
                                      { "bracer",	OBJ_TANNED_BRACER },
                                      { "gorget",	OBJ_TANNED_GORGET },
                                      { NULL }
                                  };
    const tan_type_t* type;

    if(!can_do(ch, SKILL_TAN, FALSE))
        return;

    only_argument(argument,name);
    if(!name) {
        send_to_char("Tan what?\n\r",ch);
        return;
    }

    for(type = tan_types ; type->name ; ++type)
        if(!strcmp(name, type->name))
            break;

    if(!type->name) {
        send_to_char("The following are your choices:\n\r", ch);
        for(type = tan_types ; type->name ; ++type)
            print_ch(ch, "\t%s\n\r", type->name);
        return;
    }

    /*search room*/
    if((corpse=get_obj_in_list_vis(ch, "corpse", real_roomp(ch->in_room)->contents)))
        ;
    else if(!(corpse = get_obj_in_list_vis(ch, "corpse", ch->carrying))) {
        send_to_char("You need a corpse to tan hides, bub.\n\r",ch);
        return;
    }

    snprintf(buffer, sizeof(buffer), "a %s made out of %s hide", type->name, OBJ_SHORT(corpse)+14);
    snprintf(buffer2, sizeof(buffer2), "A %s made of %s hide is lying on the ground.\n\r",
             type->name, OBJ_SHORT(corpse)+14);

    ObjFromCorpse(corpse);	/* loot the corpse 920306 - DWB */

    if(number(1,101) > ch->skills[SKILL_TAN].learned) {
        charge_mana(ch, SKILL_TAN, FALSE);
        LearnFromMistake(ch, SKILL_TAN, 0);
        send_to_char("You botch the effort miserably.\n\r",ch);
    } else {
        charge_mana(ch, SKILL_TAN, TRUE);
        level = GET_MAX_LEVEL(ch) / 5 + dice(1,4) + 1;

        if(!(obj = make_object(type->vnum, VIRTUAL))) {
            send_to_char("Error occurred in tan.\n\r", ch);
            return;
        }

        obj->cost_per_day = level * 100;
        switch(type->vnum) {
        case OBJ_TANNED_WHIP:
            obj->value[1]=3;
            obj->value[2]=min(((int) (level/2) - 2), 4);
            break;

        case OBJ_TANNED_BACKPACK:
            break;

        default:
            obj->value[0]=level;
            obj->value[1]=level;
            break;
        }

        obj->short_description = buffer;
        obj->action_description = buffer;
        obj->description = buffer2;
        obj->level = GET_MAX_LEVEL(ch) - 10;
        if(obj->level <= 0)
            obj->level = 1;

        obj_to_char(obj,ch);
        act("$n carefully crafts $p out of flesh.", TRUE, ch, obj, 0, TO_ROOM);
        act("You ply your trade, and the result is $p.", TRUE, ch, obj, 0, TO_CHAR);
    }

    if(!IS_IMMORTAL(ch))
        WAIT_STATE(ch,PULSE_VIOLENCE*4);
}

