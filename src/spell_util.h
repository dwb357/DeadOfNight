#ifndef SPELL_UTIL_H
#define SPELL_UTIL_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/11/25 07:06:22 $
*  $Revision: 1.12 $
*/

#include "structs.h"

bool saves_spell(struct char_data* ch, word save_type, long immune_type);
void stop_follower(struct char_data* ch, bool expire);
bool circle_follow(struct char_data* ch, struct char_data* vict);
void add_follower(struct char_data* ch, struct char_data* leader, bool quiet);
void die_follower(struct char_data* ch);
bool ImpSaveSpell(struct char_data* ch, word sve_type,
                  int mod, long immune_type);

void do_attack_spell(byte level, struct char_data* ch,
                     int type, int spell_no,
                     struct char_data* victim, struct obj_data* obj,
                     void (*proc)(byte level, struct char_data* ch,
                                  struct char_data* victim,
                                  struct obj_data* obj));
int typecaster(struct char_data *ch, int area_affect, int spell_list[],
               char *buf, int cmd);
void do_spell(byte level, struct char_data* ch,
              int type, int spell_no,
              struct char_data *victim, struct obj_data *obj,
              void (*proc)(byte level, struct char_data* ch, int type,
                           struct char_data* victim,
                           struct obj_data* obj));

byte saving_throws(struct char_data *ch, byte type);

#endif
