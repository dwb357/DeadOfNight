#ifndef PERIODIC_H
#define PERIODIC_H

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.11 $
*/

word mana_gain(char_data* ch);
word hit_gain(char_data* ch);
word move_gain(char_data* ch);
void gain_condition(char_data* ch, int condition, int value);
void start_eating(char_data* ch);

enum {
    updateHP = 1,
    updateMana = 2,
    updateMove = 4,

    updateAll = updateHP + updateMana + updateMove
};

void update_regens(char_data* ch, int which);

void	RaiseUndead(void);
void	SettleUndead(void);

#endif /* PERIODIC_H */
