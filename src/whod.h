#ifndef WHOD_H
#define WHOD_H

/* ************************************************************************
 * Copyright 1995 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:24 $
*  $Revision: 1.7.10.1 $
************************************************************************* */

void do_whod(char_data*ch, const char* arg, int cmd);
void init_whod(int port);
void close_whod(void);
void whod_loop(void);

#endif
