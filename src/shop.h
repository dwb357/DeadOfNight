#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.10 $
*/

#include "structs.h"
#include "occur.h"

void boot_the_shops(void);
void kill_shops(void);
bool shop_keeper(char_data *targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
void check_shops(char_data* ch);

#endif
