/* ************************************************************************
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1995-8 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:26 $
*  $Revision: 1.14 $
************************************************************************* */

/*
**  Levels:  int levels[8]
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:26 $
*  $Revision: 1.14 $
*/

/*
**  0 = Mage, 1 = cleric, 3 = thief, 2 = fighter
**  4 = paladin, 5 = druid, 6 = psionist, 7 = ranger
*/

/*
**  
*/

#include "config.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif
#include <cctype>

#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "opinion.h"
#include "race.h"
#include "multiclass.h"
#include "utility.h"
#include "db.h"
#include "utils.h"

void char_data::SET_MAX_LEVEL(int l) {
    if(l <= 0) l = GetMaxLevel();
    max_level = l;
}

void char_data::SET_MOB_LEVEL(int l) {
    if(l <= 0) l = max_level;
    mob_level = l;
}

int char_data::GetClassLevel(int clss_in) {
  if (IS_SET(clss, clss_in)) {
    return GET_LEVEL(this, ClassIndex(clss_in));
  }
  return 0;
}

int ClassIndex(int clss) {
    int		i;
    
    for(i = 0 ; i < MAX_LEVEL_IND ; ++i)
	if(clss & (1 << i))
	    return i;
    
    print_log("CountIndex: Bad Class: %d", clss);
    return -1;
}

int char_data::OnlyClass(int clss_in) {
  return (clss ^ clss_in) == 0;
}

int char_data::HowManyClasses() {
    short i, tot=0;
    uword clss_tmp;
    
    for(clss_tmp = clss, i = MAX_LEVEL_IND ; i >= 0 ; --i, clss_tmp >>= 1)
	if(clss_tmp & 1)
	    tot++;

    return tot;
}


int char_data::BestFightingClass() {
    if (GET_LEVEL(this, WARRIOR_LEVEL_IND))     
	return WARRIOR_LEVEL_IND;
    if (GET_LEVEL(this, PALADIN_LEVEL_IND))
	return PALADIN_LEVEL_IND;
    if (GET_LEVEL(this, BARD_LEVEL_IND))
	return BARD_LEVEL_IND;
    if (GET_LEVEL(this, CLERIC_LEVEL_IND)) 
	return CLERIC_LEVEL_IND;
    if (GET_LEVEL(this, RANGER_LEVEL_IND))
	return RANGER_LEVEL_IND;
    if (GET_LEVEL(this, THIEF_LEVEL_IND)) 
	return THIEF_LEVEL_IND;
    if (GET_LEVEL(this, MAGE_LEVEL_IND)) 
	return MAGE_LEVEL_IND;
    if (GET_LEVEL(this, SHIFTER_LEVEL_IND))
	return SHIFTER_LEVEL_IND;
    if (GET_LEVEL(this, PSI_LEVEL_IND))
	return PSI_LEVEL_IND;
    if (GET_LEVEL(this, DRUID_LEVEL_IND))
	return DRUID_LEVEL_IND;

    print_log("Massive error.. character has no recognized class: %s", 
	      GET_NAME(this));

    return 1;
}

int char_data::BestMagicClass() {
    if (GET_LEVEL(this, MAGE_LEVEL_IND)) 
	return MAGE_LEVEL_IND;
    if (GET_LEVEL(this, CLERIC_LEVEL_IND)) 
	return CLERIC_LEVEL_IND;
    if (GET_LEVEL(this, DRUID_LEVEL_IND))
	return DRUID_LEVEL_IND;
    if (GET_LEVEL(this, PSI_LEVEL_IND))
	return PSI_LEVEL_IND;
    if (GET_LEVEL(this, SHIFTER_LEVEL_IND))
	return SHIFTER_LEVEL_IND;
    if (GET_LEVEL(this, PALADIN_LEVEL_IND))
	return PALADIN_LEVEL_IND;
    if (GET_LEVEL(this, RANGER_LEVEL_IND))
	return RANGER_LEVEL_IND;
    if (GET_LEVEL(this, BARD_LEVEL_IND)) 
	return BARD_LEVEL_IND;
    if (GET_LEVEL(this, THIEF_LEVEL_IND)) 
	return THIEF_LEVEL_IND;
    if (GET_LEVEL(this, WARRIOR_LEVEL_IND)) 
	return WARRIOR_LEVEL_IND;
 
    print_log("Massive error.. character has no recognized class: %s", 
	      GET_NAME(this));

    return 1;
}

int char_data::GetSecMaxLev() {
   return GetALevel(2);
}

int char_data::GetALevel(int which) {
    byte ind[MAX_LEVEL_IND];
    int i,j,k;
    
    for (i=0; i<= MAX_LEVEL_IND; i++) {
	ind[i] = GET_LEVEL(this,i);
    }

    /*
	*  chintzy sort. (just to prove that I did learn something in college)
	    */

    for (i = 0; i<= (MAX_LEVEL_IND-1); i++) {
	for (j=i+1;j<=MAX_LEVEL_IND;j++) {
	    if (ind[j] > ind[i]) {
		k = ind[i];
		ind[i] = ind[j];
		ind[j] = k;
	    }
	}
    }

    if (which > -1 && which <= MAX_LEVEL_IND) {
	return ind[which];
    }

    return 0;
}

int char_data::GetThirdMaxLev() {
   return GetALevel(3);
}

int char_data::GetMaxLevel() {
  register int max=0, i;

  for (i=0; i<= MAX_LEVEL_IND; i++) {
    if (GET_LEVEL(this, i) > max)
      max = GET_LEVEL(this,i);
  }

  return max;
}

int char_data::GetTotLevel() {
  int x, tot=0;

  for (x=0; x<=MAX_LEVEL_IND; x++)
    tot+=GET_LEVEL(this, x);

  return tot;
}

int char_data::BestClass() {
  int max=0, clss_tmp=0, i;

  for (i=0; i<= MAX_LEVEL_IND; i++)
    if (max < GET_LEVEL(this,i)) {
      max = GET_LEVEL(this, i);
      clss_tmp = i;
    }

  if (max == 0) {/* eek */
    print_log("BestClass - bad stuff happening");
    abort();
  }
  
  return clss_tmp;

}

int char_data::ParseSingleClass() {
    int	i;
    
    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
	if(HasClass(this, 1 << i))
	    return i;
    
    return 2; /* Default to warrior */   
}

int WhichClass(char abbr)
{
    int	clss = -1;
    
    switch(tolower(abbr))
    {
    case 'm':	clss=MAGE_LEVEL_IND;	break;
    case 'c':	clss=CLERIC_LEVEL_IND;	break;
    case 'w':	clss=WARRIOR_LEVEL_IND;	break;
    case 't':	clss=THIEF_LEVEL_IND;	break;
    case 'p':	clss=PALADIN_LEVEL_IND;	break;
    case 'd':	clss=DRUID_LEVEL_IND;	break;
    case 's':	clss=PSI_LEVEL_IND;	break;
    case 'r':	clss=RANGER_LEVEL_IND;	break;
    case 'h':	clss=SHIFTER_LEVEL_IND;	break;
    case 'b':	clss=BARD_LEVEL_IND;	break;
    }

    return clss;
}

