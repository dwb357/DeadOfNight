/* ************************************************************************
*  file: act.other.c , Implementation of commands.        Part of DIKUMUD *
*  Usage : Other commands.                                                *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1997/07/09 22:31:29 $
*  $Revision: 1.40 $
************************************************************************* */

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <signal.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "limits.h"
#include "act.h"
#include "utility.h"
#include "recept.h"
#include "constants.h"
#include "multiclass.h"
#include "fight.h"
#include "modify.h"
#include "spec.h"
#include "spelltab.h"
#include "cmdtab.h"
#include "util_str.h"
#include "find.h"
#include "interp.h"
#include "ringlog.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#include "unistd.h"
#include "sblock.h"
#include "shop.h"

/* external declarations we shouldn't have to make... */
#ifdef __cplusplus
extern "C"
{
#endif
    int strcasecmp(const char*, const char*);
#ifndef HPUX
    int strncasecmp(const char*, const char*, size_t n);
#endif
#ifdef __cplusplus
}
#endif

/* forward declarations */
void FailSteal(struct char_data* ch, struct char_data* victim, int percent,
	       char* mVict, char* mOthers);

void do_gain(struct char_data *ch, char *argument, int cmd)
{

}

void do_guard(struct char_data *ch, char *argument, int cmd)
{
  if(IS_PC(ch))
  {
    send_to_char("Sorry. you can't just put your brain on autopilot!\n\r",ch);
    return;
  }

  for(;isspace(*argument); argument++);

  if (!*argument) {
    if (IS_SET(ch->mob_act, ACT_GUARDIAN)) {
      act("$n relaxes.", FALSE, ch, 0, 0, TO_ROOM);
      send_to_char("You relax.\n\r",ch);
      REMOVE_BIT(ch->mob_act, ACT_GUARDIAN);
    } else {
      SET_BIT(ch->mob_act, ACT_GUARDIAN);
      act("$n alertly watches you.", FALSE, ch, 0, ch->master, TO_VICT);
      act("$n alertly watches $N.", FALSE, ch, 0, ch->master, TO_NOTVICT);
      send_to_char("You snap to attention\n\r", ch);    
    }  
  } else {
     if (!str_cmp(argument,"on")) {
      if (!IS_SET(ch->mob_act, ACT_GUARDIAN)) {
         SET_BIT(ch->mob_act, ACT_GUARDIAN);
         act("$n alertly watches you.", FALSE, ch, 0, ch->master, TO_VICT);
         act("$n alertly watches $N.", FALSE, ch, 0, ch->master, TO_NOTVICT);
         send_to_char("You snap to attention\n\r", ch);
       }
     } else if (!str_cmp(argument,"off")) {
       if (IS_SET(ch->mob_act, ACT_GUARDIAN)) {
         act("$n relaxes.", FALSE, ch, 0, 0, TO_ROOM);
         send_to_char("You relax.\n\r",ch);
         REMOVE_BIT(ch->mob_act, ACT_GUARDIAN);
       }
     }
  }

  return;
}


void do_beep(struct char_data *ch, char *argument, int cmd)
{
  if (ch->desc)
    send_to_char("\007", ch);
}


void do_cls(struct char_data *ch, char *argument, int cmd)
{
  if (ch->desc)
    send_to_char("\033[H\033[J", ch);
}


void do_junk(struct char_data *ch, char *argument, int cmd)
{
  char arg[MAX_INPUT_LENGTH], newarg[MAX_INPUT_LENGTH];
  struct obj_data *tmp_object;
  int num, p, count;

/*
 *   get object name & verify
 */

  only_argument(argument, arg);
  if (*arg) {
    if (getall(arg,newarg)) {
      num = -1;
      strcpy(arg,newarg);
    } else if ((p = getabunch(arg,newarg)) != 0) {
      num = p;                     
      strcpy(arg,newarg);
    } else {
      num = 1;  
    }

    count = 0;
    while (num != 0) {
      tmp_object = get_obj_in_list_vis(ch, arg, ch->carrying);
      if (tmp_object) {
	if (IS_OBJ_STAT(tmp_object,ITEM_NODROP)) {
	   send_to_char
		("You can't let go of it, it must be CURSED!\n\r", ch);
	   return;
	}
	extract_obj(tmp_object);
	if (num > 0) num--;
	count++;
      } else {
	if (count > 1) {
	  print_ch(ch, "You junk %s (%d).\n\r", arg, count);
	  act("$n junks $T", 1, ch, 0, arg, TO_ROOM);
	} else if (count == 1) {
	  print_ch(ch, "You junk %s.\n\r", arg);
	  act("$n junks $T.", 1, ch, 0, arg, TO_ROOM);
	} else {
	  send_to_char("You don't have anything like that\n\r", ch);
	}
	return;
      }
    }
  } else {
    send_to_char("Junk what?", ch);
    return;
  }
}

void do_qui(struct char_data *ch, char *argument, int cmd)
{
	send_to_char("You have to write quit - no less, to quit!\n\r",ch);
	return;
}

void do_kil(struct char_data *ch, char *argument, int cmd)
{
  send_to_char("You have to type kill - no less, to kill!\n\r", ch);
  return;
}

void do_hi(struct char_data *ch, char *argument, int cmd)
{
  send_to_char("You have to type hit - no less, to hit!\n\r", ch);
  return;
}

