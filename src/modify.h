#ifndef MODIFY_H
#define MODIFY_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

void begin_editing(descriptor_data* d, sstring_t* str, int max);
void string_add(descriptor_data* d, char* str);
void show_string(descriptor_data* d, const char* input);
void page_string(descriptor_data* d, const char* str,
                 int keep_internal);
void build_help_index(void);
void delete_help_index(void);

#endif
