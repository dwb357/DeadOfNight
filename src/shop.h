#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:14:57 $
*  $Revision: 1.11 $
*/

#include "structs.h"
#include "occur.h"

void boot_the_shops(void);
void kill_shops(void);
bool shop_keeper(SPEC_MOB_ARGS);
void check_shops(char_data* ch);

#endif
