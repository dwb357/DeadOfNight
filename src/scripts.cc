/**************************************************************************
*  File: scripts.cc                                                       *
*                                                                         *
*  Usage: contains general functions for using scripts.                   *
*                                                                         *
*  $Author: dwb $
*  $Date: 1996/11/30 06:02:16 $
*  $Revision: 1.17 $
**************************************************************************/


#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <stdarg.h>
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
#include "spell_util.h"
#include "spec.h"
#include "find.h"
#include "constants.h"
#include "sblock.h"
#include "actor.h"
#include "ringlog.h"


int eval_lhs_op_rhs(char *expr, char *result, game_data *go,
		    struct script_data *sc, struct trigger_data *trig);

/* Remove these */
int room_data::cmd_interp(char *arg) { log(arg); return 1; }

/* local structures */
class wait_event_t : public event_t 
{
public:
    wait_event_t(trigger_data* trigger, script_data* script, game_data* go)
	: event_t("wait: %s %x", ss_data(script->name), trigger->interest)
    {
	m_trigger = trigger;
	m_script = script;
	m_go = go;

	m_trigger->wait_event = this;
    }
    ~wait_event_t(void)
    {
	m_trigger->wait_event = 0;
    }

    void process(int now)
    {
	script_driver(m_go, m_script, m_trigger, TRIG_RESTART);

	delete this;
    }


protected:
    trigger_data *m_trigger;
    script_data *m_script;
    game_data *m_go;
};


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


