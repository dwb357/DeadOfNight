#ifndef CMDTAB_H
#define CMDTAB_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/14 05:02:15 $
*  $Revision: 1.17.4.1 $
*/

#include "structs.h"

class command_info {
public:
    const char* name;
    int index;
    dword minimum_position;
    void (*command_pointer) (char_data *ch, const char *argument, int cmd);
    byte minimum_level;
    uqword godcmd;
};

/* forward declaration of huge table, its at the end of this file,
   but I don't want to have to wade through it to get to interesting
   code */
extern command_info cmd_list[];

void assign_command_pointers(void);
void kill_command_pointers(void);
command_info* lookup_command(const char* command, int exact);
int command_hash(char data);

#endif
