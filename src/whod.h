/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:19 $
*  $Revision: 1.3 $
************************************************************************* */

void do_whod(struct char_data*ch, char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);
