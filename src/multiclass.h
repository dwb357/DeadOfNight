#ifndef MULTICLASS_H
#define MULTICLASS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:19 $
*  $Revision: 1.10.4.1 $
*/

#include "structs.h"

int GetClassLevel(char_data *ch, int clss);
int ClassIndex(int num);
int OnlyClass( char_data *ch, int clss);
#define HasClass(__ch, __clss)	IS_SET((__ch)->clss, __clss)
int HowManyClasses(char_data *ch);
int BestClass(char_data* ch);
int BestFightingClass(char_data *ch);
int BestMagicClass(char_data *ch);
int GetMaxLevel(char_data *ch);
int GetSecMaxLev(char_data* ch);
int GetThirdMaxLev(char_data* ch);

int GetTotLevel(char_data *ch);
void StartLevels(char_data *ch);
int ParseSingleClass(char_data *ch);
int WhichClass(char abbr);

inline void SET_MAX_LEVEL(char_data* ch, int l = -1) {
    if(l <= 0)
        l = GetMaxLevel(ch);
    ch->max_level = l;
}

inline void SET_MOB_LEVEL(char_data* ch, int l = -1) {
    if(l <= 0)
        l = ch->max_level;
    ch->mob_level = l;
}


#endif
