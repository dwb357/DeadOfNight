#ifndef EDITOR_H
#define EDITOR_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:11 $
*  $Revision: 1.7 $
*/

void editor_prompt(descriptor_data* point);
bool editor_parser(descriptor_data* d, char* str);
void editor_get_arguments(char* linePtr, int* lineNo1,
                          int* lineNo2, char**text);

#endif