void do_attach(char_data *ch, char *argument, int cmd)
{
    char_data *mob;
    obj_data *obj;
    room_data *room;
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
	//else if (IS_PC(mob))
	//    send_to_char("Don't do that to a PC!\n\r", ch);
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


SpecialProc *find_script_spec(SpecialProc *special)
{
    for (SpecialProc *sp = special; sp; sp = sp->next)
	if (sp->proc == script_special)
	    return sp;

    return NULL;
}


int interest_index(dword interest)
{
    int i;

    if (!interest)
	return -1;

    for (i = 0; !((1<<i) & interest); i++);

    return i;
}


void stat_script(struct script_data *script, string_block *sb)
{
    struct trig_var_data *tv;

    sb->append("--------------------------------------------------\n\r");
    
    sb->printf("Script: '%s'\n\r", SCRIPT_NAME(script));
    sb->printf("  Global Variables: %s\n\r",
	       script->global_vars ? "" : "None");
    for (tv = script->global_vars; tv; tv = tv->next)
	sb->printf("    %15s:  %s\n\r", VAR_NAME(tv), VAR_VALUE(tv));

    for (struct trigger_data *trg = script->trig_list; trg; trg = trg->next)
    {
	int index;

	if ((index = interest_index(trg->interest)) < 0)
	{
	    sb->append("Unknown trigger type!\n\r");
	    return;
	}

	sb->append("------------------------------\n\r");
	sb->printf("on %s", trig_types[index].name);
	if (trig_types[index].narg)
	    sb->printf(" %d", TRIG_NARG(trg));
	if (trig_types[index].sarg)
	    sb->printf(" %s", TRIG_SARG(trg));
	sb->append("\n\r");
	
	for (struct cmdlist_element *cl = trg->cmdlist; cl; cl = cl->next)
	    sb->printf("%s\n\r", ss_data(cl->cmd));

	sb->printf("end %s\n\r\n\r", trig_types[index].name);

	sb->printf("Trigger vars: %s\n\r", TRIG_VARS(trg) ? "" : "None");
	for (tv = TRIG_VARS(trg); tv; tv = tv->next)
	    sb->printf("    %15s:  %s\n\r", VAR_NAME(tv), VAR_VALUE(tv));

	if (TRIG_WAIT(trg))
	    sb->printf("\n\rWait: %ld, Current line: %s\n\r",
		    TRIG_WAIT(trg)->when - next_pulse(0),
		    trg->curr_state ? ss_data(trg->curr_state->cmd) : "None!");
	
    }

    sb->append("--------------------------------------------------\n\r");
}


void do_sstat(char_data *ch, char *argument, int cmd)
{
    char arg1[MAX_INPUT_LENGTH];
    int ismob = 0, isobj = 0, found = 0, i;
    char_data *mob = NULL;
    obj_data *obj = NULL;
    string_block sb;
    SpecialProc *sp = NULL;
    
    argument = skip_spaces(one_argument(argument, arg1));

    if (!*arg1)
    {
	send_to_char("Who or what would you like the script stats for?\n\r",
		     ch);
	return;
    }

    if (*argument)
    {
	ismob = is_abbrev(arg1, "mobile");
	isobj = is_abbrev(arg1, "object");
    }

    if (!str_cmp("room", arg1))
    {
	room_data *room = real_roomp(ch->in_room);

	sb.printf(
  "Room name: '%s', Of zone: [%3d]. VNum: [%5ld], In room: [%5ld]\n\r\n\r",
            room->name, room->zone, room->number, ch->in_room);

	sp = room->specials;
    }

    else if (ismob || (!isobj && (mob = get_char_vis_world(ch, arg1, NULL))))
    {
	if (!mob && !(mob = get_char_vis_world(ch, argument, NULL)))
	{
	    send_to_char("You can't find a mobile like that.\n\r", ch);
	    return;
	}
	
	sb.printf(
	    "%s - Name: '%s' VNum [%5d], In room [%5ld]\n\r",
	    (!IS_NPC(mob) ? "PC" : (!IS_MOB(mob) ? "NPC" : "MOB")),
	    GET_NAME(mob), MobVnum(mob), mob->in_room);
	
	sb.printf("Short description: %s\n\r",
		  mob->short_descr ? ss_data(mob->short_descr) : "None");

	sb.printf("Long description: %s\n\r",
		  mob->long_descr ? ss_data(mob->long_descr) : "None\n\r");
      
	sp = mob->specials;
    }

    else if (isobj || (obj = get_obj_vis_world(ch, arg1, NULL)))
    {
	if (!obj && !(obj = get_obj_vis_world(ch, argument, NULL)))
	{
	    send_to_char("You can't find an object like that.\n\r", ch);
	    return;
	}

	sb.printf("Object name: [%s], VNum: [%5d]\n\r",
		  OBJ_NAME(obj), ObjVnum(obj));
	sb.printf("Short description: %s\n\r",
		  (OBJ_SHORT(obj) ? OBJ_SHORT(obj) : "None"));

	if (obj->carried_by)
	    sb.printf("Carried by: %s", GET_NAME(obj->carried_by));
	else if (obj->equipped_by)
	    sb.printf("Equipped by: %s", GET_NAME(obj->equipped_by));
	else if (obj->in_obj)
	    sb.printf("In object: %s", fname(OBJ_NAME(obj->in_obj)));
	else if ((i = room_of_object(obj)) != NOWHERE)
	    sb.printf("In room: %d", i);
	else
	    sb.append("Lost in space.");

	sb.append("\n\r\n\r");

	sp = obj->specials;
    }

    else
    {
	send_to_char("There is no object or mobile by that name.\n\r", ch);
	return;
    }

    for (sp = find_script_spec(sp); sp; sp = find_script_spec(sp->next))
    {
	stat_script((struct script_data *) sp->extra, &sb);
	found = TRUE;
    }

    if (!found)
	sb.append("No scripts found.\n\r");

    sb.page_string(ch);
}


void assign_script_cmd_ptrs(void)
{
    assign_obj_cmd_ptrs();
    //assign_mob_cmd_ptrs();
    //assign_wld_cmd_ptrs();
}

/* adds a variable with given name and value to trigger */
void add_var(struct trig_var_data **var_list, char *name, char *value)
{
    struct trig_var_data *vd;

    for (vd = *var_list; vd && str_cmp(VAR_NAME(vd), name); vd = vd->next);

    if (vd)
    {
	FREE(vd->value);
	vd->value = str_dup(value);
    }

    else
    {
	CREATE(vd, struct trig_var_data, 1);

	vd->name = str_dup(name);
	vd->value = str_dup(value);
  
	vd->next = *var_list;
	*var_list = vd;
    }
}


/* frees memory associated with var */
void free_var_el(struct trig_var_data *var)
{
    FREE(var->name);
    FREE(var->value);
    FREE(var);
}


/* remove var name from var_list.  returns 1 if found, else 0 */
int remove_var(struct trig_var_data **var_list, char *name)
{
    struct trig_var_data *i, *j;

    for (j = NULL, i = *var_list; i && str_cmp(name, i->name);
	 j = i, i = i->next);

    if (i)
    {
	if (j)
	{
	    j->next = i->next;
	    free_var_el(i);
	}
	else
	{
	    *var_list = i->next;
	    free_var_el(i);
	}

	return 1;      
    }
  
    return 0;
}


/*  
 *  Logs any errors caused by scripts to the system log.
 *  Will eventually allow on-line view of script errors.
 */
void script_log(struct script_data *script, const char* fmt, ...)
{
    char buf[MAX_STRING_LENGTH], format[256];
    va_list	args;
    
    va_start(args, fmt);
    sprintf(format, "Script: %s (#%d): %s",
	    SCRIPT_NAME(script), SCRIPT_VNUM(script), fmt);
    vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    
    slog(buf);
}


/* return the game_data var points to */
game_data *find_var_object(char *var, game_data *go)
{
    room_data *room = NULL;
    obj_data *obj = NULL;
    char_data *tch, *ch = NULL;
    game_data *rst = NULL;

    if (var[0] == '#')
	switch (var[1])
	{
	case 'C':
	  if ((ch = FindChar(atoi(var + 2))) && !GET_INVIS_LEV(ch))
	    return ch;
	  return NULL;
	case 'O': return FindObject(atoi(var + 2));
	case 'R': return real_roomp(atoi(var + 2));
	}

    else
    {
	switch (go->type())
	{
	case DATATYPE_CHAR:
	    ch = (char_data *) go;

	    if (generic_find(var, FIND_OBJ_EQUIP, ch, &tch, &obj))
	      rst = obj;
	    else if ((rst = get_obj_in_list(var, ch->carrying)));
	    else if ((rst = get_char_room_not_wizinvis(var, ch->in_room)));
	    else if ((rst = get_obj_in_list(var, real_roomp(ch->in_room)->contents)));
	    else if ((rst = get_char_not_wizinvis(var)));
	    else if ((rst = get_obj(var)));
	    else if ((rst = get_room(var))) {}

	    break;
		    
	case DATATYPE_OBJ:
	    obj = (obj_data *) go;

	    if ((rst = get_char_by_obj(obj, var)));
	    else if ((rst = get_obj_by_obj(obj, var)));
	    else if ((rst = get_room(var))) {}
	    
	    break;
		    
	case DATATYPE_ROOM:
	    room = (room_data *) go;

	    if ((rst = get_char_by_room(room, var)));
	    else if ((rst = get_obj_by_room(room, var)));
	    else if ((rst = get_room(var))) {}
	    
	    break;
	}
    }

    return rst;
}


/* sets str to the replacement for random.field */
void find_random_replacement(game_data *go, char *field, char *str)
{
    char_data *rndm = NULL, *ch, *c;
    obj_data *obj = NULL;
    room_data *room = NULL;
    int count = 0, num = 0;
    
    *str = '\0';

    if (!str_cmp(field, "char"))
    {
	switch (go->type())
	{
	case DATATYPE_CHAR:
	    ch = (char_data *) go;
	    for (c = real_roomp(ch->in_room)->people; c; c = c->next_in_room)
		if (!IS_SET(c->flags, PLR_NOHASSLE) && (c != ch) &&
		    CAN_SEE(ch, c))
		{
		    if (!number(0, count))
			rndm = c;
		    count++;
		}
	    break;

	case DATATYPE_OBJ:
	    obj = (obj_data *) go;
	    if ((room = real_roomp(room_of_object(obj))) == NULL)
		break;
	    
	    for (c = room->people; c; c = c->next_in_room)
		if (!IS_SET(c->flags, PLR_NOHASSLE) && !GET_INVIS_LEV(c))
		{
		    if (!number(0, count))
			rndm = c;
		    count++;
		}
	    break;

	case DATATYPE_ROOM:
	    room = (room_data *) go;
	    for (c = room->people; c; c = c->next_in_room)
		if (!IS_SET(c->flags, PLR_NOHASSLE) && !GET_INVIS_LEV(c))
		{
		    if (!number(0, count))
			rndm = c;
		    count++;
		}
	    break;
	}
	
	if (rndm)
	    sprintf(str, "#C%ld", rndm->myIdent);
	else
	    *str = '\0';
    }
    
    else
	sprintf(str, "%d", ((num = atoi(field)) > 0) ? number(1, num) : 0);
}


/* return replacement for ch.field in str */
int find_char_var_replacement(game_data *go, char *field, char_data *ch,
			      char *str)
{
    *str = '\0';
    
    if (!str_cmp(field, "name"))
	strcpy(str, GET_IDENT(ch));

    else if (!str_cmp(field, "short"))
	strcpy(str, GET_NAME(ch));

    else if (!str_cmp(field, "maxlevel"))
	sprintf(str, "%d", GET_MAX_LEVEL(ch));

    else if (!str_cmp(field, "gold"))
	sprintf(str, "%ld", GET_GOLD(ch));

    else if (!str_cmp(field, "sex"))
	sprinttype(GET_SEX(ch), sex_types, str);

    else if (!str_cmp(field, "canbeseen"))
    {
	if ((go->type() == DATATYPE_CHAR) && !CAN_SEE((char_data *) go, ch))
	    strcpy(str, "0");
	else
	    strcpy(str, "1");
    }

    else if (!str_cmp(field, "class"))
	sprintbit(GET_CLASS(ch), pc_class_types, str);
	    
    else if (!str_cmp(field, "race"))
	sprintf(str, GET_RACE_NAME(ch));

    else if (!str_cmp(field, "vnum"))
	sprintf(str, "%d", MobVnum(ch));

    else if (!str_cmp(field, "str"))
	sprintf(str, "%d", GET_STR(ch));

    else if (!str_cmp(field, "dex"))
	sprintf(str, "%d", GET_DEX(ch));

    else if (!str_cmp(field, "int"))
	sprintf(str, "%d", GET_INT(ch));

    else if (!str_cmp(field, "wis"))
	sprintf(str, "%d", GET_WIS(ch));

    else if (!str_cmp(field, "con"))
	sprintf(str, "%d", GET_CON(ch));

    else
	return 0;

    return 1;
}


/* return replacement for o.field in str */
int find_obj_var_replacement(game_data *go, char *field, obj_data *obj,
			     char *str)
{
    *str = '\0';
    
    if (!str_cmp(field, "name"))
	strcpy(str, OBJ_NAME(obj));

    else if (!str_cmp(field, "shortdesc"))
	strcpy(str, OBJ_SHORT(obj));

    else if (!str_cmp(field, "vnum"))
	sprintf(str, "%d", ObjVnum(obj));

    else if (!str_cmp(field, "type"))
	sprinttype(GET_ITEM_TYPE(obj), item_types, str);
      
    else if (!str_cmp(field, "val0"))
	sprintf(str, "%ld", obj->value[0]);
      
    else if (!str_cmp(field, "val1"))
	sprintf(str, "%ld", obj->value[1]);
      
    else if (!str_cmp(field, "val2"))
	sprintf(str, "%ld", obj->value[2]);
      
    else if (!str_cmp(field, "val3"))
	sprintf(str, "%ld", obj->value[3]);
      
    else
	return 0;

    return 1;
}


/* return replacement for r.field in str */
int find_room_var_replacement(game_data *go, char *field, room_data *room,
			      char *str)
{
    int dir = -1;

    *str = '\0';
    
    if (!str_cmp(field, "name"))
	strcpy(str, room->name);

    if (!str_cmp(field, "north"))
	dir = NORTH;
    else if (!str_cmp(field, "east"))
	dir = EAST;
    else if (!str_cmp(field, "south"))
	dir = SOUTH;
    else if (!str_cmp(field, "west"))
	dir = WEST;
    else if (!str_cmp(field, "up"))
	dir = UP;
    else if (!str_cmp(field, "down"))
	dir = DOWN;
    else
	return 0;
    
    if (dir != -1)
	if (room->dir_option[dir])
	    sprintbit(room->dir_option[dir]->exit_info, exit_bits, str);

    return 1;
}


/* sets str to be the value of var.field */
void find_replacement(game_data *go, struct script_data *sc,
		      struct trigger_data *trig, char *var,
		      char *field, char *str)
{
    struct trig_var_data *vd;
    game_data *tar = NULL;

    *str = '\0';

    for (vd = TRIG_VARS(trig); vd; vd = vd->next)
	if (!str_cmp(VAR_NAME(vd), var))
	    break;
  
    if (!vd)
	for (vd = sc->global_vars; vd; vd = vd->next)
	    if (!str_cmp(VAR_NAME(vd), var))
		break;

    if (!*field)
    {
	if (vd)
	    strcpy(str, VAR_VALUE(vd));
	else if (!str_cmp(var, "self"))
	{
	    switch (go->type())
	    {
	    case DATATYPE_CHAR:
		sprintf(str, "#C%ld", ((char_data *)go)->myIdent);
		break;
	    case DATATYPE_OBJ:
		sprintf(str, "#O%ld", ((obj_data *)go)->myIdent);
		break;
	    case DATATYPE_ROOM:
		sprintf(str, "#R%ld", ((room_data *)go)->number);
		break;
	    }
	}

	return;
    }

    else
    {
	if (vd)
	    if (!(tar = find_var_object(VAR_VALUE(vd), go)))
		return;

       	// no var found, try "built-in" ones
	else if (!str_cmp(var, "self"))
	    tar = go;
      
	else if (!str_cmp(var, "random"))
	{
	    find_random_replacement(go, field, str);
	    return;
	}
	
    
	switch (tar->type())
	{
	case DATATYPE_CHAR:
	    if (!find_char_var_replacement(go, field, (char_data *) tar, str))
		script_log(sc, "Unknown char field: '%s'", field);
	    break;

	case DATATYPE_OBJ:
	    if (!find_obj_var_replacement(go, field, (obj_data *) tar, str))
		script_log(sc, "Unknown object field: '%s'", field);
	    break;

	case DATATYPE_ROOM:
	    if (!find_room_var_replacement(go, field, (room_data *) tar, str))
		script_log(sc, "Unknown room field: '%s'", field);
	    break;
	}
    }
}


/* substitutes any variables into line and returns it as buf */
void var_subst(game_data *go, struct script_data *sc,
	       struct trigger_data *trig, char *line, char *buf)
{
    char tmp[MAX_INPUT_LENGTH], repl_str[MAX_INPUT_LENGTH], *var, *field, *p;
    int left, len;

    if (!strchr(line, '%'))
    {
	strcpy(buf, line);
	return;
    }
  
    p = strcpy(tmp, line);
  
    left = MAX_INPUT_LENGTH - 1;
  
    while (*p && (left > 0))
    {
	while (*p && (*p != '%') && (left > 0))
	{
	    *(buf++) = *(p++);
	    left--;
	}
    
	*buf = '\0';
    
	/* double % */
	if (*p && (*(++p) == '%') && (left > 0))
	{
	    *(buf++) = *(p++);
	    *buf = '\0';
	    left--;
	    continue;
	}

	else if (*p && (left > 0))
	{
      
	    for (var = p; *p && (*p != '%') && (*p != '.'); p++);

	    field = p;
	    if (*p == '.')
	    {
		*(p++) = '\0';
		for (field = p; *p && (*p != '%'); p++);
	    }

	    *(p++) = '\0';

	    find_replacement(go, sc, trig, var, field, repl_str);

	    strncat(buf, repl_str, left);
	    len = strlen(repl_str);
	    buf += len;
	    left -= len;
	}
    }  
}


/* returns 1 if string is all digits, else 0 */
int is_num(char *num)
{
    while (*num && isdigit(*num))
	num++;

    if (!*num || isspace(*num))
	return 1;
    else
	return 0;
}


/* evaluates 'lhs op rhs', and copies to result */
void eval_op(const char *op, char *lhs, char *rhs, char *result)
{
    char *p;
    int n;

    /* strip off extra spaces at begin and end */
    while (*lhs && isspace(*lhs)) 
	lhs++;
    while (*rhs && isspace(*rhs))
	rhs++;
  
    for (p = lhs; *p; p++);
    for (--p; isspace(*p) && (p > lhs); *p-- = '\0');
    for (p = rhs; *p; p++);
    for (--p; isspace(*p) && (p > rhs); *p-- = '\0');  


    /* find the op, and figure out the value */
    if (!strcmp("||", op))
    {
	if ((!*lhs || (*lhs == '0')) && (!*rhs || (*rhs == '0')))
	    strcpy(result, "0");
	else
	    strcpy(result, "1");
    }

    else if (!strcmp("&&", op))
    {
	if (!*lhs || (*lhs == '0') || !*rhs || (*rhs == '0'))
	    strcpy (result, "0");
	else
	    strcpy (result, "1");
    }

    else if (!strcmp("==", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) == atoi(rhs));
	else
	    sprintf(result, "%d", !str_cmp(lhs, rhs));
    }   

    else if (!strcmp("!=", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) != atoi(rhs));
	else
	    sprintf(result, "%d", str_cmp(lhs, rhs));
    }
    
    else if (!strcmp("<=", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) <= atoi(rhs));
	else
	    sprintf(result, "%d", str_cmp(lhs, rhs) <= 0);
    }

    else if (!strcmp(">=", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) >= atoi(rhs));
	else
	    sprintf(result, "%d", str_cmp(lhs, rhs) <= 0);
    }

    else if (!strcmp("<", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) < atoi(rhs));
	else
	    sprintf(result, "%d", str_cmp(lhs, rhs) < 0);
    }

    else if (!strcmp(">", op))
    {
	if (is_num(lhs) && is_num(rhs))
	    sprintf(result, "%d", atoi(lhs) > atoi(rhs));
	else
	    sprintf(result, "%d", str_cmp(lhs, rhs) > 0);
    }

    else if (!strcmp("/=", op))
	sprintf(result, "%c", str_str(lhs, rhs) ? '1' : '0');
    
    else if (!strcmp("*", op))
	sprintf(result, "%d", atoi(lhs) * atoi(rhs));
    
    else if (!strcmp("/", op))
	sprintf(result, "%d", (n = atoi(rhs)) ? (atoi(lhs) / n) : 0);
    
    else if (!strcmp("+", op)) 
	sprintf(result, "%d", atoi(lhs) + atoi(rhs));
    
    else if (!strcmp("-", op))
	sprintf(result, "%d", atoi(lhs) - atoi(rhs));
    
    else if (!strcmp("!", op))
    {
	if (is_num(rhs))
	    sprintf(result, "%d", !atoi(rhs));
	else
	    sprintf(result, "%d", !*rhs);
    }
}


