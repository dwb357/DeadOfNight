#ifndef PAGE_H
#define PAGE_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.7 $
*/

void init_pages(void);
void kill_pages(void);
void do_page(char_data* ch, const char* arg, int cmd);
void list_pages(char_data* to, int byCommand);

#endif /* PAGE_H */
