/* ************************************************************************
*  file: modify.c                                         Part of DIKUMUD *
*  Usage: Run-time modification (by users) of game variables              *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1997/04/22 04:30:52 $
*  $Revision: 1.11 $
************************************************************************ */

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif
    
#include "structs.h"
#include "handler.h"
#include "db.h"
#include "comm.h"
#include "editor.h"
#include "multiclass.h"
#include "recept.h"
#include "act.h"
#include "utility.h"
#include "modify.h"
#include "find.h"
#include "util_str.h"
#include "constants.h"
#include "interp.h"
#include "util_mem.h"
#include "utils.h"

#define TP_MOB    0
#define TP_OBJ	   1
#define TP_ERROR  2

/* globals */
struct room_data *world;              /* dyn alloc'ed array of rooms     */

const char *string_fields[] =
{
	"name",
	"short",
	"long",
	"description",
	"title",
	"delete-description",
        "localsound",
        "distantsound",
	"\n"
};

const char *room_fields[] =
{
	"name",		/* 1 */
	"description",
	"fs",
	"exit",
	"exdsc",	/* 5 */
        "extra",
	"river",
	"teleport",
	"tunnel",	/* 9 */
	"\n"
};

/* maximum length for text field x+1 */
size_t length[] =
{
	15,
	60,
	256,
	240,
	60
};


size_t room_length[] =
{
	80,
	1024,
        50,
	50,
	512,
	512,
        50,
	100,
        50
};

char *skill_fields[] = 
{
	"learned",
	"affected",
	"duration",
	"recognize",
	"\n"
};

int max_value[] =
{
	255,
	255,
	10000,
	1
};

/* ************************************************************************
*  modification of malloc'ed strings                                      *
************************************************************************ */

/* Add user input to the 'current' string (as defined by d->str) */
void string_add(struct descriptor_data *d, char *str)
{
    int terminator = 0, len;
    int olen;
    char buf[256];
    
    if(LINE_EDITOR)
    {
	/* do nothing if we are paging through a string */
	if(d->showstr_point) {
	    show_string(d, str);
	    return;
	}
 
	/* before we do anything, lets call the handy-dandy editor */
	if( editor_parser(d, str) ) return;
    }

    terminator = 0;
    
    /* determine if this is the terminal string, and truncate if so */
    strcpy(buf, str);
    len = strlen(buf);
    
    if((len > 0) && (buf[len - 1] == '@'))
    {
	len--;
	terminator = 1;
    }
    else
    {
	buf[len++] = '\n';
	buf[len++] = '\r';
    }
    buf[len] = 0;
    
    if(d->str)
	olen = *d->str ? strlen(*d->str) : 0;
    else
	olen = *d->sstr ? ss_length(*d->sstr) - 1 : 0;
    
    if ((len + olen) > d->max_str)
    {
	send_to_char("String too long - Truncated.\n\r", d->character);
	len = d->max_str - olen;
	buf[len] = 0;
	terminator = 1;
    }

    if(d->str)
    {
	if (!(*d->str))
	    *d->str = str_dup(buf);
        else
	{
	    RECREATE(*d->str, char, olen + len + 1);
	    strcpy(*d->str + olen, buf);
	}

    }
    else if(d->sstr)
    {
	if(!(*d->sstr))
	    *d->sstr = ss_make(buf);
	else
	{
	    sstring_t* new_ss;

	    new_ss = ss_empty(olen + len + 1);
	    strcpy(ss_data(new_ss), ss_data(*d->sstr));
	    strcpy(ss_data(new_ss) + olen, buf);
	    ss_free(*d->sstr);
	    *d->sstr = new_ss;
	    ss_insert_hash(new_ss);
	}
    }

    if (terminator)
    {
	d->str = 0;
	d->sstr = 0;
    }
}


#undef MAX_STR