/*
 * p points to the first quote, returns the matching
 * end quote, or the last non-null char in p.
*/
char *matching_quote(char *p)
{
    for (p++; *p && (*p != '"'); p++)
    	if (*p == '\\')
	    p++;

    if (!*p)
	p--;

    return p;
}


/*
 * p points to the first paren.  returns a pointer to the
 * matching closing paren, or the last non-null char in p.
 */
char *matching_paren(char *p)
{
    int i;

    for (p++, i = 1; *p && i; p++)
    {
	if (*p == '(')
	    i++;
	else if (*p == ')')
	    i--;
	else if (*p == '"')
	    p = matching_quote(p);
    }

    return --p;
}


/* evaluates line, and returns answer in result */
void eval_expr(char *line, char *result, game_data *go, struct script_data *sc,
	       struct trigger_data *trig)
{
    char expr[MAX_INPUT_LENGTH], *p;
    
    while (*line && isspace(*line))
	line++;
  
    if (eval_lhs_op_rhs(line, result, go, sc, trig));

    else if (*line == '(')
    {
	p = strcpy(expr, line);
	p = matching_paren(expr);
	*p = '\0';
	eval_expr(expr + 1, result, go, sc, trig);
    }

    else
	var_subst(go, sc, trig, line, result);
}


/*
 * evaluates expr if it is in the form lhs op rhs, and copies
 * answer in result.  returns 1 if expr is evaluated, else 0
 */
