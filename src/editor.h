#ifndef EDITOR_H
#define EDITOR_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:18 $
*  $Revision: 1.6.4.1 $
*/

void editor_prompt(descriptor_data* point);
int editor_parser(descriptor_data* d, char* str);
void editor_get_arguments(char* linePtr, int* lineNo1,
                          int* lineNo2, char**text);

#endif
