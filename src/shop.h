#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:36 $
*  $Revision: 1.6.2.1 $
*/

void boot_the_shops(void);
void kill_shops(void);
int shop_keeper(struct char_data *targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp);
void check_shops(struct char_data* ch);

#endif
