#ifndef SKILLS_H
#define SKILLS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:14 $
*  $Revision: 1.5 $
*/

int go_direction(struct char_data* ch, int dir, int tracking);

/* prototypes for skill routines in skills.c */

void do_bash(struct char_data *ch, char *argument, int command);
void do_rescue(struct char_data *ch, char *argument, int command);
void do_berserk(struct char_data *ch, char *argument, int command);
void do_kick(struct char_data *ch, char *argument, int command);
void do_retreat(struct char_data *ch, char *argument, int cmd);

void do_hide(struct char_data *ch, char *argument, int command);
void do_sneak(struct char_data *ch, char *arg, int command);
void do_pick(struct char_data *ch, char *argument, int command);
void do_steal(struct char_data *ch, char *argument, int command);
void do_backstab(struct char_data *ch, char *argument, int command);
void do_search(struct char_data *ch, char *argument, int command);


void do_sunray(struct char_data *ch, char *argument, int command);
void do_windwalk (struct char_data *ch, char *argument, int command);
void do_moonbeam(struct char_data *ch, char *argument, int command);
void do_goodberry (struct char_data *ch, char *argument, int command);
void do_ansum(struct char_data *ch, char *argument, int command);
void do_thorn(struct char_data *ch, char *argument, int command);
void do_creeping_doom(struct char_data *ch, char *argument, int command);
void do_brew (struct char_data *ch, char *argument, int cmd);
void do_tan (struct char_data *ch, char *argument, int cmd);
 
void do_gateway(struct char_data *ch, char *argument, int command);
void do_hypnosis (struct char_data *ch, char *argument, int command);
void do_meditation (struct char_data *ch, char *argument, int command);
void do_scry (struct char_data *ch, char *argument, int command);
void do_thought_fortress (struct char_data *ch, char *argument, int command);
void do_adrenalize (struct char_data *ch, char *argument, int command);
void do_invisibility (struct char_data *ch, char *argument, int command);
void do_canibalize (struct char_data *ch, char *argument, int command);
void do_illusionary_shroud(struct char_data *ch, char *argument, int command);
void do_phantasmal_killer (struct char_data *ch, char *argument, int command);
void do_great_sight (struct char_data *ch, char *argument, int command);
void do_spell_shield (struct char_data *ch, char *argument, int command);
void do_psi_attack (struct char_data *ch, char *arg, int cmd);
void do_drain_mana (struct char_data *ch, char *arg, int cmd);
void do_levitate (struct char_data *ch, char *arg, int cmd);
 
void do_hunt (struct char_data *ch, char *argument, int command);
void do_thrust (struct char_data *ch, char *argument, int command);
void do_ration(struct char_data *ch, char *argument, int cmd);
void do_stun(struct char_data *ch, char *argument, int command);
void do_animal_friendship(struct char_data *ch, char *argument,int command);
 
void do_heroic_rescue(struct char_data *ch, char *arguement, int command);
void do_blessing(struct char_data *ch, char *argument, int cmd);
void do_lay_on_hands (struct char_data *ch, char *argument, int cmd);
void do_holy_warcry (struct char_data *ch, char *argument, int cmd);

void do_form(struct char_data* ch, char* argument, int cmd);
void do_chameleon(struct char_data *ch, char *argument, int cmd);

bool SkillSave (int clss,struct char_data *ch,struct char_data *target);
int can_do(struct char_data* ch, int skill, bool quiet);
struct char_data *set_target(struct char_data *ch, char *arg, int skill);
void fix_mob_bits(struct char_data *mob);
void stun_opponent(struct char_data* ch,
		   struct char_data* victim,
		   int skill,
		   int bonus,
		   int immunities);
void weaken_stun(char_data* ch, int damage);
void charge_mana(struct char_data *ch, int skill, int success);


#endif
