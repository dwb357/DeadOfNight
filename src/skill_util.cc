/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/08 05:46:44 $
*  $Revision: 1.16 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "spell_proc.h"
#include "utils.h"
#include "util_num.h"
#include "skills.h"
#include "spelltab.h"
#include "utility.h"
#include "constants.h"
#include "comm.h"
#include "fight.h"
#include "util_str.h"
#include "timers.h"


//FIXME: unused function
bool SkillSave (int clss,char_data *ch,char_data *target) {
    int rand,border;

    if (ch->level[clss]>GET_MAX_LEVEL(target))
        border = 70;
    else
        if (ch->level[clss]<GET_MAX_LEVEL(target))
            border = 40;
        else
            border = 60;

    if (GET_INT(ch)>GET_WIS(target))
        border += 5;
    else
        if (GET_INT(ch)<GET_WIS(target))
            border -= 10;

    rand = dice (1,MAX_STAT);
    if (rand>GET_DEX(target))
        border += 5;
    else
        if (rand<GET_DEX(target))
            border -=5;


    if (dice(1,101)<border)
        return true;
    else
        return false;
}

bool can_do(char_data *ch, int skill, bool quiet, bool concentration) {
    spell_info *ability;
    int x; 
    bool flag=false;

    if(concentration && ch->timers[CRAFT_TIMER]) {
        if(!quiet)
            send_to_char("You're way too busy right now.\n\r", ch);
        return false;
    }

    if (IS_AFFECTED(ch, AFF_CHARM) && (skill != SKILL_DUAL_WIELD)) {
        if(!quiet)
            send_to_char("You are too indecisive to do it.\n\r",ch);
        return false;
    }

    if (ch->skills.empty() || !GET_SKILL(ch, skill)) {
        if(!quiet)
            send_to_char("You lack the training to do it.\n\r",ch);
        return false;
    }

    ability=spell_by_number(skill);
    for (x=0; x<=MAX_LEVEL_IND && !flag; x++) {
        if (ability->min_level[x] &&
                (GET_LEVEL(ch, x)>=ability->min_level[x]))
            flag=true;
    }

    if (!flag) {
        if(!quiet)
            send_to_char("You've lost the ability to do this skill.\n\r", ch);
        return false;
    }

    if (IS_SET(ability->targets,TAR_VIOLENT) && check_peaceful(ch,"")) {
        if(!quiet)
            send_to_char("It is too peaceful here for such an action.\n\r", ch);
        return false;
    }

    if (GET_MANA(ch) < ability->min_usesmana) {
        if(!quiet)
            send_to_char("You don't have the mental strength to do it.\n\r",ch);
        return false;
    }

    return true;
}

char_data *set_target(char_data *ch, const char *arg, int skill) {
    char_data *victim;
    game_data* target;
    spell_info *ability;
    char name[MAX_INPUT_LENGTH];

    only_argument(arg,name);

    ability=spell_by_number(skill);
    if (!spell_target(ch, ability->targets, name, &target))
        return NULL;
    victim=NULL;
    if (target && typeid(*target)==typeid(char_data))
        victim=(char_data*) target;
    if (!victim || victim->in_room != ch->in_room) {
        send_to_char("Your victim is no longer here.\n\r", ch);
        return NULL;
    }

    return victim;
}

void charge_mana(char_data *ch, int skill, int success) {
    spell_info *ability;

    ability=spell_by_number(skill);

    use_mana(ch, success ? ability->min_usesmana : (ability->min_usesmana / 2));
}

