#ifndef WHOD_H
#define WHOD_H

/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:20 $
*  $Revision: 1.8 $
************************************************************************* */
#include "cmdtab.h"

void do_whod(COMMAND_ARGS);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);

#endif