/* interpret an argument for do_string */
void quad_arg(char *arg, int *type, char *name, int *field, char *string)
{
	char buf[MAX_STRING_LENGTH];

	/* determine type */
	arg = one_argument(arg, buf);
	if (is_abbrev(buf, "char"))
	   *type = TP_MOB;
	else if (is_abbrev(buf, "obj"))
	   *type = TP_OBJ;
	else {
		*type = TP_ERROR;
		return;
	}

	/* find name */
	arg = one_argument(arg, name);
	/* field name and number */
	arg = one_argument(arg, buf);
	if (!(*field = old_search_block(buf, 0, strlen(buf), string_fields, 0)))
	   return;

	/* string */
	for (; isspace(*arg); arg++);
	for (; (*string = *arg) != 0 ; arg++, string++);

	return;
}
	
	 
void do_describe(struct char_data* ch, char* arg, int cmd)
{
    if(IS_NPC(ch))
    {
	send_to_char("You're just a mob!\n\r", ch);
	return;
    }
    send_to_char("Enter description, terminate with @\n\r", ch);
    if(ch->description)
    {
	ss_free(ch->description);
	ch->description = 0;
    }
    ch->desc->sstr = &ch->description;
    ch->desc->max_str = 256;
}


/* modification of malloc'ed strings in chars/objects */
void do_string(struct char_data *ch, char *arg, int cmd)
{
    char name[MAX_STRING_LENGTH], string[MAX_STRING_LENGTH];
    struct extra_descr_data *ed, *tmp;
    int field, type;
    struct char_data *mob;
    struct obj_data *obj;
    if (IS_NPC(ch))
	return;
  
    quad_arg(arg, &type, name, &field, string);
  
    if (type == TP_ERROR)
    {
	send_to_char(
"Syntax:\n\rstring ('obj'|'char') <name> <field> [<string>].\n\r",
		     ch);
	return;
    }
  
    if (!field)	{
	send_to_char("No field by that name. Try 'help god: string'.\n\r",
		     ch);
	return;
    }
  
    if (type == TP_MOB)	{
	/* locate the beast */
	if (!(mob = get_char_vis(ch, name))) {
	    send_to_char("I don't know anyone by that name...\n\r", ch);
	    return;
	}
    
	switch(field)	{
	case 1:
	    if (!*string) {
		send_to_char("You have to supply a name!\n\r", ch);
		return;
	    }

	    if(IS_PC(mob))
	    {
		if(GET_TRUST(ch) < TRUST_IMP)
		{
		    send_to_char("You can't change that field for players.",
				 ch);
		    return;
		}
		if(IS_NPC(mob))
		{
		    send_to_char("You can't change that field for polies.",
				 ch);
		    return;
		}
#if 0
		if(find_name(string) != -1)
		{
		    send_to_char("There is already a player by that name.",
				 ch);
		    return;
		}
#endif
		if(parse_name(string, string))
		{
		    send_to_char("That's not a legal character name!", ch);
		    return;
		}
		ss_free(mob->name);
		ss_free(mob->short_descr);
		mob->name = ss_make(string);
		mob->short_descr = ss_share(mob->name);
		do_save(mob, "", 69);
send_to_char("WARNING: You have changed the name of a \n\r", ch);
		return;
	    }
	    ch->desc->sstr = &mob->name;
	    break;
	case 2:
	    if (!IS_NPC(mob) && (GET_TRUST(ch) < TRUST_LORD)){
		send_to_char("That field is for monsters only.\n\r", ch);
		return;
	    }
	    if (!*string) {
		send_to_char("You have to supply a description!\n\r", ch);
		return;
	    }
	    ch->desc->sstr = &mob->short_descr;
	    break;
	case 3:
	    if (!IS_NPC(mob)) {
		send_to_char("That field is for monsters only.\n\r", ch);
		return;
	    }
	    ch->desc->sstr = &mob->long_descr;
	    break;
	case 4:
	    ch->desc->sstr = &mob->description;
	    break;
	case 5:
	    if (IS_NPC(mob))  {
		send_to_char("Monsters have no titles.\n\r",ch);
		return;
	    }
	    if ((GET_TRUST(ch) >= GET_TRUST(mob)) && (ch != mob)) 
		ch->desc->sstr = &mob->title;
	    else {
		send_to_char("Sorry, can't set the title of someone of higher level.\n\r", ch);
		return;
	    }
	    break;
	case 7:
            if(IS_PC(mob)) {
              send_to_char("You can't make people make noise! Use force you dolt!\n\r",ch);
              return;
            }
            ch->desc->sstr = &mob->sounds;
            break;
	case 8:
            if(IS_PC(mob)) {
              send_to_char("You can't make people make noise! Use force you dolt!\n\r",ch);
              return;
            }
            ch->desc->sstr = &mob->distant_snds;
            break;
	default:
	    send_to_char("That field is undefined for monsters.\n\r", ch);
	    return;
	    break;
	}
    } else {			/* type == TP_OBJ */
	/* locate the object */
	if (!(obj = get_obj_vis(ch, name)))    	{
	    send_to_char("Can't find such a thing here..\n\r", ch);
	    return;
	}
    
	switch(field)  	{
      
	case 1: 
	    if (!*string) {
		send_to_char("You have to supply a keyword.\n\r", ch);
		return;
	    } else {
		ch->desc->sstr = &obj->name;
		break;
	    }
	    break;
	case 2: 
	    if (!*string) {
		send_to_char("You have to supply a keyword.\n\r", ch);
		return;
	    } else {
		ch->desc->sstr = &obj->short_description; 
		break;
	    }
	case 3: ch->desc->sstr = &obj->description; break;
	case 4:
	    if (!*string)  	{
		send_to_char("You have to supply a keyword.\n\r", ch);
		return;
	    }
	    /* try to locate extra description */
	    for (ed = obj->ex_description; ; ed = ed->next)
		if (!ed) {
		    CREATE(ed , struct extra_descr_data, 1);
		    ed->next = obj->ex_description;
		    obj->ex_description = ed;
		    ed->keyword = ss_make(string);
		    ed->description = NULL;
		    ch->desc->sstr = &ed->description;
		    send_to_char("New field.\n\r", ch);
		    break;
		}
		else if (!str_cmp(ss_data(ed->keyword), string)) /* the field exists */
		{
		    ch->desc->sstr = &ed->description;
		    send_to_char("Modifying description.\n\r", ch);
		    break;
		}
	    ch->desc->max_str = MAX_STRING_LENGTH;
	    return;		/* the stndrd (see below) procedure does not apply here */
	    break;
	case 6:			/* deletion */
	    if (!*string)  	{
		send_to_char("You must supply a field name.\n\r", ch);
		return;
	    }
	    /* try to locate field */
	    for (ed = obj->ex_description; ; ed = ed->next)
		if (!ed) {
		    send_to_char("No field with that keyword.\n\r", ch);
		    return;
		} else if (!str_cmp(ss_data(ed->keyword), string)) {
		    ss_free(ed->keyword);
		    if (ed->description)
			ss_free(ed->description);
	  
		    /* delete the entry in the desr list */						
		    if (ed == obj->ex_description)
			obj->ex_description = ed->next;
		    else {
			for(tmp = obj->ex_description; tmp->next != ed; 
			    tmp = tmp->next);
			tmp->next = ed->next;
		    }
		    FREE(ed);
	  
		    send_to_char("Field deleted.\n\r", ch);
		    return;
		}
	    break;				
	default:
	    send_to_char(
			 "That field is undefined for objects.\n\r", ch);
	    return;
	    break;
	}
    }
  
    if(ch->desc->str)
    {
	if (*ch->desc->str)
	    FREE(*ch->desc->str);
    
	if (*string) {		/* there was a string in the argument array */ 
	    if (strlen(string) > length[field - 1])	{
		send_to_char("String too long - truncated.\n\r", ch);
		*(string + length[field - 1]) = '\0';
	    }
	    CREATE(*ch->desc->str, char, strlen(string) + 1);
	    strcpy(*ch->desc->str, string);
	    ch->desc->str = 0;
	    send_to_char("Ok.\n\r", ch);
	} else {		/* there was no string. enter string mode */
	    send_to_char("Enter string. terminate with '@'.\n\r", ch);
	    *ch->desc->str = 0;
	    ch->desc->max_str = length[field - 1];
	}
    }
    else if(ch->desc->sstr)
    {
	ss_free(*ch->desc->sstr);
	
	if (*string) {		/* there was a string in the argument array */ 
	    if (strlen(string) > length[field - 1])	{
		send_to_char("String too long - truncated.\n\r", ch);
		*(string + length[field - 1]) = '\0';
	    }
	    *ch->desc->sstr = ss_make(string);
	    ch->desc->sstr = 0;
	    send_to_char("Ok.\n\r", ch);
	} else {		/* there was no string. enter string mode */
	    send_to_char("Enter string. terminate with '@'.\n\r", ch);
	    *ch->desc->sstr = 0;
	    ch->desc->max_str = length[field - 1];
	}
    }	
}




