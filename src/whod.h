/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/12/15 22:13:45 $
*  $Revision: 1.6 $
************************************************************************* */

void do_whod(struct char_data*ch, char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);
