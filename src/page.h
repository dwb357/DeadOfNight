#ifndef PAGE_H
#define PAGE_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.7.10.1 $
*/

void init_pages(void);
void kill_pages(void);
void do_page(char_data* ch, const char* arg, int cmd);
void list_pages(char_data* to, int byCommand);

#endif /* PAGE_H */
