#ifndef SPELL_UTIL_H
#define SPELL_UTIL_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:15:01 $
*  $Revision: 1.15 $
*/

#include "structs.h"

bool saves_spell(char_data* ch, word save_type, long immune_type);
void stop_follower(char_data* ch, bool expire);
bool circle_follow(char_data* ch, char_data* vict);
void add_follower(char_data* ch, char_data* leader, bool quiet);
void die_follower(char_data* ch);
bool ImpSaveSpell(char_data* ch, word sve_type,
                  int mod, long immune_type);

void do_attack_spell(byte level, char_data* ch,
                     int type, int spell_no,
                     char_data* victim, obj_data* obj,
                     void (*proc)(byte level, char_data* ch,
                                  char_data* victim,
                                  obj_data* obj));
bool typecaster(char_data *ch, int area_affect, int spell_list[],
               const char *buf, int cmd);
void do_spell(byte level, char_data* ch,
              int type, int spell_no,
              char_data *victim, obj_data *obj,
              void (*proc)(byte level, char_data* ch, int type,
                           char_data* victim,
                           obj_data* obj));

byte saving_throws(char_data *ch, byte type);

#endif
