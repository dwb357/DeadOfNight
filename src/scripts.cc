/**************************************************************************
*  File: scripts.c                                                        *
*                                                                         *
*  Usage: contains general functions for using scripts.                   *
*                                                                         *
*  $Author: egreen $
*  $Date: 1996/03/25 00:14:43 $
*  $Revision: 1.4 $
**************************************************************************/


#include "config.h"

#include <stdio.h>
#include <string.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "db.h"
#include "scripts.h"
#include "utility.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "spec.h"
#include "find.h"


/* attachs script to *special. 0 on success, -1 failure */
void attach_script(SpecialProc **special, struct script_data *script)
{
    SpecialProc *sp;

    CREATE(sp, SpecialProc, 1);
    sp->extra = (dword) script;
    sp->name = "script";
    sp->proc = script_special;
    sp->interest = script->interest;
    sp->next = *special;
    *special = sp;
}


void do_attach(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *mob;
    struct obj_data *obj;
    struct room_data *room;
    struct script_data *script;
    char type[MAX_INPUT_LENGTH];
    char name[MAX_INPUT_LENGTH];
    char sname[MAX_INPUT_LENGTH];
    char buf[256];
    int rnum = -1;

    argument = one_argument(argument, type);
    half_chop(argument, name, sname);

    if (!*type || !*name || !*sname)
    {
	send_to_char("usage: attach <obj|mob|room> <which> <script>\n\r", ch);
	return;
    }

    if ((rnum = script_rnum_from_name(sname)) < 0)
    {
	send_to_char("There is no such script.\n\r", ch);
	return;
    }
    else if ((script = make_script(rnum, REAL)) == NULL)
    {
	send_to_char("Sorry, an error occured while loading the script!.\n\r", ch);
	return;
    }

    if (is_abbrev(type, "mobile"))
    {
	if ((mob = get_char_vis_world(ch, name, NULL)) == NULL)
	    send_to_char("There is no such creature in the game.\n\r", ch);
	else if (!IS_SET(script->type, SCRIPT_MOB))
	    send_to_char("That is not a mob script!.\n\r", ch);
	else
	{
	    attach_script(&mob->specials, script);
	    sprintf(buf, "Script '%s' attached to %s.\n\r",
		    SCRIPT_NAME(script), GET_NAME(mob));
	    send_to_char(buf, ch);
	    return;
	}
    }
    
    else if (is_abbrev(type, "object"))
    {
	if ((obj = get_obj_vis_world(ch, name, NULL)) == NULL)
	    send_to_char("There is no such object in the game.\n\r", ch);
	else if (!IS_SET(script->type, SCRIPT_OBJ))
	    send_to_char("That is not an object script!.\n\r", ch);
	else
	{
	    attach_script(&obj->specials, script);
	    sprintf(buf, "Script '%s' attached to %s.\n\r",
		    SCRIPT_NAME(script), OBJ_NAME(obj));
	    send_to_char(buf, ch);
	    return;
	}
    }
    
    else if (is_abbrev(type, "room"))
    {
	if ((room = real_roomp(ch->in_room)) == NULL)
	    send_to_char("Where the hell are you anyway?\n\r", ch);
	else if (!IS_SET(script->type, SCRIPT_WLD))
	    send_to_char("That is not a room script!.\n\r", ch);
	else
	{
	    attach_script(&room->specials, script);
	    sprintf(buf, "Script '%s' attached to room %ld.\n\r",
		    SCRIPT_NAME(script), room->number);
	    send_to_char(buf, ch);
	    return;
	}
    }
    
    else
	send_to_char("You must specify mobile, object, or room.\n\r", ch);

    /* if it got this far, it failed */
    free_script(script);
    return;
}


void add_var(struct trig_var_data **var_list, char *name, char *value)
{
    
}


int script_driver(game_data *go, struct script_data *script,
		  struct trigger_data *trig, int mode)
{
    return 0;
}
