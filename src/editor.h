/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

#ifndef EDITOR_H
#define EDITOR_H

void editor_prompt(struct descriptor_data* point);
int editor_parser(struct descriptor_data* d, char* str);
void editor_get_arguments(char* linePtr, int* lineNo1,
			  int* lineNo2, char**text);

#endif