void do_title(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("The title command has been replaced with \"set title\"\n\r",
		 ch);
}

void do_quit(struct char_data *ch, char *argument, int cmd)
{
    if (IS_NPC(ch) || !ch->desc || IS_AFFECTED(ch, AFF_CHARM))
	return;
  
    if(FIGHTING(ch))
    {
	send_to_char("No way! You are fighting.\n\r", ch);
	return;
    }
  
    if (GET_POS(ch) < POSITION_STUNNED) {
	send_to_char("You die before your time!\n\r", ch);
	DamageEpilog(NULL, ch);
	return;
    }
  
    while(isspace(*argument))
	argument++;

    if(strcmp(argument, "yes"))
    {
	send_to_char("You might really want to rent at an inn.\n\r"
		     "Use \"quit yes\" to quit and drop everything.\n\r",
		     ch);
	return;
    }
    
    if(IS_AFFECTED(ch, AFF_CHARM))
    {
	send_to_char("Suicide is no way to live.\n\r", ch);
	return;
    }

    act("Goodbye, friend.. Come back soon!", FALSE, ch, 0, 0, TO_CHAR);
    act("$n has left the game.", TRUE, ch,0,0,TO_ROOM);

    StuffToRoom(ch, ch->in_room);
    
    if(SaveChar(NULL, ch, AUTO_RENT, TRUE))
    {
	send_to_char("!!! SAVE FAILED !!!\n\r", ch);
	return;
    }

    connected--;

    print_log("%s quits", GET_NAME(ch));
    
    extract_char(ch);
}



void do_save(struct char_data *ch, char *argument, int cmd)
{
    /*
      if you change this to just if (IS_NPC(ch)) it will fix the poly save
      for sure, but item duplication is still prevalent unless I find someway
      to autorent link dead polies OR to save them with with their current
      stuff...
      I think I fixed it! if the original body, with no stuff is in room 3,
      then dont save him/her!! 
      */
    if(!IS_PC(ch) || (ch->in_room == 3))
	return;
    
    equip_align_update(ch);
    
    if(cmd)
	send_to_char("Saving.\n\r", ch);

    if(SaveChar(NULL, ch, AUTO_RENT, TRUE) && cmd)
	send_to_char("!!!SAVE FAILED!!!\n\r", ch);
}


void do_not_here(struct char_data *ch, char *argument, int cmd)
{
	send_to_char("Sorry, but you cannot do that here!\n\r",ch);
}

void do_practice(struct char_data *ch, char *arg, int cmd) 
{
    bool told;
    int clss;
    struct spell_info* spell;
    string_block sb;
    
    for ( ; isspace(*arg); arg++);
  
    if (!arg || (clss = WhichClass(*arg)) < 0)
    {
	send_to_char("Which class? Try <m|c|w|t|p|d|s|r|h>\n\r",ch);
	return;
    }
  
    for (told = 0, spell=spell_list; spell->name; spell++) 
    {
	if (!(spell->targets & TAR_SKILL) && spell->min_level[clss])
	{
	    if(!told++)
	    {
		sb.printf("%ss have the following spells:\n", 
			  pc_class_types[clss]);
		sb.append("Level  Spell\n");
	    }
	    if (GET_LEVEL(ch, clss) && ch->skills)
		sb.printf("[%2d]   %-20s (%s)\n\r",
			  spell->min_level[clss], spell->name,
			  how_good(ch->skills[spell->number].learned));
	    else
		sb.printf("[%2d]   %-20s\n\r",
			  spell->min_level[clss], spell->name);
	}
    }

    if(told)
	sb.append("\n\r");

    for (told = 0, spell=spell_list; spell->name; spell++) 
    {
	if ((spell->targets & TAR_SKILL) && spell->min_level[clss])
	{
	    if(!told++)
	    {
		sb.printf("%ss have the following skills:\n", 
			  pc_class_types[clss]);
		sb.append("Level  Skill\n");
	    }
	    if (GET_LEVEL(ch, clss) && ch->skills)
		sb.printf("[%2d]   %-20s (%s)\n\r",
			 spell->min_level[clss], spell->name,
			 how_good(ch->skills[spell->number].learned));
	    else
		sb.printf("[%2d]   %-20s\n\r",
			  spell->min_level[clss], spell->name);
	}
    }

    sb.page_string(ch);
}

void do_idea(struct char_data *ch, char *argument, int cmd)
{
	FILE *fl;

	if (!IS_PC(ch))	{
		send_to_char("Monsters can't have ideas - Go away.\n\r", ch);
		return;
	}

	/* skip whites */
	for (; isspace(*argument); argument++);

	if (!*argument)	{
	      send_to_char
		("That doesn't sound like a good idea to me.. Sorry.\n\r",ch);
		return;
	}
	if (!(fl = fopen(IDEA_FILE, "a")))	{
		perror ("do_idea");
		send_to_char("Could not open the idea-file.\n\r", ch);
		return;
	}

	fprintf(fl, "%s: %s\n", GET_NAME(ch), argument);

	fclose(fl);

	send_to_char("Ok. Thanks.\n\r", ch);
}







