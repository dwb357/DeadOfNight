/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwbx $
*  $Date: 1998/06/23 20:27:36 $
*  $Revision: 1.3 $
*/

#ifndef MOBACT_H
#define MOBACT_H

void mobile_activity(struct char_data* ch);
int SameRace(struct char_data* ch1, struct char_data* ch2);
int mobile_wander(struct char_data* ch);
void FindABetterWeapon(struct char_data* mob);
int MobHunt(struct char_data* ch);
void check_mobile_activity(int pulse);
void do_attack(char_data* ch, char_data* vict);

#endif
