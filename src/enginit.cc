/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:18 $
*  $Revision: 1.11.2.1 $
*/

#include "system.h"

#include <cstdio>

#include "spells.h"
#include "engine.h"
#include "multiclass.h"
#include "db.h"
#include "utils.h"
#include "periodic.h"

/*------------------------ CLASS INIT ROUTINE -------------------------*/

void init_skills(char_data *ch, int clss) {
    int			level;

    if(!(ch->clss & (1 << clss))) {
        ch->clss |= 1 << clss;
        level = ch->level[clss] = GET_MAX_LEVEL(ch);

        if(!ch->skills)
            SpaceForSkills(ch);

        spell_info::iterator it;

        for(it = spell_info::begin() ; it != spell_info::end() ; ++it) {
            spell_info	*spell = *it;

            if(spell && level >= spell->min_level[clss]) {
                ch->skills[spell->skill].learned =
                    IS_SET(spell->targets, TAR_SKILL) ? 95 : 90;
            }
        }
    }
}

/*-------------------------- MOB INIT ROUTINE -------------------------*/

void init_atts(char_data *ch, int mana, int move) {
    ch->max_mana=mana;      /* note: these values are in addition to */
    ch->max_move=move;      /* the mana and move mobs get based on   */
    GET_MANA(ch)=GET_MAX_MANA(ch); /* level and class. */
    GET_MOVE(ch)=GET_MAX_MOVE(ch);
}
