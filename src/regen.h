#ifndef REGEN_H
#define REGEN_H

/* ************************************************************************
*  file: regen.h , Limit/Gain control module             Part of DIKUMUD *
*  Usage: declaration of title type                                       *
*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:36 $
*  $Revision: 1.2.2.1 $
************************************************************************* */

/* Public Procedures */
int mana_limit(struct char_data* ch);
int hit_limit(struct char_data* ch);
int move_limit(struct char_data* ch);

int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6);

void use_mana(struct char_data* ch, int mana);
void use_hp(struct char_data* ch, int hp);
void use_move(struct char_data* ch, int mv);

#endif
