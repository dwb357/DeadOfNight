/*************************************************************************
*  file: actwiz.c , Implementation of commands.           Part of DIKUMUD *
*  Usage : Wizard Commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1997/04/28 23:23:24 $
*  $Revision: 1.100 $
************************************************************************* */

#include "config.h"
#include "structs.h"

#include <stdio.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif
#include <sys/time.h>
#include <malloc.h>
#include "comm.h"
#include "interp.h"
#include "cmdtab.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "limits.h"
#include "heap.h"
#include "hash.h"
#include "race.h"
#include "multiclass.h"
#include "constants.h"
#include "limits.h"
#include "utility.h"
#include "act.h"
#include "modify.h"
#include "fight.h"
#include "limits.h"
#include "spelltab.h"
#include "board.h"
#include "magicutils.h"
#include "spec.h"
#include "recept.h"
#include "util_str.h"
#include "find.h"
#include "sblock.h"
#include "periodic.h"
#include "spell_util.h"
#include "hero.h"
#include "util_mem.h"
#include "utils.h"
#include "util_time.h"
#include "util_num.h"
#include "weather.h"
#include "vnum.h"
#include "process.h"
#include "actor.h"
#include "shop.h"
#include "find.h"

#ifdef __cplusplus
extern "C"
{
#endif

    char* crypt(const char*, const char*);

#ifdef AUX
    FILE* popen(const char*, const char*);
#endif
    
#ifdef __cplusplus
};
#endif

/* forward declarations */
    void CreateOneRoom(dword loc_nr);


/* for automatic shutdown */
event_t *shutdown_event = NULL;
int shutdown_time = 0;


void stop_all_followers(struct char_data *ch)
{
  register struct char_data *i;

  EACH_CHARACTER(m_iter, i) {
    if (i->master==ch)
      stop_follower(i, NULL, 0);
  }
  END_AITER(m_iter);
}

void trans_affects(struct char_data *from, struct char_data *to)
{
  struct affected_type *af, *next_af_dude, afcopy;

  for (af = from->affected ; af ; af = next_af_dude) {
    next_af_dude = af->next;

    afcopy = *af;

    affect_join(to, &afcopy, FALSE, FALSE);
    affect_remove(from, af);
  }
}

void do_reimburse(struct char_data *ch, char *argument, int cmd)
{
  char name[MAX_INPUT_LENGTH];
  struct char_data *victim;
  int level;
    
  argument = one_argument(argument, name);

  if (*name) {
    if (!(victim = get_char_room_vis(ch, name))) {
      send_to_char("That player is not here.\n\r", ch);
      return;
    }
  } else {
    send_to_char("Reimburse who?\n\r", ch);
    return;
  }

  if (IS_NPC(victim)) {
    send_to_char("You can't reimburse an NPC.\n\r", ch);
    return;
  }

  level = GET_MAX_LEVEL(victim);

  give_reimb_items(victim, level);

  send_to_char("The gods take pity and reequip you.\n\r", victim);
  if(ch)
    send_to_char("You reequip them.\n\r", ch);

  do_save(victim, "", 69);
}    

void give_reimb_items(struct char_data* ch, int level)
{
    struct obj_data* obj;
    struct
    {
	int item, level;
    }
    *reimb,
    reimbs[] =
    {
	{ OBJ_REIMB_SHIELD,	0 },	/* shield */
	{ OBJ_REIMB_DAGGER,	0 },	/* dagger */
	{ OBJ_REIMB_LIGHT,	0 },	/* light */
	{ OBJ_REIMB_GLOVES,	0 },	/* gloves */
	{ OBJ_REIMB_RING,	0 },	/* ring */
	{ OBJ_REIMB_RING,	6 },	/* ring */
	{ OBJ_REIMB_CROWN,	6 },	/* crown */
	{ OBJ_REIMB_BOOTS,	6 },	/* boots */
	{ OBJ_REIMB_ARMOR,	15 },	/* armor */
	{ OBJ_REIMB_SLEEVES,	15 },	/* sleeves */
	{ OBJ_REIMB_CLOAK,	15 },	/* cloak */
	{ OBJ_REIMB_CLOAK,	25 },	/* cloak */
	{ OBJ_REIMB_BELT,	25 },	/* belt */
	{ OBJ_REIMB_TUNIC,	25 },	/* tunic */
	{ OBJ_REIMB_LEGGINGS,	40 },	/* leggings */
	{ OBJ_REIMB_BRACELET, 	40 },	/* bracelet */
	{ OBJ_REIMB_BRACELET, 	40 },	/* bracelet */
	{ OBJ_REIMB_THROW,	40 },	/* throw dagger */
	{ OBJ_REIMB_CRYSTAL,	40 },	/* crystal */
	{ -1,	-1 }	/* end of list marker */
    };

    for(reimb = reimbs ; reimb->level > -1 && reimb->level <= level ; reimb++)
	if((obj = make_object(reimb->item, VIRTUAL)) != 0)
	    obj_to_char(obj, ch);
}

void do_dir(struct char_data *ch, char *argument, int cmd)
{
	FILE *fp;
	char buf[2400], tmp[1000];
	char command[] = "ls -C ~rob/brian/lib/world";

	if (!(fp = popen(command, "r"))) {
                printf("Error with popen\n");
                exit(3);
        }
	strcpy(buf, "");

        do {
                fgets(tmp, 999, fp);
                if(!feof(fp)) {
                        strcat(buf, tmp);
                }
	/* send_to_char(tmp, ch); */
        } while (!feof(fp));

	page_string(ch->desc, buf, 1);

	pclose(fp);

	/* send_to_char("This command isn't implemented yet\n\r", ch); */
}

void do_auth(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    char buf[256];
    int done=FALSE;
    struct descriptor_data *d;
    int flag = -1;

    if (IS_NPC(ch)) return;

    /* parse the argument */
    /* get char name */
    argument = one_argument(argument, name);

    while(*argument == ' ')
	argument++;
    
    if(!name[0])
    {
	send_to_char("authorize <name> <yes|no|message>\n\r", ch);
	send_to_char("authorize list\n\r", ch);
	if(GET_TRUST(ch) >= TRUST_GOD)
	    send_to_char("authorize all <yes|no|ask>\n\r", ch);
	return;
    }
    else if((GET_TRUST(ch) >= TRUST_GOD) && !strcmp(name, "all"))
    {
	one_argument(argument, name);

	if(is_abbrev(name, "yes"))
	{
	    act("$n has authorized all new chars.",
		FALSE, ch, 0, 0, TO_LOG);
	    AUTH_PLAYER = 0;
	    flag = NEWBIE_START;
	}
	else if(is_abbrev(name, "no"))
	{
	    act("$n has denied all new chars.",
		FALSE, ch, 0, 0, TO_LOG);
	    AUTH_PLAYER = -1;
	    flag = NEWBIE_AXE;
	}
	else if(is_abbrev(name, "ask"))
	{
	    act("$n has turned on new character authorization.",
		FALSE, ch, 0, 0, TO_LOG);
	    AUTH_PLAYER = 1;
	    return;
	}
	else
	{
	    send_to_char("usage: auth all <yes|no|ask>\n\r", ch);
	    return;
	}
	name[0] = 0;
    }
    else if(is_abbrev(name, "list"))
    {
	name[0] = 0;
	flag = -2;
    }
    else if(is_abbrev(argument, "yes"))
    {
	flag = NEWBIE_START;
    }
    else if(is_abbrev(argument, "no"))
    {
	flag = NEWBIE_AXE;
    }
    
    /*
      search through descriptor list for player name
      */
    done = 0;
    
    EACH_DESCRIPTOR(d_iter, d)
    {
	if(d->character && d->character->name &&
	   d->connected == CON_AUTH)
	{
	    if(!name[0] || !str_cmp(GET_IDENT(d->character), name))
	    {
		done++;

		if(flag == -2)
		{
		    print_ch(ch, "%-20s: %s\n",
			     GET_REAL_NAME(d->character),
			     ss_data(d->hostname));
		}
		else if(flag == -1)
		{
		    SEND_TO_Q(argument, d);
		    SEND_TO_Q("\n\r", d);
		    sprintf(buf, "do_auth: $n sent $N '%s'",
			    argument);
		    act(buf, TRUE, ch, 0, d->character, TO_LOG);
		}
		else if(flag == NEWBIE_START)
		{
		    d->auth_state = NEWBIE_START;
		    SEND_TO_Q("You have been accepted.  Press enter\n\r", d);
		    act("do_auth: $n allowed $N",
			TRUE, ch, 0, d->character, TO_LOG);
		}
		else if(flag == NEWBIE_AXE)
		{
		    SEND_TO_Q("You have been denied.  Press enter\n\r", d);
		    d->auth_state = NEWBIE_AXE;
		    act("do_auth: $n denied $N",
			TRUE, ch, 0, d->character, TO_LOG);
		}		    
		    
		if(name[0])
		    break;
	    }
	}
    }
    END_ITER(d_iter);
  

    /*
      if not found, return error
      */
    if(!done)
	send_to_char("That player was not found.\n\r", ch);
}

void do_passwd(struct char_data *ch, char *argument, int cmdnum)
{
   char name[MAX_INPUT_LENGTH], npasswd[MAX_INPUT_LENGTH];
   struct char_data* player;
   
   /*
    *  sets the specified user's password.
    */
   if(IS_NPC(ch))
       return;
   
   /*
    *  get user's name:
    */
   argument = one_argument(argument, name);
   argument = one_argument(argument, npasswd);


   if(!*name && !*npasswd)
   {
     send_to_char("usage: chpwd [<name>] <passwd>\n\r", ch);
     return;
   }

   if(*npasswd)
   {
       if(GET_TRUST(ch) < TRUST_IMP)
       {
	   send_to_char("try \"chpwd <passwd>\"\n", ch);
	   return;
       }

       /*
	* see if they're in the game
	*/
       if((player = find_player_in_world(name)) != 0)
       {
	   send_to_char("They're in the game.  Chomp them first...\n\r", ch);
	   return;
       }
   
       /*
	*   Look up character
	*/
       if(!(player = LoadChar(0, name, READ_ALL)))
       {
	   send_to_char("No such player\n\r", ch);
	   return;
       }

       /*
	* Check if the guy should be doing this
	*/
       if(GET_TRUST(ch) <= GET_TRUST(player))
       {
	   send_to_char("You can't do that!\n\r", ch);
	   return;
       }
   }
   else
   {
       strcpy(npasswd, name);
       player = ch;
   }
   
   /*
    *  encrypt new password.
    */
   if (!*npasswd || strlen(npasswd) > 10)
   {
       send_to_char("Illegal password\n\r", ch);
       return;
   }

   ss_free(player->password);
   player->password = ss_make(crypt(npasswd, GET_NAME(ch)));

   if(player != ch)
   {
       /*
	*   save char to file
	*/
       SaveChar(NULL, player, player->in_room, 0);

       /*
	* and delete them from memory
	*/
       delete player;
   }

   send_to_char("Changed\n\r", ch);
}

void do_instazone(struct char_data *ch, char *argument, int cmdnum)
{
  char cmd, c, buf[80];
  int i, start_room, end_room, j, arg1, arg2, arg3;
  struct char_data *p;
  struct obj_data *o;
  struct room_data *room;
  FILE *fp;
  
  
  if (IS_NPC(ch))
    return;
  
  /*
   *   read in parameters (room #s)
   */
  start_room = -1; end_room = -1;
  sscanf(argument, "%d%c%d", &start_room, &c, &end_room);
  
  if ((start_room == -1) || (end_room == -1)) {
    send_to_char("Instazone <start_room> <end_room>\n\r", ch);
    return;
  }
  
  fp = (FILE *)MakeZoneFile(ch);
  
  if (!fp) {
    send_to_char("Couldn't make file.. try again later\n\r", ch);
    return;
  }
  
  for (i = start_room; i<=end_room; i++) {
    room = real_roomp(i);
    if (room) {
      /*
       *  first write out monsters
       */
      for (p = room->people; p; p = p->next_in_room) {
	if (IS_NPC(p)) {
	  cmd = 'M';
	  arg1 = MobVnum(p);
	  arg2 = mob_index[p->nr].number;
	  arg3 = i;
	  Zwrite(fp, cmd, 0, arg1, arg2, arg3, GET_NAME(p));
	  for (j = 0; j<MAX_WEAR; j++) {
	    if (p->equipment[j]) {
	      if (p->equipment[j]->item_number >= 0) {
		cmd = 'E'; 
		arg1 = ObjVnum(p->equipment[j]);
		arg2 = obj_index[p->equipment[j]->item_number].number;
		arg3 = j;
		strcpy(buf, OBJ_SHORT(p->equipment[j]));
		Zwrite(fp, cmd,1,arg1, arg2, arg3, 
		       buf);
		RecZwriteObj(fp, p->equipment[j]);
	      }
	    }
	  }
	  for (o = p->carrying; o; o=o->next_content) {
	    if (o->item_number >= 0) {
	      cmd = 'G';
	      arg1 = ObjVnum(o);
	      arg2 = obj_index[o->item_number].number;
	      arg3 = 0;
	      Zwrite(fp, cmd, 1, arg1, arg2, arg3, OBJ_SHORT(o));
	      RecZwriteObj(fp, o);
	    }
	  }
	}
      }
      /*
       *  write out objects in rooms
       */
      for (o = room->contents; o; o= o->next_content) {
	if (o->item_number >= 0) {
	  cmd = 'O';
	  arg1 = ObjVnum(o);
	  arg2 = obj_index[o->item_number].number;
	  arg3 = i;
	  Zwrite(fp, cmd, 0, arg1, arg2, arg3, OBJ_SHORT(o));
	  RecZwriteObj(fp, o);
	}
      }
      /*
       *  lastly.. doors
       */
      
      for (j = 0; j < 6; j++) {
	/*
	 *  if there is an door type exit, write it.
	 */
	if (room->dir_option[j]) {  /* is a door */
	  if (room->dir_option[j]->exit_info) {
	    cmd = 'D';
	    arg1 = i ;
	    arg2 = j;
	    arg3 = 0;
	    if (IS_SET(room->dir_option[j]->exit_info, EX_CLOSED)) {
	      arg3 = 1;
	    }
	    if (IS_SET(room->dir_option[j]->exit_info, EX_LOCKED)) {
	      arg3 = 2;
	    }
	    Zwrite(fp, cmd, 0, arg1, arg2, arg3, room->name);
	  }
	}
      }
    }
  }
  fclose(fp);

}


void do_highfive(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH];
    struct char_data *tch;

    if(!argument)
    {
	send_to_char("Who do you wish to high five?\n\r", ch);
	return;
    }
    
    only_argument(argument, buf);

    if ((tch = get_char_room_vis(ch,buf)) == 0)
    {
	send_to_char("I don't see anyone here like that.\n\r", ch);
	return;
    }
    
    if(ch == tch)
    {
	if(IS_GOD(ch))
	    act("Time stops as the world laughs at $n for highfiving $mself.",
		FALSE, ch, 0, tch, TO_WORLD_NOTVICT);
	else
	    act("$n high fives $mself.", TRUE, ch, 0, tch, TO_ROOM);
	act("You high five yourself.", FALSE, ch, 0, tch, TO_CHAR);
    }
    else if (IS_GOD(tch) && IS_GOD(ch))
    {
	act("Time stops for a moment as $n and $N high five.",
	    FALSE, ch, 0, tch, TO_WORLD_NOTVICT);
	act("Time stops for a moment as you high five $N.",
	    FALSE, ch, 0, tch, TO_CHAR);
	act("Time stops for a moment as $n high fives you.",
	    FALSE, ch, 0, tch, TO_VICT);
    }
    else
    {
	act("$n gives you a high five.", TRUE, ch, 0, tch, TO_VICT);
	act("You give a hearty high five to $N.", TRUE, ch, 0, tch, TO_CHAR);
	act("$n and $N do a high five.", TRUE, ch, 0, tch, TO_NOTVICT);
    }
}

