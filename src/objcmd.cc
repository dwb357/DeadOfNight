/**************************************************************************
*  File: objcmd.c                                                         *
*									  *
*  Usage: contains the command_interpreter for objects, object commands.  *
*                                                                         *
*  $Author: egreen $
*  $Date: 1996/07/20 00:41:46 $
*  $Revision: 1.2 $
**************************************************************************/

#include "config.h"

#include <stdio.h>
#include <ctype.h>

#include "structs.h"
#include "parse.h"
#include "cmdtab.h"
#include "actor.h"
#include "utils.h"
#include "util_str.h"
#include "ringlog.h"
#include "utility.h"
#include "spell_util.h"
#include "db.h"
#include "comm.h"


struct obj_cmd_info
{
    char* name;
    void (*cmd_ptr) (obj_data *obj, char *argument, int cmd);
    int index;
};


/* forward declarations */
extern struct obj_cmd_info obj_cmd_list[];
static parse_table* obj_parse_cmds;

void do_secho(obj_data *ch, char *argument, int cmd);


void kill_obj_cmd_ptrs(void)
{
    KillParseTable(obj_parse_cmds);
}


void assign_obj_cmd_ptrs(void)
{
    struct obj_cmd_info*	ptr;

    obj_parse_cmds = MakeParseTable(command_hash(0), command_hash);
  
    for(ptr = obj_cmd_list ; ptr->name ; ptr++)
	AddParseEntry(obj_parse_cmds, ptr->name, (void*) ptr);
}


struct obj_cmd_info* obj_lookup_cmd(char* command)
{
    return (struct obj_cmd_info*) FindParseEntry(obj_parse_cmds, command, 0);
}


int obj_data::cmd_interp(char *argument)
{
    struct obj_cmd_info *cmd;
    char command[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH], *arg;
    char died[MAX_INPUT_LENGTH + 60];
    obj_data *obj;
    volatile int retval = 1;

    while (isspace(*argument))
	argument++;
  
    if (!*argument)
	return 1;

    strcpy(buf, argument);
    
    ring_log(0, "%s: %s %s\n", GetName(), buf);
    
    arg = one_argument(buf, command);
    
    sprintf(died, "actor: %s: died in action: %s\n", GetName(), command);

    obj = this;		// this does not work with BEGIN_ACTOR()

    BEGIN_ACTOR(obj)
    {
	if ((cmd = obj_lookup_cmd(command)) == NULL)
	    retval = 0;

	else if(cmd->cmd_ptr == NULL)
	    print_log("Unimplemented object command %s", cmd->name);

	else
	    (cmd->cmd_ptr)(obj, arg, cmd->index);
    }
    ACTOR_FAILED
    {
	ring_log(0, died);
    }
    END_ACTOR;
    
    return retval;
}

struct obj_cmd_info obj_cmd_list[] = {

    { "secho"      , do_secho , 0 },

    { 0 }
};


void do_secho(obj_data *obj, char *argument, int cmd)
{
    room_data *room = NULL;
    int rm;

    argument = skip_spaces(argument);
    
    if (!*argument)
	return;

    if ((rm = room_of_object(obj)) && 
	(room = real_roomp(rm)) &&
	!room->people.empty())
	sub_write(argument, room->people.back(), TRUE, TO_ROOM | TO_CHAR); 
}
