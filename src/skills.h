#ifndef SKILLS_H
#define SKILLS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.9.4.1 $
*/

int go_direction(char_data* ch, int dir, int tracking);

bool SkillSave (int clss,char_data *ch,char_data *target);
int can_do(char_data* ch, int skill, bool quiet, bool concentration = true);
char_data *set_target(char_data *ch, const char *arg, int skill);
void fix_mob_bits(char_data *mob);
void stun_opponent(char_data* ch,
                   char_data* victim,
                   int skill,
                   int bonus,
                   int immunities);
void weaken_stun(char_data* ch, int damage);
void charge_mana(char_data *ch, int skill, int success);


#endif