void do_rload(struct char_data *ch, char *argument, int cmd)
{
  char i, fname[MAX_INPUT_LENGTH];
  int start= -1, end = -2; 

  if (IS_NPC(ch)) return;

  for (i = 0; *(argument + i) == ' '; i++);
  if (!*(argument + i)) {
    send_to_char("Load? Fine!  Load we must, But what?\n\r", ch);
    return;
  }

  if (sscanf(argument,"%d %d %s", &start, &end, fname) < 3)
    strcpy(fname, GET_IDENT(ch));
      
  if ((start <= end) && (start != -1) && (end != -2)) {
    RoomLoad(ch,start,end,fname);
  }
}


void do_rsave(struct char_data *ch, char *argument, int cmd)
{
    char i, buf[256], fname[MAX_INPUT_LENGTH];
    int start= -1, end = -2; 

    if (IS_NPC(ch)) return;
    if (!IS_GOD(ch)) return;

    for (i = 0; *(argument + i) == ' '; i++);
    if (!*(argument + i)) {
	send_to_char("Save? Fine!  Save we must, But what?\n\r", ch);
	return;
    }
    if (sscanf(argument,"%d %d %s", &start, &end, fname) < 3)
	strcpy(fname, GET_IDENT(ch));

    if(strchr(fname, '/'))
    {
	send_to_char("Sorry, the file name can not have a '/' in it.\n\r", ch);
	return;
    }
   
    if ((start <= end) && (start != -1) && (end != -2)) {
	sprintf(buf,"mv world/%s world/%s.bak", fname, fname);
	system(buf);
	RoomSave(ch,start,end, fname);
    }
}


void do_emote(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_STRING_LENGTH];

    /* if (IS_NPC(ch) && (cmd != 0))
       return; */

    if (apply_soundproof(ch)) {
	return;
    }


    while(isspace(*argument))
	argument++;

    if(!*argument)
	send_to_char("Yes.. But what?\n\r", ch);
    else
    {
	sprintf(buf,"~#C%ld %s", ch->myIdent, escape(argument));
	sub_write(buf, ch, FALSE, TO_ROOM);
	if(IS_SET(ch->flags, PLR_ECHO))
	{
	    sprintf(buf, "%s %s", GET_NAME(ch), escape(argument));
	    sub_write(buf, ch, FALSE, TO_CHAR);
	}
	else
	    send_to_char("Ok.\n\r", ch);
    }
}



void do_echo(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH + 3];
	
    while(isspace(*argument))
	argument++;

    if(!*argument || !IS_GOD(ch))
    {
	send_to_char("use \"set echo\" instead\n\r", ch);
    }
    else
    {
        sprintf(buf,"%s\n\r", argument);
	if(!IS_SET(ch->flags, PLR_ECHO))
	    send_to_room_except(buf, ch->in_room, ch);
	else
	    send_to_room(buf,ch->in_room);
	send_to_char("Ok.\n\r", ch);
    }
}

void do_system(struct char_data *ch, char *argument, int cmd)
{
	char buf[256];
	
	if (IS_NPC(ch))
		return;

	while(isspace(*argument))
	    argument++;

	if(!*argument)
		send_to_char("That must be a mistake...\n\r", ch);
	else	{
		sprintf(buf,"\n\r%s\n\r", argument);
                send_to_all_regardless(buf);
	}
}



void do_trans(struct char_data *ch, char *argument, int cmd)
{
    struct descriptor_data *i;
    struct char_data *victim;
    char buf[MAX_INPUT_LENGTH];
    dword target;

    if (IS_NPC(ch))
	return;

    only_argument(argument,buf);

    if (!*buf)
	send_to_char("Who do you wish to transfer?\n\r",ch);
    else if (str_cmp("all", buf))
    {
	if (!(victim = get_char_vis_world(ch,buf, NULL)) ||
	    (!IS_NPC(victim) && !CAN_SEE(ch,victim)))
	    send_to_char("No-one by that name around.\n\r",ch);
	else if (GET_TRUST(ch) < GET_TRUST(victim))
               send_to_char("You failed.\n\r",ch);
        else
	{
	    act("$n disappears with a loud bang!",
		FALSE, victim, 0, 0, TO_ROOM);
	    target = ch->in_room;
	    char_from_room(victim);
	    char_to_room(victim,target);
	    act("$n arrives with a blinding flash of green light.",
		FALSE, victim, 0, 0, TO_ROOM);
	    act("$n has transferred you!",FALSE,ch,0,victim,TO_VICT);
	    do_look(victim,"",15);
	    send_to_char("Ok.\n\r",ch);
	}
    }
    else			/* Trans All */
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->character != ch && i->connected == CON_PLAYING) {
		victim = i->character;
		act("$n disappears with a loud bang!", FALSE, victim, 0, 0, TO_ROOM);
		target = ch->in_room;
		char_from_room(victim);
		char_to_room(victim,target);
		act("$n arrives with a blinding flash of green light.", FALSE, victim, 0, 0, TO_ROOM);
		act("$n has transferred you!",FALSE,ch,0,victim,TO_VICT);
		do_look(victim,"",15);
	    }
	}
	END_ITER(d_iter);

	send_to_char("Ok.\n\r",ch);
    }
}




void do_at(struct char_data *ch, char *argument, int cmd)
{
    char command[MAX_INPUT_LENGTH], loc_str[MAX_INPUT_LENGTH];
    int loc_nr, location, original_loc;
    struct char_data *target_mob;
    struct obj_data *target_obj;
  
    if (IS_NPC(ch))
	return;
  
    half_chop(argument, loc_str, command);
    if (!*loc_str)
    {
	send_to_char("You must supply a room number or a name.\n\r", ch);
	return;
    }
  
    if (isdigit(*loc_str) && !strchr(loc_str, '.'))
    {
	loc_nr = atoi(loc_str);
	if (NULL==real_roomp(loc_nr)) {
	    send_to_char("No room exists with that number.\n\r", ch);
	    return;
	}
	location = loc_nr;
    } else if ((target_mob = get_char_vis(ch, loc_str)) != 0) {
	if (IS_NPC(target_mob))
	    location = target_mob->in_room;
	else if (!CAN_SEE(ch,target_mob)) {
	    send_to_char("No such creature or object around.\n\r", ch);
	    return;
	}
	else location = target_mob->in_room;
    } else if ((target_obj=get_obj_vis_world(ch, loc_str, NULL)) != 0)
	if (target_obj->in_room != NOWHERE)
	    location = target_obj->in_room;
	else
	{
	    send_to_char("The object is not available.\n\r", ch);
	    return;
	}
    else
    {
	send_to_char("No such creature or object around.\n\r", ch);
	return;
    }
  
    /* check for peeking */
    if (IS_SET(real_roomp(location)->room_flags, GOD_RM) &&
	(GET_TRUST(ch) < TRUST_LORD)) {
	send_to_char(
"If they wanted you nosing around it wouldn't be GOD_ROOM, now would it?\n\r",
		     ch);
	return;
    }

    /* a location has been found. */
    original_loc = ch->in_room;
    char_from_room(ch);
    char_to_room(ch, location);

    command_interpreter(ch, command, 0);
  
    /* check if the guy's still there */
    for (target_mob = real_roomp(location)->people; target_mob; target_mob =
	 target_mob->next_in_room)
	if (ch == target_mob) {
	    char_from_room(ch);
	    char_to_room(ch, original_loc);
	    break;
	}
}


void do_goto(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH];
    int loc_nr, location;
    struct char_data *target_mob, *v;
    struct obj_data *target_obj;
    struct room_data* rp;
    
    if (IS_NPC(ch))
	return;

    if (!IS_GOD(ch))
    {
        send_to_char("There's no place like home...there's no place like home!\n\r", ch);
        return;
    }  

    only_argument(argument, buf);
    if (!*buf)	{
	send_to_char("You must supply a room number or a name or type goto home.\n\r", ch);
	return;
    }
  
    if (isdigit(*buf) && !strchr(buf, '.'))
    {
	loc_nr = atoi(buf);
	if (NULL==real_roomp(loc_nr))
	{
	    if (GET_TRUST(ch) < TRUST_CREATOR || loc_nr < 0)
	    {
		send_to_char("No room exists with that number.\n\r", ch);
		return;
	    }
	    else
	    {
#if HASH
#else
		if (loc_nr < WORLD_SIZE) {
#endif
		    send_to_char("You form order out of chaos.\n\r", ch);
		    CreateOneRoom(loc_nr);

#if HASH
#else
		} else {
		    send_to_char("Sorry, that room # is too large.\n\r", ch);
		    return;
		}
#endif
	    }
	}
	/* a location has been found. */
	location = loc_nr;
    }
    else if (is_abbrev(buf,"home"))
    {
	location = GET_HOME(ch);
	if(!location)
	    location = GET_HOME(ch) = ROOM_IMMORT_HOME;
	if(!real_roomp(location))
	{
	    send_to_char("Better create your home first bozo...\n\r", ch);
	    return;
	}
    }
    else if ((target_mob = get_char_vis_world(ch, buf, NULL)) != 0)
    {
	location = target_mob->in_room;
    }
    else if ((target_obj = get_obj_vis_world(ch, buf, NULL)) != 0)
    {
	if (target_obj->in_room != NOWHERE)
	    location = target_obj->in_room;
	else
	{
	    send_to_char("The object is not available.\n\r", ch);
	    send_to_char("Try where #.object to nail its room number.\n\r", ch);
	    return;
	}
    }
    else
    {
	send_to_char("No such creature or object around.\n\r", ch);
	return;
    }
  
    if (!(rp = real_roomp(location)))
    {
	log("Massive error in do_goto. Everyone Off NOW.");
	return;
    }
  
    if (IS_SET(rp->room_flags, IMMORT_RM) &&
	(!IS_GOD(ch))) {
	send_to_char("Who do you think you are, an Immortal?\n\r", ch);
	return;
    }
    if (IS_SET(rp->room_flags, GOD_RM) &&
	(GET_TRUST(ch) < TRUST_IMP)) {
	send_to_char("Who do you think you are, an Implementor?\n\r", ch);
	return;
    }
  
    if (IS_SET(ch->flags, PLR_STEALTH) && (GET_INVIS_LEV(ch) < TRUST_DEMIGOD)) {
	for (v = real_roomp(ch->in_room)->people; v; v= v->next_in_room) {
	    if ((ch != v) && (GET_TRUST(v) >= GET_INVIS_LEV(ch))) {
#if 0
		if (IS_SET(ch->pmask, BIT_POOF_OUT) &&
		    ch->poofout)
		    act(ch->poofout, FALSE, ch, 0, v, TO_VICT);
		else
#endif
		    act("$n steps into the shadows.", 
			FALSE, ch, 0, v, TO_VICT);
	    }
	}
    } else if (GET_INVIS_LEV(ch) < TRUST_DEMIGOD) {
#if 0
	if (IS_SET(ch->pmask, BIT_POOF_OUT) &&
	    ch->poofout)
	    act(ch->poofout, FALSE, ch, 0, 0, TO_ROOM);
	else
#endif
	    act("$n steps into the shadows.", 
		FALSE, ch, 0, 0, TO_ROOM);
    }
  
    if (ch->fighting)
	stop_fighting(ch);

    if(MOUNTED(ch))
	Dismount(ch, MOUNTED(ch), POSITION_STANDING);

    if(RIDDEN(ch))
	Dismount(RIDDEN(ch), ch, POSITION_STANDING);
    
    char_from_room(ch);
    char_to_room(ch, location);
  
    if (IS_SET(ch->flags, PLR_STEALTH) && (GET_INVIS_LEV(ch) < TRUST_DEMIGOD)) {
	for (v = real_roomp(ch->in_room)->people; v; v= v->next_in_room) {
	    if ((ch != v) && IS_GOD(v)) {
#if 0
		if (IS_SET(ch->pmask, BIT_POOF_IN) &&
		    ch->poofin)
		    act(ch->poofin, FALSE, ch, 0, v, TO_VICT);
		else
#endif
		    act("$n slowly fades into existence.", 
			TRUE, ch, 0,v,TO_VICT);	
	    }
	}
    } else if (GET_INVIS_LEV(ch) < TRUST_DEMIGOD) {
#if 0
	if (IS_SET(ch->pmask, BIT_POOF_IN) ||
	    ch->poofin)
	    act(ch->poofin, FALSE, ch, 0, v, TO_ROOM);
	else
#endif
	    act("$n slowly fades into existence.", 
		TRUE, ch, 0, 0, TO_ROOM);	
    }
    do_look(ch, "",15);
}