void bisect_arg(char *arg, int *field, char *string)
{
    char buf[MAX_INPUT_LENGTH];
  
    /* field name and number */
    arg = one_argument(arg, buf);
    if (!(*field = old_search_block(buf, 0, strlen(buf), room_fields, 0)))
	return;
  
    /* string */
    for (; isspace(*arg); arg++);
    for (; (*string = *arg) != 0 ; arg++, string++);
  
    return;
}


void do_edit(struct char_data *ch, char *arg, int cmd)
{
  int field, dflags, dir, exroom, dkey, rspeed, rdir,
  tele_room, tele_time, tele_mask, moblim, tele_cnt;
  dword r_flags;
  int s_type;
  char string[512], dirstr[MAX_INPUT_LENGTH];
  struct extra_descr_data *ed, *tmp;
  struct room_data *rp;
  
  rp = real_roomp(ch->in_room);
  
  if ((IS_NPC(ch)) || !IS_GOD(ch))
    return;

  if (!ch->desc)		/* someone is forced to do something. can be bad! */
    return;			/* the ch->desc->str field will cause problems... */

  
  bisect_arg(arg, &field, string);
  
  if (!field)	{
    send_to_char("No field by that name. Try 'help redit'.\n\r", ch);
    return;
  }
  
  r_flags = -1;
  s_type = -1;
  
  switch(field) {
    
  case 1: ch->desc->str = &rp->name; break;
  case 2: ch->desc->str = &rp->description; break;
  case 3: sscanf(string,"%ld %d ",&r_flags,&s_type);
    if ((r_flags < 0)  || (s_type < 0) || (s_type > 10)) {
      send_to_char("Flags must be 0 or positive, sectors must be from 0 to 10\n\r",ch);
      send_to_char("Usage: edit fs <flags> <sector_type>\n\r",ch);
      return;
    }
    rp->room_flags = r_flags;
    rp->sector_type = s_type;
    
    if (rp->sector_type == SECT_WATER_NOSWIM) {
      send_to_char("You need to do speed and flow for this river.\n\r",ch);
      send_to_char("(Set to 0 by default)\n\r",ch);
      rp->river_speed = 0;
      rp->river_dir = 0;
      return;
    }
    return;
    break;
    
  case 4:
    strcpy(dirstr, "");
    dflags = 0;
    dkey = 0;
    exroom = -1;
    sscanf(string,"%s %d %d %d ", dirstr, &exroom, &dflags, &dkey);
    /* check if the exit exists */
      
    if((dir = search_block(dirstr, dirs, 0)) == -1)
    {
      send_to_char("Usage: edit exit <dir> <to_room> <doorflags> <key>\n\r",
		   ch);
      send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
      return;
    }
    
    if (rp->dir_option[dir]) {
      send_to_char("Modifying exit.\n\r",ch);
      rp->dir_option[dir]->exit_info = dflags;
      rp->dir_option[dir]->key = dkey;
      if (real_roomp(exroom) != NULL) {
	rp->dir_option[dir]->to_room = exroom;
      } else {
	send_to_char("Deleting exit.\n\r",ch);
	free_dir(rp->dir_option[dir]);
	rp->dir_option[dir] = 0;
	return;
      }
    } else if (real_roomp(exroom)==NULL) {
      send_to_char("That target room doesn't seem to exist.\n\r", ch);
      return;
    } else {
      send_to_char("New exit.\n\r",ch);
      CREATE(rp->dir_option[dir], struct room_direction_data, 1);
      rp->dir_option[dir]->exit_info = dflags;
      rp->dir_option[dir]->key = dkey;
      rp->dir_option[dir]->to_room = exroom;
    }
    
    if (rp->dir_option[dir]->exit_info>0) {
      string[0] = 0;
      send_to_char("Enter keywords.  Use only 1 line.\n\r",ch);
      send_to_char("Terminate with an @ on the same line.\n\r",ch);
      ch->desc->str = &rp->dir_option[dir]->keyword; 
      break;
    } else {
      return;
    }   
    
  case 5: dir = -1; strcpy(dirstr,"");
    sscanf(string,"%s", dirstr);
    if((dir = search_block(dirstr, dirs, 0)) == -1)
    {
      send_to_char("Usage: edit exdsc <dir>\n\r", ch);
      send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
      send_to_char("You will be prompted for text.\n\r", ch);
      return;
    }
    send_to_char("Enter text, terminate with '@' on a blank line\n\r",ch);
    string[0] = 0;
    if (rp->dir_option[dir]) {
      ch->desc->str = &rp->dir_option[dir]->general_description;
    } else {
      CREATE(rp->dir_option[dir], struct room_direction_data, 1);
      ch->desc->str = &rp->dir_option[dir]->general_description;
    }
    break;
  case 6: 
    /* 
       extra descriptions 
       */
    if (!*string) {
      send_to_char("Usage: edit extra <keyword>\n\r", ch);
      return;
    }
    /* try to locate extra description */
    for (ed = rp->ex_description; ; ed = ed->next)
      if (!ed) {
	CREATE(ed , struct extra_descr_data, 1);
	ed->next = rp->ex_description;
	rp->ex_description = ed;
	ed->keyword = ss_make(string);
	ed->description = NULL;
	ch->desc->sstr = &ed->description;
	send_to_char("New field.\n\r", ch);
	break;
      }  else if (!str_cmp(ss_data(ed->keyword), string)) {
	/* the field exists */
	ch->desc->sstr = &ed->description;
	send_to_char("Modifying description.\n\r", ch);
	break;
      }
    ch->desc->max_str = MAX_STRING_LENGTH;
    return; 
    break;
    
  case 7: strcpy(dirstr, ""); rspeed = -1; rdir = -1;
    sscanf(string,"%s %d", dirstr, &rspeed);
    if((rdir = search_block(dirstr, dirs, 0)) == -1)
    {
      send_to_char("Usage: edit river <dir> <speed>\n\r", ch);
      send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
      return;
    }
    rp->river_speed = rspeed;
    rp->river_dir = rdir;
    return;

  case 8:
    tele_room = -1; tele_time = -1; tele_mask = -1;
    sscanf(string,"%d %d %d", &tele_time, &tele_room, &tele_mask);
    if (tele_room < 0 || tele_time < 0 || tele_mask < 0) {
      send_to_char("Usage: edit tele <time> <room_nr> <tele-flags>\n\r", ch);
      return;
      break;
    } else {
      if (IS_SET(TELE_COUNT, tele_mask)) {
	sscanf(string,"%d %d %d %d", 
	       &tele_time, &tele_room, &tele_mask, &tele_cnt);
	if (tele_cnt < 0) {
	  send_to_char("Usage: edit tele <time> <room_nr> <tele-flags> [tele-count]\n\r", ch);
	  return;
	} else {
	  real_roomp(ch->in_room)->tele_time = tele_time;
	  real_roomp(ch->in_room)->tele_targ = tele_room;
	  real_roomp(ch->in_room)->tele_mask = tele_mask;
	  real_roomp(ch->in_room)->tele_cnt  = tele_cnt;
	}
      } else {
	real_roomp(ch->in_room)->tele_time = tele_time;
	real_roomp(ch->in_room)->tele_targ = tele_room;
	real_roomp(ch->in_room)->tele_mask = tele_mask;
	real_roomp(ch->in_room)->tele_cnt  = 0;
	return;
      }
    }
    
    return;
  case 9:
    if (sscanf(string, "%d", &moblim) < 1) {
      send_to_char("Usage: edit tunnel <mob_limit>\n\r", ch);
      return;
      break;
    } else {
      real_roomp(ch->in_room)->moblim = moblim;
      if (!IS_SET(real_roomp(ch->in_room)->room_flags, TUNNEL))
	SET_BIT(real_roomp(ch->in_room)->room_flags, TUNNEL);
      return;
      break;
    }
  case 20: 
    /* deletion */
    if (!*string)  	{
      send_to_char("You must supply a field name.\n\r", ch);
      return;
    }
    /* try to locate field */
    for (ed = rp->ex_description; ; ed = ed->next)
      if (!ed) {
	send_to_char("No field with that keyword.\n\r", ch);
	return;
      } else if (!str_cmp(ss_data(ed->keyword), string)) {
	FREE(ed->keyword);
	if (ed->description)
	  FREE(ed->description);
	  
	/* delete the entry in the desr list */						
	if (ed == rp->ex_description)
	  rp->ex_description = ed->next;
	else {
	  for(tmp = rp->ex_description; tmp->next != ed; 
	      tmp = tmp->next);
	  tmp->next = ed->next;
	}
	FREE(ed);
	  
	send_to_char("Field deleted.\n\r", ch);
	return;
      }
    break;				
    
  default:
    send_to_char("I'm so confused :-)\n\r",ch);
    return;
    break;
  }
  
  if (*ch->desc->str)	{
    FREE(*ch->desc->str);
  }
  
  if (*string) {		/* there was a string in the argument array */ 
    if (strlen(string) > room_length[field - 1])	{
      send_to_char("String too long - truncated.\n\r", ch);
      *(string + length[field - 1]) = '\0';
    }
    CREATE(*ch->desc->str, char, strlen(string) + 1);
    strcpy(*ch->desc->str, string);
    ch->desc->str = 0;
    send_to_char("Ok.\n\r", ch);
  } else {			/* there was no string. enter string mode */
    send_to_char("Enter string. terminate with '@'.\n\r", ch);
    *ch->desc->str = 0;
    ch->desc->max_str = room_length[field - 1];
  }
  
}