int eval_lhs_op_rhs(char *expr, char *result, game_data *go,
		    struct script_data *sc, struct trigger_data *trig)
{
    char *p, *tokens[MAX_INPUT_LENGTH];
    char line[MAX_INPUT_LENGTH], lhr[MAX_INPUT_LENGTH], rhr[MAX_INPUT_LENGTH];
    int i, j;
  
    /*
     * valid operands, in order of priority
     * each must also be defined in eval_op()
     */
    const char *ops[] = {
	"||",
	"&&",
	"==",
	"!=",
	"<=",
	">=",
	"<",
	">",
	"/=",
	"-",
	"+",
	"/",
	"*",
	"!",
	"\n"
    };

    p = strcpy(line, expr);

    /*
     * initialize tokens, an array of pointers to locations
     * in line where the ops could possibly occur.
     */
    for (j = 0; *p; j++)
    {
	tokens[j] = p;
	if (*p == '(')
	    p = matching_paren(p) + 1;
	else if (*p == '"')
	    p = matching_quote(p) + 1;
	else if (isalnum(*p))
	    for (p++; *p && (isalnum(*p) || isspace(*p)); p++);
	else
	    p++;
    }
    tokens[j] = NULL;

    for (i = 0; *ops[i] != '\n'; i++)
	for (j = 0; tokens[j]; j++)
	    if (!strn_cmp(ops[i], tokens[j], strlen(ops[i])))
	    {
		*tokens[j] = '\0';
		p = tokens[j] + strlen(ops[i]);
		
		eval_expr(line, lhr, go, sc, trig);
		eval_expr(p, rhr, go, sc, trig);
		eval_op(ops[i], lhr, rhr, result);

		return 1;
	    }
    
