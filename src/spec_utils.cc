/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/12/12 13:30:49 $
*  $Revision: 1.29 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "constants.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "multiclass.h"
#include "act.h"
#include "util_num.h"
#include "utils.h"
#include "utility.h"
#include "spelltab.h"
#include "fight.h"
#include "spells.h"

const char *how_good(int percent) {
    if (percent == 0)
        return "not learned";
    else if (percent <= 10)
        return "awful";
    else if (percent <= 20)
        return "bad";
    else if (percent <= 40)
        return "poor";
    else if (percent <= 55)
        return "average";
    else if (percent <= 70)
        return "fair";
    else if (percent <= 80)
        return "good";
    else if (percent <= 85)
        return "very good";
    else
        return "Superb";
}

void npc_steal(char_data *ch,char_data *victim) {
    int gold;

    if(IS_NPC(victim))
        return;
    if(!IS_IMMORTAL(victim))
        return;

    if (AWAKE(victim) && (number(0,GET_MAX_LEVEL(ch)) == 0))
    {
        act("You discover that $n has $s hands in your wallet.",false,ch,0,victim,TO_VICT);
        act("$n tries to steal gold from $N.",true, ch, 0, victim, TO_NOTVICT);
    }
    else
    {
        /* Steal some gold coins */
        gold = GET_GOLD(victim) * number(1,10) /100;
        if (gold > 0)
	{
            GET_GOLD(ch) += gold;
            GET_GOLD(victim) -= gold;
        }
    }
}


/*************************************************************************/
/*** the following are semi-smart procs for various "type" casters     ***/
/*** the best spell is choosen from those available, instead of random ***/
/*************************************************************************/

int bestlevel(int spellno);
int choose_best(char_data *ch, const int* spell_list) {
    int best_spell = 0, best_rate = 0;
    spell_info* info = 0;
    char_data* victim = FindChar(ch->fighting);

    while(0 < *spell_list) {
        if((GET_MAX_LEVEL(ch) >= bestlevel(*spell_list)) &&
                (info = spell_by_number(*spell_list)) != 0 &&
                (info->logic(ch, victim) > best_rate)) {
            best_rate = info->logic(ch, victim);
            best_spell = *spell_list;
        }

        spell_list++;
    }

    return best_spell;
}

bool typecaster(char_data *ch, int area_affect, int spell_list[],
               const char *buf, CmdType cmd) {
    char_data *vict;
    spell_info *ability = 0;
    int choice;

    if ((cmd !=cmd_fake) || !AWAKE(ch))
        return false;

    if (!(vict = FindChar(ch->fighting)))
        return false;

    if(GET_POS(ch)<POSITION_STANDING) {
        if (IS_PC(ch))
            return false;
        if(GET_POS(ch) > POSITION_SITTING)
            return false;
        StandUp(ch);
        return true;
    }

    choice=0;
    if (area_affect > 0 &&
            ch->attackers > 1 &&
            GET_MAX_LEVEL(ch) >= bestlevel(area_affect) &&
            (ability = spell_by_number(area_affect)) != 0 &&
            ability->logic(ch, FindChar(ch->fighting)) > 0)
        ;
    else
        ability = spell_by_number(choose_best(ch, spell_list));

    if(ability) {
        act(buf, true, ch, 0, 0, TO_ROOM);
        ability->cast(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict);
        return true;
    }

    return false;
}



bool attack_convict(char_data* ch) {
    room_data* rp;

    if((rp = real_roomp(ch->in_room)) == NULL)
        return false;

    CHAR_IN_GDLIST(targ, rp->people) {
        const char*	why = NULL;

        if(IS_SET(targ->flags, PLR_LOSER)) {
            why = "$n says 'You LOSER! You don't deserve to liiive!'";
start_fighting:
            if(!IS_SET(rp->room_flags, PEACEFUL)) {
                act(why, false, ch, NULL, targ, TO_ROOM);
                hit(ch, targ, TYPE_UNDEFINED);
                return true;
            } else {
                act("$n spits on the floor and invites $N to step outside",
                    false, ch, NULL, targ, TO_ROOM);
                act("$n spits on the floor and invites you to step outside",
                    false, ch, NULL, targ, TO_VICT);
            }
        } else if(IS_SET(targ->flags, PLR_PKILLER)) {
            why = "$n screams 'Murder! Scum of the earth!'";
            goto start_fighting;
        } else if(IS_SET(targ->flags, PLR_THIEF)) {
            why = "$n screams 'You pathetic thieving scumbag!'";
            goto start_fighting;
        }
    } END;

    return false;
}


