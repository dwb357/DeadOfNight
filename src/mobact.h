#ifndef MOBACT_H
#define MOBACT_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.6 $
*/

void mobile_activity(char_data* ch);
int SameRace(char_data* ch1, char_data* ch2);
int mobile_wander(char_data* ch);
void FindABetterWeapon(char_data* mob);
int MobHunt(char_data* ch);
void check_mobile_activity(int pulse);
void do_attack(char_data* ch, char_data* vict);

#endif