/* **********************************************************************
*  Modification of character skills                                     *
********************************************************************** */


void do_setskill(struct char_data *ch, char *arg, int cmd)
{
	send_to_char("This routine is disabled until it fits\n\r", ch);
	send_to_char("The new structures (sorry Quinn) ....Bombman\n\r", ch);
	return;
}








/* db stuff *********************************************** */


/* One_Word is like one_argument, execpt that words in quotes "" are */
/* regarded as ONE word                                              */

char *one_word(char *argument, char *first_arg )
{
	int found, begin, look_at;

	found = begin = 0;

	do
	{
		for ( ;isspace(*(argument + begin)); begin++);

		if (*(argument+begin) == '\"') {  /* is it a quote */

			begin++;

			for (look_at=0; (*(argument+begin+look_at) >= ' ') && 
			    (*(argument+begin+look_at) != '\"') ; look_at++)
				*(first_arg + look_at) = LOWER(*(argument + begin + look_at));

			if (*(argument+begin+look_at) == '\"')
				begin++;

		} else {

			for (look_at=0; *(argument+begin+look_at) > ' ' ; look_at++)
				*(first_arg + look_at) = LOWER(*(argument + begin + look_at));

		}

		*(first_arg + look_at) = '\0';
		begin += look_at;
	}
	while (fill_word(first_arg));

	return(argument+begin);
}


