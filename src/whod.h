/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:42 $
*  $Revision: 1.3.2.1 $
************************************************************************* */

void do_whod(struct char_data*ch, char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);
