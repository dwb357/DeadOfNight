/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/12/27 15:49:14 $
*  $Revision: 1.9.4.2 $
*/
#include "config.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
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

int char_data::can_do(int skill, bool quiet, bool concentration) {
    spell_info *ability;
    int x, flag=FALSE;
 
    if(concentration && timers[CRAFT_TIMER])
    {
	if(!quiet)
	    send_to_char("You're way too busy right now.\n\r");
	return false;
    }

    if (IS_AFFECTED(this, AFF_CHARM) && (skill != SKILL_DUAL_WIELD))
    {
	if(!quiet)
	    send_to_char("You are too indecisive to do it.\n\r");
	return FALSE;
    }

    if (!skills || !skills[skill].learned) {
	if(!quiet)
	    send_to_char("You lack the training to do it.\n\r");
	return FALSE;
    }

    ability=spell_by_number(skill);
    for (x=0; x<=MAX_LEVEL_IND && !flag; x++) {
	if (ability->min_level[x] &&
	    (GET_LEVEL(this, x)>=ability->min_level[x]))
	    flag=TRUE;
    }

    if (!flag) {
	if(!quiet)
	    send_to_char("You've lost the ability to do this skill.\n\r");
	return FALSE;
    }

    if (IS_SET(ability->targets,TAR_VIOLENT) && check_peaceful("")) {
	if(!quiet)
	    send_to_char("It is too peaceful here for such an action.\n\r");
	return FALSE;
    }

    if (GET_MANA(this) < ability->min_usesmana) {
	if(!quiet)
	    send_to_char("You don't have the mental strength to do it.\n\r");
	return FALSE;
    }

    return(TRUE);
}

char_data* char_data::set_target(const char *arg, int skill)
{
  char_data *victim;
  obj_data *obj;
  spell_info *ability;
  char name[MAX_INPUT_LENGTH];

  only_argument(arg,name);

  ability=spell_by_number(skill);
  if (!spell_target(this, ability->targets, name, &victim, &obj))
    return NULL;

  if (victim->in_room != in_room) {
    send_to_char("Your victim is no longer here.\n\r");
    return NULL;
  }

  return victim;
}

void char_data::charge_mana(int skill, int success) {
  spell_info *ability;

  ability=spell_by_number(skill);

  use_mana(success ? ability->min_usesmana : (ability->min_usesmana / 2));
}