int help_compare(const void* a, const void* b)
{
    return strcmp(((struct help_index_element*) a)->keyword,
		  ((struct help_index_element*) b)->keyword);
}

void build_help_index(void)
{
    struct help_index_element *list = 0;
    char buf[81], tmp[81], *scan;
    long pos;
    int nr = 0, max = 0;

    if(!(help_fl = fopen(HELP_KWRD_FILE, "r")))
    {
	log("  Could not open help file.");
	return;
    }
    
    for (;;)
    {
	pos = ftell(help_fl);
	fgets(buf, 81, help_fl);
	*(buf + strlen(buf) - 1) = '\0';
	scan = buf;
	for (;;)
	{
	    /* extract the keywords */
	    scan = one_word(scan, tmp);

	    if (!*tmp)
		break;

	    if(nr >= max)
	    {
		max += 16;
		if (!list) {
		    CREATE(list, struct help_index_element, max);
		} else  {
		    RECREATE(list, struct help_index_element, max);
		}
	    }

	    list[nr].pos = pos;
	    list[nr].keyword = str_dup(tmp);

	    nr++;
	}
	/* skip the text */
	do
	    fgets(buf, 81, help_fl);
	while (*buf != '#');
	if ((*(buf + 1) == '~') || feof(help_fl))
	    break;
    }

    /* we might as well sort the stuff */
    qsort(list, nr, sizeof(*list), help_compare);

    help_index = list;
    top_of_helpt = nr - 1;
}

