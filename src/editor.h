#ifndef EDITOR_H
#define EDITOR_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:57 $
*  $Revision: 1.5 $
*/

void editor_prompt(struct descriptor_data* point);
int editor_parser(struct descriptor_data* d, char* str);
void editor_get_arguments(char* linePtr, int* lineNo1,
                          int* lineNo2, char**text);

#endif
