/*
**  Levels:  int levels[8]
*
*  $Author: dwb $
*  $Date: 1996/04/27 05:41:43 $
*  $Revision: 1.8 $
*/

/*
**  0 = Mage, 1 = cleric, 3 = thief, 2 = fighter
**  4 = paladin, 5 = druid, 6 = psionist, 7 = ranger
*/

/*
**  
*/

#include "config.h"

#include <stdio.h>
#include <string.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <ctype.h>

#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "limits.h"
#include "opinion.h"
#include "race.h"
#include "multiclass.h"
#include "utility.h"
#include "db.h"
#include "utils.h"

/* forward declarations */
int GetALevel(struct char_data *ch, int which);


int GetClassLevel(struct char_data *ch, int clss)
{

  if (IS_SET(ch->clss, clss)) {
    return(GET_LEVEL(ch, ClassIndex(clss)));
  }
  return(0);
}

int ClassIndex(int clss)
{
    if (clss & 1) return(0);
    if (clss & 2) return(1);
    if (clss & 4) return(2);
    if (clss & 8) return(3);
    if (clss & 16) return(4);
    if (clss & 32) return(5);
    if (clss & 64) return(6);
    if (clss & 128) return(7);
    if (clss & 256) return(8);

    print_log("CountBits: Bad Class: %d", clss);
    return -1;
}

int OnlyClass( struct char_data *ch, int clss)
{
  return (ch->clss ^ clss) == 0;
}

int HowManyClasses(struct char_data *ch)
{
    short i, tot=0;
    uword clss;
    
    for(clss = ch->clss, i = MAX_LEVEL_IND ; i >= 0 ; --i, clss >>= 1)
	if(clss & 1)
	    tot++;

    return tot;
}


int BestFightingClass(struct char_data *ch)
{
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND))     
	return(WARRIOR_LEVEL_IND);
    if (GET_LEVEL(ch, PALADIN_LEVEL_IND))
	return(PALADIN_LEVEL_IND);
    if (GET_LEVEL(ch, CLERIC_LEVEL_IND)) 
	return(CLERIC_LEVEL_IND);
    if (GET_LEVEL(ch, RANGER_LEVEL_IND))
	return(RANGER_LEVEL_IND);
    if (GET_LEVEL(ch, THIEF_LEVEL_IND)) 
	return(THIEF_LEVEL_IND);
    if (GET_LEVEL(ch, MAGE_LEVEL_IND)) 
	return(MAGE_LEVEL_IND);
    if (GET_LEVEL(ch, SHIFTER_LEVEL_IND))
	return (SHIFTER_LEVEL_IND);
    if (GET_LEVEL(ch, PSI_LEVEL_IND))
	return(PSI_LEVEL_IND);
    if (GET_LEVEL(ch, DRUID_LEVEL_IND))
	return(DRUID_LEVEL_IND);
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND))
	return (WARRIOR_LEVEL_IND); /* second part of the mob thaco fix */
 
    print_log("Massive error.. character has no recognized class: %s", 
	      GET_NAME(ch));

    return(1);
}

int BestThiefClass(struct char_data *ch)
{
    if (GET_LEVEL(ch, THIEF_LEVEL_IND)) 
	return(THIEF_LEVEL_IND);
    if (GET_LEVEL(ch, RANGER_LEVEL_IND))
	return(RANGER_LEVEL_IND);
    if (GET_LEVEL(ch, PSI_LEVEL_IND))
	return(PSI_LEVEL_IND);
    if (GET_LEVEL(ch, DRUID_LEVEL_IND))
	return(DRUID_LEVEL_IND);
    if (GET_LEVEL(ch, MAGE_LEVEL_IND)) 
	return(MAGE_LEVEL_IND);
    if (GET_LEVEL(ch, SHIFTER_LEVEL_IND))
	return (SHIFTER_LEVEL_IND);
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND)) 
	return(WARRIOR_LEVEL_IND);
    if (GET_LEVEL(ch, CLERIC_LEVEL_IND)) 
	return(CLERIC_LEVEL_IND);
    if (GET_LEVEL(ch, PALADIN_LEVEL_IND))
	return(PALADIN_LEVEL_IND);
 
    print_log("Massive error.. character has no recognized class: %s",
	      GET_NAME(ch));

    return(1);
}

