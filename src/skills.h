#ifndef SKILLS_H
#define SKILLS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/04/18 19:07:12 $
*  $Revision: 1.8 $
*/

int go_direction(struct char_data* ch, int dir, int tracking);

bool SkillSave (int clss,struct char_data *ch,struct char_data *target);
int can_do(struct char_data* ch, int skill, bool quiet, bool concentration = true);
struct char_data *set_target(struct char_data *ch, const char *arg, int skill);
void fix_mob_bits(struct char_data *mob);
void stun_opponent(struct char_data* ch,
                   struct char_data* victim,
                   int skill,
                   int bonus,
                   int immunities);
void weaken_stun(char_data* ch, int damage);
void charge_mana(struct char_data *ch, int skill, int success);


#endif
