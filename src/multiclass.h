#ifndef MULTICLASS_H
#define MULTICLASS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/08 14:38:21 $
*  $Revision: 1.13 $
*/

#include "structs.h"

int GetClassLevel(const char_data *ch, int clss);
int ClassIndex(int num);
bool OnlyClass(const char_data *ch, int clss);
#define HasClass(__ch, __clss)	IS_SET((__ch)->clss, __clss)
int HowManyClasses(const char_data *ch);
int BestClass(const char_data* ch);
int BestFightingClass(const char_data *ch);
int BestMagicClass(const char_data *ch);
int GetMaxLevel(const char_data *ch);
int GetSecMaxLev(const char_data* ch);
int GetThirdMaxLev(const char_data* ch);

int GetTotLevel(const char_data *ch);
void StartLevels(char_data *ch);
int ParseSingleClass(const char_data *ch);
int WhichClass(char abbr);


#endif
