#ifndef WHOD_H
#define WHOD_H

/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.7 $
************************************************************************* */

void do_whod(char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);

#endif
