#ifndef CASINO_H
#define CASINO_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:29 $
*  $Revision: 1.3.2.1 $
*/

int check_blackjack(struct char_data* ch);
int do_blackjack_exit(struct char_data* ch);
int do_blackjack_enter(struct char_data* ch);
void do_bj_hit(struct char_data* ch, const char* arg, int cmd);

#endif

    