void do_typo(struct char_data *ch, char *argument, int cmd)
{
	FILE *fl;

	if (!IS_PC(ch))	{
		send_to_char("Monsters can't spell - leave me alone.\n\r", ch);
		return;
	}

	/* skip whites */
	for (; isspace(*argument); argument++);

	if (!*argument)	{
		send_to_char("I beg your pardon?\n\r", 	ch);
		return;
	}

	if (!(fl = fopen(TYPO_FILE, "a")))	{
		perror ("do_typo");
		send_to_char("Could not open the typo-file.\n\r", ch);
		return;
	}

	fprintf(fl, "%s[%ld]: %s\n",
		GET_NAME(ch), ch->in_room, argument);

	fclose(fl);

	send_to_char("Ok. thanks.\n\r", ch);
}

void do_bug(struct char_data *ch, char *argument, int cmd)
{
    FILE *fl;

    if (!IS_PC(ch))	{
	send_to_char("You are a monster! Bug off!\n\r", ch);
	return;
    }

    /* skip whites */
    for (; isspace(*argument); argument++);

    if (!*argument)	{
	send_to_char("Pardon?\n\r",ch);
	return;
    }

    if (!(fl = fopen(BUG_FILE, "a")))	{
	perror ("do_bug");
	send_to_char("Could not open the bug-file.\n\r", ch);
	return;
    }

    fprintf(fl, "%s[%ld]: %s\n", GET_NAME(ch), ch->in_room, argument);

    fclose(fl);

    send_to_char("Ok.\n\r", ch);
}

void do_afk(struct char_data *ch, char *argument, int cmd)
{
    char message[80] = "";
    struct char_data *v;
    int stealth;
    
    if (IS_SET(ch->flags, PLR_STEALTH))
        stealth = 1;
    else
        stealth = 0;
    
    if(!IS_AFK(ch))
    {
        send_to_char("You are now AFK.\n\r", ch);
        SET_BIT(ch->flags, PLR_AFK);
        strcpy(message, "$n steps away from the keyboard.");
    } else {
        send_to_char("You return to the keyboard.\n\r", ch);
        REMOVE_BIT(ch->flags, PLR_AFK);
        strcpy(message, "$n returns to the keyboard.");
    }   
        
    for (v = real_roomp(ch->in_room)->people; v; v = v->next_in_room)
    {   
        if (ch == v)
            continue;
        else if (stealth && (GET_TRUST(v) < ch->invis_level))
            continue;
        else
            act(message, FALSE, ch, 0, v, TO_VICT);
    }  
}       

void do_brief(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set brief\" instead\n\r", ch);
}


void do_compact(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set compact\" instead\n\r", ch);
}

void do_notell(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set notell\" instead\n\r", ch);
}
 
void do_flags(struct char_data *ch, char *argument, int cmd)
{
  char buf [512];
 
  send_to_char("Player selected flags currently affecting your character:\n\r", ch);
  sprintbit(ch->flags, player_bits, buf);
  send_to_char(buf, ch);
  send_to_char("\n\r", ch);
}
 

void do_aggressive(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set aggressive\" instead\n\r", ch);
}


void do_display(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set display\" instead\n\r", ch);
}


void do_autoexit(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set autoexit\" instead\n\r", ch);
}


void do_color(struct char_data *ch, char *argument, int cmd)
{
    send_to_char("use \"set color\" instead\n\r", ch);
}


void do_tag(struct char_data *ch, char *argument, int cmd)
{
    char *arg;
    char name[MAX_STRING_LENGTH];
    struct char_data *mob;

    if ((!IS_SET(ch->mob_act, ACT_IT)) && (GET_TRUST(ch)<TRUST_SAINT)) {
	send_to_char("You can't tag someone unless you're it, Bozo!\n\r",ch);
	return;
    } 
    arg = one_argument(argument, name);
    mob = get_char_vis(ch, name);
    if (!mob) {
	send_to_char("You can't seem to find anyone like that in the game!\n\r",ch);
	return;
    }
    if(mob==ch) {
	send_to_char("Whoopee!  You tag yourself!  You are still IT!\n\r", ch);
	return;
    }
    if (mob->in_room!=ch->in_room) {
	send_to_char("You have to catch someone before you can tag them!\n\r",ch);
	return;
    }
    if (!IS_PC(mob)) {
	send_to_char("They aren't playing.\n\r", ch);
	return;
    }

    if(IS_SET(ch->mob_act,ACT_IT))
	REMOVE_BIT(ch->mob_act, ACT_IT);
    if(IS_SET(mob->mob_act,ACT_IT))
	REMOVE_BIT(mob->mob_act,ACT_IT);
    else
	SET_BIT(mob->mob_act,ACT_IT);

    act("$n tags $N and yells 'You're IT!' with insane glee.",
	FALSE,ch,0,mob,TO_ROOM);
    act("You tag $N and yell 'You're it!'.",
	FALSE,ch,0,mob,TO_CHAR);
    act("$n tags you and yells 'You're IT!' with insane glee.",
	FALSE,ch,0,mob,TO_VICT);
}

void do_report(struct char_data *ch, char *argument, int cmd)
{
    char info[160];

    sprintf(info, "%d/%dHp %d/%dMana %d/%dMove", GET_HIT(ch), GET_MAX_HIT(ch),
	    GET_MANA(ch), GET_MAX_MANA(ch), GET_MOVE(ch), GET_MAX_MOVE(ch));

    act("$n reports '$T'", FALSE, ch, 0, info, TO_ROOM);
    print_ch(ch, "You report '%s'\n\r", info);
}