    return 0;
}



/* returns 1 if cond is true, else 0 */
int process_if(char *cond, game_data *go, struct script_data *sc,
	       struct trigger_data *trig)
{
    char result[MAX_INPUT_LENGTH], *p;

    eval_expr(cond, result, go, sc, trig);
  
    p = skip_spaces(result);
    
    if (!*p || *p == '0')
	return 0;
    else
	return 1;
}


/*
 * scans for end of if-block.
 * returns the line containg 'end', or the last
 * line of the trigger if not found.
 */
struct cmdlist_element *find_end(struct cmdlist_element *cl)
{
    struct cmdlist_element *c;
    char *p;

    if (!(cl->next))
	return cl;

    for (c = cl->next; c->next; c = c->next)
    {
	for (p = ss_data(c->cmd); *p && isspace(*p); p++);

	if (!strn_cmp("if ", p, 3))
	    c = find_end(c);
	else if (!strn_cmp("end", p, 3))
	    return c;
    }
  
    return c;
}


/*
 * searches for valid elseif, else, or end to continue execution at.
 * returns line of elseif, else, or end if found, or last line of trigger.
 */
struct cmdlist_element *find_else_end(struct cmdlist_element *cl,
				      game_data *go, struct script_data *sc,
				      struct trigger_data *trig)
{
    struct cmdlist_element *c;
    char *p;
    