void do_stat(struct char_data *ch, char *argument, int cmd)
{
    struct affected_type *aff;
    struct obj_affected_type *at;
    char arg1[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    char buf3[MAX_STRING_LENGTH];
    struct room_data *rm=0;
    struct char_data *k=0;
    struct obj_data  *j=0;
    struct obj_data  *j2=0;
    struct extra_descr_data *desc;
    struct follow_type *fol;
    struct char_data* tch;
    int i, virt;
    int i2, count;
    bool found;
    string_block	sb;
    

    only_argument(argument, arg1);

    count = 1;
  
    /* no argument */
    if (!*arg1)
    {
	send_to_char("Stats on who or what?\n\r",ch);
    }
    else if (!str_cmp("room", arg1))
    {
	/* stats on room */
	rm = real_roomp(ch->in_room);
	sb.printf("Room name: %s, Of zone : %d. V-Number : %ld, In room : %ld\n\r",
		  rm->name, rm->zone, rm->number, ch->in_room);
      
	sb.append("Sector type: ");
	sprinttype(rm->sector_type,sector_types,buf);
	sb.append(buf);
      
	if(rm->specials)
	{
	    for(SpecialProc* sp = rm->specials ; sp ; sp = sp->next)
	    {
		sb.append("\n\rSpecial Proc: ");
		sb.append(sp->name);
	    }
	}
	else
	    sb.append("\n\rNo Special Proc");
      
	sb.append("\n\rRoom flags: ");
	sprintbit((unsigned long) rm->room_flags,room_bits,buf);
	sprintf(buf, "  light: %d", rm->light);
	sb.append(buf);
	if(!IS_SET(rm->room_flags, INDOORS))
	    sb.printf("+%d\n\r", ambient_light);

	else
	    sb.append("\n\r");
		
	if (rm->tele_time > 0) {
	    sb.printf("Ttime: %d  Ttarg: %d  Ttype: ",
		      rm->tele_time, rm->tele_targ);
	    sprintbit(rm->tele_mask, tel_types, buf);
	    sb.append(buf);
	    sb.printf("  Tcnt: %d\n\r", rm->tele_cnt);
	}

	sb.append("Description:\n\r");
	sb.append(rm->description);
      
	sb.append("Extra description keywords(s): ");
	if(rm->ex_description) {
	    sb.append("\n\r");
	    for (desc = rm->ex_description; desc; desc = desc->next) {
		sb.append(ss_data(desc->keyword));
		sb.append("\n\r");
	    }
	    sb.append("\n\r");
	} else {
	    sb.append("None\n\r");
	}
      
	sb.append("\n\r------- Chars present -------\n\r");
	for (k = rm->people; k; k = k->next_in_room)
	{
	    if(CAN_SEE(ch, k))
	    {
		sb.append(GET_NAME(k));
		if(IS_NPC(k))
		{
		    if(IS_SET(k->mob_act, ACT_POLYSELF))
			sb.printf(" (%s) (PC)\n\r",
				  GET_NAME(real_character(k)));
		    else
			sb.append("(MOB)\n\r");
		}
		else
		    sb.append("(PC)\n\r");
	    }
	}

	if(rm->lurkers)
	{
	    sb.append("\n\r------- Lurkers present -------\n\r");
	    for (k = rm->lurkers; k; k = k->next_in_room)
	    {
		sb.append(GET_NAME(k));
		if(IS_NPC(k))
		{
		    if(IS_SET(k->mob_act, ACT_POLYSELF))
			sb.printf(" (%s) (PC)\n\r",
				  GET_NAME(real_character(k)));
		    else
			sb.append("(MOB)\n\r");
		}
		else
		    sb.append("(PC)\n\r");
	    }
	}
	
	if(rm->deaths)
	{
	    mob_death*		md;
	    
	    sb.append("\n\r------ Spirits Present ------\n\r");
	    for(md = rm->deaths ; md ; md = md->next)
	    {
		char*	name = ss_data(mob_index[real_mobile(md->mob)].name);
		
		sb.printf("%2d - %5ld - %s\n\r", md->count, md->mob, name);
	    }
	}
	
	sb.append("\n\r--------- Contents ----------\n\r");
	for (j = rm->contents; j; j = j->next_content)
	{
	    sb.append(OBJ_NAME(j));
	    sb.append("\n\r");
	}
      
	sb.append("\n\r------- Exits defined -------\n\r");
	for (i = 0; i <= 5; i++) {
	    if (rm->dir_option[i]) {
		sb.append("Direction ");
		sb.append(dirs[i]);
		sb.append("  Keyword:  ");
		if(rm->dir_option[i]->keyword)
		    sb.append(rm->dir_option[i]->keyword);
		else
		    sb.append("<NONE>");
		sb.append("\n\rDescription:\n\r");
		if(rm->dir_option[i]->general_description)
		    sb.append(rm->dir_option[i]->general_description);
		else
		    sb.append("UNDEFINED\n\r");
		sprintbit((unsigned long) rm->dir_option[i]->exit_info,
			  exit_bits,buf2);
		sb.printf(
       "Exit flag: %s \n\rKey no: %ld\n\rTo room (R-Number): %ld\n\r",
                          buf2, rm->dir_option[i]->key,
			  rm->dir_option[i]->to_room);
	    }
	}
    }
    else if ((k = get_char_vis_world(ch, arg1, &count)) != 0)
    {
	/* mobile in world */
	sprinttype(k->sex, sex_types, buf);
	sb.append(buf);
	
	sprintf(buf, " %s - Name: '%s' [R-Number%d], In room [%ld]",
		(!IS_NPC(k) ? "PC" : (!IS_MOB(k) ? "NPC" : "MOB")),
		GET_NAME(k), k->nr, k->in_room);
	sb.append(buf);

	if(IS_SET(k->delete_flag, DELETE))
	    sb.append(" DELETE");
	if(IS_SET(k->delete_flag, PROTECT))
	    sb.append(" PROTECTED");
	if(IS_SET(k->delete_flag, HOUSED))
	    sb.append(" HOUSED");
	
	sb.append("\n\r");

	if (!IS_MOB(k))
	    sb.printf("File version: %d", k->file_version);
	
	sb.append("\n\rShort description: ");
	sb.append(k->short_descr ? ss_data(k->short_descr) : "None");
	sb.append("\n\r");
      
	sb.append("Title: ");
	sb.append(k->title ? ss_data(k->title) : "None");
	sb.append("\n\r");
      
	sb.append("Long description: ");
	sb.append((k->long_descr ? ss_data(k->long_descr) : "None"));
	sb.append("\n\r");
      
	sb.append("Description:\n\r");
	sb.append((k->description ? ss_data(k->description) : "None"));
	sb.append("\n\r");
      
        sb.append("Local sounds: ");
        sb.append(k->sounds ? ss_data(k->sounds) : "None");
        sb.append("\n\r");

        sb.append("Distant sounds: ");
        sb.append((k->distant_snds ? ss_data(k->distant_snds) : "None"));
        sb.append("\n\r");

	sb.append("Class: ");
	sprintbit(k->clss,pc_class_types, buf);
	sb.append(buf);

	sb.printf("\n\rLevel [M:%2d C:%2d W:%2d T:%2d P:%2d D:%2d S:%2d R:%2d H:%2d B:%2d]",
		  k->level[0], k->level[1], 
		  k->level[2], k->level[3], 
		  k->level[4], k->level[5],
		  k->level[6], k->level[7],
		  k->level[8], k->level[9]);

	sb.printf("\n\rMax   [M:%2d C:%2d W:%2d T:%2d P:%2d D:%2d S:%2d R:%2d H:%2d B:%2d]\n\r",
		  k->high_level[0], k->high_level[1], 
		  k->high_level[2], k->high_level[3], 
		  k->high_level[4], k->high_level[5],
		  k->high_level[6], k->high_level[7],
		  k->high_level[8], k->high_level[9]);

	sb.printf("\n\rAlign[%d]  Chosen Align[%d]  Practices[%d]\n\r",
		  GET_ALIGNMENT(k),
		  GET_CHOSEN_ALIGNMENT(k), k->spells_to_learn);

	sb.printf("Birth : [%ld]secs, Logon[%ld]secs, Played[%ld]secs\n\r", 
		  k->birth,
		  k->logon,
		  k->played);
      
	sb.printf("Age: %d Years,  %d Months,  %d Days,  %d Hours\n\r",
		  age(k).year, age(k).month, age(k).day, age(k).hours);
      
	sb.printf("Height [%d]cm  Weight [%d]pounds \n\r", 
		  GET_HEIGHT(k), GET_WEIGHT(k));
      
	sb.printf("Str:[%d]  Int:[%d]  Wis:[%d]  Dex:[%d]  Con:[%d]\n\r",
		  GET_STR(k),
		  GET_INT(k),
		  GET_WIS(k),
		  GET_DEX(k),
		  GET_CON(k) );
      
	sb.printf("Mana: %d/%d+%d  Hit: %d/%d+%d  Move: %d/%d+%d\n\r",
		  GET_MANA(k),mana_limit(k),mana_gain(k),
		  GET_HIT(k),hit_limit(k),hit_gain(k),
		  GET_MOVE(k),move_limit(k),move_gain(k) );
      
	sb.printf("AC:[%d/20]  Coins: [%ld]  Exp: [%ld]",
		  GET_AC(k),
		  GET_GOLD(k),
		  GET_EXP(k) );
	if(IS_PC(k))
	    sb.printf("  Bank: [%ld]", GET_BANK(k));

	sb.printf("\n\rHitroll:[%d]  Damroll:[%d]  Str:[%d/%d]\n\r",
		  k->hitroll + str_app[GET_STR(k)].tohit,
		  k->damroll + str_app[GET_STR(k)].todam,
		  str_app[GET_STR(k)].tohit,
		  str_app[GET_STR(k)].todam );
      
	sb.append("Default position: ");
	sprinttype((k->default_pos),position_types,buf);
	sb.append(buf);
	sb.append("  Position: ");
	sprinttype(GET_POS(k),position_types,buf);
	sb.append(buf);
	sb.append("  Fighting: ");
	if(!k->fighting)
	    sb.append("Nobody");
	else if(!(tch = FindChar(k->fighting)))
	    sb.append("Absent");
	else
	    sb.append(GET_NAME(tch));
	sb.append("\n\r");

	if (k->desc) {
	    sb.append("Connected: ");
	    sprinttype(k->desc->connected,connected_types,buf2);
	    sb.append(buf2);

	    sb.append("  From: ");
	    sb.append("Connected from: ");
	    if(k->desc->hostname)
		sb.append(ss_data(k->desc->hostname)); 
	    else
		sb.append("nowhere!!");
	    sb.append("\n\r");
	}
         
	sb.append("NPC flags: ");
	sprintbit(k->mob_act,action_bits,buf2);
	sb.append(buf2);

	sb.append("\n\rPC flags: ");
	sprintbit(k->flags,player_bits,buf2);
	sb.append(buf2);

	sb.printf("\n\rTimer [%d]\n\r", k->timer);
      
	if (IS_MOB(k)) 
	{
	    if(k->specials)
	    {
		for(SpecialProc* sp = k->specials ; sp ; sp = sp->next)
		{
		    sb.append("Special Proc: ");
		    sb.append(sp->name);
		    sb.append("\n\r");
		}
	    }
	    else
		sb.append("No Special Proc\n\r");
	}
      
	sb.append("Damage:  BHD: ");
	sb.printf("%dd%d", k->damnodice, k->damsizedice);

	{
	    struct obj_data* eq;
	    
	    if((eq = k->equipment[WEAR_ONHAND]) != NULL)
	    {
		sb.append("  Weapon: ");
		sb.printf("%ldd%ld ", eq->value[1], eq->value[2]);
	    }

	    if((eq = k->equipment[WEAR_OFFHAND]) &&
	       eq->type_flag == ITEM_WEAPON &&
	       k->skills && k->skills[SKILL_DUAL_WIELD].learned > 0)
	    {
		sb.append("  Offhand: ");
		sb.printf("%ldd%ld ", eq->value[1], eq->value[2]);
	    }
	}
	
        sb.printf("  SPD: %d\n\r", k->mult_att);
   
       	sb.printf("Carried weight: %d   Carried items: %d\n\r",
		  IS_CARRYING_W(k),
		  IS_CARRYING_N(k) );
      
	for(i=0,j=k->carrying;j;j=j->next_content,i++);
	sb.printf("Items in inventory: %d  ",i);

	for(i=0,i2=0;i<MAX_WEAR;i++)
	    if (k->equipment[i]) i2++;
	sb.printf("Items in equipment: %d\n\r", i2);
      
	sb.printf("Apply saving throws: [%d] [%d] [%d] [%d] [%d]\n\r",
		  k->apply_saving_throw[0],
		  k->apply_saving_throw[1],
		  k->apply_saving_throw[2],
		  k->apply_saving_throw[3],
		  k->apply_saving_throw[4]);
      
        if(IS_PC(k))
	    sb.printf("Thirst: %d, Hunger: %d, Drunk: %d\n\r",
		      k->conditions[THIRST],
		      k->conditions[FULL],
		      k->conditions[DRUNK]);

	sb.printf("Master is '%s'\n\r",
		  ((k->master) ? GET_NAME(k->master) : "NOBODY"));
	sb.append("Followers are:");
	for(fol=k->followers; fol; fol = fol->next)
	    if(CAN_SEE(k, fol->follower))
	    {
		sb.append("\n\r    ");
		sb.append(GET_NAME(fol->follower));
	    }
	
	/* immunities */
	sb.append("\n\r\n\rImmune to:"); 
	sprintbit(k->M_immune, immunity_names, buf);
	sb.append(buf);

	/* resistances */
	sb.append("\n\rResistant to:"); 
	sprintbit(k->immune, immunity_names, buf);
	sb.append(buf);

	/* Susceptible */
	sb.append("\n\rSusceptible to:"); 
	sprintbit(k->susc, immunity_names, buf);
	sb.append(buf);

	/*  race, action pointer */
	sb.append("\n\rRace: ");
	sb.append(GET_RACE_NAME(k));
      
	/* Showing the bitvector */
	sb.append("\n\rAffected by: ");
	sprintbit(k->affected_by,affected_bits,buf);
	sb.append(buf);
	sb.append("\n\r");
      
	/* Routine to show what spells a char is affected by */
	if (k->affected) {
	    sb.append(
	       "\n\rAffecting Spells/Skills:\n\r------------------------\n\r");
	    for(aff = k->affected; aff; aff = aff->next) {
		if (IS_SET(spell_by_number(aff->type)->targets, TAR_SKILL))
		    sb.printf("Skill : '%s'\n\r", spell_name(aff->type));
                else
                    sb.printf("Spell : '%s'\n\r", spell_name(aff->type));
		switch(aff->location)
		{
		case APPLY_NONE:
		    break;

		case APPLY_IMMUNE:
		case APPLY_SUSC:
		case APPLY_M_IMMUNE:
		    sprintbit(aff->modifier, immunity_names, buf2);
		    sb.printf("     %s to %s\n\r",
			      apply_types[(int) aff->location], buf2);
		    break;
		    
		default:
		    sb.printf("     Modifies %s by %ld points\n\r",
			      apply_types[(int) aff->location], aff->modifier);
		    break;
		}
		if(aff->bitvector)
		{
		    sb.append("     Bits Set: ");
		    sprintbit(aff->bitvector,affected_bits,buf);
		    sb.append(buf);
		    sb.append("\n\r");
		}
		if(aff->mana_cost)
		{
		    struct char_data* caster = FindChar(aff->caster);
		    sb.printf("     Mana: %d  Caster: %s\n\r",
			      aff->mana_cost,
			      caster ? GET_NAME(caster) : "disconnected...");
		}
		if(aff->duration)
		{
		    sb.printf("     Expires in %d hours\n\r", aff->duration);
		}
		sb.printf("     Save Bonus: %d\n\r", aff->save_bonus);
	    }
	}
    }
    else if ((j = get_obj_vis_world(ch, arg1, &count)) != 0)
    {
	virt = ObjVnum(j);
	sb.printf(
	    "Object name: [%s], R-number: [%ld], V-number: [%d] Item type: ",
	    OBJ_NAME(j), j->item_number, virt);
	sprinttype(GET_ITEM_TYPE(j),item_types,buf2);
	sb.append(buf2);
	sb.append("\n\r");
	sb.printf("Short description: %s\n\rLong description:\n\r%s\n\r",
		  (OBJ_SHORT(j) ? OBJ_SHORT(j) : "None"),
		  (OBJ_DESC(j) ? OBJ_DESC(j) : "None") );

	if(GET_TRUST(ch) >= TRUST_IMP)
	    sb.printf("Loader: %s\n\r", ss_data(j->loader));
	
	if(j->ex_description)
	{
	    sb.append("Extra description keyword(s):\n\r----------\n\r");
	    for (desc = j->ex_description; desc; desc = desc->next) {
		sb.append(ss_data(desc->keyword));
		sb.append("\n\r");
	    }
	    sb.append("----------\n\r");
	} else {
	    strcpy(buf,"Extra description keyword(s): None\n\r");
	    sb.append(buf);
	}
      
	sb.append("Can be worn on :");
	sprintbit(j->wear_flags,wear_bits,buf);
	sb.append(buf);
	sb.append("\n\r");
      
	sb.append("Extra flags: ");
	sprintbit(j->extra_flags,extra_bits,buf);
	sb.append(buf);

	sb.printf("\n\rLevel: %d  ", j->level);
	
	sb.append("Restrs: ");
	sprintbit(j->rest_flags, rest_bits, buf);
	sb.append(buf);
	sb.append("\n\r");
	
	sb.printf(
  "Weight: %ld, Value: %ld, Cost/day: %ld, Timer: %ld, CWeight: %ld\n\r",
                  j->weight,j->cost,
		  j->cost_per_day,  j->timer,
		  j->cont_weight);
      
	if(room_of_object(j) != NOWHERE)
	    sb.printf("In room: %d", room_of_object(j));
	else
	    sb.append("In room: NOWHERE");
	
	if(j->carried_by)
	    sb.printf("  Carried by: %s", GET_NAME(j->carried_by));

	else if(j->equipped_by)
	    sb.printf("  Equipped by: %s", GET_NAME(j->equipped_by));

	else if(j->in_obj)
	    sb.printf("  In object: %s", fname(OBJ_NAME(j->in_obj)));

	else
	    sb.append("  On floor");
	
	sb.append("\n\r");
	
	switch (j->type_flag) {
	case ITEM_LIGHT : 
	    sb.printf(
"Colour : [%ld]\n\rType : [%ld]\n\rHours : [%ld]\n\rIntensity: [%ld]\n\r",
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]);
	    break;
	case ITEM_SCROLL : 
	case ITEM_POTION : 
	    sb.printf("Level: %ld  Spells : %s, %s, %s",
		      j->value[0],
		      j->value[1] > 1
		      ? spell_name(j->value[1]) : "none",
		      j->value[2] > 1
		      ? spell_name(j->value[2]) : "none",
		      j->value[3] > 1
		      ? spell_name(j->value[3]) : "none");
	    break;
	case ITEM_WAND : 
	case ITEM_STAFF : 
	    sb.printf("Level: %ld\n\rSpell : %s\n\rCharges: %ld/%ld",
		      j->value[0],
		      spell_name(j->value[3]),
		      j->value[2],
		      j->value[1]);
	    break;
	case ITEM_WEAPON :
	    sb.printf("Damage: %ldD%ld\n\rType : %ld",
		      j->value[1],
		      j->value[2],
		      j->value[3]);
	    break;
	case ITEM_FIREWEAPON : 
	    sb.printf("Strength to draw: %ld\n\rMax range/Todam: %ld\n\rType: %ld",
		      j->value[0],
		      j->value[2],
		      j->value[3]);
	    break;
	case ITEM_MISSILE : 
	    sb.printf("Percentage chance of breaking: %ld\n\rDamage: %ldD%ld\n\rType: %ld",
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]);
	    break;
	case ITEM_ARMOR :
	    sb.printf("AC-apply : [%ld]\n\rFull Strength : [%ld]",
		      j->value[0],
		      j->value[1]);
	
	    break;
	case ITEM_TRAP :
	    sb.printf("effect flags: %ld, att type: %ld, damage level: %ld, charges: %ld", 
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]);
	    break;
	case ITEM_CONTAINER :
	    sb.printf("Max-contains : %ld\n\rLocktype : %ld\n\rKey: %ld\n\rCorpse : %s",
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]?"Yes":"No");
	    break;
	case ITEM_DRINKCON :
	    sprinttype(j->value[2],drinknames,buf2);
	    sb.printf(
       "Max-contains : %ld\n\rContains : %ld\n\rPoisoned : %ld\n\rLiquid: %s",
	 	      j->value[0],
		      j->value[1],
		      j->value[3],
		      buf2);
	    break;
	case ITEM_NOTE :
	    sb.printf("Tongue : %ld", j->value[0]);
	    break;
	case ITEM_KEY :
	    sb.printf("Keytype : %ld", j->value[0]);
	    break;
	case ITEM_FOOD :
	    sb.printf("Makes full : %ld\n\rPoisoned : %ld",
		      j->value[0],
		      j->value[3]);
	    break;
	case ITEM_INSTRUMENT:
	    sprinttype(j->value[0], instrument_types, buf2);
	    sb.printf("Type: %s", buf2);
	    break;
	default:
	    sb.printf("Values 0-3 : [%ld] [%ld] [%ld] [%ld]",
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]);
	    break;
	}
      
	if(j->specials)
	{
	    for(SpecialProc* sp = j->specials ; sp ; sp = sp->next)
	    {
		sb.append("\n\rSpecial Proc: ");
		sb.append(sp->name);
	    }
	    sb.append("\n\r");
	}
	else
	    sb.append("\n\rNo Special Proc\n\r");
      
        if(j->contains)
        {
	    sb.append("Contains :\n\r");
	    for(j2=j->contains;j2;j2 = j2->next_content) {
	        sb.append(fname(OBJ_NAME(j2)));
		sb.append("\n\r");
	    }
	}
	else
	    sb.append("Contains : Nothing\n\r");
      
	found = FALSE;
	for(at = j->affected, i=0 ; i<MAX_OBJ_AFFECT ; at++, i++) {
	    if((at->location != APPLY_NONE) && (at->modifier != 0)) {
		if (!found) {
		    sb.append("Can affect char:\n\r");
		    found = TRUE;
		}
	
		sprinttype(at->location,apply_types,buf2);
		switch(at->location)
		{
		case APPLY_SPELL:
		    {
			sprintbit(at->modifier, affected_bits, buf3);
			sb.printf("    Affects : %s By %s\n\r", buf2, buf3);
		    }
		    break;

		case APPLY_WEAPON_SPELL:
		case APPLY_EAT_SPELL:
		    {
			sb.printf("    Affects : %s By %s\n\r", buf2,
				  spell_name(at->modifier));
		    }
		    break;

		case APPLY_IMMUNE:
		case APPLY_M_IMMUNE:
		case APPLY_SUSC:
		    {
			sprintbit(at->modifier, immunity_names, buf3);
			sb.printf("    Affects : %s By %s\n\r", buf2, buf3);
		    }
		    break;

		default:
		    sb.printf("    Affects : %s By %ld\n\r", buf2,
			      at->modifier);
		}
	    }
	}
    }
    else
    {
	sb.append("No mobile or object by that name in the world\n\r");
    }
    sb.page_string(ch);
}