/*
** A mechanical list of all the commands.
*/
void do_commands(struct char_data *ch, char *arg, int cmd)
{
  char	buf[16384], tmp[32];
  int no, i;
  struct command_info* c;

  if (IS_NPC(ch))
    return;

  send_to_char("The following commands are available:\n\r\n\r", ch);
  *buf = '\0';

  for(i = 0, no = 1, c = cmd_list ; c->name ; c++)
  {
    if ((GET_MAX_LEVEL(ch) >= c->minimum_level) && !c->godcmd) {
      i++;
      sprintf(tmp, "%-13s", c->name);
      if((strlen(tmp) + strlen(buf) + 2) > sizeof(buf))
      {
	send_to_char("Command list to long, truncated list follows\n\r", ch);
	break;
      }
      strcat(buf, tmp);
      if (!(no % 6))
	strcat(buf, "\n\r");
      no++;
    }
  }

  strcat(buf, "\n\r");
  sprintf(buf + strlen(buf), "Total number of commands on system: %d\n\r", i);
  page_string(ch->desc, buf, 1);
}

void add_group(char_data* leader, char_data* follower)
{
    if (IS_GOD(follower))
    {
	act("You really don't want $n in your group.",
	    TRUE, follower, 0, 0, TO_CHAR);
    }
    else if (IS_GOD(leader))
    {
	act("Now now.  That would be CHEATING!",FALSE,leader,0,0,TO_CHAR);
    }
    else
    {
	if(leader != follower)
	{
	    act("You are now a member of $N's group.", 
		FALSE, follower, 0, leader, TO_CHAR);
	    act("$N is now in your group!", 
		FALSE, leader, 0, follower, TO_CHAR);
	    act("$N is now a member of $n's group.",
		FALSE, leader, 0, follower, TO_ROOM);
	}
	else
	{
	    act("$n is now a member of their own group.",
		FALSE, leader, 0, 0, TO_ROOM);
	    send_to_char("You are now a member of your own group!\n\r", 
			 leader);
	}
	SET_BIT(follower->affected_by, AFF_GROUP);
    }
}

void do_group(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    struct char_data *victim, *k;
    struct follow_type *f;

    only_argument(argument, name);
  
    if (!*name) 
    {
	if (!IS_AFFECTED(ch, AFF_GROUP)) 
	{
	    send_to_char("But you are a member of no group?!\n\r", ch);
	}
	else
	{
	    send_to_char("Your group consists of:\n\r", ch);
	    if (ch->master)
		k = ch->master;
	    else
		k = ch;
      
	    if (IS_AFFECTED(k, AFF_GROUP)) 
	    {
		char buf[MAX_STRING_LENGTH];

		sprintf(buf, "     Leader: $N   [%d,%d,%d]",
			GET_HIT(k),GET_MANA(k),GET_MOVE(k));
		act(buf,FALSE,ch, 0, k, TO_CHAR);
	    }
      
	    for(f=k->followers; f; f=f->next) 
	    {
		if(IS_AFFECTED(f->follower, AFF_GROUP)) 
		{
		    char buf[256];
		    sprintf(buf,"             $N   [%d,%d,%d]",
			    GET_HIT(f->follower),
			    GET_MANA(f->follower),
			    GET_MOVE(f->follower));
		    act(buf,FALSE,ch, 0, f->follower, TO_CHAR);
		}
	    }
	}
    
	return;
    }
  
    if (ch->master) 
    {
	act("You're busy following somebody else.",
	    FALSE, ch, 0, 0, TO_CHAR);
    }
    else if(!strcmp(name, "all")) 
    {
	for(f = ch->followers ; f ; f = f->next)
	{
	    victim = f->follower;
	    if(!IS_AFFECTED(victim, AFF_GROUP))
		add_group(ch, victim);
	}
    }
    else if (!(victim = get_char_room_vis(ch, name))) 
    {
	send_to_char("No one here by that name.\n\r", ch);
    }
    else if(victim != ch && victim->master != ch)
    {
	act("$N must follow you, to enter the group", 
	    FALSE, ch, 0, victim, TO_CHAR);
    }
    else if(IS_AFFECTED(victim, AFF_GROUP))
    {
	if(victim == ch)
	    send_to_char(
"You're already a group member, use ungroup instead.\n\r", ch);
	else
	    send_to_char(
"They're already a member of the group, use ungroup instead.\n\r", ch);
    }
    else
	add_group(ch, victim);
}

void remove_group(char_data* leader, char_data* follower)
{
    if(leader != follower)
    {
	act("$N has been kicked out of $n's group!",
	    FALSE, leader, 0, follower, TO_ROOM);
	act("You are no longer a member of $N's group!",
	    FALSE, follower, 0, leader, TO_CHAR);
	act("$N is no longer in your group!",
	    FALSE, leader, 0, follower, TO_CHAR);
    }
    else
    {
	act("$n is no longer in their own group.",
	    FALSE, leader, 0, 0, TO_ROOM);
	send_to_char("You are no longer a member of your group!\n\r", leader);
    }
    REMOVE_BIT(follower->affected_by, AFF_GROUP);
}

