#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.9.4.1 $
*/

#include "structs.h"
#include "occur.h"

void boot_the_shops(void);
void kill_shops(void);
int shop_keeper(char_data *targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
void check_shops(char_data* ch);

#endif
