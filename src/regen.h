#ifndef REGEN_H
#define REGEN_H

/* ************************************************************************
*  file: regen.h , Limit/Gain control module             Part of DIKUMUD *
*  Usage: declaration of title type                                       *
*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.3.14.1 $
************************************************************************* */

/* Public Procedures */
int mana_limit(char_data* ch);
int hit_limit(char_data* ch);
int move_limit(char_data* ch);

int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6);

void use_mana(char_data* ch, int mana);
void use_hp(char_data* ch, int hp);
void use_move(char_data* ch, int mv);

#endif