void do_ungroup(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    struct char_data *victim, *k;
    struct follow_type *f;

    only_argument(argument, name);
  
    if (ch->master) 
    {
	act("You're busy following somebody else.",
	    FALSE, ch, 0, 0, TO_CHAR);
    }
    else if(!strcmp(name, "all")) 
    {
	for(f = ch->followers ; f ; f = f->next)
	{
	    victim = f->follower;
	    if(IS_AFFECTED(victim, AFF_GROUP))
		remove_group(ch, victim);
	}
    }
    else if (!(victim = get_char_room_vis(ch, name))) 
    {
	send_to_char("No one here by that name.\n\r", ch);
    }
    else if((victim != ch && victim->master != ch) ||
	    !IS_AFFECTED(victim, AFF_GROUP))
    {
	if(victim == ch)
	    send_to_char("You aren't in your own group.\n\r", ch);
	else
	    act("$N isn't in your group.", FALSE, ch, 0, victim, TO_CHAR);
    }
    else
	remove_group(ch, victim);
}

void do_split(struct char_data *ch, char *argument, int cmd)
{
  char                buf[MAX_INPUT_LENGTH];
  int                 money, members, split;
  struct char_data   *leader;
  struct follow_type *f;

  only_argument(argument, buf);

  if(!IS_AFFECTED(ch, AFF_GROUP))
  {
    send_to_char("You must be member of a group to split !\n\r", ch);
    return;
  }

  sscanf(buf, " %d ", &money);
  if(money < 0 || money > GET_GOLD(ch))
  {
    send_to_char("You can't split more than you have !\n\r", ch);
    return;
  }

  members = 0;
  leader = ch->master;
  if(!leader) leader = ch;

  /* count the members of our group in the room */

  if(IS_AFFECTED(leader, AFF_GROUP) && 
     leader->in_room == ch->in_room &&
     IS_PC(leader))
    members++;
  for(f = leader->followers; f; f = f->next)
    if(IS_AFFECTED(f->follower, AFF_GROUP) &&
       f->follower->in_room == ch->in_room &&
       IS_PC(f->follower))
      members++;

  if(!members)
  {
    send_to_char("Attempt to split among 0 players.\n\rPlease report !\n\r",
		 ch);
    return;
  }

  if(money>500000) {
    print_log("%s just split %d coins.", GET_NAME(ch),money);
  }

  print_ch(ch, "You split %d coins.\n\r", money);

  /* give every member his share */
  split = money / members;
  money = split * members;
  
  sprintf(buf, "%s splits %d coins.\n\rYou receive %d of them.\n\r",
	  GET_NAME(ch), money, split);
  
  if(IS_AFFECTED(leader, AFF_GROUP) && 
     leader->in_room == ch->in_room &&
     IS_PC(leader))
  {
    GET_GOLD(leader) += split;
    GET_GOLD(ch) -= split;
    if(ch != leader)
      send_to_char(buf, leader);
  }
  for(f = leader->followers; f; f = f->next)
    if(IS_AFFECTED(f->follower, AFF_GROUP) &&
       f->follower->in_room == ch->in_room &&
       IS_PC(f->follower))
    {
      if((GET_GOLD(f->follower)<2000000) || (GET_TRUST(ch)>TRUST_SAINT) ||
	 (GET_TRUST(f->follower)>TRUST_SAINT)) {
        GET_GOLD(f->follower) += split;
	GET_GOLD(ch) -= split;
        if(ch != f->follower)
	  send_to_char(buf, f->follower);
      } else {
	send_to_char("You can not possibly carry any more coins!  Visit a bank.\n\r", f->follower);

	if(ch!=f->follower)
	    print_ch(ch,"%s can not possibly carry any more coins!\n\r",
		     GET_NAME(f->follower));
      }
    }
}

void do_quaff(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH];
    struct obj_data *temp;
    int i;
    int equipped;
  
    equipped = 0;
  
    only_argument(argument,buf);

    if((temp = ch->equipment[WEAR_OFFHAND]) &&
       isname(buf, OBJ_NAME(temp)))
	equipped = WEAR_OFFHAND;
    else if((temp = ch->equipment[WEAR_ONHAND]) &&
	    isname(buf, OBJ_NAME(temp)))
	equipped = WEAR_ONHAND;
    else if (!(temp = get_obj_in_list_vis(ch,buf,ch->carrying))) {
	act("You do not have that item.",FALSE,ch,0,0,TO_CHAR);
	return;
    }

    if (temp->type_flag!=ITEM_POTION) {
	act("You can only quaff potions.",FALSE,ch,0,0,TO_CHAR);
	return;
    }
  
    if (!IS_IMMORTAL(ch)) {
	if (GET_COND(ch,THIRST)>22) {
	    act("Your stomach can't contain anymore!",FALSE,ch,0,0,TO_CHAR);
	    return;
	} else {
	    if(GET_COND(ch, THIRST) != -1 && (number(1, 2) == 2))
		GET_COND(ch, THIRST) += 1;
	}
    }

    /*  my stuff */
    if (ch->fighting) 
    {
	if (number(1,MAX_STAT) >
	    (GET_DEX(ch) - (equipped ? 0 : 4)))
	{
	    act("$n is jolted and drops $p!  It shatters!", 
		TRUE, ch, temp, 0, TO_ROOM);
	    act("You arm is jolted and $p flies from your hand, *SMASH*",
		TRUE, ch, temp, 0, TO_CHAR);
	    if (equipped)
		temp = unequip_char(ch, equipped);
	    extract_obj(temp);
	    return;
	}
    }
  
    act("$n quaffs $p.", TRUE, ch, temp, 0, TO_ROOM);
    act("You quaff $p which dissolves.",FALSE, ch, temp,0, TO_CHAR);
  
    for (i=1; i<4; i++)
	if (temp->value[i] >= 1)
	{
	    struct spell_info* spell;
	    if(!(spell = spell_by_number(temp->value[i])) ||
	       !spell->spell_pointer)
	    {
		print_log("Illegal Potion Spell: %ld on %s",
			  temp->value[i], OBJ_NAME(temp));
	    }
	    else if(!IS_SET(temp->extra_flags, ITEM_MAGIC) ||
		    !check_nomagic(ch))
	    {
		(*spell->spell_pointer)((byte) temp->value[0],
					ch, "", SPELL_TYPE_POTION, ch, temp);
	    }
	}
  
    if (equipped)
	temp = unequip_char(ch, equipped);
  
    extract_obj(temp);
}


