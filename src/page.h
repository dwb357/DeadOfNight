/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:10 $
*  $Revision: 1.3 $
*/

void init_pages(void);
void kill_pages(void);
void do_page(struct char_data* ch, char* arg, int cmd);
void list_pages(struct char_data* to, int byCommand);
