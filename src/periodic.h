#ifndef PERIODIC_H
#define PERIODIC_H

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.9 $
*/

enum {
    updateHP = 1,
    updateMana = 2,
    updateMove = 4,

    updateAll = updateHP + updateMana + updateMove
    };

void	RaiseUndead(void);
void	SettleUndead(void);

#endif /* PERIODIC_H */
