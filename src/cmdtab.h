#ifndef CMDTAB_H
#define CMDTAB_H

/*
*  $Author: dwb $
*  $Date: 1998/03/22 23:47:45 $
*  $Revision: 1.9 $
*/

struct command_info
{
  char* name;
  int index;
  dword minimum_position;
  void (*command_pointer) (char_data *ch, char *argument, int cmd);
  byte minimum_level;
  uqword godcmd;
};

/* forward declaration of huge table, its at the end of this file,
   but I don't want to have to wade through it to get to interesting
   code */
extern struct command_info cmd_list[];

void assign_command_pointers(void);
void kill_command_pointers(void);
struct command_info* lookup_command(const char* command, int exact);
int command_hash(char data);

#endif