void do_recite(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_INPUT_LENGTH];
    struct obj_data *scroll, *obj;
    struct char_data *victim;
    int i, bits, equipped;
    struct spell_info* spell;
  
    equipped = FALSE;
    obj = 0;
    victim = 0;

    if (!ch->skills)
	return;

    if(check_soundproof(ch))
    {
      send_to_char("It's way to quiet here for that.\n\r", ch);
      return;
    }
    
    argument = one_argument(argument,buf);
  
    if (!(scroll = get_obj_in_list_vis(ch,buf,ch->carrying))) {
	scroll = ch->equipment[WEAR_OFFHAND];
	equipped = TRUE;
	if ((scroll==0) || !isname(buf, OBJ_NAME(scroll))) {
	    act("You do not have that item.",FALSE,ch,0,0,TO_CHAR);
	    return;
	}
    }
  
    if (scroll->type_flag!=ITEM_SCROLL)  {
	act("Recite is normally used for scrolls.",FALSE,ch,0,0,TO_CHAR);
	return;
    }
  
    bits = -1;
    for(i = 1 ; i <= 3 ; ++i)
    {
	if(scroll->value[i] < 1)
	    continue;
	if(!(spell = spell_by_number(scroll->value[i])) ||
	   !spell->spell_pointer)
	{
	    print_log("Illegal spell %ld on %s\n",
		      scroll->value[i], OBJ_NAME(scroll));
	}
	else
	    bits &= spell->targets;
    }
    
    if (!HasClass(ch, CLASS_MAGIC_USER) && 
	!HasClass(ch, CLASS_CLERIC) && (!HasClass(ch, CLASS_DRUID)) &&
	(!HasClass(ch, CLASS_PALADIN)) && (!HasClass(ch, CLASS_PSI)) &&
	(!HasClass(ch, CLASS_RANGER)) && !HasClass(ch, CLASS_SHIFTER)) {
	if (scroll->value[1] != SPELL_WORD_OF_RECALL) {
	    send_to_char("You can't understand this...\n\r",ch);
	    return;
	}
    }
  
    if(!spell_target(ch, bits, argument, &victim, &obj))
	return;
  
    act("$n recites $p.", TRUE, ch, scroll, 0, TO_ROOM);
    act("You recite $p which bursts into flame.",FALSE,ch,scroll,0,TO_CHAR);
  
    if(!check_nomagic(ch))
    {
	for (i=1; i<4; i++)
	    if (scroll->value[i] >= 1) {
		struct spell_info* spell;
		if((spell = spell_by_number(scroll->value[i])) &&
		   spell->spell_pointer)
		{
		    if(IS_SET(spell->targets, TAR_VIOLENT) &&
		       check_peaceful(ch, "Impolite magic is banned here.\n\r"))
			continue;
		    (*spell->spell_pointer)((byte) scroll->value[0],
					    ch, "", SPELL_TYPE_SCROLL, victim, obj);
		}
	    }
    }  
    if (equipped)
	scroll = unequip_char(ch, WEAR_OFFHAND);
  
    extract_obj(scroll);
}

