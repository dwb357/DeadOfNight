#ifndef SHOP_H
#define SHOP_H

/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/12/12 13:30:46 $
*  $Revision: 1.12 $
*/

#include "structs.h"
#include "occur.h"

void read_shop(FILE* shop_f);
void verify_shops();
void kill_shops(void);
bool shop_keeper(SPEC_MOB_ARGS);
void check_shops(char_data* ch);

#endif
