#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:18 $
*  $Revision: 1.7 $
*/

#include "structs.h"
#include "occur.h"

void boot_the_shops(void);
void kill_shops(void);
int shop_keeper(struct char_data *targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp);
void check_shops(struct char_data* ch);

#endif