    if (!(cl->next))
	return cl;
    
    for (c = cl->next; c->next; c = c->next)
    {
	for (p = ss_data(c->cmd); *p && isspace(*p); p++);
	
	if (!strn_cmp("if ", p, 3))
	    c = find_end(c);
	
	else if (!strn_cmp("elseif ", p, 7))
	{
	    if (process_if(p + 7, go, sc, trig))
	    {
		TRIG_DEPTH(trig)++;
		return c;
	    }
	}
	
	else if (!strn_cmp("else", p, 4))
	{
	    TRIG_DEPTH(trig)++;
	    return c;
	}

	else if (!strn_cmp("end", p, 3))
	    return c;
    }
    
    return c;
}


/* processes any 'wait' commands in a trigger */
void process_wait(game_data *go, struct script_data *sc,
		  struct trigger_data *trig, char *cmd,
		  struct cmdlist_element *cl)
{
    char buf[MAX_INPUT_LENGTH], *arg;
    struct wait_event_t *event;
    long time, hr = 0, min, ntime = 0;
    char c;

    arg = skip_spaces(any_one_arg(cmd, buf));
  
    if (!*arg)
	script_log(sc, "Wait w/o an arg: '%s'", ss_data(cl->cmd));

    else if (!strn_cmp(arg, "until ", 6))
    {

	/* valid forms of time are 14:30 and 1430 */
	if (sscanf(arg, "until %ld:%ld", &hr, &min) == 2)
	    min += (hr * 60);
	else
	    min = (hr % 100) + ((hr / 100) * 60);

	/* calculate the pulse of the day of "until" time */
	ntime = (min * SECS_PER_MUD_HOUR * PULSE_PER_REAL_SEC) / 60;
	
	/* calculate pulse of day of current time */
	time = (next_pulse(0) % (SECS_PER_MUD_HOUR * PULSE_PER_REAL_SEC)) +
	    (time_info.hours * SECS_PER_MUD_HOUR * PULSE_PER_REAL_SEC);
    
	if (time >= ntime) /* adjust for next day */
	    time = (SECS_PER_MUD_DAY * PULSE_PER_REAL_SEC) - time + ntime;
	else
	    time = ntime - time;
    }

