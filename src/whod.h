#ifndef WHOD_H
#define WHOD_H

/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

void do_whod(struct char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);

#endif