void do_use(struct char_data *ch, char *argument, int cmd)
{
  char buf[MAX_INPUT_LENGTH];
  struct char_data *tmp_char;
  struct obj_data *tmp_object, *stick;
  struct spell_info* spell;
  
  argument = one_argument(argument,buf);
  
  if (ch->equipment[WEAR_OFFHAND] == 0 ||
      !isname(buf, OBJ_NAME(ch->equipment[WEAR_OFFHAND]))) {
    act("You do not hold that item in your hand.",FALSE,ch,0,0,TO_CHAR);
    return;
  }
  
  if(RIDDEN(ch))
    return;

  stick = ch->equipment[WEAR_OFFHAND];
  
  if (stick->type_flag == ITEM_STAFF)  {
    act("$n taps $p three times on the ground.",
	TRUE, ch, stick, 0,TO_ROOM);
    act("You tap $p three times on the ground.",
	FALSE,ch, stick, 0,TO_CHAR);

    if(stick->value[2] <= 0)
    {
      send_to_char("The staff seems powerless.\n\r", ch);
      return;
    }
	
    if(!(spell = spell_by_number(stick->value[3])) ||
       !spell->spell_pointer)
    {
	print_log("Illegal Staff Spell: %ld on %s",
	      stick->value[3], OBJ_NAME(stick));
	return;
    }

    if(IS_SET(spell->targets, TAR_VIOLENT) &&
       check_peaceful(ch, "Impolite magic is banned here.\n\r"))
      return;

    if(check_nomagic(ch))
      return;
	
    (*spell->spell_pointer)((byte) stick->value[0],
			    ch, "", SPELL_TYPE_STAFF, 0, 0);

    stick->value[2]--;
  }
  else if (stick->type_flag == ITEM_WAND)
  {
    if(!(spell = spell_by_number(stick->value[3])) ||
       !spell->spell_pointer)
    {
      print_log("Illegal spell %ld on %s\n",
		stick->value[3], OBJ_NAME(stick));
    }

    if(!spell_target(ch, spell->targets, argument,
		     &tmp_char, &tmp_object))
      return;

    if (tmp_char) {
      act("$n points $p at $N.", TRUE, ch, stick, tmp_char, TO_ROOM);
      act("You point $p at $N.",FALSE,ch, stick, tmp_char, TO_CHAR);
      act("$n points $p at you.",TRUE, ch, stick, tmp_char, TO_VICT);
    } else if(tmp_object) {
      act("$n points $p at $P.", TRUE, ch, stick, tmp_object, TO_ROOM);
      act("You point $p at $P.",FALSE,ch, stick, tmp_object, TO_CHAR);
    }

    if (IS_SET(spell->targets, TAR_VIOLENT) &&
	check_peaceful(ch, "Impolite magic is banned here.\n\r"))
      return;
      
    if (stick->value[2] <= 0) /* Is there any charges left? */
    {
      send_to_char("The wand seems powerless.\n\r", ch);
      return;
    }
	
    if(check_nomagic(ch))
      return;
	
    stick->value[2]--;

    (*spell->spell_pointer)((byte) stick->value[0],
			     ch, argument, SPELL_TYPE_WAND,
			     tmp_char, tmp_object);
  }
  else
    send_to_char("Use is normally only for wand's and staff's.\n\r", ch);
}

void do_alias(struct char_data *ch, char *argument, int cmd)
{
    int  num, count;
    char *ptr1, *ptr2;
    char *exclam = "!";

    if(!IS_PC(ch))
    {
	send_to_char("Alias can not be used by monsters.\n\r", ch);
	return;
    }
  
    for(ptr1 = argument; *ptr1 == ' '; ptr1++); /* find first non-blank */

    if(!ch->aliases)
	clear_aliases(ch);
  
    if(*ptr1 == '\0')
    {				/* show alias-list */
	send_to_char("Your aliases:\n\r", ch);

	count = 0;
	for(num = 0; num < MAX_ALIAS_SAVE; num++)
	{
	    if(*((ch->aliases->pattern)[num]) == '!')
		continue;

	    print_ch(ch, "%s: %s\n\r", (ch->aliases->pattern)[num],
		     (ch->aliases->alias)[num]);
	    count ++;
	}
	print_ch(ch, "(%d/%d)\n\r", count, MAX_ALIAS_SAVE);
	return;
    }
    else if(*ptr1 == '!')
    {
	send_to_char("Aliases cannot begin with an !\n\r", ch);
	return;
    }

    for(ptr2 = ptr1; *ptr2 && *ptr2 != ' '; ptr2++); /* Find next blank */
    if(!*ptr2)
    {
	send_to_char("Use unalias <alias> to remove an alias.\n\r", ch);
	return;
    }
    *ptr2 = '\0';
    for(ptr2++; *ptr2 == ' '; ptr2++); /* Find next non-blank */
    if(!*ptr2)
    {
	send_to_char("Use unalias <alias> to remove an alias.\n\r", ch);
	return;
    }

    if((num = search_block(ptr1, (const char**)(ch->aliases->pattern),
			   TRUE)) != -1)
    {				/* alias exists -> replace */
	if(ch->aliases->alias[num])
	    FREE(ch->aliases->alias[num]);
	ch->aliases->alias[num] = str_dup(ptr2);
    }
    else if((num = search_block(exclam, (const char**)(ch->aliases->pattern),
				TRUE))!= -1)
    {
	FREE(ch->aliases->pattern[num]);
	if(ch->aliases->alias[num])
	    FREE(ch->aliases->alias[num]);

	ch->aliases->pattern[num] = str_dup(ptr1);
	ch->aliases->alias[num]   = str_dup(ptr2);
    }
    else
    {
	send_to_char("Sorry, you have to remove another alias !\n\r", ch);
    }
}