void do_viewfile(struct char_data *ch, char *argument, int cmd)
{
    char namefile[MAX_INPUT_LENGTH];
    char bigbuf[32000];

    only_argument(argument, namefile);
    if(!strcmp(namefile,"bug"))
      file_to_string(BUG_FILE,bigbuf, sizeof(bigbuf));
    else if(!strcmp(namefile,"idea"))
      file_to_string(IDEA_FILE,bigbuf, sizeof(bigbuf));
    else if(!strcmp(namefile,"typo"))
      file_to_string(TYPO_FILE,bigbuf, sizeof(bigbuf));
    else if(!strcmp(namefile,"motd")) {
      page_string(ch->desc,motd,0);
      return;
    }
    else {
      send_to_char("Usage:  viewfile [bug | typo | idea | motd].\n\r", ch);
      return;
    }

    page_string(ch->desc,bigbuf,1);
}


void do_set(struct char_data *ch, char *argument, int cmd)
{
    char field[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], parmstr[MAX_INPUT_LENGTH], buf2[MAX_INPUT_LENGTH], str[MAX_INPUT_LENGTH];
    struct char_data *mob;
    struct command_info* command;
    int parm, parm2, on;
    
    if (IS_NPC(ch))
	return;

    if (!*argument) {
	send_to_char("Usage: @set <field> <char> <value>\n\r", ch);
	return;
    }

    argument = one_argument(argument, field);
    argument = one_argument(argument, name);
    argument = one_argument(argument, parmstr);

    if (is_abbrev(field,"help")) {
	send_to_char(
"Use one of these fields:\n\r"
"  startlev, startgold, chaos, disaster, casino, align,\n\r"
"  c_align, class, exp, level, sex, race, hitpts, mhitpts, board,\n\r"
"  tohit, todam, armorclass, bank, gold, practice, age, str, int,\n\r"
"  wis, dex, con, peaceful, mana, mmana, thirst, hunger, drunk,\n\r"
"  home, delete, damnodice, damsizedice, move, mmove, help\n\r", ch);
	return;
    }

    if (is_abbrev(field,"chaos")) {
	CHAOS = atoi(name);
	if(CHAOS==1) {
	    send_to_char("Chaos Night variables set.  This will turn on auto-restore for deaths,\n\r", ch);
	    send_to_char("and in the future, it will undoubtedly do more.\n\r", ch);
	    log("Chaos variables turned on.");
	}
	if(CHAOS==0) {
	    send_to_char("Chaos Night variables inactivated.\n\r", ch);
	    log("Chaos variables turned off.");
	}
	return;
    }
    if (is_abbrev(field,"startlev")) {
	START_LEVEL=atoi(name);
	print_ch(ch, "The womb will now give experience up to level %d.\n\r", 
		 START_LEVEL);
	return;
    } 
    if (is_abbrev(field,"startgold")) {
	START_GOLD=atoi(name);
	print_ch(ch, "The womb will now give %d coins.\n\r", START_GOLD);
	return;
    } 
    if (is_abbrev(field,"disaster")) {
	DISASTER=atoi(name);
	if(DISASTER==1)
	    send_to_char("A natural disaster will occur at 11am game time.\n\r",ch);
	return;
    }
    if (is_abbrev(field,"casino")) {
	CASINO_BANK = atoi(name);
	send_to_char("Casino bank set.\n\r", ch);
	return;
    }
    /* I didn't want to make a serperate set casino gold command */

    if ((mob = get_char_vis(ch, name)) == NULL) {
	send_to_char("I don't see that person here\n\r",ch);
	return;
    }

    if (is_abbrev(field,"alignment")) {
	GET_ALIGNMENT(mob) = atoi(parmstr);
    } else if (is_abbrev(field,"c_alignment")) {
	parm = atoi(parmstr);
	if (parm > 350) {
	    parm = 1000;
	    send_to_char("You make them a minion of Goodness.\n\r", ch);
	}
	else if (parm < -350) {
	    parm = -1000;
	    send_to_char("You make them a minion of Evil.\n\r",ch);
	}
	else  { 
	    parm = 0;
	    send_to_char("You make them a minion of Neutrality.\n\r",ch);
	}
	mob->c_alignment = parm;
    } else if (is_abbrev(field,"class")) {
	mob->clss = atoi(parmstr);
    } else if (is_abbrev(field,"experience")) {
	GET_EXP(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "level")) {
	parm = atoi(parmstr);
	argument=one_argument(argument, parmstr);
	sscanf(parmstr,"%s", str);

	if(is_abbrev(str, "all"))
	    parm2 = -1;
	else if((parm2 = search_block(str, pc_class_types, FALSE)) < 0)
	{
	    send_to_char("Usage: @set level <char> <level> <class>\n\r", ch);
	    send_to_char("Where <class> is an abbreviation for a valid class, or the word all\n\r", ch);
	    return;
	}

	if (!IS_NPC(mob)) {
	    if (GET_TRUST(mob) > GET_TRUST(ch) && (ch != mob)) {
		send_to_char(GET_NAME(ch), mob);
		send_to_char(" just tried to change your level.\n\r",mob);
		return;
	    }
	} else {
	    GET_LEVEL(mob, parm2) = parm;
	    return;
	}

	if(parm2 == -1) {
	    for (parm2 = 0; parm2 <= MAX_LEVEL_IND; parm2++)
		GET_LEVEL(mob, parm2) = parm;
	} else	GET_LEVEL(mob, parm2) = parm;

	GET_MAX_LEVEL(mob) = GetMaxLevel(mob);
	update_speed(mob);
    } else if (is_abbrev(field, "sex")) {
	if (is_number(parmstr)) {
	    GET_SEX(mob) = atoi(parmstr);
	} else {
	    send_to_char("argument must be a number\n\r", ch);
	}
    } else if (is_abbrev(field, "race")) {
	if (is_number(parmstr)) {
	    parm = atoi(parmstr);
	    if(parm > MAX_RACE || parm < 0) {
		send_to_char("Look pal...lets not get Silly!\n\r",ch);
		parm = RACE_RODENT;
	    }
	    GET_RACE(mob) = parm;
	    mob->M_immune = 0;
	    mob->immune = 0;	/* Remove imm's etc. for the race */
	    mob->susc = 0;
	    SetRacialAttribs(mob);
	    send_to_char("Make sure you make your target rewear their eq to reset any affects from eq.\n\r",ch);
	} else {
	    send_to_char("argument must be a number\n\r", ch);
	}
    } else if (is_abbrev(field, "hitpts")) {
	GET_HIT(mob) = atoi(parmstr);
	update_pos(mob);
	update_regens(mob, updateHP);
    } else if (is_abbrev(field, "mhitpts")) {
	mob->max_hit = atoi(parmstr);
	update_pos(mob);
	update_regens(mob, updateHP);
    } else if (is_abbrev(field, "tohit")) {
	GET_HITROLL(mob)=atoi(parmstr);
    } else if (is_abbrev(field, "todam")) {
	GET_DAMROLL(mob)=atoi(parmstr);
    } else if (is_abbrev(field, "armorclass")) {
	GET_AC(mob)=atoi(parmstr);
    } else if (is_abbrev(field, "bank")) {
	GET_BANK(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "gold")) {
	GET_GOLD(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "prac")) {
	mob->spells_to_learn = atoi(parmstr);
    } else if (is_abbrev(field, "age")) {
	mob->birth -= SECS_PER_MUD_YEAR*atoi(parmstr);
    } else if (is_abbrev(field, "str")) {
	mob->abilities.str = atoi(parmstr);
    } else if (is_abbrev(field, "int")) {
	mob->abilities.intel = atoi(parmstr);
    } else if (is_abbrev(field, "wis")) {
	mob->abilities.wis = atoi(parmstr);
    } else if (is_abbrev(field, "dex")) {
	mob->abilities.dex = atoi(parmstr);
    } else if (is_abbrev(field, "con")) {
	mob->abilities.con = atoi(parmstr);
    } else if (is_abbrev(field, "peaceful")) {
	PeacefulFlag = atoi(parmstr);

    } else if (is_abbrev(field, "mana")) {
	mob->mana     = atoi(parmstr);
	update_regens(mob, updateMana);
    } else if (is_abbrev(field, "mmana")) {  
	mob->max_mana = atoi(parmstr);
	update_regens(mob, updateMana);
    } else if (is_abbrev(field, "move"))   {
	mob->move = atoi(parmstr);
	update_regens(mob, updateMove);
    } else if (is_abbrev(field, "mmove"))  {
	mob->max_move = atoi(parmstr);
	update_regens(mob, updateMove);
    } else if (is_abbrev(field, "thirst")) {
	mob->conditions[THIRST] = atoi(parmstr);
    } else if (is_abbrev(field, "hunger")) {
	mob->conditions[FULL] = atoi(parmstr);
    } else if (is_abbrev(field, "drunk")) {
	mob->conditions[DRUNK] = atoi(parmstr);
    } else if (is_abbrev(field, "home")) {
	GET_HOME(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "damnodice")) {
	parm = atoi(parmstr);
	if(parm > 0 && parm <=100)
	    mob->damnodice = parm;
	else
	    send_to_char("Your magic is not strong enough.\n\r",ch);
    } else if (is_abbrev(field, "damsizedice")) {
	parm = atoi(parmstr);
	if(parm > 0 && parm <=100)
	    mob->damsizedice = parm;
	else
	    send_to_char("Your magic is not strong enough.\n\r",ch);
    } else if (is_abbrev(field, "delete")) {
	if(IS_MOB(mob))
	    send_to_char("You can't do this to a mob!\n\r", ch);
	else {
	    sscanf(parmstr, "%s", buf2);
	    if (is_abbrev(buf2, "delete")) {
		if(IS_SET(mob->delete_flag, PROTECT)) {
		    send_to_char("This character is protected, you must remove the protect flag first.\n\r", ch);
		    return;
		} else if(IS_SET(mob->delete_flag, DELETE)) {
		    REMOVE_BIT(mob->delete_flag, DELETE);
		    send_to_char("Delete flag removed.\n\r", ch);
		} else {
		    SET_BIT(mob->delete_flag, DELETE);
		    send_to_char("Delete flag set.\n\r", ch);
		}
	    } else if (is_abbrev(buf2, "protect")) {
		if(IS_SET(mob->delete_flag, PROTECT)) {
		    REMOVE_BIT(mob->delete_flag, PROTECT);
		    send_to_char("Protect flag removed.\n\r", ch);
		} else {
		    SET_BIT(mob->delete_flag, PROTECT);
		    REMOVE_BIT(mob->delete_flag, DELETE);
		    send_to_char("Protect flag set.\n\r", ch);
		}
	    }
	    else if(is_abbrev(buf2, "housed"))
	    {
		if(IS_SET(mob->delete_flag, HOUSED))
		{
		    REMOVE_BIT(mob->delete_flag, HOUSED);
		    send_to_char("Housed flag removed.\n\r", ch);
		}
		else
		{
		    SET_BIT(mob->delete_flag, HOUSED);
		    REMOVE_BIT(mob->delete_flag, DELETE);
		    send_to_char("Housed flag set.\n\r", ch);
		}
	    } else {
		send_to_char("Usage @set delete <player> [delete | protect]\n\r", ch);
		send_to_char("  to toggle the delete or protect flags\n\r", ch);
	    }
	}

    } else if (is_abbrev(field, "godcmd")) {
	if ((GET_TRUST(ch) < MAX_TRUST) ||
	    !IS_SET(ch->god_cmds, GCMD_CMDSET) || IS_NPC(mob))
	    send_to_char("You can't do that!\n\r", ch);
	else
	{
	    long long bits = 0;

	    while (isspace(*argument)) argument++;
	    if (is_abbrev(parmstr, "all"))
		bits = ~GCMD_SET;
	    else if (is_abbrev(parmstr, "cmdset"))
		bits = GCMD_SET;
	    else if ((command = lookup_command(parmstr, 0)) == NULL)
	    {
		send_to_char("Never heard of that one\n\r", ch);
		return;
	    }
	    else if (!command->godcmd)
	    {
		send_to_char("That ain't no god cmd!\n\r", ch);
		return;
	    }
	    else
		bits = command->godcmd;

	    if(!str_cmp(argument, "on"))
		mob->god_cmds |= bits;
	    else
		mob->god_cmds &= ~bits;

	    if(mob == ch && GCMD_SET != bits)
		mob->god_cmds |= GCMD_SET;
	}
	
    } else {
	do_set(ch, "help", cmd);
	return;
    }
    if(!IS_NPC(mob))
	add_char_to_hero_list(mob);
}


