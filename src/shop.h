#ifndef SHOP_H
#define SHOP_H

/*
*  $Author: egreen $
*  $Date: 1996/03/21 07:09:01 $
*  $Revision: 1.4 $
*/

void boot_the_shops(void);
void kill_shops(void);
int shop_keeper(struct char_data *targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp);
void check_shops(struct char_data* ch);

#endif
