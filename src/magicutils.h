#ifndef MAGICUTILS_H
#define MAGICUTILS_H

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.13 $
*/

#include "structs.h"
#include "utils.h"

affected_type* MakeAffect(char_data* caster, char_data* target, int spell_type, int aff_type, int duraction, int mana_cost, ...);

#endif