void do_shutdow(struct char_data *ch, char *argument, int cmd)
{
	send_to_char("If you want to shut something down - say so!\n\r", ch);
}


void shutdown_func(event_t* theEvent, long now)
{
    char buf[100];
    int when, next_time;
    struct descriptor_data *d;

    sprintf(buf, "\n\r\aThe game will autoreboot in %d minute%s.\n\r\n\r",
	    shutdown_time, shutdown_time == 1 ? "" : "s");

    if (shutdown_time > 10)
    {
	next_time = shutdown_time - 10;
	shutdown_time = 10;
    }
    else if (shutdown_time > 5)
    {
	next_time = shutdown_time - 5;
	shutdown_time = 5;
    }
    else if (shutdown_time > 1)
    {
	next_time = shutdown_time - 1;
	shutdown_time = 1;
    }
    else if (shutdown_time > 0)
    {
	next_time = shutdown_time;
	shutdown_time = 0;
    }
    else if (shutdown_time == 0)
    {
	shutdown_time = -1;

	EACH_DESCRIPTOR(d_iter, d)
	{
	    if (!d->connected && d->character)
	    {
		send_to_char("The demi-lich has forced you to 'wake'.\n\r",
			     d->character);
		do_wake(d->character, "", 46);
		send_to_char("The tangle tree has forced you to 'stand'.\n\r",
			     d->character);
		do_stand(d->character, "", 42);
		send_to_char("The avatar of Lue Chi Woe has forced you to 'return'.\n\r",
			     d->character);
		do_return(d->character, "", 204);
		send_to_char("The Purple Spotted Snorklewacker has forced you to 'save'.\n\r",
			     d->character);
		do_save(d->character, "", 69);
	    }
	}
	END_ITER(d_iter);

	send_to_all_regardless("\n\rThe world explodes, scattering bits of humanity across the universe.\n\r\n\r");
	shutdown_event = event_queue_pulse(theEvent, pulse + 1, shutdown_func,
					   "auto shutdown");
	return;
    }
    else
    {
	goaway = -1;
	return;
    }

    send_to_all_regardless(buf);
    when = pulse + 60 * next_time * PULSE_PER_REAL_SEC;
    shutdown_event = event_queue_pulse(theEvent, when, shutdown_func,
				      "auto shutdown");

    return;
}


void do_shutdown(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH], arg[MAX_INPUT_LENGTH];
    int tm;

    if (IS_NPC(ch))
	return;

    argument = one_argument(argument, arg);

    if (!*arg || !str_cmp(arg, "shutdown"))
    {
	print_log("Shutdown by %s.", GET_REAL_NAME(ch) );
	sprintf(buf, "%s reaches down and smashes the world flat!\n\r",
		GET_NAME(ch));
	send_to_all_regardless(buf);
	goaway = 1;
    }
    else if (!str_cmp(arg, "reboot"))
    {
	print_log("Reboot by %s.", GET_REAL_NAME(ch));
	sprintf(buf, "%s grabs the edge of the world and shakes it like a carpet!\n\r", GET_NAME(ch));
	send_to_all_regardless(buf);
	goaway = -1;
    }
    else if (!str_cmp(arg, "timed"))
    {
	one_argument(argument, arg);

	if (!*arg)
	{
	    if (!shutdown_event)
		send_to_char("No shutdown is scheduled.\n\r", ch);
	    else
	    {
		tm = shutdown_event->when - pulse;
		print_ch(ch, "Shutdown will occur in %.1f minutes.\n\r",
			 (float) tm / (60 * PULSE_PER_REAL_SEC) +
			 (float) shutdown_time);
	    }
	}
	else if ((tm = atoi(arg)) > 0)
	{
	    if (shutdown_event)
	    {
		send_to_char(
	  "There is already a shutdown scheduled.  Use \"shutdown cancel\"\n\r"
	  "before rescheduling.\n\r", ch);
		return;
	    }

	    shutdown_time = tm;

	    send_to_char("Okay.\n\r", ch);
	    sprintf(buf, "Automatic shutdown started by %s for %d minutes.",
		    GET_NAME(ch), tm);
	    slog(buf);
	    WriteToImmort(buf, GET_INVIS_LEV(ch));

	    shutdown_func(NULL, pulse);
	}
	else
	    send_to_char(
		"If you want to shutdown now, just use \"shutdown\".\n\r", ch);
    }

    else if (!str_cmp(arg, "cancel"))
    {
	if (!shutdown_event)
	    send_to_char("No shutdown had been scheduled.\n\r", ch);
	else
	{
	    event_cancel(shutdown_event, 1);
	    shutdown_event = NULL;

	    send_to_char("Okay.\n\r", ch);
	    send_to_all("Automatic shutdown has been canceled.\n\r");
	    sprintf(buf, "Shutdown canceled by %s.", GET_NAME(ch));
	    slog(buf);
	    WriteToImmort(buf, GET_INVIS_LEV(ch));
	}
    }

    else
	send_to_char("Go shut down someone your own size.\n\r", ch);
}


void do_snoop(struct char_data *ch, char *argument, int cmd)
{
  char arg[MAX_STRING_LENGTH];
  struct char_data *victim;
  
  if (!ch->desc)
    return;
  
  if (IS_NPC(ch))
    return;
  
  only_argument(argument, arg);
  
  if(!*arg)
  {
      if(ch->desc && ch->desc->snoop.snooping)
      {
	  print_ch(ch, "You are snooping: %s\n\r",
		   GET_NAME(ch->desc->snoop.snooping));
      }
      else
	  send_to_char("You aren't nosy right now\n\r", ch);
      return;
  }
  
  if(!(victim=get_char_vis(ch, arg)) || (!CAN_SEE(ch,victim)))	{
    send_to_char("No such person around.\n\r",ch);
    return;
  }
  
  if(!victim->desc)	{
    send_to_char("There's no link.. nothing to snoop.\n\r",ch);
    return;
  }
  if(victim == ch)	{
    send_to_char("Ok, you just snoop yourself.\n\r",ch);
    if(ch->desc->snoop.snooping) {
      if (ch->desc->snoop.snooping->desc)
	ch->desc->snoop.snooping->desc->snoop.snoop_by = 0;
      else {
	print_log("caught %s snooping %s who didn't have a descriptor!",
		  GET_REAL_NAME(ch), GET_NAME(ch->desc->snoop.snooping));
      }
      ch->desc->snoop.snooping = 0;
    }
    return;
  }
  
  if(victim->desc->snoop.snoop_by) {
    send_to_char("Busy already. \n\r",ch);
    return;
  }

  if (GET_TRUST(victim)>=GET_TRUST(ch))	{
    send_to_char("You failed.\n\r",ch);
    return;
  }
  
  send_to_char("Ok. \n\r",ch);
  
  if(ch->desc->snoop.snooping)
    if (ch->desc->snoop.snooping->desc)
      ch->desc->snoop.snooping->desc->snoop.snoop_by = 0;
  
  ch->desc->snoop.snooping = victim;
  victim->desc->snoop.snoop_by = ch;
  return;
}



void do_switch(struct char_data *ch, char *argument, int cmd)
{
    char arg[MAX_INPUT_LENGTH];
    struct char_data *victim;
 
    if(!ch->desc)
	return;
  
    if (IS_NPC(ch))
	return;
  
    only_argument(argument, arg);
  
    if (!*arg)	
	send_to_char("Switch with who?\n\r", ch);
    else if (!(victim = get_char_vis(ch, arg)))
	send_to_char("They aren't here.\n\r", ch);
    else if (ch == victim)   
	send_to_char("He he he... We are jolly funny today, eh?\n\r", ch);
    else if (!ch->desc ||
	    ch->desc->snoop.snoop_by ||
	    ch->desc->snoop.snooping ||
	    (GET_TRUST(victim) > GET_TRUST(ch)))
    	 /* Mixing snoop & switch is bad for your health. */ 
	send_to_char("Switch has been temporarily disabled.\n\r", ch);
    else if(victim->desc || (!IS_NPC(victim)))       
	send_to_char(
		     "You can't do that, the body is already in use!\n\r",ch);
    else
    {
	send_to_char("Ok.\n\r", ch);
	push_character(ch, victim);
    }
}

void trans_fights(struct char_data *old, struct char_data *to)
{
    struct char_data*	tmp;

    if (!old->attackers && !old->fighting)
	return;

    if (old->fighting)
    {
	tmp = FindChar(old->fighting);
	stop_fighting(old);
	set_fighting(to, tmp);
    }
}

void do_return(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *per;

  if (!ch->desc)
    return;

  if (!(per = pop_character(ch))) {
    send_to_char("Arglebargle, glop-glyf!?!\n\r", ch);
    return;
  }

  if (cmd>=0) {
      if(MobHasProc(per, liquid_proc))
      send_to_char("You solidify and return to your original form.\n\r", per);
    else if(MobHasProc(per, cocoon_proc))
      send_to_char("You come out of your regenerative cocoon.\n\r", per);
    else
      send_to_char("You return to your original form.\n\r", per);
  }

  if (IS_SET(ch->mob_act, ACT_POLYSELF)) {

    if (affected_by_spell (ch, SKILL_SHIFT))
      affect_from_char (ch, SKILL_SHIFT);

    char_from_room(per);
    char_to_room(per, ch->in_room);

    per->flags = ch->flags;

    SwitchStuff(ch, per);

    if (cmd>=0) {
	if(MobHasProc(per, liquid_proc))
        act("$n begins to stir and solidify, reforming as $N.",TRUE,ch,0,per,TO_ROOM);
      else if(MobHasProc(per, cocoon_proc))
        act("$n liquifies and shifts, reforming as $N.",TRUE,ch,0,per,TO_ROOM);
      else
        act("$n turns liquid, and reforms as $N",TRUE,ch,0,per,TO_ROOM);
    }

    trans_fights(ch, per);

    extract_char(ch);
    do_save(per, "", 0);
  }

  WAIT_STATE(per, 18);
}


void do_force(struct char_data *ch, char *argument, int cmd)
{
    struct descriptor_data *i;
    struct char_data *vict;
    char name[MAX_INPUT_LENGTH], to_force[MAX_INPUT_LENGTH],buf[MAX_INPUT_LENGTH + 100]; 
  
    if (IS_NPC(ch) && (cmd != 0))
	return;
  
    half_chop(argument, name, to_force);
  
    if (!*name || !*to_force)
	send_to_char("Who do you wish to force to do what?\n\r", ch);
    else if (*(to_force) == '!') 
	send_to_char("You can't force someone to do that!\n\r", ch);
    else if (str_cmp("all", name))
    {
	if (!(vict = get_char_vis(ch, name)) ||
	    (!IS_NPC(vict) && (!CAN_SEE(ch,vict)))) 
	    send_to_char("No-one by that name here..\n\r", ch);
	else
	{
	    if ((GET_TRUST(ch) <= GET_TRUST(vict)))
		send_to_char("Oh no you don't!!\n\r", ch);
	    else
	    {
		sprintf(buf, "$n has forced you to '%s'.", to_force);
		act(buf, FALSE, ch, 0, vict, TO_VICT);
		send_to_char("Ok.\n\r", ch);
		command_interpreter(vict, to_force, 1);
	    }
	}
    }
    else			/* force all */
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->character != ch && i->connected == CON_PLAYING) 
	    {
		vict = i->character;
		if ((GET_TRUST(ch) > GET_TRUST(vict)))
		{
		    sprintf(buf, "$n has forced you to '%s'.", to_force);
		    act(buf, FALSE, ch, 0, vict, TO_VICT);
		    command_interpreter(vict, to_force, 1);
		}
	    }
	}
	END_ITER(d_iter);
	send_to_char("Ok.\n\r", ch);
    }
}



void do_expset(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH], parmstr[MAX_INPUT_LENGTH];
    struct char_data *mob;
    int parm;

    argument = one_argument(argument, name);
    argument = one_argument(argument, parmstr);
    
    parm = atoi(parmstr);

    if (!name[0] || !parmstr[0] || !strcmp(name,"help"))
    {
	send_to_char(" exp player value  adds on to players experience the amount of value.\n\r",ch);
	send_to_char(" exp amount will give you the current max.\n\r",ch);
	send_to_char(" exp auth will allow you to change the current max.\n\r", ch);
	return;
    }
    else if ((!strcmp(name,"auth")) && (GET_TRUST(ch) >= TRUST_LORD))
    {
	MAX_EXP_REIMB = parm;
	print_ch(ch,"Max exp reimb set to %d. \n\r",MAX_EXP_REIMB);
	return;
    }
    else if (!strcmp(name,"amount"))
    {
	print_ch(ch,"Max exp reimb is %d. \n\r",MAX_EXP_REIMB);
	return;
    }
    
    if (((mob = get_char_vis(ch, name)) == NULL) || (!CAN_SEE(ch,mob))){
	send_to_char("That player is not around \n\r",ch);
	return;
    }
    
    if (!IS_PC(mob)) {
	send_to_char("Only players need to be reimbursed \n\r",ch);
	return;
    }

    if (parm > MAX_EXP_REIMB) {
	send_to_char("Value is too high. \n\r",ch);
	return;
    }  

    if ((GET_EXP(mob) += parm) >= 150000000) {
	send_to_char("That character doesn't need reimbursing! \n\r",ch);
	GET_EXP(mob) -= parm;
    }
    else send_to_char("Done \n\r",ch);

    if (GET_EXP(mob)<0) GET_EXP(mob)=0;
}


void do_csocket(struct char_data *ch, char *argument, int cmd)
{
    int i;
    struct descriptor_data *d;

    i = 0;
    if(!scan_number(argument, &i)) 
	send_to_char("You must supply a number that's in the users list.\n\r",
		     ch);
    else if (i <= 0) 
	send_to_char("Number must be greater than 0.\n\r", ch);
    else
    {
	EACH_DESCRIPTOR(d_iter, d)
	{
	    if (d->descriptor == i)
		break;
	}
	END_ITER(d_iter);

	if(!d)
	    send_to_char("Sorry, I couldn't find that socket.\n\r", ch);
	else if(d->character &&
		GET_TRUST(ch) < GET_TRUST(d->character))
	    send_to_char("No, that's violent.\n\r", ch);
	else
	{
	    print_log("CSOCKET - a socket was closed by %s.", GET_NAME(ch));
	    close_socket(d);
	}
    }
}


void do_freeze(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *mob;
    char name[MAX_INPUT_LENGTH],*arg2;

    arg2 = one_argument(argument, name);
    if (!(mob=get_char_vis(ch,name)))
	send_to_char("You can't seem to find anyone by that name!\n\r",ch);
    else if (GET_TRUST(mob)>=GET_TRUST(ch))
	send_to_char("I don't think so!\n\r",ch);
    else if(mob->freeze) 
    {
	send_to_char("Unfrozen.\n\r",ch);
	mob->freeze=0;
    }
    else
    {
	mob->freeze=1;
	send_to_char("Frozen. (freeze again to unfreeze)\n\r",ch);
    }
}


void do_zreset(struct char_data *ch, char *argument, int cmd)
{
  int z, i;

  z = atoi(argument);
  
  if (z == -1)
    for (i = 0; i <= top_of_zone_table; i++)
      reset_zone(i, 0);
  else if (z >= 0 && z < top_of_zone_table)
    reset_zone(z, 0);
  else {
    send_to_char("That's not a real zone.\n\r", ch);
    return;
  }
  send_to_char("The zone is now loaded and reset.\n\r", ch);
}