    else
    {
	if (sscanf(arg, "%ld %c", &time, &c) == 2)
	{
	    if (c == 't')
		time *= PULSE_PER_MUD_HOUR;
	    else if (c == 's')
		time *= PULSE_PER_REAL_SEC;
	}
    }

    event = new wait_event_t(trig, sc, go);
    event->queue(next_pulse(time), TRUE);

    trig->curr_state = cl->next;
}


/* processes a script set command */
void process_set(struct script_data *sc, struct trigger_data *trig, char *cmd)
{
    char arg[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], *value;
  
    value = skip_spaces(any_one_arg(any_one_arg(cmd, arg), name));
    
    if (!*name)
    {
	script_log(sc, "Set w/o an arg: '%s'", cmd);
	return;
    }

    add_var(&TRIG_VARS(trig), name, value);    
}


/* processes a script eval command */
void process_eval(game_data *go, struct script_data *sc,
		  struct trigger_data *trig, char *cmd)
{
    char arg[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH];
    char result[MAX_INPUT_LENGTH], *expr;
  
    expr = skip_spaces(any_one_arg(any_one_arg(cmd, arg), name));

    if (!*name)
    {
	script_log(sc, "Eval w/o an arg: '%s'", cmd);
	return;
    }

    eval_expr(expr, result, go, sc, trig);
    add_var(&TRIG_VARS(trig), name, result);  
}


/*
 * processes a script return command.
 * returns the new value for the script to return.
 */
