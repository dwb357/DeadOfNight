#ifndef MULTICLASS_H
#define MULTICLASS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.11 $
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


#endif
