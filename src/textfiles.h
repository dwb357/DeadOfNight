/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:41 $
*  $Revision: 1.2.2.1 $
************************************************************************* */

#ifndef __TEXTFILES__
#define __TEXTFILES__

#include "sblock.h"

struct help_index_element
{
	char *keyword;
	long pos;
};


/* global variables */
extern int top_of_helpt;
extern struct help_index_element* help_index;
extern FILE* help_fl;

extern string_block policy;
extern string_block credits;
extern string_block news;

extern time_t motd_time;
extern string_block motd;
extern time_t imotd_time;
extern string_block imotd;

extern string_block help;
extern string_block info;
extern string_block wizlist;
extern string_block greeting;


void boot_text_files(void);
void kill_text_files(void);

#endif

