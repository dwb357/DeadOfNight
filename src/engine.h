#ifndef ABILENGINE_H
#define ABILENGINE_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:18 $
*  $Revision: 1.9.4.1 $
*/

#define NO_CUSTOM_MOBS 0   /* set to 0 when custom mobs are implemented */
#define MAX_SET_SIZE  11   /* max # of 10 spells/skills per ability set */

#include "structs.h"
#include "spelltab.h"

/* prototypes for abilengi.c (ability engine) */

int can_perform (char_data *ch);
int need_to_stand (char_data *ch);
int need_mana_rest (char_data *ch);
int need_hp_rest (char_data *ch);
int need_move_rest (char_data *ch);
void need_to_rest (char_data *ch);
int is_spell (spell_info *ability);
int enough_mana_move (char_data *ch, spell_info *ability);
int can_do_ability_in_room (char_data *ch, spell_info *ability);
char_data *get_a_victim (char_data *ch, spell_info *ability);
void ability_cost (char_data *ch, spell_info *ability, int pass);
int best_ability (int size, int rank[MAX_SET_SIZE], int storage[MAX_SET_SIZE]);
int pass_concentration (char_data *ch, spell_info *ability);
int ability_routine (char_data *ch, char_data* opp,
                     int ability_set[MAX_SET_SIZE]);
int ability_engine (char_data *ch, char_data* opp,
                    int abilities[][MAX_SET_SIZE]);
int do_abilities (char_data *ch, char_data* opp,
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
