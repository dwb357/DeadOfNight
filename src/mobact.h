#ifndef MOBACT_H
#define MOBACT_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.7 $
*/

void mobile_activity(char_data* ch);
bool SameRace(char_data* ch1, char_data* ch2);
bool mobile_wander(char_data* ch);
void FindABetterWeapon(char_data* mob);
bool MobHunt(char_data* ch);
void check_mobile_activity(int pulse);
void do_attack(char_data* ch, char_data* vict);

#endif
