/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:17 $
*  $Revision: 1.4 $
*/

void init_pages(void);
void kill_pages(void);
void do_page(struct char_data* ch, const char* arg, int cmd);
void list_pages(struct char_data* to, int byCommand);
