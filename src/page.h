#ifndef PAGE_H
#define PAGE_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.8 $
*/

void init_pages(void);
void kill_pages(void);
void list_pages(char_data* to, int byCommand);

#endif /* PAGE_H */
