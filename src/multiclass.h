/*
*  $Author: dwb $
*  $Date: 1996/04/27 05:41:43 $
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
int GetMaxLevel(struct char_data* ch);
int ParseSingleClass(struct char_data *ch);
int WhichClass(char abbr);

#endif
