#ifndef CASINO_H
#define CASINO_H

/*
*  $Author: thrytis $
*  $Date: 1995/04/29 08:09:09 $
*  $Revision: 2.30 $
*/

int check_blackjack(struct char_data* ch);
int do_blackjack_exit(struct char_data* ch);
int do_blackjack_enter(struct char_data* ch);
void do_bj_hit(struct char_data* ch, const char* arg, int cmd);

#endif

    
