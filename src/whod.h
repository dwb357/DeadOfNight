/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2000/10/18 03:36:56 $
*  $Revision: 1.4.2.1 $
************************************************************************* */

void do_whod(struct char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);
