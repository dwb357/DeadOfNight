/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/10/12 09:32:52 $
*  $Revision: 1.19 $
*/
#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "spells.h"
#include "db.h"
#include "spell_proc.h"
#include "utility.h"
#include "util_num.h"
#include "multiclass.h"
#include "act.h"
#include "utils.h"
#include "occur.h"
#include "spelltab.h"
#include "fight.h"

class breaths {
public:
    int number;
    int mana_cost;
};

/* 5 breath types ranked in ascending order of strength */
static breaths bweapons[] = {    /* func, mana cost */
                                       { SPELL_POISON_GAS_BREATH, 10 },
                                       { SPELL_FROST_BREATH, 20 },
                                       { SPELL_LIGHTNING_BREATH, 30 },
                                       { SPELL_ACID_BREATH, 40 },
                                       { SPELL_FIRE_BREATH, 50 }
                                   };

void breath_weapon(char_data *ch, int mana_cost, int numb) {
    spell_info*		spell;

    act("You rear back and inhale...", true,ch,0,0,TO_CHAR);
    act("$n rears back and inhales...",true,ch,0,0,TO_ROOM);

    if ((spell = spell_info::SpellByNumber(numb)) != NULL) {
        /* give the suckers a chance to get away */
        CHAR_IN_GDLIST(tmp, real_roomp(ch->in_room)->people)
            if (tmp!=ch && !IS_IMMORTAL(tmp) && AWAKE(tmp) && !IsImmune(tmp, IMM_FEAR))
                do_flee(tmp, "", 0);
        END;

        act("You breathe...", true,ch,0,0,TO_CHAR);
        act("$n breathes...",true,ch,0,0,TO_ROOM);

        spell->spell(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, 0);
        use_mana(ch, mana_cost);
    } else {
        act("You breathe... cough and sputter...", true,ch,0,0,TO_CHAR);
        act("$n breathes... coughs and sputters...",true,ch,0,0,TO_ROOM);
    }
}

bool BreathWeapon(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    if(type != occurCombat && type != occurFume)
        return false;

    // only 50% chance of using breath weapon
    if (AWAKE(targ) && !cmd && targ->fighting && number(1, 2) == 1)
        return use_breath(targ, "", 0);

    return false;
}


void do_breath(COMMAND_ARGS) {
    use_breath(ch, argument, cmd);

    WAIT_STATE(ch, PULSE_VIOLENCE);
}

bool use_breath(char_data* ch, const char* argument, int cmd) {
    int index;

    if (check_peaceful(ch,"That wouldn't be nice at all.\n\r"))
        return false;

    if (GET_RACE(ch) != RACE_DRAGON) {
        send_to_char("You aren't a dragon. Try not brushing for a while if you want killer breath.\n\r", ch);
        return false;
    }

    if (IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("You are too indecisive to do it.\n\r",ch);
        return false;
    }

    /* choose best of the 5 breath weapons based on level */
    /* if we don't have the mana for it, then try next lower one */
    for(index = bound(0, GET_MAX_LEVEL(ch) / 10, 4) ; index >= 0 ; --index) {
        if (GET_MANA(ch) >= bweapons[index].mana_cost) {
            breath_weapon(ch, bweapons[index].mana_cost,
                          bweapons[index].number);
            return true;
        }
    }

    return false;
}
