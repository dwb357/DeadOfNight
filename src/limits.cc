/**************************************************************************
 *  file: limits.c , Limit and gain control module.        Part of DIKUMUD *
 *  Usage: Procedures controling gain and limit.     *                     *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/19 13:28:39 $
*  $Revision: 1.18.2.1 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "comm.h"
#include "race.h"
#include "constants.h"
#include "multiclass.h"
#include "utils.h"
#include "utility.h"
#include "db.h"
#include "fight.h"
#include "handler.h"
#include "act.h"
#include "recept.h"
#include "spec.h"
#include "utils.h"
#include "periodic.h"

/* When age < 15 return the value p0 */
/* When age in 15..29 calculate the line between p1 & p2 */
/* When age in 30..44 calculate the line between p2 & p3 */
/* When age in 45..59 calculate the line between p3 & p4 */
/* When age in 60..79 calculate the line between p4 & p5 */
/* When age >= 80 return the value p6 */
int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6) {
    if (age < 15)
        return(p0);					/* < 15   */
    else if (age <= 29)
        return (int) (p1+(((age-15)*(p2-p1))/15));	/* 15..29 */
    else if (age <= 44)
        return (int) (p2+(((age-30)*(p3-p2))/15));	/* 30..44 */
    else if (age <= 59)
        return (int) (p3+(((age-45)*(p4-p3))/15));	/* 45..59 */
    else if (age <= 79)
        return (int) (p4+(((age-60)*(p5-p4))/20));	/* 60..79 */
    else
        return(p6);					/* >= 80 */
}


/* The three MAX functions define a characters Effective maximum */
/* Which is NOT the same as the ch->max_xxxx !!!          */
int mana_limit(struct char_data *ch) {
    int max;

    max = 100;

    if (IS_PC(ch)) {
        if (HasClass(ch, CLASS_MAGIC_USER)) {
            max += GET_LEVEL(ch, MAGE_LEVEL_IND) * 10;
        } else if (HasClass(ch, CLASS_PSI)) {
            max += GET_LEVEL(ch, PSI_LEVEL_IND) * 10;
        } else if (HasClass(ch, CLASS_CLERIC)) {
            max += GET_LEVEL(ch, CLERIC_LEVEL_IND) * 8;
        } else if (HasClass(ch, CLASS_BARD)) {
            max += GET_LEVEL(ch, BARD_LEVEL_IND) * 8;
        } else if (HasClass(ch, CLASS_DRUID)) {
            max += GET_LEVEL(ch, DRUID_LEVEL_IND) * 8;
        } else if (HasClass(ch, CLASS_PALADIN)) {
            max += GET_LEVEL(ch, PALADIN_LEVEL_IND) * 6;
        } else if (HasClass(ch, CLASS_RANGER)) {
            max += GET_LEVEL(ch, RANGER_LEVEL_IND) * 6;
        } else if (HasClass(ch, CLASS_SHIFTER)) {
            max += GET_LEVEL(ch, SHIFTER_LEVEL_IND) * 5;
        }  else {
            max = 100;
        }
    }

    max += ch->max_mana;	/* bonus mana */

    return(max);
}


int hit_limit(struct char_data *ch) {
    int max;

    if (IS_PC(ch))
        max = (ch->max_hit) +
              (graf(age(ch).year, 2,4,17,14,8,4,3));
    else
        max = (ch->max_hit);


    /* Class/Level calculations */

    /* Skill/Spell calculations */

    return (max);
}


int move_limit(struct char_data *ch) {
    int max;

    if (IS_PC(ch))
        max = 100 + age(ch).year + GET_MAX_LEVEL(ch);
    else
        max = 2 * GET_MAX_LEVEL(ch);

    if (IsRideable(ch))
        max *= 2;

    if (GET_RACE(ch) == RACE_DWARF)
        max -= 30;
    else if (GET_RACE(ch) == RACE_ELF)
        max += 25;

    max += ch->max_move;	/* move bonus */

    return (max);
}

int IsRideable( struct char_data *ch) {
    return IS_SET(ch->mob_act, ACT_STEED);
}

void use_mana(struct char_data* ch, int mana) {
    if(mana > 0) {
        int	lim = GET_MANA(ch);

        if(mana > lim)
            mana = lim;
        GET_MANA(ch) -= mana;
    } else if(mana < 0) {
        mana *= -1;

        int	lim = GET_MAX_MANA(ch) - GET_MANA(ch);

        if(mana > lim)
            mana = lim;
        GET_MANA(ch) += mana;
    }

    OccurToMob(ch, NULL, occurDamage, updateMana, (const char*) mana);

    update_regens(ch, updateMana);
}

void use_move(struct char_data* ch, int move) {
    if(move > 0) {
        int	lim = GET_MOVE(ch);

        if(move > lim)
            move = lim;
        GET_MOVE(ch) -= move;
    } else if(move < 0) {
        move *= -1;

        int	lim = GET_MAX_MOVE(ch) - GET_MOVE(ch);

        if(move > lim)
            move = lim;
        GET_MOVE(ch) += move;
    }

    OccurToMob(ch, NULL, occurDamage, updateMove, (const char*) move);

    update_regens(ch, updateMove);
}


void use_hp(struct char_data* ch, int hit) {
    if(hit > 0) {
        int	lim = GET_HIT(ch) + 10;

        if(hit > lim)
            hit = lim;
        GET_HIT(ch) -= hit;
    } else if(hit < 0) {
        hit *= -1;

        int	lim = GET_MAX_HIT(ch) - GET_HIT(ch);

        if(hit > lim)
            hit = lim;
        GET_HIT(ch) += hit;
    }

    OccurToMob(ch, NULL, occurDamage, updateHP, (const char*) hit);

    update_regens(ch, updateHP);
}
