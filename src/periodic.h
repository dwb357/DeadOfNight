#ifndef PERIODIC_H
#define PERIODIC_H

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

int mana_gain(struct char_data* ch);
int hit_gain(struct char_data* ch);
int move_gain(struct char_data* ch);
void gain_condition(struct char_data* ch, int condition, int value);
void start_eating(struct char_data* ch);

enum {
    updateHP = 1,
    updateMana = 2,
    updateMove = 4,

    updateAll = updateHP + updateMana + updateMove
    };

void update_regens(struct char_data* ch, int which);

void	RaiseUndead(void);
void	SettleUndead(void);

#endif /* PERIODIC_H */
