/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1998/02/16 00:05:46 $
*  $Revision: 1.5 $
*/

#ifndef MULTICLASS_H
#define MULTICLASS_H

int GetClassLevel(struct char_data *ch, int clss);
int ClassIndex(int num);
int OnlyClass( struct char_data *ch, int clss);
#define HasClass(__ch, __clss)	IS_SET((__ch)->clss, __clss)
int HowManyClasses(struct char_data *ch);
int BestClass(struct char_data* ch);
int BestFightingClass(struct char_data *ch);
int BestThiefClass(struct char_data *ch);
int BestMagicClass(struct char_data *ch);
int GetMaxLevel(struct char_data *ch);
int GetSecMaxLev(struct char_data* ch);
int GetThirdMaxLev(struct char_data* ch);

int GetTotLevel(struct char_data *ch);
void StartLevels(struct char_data *ch);
int ParseSingleClass(struct char_data *ch);
int WhichClass(char abbr);

inline void SET_MAX_LEVEL(char_data* ch, int l = -1)
{
    if(l <= 0) l = GetMaxLevel(ch);
    ch->max_level = l;
}

inline void SET_MOB_LEVEL(char_data* ch, int l = -1)
{
    if(l <= 0) l = ch->max_level;
    ch->mob_level = l;
}


#endif