void delete_help_index(void)
{
    int i;

    for(i = 0 ; i <= top_of_helpt ; ++i)
	if(help_index[i].keyword)
	    FREE(help_index[i].keyword);
    FREE(help_index);

    help_index = 0;
    top_of_helpt = 0;

    fclose(help_fl);
    help_fl = 0;
}

void page_string(struct descriptor_data *d, const char *str, int keep_internal)
{
	if (!d)
		return;

	if(d->character &&
	   IS_SET(d->character->flags, PLR_CONTINUOUS))
	{
	    send_to_char(str, d->character);
	    return;
	}
	    
	if (keep_internal)
	{
		CREATE(d->showstr_head, char, strlen(str) + 1);
		strcpy(d->showstr_head, str);
		d->showstr_point = d->showstr_head;
	}
	else
		d->showstr_point = (char*) str;

	show_string(d, "");
}



void show_string(struct descriptor_data *d, const char *input)
{
    register char *src;
    int lines = 0;
    
    while(isspace(*input))
	input++;

    if (*input)
    {
	if (d->showstr_head)
	{
	    FREE(d->showstr_head);
	    d->showstr_head = 0;
	}
	d->showstr_point = 0;
	return;
    }

    /* find a pages worth */
    lines = 0;
    for(src = d->showstr_point ; *src ; src++)
    {
	if(src[0] == '\n')
	{
	    lines++;
	    if(src[1] == '\r')
		src++;

	    if(lines >= 22)
		break;
	}
	else if(src[0] == '\r')
	{
	    lines++;
	    if(src[1] == '\n')
		src++;

	    if(lines >= 22)
		break;
	}
    }

    /* display the page we found */
    char saved = *src;
    *src = 0;
    SEND_TO_Q(d->showstr_point, d);
    *src = saved;

    /* update pointer for next stuff to show */
    d->showstr_point = src;

    /* look for next none-white to see if we're close enough to done */
    while(isspace(*src))
	src++;

    /* done! */
    if(!*src)
    {
	if(d->showstr_head)
	{
	    FREE(d->showstr_head);
	    d->showstr_head = 0;
	}
	d->showstr_point = 0;
    }
}