void do_unalias(struct char_data *ch, char *argument, int cmd)
{
    int num;
    char buf[MAX_INPUT_LENGTH];

    if(!IS_PC(ch))
    {
	send_to_char("Unalias can not be used by monsters.\n\r", ch);
	return;
    }
  
    if(!ch->aliases)
    {
	send_to_char("You don't have any aliases!\n\r", ch);
	return;
    }
  
    one_argument(argument, buf);
    if(*buf == '\0' || *buf == '!')
	return;

    if((num = search_block(buf, (const char**)(ch->aliases->pattern),
			   TRUE)) == -1)
    {
	send_to_char("You don't have that alias defined !\n\r", ch);
	return;
    }

    FREE(ch->aliases->pattern[num]);
    FREE(ch->aliases->alias[num]);
    ch->aliases->alias[num] = NULL;
    ch->aliases->pattern[num] = str_dup("!");

    return;
}


void Dismount(struct char_data *ch, struct char_data *h, int pos)
{
    MOUNTED(ch) = 0;
    RIDDEN(h) = 0;
    GET_POS(ch) = pos;
}

void do_mount(struct char_data *ch, char *arg, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    int check;
    struct char_data *horse;

    if (cmd == 394 || cmd == 396) {
	only_argument(arg, name);
    
	if (!(horse = get_char_room_vis(ch, name))) {
	    send_to_char("Mount what?\n\r", ch);
	    return;
	}

	if (!IsHumanoid(ch)) {
	    send_to_char("You can't ride things!\n\r", ch);
	    return;
	}
    
	if (IsRideable(horse)) {

	    if (GET_POS(horse) < POSITION_STANDING) {
		send_to_char("Your mount must be standing.\n\r", ch);
		return;
	    }
      
	    if (RIDDEN(horse)) {
		send_to_char("This beast is already ridden.\n\r", ch);
		return;
	    } else if (MOUNTED(ch)) {
		send_to_char("This creature is riding something.  Go find your own horse!\n\r", ch);
		return;
	    }

	    check = MountEgoCheck(ch, horse);
	    if (check > 5) {
		act("$N snarls and attacks!", 
		    FALSE, ch, 0, horse, TO_CHAR);
		act("as $n tries to mount $N, $N attacks $n!",
		    FALSE, ch, 0, horse, TO_NOTVICT);
		WAIT_STATE(ch, PULSE_VIOLENCE);
		hit(horse, ch, TYPE_UNDEFINED);
		return;
	    } else if (check > -1) {
		act("$N moves out of the way, and you fall on your butt.", 
		    FALSE, ch, 0, horse, TO_CHAR);
		act("As $n tries to mount $N, $N moves out of the way.",
		    FALSE, ch, 0, horse, TO_NOTVICT);
		WAIT_STATE(ch, PULSE_VIOLENCE);
		GET_POS(ch) = POSITION_SITTING;
		return;
	    }


	    if (RideCheck(ch, 50)) {
		act("You hop on $N's back.", FALSE, ch, 0, horse, TO_CHAR);
		act("$n hops on $N's back.", FALSE, ch, 0, horse, TO_NOTVICT);
		act("$n hops on your back!", FALSE, ch, 0, horse, TO_VICT);
		MOUNTED(ch) = horse;
		RIDDEN(horse) = ch;
		REMOVE_BIT(ch->affected_by, AFF_SNEAK);
	    } else {
		act("You try to ride $N, but fall on your butt.", 
		    FALSE, ch, 0, horse, TO_CHAR);
		act("$n tries to ride $N, but falls on $s butt.", 
		    FALSE, ch, 0, horse, TO_NOTVICT);
		act("$n tries to ride you, but falls on $s butt.", 
		    FALSE, ch, 0, horse, TO_VICT);
		GET_POS(ch) = POSITION_SITTING;
		WAIT_STATE(ch, PULSE_VIOLENCE*2);
	    }
	} else {
	    send_to_char("You can't ride that!\n\r", ch);
	    return;
	}
    }
    else if(!(horse = MOUNTED(ch)))
    {
	send_to_char("You hop of your hobbyhorse with remarkable agility.\n\r",
		     ch);
    }
    else if (cmd == 395) 
    {
	act("You dismount from $N.", FALSE, ch, 0, horse, TO_CHAR);
	act("$n dismounts from $N.", FALSE, ch, 0, horse, TO_NOTVICT);
	act("$n dismounts from you", FALSE, ch, 0, horse, TO_VICT);
	Dismount(ch, horse, POSITION_STANDING);
	return;
    }
}

/* borrowed from Sloth */
void panic_save(int signo)
{
    static interlock = 0;
    
    struct descriptor_data *i;
    struct char_data *c;
  
    if(interlock++)
    {
	fprintf(stderr, "interlock already set, looping...\n");
	signal(signo, SIG_DFL);
	kill(getpid(), signo);
	kill(getpid(), SIGKILL);
    }
    
    print_log("In panic save...  signo %d", signo);
    rl_dump(0);

    EACH_DESCRIPTOR(d_iter, i)
    {
	if ((i->connected==CON_PLAYING) && 
	    (i->character)&&(IS_PC(i->character)))
	{
	    do_save(i->character,"",0);
	}
    }
    END_ITER(d_iter);

    EACH_CHARACTER(c_iter, c)
    {
	if((IS_PC(c))&&(!c->desc)) {
	    do_save(c,"",0);
	}
    }
    END_AITER(c_iter);
		
    log("BUG BUG BUG BUG BUG BUG BUG BUG");
    kill(getpid(), SIGKILL);
}

void abort(void)
{
    panic_save(-1);
}
