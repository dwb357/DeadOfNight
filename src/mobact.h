#ifndef MOBACT_H
#define MOBACT_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/08 14:38:21 $
*  $Revision: 1.8 $
*/

bool mobile_activity(char_data* ch);
bool SameRace(char_data* ch1, char_data* ch2);
bool mobile_wander(char_data* ch);
void FindABetterWeapon(char_data* mob);
bool MobHunt(char_data* ch);
void do_attack(char_data* ch, char_data* vict);

#endif