int BestMagicClass(struct char_data *ch)
{

    if (GET_LEVEL(ch, MAGE_LEVEL_IND)) 
	return(MAGE_LEVEL_IND);
    if (GET_LEVEL(ch, CLERIC_LEVEL_IND)) 
	return(CLERIC_LEVEL_IND);
    if (GET_LEVEL(ch, DRUID_LEVEL_IND))
	return(DRUID_LEVEL_IND);
    if (GET_LEVEL(ch, PSI_LEVEL_IND))
	return(PSI_LEVEL_IND);
    if (GET_LEVEL(ch, SHIFTER_LEVEL_IND))
	return (SHIFTER_LEVEL_IND);
    if (GET_LEVEL(ch, PALADIN_LEVEL_IND))
	return(PALADIN_LEVEL_IND);
    if (GET_LEVEL(ch, RANGER_LEVEL_IND))
	return(RANGER_LEVEL_IND);
    if (GET_LEVEL(ch, THIEF_LEVEL_IND)) 
	return(THIEF_LEVEL_IND);
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND)) 
	return(WARRIOR_LEVEL_IND);
 
    print_log("Massive error.. character has no recognized class: %s", 
	      GET_NAME(ch));

    return(1);
}

int GetSecMaxLev(struct char_data *ch)
{
   return(GetALevel(ch, 2));
}

int GetALevel(struct char_data *ch, int which)
{
    byte ind[8];
    int i,j,k;
    
    for (i=0; i<= MAX_LEVEL_IND; i++) {
	ind[i] = GET_LEVEL(ch,i);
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
	return(ind[which]);
    }

    return 0;
}

int GetThirdMaxLev(struct char_data *ch)
{
   return(GetALevel(ch, 3));
}

int GetMaxLevel(struct char_data *ch)
{
  register int max=0, i;

  for (i=0; i<= MAX_LEVEL_IND; i++) {
    if (GET_LEVEL(ch, i) > max)
      max = GET_LEVEL(ch,i);
  }

  return(max);
}

int GetTotLevel(struct char_data *ch)
{
  int x, tot=0;

  for (x=0; x<=MAX_LEVEL_IND; x++)
    tot+=GET_LEVEL(ch, x);

  return (tot);
}

void StartLevels(struct char_data *ch)
{

  if (IS_SET(ch->clss, CLASS_MAGIC_USER)) {
    advance_level(ch, MAGE_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_CLERIC)) {
    advance_level(ch, CLERIC_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_WARRIOR)) {
    advance_level(ch, WARRIOR_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_THIEF)) {
    advance_level(ch, THIEF_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_PALADIN)) {
    advance_level(ch, PALADIN_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_DRUID)) {
    advance_level(ch, DRUID_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_PSI)) {
    advance_level(ch, PSI_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_RANGER)) {
    advance_level(ch, RANGER_LEVEL_IND);
  }
  if (IS_SET(ch->clss, CLASS_SHIFTER)) {
    advance_level(ch, SHIFTER_LEVEL_IND);
  }
}


int BestClass(struct char_data *ch)
{

  int max=0, clss=0, i;

  for (i=0; i<= MAX_LEVEL_IND; i++)
    if (max < GET_LEVEL(ch,i)) {
      max = GET_LEVEL(ch, i);
      clss = i;
    }

  if (max == 0) /* eek */
    abort();

  return(clss);

}

int ParseSingleClass(struct char_data *ch)
{
    if(HasClass(ch, CLASS_MAGIC_USER))
      return(0); 
    if(HasClass(ch, CLASS_CLERIC))
      return(1);
    if(HasClass(ch, CLASS_WARRIOR))
      return(2);
    if(HasClass(ch, CLASS_THIEF))
      return(3);
    if(HasClass(ch, CLASS_PALADIN))
      return(4);
    if(HasClass(ch, CLASS_DRUID))
      return(5);
    if(HasClass(ch, CLASS_PSI))
      return(6);
    if(HasClass(ch, CLASS_RANGER))
      return(7);
  
    return(2); /* Default to warrior */   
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
    }

    return clss;
}

