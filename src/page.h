/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2000/10/18 23:16:50 $
*  $Revision: 1.5 $
*/

#ifndef PAGE_H
#define PAGE_H

void init_pages(void);
void kill_pages(void);
void do_page(struct char_data* ch, const char* arg, int cmd);
void list_pages(struct char_data* to, int byCommand);

#endif /* PAGE_H */
