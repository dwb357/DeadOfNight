/**************************************************************************
 *  file: limits.c , Limit and gain control module.        Part of DIKUMUD *
 *  Usage: Procedures controling gain and limit.     *                     *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/27 11:02:05 $
*  $Revision: 1.17.4.1 $
 ************************************************************************* */

#include "config.h"

#include <cstdio>
#include <cassert>
#if USE_stdlib
#include <cstdlib>
#endif
    
#include "structs.h"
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
int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6)
{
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
int char_data::mana_limit() {
    int max;
  
    max = 100;

    if (IS_PC(this))
    {
      if (HasClass(this, CLASS_MAGIC_USER)) {
	max += GET_LEVEL(this, MAGE_LEVEL_IND) * 10;
      } else if (HasClass(this, CLASS_PSI)) {
	max += GET_LEVEL(this, PSI_LEVEL_IND) * 10;
      } else if (HasClass(this, CLASS_CLERIC)) {
	max += GET_LEVEL(this, CLERIC_LEVEL_IND) * 8;
      } else if (HasClass(this, CLASS_BARD)) {
	max += GET_LEVEL(this, BARD_LEVEL_IND) * 8;
      } else if (HasClass(this, CLASS_DRUID)) {
	max += GET_LEVEL(this, DRUID_LEVEL_IND) * 8;
      } else if (HasClass(this, CLASS_PALADIN)) {
	max += GET_LEVEL(this, PALADIN_LEVEL_IND) * 6;
      } else if (HasClass(this, CLASS_RANGER)) {
	max += GET_LEVEL(this, RANGER_LEVEL_IND) * 6;
      } else if (HasClass(this, CLASS_SHIFTER)) {
        max += GET_LEVEL(this, SHIFTER_LEVEL_IND) * 5;
      }  else { 
	max = 100;
      }
    }

    max += max_mana;	/* bonus mana */
  
    return max;
}


int char_data::hit_limit() {
    int max;
  
    if (IS_PC(this))
	max = max_hit +
	    graf(age().year, 2,4,17,14,8,4,3);
    else 
	max = max_hit;
  
  
    /* Class/Level calculations */
  
    /* Skill/Spell calculations */
  
    return max;
}


int char_data::move_limit() {
    int max;
  
    if (IS_PC(this))
	max = 100 + age().year + GET_MAX_LEVEL(this);
    else
	max = 2 * GET_MAX_LEVEL(this);

    if (IsRideable(this))
	max *= 2;
  
    if (GET_RACE(this) == RACE_DWARF)
	max -= 30;
    else if (GET_RACE(this) == RACE_ELF)
	max += 25;

    max += max_move;	/* move bonus */
  
    return max;
}

int IsRideable( struct char_data *ch)
{
    return IS_SET(ch->mob_act, ACT_STEED);
}

void char_data::use_mana(int mana_in) {
    if(mana_in > 0)
    {
	int	lim = GET_MANA(this);
	
	if(mana_in > lim)
	    mana_in = lim;
	GET_MANA(this) -= mana_in;
    }
    else if(mana_in < 0)
    {
	mana_in *= -1;
	
	int	lim = GET_MAX_MANA(this) - GET_MANA(this);

	if(mana_in > lim)
	    mana_in = lim;
	GET_MANA(this) += mana_in;
    }

    OccurToMob(NULL, occurDamage, updateMana, (const char*) mana_in);
    
    update_regens(updateMana);
}

void char_data::use_move(int mv) {
    if(mv > 0)
    {
	int	lim = GET_MOVE(this);
	
	if(mv > lim)
	    mv = lim;
	GET_MOVE(this) -= mv;
    }
    else if(mv < 0)
    {
	mv *= -1;
	
	int	lim = GET_MAX_MOVE(this) - GET_MOVE(this);

	if(mv > lim)
	    mv = lim;
	GET_MOVE(this) += mv;
    }

    OccurToMob(NULL, occurDamage, updateMove, (const char*) mv);
    
    update_regens(updateMove);
}


void char_data::use_hp(int hit_in) {
    if(hit_in > 0)
    {
	int	lim = GET_HIT(this) + 10;
	
	if(hit_in > lim)
	    hit_in = lim;
	GET_HIT(this) -= hit_in;
    }
    else if(hit_in < 0)
    {
	hit_in *= -1;
	
	int	lim = GET_MAX_HIT(this) - GET_HIT(this);

	if(hit_in > lim)
	    hit_in = lim;
	GET_HIT(this) += hit_in;
    }

    OccurToMob(NULL, occurDamage, updateHP, (const char*) hit_in);
    
    update_regens(updateHP);
}
