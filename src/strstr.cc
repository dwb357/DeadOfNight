/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*									  *
*  $Author: dwb $							  *
*  $Date: 1999/11/24 21:06:41 $						  *
*  $Revision: 1.3.2.1 $							  *
*/

#include "config.h"

#include <stdio.h>

char* strstr(char* mainstring, char* substring)
{
  char *ptr1, *ptr2;

  while(*mainstring != '\0')
  {
    while(*substring != *mainstring)
    {
      if(*mainstring == '\0')
	return NULL;
      mainstring++;
    }
    for(ptr1 = substring, ptr2 = mainstring;
	*ptr1 != '\0' && *ptr1 == *ptr2;
	ptr1++, ptr2++);
    if(*ptr1 == '\0')
      return mainstring;
    else
      mainstring++;
  }
  return NULL;
}
