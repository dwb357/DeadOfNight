#ifndef REGEN_H
#define REGEN_H

/* ************************************************************************
*  file: regen.h , Limit/Gain control module             Part of DIKUMUD *
*  Usage: declaration of title type                                       *
*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/22 09:33:01 $
*  $Revision: 1.6 $
************************************************************************* */

/* Public Procedures */
word mana_limit(const char_data* ch);
word hit_limit(const char_data* ch);
word move_limit(const char_data* ch);

int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6);

void use_mana(char_data* ch, word mana);
void use_hp(char_data* ch, word hp);
void use_move(char_data* ch, word mv);

#endif
