#ifndef __TEXTFILES__
#define __TEXTFILES__

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:22 $
*  $Revision: 1.5.4.1 $
************************************************************************* */

#include "sblock.h"

struct help_index_element {
    char *keyword;
    long pos;
};


/* global variables */
extern int top_of_helpt;
extern help_index_element* help_index;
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

