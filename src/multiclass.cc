/* ************************************************************************
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1995-8 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/09 06:58:01 $
*  $Revision: 1.22 $
************************************************************************* */

/*
**  Levels:  int levels[8]
*
*  $Author: dwb $
*  $Date: 2002/11/09 06:58:01 $
*  $Revision: 1.22 $
*/

/*
**  0 = Mage, 1 = cleric, 3 = thief, 2 = fighter
**  4 = paladin, 5 = druid, 6 = psionist, 7 = ranger
*/

/*
**
*/

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "opinion.h"
#include "race.h"
#include "multiclass.h"
#include "utility.h"
#include "db.h"
#include "utils.h"

/* forward declarations */
int GetALevel(const char_data *ch, int which);


int GetClassLevel(const char_data *ch, int clss) {

    if (IS_SET(ch->clss, clss)) {
        return GET_LEVEL(ch, ClassIndex(clss));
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

bool OnlyClass(const char_data *ch, int clss) {
    return (ch->clss ^ clss) == 0;
}

int HowManyClasses(const char_data *ch) {
    short i, tot=0;
    uword clss;

    for(clss = ch->clss, i = MAX_LEVEL_IND ; i >= 0 ; --i, clss >>= 1)
        if(clss & 1)
            tot++;

    return tot;
}


int BestFightingClass(const char_data *ch) {
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND))
        return WARRIOR_LEVEL_IND;
    if (GET_LEVEL(ch, PALADIN_LEVEL_IND))
        return PALADIN_LEVEL_IND;
    if (GET_LEVEL(ch, BARD_LEVEL_IND))
        return BARD_LEVEL_IND;
    if (GET_LEVEL(ch, CLERIC_LEVEL_IND))
        return CLERIC_LEVEL_IND;
    if (GET_LEVEL(ch, RANGER_LEVEL_IND))
        return RANGER_LEVEL_IND;
    if (GET_LEVEL(ch, THIEF_LEVEL_IND))
        return THIEF_LEVEL_IND;
    if (GET_LEVEL(ch, MAGE_LEVEL_IND))
        return MAGE_LEVEL_IND;
    if (GET_LEVEL(ch, SHIFTER_LEVEL_IND))
        return SHIFTER_LEVEL_IND;
    if (GET_LEVEL(ch, PSI_LEVEL_IND))
        return PSI_LEVEL_IND;
    if (GET_LEVEL(ch, DRUID_LEVEL_IND))
        return DRUID_LEVEL_IND;

    print_log("Massive error.. character has no recognized class: %s",
              GET_NAME(ch).c_str());

    return 1;
}

int BestMagicClass(const char_data *ch) {

    if (GET_LEVEL(ch, MAGE_LEVEL_IND))
        return MAGE_LEVEL_IND;
    if (GET_LEVEL(ch, CLERIC_LEVEL_IND))
        return CLERIC_LEVEL_IND;
    if (GET_LEVEL(ch, DRUID_LEVEL_IND))
        return DRUID_LEVEL_IND;
    if (GET_LEVEL(ch, PSI_LEVEL_IND))
        return PSI_LEVEL_IND;
    if (GET_LEVEL(ch, SHIFTER_LEVEL_IND))
        return SHIFTER_LEVEL_IND;
    if (GET_LEVEL(ch, PALADIN_LEVEL_IND))
        return PALADIN_LEVEL_IND;
    if (GET_LEVEL(ch, RANGER_LEVEL_IND))
        return RANGER_LEVEL_IND;
    if (GET_LEVEL(ch, BARD_LEVEL_IND))
        return BARD_LEVEL_IND;
    if (GET_LEVEL(ch, THIEF_LEVEL_IND))
        return THIEF_LEVEL_IND;
    if (GET_LEVEL(ch, WARRIOR_LEVEL_IND))
        return WARRIOR_LEVEL_IND;

    print_log("Massive error.. character has no recognized class: %s",
              GET_NAME(ch).c_str());

    return 1;
}

int GetSecMaxLev(const char_data *ch) {
    return GetALevel(ch, 2);
}

int GetALevel(const char_data *ch, int which) {
    byte ind[MAX_LEVEL_IND+1];
    int i,j,k;

    for (i=0; i<= MAX_LEVEL_IND; i++) {
        ind[i] = GET_LEVEL(ch,i);
    }

    /*
    *  chintzy sort. (just to prove that I did learn something in college)
     */
    // aka bubble sort improved?? - Smith :P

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

int GetThirdMaxLev(const char_data *ch) {
    return GetALevel(ch, 3);
}

int GetMaxLevel(const char_data *ch) {
    register int max=0, i;

    for (i=0; i<= MAX_LEVEL_IND; i++) {
        if (GET_LEVEL(ch, i) > max)
            max = GET_LEVEL(ch,i);
    }

    return max;
}

int GetTotLevel(const char_data *ch) {
    int x, tot=0;

    for (x=0; x<=MAX_LEVEL_IND; x++)
        tot+=GET_LEVEL(ch, x);

    return tot;
}

int BestClass(const char_data *ch) {

    int max=0, clss=0, i;

    for (i=0; i<= MAX_LEVEL_IND; i++)
        if (max < GET_LEVEL(ch,i)) {
            max = GET_LEVEL(ch, i);
            clss = i;
        }

    if (max == 0) /* eek */
        abort();

    return clss;

}

int ParseSingleClass(const char_data *ch) {
    int	i;

    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
        if(HasClass(ch, 1 << i))
            return i;

    return 2; /* Default to warrior */
}

int WhichClass(char abbr) {
    int	clss = -1;

    switch(tolower(abbr)) {
    case 'm':
        clss=MAGE_LEVEL_IND;
        break;
    case 'c':
        clss=CLERIC_LEVEL_IND;
        break;
    case 'w':
        clss=WARRIOR_LEVEL_IND;
        break;
    case 't':
        clss=THIEF_LEVEL_IND;
        break;
    case 'p':
        clss=PALADIN_LEVEL_IND;
        break;
    case 'd':
        clss=DRUID_LEVEL_IND;
        break;
    case 's':
        clss=PSI_LEVEL_IND;
        break;
    case 'r':
        clss=RANGER_LEVEL_IND;
        break;
    case 'h':
        clss=SHIFTER_LEVEL_IND;
        break;
    case 'b':
        clss=BARD_LEVEL_IND;
        break;
    }

    return clss;
}

