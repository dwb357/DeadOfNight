/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2000/10/18 23:16:53 $
*  $Revision: 1.5 $
************************************************************************* */

#ifndef WHOD_H
#define WHOD_H

void do_whod(struct char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);

#endif
