#ifndef MODIFY_H
#define MODIFY_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:19 $
*  $Revision: 1.6.4.1 $
*/

void string_add(descriptor_data* d, char* str);
void show_string(descriptor_data* d, const char* input);
void page_string(descriptor_data* d, const char* str,
                 int keep_internal);
void build_help_index(void);
void delete_help_index(void);

#endif