void do_make(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *mob;
    struct obj_data *obj;
    char type[MAX_INPUT_LENGTH], num[MAX_INPUT_LENGTH], fname[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
    int number;
  
    if (IS_NPC(ch))
	return;
  
    argument = one_argument(argument, type);
  
    only_argument(argument, num);
    if (isdigit(*num))
	number = atoi(num);
    else
	number = -1;
  
    if (is_abbrev(type, "mobile"))	{
	if (number<0) {
	    for (number = 0; number<=top_of_mobt; number++)
		if (mob_index[number].name && 
		    isname(num, ss_data(mob_index[number].name)))
		    break;
	    if (number>top_of_mobt)
		number = -1;
	} else {
	    number = real_mobile(number);
	}
	if ( number<0 || number>top_of_mobt) {
	    send_to_char("There is no such monster.\n\r", ch);
	    return;
	}
	if(!(mob = make_mobile(number, REAL)))
	{
	    send_to_char("Internal Errors Occured\n\r", ch);
	    return;
	}
	char_to_room(mob, ch->in_room);
    
	act("$n has summoned $N from the ether!", FALSE, ch, 0, mob, TO_ROOM);
	act("You load $N.", FALSE, ch, 0, mob, TO_CHAR);
    
    } else if (is_abbrev(type, "object"))	{
	if (number<0) {
	    for (number = 0; number<=top_of_objt; number++)
		if (obj_index[number].name &&
		    isname(num, ss_data(obj_index[number].name)))
		    break;
	    if (number>top_of_objt)
		number = -1;
	} else {
	    number = real_object(number);
	}
	if ( number<0 || number>top_of_objt) {
	    send_to_char("There is no such object.\n\r", ch);
	    return;
	}

	switch(virt_object(number)) {
	    /* IMP BOARD */
	case 3095:

	    /* SILVER LONG SWORDS */
	case 24000: case 24001: case 24002: case 24003: case 24004:
	case 24005: case 24006: case 24007: case 24008: case 24009:
	case 24010:
	case 29000:

	    if (GET_TRUST(ch)< TRUST_LORD)
	    {
		send_to_char("*cackle*  Your not an IMP!\n\r", ch);
		return;
	    }
	    break;

	    /* DWB PERSONAL ITEMS */
	case 32000:
	    if(GET_TRUST(ch) < MAX_TRUST)
	    {
		send_to_char("Better luck next time!\n\r", ch);
		return;
	    }
	}
	if(((obj_index[number].number>=obj_index[number].limit)
	    || (obj_index[number].limit < 0))
	   && (GET_TRUST(ch) < TRUST_GOD))
	{
	    send_to_char("It takes REAL power to make non-loading items\n\r",
			 ch);
	    return;
	}
	
	if(!(obj = make_object(number, REAL)))
	{
	    send_to_char("Internal Errors Occured.\n\r", ch);
	    return;
	}

	obj_to_char(obj, ch);
	act("$n grabs $p from nothingness!", FALSE, ch, obj, 0, TO_ROOM);
	act("You now have $p.", FALSE, ch, obj, 0, TO_CHAR);
    } else if (is_abbrev(type, "room")) {
	int	start, end;
    
	if (GET_TRUST(ch) < TRUST_CREATOR)
	    return;
    
	switch (sscanf(num, "%d %d %s", &start, &end, fname)) {
	case 3:			/* 2 numbers and a filename */
	    RoomLoad(ch, start, end, fname);
	    break;
	case 2:			/* we got both numbers */
	    RoomLoad(ch, start, end, GET_NAME(ch));
	    break;
	case 1:			/* we only got one, load it */
	    RoomLoad(ch, start, start, GET_NAME(ch));
	    break;
	default:
	    send_to_char("Load? Fine!  Load we must, But what?\n\r", ch);
	    break;
	}
    } else if (is_abbrev(type, "file")) {
	if (GET_TRUST(ch) < TRUST_LORD) {
	    send_to_char("Sorry, you cannot do this.\n\r", ch);
	    return;
	}

	if(!*num) {
	    print_ch(ch, "Usage: load file <filename>\n\r"
		     "  where <filename> is one of these: actions, motd, help, "
		     "helptable, info,\n\r  credits, message, news, policy, "
		     "greeting, or poses\n\r");
	    return;
	}

	if(is_abbrev(num, "actions") || is_abbrev(num, "socials")) {
	    boot_social_messages();
	    send_to_char("Actions/Socials re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "motd")) {
	    file_to_string(MOTD_FILE, motd, sizeof(motd));
	    motd_time = file_mtime(MOTD_FILE);
	    send_to_char("MOTD re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "help")) {
	    file_to_string(HELP_PAGE_FILE, help, sizeof(help));
	    send_to_char("Help re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "helptable")) {
	    delete_help_index();
	    build_help_index();
	    send_to_char("Help Table Reloaded\n\r", ch);
	} else if(is_abbrev(num, "credits")) {
	    file_to_string(CREDITS_FILE, credits, sizeof(credits));
	    send_to_char("Credits re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "info")) {
	    file_to_string(INFO_FILE, info, sizeof(info));
	    send_to_char("Info re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "message")) {
	    load_messages();
	    send_to_char("Messages re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "news")) {
	    file_to_string(NEWS_FILE, news, sizeof(news));
	    send_to_char("News re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "policy")) {
	    file_to_string(POLICY_FILE, policy, sizeof(policy));
	    send_to_char("Policy re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "poses")) {
	    boot_pose_messages();
	    send_to_char("Poses re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "greeting")) {
	    file_to_string(GREETING, greeting, sizeof(greeting));
            send_to_char("Greeting re-loaded.\n\r", ch);
	} else
	    send_to_char("I don't recognize that name.\n\r", ch);
    }
    else if(is_abbrev(type, "player"))
    {
	struct char_data* victim;
	
	if(GET_TRUST(ch) < TRUST_IMP)
	{
	    send_to_char("You want a player loaded, go log him in...\n\r", ch);
	    return;
	}

	if(!*num)
	{
	  send_to_char("Load who?\n\r", ch);
	  return;
	}
	
	if((victim = find_player_in_world(num)) != 0)
	{
	    send_to_char("That would be bad.  They're already playing.\n\r",
			 ch);
	    send_to_char("You feel a cold chill up your spine.\n\r", victim);
	    return;
	}

	if(!(victim = LoadChar(0, num, READ_ALL)))
	{
	    send_to_char("No player by that name.\n\r", ch);
	    return;
	}

	char_to_world(victim);
	
	char_to_room(victim, ch->in_room);

	victim->tick = plr_tick_count++;
	if(plr_tick_count >= PLR_TICK_WRAP)
	    plr_tick_count = 0;

	act("You wave your hands and out of the smoke steps $N!",
	    TRUE, ch, 0, victim, TO_CHAR);
	act("$n waves $s hands and out of the smoke steps $N!",
	    TRUE, ch, 0, victim, TO_ROOM);
    } else {
        strcpy(buf, "Usage: load (object|mobile) (number|name)\n\r"
                        "       load room start [end [filename]]\n\r");
        if(GET_TRUST(ch) > TRUST_GRGOD)
                strcat(buf, "       load file <filename>\n\r");
        if(GET_TRUST(ch) > TRUST_LORD)
                strcat(buf, "       load player <player_name>\n\r");
        send_to_char(buf, ch);
    }
}



static void purge_one_room(int rnum, struct room_data *rp, int *range)
{
  struct char_data	*ch;
  struct obj_data	*obj;

  if (rnum==0 ||		/* purge the void?  I think not */
      rnum < range[0] || rnum > range[1])
    return;

  while (rp->people) {
    ch = rp->people;
    send_to_char("A god strikes the heavens making the ground around you erupt into a", ch);
    send_to_char("fluid fountain boiling into the ether.  All that's left is the Void.", ch);
    char_from_room(ch);
    char_to_room(ch, ROOM_NULL);	/* send character to the void */
    do_look(ch, "", 15);
    act("$n tumbles into the Void.", TRUE, ch, 0, 0, TO_ROOM);
  }

  while (rp->contents) {
    obj = rp->contents;
    obj_from_room(obj);
    obj_to_room(obj, ROOM_NULL);	/* send item to the void */
  }

  completely_cleanout_room(rp); /* clear out the pointers */
  room_remove(rnum);
}

void purge_char(struct char_data* vict);

/* clean a room of all mobiles and objects */
void do_purge(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *vict = NULL, *next_v;
    struct obj_data *obj, *next_o;
    char name[MAX_INPUT_LENGTH];
  
    if (IS_NPC(ch))
	return;
  
    only_argument(argument, name);

    /* argument supplied. destroy single object or char */
    if (*name && str_cmp(name, "all"))
    {
	if ((vict = get_char_room_vis(ch, name)) != 0)
	{
	    if (!IS_NPC(vict) && (!CAN_SEE(ch,vict)))  
	    {
		send_to_char("I don't see that here.\n\r", ch);
		return;
	    }
	    if (IS_PC(vict) && (GET_TRUST(ch)<GET_TRUST(vict)))
	    {
		send_to_char("I'm sorry, Dave.  I can't let you do that.\n\r", ch);
		return;
	    }

	    if (cmd==349)
	    {	/* chomp */
		act("$n chomps you!",FALSE,ch,0,vict,TO_VICT);
		act("$n chomps $N whole!",
		    FALSE,ch,0,vict,TO_NOTVICT);
	    }
	    else
	    {
		act("$n disintegrates you! Ahhhh your molecules are ripping apart!",
		    FALSE, ch, 0, vict, TO_VICT);	
		act("$n disintegrates $N.", FALSE, ch, 0, vict, TO_NOTVICT);
	    }
	    purge_char(vict);
	}
	else if((obj = get_obj_in_list_vis(ch, name,
					   real_roomp(ch->in_room)->contents)) != 0)
	{
	    if(!cmd==349)
		act("$n destroys $p.", FALSE, ch, obj, 0, TO_ROOM);
	    else
		act("$n chomps $p.  BURP!", FALSE, ch, obj, 0, TO_ROOM);
	    extract_obj(obj);
	}
	else	
	{
	    argument = one_argument(argument, name);
	    if (0==str_cmp("room", name)) 
	    {
		int	range[2];
		if (GET_TRUST(ch)<TRUST_IMP) 
		{
		    send_to_char("I'm sorry, Dave.  I can't let you do that.\n\r", ch);
		    return;
		}
		argument = one_argument(argument,name);
		if (!isdigit(*name)) 
		{
		    send_to_char("purge room start [end]\n\r",ch);
		    return;
		}
		range[0] = atoi(name);
		argument = one_argument(argument,name);
		if (isdigit(*name))
		    range[1] = atoi(name);
		else
		    range[1] = range[0];
	  
		if (range[0]==0 || range[1]==0) 
		{
		    send_to_char("usage: purge room start [end]\n\r", ch);
		    return;
		}
		room_iterate((room_iterate_func) purge_one_room, range);
	    } 
	    else 
	    {
		send_to_char("I don't see that here.\n\r", ch);
		return;
	    }
	}

	if(ch != vict)
	    send_to_char("Ok.\n\r", ch);
    } 
    else			/* no argument. clean out the room */
    {
	int all = !str_cmp(name, "all");
	
	if (GET_TRUST(ch) < TRUST_DEMIGOD)
	    return;

	if (IS_NPC(ch))	
	{
	    send_to_char("You would only kill yourself..\n\r", ch);
	    return;
	}
      
	if(cmd!=349)
	    act("Thousands of tiny scrubbing bubbles fill the room!\n\r", 
		FALSE, ch, 0, 0, TO_ROOM);
	else
	    act("$n purges the room.\n\r",
		FALSE, ch, 0, 0, TO_ROOM);

	for (vict = real_roomp(ch->in_room)->people; vict; vict = next_v) 
	{
	    next_v = vict->next_in_room;
	    if(!IS_PC(vict))
		purge_char(vict);
	}
      
	for (obj = real_roomp(ch->in_room)->contents; obj; obj = next_o) 
	{
	    next_o = obj->next_content;
	    if(!IS_OBJ_STAT(obj, ITEM_NOPURGE) || all)
		extract_obj(obj);
	}

	send_to_room("The world is cleaner.\n\r", ch->in_room);
    }
}

void purge_char(struct char_data* vict)
{
    BEGIN_ACTOR(vict)
    {
	if(vict->orig)
	    do_return(vict, "", 0);
    
	extract_char(vict);
    }
    END_ACTOR;
}

/* Give pointers to the five abilities */
struct class_info
{
    uword			clss;
    struct char_ability_data	prio; // stat rankings
}
class_info[] = 
{				// str int wis dex con
    {	CLASS_MAGIC_USER,	{   5,	1,  3,  2,  4	}},
    {	CLASS_CLERIC,		{   2,	4,  1,  5,  3	}},
    {	CLASS_THIEF,		{   4,	2,  5,  1,  3	}},
    {	CLASS_WARRIOR,		{   1,	5,  4,  3,  2	}},

    {	CLASS_PALADIN,		{   1,	5,  3,  4,  2	}},
    {	CLASS_RANGER,		{   2,	3,  5,  4,  1	}},
    {	CLASS_PSI,		{   4,	1,  2,  3,  5	}},
    {	CLASS_DRUID,		{   4,	2,  1,  5,  3	}},
    {	CLASS_SHIFTER,		{   2,	5,  4,  3,  1	}},

    {	CLASS_BARD,		{   4,	2,  5,  1,  3	}},

    {	0,			{   1,	2,  3,  4,  5	}}
};

void roll_abilities(struct char_data *ch)
{
    int			i, j;
    ubyte		rolls[5];
    const struct class_info*	ci;
    const struct race_info*	ri;
    
    for(i = 0 ; i < 5 ; ++i)
	rolls[i] = 6 + roll_drop(3, 6, 1);

    for(i = 0 ; i < 4 ; ++i)
	for(j = i ; j < 5 ; ++j)
	    if(rolls[i] < rolls[j])
	    {			// fast no temp swap
		rolls[i] ^= rolls[j];
		rolls[j] ^= rolls[i];
		rolls[i] ^= rolls[j];
	    }
   
    for(ci = class_info ; ci->clss && ci->clss != ch->clss ; ci++)
	;
    
    ch->abilities.str = rolls[ci->prio.str - 1];
    ch->abilities.con = rolls[ci->prio.con - 1];
    ch->abilities.wis = rolls[ci->prio.wis - 1];
    ch->abilities.dex = rolls[ci->prio.dex - 1];
    ch->abilities.intel = rolls[ci->prio.intel - 1];
    
    ri = &race_info[GET_RACE(ch)];
    
    ch->abilities.str += ri->stat_adjust.str;
    ch->abilities.con += ri->stat_adjust.con;
    ch->abilities.wis += ri->stat_adjust.wis;
    ch->abilities.dex += ri->stat_adjust.dex;
    ch->abilities.intel += ri->stat_adjust.intel;

    ch->abilities.str = GET_STR(ch);
    ch->abilities.con = GET_CON(ch);
    ch->abilities.wis = GET_WIS(ch);
    ch->abilities.dex = GET_DEX(ch);
    ch->abilities.intel = GET_INT(ch);
}

#define MAX_CLASS_OBJ		4

void equip_newbie(struct char_data* ch)
{
    int start_objs[] = { NEWBIE_BREAD, NEWBIE_BREAD,
			 NEWBIE_CUP, NEWBIE_CUP,
			 NEWBIE_HELM, NEWBIE_LANTERN, 
			 PANGAEA_MAP,
			 NEWBIE_FAQ,
			 0 };
    int class_objs[MAX_LEVEL_IND + 1][MAX_CLASS_OBJ] = {
	{ NEWBIE_DAGGER, 0 },					// mage
	{ NEWBIE_HAMMER, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// cleric
	{ NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// warrior
	{ NEWBIE_DAGGER, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// thief
	{ NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// paladin
	{ NEWBIE_CLUB, NEWBIE_JACKET, 0 },			// druid
	{ NEWBIE_DAGGER, 0 },					// psi
	{ NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// ranger
	{ NEWBIE_S_SWORD, 0 },					// shifter
	{ NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 }	// bard
    };
    int*		ptr;
    struct obj_data*	obj;
    
    for(ptr = start_objs ; *ptr ; ptr++)
    {
	if((obj = make_object(*ptr, VIRTUAL)) != NULL)
	    obj_to_char(obj, ch);
    }
    
    for(ptr = class_objs[ClassIndex(ch->clss)] ; *ptr ; ptr++)
    {
	if((obj = make_object(*ptr, VIRTUAL)) != NULL)
	    obj_to_char(obj, ch);
    }
}
    
void do_start(struct char_data *ch)
{
    int i;
    const struct size_info *si;
    
    send_to_char("Welcome to the MUD.  Enjoy the game...\n\r",ch);
    
    ch->birth = time(0);
    ch->played = 0;
    ch->logon = time(0);
    
    if(player_count++ < 1)
    {
	for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
	    GET_LEVEL(ch,i) = 1;
	ch->trust = MAX_TRUST;
	ch->god_cmds = ~0;
    }
    else
	StartLevels(ch);
    
    ch->max_level = GetMaxLevel(ch);
    
    set_title(ch);
    
    GET_EXP(ch) = 0;
    
    roll_abilities(ch);
    
    ch->hometown = ROOM_RECALL;
    
    for (i = 0; i < MAX_TONGUE; i++)
	ch->talks[i] = 0;
    
    /* make favors for sex */
    si = &race_info[GET_RACE(ch)].size_info[GET_SEX(ch)];
    
    ch->weight = number(si->min_wt, si->max_wt);
    ch->height = number(si->min_ht, si->max_ht);
    
    ch->max_hit  = 10; /* These are BASE numbers   */
    ch->max_mana = 0;
    ch->max_move = GET_CON(ch) + number(1,20) - 9;
    
    ch->armor = 200;
    
    if (!ch->skills)
	SpaceForSkills(ch);
    
    for (i = 0; i <= MAX_SKILLS - 1; i++)	{
	if (GET_TRUST(ch) < TRUST_IMP) {
	    ch->skills[i].learned = 0;
	    ch->skills[i].recognize = FALSE;
	} else {
	    ch->skills[i].learned = 100;
	    ch->skills[i].recognize = FALSE;
	}
    }
    
    SetRacialAttribs(ch);
    ch->affected_by = 0;
    ch->spells_to_learn = 2;
    
    ch->flags = PLR_ECHO | PLR_WIMPY | PLR_AUTOEXIT;
    
    for (i = 0; i < 5; i++)
	ch->apply_saving_throw[i] = 0;
    
    GET_COND(ch, DRUNK) = 0;
    GET_COND(ch, FULL) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
    GET_COND(ch, THIRST) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
    
    /*
       outfit char with valueless items
       */
    equip_newbie(ch);
    
    if(IS_SET(ch->clss,CLASS_PALADIN))
	GET_ALIGNMENT(ch)=700;
    
    GET_HIT(ch) = GET_MAX_HIT(ch);
    GET_MANA(ch) = GET_MAX_MANA(ch);
    GET_MOVE(ch) = GET_MAX_MOVE(ch);
    update_regens(ch, updateAll);
}


void do_advance(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    char name[MAX_INPUT_LENGTH];
    char level[MAX_INPUT_LENGTH];
    char cstr[MAX_INPUT_LENGTH];
    int newlevel, lin_clss, clss = 0;
    
    if (IS_NPC(ch))
	return;
    
    argument = one_argument(argument, name);
    
    if (*name)	{
	if (!(victim = get_char_room_vis(ch, name)))		{
	    send_to_char("That player is not here.\n\r", ch);
	    return;
	}
    } else {
	send_to_char("Advance who?\n\r", ch);
	return;
    }
    
    if (IS_NPC(victim)) {
	send_to_char("NO! Not on NPC's.\n\r", ch);
	return;
    }
    
    argument = one_argument(argument, cstr);
    
    if (!*cstr || (lin_clss = WhichClass(*cstr)) < 0)
    {
	send_to_char("Syntax is advance <name> <M|C|W|T|P|D|S|R|H> <level>\n\r", ch);
	return;
    }
    
    clss = 1 << lin_clss;
    
    if (!HasClass(victim, clss)) {
	send_to_char("This player does not have that class.\n\r", ch);
	return;
    }
    
    argument = one_argument(argument, level);
    
    if (!*level) {
	send_to_char("You must supply a level number.\n\r", ch);
	return;
    }
    
    if (!isdigit(*level)) {
	send_to_char("Level must be a positive integer.\n\r",ch);
	return;
    }
    
    newlevel=atoi(level);
    if (newlevel <= GET_LEVEL(victim, lin_clss)) {
	send_to_char("Illegal advance level.\n\r", ch);
	return;
    }
    
    if (GET_TRUST(ch) < GET_TRUST(victim)) {
	send_to_char("Thou art not godly enough.\n\r", ch);
	return;
    }
    
#ifdef MAX_LEVEL
    if (newlevel>MAX_LEVEL)	{
	send_to_char("Sorry, thats more than the highest possible level.\n\r", ch);
	return;
    }
#endif
    
    send_to_char("You feel generous.\n\r", ch);
    act("$n makes some strange gestures around $N.",FALSE,ch,0,victim,TO_ROOM);
    act("$n makes strange gestures around you and you feel improved.",
	FALSE, ch, 0, victim, TO_VICT);
    
    while(GET_LEVEL(victim, lin_clss) < newlevel)
	advance_level(victim, lin_clss);
    
    send_to_char("Character is now advanced.\n\r", ch);
}

void do_reroll(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    char buf[MAX_INPUT_LENGTH];
    
    if (IS_NPC(ch))
	return;
    
    only_argument(argument,buf);
    if (!*buf)
	send_to_char("Who do you wish to reroll?\n\r",ch);
    else
	if(!(victim = get_char_vis(ch, buf)))
	    send_to_char("No-one by that name in the world.\n\r",ch);
	else if (IS_NPC(victim))
	    send_to_char("You can not reroll mobs.\n\r", ch);
	else 
	{
	    send_to_char("Rerolled...\n\r", ch);
	    roll_abilities(victim);
	}
}


void restore_one(struct char_data* victim, struct char_data* ch)
{
    int	i;
    
    GET_MANA(victim) = GET_MAX_MANA(victim);
    GET_HIT(victim) = GET_MAX_HIT(victim);
    GET_MOVE(victim) = GET_MAX_MOVE(victim);

    update_regens(victim, updateAll);
	
    if (IS_PC(victim))
    {
	if (!IS_GOD(victim)) 
	{
	    if (GET_COND(victim,THIRST) != -1)
		GET_COND(victim,THIRST) = 24;
	    if (GET_COND(victim,FULL) != -1)
		GET_COND(victim,FULL) = 24;
	} else 
	{
	    GET_COND(victim,THIRST) = -1;
	    GET_COND(victim,FULL) = -1;
	}
	    
	if (GET_TRUST(victim) >= TRUST_CREATOR) 
	{
	    for (i = 0; i < MAX_SKILLS; i++) 
	    {
		victim->skills[i].learned = 100;
		victim->skills[i].recognize = TRUE;
	    }
		
	    if (GET_TRUST(victim) >= TRUST_GOD)
	    {
		victim->abilities.intel = MAX_STAT;
		victim->abilities.wis = MAX_STAT;
		victim->abilities.dex = MAX_STAT;
		victim->abilities.str = MAX_STAT;
		victim->abilities.con = MAX_STAT;
	    }
	}
    }
	
    update_pos( victim );
    act("You have been fully healed by $N!",
	FALSE, victim, 0, ch, TO_CHAR);
}

void do_restore(struct char_data *ch, char *argument, int cmd)
{
    struct char_data *victim;
    char buf[MAX_INPUT_LENGTH];
     
    if (cmd == 0) return;
     
    only_argument(argument,buf);
     
    if (!*buf)
 	send_to_char("Who do you wish to restore?\n\r",ch);
    else if(!strcmp(buf, "all"))
    {
	EACH_CHARACTER(iter, victim)
	{
	    if(IS_PC(victim))
		restore_one(victim, ch);
	}
	END_AITER(iter);
    }
    else if(!strcmp(buf, "room"))
    {
	struct room_data*	rp = real_roomp(ch->in_room);
	
	if(!rp)
	{
	    send_to_char("I haven't a clue where you are.\n\r", ch);
	    return;
	}
	
	for(victim = rp->people ; victim ; victim = victim->next_in_room)
	    if(IS_PC(victim))
		restore_one(victim, ch);
    }
    else if(!(victim = get_char_vis(ch, buf)))
 	send_to_char("No-one by that name in the world.\n\r",ch);
    else
	restore_one(victim, ch);
}

void do_noshout(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set noshout\" instead\n\r", ch);
}

void do_nohassle(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set nohassle\" instead\n\r", ch);
}

void do_stealth(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set stealth\" instead", ch);
}

static void print_room(int rnum, struct room_data *rp, string_block *sb)
{
    char	buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    
    if ((rp->sector_type < 0) || (rp->sector_type > 9)) { /* non-optimal */
	rp->sector_type = 0;
    }
    sprintf(buf, "%5ld %4d %-12s %s", rp->number, rnum,
	    sector_types[rp->sector_type], (rp->name?rp->name:"Empty"));
    strcat(buf, " [");
    
    sprintbit(rp->room_flags, room_bits, buf2);
    strcat(buf, buf2);
    strcat(buf, "]\n\r");
    
    sb->append(buf);
}

static void print_death_room(int rnum, struct room_data *rp, void *sb)
{
    if (rp && rp->room_flags&DEATH)
	print_room(rnum, rp, (string_block*) sb);
}

static void print_nomagic_room(int rnum, struct room_data *rp, void *sb)
{
    if (rp && rp->room_flags&NO_MAGIC)
	print_room(rnum, rp, (string_block*) sb);
}

struct show_room_zone_struct {
    int	blank;
    int	startblank, lastblank;
    int	bottom, top;
    string_block *sb;
};

static void show_room_zone(int rnum, struct room_data *rp, void* data)
{
    struct show_room_zone_struct *srzs = (struct show_room_zone_struct*) data;
    
    char buf[MAX_STRING_LENGTH];
    
    if (!rp || rp->number<srzs->bottom || rp->number>srzs->top)
	return;			/* optimize later*/
    
    if (srzs->blank && (srzs->lastblank+1 != rp->number) ) {
	sprintf(buf, "rooms %d-%d are blank\n\r", srzs->startblank,
		srzs->lastblank);
	srzs->sb->append(buf);
	srzs->blank = 0;
    }
    if (1==sscanf(rp->name, "%d", &srzs->lastblank) &&
	srzs->lastblank==rp->number) {
	if (!srzs->blank) {
	    srzs->startblank = srzs->lastblank;
	    srzs->blank = 1;
	}
	return;
    } else if (srzs->blank) {
	sprintf(buf, "rooms %d-%d are blank\n\r", srzs->startblank, srzs->lastblank);
	srzs->sb->append(buf);
	srzs->blank = 0;
    }
    
    print_room(rnum, rp, srzs->sb);
}


static void show_room_errors(int rnum, room_data *rp, void* data)
{
    string_block *sb = (string_block *) data;
    struct room_direction_data *exitp;
    int i;

    for (i = 0; i < 6; i++)
    {
	if ((exitp = EXIT(rp, i)))
	{
	    if (real_roomp(exitp->to_room) == NULL)
		sb->printf("  %d: invalid exit to room %d.\n\r",
			   rp->number, exitp->to_room);
	    if (exitp->key > 0 && real_object(exitp->key) < 0)
		sb->printf("  %d: missing key object %d.\n\r",
			   rp->number, exitp->key);
	}
    }

    if (rp->tele_time > 0 && real_roomp(rp->tele_targ) == NULL)
	sb->printf("  %d: invalid teleport target %d.\n\r",
		   rp->number, rp->tele_targ);
}

struct show_int_struct
{
    int num;
    string_block *sb;
};


static void show_room_exits(int rnum, room_data *rp, void *data)
{
    struct show_int_struct *sis = (struct show_int_struct *) data;
    int i;

    for (i = 0; i < 6; i++)
    {
	if (EXIT(rp, i) && EXIT(rp, i)->to_room == sis->num)
	    sis->sb->printf("  %d:  %s exit.\n\r", rp->number, dirs[i]);
    }

    if (rp->tele_time > 0 && rp->tele_targ == sis->num)
	sis->sb->printf("  %d:  teleports.\n\r", rp->number);
}


static void show_room_key(int rnum, room_data *rp, void *data)
{
    struct show_int_struct *sis = (struct show_int_struct *) data;
    int i;

    for (i = 0; i < 6; i++)
    {
	if (EXIT(rp, i) && EXIT(rp, i)->key == sis->num)
	    sis->sb->printf("  %d: %s door.\n\r", rp->number, dirs[i]);
    }
}


static void show_obj_key(int rnum, obj_data *obj, void *data)
{
    struct show_int_struct *sis = (struct show_int_struct *) data;
    int i;

    if (obj->type_flag == ITEM_CONTAINER &&
	obj->value[2] == sis->num)
	sis->sb->printf("  Key to object %d.\n\r", ObjVnum(obj));
}


void do_show(char_data *ch, char *argument, int cmd)
{
    int	zone;
    char buf[MAX_STRING_LENGTH], zonenum[MAX_INPUT_LENGTH];
    struct index_data	*which_i = 0;
    int	bottom = 0, top = 0, topi = 0;
    string_block	sb;
    
    if (IS_NPC(ch))
	return;
    
    argument = one_argument(argument, buf);
    
    if (is_abbrev(buf, "zones")) {
	struct zone_data	*zd;
	
	bottom = 0;
	sb.append(
 "# Zone   name                        lifespan age     rooms     reset   pcs"
	    "\n\r");
	
	for(zone=0; zone<=top_of_zone_table; zone++) {
	    char	*mode;
	    
	    zd = zone_table+zone;
	    switch(zd->reset_mode) {
	    case 0: mode = "never";      break;
		case 1: mode = "ifempty";    break;
		case 2: mode = "always";     break;
		default: mode = "!unknown!"; break;
		}
	    sb.printf("%4d %-32s %4dm %4dm %6d-%-6d %-8.8s %d\n\r",
		      zone, zd->name, zd->lifespan, zd->age, bottom, zd->top,
		      mode, zd->pcs_in_zone);
	    bottom = zd->top+1;
	}
	
	
    }
    else if ((is_abbrev(buf, "objects") &&
	      (which_i=obj_index,topi=top_of_objt)) ||
	     (is_abbrev(buf, "mobiles") &&
	      (which_i=mob_index,topi=top_of_mobt)) ||
	     (is_abbrev(buf, "scripts") &&
	      (which_i=script_index,topi=top_of_scriptt)))
    {
	int		objn;
	struct index_data	*oi;
	
	only_argument(argument, zonenum);
	zone = -1;
	if (1==sscanf(zonenum,"%d", &zone) &&
	    ( zone<0 || zone>top_of_zone_table ))
	    sb.append("That is not a valid zone_number\n\r");

	else
	{
	    if (zone>=0)
	    {
		bottom = zone ? (zone_table[zone-1].top+1) : 0;
		top = zone_table[zone].top;
	    }

	    sb.append("VNUM  count limit names\n\r");
	    for (oi = which_i, objn=0; objn<=topi; objn++, oi++)
		if(oi->pos)
		{
		    if((zone >= 0) ? (objn<bottom || objn>top)
		       : !isname(zonenum, ss_data(oi->name)))
			continue;	/* optimize later*/
		    
		    sprintf(buf,"%5d %4d %4d  %s\n\r", 
			    objn, oi->number, oi->limit, ss_data(oi->name));
		    sb.append(buf);
		}
	}
	
	
    }
    else if (is_abbrev(buf, "rooms"))
    {
	only_argument(argument, zonenum);
	
	sb.append("VNUM  rnum type         name [BITS]\n\r");
	if (is_abbrev(zonenum, "death")) {
	    room_iterate(print_death_room, &sb);
	} else if (is_abbrev(zonenum, "nomagic")) {
	    room_iterate(print_nomagic_room, &sb);
	} else if (1!=sscanf(zonenum,"%d", &zone) ||
		   zone<0 || zone>top_of_zone_table) {
	    sb.append("I need a zone number with this command\n\r");
	    
	    
	} else {
	    struct show_room_zone_struct	srzs;
	    
	    srzs.bottom = zone ? (zone_table[zone-1].top+1) : 0;
	    srzs.top = zone_table[zone].top;
	    
	    srzs.blank = 0;
	    srzs.sb = &sb;
	    room_iterate(show_room_zone, &srzs);
	    
	    if (srzs.blank){
		sb.printf("rooms %d-%d are blank\n\r", srzs.startblank,
			  srzs.lastblank);
		srzs.blank = 0;
	    }
	}

    }
    else if (is_abbrev(buf, "errors"))
    {
	sb.printf("Room Errors\n\r-----------\n\r");
	room_iterate(show_room_errors, &sb);
    }
    
    else if (is_abbrev(buf, "exits"))
    {
	struct show_int_struct sis;
	
	only_argument(argument, zonenum);
	if (!*zonenum || !isdigit(*zonenum))
	    sb.append("That is not a valid room number.\n\r");

	else
	{
	    sis.num = atoi(zonenum);
	    sis.sb = &sb;
	    sb.printf("Rooms with exit to room %d:\n\r", sis.num);
	    
	    room_iterate(show_room_exits, &sis);
	}
    }
    
    else if (is_abbrev(buf, "key"))
    {
	struct show_int_struct sis;
	
	only_argument(argument, zonenum);
	if (!*zonenum || !isdigit(*zonenum))
	    sb.append("That is not a valid key number.\n\r");

	else
	{
	    sis.num = atoi(zonenum);
	    sis.sb = &sb;
	    sb.printf("Locks which fit key %d:\n\r", sis.num);

	    room_iterate(show_room_key, &sis);
	    object_iterate(show_obj_key, &sis);	    
	}
    }
    else if(is_abbrev(buf, "shoperr"))
    {
	check_shops(ch);
    }
    else
    {
	sb.append("Usage:\n\r"
		  "  show zones\n\r"
		  "  show (objects|mobiles|scripts) (zone#|name)\n\r"
		  "  show rooms (zone#|death|private)\n\r"
                  "  show errors\n\r"
		  "  show exits <room number>\n\r"
		  "  show key <key number>\n\r");
    }
    sb.page_string(ch);
}

struct pulse_timer
{
    event_t		timer;
    struct timeval	start;
    long		pulse;
    CHARACTER		who;
};

extern struct time_record	busy_times[];
extern int			busy_count;

static int pulse_timer_event(struct pulse_timer* timer, long now)
{
    struct char_data*	ch;
    struct timeval	end;
    
    if((ch = FindChar(timer->who)))
    {
	double elapsed;
	
	gettimeofday(&end, NULL);
	
	send_to_char("Pulse Timer fired\n\r", ch);
	
	end = timediff(end, timer->start);
	elapsed = tv_double(end);
	print_ch(ch, "Real Time:  %12.6f\r\n", elapsed);
	
	timer->pulse = pulse - timer->pulse;
	while(timer->pulse < 0)
	    timer->pulse += PULSE_PER_MUD_HOUR;
	print_ch(ch, "Tick Time:  %5ld\r\n", timer->pulse);
	
	elapsed = elapsed / (double) timer->pulse;
	print_ch(ch, "Avg. Time:  %12.6f\r\n", elapsed);
	
	tr_dump_char(ch, busy_times, busy_count);
    }
    
    FREE(timer);
    
    return 1;
}


void do_debug(struct char_data *ch, char *argument, int cmd)
{
    char arg[MAX_INPUT_LENGTH];
    
    argument = one_argument(argument, arg);
    
    if(!*arg)
	return;
    
    switch(atoi(arg))
    {
    case 1:
	one_argument(argument, arg);
	malloc_debug(atoi(arg));
	break;
	
    case 2:
#ifdef HAVE_MALLINFO
	{
	    struct mallinfo	mi;
	    mi = mallinfo();
	    
	    print_ch(ch, "arena:        %x\n\r", mi.arena);
	    print_ch(ch, "ordblks:      %x\n\r", mi.ordblks);
	    print_ch(ch, "smblks:       %x\n\r", mi.smblks);
	    print_ch(ch, "hblks:        %x\n\r", mi.hblks);
	    print_ch(ch, "hblkhd:       %x\n\r", mi.hblkhd);
	    print_ch(ch, "usmblks:      %x\n\r", mi.usmblks);
	    print_ch(ch, "fsmblks:      %x\n\r", mi.fsmblks);
	    print_ch(ch, "uordblks:     %x\n\r", mi.uordblks);
	    print_ch(ch, "fordblks:     %x\n\r", mi.fordblks);
	    print_ch(ch, "keepcost:     %x\n\r", mi.keepcost);
	    print_ch(ch, "mxfast:       %x\n\r", mi.mxfast);
	    print_ch(ch, "nlblks:       %x\n\r", mi.nlblks);
	    print_ch(ch, "grain:        %x\n\r", mi.grain);
	    print_ch(ch, "uordbytes:    %x\n\r", mi.uordbytes);
	    print_ch(ch, "allocated:    %x\n\r", mi.allocated);
	    print_ch(ch, "treeoverhead: %x\n\r", mi.treeoverhead);
	}
	
#else
	send_to_char("Memory usage info disabled for this platform\n\r", ch);
#endif
	break;
	
    case 3:
	{
	    struct pulse_timer	*timer;
	    int			i;
	    
	    CREATE(timer, struct pulse_timer, 1);
	    timer->pulse = pulse;
	    timer->who = ch->myIdent;
	    gettimeofday(&timer->start, NULL);
	    
	    for(i = 0 ; i < busy_count ; ++i)
		tr_reset(busy_times + i, NULL);
	    send_to_char("Busy Times reset\n\r", ch);
	    
	    event_queue_pulse((event_t*) timer,
			      next_pulse(PULSE_PER_MUD_HOUR),
			      (event_func) pulse_timer_event,
			      "pulse timer");
	    
	    send_to_char("Pulse Timer Started\n\r", ch);
	}
	break;
	
    case 4:
	send_to_char("Busy Times:\n\r", ch);
	tr_dump_char(ch, busy_times, busy_count);
	break;
	
    case 5:
	{
	    int	i;
	    for(i = 0 ; i < busy_count ; ++i)
		tr_reset(busy_times + i, NULL);
	    send_to_char("Busy Times reset\n\r", ch);
	}
	break;
    }
}

void do_home(struct char_data *ch, char *arg, int cmd)
{
    send_to_char("The home command has been replaced with \"set home\"\n\r",
		 ch);
}

void do_invis(struct char_data *ch, char *argument, int cmd)
{
    int	level;
    
    if (cmd == 242 && !IS_GOD(ch)) return;
    
    if (cmd != 242) {
	bit_affect_from_char(ch, AFF_INVISIBLE);
	REMOVE_BIT(ch->affected_by, AFF_INVISIBLE);
	ch->invis_level = 0;
	return;
    }
    
    if (scan_number(argument, &level)) {
	if (level<0) level=0;
	else if (level>GET_TRUST(ch)) level = GET_TRUST(ch);
	GET_INVIS_LEV(ch) = level;
	print_ch(ch,"Invis level set to %d.\n\r", level);
    } else {
	if (GET_INVIS_LEV(ch) > 0) {
	    GET_INVIS_LEV(ch) = 0;
	    send_to_char("You are now totally visible.\n\r",ch);
	} else {
	    GET_INVIS_LEV(ch) = GET_TRUST(ch);
	    send_to_char("You are now invisible to everyone below your level.\n\r",ch);
	}
    }
}

void do_create( struct char_data *ch, char *argument, int cmd)
{
    int i, count, start, end;
    
    if (!IS_GOD(ch)) {
	return;
    }
    
    
    count = sscanf(argument, "%d %d", &start, &end);
    if (count < 2) {
	send_to_char(" create <start> <end>\n\r", ch);
	return;
    }
    if (start > end) {
	send_to_char(" create <start> <end>\n\r", ch);
	return;
    }
    
    send_to_char("You form much order out of Chaos\n\r", ch);
    for (i = start; i<= end; i++) {
	if (!real_roomp(i))
	    CreateOneRoom(i);
    }
    
}


void CreateOneRoom(dword loc_nr)
{
    struct room_data *rp;
    char buf[256];
    
    rp = room_find_or_create(loc_nr);
    
    rp->number = loc_nr;
    if (top_of_zone_table >= 0) {
	int	zone;
	
	for (zone=0;
	     rp->number > zone_table[zone].top && zone<=top_of_zone_table;
	     zone++);
	if (zone > top_of_zone_table) {
	    fprintf(stderr, 
		    "Room %ld is outside of any zone.\n", rp->number);
	    zone--;
	}
	rp->zone = zone;
    }
    sprintf(buf, "%ld", loc_nr);
    rp->name = (char *)str_dup(buf);
    rp->description = (char *)str_dup("Empty\n");
}

typedef struct
{
    char* cmd;
    int   bits_off;
    int   bits_on;
    char* mesg;
} flag_table;

flag_table* find_flag(const char* str, flag_table* table)
{
    while(table->cmd)
    {
	if(is_abbrev(str, table->cmd))
	    return table;
	table++;
    }
    
    return NULL;
}

void do_judge( struct char_data *ch, char *argument, int cmd)
{
    char	buf[MAX_INPUT_LENGTH];
    struct	char_data* victim;
    flag_table	judge_table[] =
    {
	{ "killer",	0,		PLR_PKILLER,	"a killer" },
	{ "nokiller",	PLR_PKILLER,	0,		"not a killer" },
	{ "loser",	0,		PLR_LOSER,	"open season" },
	{ "noloser",	PLR_LOSER,	0,		"not open season" },
	{ "thief",	0,		PLR_THIEF,	"a thief" },
	{ "nothief",	PLR_THIEF,	0,		"not a thief" },
	{ "innocent",	PLR_THIEF | PLR_PKILLER | PLR_LOSER,
	  0,		"innocent" },
	{ NULL }
    };
    flag_table	*the_flag;
    
    argument = one_argument(argument, buf);
    
    if(!*buf)
    {
	send_to_char("Who do you wish to judge?\n\r", ch);
	return;
    }
    
    if((victim = get_char_vis(ch, buf)) == NULL)
    {
	send_to_char("Can't find that person.\n\r", ch);
	return;
    }
    
    if(!IS_PC(victim))
    {
	send_to_char("That's just a foolish mob!\n\r", ch);
	return;
    }
    
    if(GET_TRUST(victim) > GET_TRUST(ch))
    {
	send_to_char("They appeal to a higher court, themselves...\n\r", ch);
	return;
    }
    
    one_argument(argument, buf);
    
    if(!*buf)
    {
	int guilty = 0;
	
	if(IS_SET(victim->flags, PLR_LOSER))
	{
	    send_to_char("It's open season on them.\n\r", ch);
	    guilty++;
	}
	if(IS_SET(victim->flags, PLR_PKILLER))
	{
	    send_to_char("That person is a killer.\n\r", ch);
	    guilty++;
	}
	if(IS_SET(victim->flags, PLR_THIEF))
	{
	    send_to_char("That person is a thief.\n\r", ch);
	    guilty++;
	}
	if(!guilty)
	    send_to_char("That person is innocent.\n\r", ch);
    }
    else if(!(the_flag = find_flag(buf, judge_table)))
    {
	send_to_char("Judge them how?\n\r", ch);
    }
    else
    {
	victim->flags &= ~the_flag->bits_off;
	victim->flags |= the_flag->bits_on;
	
	if(ch != victim)
	{
	    sprintf(buf, "You judge $N %s", the_flag->mesg);
	    act(buf, FALSE, ch, NULL, victim, TO_CHAR);
	    sprintf(buf, "$n has judged you %s", the_flag->mesg);
	    act(buf, FALSE, ch, NULL, victim, TO_VICT);
	}
	else
	{
	    print_ch(ch, "You judge yourself %s\n\r", the_flag->mesg);
	}
	sprintf(buf, "$n has judged $N %s", the_flag->mesg);
	act(buf, FALSE, ch, NULL, victim, TO_WORLD_NOTVICT);
    }
}

void do_allow(struct char_data *ch, char *argument, int cmd)
{
    flag_table allow_table[] =
    {
	{ "build",	0,		PLR_BUILDER,	"a builder"	},
	{ "nobuild",	PLR_BUILDER,	0,		"not a builder" },
	{ NULL }
    };
    flag_table* the_flag = 0;
    char buf[256];
    struct char_data* victim;
    
    argument = one_argument(argument, buf);
    
    if(!*buf)
    {
	send_to_char("Who do you wish to allow?\n\r", ch);
	return;
    }
    
    if((victim = get_char_vis(ch, buf)) == NULL)
    {
	send_to_char("Can't find that person.\n\r", ch);
	return;
    }
    
    if(!IS_PC(victim))
    {
	send_to_char("That's just a foolish mob!\n\r", ch);
	return;
    }
    
    one_argument(argument, buf);
    
    if(!*buf || !(the_flag = find_flag(buf, allow_table)))
    {
	send_to_char("Allow them to what?\n\r", ch);
	return;
    }
    
    victim->flags &= ~the_flag->bits_off;
    victim->flags |= the_flag->bits_on;
    
    print_ch(ch, "You have made them %s\n\r", the_flag->mesg);
    print_ch(victim, "You are now %s\n\r", the_flag->mesg);
}

int finger_input(process_t* proc, char* line, int len)
{
    struct char_data*	ch;
    
    if((ch = FindChar((CHARACTER) proc->refcon)) != NULL)
	send_to_char(line, ch);

    return 0;
}

void do_finger(struct char_data *ch, char *argument, int cmd)
{
    struct char_data*	victim;
    char*		arg;
    char		buf[256];
    
    one_argument(argument, buf);
    
    if((victim = get_char_vis(ch, buf)) == NULL)
    {
	send_to_char("Can't find 'em anywhere.\n\r", ch);
	return;
    }
    
    if(!(victim->desc))
    {
	send_to_char("Need a connection for that\n\r", ch);
	return;
    }
    
    arg = ss_data(victim->hostname);
    while(*arg == '?')
	arg++;

    if(!strchr(arg, '@'))
    {
	memmove(buf + 1, arg, strlen(arg) + 1);
	buf[0] = '@';
	arg = buf;
    }
    
    if(!(process_create((void*) ch->myIdent, 
			NULL, finger_input, finger_input,
			"/usr/bin/finger", "finger", arg, NULL)))
	send_to_char("Can't launch finger.\n\r", ch);
}

void do_skills(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    char skill[MAX_INPUT_LENGTH];
    char value[MAX_INPUT_LENGTH];
    char_data* victim;
    spell_info* sinfo;

    argument = one_argument(argument, name);
    argument = one_argument(argument, skill);
    argument = one_argument(argument, value);

    if(!name[0]) 
    {
	send_to_char("usage: skills <player> [<skill> [<value>]]\n\r", ch);
	return;
    }

    if((victim = get_char_vis_world(ch, name, NULL)) == NULL) 
    {
	send_to_char("can't find 'em\n\r", ch);
	return;
    }

    if(!victim->skills)
    {
	send_to_char("They don't know nothing\n\r", ch);
	return;
    }

    if(!skill[0])
    {
	string_block sb;
	int col, i;

	for(i = 0, col = 0 ; i < MAX_SKILLS ; ++i) {
	    if(victim->skills[i].learned > 0)
	    {
		sb.printf("%3d%c%-19s%s", 
			  victim->skills[i].learned, 
			  CanLearn(victim, spell_by_number(i)) ? ' ' : '*',
			  spell_name(i), 
			  ((col++ % 3) == 2) ? "\n\r" : "   ");
	    }
	}

	if(col % 3)
	    sb.append("\n\r");

	sb.page_string(ch);
	
	return;
    }

    if(!(sinfo = locate_spell(skill, FALSE))) 
    {
	send_to_char("You don't know of it.\n\r", ch);
	return;
    }

    if(value[0])
	victim->skills[sinfo->number].learned = atoi(value);

    print_ch(ch, "%19s %3d%c\n\r", 
	     sinfo->name,
	     victim->skills[sinfo->number].learned,
	     CanLearn(victim, sinfo) ? ' ' : '*');
}


