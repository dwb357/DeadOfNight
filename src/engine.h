#ifndef ABILENGINE_H
#define ABILENGINE_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/08 14:38:19 $
*  $Revision: 1.11 $
*/

#define NO_CUSTOM_MOBS 0   /* set to 0 when custom mobs are implemented */
#define MAX_SET_SIZE  11   /* max # of 10 spells/skills per ability set */

#include "structs.h"
#include "spelltab.h"

/* prototypes for abilengi.c (ability engine) */

bool can_perform (const char_data *ch);
bool need_to_stand (char_data *ch);
bool need_mana_rest (const char_data *ch);
bool need_hp_rest (const char_data *ch);
bool need_move_rest (const char_data *ch);
void need_to_rest (char_data *ch);
bool is_spell (const spell_info *ability);
bool enough_mana_move (const char_data *ch, const spell_info *ability);
bool can_do_ability_in_room (char_data *ch, spell_info *ability);
char_data *get_a_victim (char_data *ch, spell_info *ability);
void ability_cost (char_data *ch, spell_info *ability, int pass);
int best_ability (int size, int rank[MAX_SET_SIZE], int storage[MAX_SET_SIZE]);
bool pass_concentration (char_data *ch, spell_info *ability);
bool ability_routine (char_data *ch, char_data* opp,
                     int ability_set[MAX_SET_SIZE]);
bool ability_engine (char_data *ch, char_data* opp,
                    int abilities[][MAX_SET_SIZE]);
bool do_abilities (char_data *ch, char_data* opp,
                  int fight[][MAX_SET_SIZE], int peace[][MAX_SET_SIZE]);
void init_atts(char_data *ch, int mana, int move);
void init_skills(char_data *ch, int clss);

/* prototypes for abillogi.c (logic routines) */

int logic_null (char_data *ch, char_data *vict);
int logic_saves (char_data *vict, word save_type, long immune_type);
int logic_skill_saves (int clss, char_data *ch, char_data *vict);


/* prototypes for abilprec.c (pre_call routines) */

void pre_null (char_data *ch, char_data *vict);


#endif
