#ifndef MULTICLASS_H
#define MULTICLASS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.9 $
*/

#include "structs.h"

int ClassIndex(int num);
#define HasClass(__ch, __clss)	IS_SET((__ch)->clss, __clss)
int WhichClass(char abbr);



#endif