int process_return(struct script_data *sc, char *cmd)
{
    char arg1[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
  
    half_chop(cmd, arg1, arg2);
  
    if (!*arg2)
    {
	script_log(sc, "Return w/o an arg: '%s'", cmd);
	return 1;
    }

    return atoi(arg2);
}


/*
 * removes a variable from the global vars of sc,
 * or the local vars of trig if not found in global list.
 */
void process_unset(struct script_data *sc, struct trigger_data *trig,
		   char *cmd)
{
    char arg[MAX_INPUT_LENGTH], *var;

    var = skip_spaces(any_one_arg(cmd, arg));

    if (!*var)
    {
	script_log(sc, "Unset w/o an arg: '%s'", cmd);
	return;
    }

    if (!remove_var(&(sc->global_vars), var))
	remove_var(&TRIG_VARS(trig), var);
}


/*
 * makes a local variable into a global variable
 */
void process_global(struct script_data *sc, struct trigger_data *trig,
		    char *cmd)
{
    struct trig_var_data *vd;
    char arg[MAX_INPUT_LENGTH], *var;

    var = skip_spaces(any_one_arg(cmd, arg));

    if (!*var)
    {
	script_log(sc, "Global w/o an arg: '%s'", cmd);
	return;
    }

    for (vd = TRIG_VARS(trig); vd; vd = vd->next)
	if (!str_cmp(vd->name, var))
	    break;

    if (!vd)
    {
	script_log(sc, "Local var '%s' not found in global call", var);
	return;
    }    

    add_var(&(sc->global_vars), vd->name, vd->value);
    remove_var(&TRIG_VARS(trig), vd->name);
}




/*  This is the core driver for scripts. */
int script_driver(game_data *go, struct script_data *script,
		  struct trigger_data *trig, int mode)
{
    static int depth = 0;
    volatile int ret_val = 1, early_return = FALSE;
    struct cmdlist_element *cl;
    char cmd[MAX_INPUT_LENGTH], died[MAX_INPUT_LENGTH + 60], *p;


    if (depth > MAX_SCRIPT_DEPTH)
    {
	script_log(script, "Triggers recursed beyond maximum allowed depth.");
	return ret_val;
    }

    depth++;

    if (mode == TRIG_NEW)
	TRIG_DEPTH(trig) = 1;

    sprintf(died, "actor: %s: died in script: %s\n",
	    go->GetName(), SCRIPT_NAME(script));

    BEGIN_ACTOR(go)
    {
	for (cl = (mode == TRIG_NEW) ? trig->cmdlist : trig->curr_state;
	     cl && TRIG_DEPTH(trig); cl = cl->next)
	{

	    for (p = ss_data(cl->cmd); *p && isspace(*p); p++);

	    if (*p == '*')
		continue;

	    else if (!strn_cmp(p, "if ", 3))
	    {
		if (process_if(p + 3, go, script, trig))
		    TRIG_DEPTH(trig)++;
		else
		    cl = find_else_end(cl, go, script, trig);
	    }
    
	    else if (!strn_cmp("elseif ", p, 7) ||
		     !strn_cmp("else", p, 4))
	    {
		cl = find_end(cl);
		TRIG_DEPTH(trig)--;
	    }
    
	    else if (!strn_cmp("end", p, 3)) 
		TRIG_DEPTH(trig)--;
      
	    else
	    {
      
		var_subst(go, script, trig, p, cmd);

		if (!strn_cmp(cmd, "eval ", 5))
		    process_eval(go, script, trig, cmd);
      
		else if (!strn_cmp(cmd, "halt", 4))
		    break;
      
		else if (!strn_cmp(cmd, "global ", 7))
		    process_global(script, trig, cmd);
      
		else if (!strn_cmp(cmd, "return ", 7))
		    ret_val = process_return(script, cmd);
      
		else if (!strn_cmp(cmd, "set ", 4))
		    process_set(script, trig, cmd);
      
		else if (!strn_cmp(cmd, "unset ", 6))
		    process_unset(script, trig, cmd);
      
		else if (!strn_cmp(cmd, "wait ", 5))
		{
		    process_wait(go, script, trig, cmd, cl);
		    early_return = TRUE;
		    break;
		}
      
		else if (!go->cmd_interp(cmd))
		    script_log(script, "Unknown script command '%s'", cmd);
	    }
	}
    }
    ACTOR_FAILED
    {
	ring_log(0, died);
	ret_val = 1;
    }
    END_ACTOR;

    if (!early_return)
    {
	free_var_list(TRIG_VARS(trig));
	TRIG_VARS(trig) = NULL;
	TRIG_DEPTH(trig) = 0;
    }
    
    depth--;
    return ret_val;
}
