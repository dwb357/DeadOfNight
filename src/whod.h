/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:20 $
*  $Revision: 1.4 $
************************************************************************* */

void do_whod(struct char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);
