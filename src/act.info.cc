/*************************************************************************
 *  file: act.informative.c , Implementation of commands.  Part of DIKUMUD *
 *  Usage : Informative commands.                                          *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1997/07/24 04:09:52 $
*  $Revision: 1.96 $
 ***************************************************************************/

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <unistd.h>
    
#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "interp.h"
#include "db.h"
#include "spells.h"
#include "limits.h"
#include "race.h"
#include "trap.h"
#include "hash.h"
#include "utility.h"
#include "multiclass.h"
#include "act.h"
#include "constants.h"
#include "modify.h"
#include "skills.h"
#include "fight.h"
#include "cmdtab.h"
#include "spelltab.h"
#include "spell_util.h"
#include "util_str.h"
#include "find.h"
#include "sblock.h"
#include "hero.h"
#include "track.h"
#include "recept.h"
#include "magicutils.h"
#include "utils.h"
#include <sys/time.h>
#include "weather.h"
#include "CGuild.h"

/* external functions we shouldn't have to declare... */
#ifdef __cplusplus
extern "C"
{
#endif
    int strcasecmp(const char*, const char*);
#ifdef __cplusplus
}
#endif

/* intern functions */
void list_obj_to_char(struct obj_data *list,struct char_data *ch, int mode,
		      bool show);
void show_obj_to_char(struct obj_data *object, struct char_data *ch, int mode);
 

/* used for shapeshifter form skill */
int shifter_form_test(int position)
{
  static int test[] =
  {
    WEAR_HANDS, WEAR_FINGER_R, WEAR_FINGER_L, WEAR_WRIST_R, WEAR_WRIST_L,
    WEAR_ONHAND, LOADED, WEAR_OFFHAND, -1
  };
  int i=0;

  while (test[i]>=0) {
    if (position==test[i])
      return (TRUE);
    i++;
  }

  return (FALSE);
}

int shifter_plate_test(int position)
{
  static int test[] =
  {
    WEAR_BODY, WEAR_LEGS, WEAR_ARMS, -1
  };
  int i=0;

  while (test[i]>=0) {
    if (position==test[i])
      return (TRUE);
    i++;
  }

  return (FALSE);
}

void show_form(struct char_data *looker, struct char_data *lookee)
{
    print_ch(looker, "[%2d] %s", WEAR_ONHAND, where[WEAR_ONHAND]);
    switch(lookee->attack_type) {
    case TYPE_PIERCE:
	send_to_char("two huge formed lances\n\r", looker);
	break;
    case TYPE_WHIP:
	send_to_char("a pair of nasty barbed whips\n\r", looker);
	break;
    case TYPE_CLEAVE:
	send_to_char("two wicked looking battle axes\n\r", looker);
	break;
    case TYPE_SLASH:
	send_to_char("two slender formed blades\n\r", looker);
	break;
    case TYPE_CLAW:
	send_to_char("enormous razorsharp formed claws\n\r", looker);
	break;
    default:
	send_to_char("large formed hammers\n\r", looker);
	break;
    }
}

void show_equiped(struct char_data *looker, struct char_data *lookee)
{
  int i, found;

  found=FALSE;
  for (i=0; i<MAX_WEAR; i++) {
    if (i==WEAR_ONHAND && affected_by_spell(lookee, SKILL_FORM)) {
      found=TRUE;
      show_form(looker, lookee);
    }
    else if (shifter_plate_test(i) && affected_by_spell(lookee, SKILL_PLATE)) {
      found=TRUE;
      print_ch(looker, "[%2d] %sformed armor plating\n\r", i, where[i]);
    }
    else if (lookee->equipment[i] && 
	     ((lookee == looker) ||
	      (CAN_SEE_OBJ(looker, lookee->equipment[i]))))
    {
      found=TRUE;
      if (i==WEAR_OFFHAND)
      {
	  if(lookee->equipment[i]->type_flag == ITEM_WEAPON &&
	     lookee->skills &&
	     lookee->skills[SKILL_DUAL_WIELD].learned > 0)
	      print_ch(looker, "[%2d] <wielded offhand>  ", i);
	  else
	      print_ch(looker, "[%2d] <held offhand>     ", i);
      }
      else if(i == WEAR_ONHAND)
      {
	  if(lookee->equipment[i]->type_flag == ITEM_WEAPON)
	      print_ch(looker, "[%2d] <wielded>          ", i);
	  else
	      print_ch(looker, "[%2d] <held onhand>      ", i);
      }
      else
	  print_ch(looker, "[%2d] %s", i, where[i]);
      
      if (CAN_SEE_OBJ(looker, lookee->equipment[i])) {
        show_obj_to_char(lookee->equipment[i], looker,1);
      } else
 	send_to_char("Something\n\r",looker);
    }
  }
  if (!found)
    send_to_char("Nothing\n\r", looker);
}

/* Procedures related to 'look' */
void argument_split_2(char *argument, char *first_arg, char *second_arg)
{
  int look_at, found, begin;
  found = begin = 0;
  
  /* Find first non blank */
  for ( ;*(argument + begin ) == ' ' ; begin++);
  
  /* Find length of first word */
  for (look_at=0; *(argument+begin+look_at) > ' ' ; look_at++)
    
    /* Make all letters lower case, AND copy them to first_arg */
    *(first_arg + look_at) = LOWER(*(argument + begin + look_at));
  *(first_arg + look_at) = '\0';
  begin += look_at;
  
  /* Find first non blank */
  for ( ;*(argument + begin ) == ' ' ; begin++);
  
  /* Find length of second word */
  for ( look_at=0; *(argument+begin+look_at)> ' ' ; look_at++)
    
    /* Make all letters lower case, AND copy them to second_arg */
    *(second_arg + look_at) = LOWER(*(argument + begin + look_at));
  *(second_arg + look_at)='\0';
  begin += look_at;
}

struct obj_data *get_object_in_equip_vis(struct char_data *ch,
       		 const char *arg, struct obj_data *equipment[], int *j)
{
  for ((*j) = 0; (*j) < MAX_WEAR ; (*j)++)
    if (equipment[(*j)])
      if (CAN_SEE_OBJ(ch,equipment[(*j)]))
	if (isname(arg, OBJ_NAME(equipment[(*j)])))
	  return(equipment[(*j)]);
  
  return (0);
}

char *find_ex_description(char *word, struct extra_descr_data *list)
{
    struct extra_descr_data *i;
  
    for (i = list; i; i = i->next)
	if (isname(word, ss_data(i->keyword)))
	    return ss_data(i->description);
  
    return(0);
}


void show_obj_to_char(struct obj_data *object, struct char_data *ch, int mode)
{
    char buffer[MAX_STRING_LENGTH] = "\0";
  
    if ((mode == 0) && OBJ_DESC(object))
	strcpy(buffer, OBJ_DESC(object));
    else if (OBJ_SHORT(object) && ((mode == 1) || (mode == 2) ||
				   (mode==3) || (mode == 4))) 
	strcpy(buffer,OBJ_SHORT(object));
    else if (mode == 5) {
	if (object->type_flag == ITEM_NOTE)  	{
	    if (*OBJ_ACTION(object))
	    {
		strcpy(buffer, "There is something written upon it:\n\r\n\r");
		strcat(buffer, OBJ_ACTION(object));
	    }  else {
		strcpy(buffer, "It's blank.");
	    }
	} else if((object->type_flag != ITEM_DRINKCON)) {
	    strcpy(buffer,"You see nothing special..");
	}  else  {		/* ITEM_TYPE == ITEM_DRINKCON */
	    strcpy(buffer, "It looks like a drink container.");
	}
    }

    for(char* end = buffer + strlen(buffer) - 1 ;
	*end == '\n' || *end == '\r' ;
	*end-- = 0)
	;

    if (mode != 3) { 
	if (IS_OBJ_STAT(object,ITEM_INVISIBLE))
	    strcat(buffer," (invisible)");
	if(IS_AFFECTED(ch, AFF_SENSE_AURA))
	{
	    if (IS_SET(object->rest_flags, REST_ANTI_GOOD))
		strcat(buffer," (dark aura)");
	    if (IS_SET(object->rest_flags, REST_ANTI_EVIL))
		strcat(buffer," (light aura)");
	    if (IS_OBJ_STAT(object,ITEM_MAGIC))
		strcat(buffer," (blue aura)");
	}
	if (IS_OBJ_STAT(object,ITEM_GLOW))
	    strcat(buffer," (glowing)");
	if (IS_OBJ_STAT(object,ITEM_HUM))
	    strcat(buffer," (humming)");
	if (object->type_flag == ITEM_ARMOR) {
	    if (object->value[0] <
		(object->value[1] / 4)) {
		strcat(buffer, " (falling apart)");
	    } else if (object->value[0] < 
		       (object->value[1] / 3)) {
		strcat(buffer, " (much repair)");
	    } else if (object->value[0] < 
		       (object->value[1] / 2)) {
		strcat(buffer, " (fair condition)");
	    } else if  (object->value[0] < 
			object->value[1]) {
		strcat(buffer, " (good condition)");
	    } else {
		strcat(buffer, " (excellent condition)");
	    }
	}
    }
  
    strcat(buffer, "\n\r");
    page_string(ch->desc, buffer, 1);
}

void show_mult_obj_to_char(struct obj_data *object, struct char_data *ch,
			   int mode, int num)
{
    char buffer[MAX_STRING_LENGTH] = "\0";
    char tmp[10] = "\0";
  
    if ((mode == 0) && OBJ_DESC(object))
	strcpy(buffer,OBJ_DESC(object));
    else if (OBJ_SHORT(object) && ((mode == 1) || (mode == 2) ||
				   (mode==3) || (mode == 4))) 
	strcpy(buffer,OBJ_SHORT(object));
    else if (mode == 5) {
	if (object->type_flag == ITEM_NOTE)
	{
	    if (*OBJ_ACTION(object))
	    {
		strcpy(buffer, "There is something written upon it:\n\r\n\r");
		strcat(buffer, OBJ_ACTION(object));
		page_string(ch->desc, buffer, 1);
	    }  else
		act("It's blank.", FALSE, ch,0,0,TO_CHAR);
	    return;
	} else if((object->type_flag != ITEM_DRINKCON)) {
	    strcpy(buffer,"You see nothing special..");
	}  else  {		/* ITEM_TYPE == ITEM_DRINKCON */
	    strcpy(buffer, "It looks like a drink container.");
	}
    }
  
    for(char* end = buffer + strlen(buffer) - 1 ;
	*end == '\n' || *end == '\r' ;
	*end-- = 0)
	;

    if (mode != 3) { 
	if (IS_OBJ_STAT(object,ITEM_INVISIBLE))
	    strcat(buffer," (invisible)");
	if(IS_AFFECTED(ch, AFF_SENSE_AURA))
	{
	    if (IS_SET(object->rest_flags, REST_ANTI_GOOD))
		strcat(buffer," (dark aura)");
	    if (IS_SET(object->rest_flags, REST_ANTI_EVIL))
		strcat(buffer," (light aura)");
	    if (IS_OBJ_STAT(object,ITEM_MAGIC))
		strcat(buffer," (blue aura)");
	}
	if (IS_OBJ_STAT(object,ITEM_GLOW))
	    strcat(buffer," (glowing)");
	if (IS_OBJ_STAT(object,ITEM_HUM))
	    strcat(buffer," (humming)");
    }
  
    if (num>1) {
	sprintf(tmp,"[%d]", num);
	strcat(buffer, tmp);
    }
    strcat(buffer, "\n\r");
    page_string(ch->desc, buffer, 1);
}

void list_obj_in_room(struct obj_data *list, struct char_data *ch)
{
  struct obj_data *i, *cond_ptr[50];
  int Inventory_Num = 1, num;
  int k, cond_top, cond_tot[50], found=FALSE;
  
  cond_top = 0; 
  
  for (i=list; i; i = i->next_content) {
    if (CAN_SEE_OBJ(ch, i)) {
      if (cond_top< 50) {
	found = FALSE;
	for (k=0;(k<cond_top&& !found);k++) {
	  if (cond_top>0) {
	    if ((i->item_number == cond_ptr[k]->item_number) &&
		(OBJ_DESC(i) && OBJ_DESC(cond_ptr[k]) &&
		 !strcmp(OBJ_DESC(i),OBJ_DESC(cond_ptr[k])))){
	      cond_tot[k] += 1;
	      found=TRUE;
	    }
	  }          
	}
	if (!found) {
	  cond_ptr[cond_top] = i;
	  cond_tot[cond_top] = 1;
	  cond_top+=1;
	}
      } else {
	if ((ITEM_TYPE(i) == ITEM_TRAP) || (GET_TRAP_CHARGES(i) > 0)) {
       	  num = number(1,100);
       	  if (ch->skills && num < ch->skills[SKILL_SEARCH].learned/10)
	    show_obj_to_char(i,ch,0);
        } else {
	  show_obj_to_char(i,ch,0);	  
	}
      }
    }
  }
  
  if (cond_top) {
    for (k=0; k<cond_top; k++) {
      if ((ITEM_TYPE(cond_ptr[k]) == ITEM_TRAP) && 
	  (GET_TRAP_CHARGES(cond_ptr[k]) > 0)) {
	num = number(1,100);
	if (ch->skills && num < ch->skills[SKILL_SEARCH].learned/10)
	  if (cond_tot[k] > 1) {
	    print_ch(ch, "[%2d] ",Inventory_Num++);
	    show_mult_obj_to_char(cond_ptr[k],ch,0,cond_tot[k]);
	  } else {
	    show_obj_to_char(cond_ptr[k],ch,0);
	  }
      } else {
	if (cond_tot[k] > 1) {
	  print_ch(ch, "[%2d] ",Inventory_Num++);
	  show_mult_obj_to_char(cond_ptr[k],ch,0,cond_tot[k]);
	} else {
	  show_obj_to_char(cond_ptr[k],ch,0);
	}
      }
    }
  }
}

void list_obj_in_heap(struct obj_data *list, struct char_data *ch)
{
  struct obj_data *i, *cond_ptr[50];
  int k, cond_top, cond_tot[50], found=FALSE;  
  
  int Num_Inventory = 1;
  cond_top = 0; 
  
  for (i=list; i; i = i->next_content) {
    if (CAN_SEE_OBJ(ch, i)) {
      if (cond_top< 50) {
	found = FALSE;
        for (k=0;(k<cond_top&& !found);k++) {
          if (cond_top>0) {
            if ((i->item_number == cond_ptr[k]->item_number) &&
		(OBJ_SHORT(i) && OBJ_SHORT(cond_ptr[k]) &&
		 (!strcmp(OBJ_SHORT(i),OBJ_SHORT(cond_ptr[k]))))){
	      cond_tot[k] += 1;
	      found=TRUE;
	    }
	  }        
	}
	if (!found) {
	  cond_ptr[cond_top] = i;
	  cond_tot[cond_top] = 1;
	  cond_top+=1;
	}
      } else {
	show_obj_to_char(i,ch,2);
      }
    }
  }
  
  if (cond_top) {
    for (k=0; k<cond_top; k++) {
      print_ch(ch, "[%2d] ",Num_Inventory++);
      if (cond_tot[k] > 1) {
	Num_Inventory += cond_tot[k] - 1;
	show_mult_obj_to_char(cond_ptr[k],ch,2,cond_tot[k]);
      } else {
	show_obj_to_char(cond_ptr[k],ch,2);
      }	
    }
  }
}

void list_obj_to_char(struct obj_data *list,struct char_data *ch, int mode, 
		      bool show) {
  int Num_In_Bag = 1;
  struct obj_data *i;
  bool found;
  
  found = FALSE;
  for ( i = list ; i ; i = i->next_content ) { 
    if (CAN_SEE_OBJ(ch,i)) {
      print_ch(ch, "[%2d] ",Num_In_Bag++);
      show_obj_to_char(i, ch, mode);
      found = TRUE;
    }    
  }  
  if ((! found) && (show)) send_to_char("Nothing\n\r", ch);
}



void show_char_to_char(struct char_data *i,
		       struct char_data *ch,
		       int mode,
		       int num)
{
    char buffer[MAX_STRING_LENGTH], buf[80];
    int found = FALSE, percent;
    struct obj_data *tmp_obj;
  
    if (mode == 0) 
    {
	if(!CAN_SEE(ch, i))
	{
	    if(IS_AFFECTED(ch, AFF_SENSE_LIFE) && !GET_INVIS_LEV(i))
	    {
		if(num > 1)
		    send_to_char("You sense hidden life forms.\n\r", ch);
		else
		    send_to_char("You sense a hidden life form.\n\r", ch);
	    }
	    return;
	}
    
	if(!PERL(i) || GET_POS(i) != i->default_pos)
	{
	    if (!IS_NPC(i)) 
	    {
		strcpy(buffer, GET_NAME(i));
		strcat(buffer, " ");
		if (GET_TITLE(i)) /* strcat barfs on NULL */
		    strcat(buffer, GET_TITLE(i));
	    }
	    else
	    {
		strcpy(buffer, GET_NAME(i));
		*buffer = toupper(*buffer);
	    }
      
	    switch(GET_POS(i)) 
	    {
	    case POSITION_STUNNED: 
		strcat(buffer," is lying here, stunned.");
		break;
	    case POSITION_INCAP: 
		strcat(buffer," is lying here, incapacitated.");
		break;
	    case POSITION_MORTALLYW: 
		strcat(buffer," is lying here, mortally wounded.");
		break;
	    case POSITION_DEAD: 
		strcat(buffer," is lying here, almost dead.");
		break;
	    case POSITION_STANDING:
                if(IS_AFFECTED(i, AFF_FLYING))
		    strcat(buffer," is hovering here.");
                else 
		    strcat(buffer," is standing here.");
		break;
	    case POSITION_SITTING:
                if(IS_AFFECTED(i, AFF_FLYING))
		    strcat(buffer," is hovering here in an invisible chair.");
                else 
		    strcat(buffer," is sitting here.");
		break;
	    case POSITION_RESTING: 
	        if(IS_AFFECTED(i, AFF_FLYING))
		    strcat(buffer," is hovering here, resting.");
                else
		    strcat(buffer," is resting here.");
		break;
	    case POSITION_SLEEPING:
                if(IS_AFFECTED(i, AFF_FLYING))
		    strcat(buffer," is hovering here, sleeping.");
                else 
		    strcat(buffer," is sleeping here.");
		break;
	    default:
		strcat(buffer," is floating here.");
		break;
	    }

	    if (num > 1) 
	    {
		char	tmp[32];
		
		sprintf(tmp, " [%d]", num);
		strcat(buffer, tmp);
	    }
	}
	else
	{			/* npc with long */
	    char*	ptr;
	    
	    strcpy(buffer, ss_data(i->long_descr));

	    for(ptr = buffer + strlen(buffer) - 1 ; ptr > buffer ; --ptr)
		if(*ptr != '\r' && *ptr != '\n' && *ptr != ' ')
		    break;
	    *++ptr = 0;
	    
	    if(num > 1)
	    {
		sprintf(ptr, " [%d]", num);
	    }
	}
    
	if(IS_AFFECTED(ch, AFF_SENSE_AURA))
	{
	    if(IS_EVIL(i))
		strcat(buffer," (dark aura)");
	    else if(IS_GOOD(i))
		strcat(buffer," (light aura)");
	}
	if ( IS_AFFECTED(i,AFF_INVISIBLE))
	    strcat(buffer," (invisible)");
	if ( IS_SET(i->mob_act, ACT_POLYSELF))
	    strcat(buffer," (polymorphed)");
	if ((!(i->desc)) && (!IS_NPC(i)))
	    strcat(buffer," (linkdead)");
	if ( IS_AFFECTED(i,AFF_HIDE))
	    strcat(buffer," (hidden)");
	if ( IS_AFFECTED(i,AFF_CHARM))
	    strcat(buffer," (charmed)");
	if ( i->invis_level > 0 && IS_IMMORTAL(ch))
	{  
	    sprintf(buf, " (I: %d)", i->invis_level);
	    strcat(buffer, buf);
	}   
	if(IS_AFK(i))
	    strcat(buffer, " (AFK)");
	if(IS_WRITING(i))
	    strcat(buffer, " (WRITING)");
	strcat(buffer, "\n\r");
	send_to_char(buffer, ch);
	
	if (IS_SET(i->mob_act, ACT_IT))
	    act("$n is IT!", FALSE, i, 0, ch, TO_VICT);
	if (IS_AFFECTED(i,AFF_SANCTUARY))
	    act("     $n glows with a bright light.", 
		FALSE, i, 0, ch, TO_VICT);
	if (affected_by_spell(i, SPELL_FIRESHIELD) || 
	    IS_AFFECTED(i,AFF_FIRESHIELD)) 
	    act("     $n is shrouded in flame.", FALSE, i, 0, ch, TO_VICT);
        if (IS_AFFECTED(i, AFF_ILLUSION))
            act("     $n flickers in and out of existence.",
		FALSE,i,0,ch,TO_VICT);
        if (affected_by_spell(i, SPELL_WEB))
            act("     $n is struggling in a mass of sticky webbing!",
		FALSE,i,0,ch,TO_VICT);

    }
    else if (mode == 1)		/* Show a character to another */
    {
	if(!CAN_SEE(ch, i))
	{
	    send_to_char("You do not see that here.\n\r", ch);
	    return;
	}

	if (i->description)
	    send_to_char(ss_data(i->description), ch);
	else {
	    act("You see nothing special about $m.", FALSE, i, 0, ch, TO_VICT);
	}

	if (MOUNTED(i)) 
	{
	    sprintf(buffer,"$n is mounted on %s.", PERS(MOUNTED(i), ch));
	    act(buffer, FALSE, i, 0, ch, TO_VICT);
	}
    
	if (RIDDEN(i)) 
	{
	    sprintf(buffer,"$n is ridden by %s.", PERS(RIDDEN(i), ch));
	    act(buffer, FALSE, i, 0, ch, TO_VICT);
	}

    
	if (GET_MAX_HIT(i) > 0)
	    percent = (100*GET_HIT(i))/GET_MAX_HIT(i);
	else
	    percent = -1;	/* How could MAX_HIT be < 1?? */
    
	strcpy(buffer, PERS(i, ch));
    
	if (percent >= 100)
	    strcat(buffer, " is in top form.\n\r");
	else if (percent >= 75)
	    strcat(buffer, " is barely scratched.\n\r");
	else if (percent >= 50)
	    strcat(buffer, " is weakening.\n\r");
	else if (percent >= 40)
	    strcat(buffer, " is wounded.\n\r");
	else if (percent >= 30)
	    strcat(buffer, " looks seriously injured.\n\r");
	else if (percent >= 25)
	    strcat(buffer, " looks very bad.\n\r");
	else if (percent >= 0)
	    strcat(buffer, " is in awful condition.\n\r");
	else
	    strcat(buffer, " is about to be welcomed to DIKU!!\n\r");
    
	send_to_char(buffer, ch);
    
        act("$n is using:", FALSE, i, 0, ch, TO_VICT);
        show_equiped(ch, i);
	if (HasClass(ch, CLASS_THIEF) && (ch != i) &&
	    (!IS_IMMORTAL(ch)))
	{
	    found = FALSE;
	    send_to_char
		("\n\rYou attempt to peek at the inventory:\n\r", ch);
	    for(tmp_obj = i->carrying; tmp_obj; 
		tmp_obj = tmp_obj->next_content) {
		if (CAN_SEE_OBJ(ch, tmp_obj) && 
		    (number(0,GET_MAX_LEVEL(i)) < GET_MAX_LEVEL(ch))) {
		    show_obj_to_char(tmp_obj, ch, 1);
		    found = TRUE;
		}
	    }
	    if (!found)
		send_to_char("You can't see anything.\n\r", ch);
	} else if (IS_IMMORTAL(ch)) {
	    send_to_char("Inventory:\n\r",ch);
	    for(tmp_obj = i->carrying; tmp_obj; 
		tmp_obj = tmp_obj->next_content) {
		show_obj_to_char(tmp_obj, ch, 1);
		found = TRUE;
	    }
	    if (!found) {
		send_to_char("Nothing\n\r",ch);
	    }
	}
    
    } else if (mode == 2) {
    
	/* Lists inventory */
	act("$n is carrying:", FALSE, i, 0, ch, TO_VICT);
	list_obj_in_heap(i->carrying,ch);
    }
}


void list_char_in_room(struct char_data *list, struct char_data *ch)
{
    struct char_data *i, *cond_ptr[50];
    int k, cond_top, cond_tot[50], found=FALSE;  
  
    cond_top = 0; 
  
    for (i=list; i; i = i->next_in_room) {
	if (ch!=i && !RIDDEN(i) &&
	    (CAN_SEE(ch, i) ||
	     (IS_AFFECTED(i, AFF_HIDE) && IS_AFFECTED(ch, AFF_SENSE_LIFE))))
	{
	    if ((cond_top< 50) && !MOUNTED(i) && !IS_PC(i))
	    {
		found = FALSE;
		for (k=0;(k<cond_top&& !found);k++) {
		    if (i->nr == cond_ptr[k]->nr &&
			(GET_POS(i) == GET_POS(cond_ptr[k])) &&
			(i->affected_by==cond_ptr[k]->affected_by) &&
			(i->fighting == cond_ptr[k]->fighting) &&
			!strcmp(GET_NAME(i), GET_NAME(cond_ptr[k])))
		    {
			cond_tot[k] += 1;
			found=TRUE;
		    }
		}
		if (!found) {
		    cond_ptr[cond_top] = i;
		    cond_tot[cond_top] = 1;
		    cond_top+=1;
		}
	    } else {
		show_char_to_char(i,ch,0,1);
	    }
	}
    }
  
    if (cond_top) {
	for (k=0; k<cond_top; k++) {
	    if (cond_tot[k] > 1) {
		show_char_to_char(cond_ptr[k],ch,0,cond_tot[k]);
	    } else {
		show_char_to_char(cond_ptr[k],ch,0,1);
	    }
	}
    }
}


void list_char_to_char(struct char_data *list, struct char_data *ch, int)
{
    struct char_data *i;
  
    for (i = list; i ; i = i->next_in_room) {
	if(ch != i)
	    show_char_to_char(i, ch, 0, 1);
    } 
}




int can_see_linear(struct char_data *ch, struct char_data *targ, int *rng, int *dr) 
{
   int i, rm, max_range = 6, range = 0;
   struct char_data *spud;

   for (i=0;i<6;i++) {
      rm = ch->in_room;
      range = 0;
      while (range<max_range) {
         range++;
         if (clearpath(ch, rm,i)) {
            rm = real_roomp(rm)->dir_option[i]->to_room; 
            for (spud=real_roomp(rm)->people;spud;spud=spud->next_in_room) {
               if ((spud==targ)&&(CAN_SEE(ch,spud))) {
                  *rng = range;
                  *dr = i;
                  return i;
               }
            }
         }
      } 
   } 
   return -1;
}

struct char_data *get_char_linear(struct char_data *ch, const char *arg,
				  int *rf, int *df)
/* Returns direction if can see, -1 if not */
{
   int i, rm, max_range = 6, range = 0, n, n_sofar = 0;
   struct char_data *spud;
   char *tmp, tmpname[MAX_STRING_LENGTH];
 
   strcpy(tmpname, arg);
   tmp = tmpname; 
   if (!(n = get_number(&tmp))) return NULL;

   /* This routine counts folks in your room */
   rm = ch->in_room;
   i = 0;
   range = 0;
   for (spud=real_roomp(rm)->people;spud;spud=spud->next_in_room) {
      if ((isname(tmp, GET_IDENT(spud)))&&(CAN_SEE(ch,spud))) {
         n_sofar++;
         if (n_sofar==n) {
            *rf = range;
            *df = i;
            return spud;
         }
      }
   }
  
   for (i=0;i<6;i++) {
      rm = ch->in_room;
      range = 0;
      while (range<max_range) {
         range++;
         if (clearpath(ch, rm,i)) {
            rm = real_roomp(rm)->dir_option[i]->to_room; 
            for (spud=real_roomp(rm)->people;spud;spud=spud->next_in_room) {
               if ((isname(tmp, GET_IDENT(spud)))&&(CAN_SEE(ch,spud))) {
                  n_sofar++;
                  if (n_sofar==n) {
                     *rf = range;
                     *df = i;
                     return spud;
                  }
               }
            }
         } else {
            range = max_range+1;
         } 
      }    
   }
   return NULL;
}
		
void do_scan(struct char_data *ch, char *argument, int)
{
    char *rng_desc[] = {
	"right here",
	"immediately",
	"nearby",
	"a ways",
	"a ways",
	"far",
	"far",
	"very far",
	"over yonder"};
    char arg1[MAX_STRING_LENGTH], arg2[MAX_STRING_LENGTH];
    int sd, smin, smax, swt, i, max_range = 6, range, rm, nfnd;
    struct char_data *spud;

    argument_split_2(argument,arg1,arg2);
    sd = search_block(arg1, dirs, FALSE);
    if (sd==-1) {
	smin = 0;
	smax = 5;
	swt = 3;
	act("$n peers intently all around.", FALSE, ch, 0, 0, TO_ROOM);
	send_to_char("You peer intently all around, and see :\n\r", ch);
    } else {
	smin = sd;
	smax = sd;
	swt = 1;
	act("$n peers intently $T.", 
	    FALSE, ch, 0, (void*) dir_desc[sd], TO_ROOM);
	print_ch(ch, "You peer intently %s, and see :\n\r", dir_desc[sd]);
    } 

    nfnd = 0;
    /* Check in room first */
    for (spud=real_roomp(ch->in_room)->people;spud;spud=spud->next_in_room) {
	if (spud!=ch && CAN_SEE(ch, spud)) {
	    print_ch(ch, "%30s : right here\n\r", GET_NAME(spud));
	    nfnd++;
	}
    }
    for (i=smin;i<=smax;i++) {
	rm = ch->in_room;
	range = 0;
	while (range<max_range) {
	    range++;
	    if (clearpath(ch, rm,i)) {
		rm = real_roomp(rm)->dir_option[i]->to_room;
		for (spud=real_roomp(rm)->people;spud;spud=spud->next_in_room) {
		    if (spud!=ch && CAN_SEE(ch, spud)) {
			print_ch(ch,"%30s : %s %s\n\r",
				 GET_NAME(spud),rng_desc[range],dir_desc[i]);
			nfnd++;
		    }
		}
	    } else {
		range = max_range + 1;
	    }
	}
    }
    if (nfnd==0) send_to_char("Absolutely no-one anywhere\n\r",ch);
    WAIT_STATE(ch,swt);
}

void do_farlook(struct char_data *ch, char *argument, int)
{
   struct char_data *targ;
   char arg1[MAX_STRING_LENGTH];
   char *rng_desc[] = {
      "Immediately",
      "Immediately",
      "Nearby",
      "A ways",
      "A ways",
      "Far",
      "Far",
      "Very far",
      "Farther then a breadbox"};
   int rng, dr;

   only_argument(argument,arg1);
   targ = get_char_linear(ch,arg1,&rng,&dr);
   if (!targ) 
       send_to_char("You peer around, but can't find anyone of that description.\n\r",ch);
   else if(rng == 0) 
       print_ch(ch, "%s is here in the room with you.\n", GET_NAME(targ));
   else
       print_ch(ch, "%s %s, you spot %s.\n",
		rng_desc[rng],dir_desc[dr],GET_NAME(targ));
}

void do_look(struct char_data *ch, char *argument, int)
{
  char buffer[MAX_STRING_LENGTH];
  char arg1[MAX_STRING_LENGTH];
  char arg2[MAX_STRING_LENGTH];
  char buf[256];
  int keyword_no;
  int j, bits, temp;
  int numberofexits=0;
  int door;
  struct room_data *rp;
  struct obj_data *tmp_object, *found_object;
  struct char_data *tmp_char;
  struct room_direction_data	*exitdata;
  char *tmp_desc;
  
  if (!ch->desc)
    return;

  rp = real_roomp(ch->in_room);
  
  if (GET_POS(ch) < POSITION_SLEEPING)
    send_to_char("You can't see anything but stars!\n\r", ch);
  else if (GET_POS(ch) == POSITION_SLEEPING)
    send_to_char("You can't see anything, you're sleeping!\n\r", ch);
  else if ( IS_AFFECTED(ch, AFF_BLIND) )
    send_to_char("You can't see a damn thing, you're blinded!\n\r", ch);
  else if (IS_DARK(ch->in_room) && !IS_IMMORTAL(ch) && 
	   !IS_AFFECTED(ch, AFF_GREAT_SIGHT)
	   && !IS_AFFECTED(ch, AFF_TRUE_SIGHT)) {
    send_to_char("It is very dark in here...\n\r", ch);
    if (IS_AFFECTED(ch, AFF_INFRAVISION)) {
      list_char_in_room(rp->people, ch);
    }
  } else {

    only_argument(argument, arg1);

    if(!strn_cmp(arg1, "at ", 3))
    {
      only_argument(argument+3, arg2);
      keyword_no = 7;
    }
    else if(!strn_cmp(arg1, "in ", 3))
    {
      only_argument(argument+3, arg2);
      keyword_no = 6;
    }
    else if(!str_cmp(arg1, "room"))
    {
      keyword_no = 9;
    }
    else if(!*arg1)
    {
      keyword_no = 8;
    }
    else
    {
      keyword_no = search_block(arg1, dirs, FALSE);
    }

    if (keyword_no == -1) {
      keyword_no = 7;
      only_argument(argument, arg2);
    }
    

    tmp_object = 0;
    tmp_char	 = 0;
    tmp_desc	 = 0;
    
    switch(keyword_no) {
      /* look <dir> */
    case 0 :
    case 1 :
    case 2 : 
    case 3 : 
    case 4 :
    case 5 : {   
      struct room_direction_data	*exitp;
      exitp = EXIT(rp, keyword_no);
      if (exitp) {
	if (exitp->general_description) {
	  send_to_char(exitp-> general_description, ch);
	  send_to_char("\n\r", ch);
	} else {
	  send_to_char("You see nothing special.\n\r", ch);
	}
	
	if (IS_SET(exitp->exit_info, EX_CLOSED) && 
	    (exitp->keyword)) {
	  if (!IS_SET(exitp->exit_info, EX_SECRET)) {
	      print_ch(ch, "The %s is closed.\n\r", 
		       fname(exitp->keyword));
	  } 
	} else {
	  if (IS_SET(exitp->exit_info, EX_ISDOOR) &&
	      exitp->keyword) {
	      print_ch(ch, "The %s is open.\n\r",
		       fname(exitp->keyword));
	  }
	}
      } else {
	send_to_char("You see nothing special.\n\r", ch);
      }
      if (IS_IMMORTAL(ch) || IS_AFFECTED(ch, AFF_GREAT_SIGHT)) {
	struct room_data	*rp;
	print_ch(ch, "You look %swards.\n\r", dirs[keyword_no]);
	if (!exitp || !exitp->to_room) {
	  send_to_char("You see nothing special.",ch);
	  return;
	}
	rp = real_roomp(exitp->to_room);
	if (!rp) {
	  send_to_char("You see swirling chaos.\n\r", ch);
	  print_slog("Character is in room %ld with FAULTY exits!",
		      ch->in_room);
	} else if(exitp) {
	  sprintf(buffer, "%ld look", exitp->to_room);
	  do_at(ch, buffer, 0);
	} else {
	  send_to_char("You see nothing special.\n\r", ch);
	}
      }
    }
      break;
      
      /* look 'in'	*/
    case 6: {
      if (*arg2) {
	/* Item carried */
	bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM |
			    FIND_OBJ_EQUIP, ch, &tmp_char, &tmp_object);
	
	if (bits) {		/* Found something */
	  if (GET_ITEM_TYPE(tmp_object)== ITEM_DRINKCON) 	{
	    if (tmp_object->value[1] <= 0) {
	      act("It is empty.", FALSE, ch, 0, 0, TO_CHAR);
	    } else {
	      temp=((tmp_object->value[1]*3)/tmp_object->value[0]);
	      print_ch(ch,"It's %sfull of a %s liquid.\n\r",
		       fullness[temp],color_liquid[tmp_object->value[2]]);
	    }
	  } else if (GET_ITEM_TYPE(tmp_object) == ITEM_CONTAINER) {
	    if (!IS_SET(tmp_object->value[1],CONT_CLOSED)) {
	      send_to_char(fname(OBJ_NAME(tmp_object)), ch);
	      switch (bits) {
	      case FIND_OBJ_INV :
		send_to_char(" (carried) : \n\r", ch);
		break;
	      case FIND_OBJ_ROOM :
		send_to_char(" (here) : \n\r", ch);
		break;
	      case FIND_OBJ_EQUIP :
		send_to_char(" (used) : \n\r", ch);
		break;
	      }
	      list_obj_in_heap(tmp_object->contains, ch);
	    } else
	      send_to_char("It is closed.\n\r", ch);
	  } else {
	    send_to_char("That is not a container.\n\r", ch);
	  }
	} else {		/* wrong argument */
	  send_to_char("You do not see that item here.\n\r", ch);
	}
      } else {			/* no argument */
	send_to_char("Look in what?!\n\r", ch);
      }
    }
      break;
      
      /* look 'at'	*/
    case 7 : {
      if (*arg2) {
	bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM |
			    FIND_OBJ_EQUIP | FIND_CHAR_ROOM, 
			    ch, &tmp_char, &found_object);
	if (tmp_char) {
	  show_char_to_char(tmp_char, ch, 1, 1);
	  if (ch != tmp_char) {
	    act("$n looks at you.", TRUE, ch, 0, tmp_char, TO_VICT);
	    act("$n looks at $N.", TRUE, ch, 0, tmp_char, TO_NOTVICT);
	  }
	  return;
	}
	/* 
	   Search for Extra Descriptions in room and items 
	   */
	
	/* Extra description in room?? */
	tmp_desc = find_ex_description(arg2, 
					 rp->ex_description);
	  if (tmp_desc) {
	    page_string(ch->desc, tmp_desc, 1);
	    return; 
	  }
	
	/* extra descriptions in items */
	
	/* Equipment Used */
	  for (j = 0; j< MAX_WEAR ; j++) {
	    if (ch->equipment[j] && CAN_SEE_OBJ(ch,ch->equipment[j])) {
		tmp_desc = find_ex_description(arg2, 
				       ch->equipment[j]->ex_description);
		if (tmp_desc) {
		  page_string(ch->desc, tmp_desc, 1);
		  return;
		}
	    }
	  }

	/* In inventory */
	  for(tmp_object = ch->carrying; 
	      tmp_object ; 
	      tmp_object = tmp_object->next_content) {
	    if (CAN_SEE_OBJ(ch, tmp_object)) {
	      tmp_desc = find_ex_description(arg2, 
					     tmp_object->ex_description);
	      if (tmp_desc) {
		page_string(ch->desc, tmp_desc, 1);
		return;
	      }
	    }
	  }

	/* Object In room */
	  for(tmp_object = rp->contents; 
	      tmp_object ; 
	      tmp_object = tmp_object->next_content) {
	    if (CAN_SEE_OBJ(ch, tmp_object)) {
	      tmp_desc = find_ex_description(arg2, 
					     tmp_object->ex_description);
	      if (tmp_desc) {
		page_string(ch->desc, tmp_desc, 1);
		return;
	      }
	    }
	  }

	/* wrong argument */
	if (bits) {		/* If an object was found */
	    show_obj_to_char(found_object, ch, 5); 
	  /* Find hum, glow etc */
	} else {
	  send_to_char("You do not see that here.\n\r", ch);
	}
      } else {
	/* no argument */	
	send_to_char("Look at what?\n\r", ch);
      }
    }
      break;
      
      /* look ''		*/ 
    case 8 : {
      send_to_char(rp->name, ch);
      if (IS_IMMORTAL(ch)) {
	print_ch(ch, " [%d]\n\r", rp->number); /* rm #'s */
        print_ch(ch, "Sector: %s\n\r", sector_types[rp->sector_type]);
        send_to_char("Roomflags: ",ch);
	sprintbit((long) rp->room_flags, room_bits, buf);
	send_to_char(buf, ch);
      }
      send_to_char("\n\r", ch);
      if (!IS_SET(ch->flags, PLR_BRIEF))
	send_to_char(rp->description, ch);

      if(IS_SET(ch->flags, PLR_AUTOEXIT))
      {
	*buf = '\0';
	for (door = 0; door <= 5; door++) {
	  exitdata = EXIT(rp,door);
	  if (exitdata) {
	    if (exitdata->to_room != NOWHERE &&
		(!IS_SET(exitdata->exit_info, EX_SECRET) ||
		 !IS_SET(exitdata->exit_info, EX_CLOSED)))
	    {
		if(numberofexits++ == 0)
		    print_ch(ch, "%sExits:", UseColor(ch, ANSI_ORANGE));
		    
		print_ch(ch, "  %s%s", 
			 dirs[door],
			 IS_SET(exitdata->exit_info, EX_CLOSED)
			     ? " (closed)" : "");
	    }
	  }
	}
	send_to_char("\n\r", ch);
	if (numberofexits>0) {
	  if (CheckColor(ch))
	    send_to_char(ANSI_NORMAL,ch);
	}
	else {
	  if (CheckColor(ch)) {
	    send_to_char(ANSI_RED,ch);
	    send_to_char("Exits: none!\n\r",ch);
	    send_to_char(ANSI_NORMAL,ch);
	  }
	  else
	    send_to_char("Exits: none!\n\r",ch);
	}
      }
      
      list_obj_in_room(rp->contents, ch);
      list_char_in_room(rp->people, ch);
      
    }
      break;
      
      /* wrong arg	*/
    case -1 : 
      send_to_char("Sorry, I didn't understand that!\n\r", ch);
      break;
      
      /* look 'room' */
    case 9 : {
      
      send_to_char(rp->name, ch);
      if (IS_IMMORTAL(ch)) {
	print_ch(ch, " [%d] ", rp->number); /* rm #'s */
	sprintbit((long) rp->room_flags, room_bits, buf);
	send_to_char(buf, ch);
      }
      send_to_char("\n\r", ch);
      send_to_char(rp->description, ch);

      list_obj_in_room(rp->contents, ch);
      list_char_in_room(rp->people, ch);
      
    }
      break;
    }
  }
}

/* end of look */




void do_read(struct char_data *ch, char *argument, int)
{
  char buf[MAX_INPUT_LENGTH];
  
  /* This is just for now - To be changed later.! */
  sprintf(buf,"at %s",argument);
  do_look(ch,buf,15);
}



void do_examine(struct char_data *ch, char *argument, int)
{
  char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
  int bits;
  struct char_data *tmp_char;
  struct obj_data *tmp_object;
  
  while(*argument == ' ')
      argument++;
  
  if(!*argument)
  {
      do_look(ch, "room", 15);
      return;
  }

  sprintf(buf,"at %s",argument);
  do_look(ch,buf,15);
  
  one_argument(argument, name);
  
  if (!*name)
    {
      send_to_char("Examine what?\n\r", ch);
      return;
    }
  
  bits = generic_find(name, FIND_OBJ_INV | FIND_OBJ_ROOM |
		      FIND_OBJ_EQUIP, ch, &tmp_char, &tmp_object);
  
  if (tmp_object) {
    if ((GET_ITEM_TYPE(tmp_object)==ITEM_DRINKCON) ||
	(GET_ITEM_TYPE(tmp_object)==ITEM_CONTAINER)) {
      send_to_char("When you look inside, you see:\n\r", ch);
      sprintf(buf,"in %s",argument);
      do_look(ch,buf,15);
    }
  }
}



void do_exits(struct char_data *ch, char *argument, int)
{
    int door;
    char buf[1000];
    struct room_direction_data	*exitdata;
    struct room_data*		rp = real_roomp(ch->in_room);
    struct room_data*		to;
  
    *buf = '\0';
  
    for (door = 0; door <= 5; door++) {
	exitdata = EXIT(rp,door);
	if (exitdata) {
	    if (!(to = real_roomp(exitdata->to_room))) {
		print_log("Character is in room %ld with FAULTY exits.",
			  ch->in_room);
		/* don't print unless immortal */
		if (IS_GOD(ch)) {
		    sprintf(buf + strlen(buf), "%s - swirling chaos of #%ld\n\r",
			    dirs[door], exitdata->to_room);
		}
	    }
	    else if (exitdata->to_room != NOWHERE)
	    {
		if (!IS_IMMORTAL(ch))
		{
		    if ((IS_SET(exitdata->exit_info, EX_SECRET) &&
			 !IS_SET(exitdata->exit_info, EX_CLOSED)) ||
			!IS_SET(exitdata->exit_info, EX_SECRET))
		    {
			if (IS_SET(exitdata->exit_info, EX_CLOSED))
			    sprintf(buf + strlen(buf), "%s - A closed door", 
				    dirs[door]);
			else
			{
			    if (IS_DARK(exitdata->to_room) &&
				!IS_AFFECTED(ch, AFF_GREAT_SIGHT) &&
				!IS_AFFECTED(ch, AFF_TRUE_SIGHT))
				sprintf(buf + strlen(buf),
					"%s - Too dark to tell", dirs[door]);
			    else
				sprintf(buf + strlen(buf),
					"%s - %s", dirs[door],
					to->name);
			    if(IS_SET(exitdata->exit_info, EX_ISDOOR))
				strcat(buf, " (door)");
			}
			strcat(buf, "\n\r");
		    }
		}
		else if (IS_IMMORTAL(ch))
		{ 
		    sprintf(buf + strlen(buf), "%s - %s [%ld]", dirs[door],
			    to->name, exitdata->to_room);   
		    if (IS_SET(exitdata->exit_info, EX_CLOSED))
			strcat(buf, " (closed)");
		    if (IS_SET(exitdata->exit_info, EX_SECRET))
			strcat(buf, " (secret)");
		    strcat(buf, "\n\r");
		}
	    }
	}
    }
  
    send_to_char("Obvious exits:\n\r", ch);
  
    if (*buf)
	send_to_char(buf, ch);
    else
	send_to_char("None.\n\r", ch);
}


void do_score(struct char_data *ch, char *argument, int)
{
    int i;
    bool show;
    struct time_info_data playing_time;
 
    if(IS_SET(ch->mob_act, ACT_IT)) {
	print_ch(ch, "%sYou are IT!%s  Tag someone!\n\r", 
		 UseColor(ch, ANSI_VIOLET), UseColor(ch, ANSI_NORMAL));
    }

    print_ch(ch, "You are %d years old.%s\n\r", 
	     GET_AGE(ch),
	     ((age(ch).month == 0 && age(ch).day == 0) ?
	      " It's your birthday today." : ""));
  
    if (!IS_IMMORTAL(ch) && !IS_NPC(ch)) {
	if (GET_COND(ch,DRUNK)>10)
	    send_to_char("You are intoxicated.\n\r", ch);
	if ((GET_COND(ch,FULL)<2) && (GET_COND(ch,FULL) != -1))
	    send_to_char("You are hungry...\n\r", ch);
	if ((GET_COND(ch,THIRST)<2) && (GET_COND(ch,THIRST) != -1))
	    send_to_char("You are thirsty...\n\r", ch);
    }
  
    print_ch(ch, 
	     "You have %d(%d) hit, %d(%d) mana and %d(%d) movement.\n\r",
	     GET_HIT(ch),GET_MAX_HIT(ch),
	     GET_MANA(ch),GET_MAX_MANA(ch),
	     GET_MOVE(ch),GET_MAX_MOVE(ch));
  
    print_ch(ch, "Your alignment (-1000 : +1000): %d.\n\r", GET_ALIGNMENT(ch));
#if 0
    if(GET_CHOSEN_ALIGNMENT(ch) > 350)
	send_to_char("You have chosen to be a minion of goodness.\n\r", ch);
    else if (GET_CHOSEN_ALIGNMENT(ch) < -350)
	send_to_char("You have chosen to be a minion of evil.\n\r", ch);
    else
	send_to_char("You have chosen to be a minion of neutrality.\n\r", ch);
#endif
    print_ch(ch, "You have scored %ld exp, and have %ld gold coins.\n\r",
	     GET_EXP(ch),GET_GOLD(ch));

    if(!IS_NPC(ch) || !IS_SET(ch->mob_act, ACT_POLYSELF)){
	print_ch(ch, "You are a member of the %s race.\n\r",
		 race_info[GET_RACE(ch)].name);
    }

    send_to_char("Levels:  ", ch);
    if(GET_LEVEL(ch,MAGE_LEVEL_IND)>0)
	print_ch(ch, "Ma:%2d ",GET_LEVEL(ch,MAGE_LEVEL_IND));
    if(GET_LEVEL(ch,CLERIC_LEVEL_IND)>0)
	print_ch(ch, "Cl:%2d ",GET_LEVEL(ch,CLERIC_LEVEL_IND));
    if(GET_LEVEL(ch,WARRIOR_LEVEL_IND)>0)
	print_ch(ch, "Wa:%2d ",GET_LEVEL(ch,WARRIOR_LEVEL_IND));
    if(GET_LEVEL(ch,THIEF_LEVEL_IND)>0)
	print_ch(ch, "Th:%2d ",GET_LEVEL(ch,THIEF_LEVEL_IND));
    if(GET_LEVEL(ch,PALADIN_LEVEL_IND)>0)
	print_ch(ch, "Pa:%2d ",GET_LEVEL(ch,PALADIN_LEVEL_IND));
    if(GET_LEVEL(ch,DRUID_LEVEL_IND)>0)
	print_ch(ch, "Dr:%2d ",GET_LEVEL(ch,DRUID_LEVEL_IND));
    if(GET_LEVEL(ch,PSI_LEVEL_IND)>0)
	print_ch(ch, "Ps:%2d ",GET_LEVEL(ch,PSI_LEVEL_IND));
    if(GET_LEVEL(ch,RANGER_LEVEL_IND)>0)
	print_ch(ch, "Ra:%2d ",GET_LEVEL(ch,RANGER_LEVEL_IND));
    if(GET_LEVEL(ch,SHIFTER_LEVEL_IND)>0)
	print_ch(ch, "Sh:%2d ",GET_LEVEL(ch,SHIFTER_LEVEL_IND));
    if(GET_LEVEL(ch,BARD_LEVEL_IND)>0)
	print_ch(ch, "Ba:%2d ",GET_LEVEL(ch,BARD_LEVEL_IND));
    send_to_char("\n\r",ch);

    for(i = 0, show = false ; i < MAX_LEVEL_IND ; ++i) {
	if(GET_HIGH_LEVEL(ch, i) > GET_LEVEL(ch, i))
	{
	    show = true;
	    break;
	}
    }

    if(show) {
	send_to_char("Maxes:   ", ch);
	if(GET_LEVEL(ch,MAGE_LEVEL_IND)>0)
	    print_ch(ch, "Ma:%2d ",GET_HIGH_LEVEL(ch,MAGE_LEVEL_IND));
	if(GET_LEVEL(ch,CLERIC_LEVEL_IND)>0)
	    print_ch(ch, "Cl:%2d ",GET_HIGH_LEVEL(ch,CLERIC_LEVEL_IND));
	if(GET_LEVEL(ch,WARRIOR_LEVEL_IND)>0)
	    print_ch(ch, "Wa:%2d ",GET_HIGH_LEVEL(ch,WARRIOR_LEVEL_IND));
	if(GET_LEVEL(ch,THIEF_LEVEL_IND)>0)
	    print_ch(ch, "Th:%2d ",GET_HIGH_LEVEL(ch,THIEF_LEVEL_IND));
	if(GET_LEVEL(ch,PALADIN_LEVEL_IND)>0)
	    print_ch(ch, "Pa:%2d ",GET_HIGH_LEVEL(ch,PALADIN_LEVEL_IND));
	if(GET_LEVEL(ch,DRUID_LEVEL_IND)>0)
	    print_ch(ch, "Dr:%2d ",GET_HIGH_LEVEL(ch,DRUID_LEVEL_IND));
	if(GET_LEVEL(ch,PSI_LEVEL_IND)>0)
	    print_ch(ch, "Ps:%2d ",GET_HIGH_LEVEL(ch,PSI_LEVEL_IND));
	if(GET_LEVEL(ch,RANGER_LEVEL_IND)>0)
	    print_ch(ch, "Ra:%2d ",GET_HIGH_LEVEL(ch,RANGER_LEVEL_IND));
	if(GET_LEVEL(ch,SHIFTER_LEVEL_IND)>0)
	    print_ch(ch, "Sh:%2d ",GET_HIGH_LEVEL(ch,SHIFTER_LEVEL_IND));
	if(GET_LEVEL(ch,BARD_LEVEL_IND)>0)
	    print_ch(ch, "Ba:%2d ",GET_HIGH_LEVEL(ch,BARD_LEVEL_IND));
	send_to_char("\n\r",ch);
    }

    if(GET_TRUST(ch) == 0)
    {
	send_to_char("Experience points till next level:  ", ch);

#define SHOW_EXP_TO_LEVEL(name, idx) \
	if(GET_LEVEL(ch,idx)>0) \
	    { \
		  print_ch(ch, #name ":%ld  ", \
			   EXP_TO_LEVEL(ch, GET_LEVEL(ch, idx) + 1) - GET_EXP(ch)); \
											}
	SHOW_EXP_TO_LEVEL(Ma, MAGE_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Cl, CLERIC_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Wa, WARRIOR_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Th, THIEF_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Pa, PALADIN_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Dr, DRUID_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Ps, PSI_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Ra, RANGER_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Sh, SHIFTER_LEVEL_IND);
	SHOW_EXP_TO_LEVEL(Ba, BARD_LEVEL_IND);
#undef SHOW_EXP_TO_LEVEL
	  
	send_to_char("\n\r", ch);
    }
  
    playing_time = real_time_passed((time(0)-ch->logon) +
				    ch->played, 0);
    print_ch(ch,"You have been playing for %d days and %d hours.\n\r",
	     playing_time.day,
	     playing_time.hours);		
  
    switch(GET_POS(ch)) {
    case POSITION_DEAD : 
	send_to_char("You are DEAD!\n\r", ch); break;
    case POSITION_MORTALLYW :
	send_to_char("You are mortally wounded!, you should seek help!\n\r", ch); break;
    case POSITION_INCAP : 
	send_to_char("You are incapacitated, slowly fading away\n\r", ch); break;
    case POSITION_STUNNED : 
	send_to_char("You are stunned! You can't move\n\r", ch); break;
    case POSITION_SLEEPING : 
	send_to_char("You are sleeping.\n\r",ch); break;
    case POSITION_RESTING  : 
	send_to_char("You are resting.\n\r",ch); break;
    case POSITION_SITTING  : 
	send_to_char("You are sitting.\n\r",ch); break;
    case POSITION_STANDING : 
	send_to_char("You are standing.\n\r",ch); break;
    }
  
}


void do_time(struct char_data *ch, char *argument, int)
{
    char *suf;
    int weekday, day;
  
    weekday = ((35*time_info.month)+time_info.day+1) % 7;

    print_ch(ch, "It is %d o'clock %s, on %s\n\r",
	     ((time_info.hours % 12 == 0) ? 12 : ((time_info.hours) % 12)),
	     ((time_info.hours >= 12) ? "pm" : "am"),
	     weekdays[weekday]);
  
    day = time_info.day + 1;	/* day in [1..35] */
  
    if (day == 1)
	suf = "st";
    else if (day == 2)
	suf = "nd";
    else if (day == 3)
	suf = "rd";
    else if (day < 20)
	suf = "th";
    else if ((day % 10) == 1)
	suf = "st";
    else if ((day % 10) == 2)
	suf = "nd";
    else if ((day % 10) == 3)
	suf = "rd";
    else
	suf = "th";
  
    print_ch(ch, "The %d%s Day of the %s, Year %d.\n\r",
	     day, suf, month_name[time_info.month], time_info.year);

    if(IS_IMMORTAL(ch))
	print_ch(ch, "Tonight should show %s (%d)\n\r",
		 moon_stages[moontype], moontype);
    else
	print_ch(ch, "Tonight should show %s\n\r", moon_stages[moontype]);
}


void do_weather(struct char_data *ch, char *argument, int)
{
    static char *sky_look[4]= {
	"cloudless",
	"cloudy",
	"rainy",
	"lit by flashes of lightning"};
  
    if (OUTSIDE(ch) && !underwater(ch)) {
	print_ch(ch, 
		 "The sky is %s and %s.\n\r",
		 sky_look[weather_info.sky],
		 (weather_info.change >=0 ?
		  "you feel a warm wind from south" :
		  "your foot tells you bad weather is due"));
    }
    else if(underwater(ch))
	send_to_char(
"You have no way of telling what the weather is like on the surface!\n\r", ch);
    else
	send_to_char(
"You have no feeling about the weather at all in here.\n\r", ch);
}


void do_helptopics(struct char_data *ch, char *, int)
{
  int 	i;
  string_block sb;
    
  if (IS_NPC(ch))
    return;

  sb.append("The following help topics are available to you:\n\r\n\r");

  for (i = 0; i<top_of_helpt; i++)
    sb.printf("%-25s%s", help_index[i].keyword,
	      (i%3) == 2 ? "\n\r" : "");

  sb.printf("\n\rTotal number of help topics on system: %d\n\r", i);

  sb.page_string(ch);
}

static int exact_match(const char* a, help_index_element* el)
{
    return strcmp(a, el->keyword);
}

static int start_match(const char* a, help_index_element* el)
{
    static const char* key = 0;
    static int len;

    if(!key || key != a)
    {
	if(a)
	    len = strlen(a);
	key = a;
    }

    if(!a)
	return 0;

    return strncmp(a, el->keyword, len);
}

void do_help(struct char_data *ch, char* argument, int)
{
    char buf[MAX_STRING_LENGTH];
    help_index_element* it;

    if (!ch->desc)
	return;
  
    if (!help_index) 
    {
	send_to_char("The help table is currently not available.", ch);
	return;
    }
 
    for(;isspace(*argument); argument++)  ;
  
    if (!*argument)
	argument = "help";
  
    start_match(0, 0);

    if((it = (help_index_element*) bsearch(argument, help_index, 
					   top_of_helpt + 1,
					   sizeof(*help_index), 
					   exact_match)) == 0)
	it = (help_index_element*) bsearch(argument, help_index, 
					   top_of_helpt + 1,
					   sizeof(*help_index), 
					   start_match);

    if(it)
    {
	string_block sb;

	fseek(help_fl, it->pos, 0);
	for (;;)
	{
	    fgets(buf, 80, help_fl);
	    if (*buf == '#')
		break;
	    sb.append(buf);
	    sb.append("\r");
	}
	sb.page_string(ch);
    }
    else
    {
	send_to_char("There is no help on that topic.\n\r",ch);
    }
}

void do_wizhelp(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_STRING_LENGTH];
    int no;
    struct command_info* c;
    struct char_data *vict;
    char *name;
  
    if (IS_NPC(ch))
	return;
  
    name = skip_spaces(argument);
    
    if (name && *name && (GET_TRUST(ch) >= TRUST_IMP))
    {
	if ((vict = get_char_vis_world(ch, name, NULL)) == NULL)
	{
	    send_to_char("There is no one here by that name.\n\r", ch);
	    return;
	}
	
	if (GET_TRUST(vict) > GET_TRUST(ch))
	{
	    send_to_char("Sorry, you can't do that.\n\r", ch);
	    return;
	}
    }
    else
	vict = ch;

    sprintf(buf, "The following privileged commands are available to %s:\n\r",
	    (ch == vict) ? "you" : GET_IDENT(vict));
    
    for(no = 1, c = cmd_list ; c->name ; c++)
	if (c->godcmd && IS_SET(vict->god_cmds, c->godcmd))
	{
	    sprintf(buf + strlen(buf), "%-10s", c->name);
	    if (!(no++ % 7))
		strcat(buf, "\n\r");
	}
    strcat(buf, "\n\r");
    page_string(ch->desc, buf, 1);
}


int name_match(char *match,char *name)
{
    size_t i;
    for(i=0;i<strlen(match);i++) 
    {
	if(LOWER(match[i])!=LOWER(name[i])) return 0;
    }
    return 1;
}                             

/* new who list with god commands  -DWB
 * this is now used for who, whozone, and immwho,
 * means immwho is really obsolete now, because who takes all the
 * same arguments for gods */
void do_who(struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_STRING_LENGTH], bigbuf[8096];
    int count, gods, idle, mort, levels, title, hits;
    int stats, dead, classes, zone, lcount, listed, live;
    int rname, flags, wanted;
    char match[MAX_STRING_LENGTH];
    struct char_data* person;
    struct char_data* player;
    struct room_data* roomp;
    int godmort, godwho;
    
    /* defaults */
    godmort = FALSE;		/* one of g/o specified */
    gods = TRUE;
    mort = TRUE;
    levels = FALSE;
    title = FALSE;
    hits = FALSE;
    stats = FALSE;
    dead = FALSE;
    live = TRUE;
    zone = FALSE;
    idle = FALSE;
    rname = FALSE;
    flags = FALSE;
    classes = 0;
    godwho = FALSE;
    wanted = FALSE;
    count = 0;
    lcount = 0;
    listed = 0;
    
    /* if this is a god, deal with "-" arguments */
    while(isspace(*argument))
	argument++;

    if(IS_GOD(ch) && (*argument == '-'))
    {
	godwho = TRUE;
	while(*++argument && !isspace(*argument))
	{
	    switch(*argument)
	    {
	    case 'i':   idle = TRUE;			break;
	    case 'l':   levels = TRUE;			break;
	    case 't':   title = TRUE;			break;
	    case 'h':   hits = TRUE;			break;
	    case 's':   stats = TRUE;			break;
	    case 'd':   dead = TRUE;	live = FALSE;	break;
	    case 'z':   zone = TRUE;			break;
	    case 'r':   rname = TRUE;			break;
	    case 'a':	dead = TRUE;	live = TRUE;	break;
	    case 'f':	flags = TRUE;			break;
	    case 'g':
	    case 'o':
		if(!godmort)
		{
		    godmort = TRUE;
		    gods = FALSE;
		    mort = FALSE;
		}
		if(*argument == 'g')
		    gods = TRUE;
		else
		    mort = TRUE;
		break;
	    case '1':
	    case '2':
	    case '3':
	    case '4':
	    case '5':
	    case '6':
            case '7':
	    case '8':
	    case '9':
		classes |= 1 << (*argument - '1');
		break;
	    case 'w':	wanted = TRUE;			break;
	    default:
		send_to_char("[-]i=idle l=levels t=title h=hit/mana/move s=stats\n\r",ch);
		send_to_char("[-]r=real names\n", ch);
		send_to_char("[-]d=linkdead g=God o=Mort a=dead&active\n\r",
			     ch);
		send_to_char("[1]Ma [2]Cl [3]Wa [4]Th [5]Dr [6]Ra [7]Ps [8]Pa [9]Sh\n\r", ch);
		send_to_char("--------\n\r", ch);
		return;
	    }
	}
    }

    /*  check for an arg */
    only_argument(argument, match);
    if(!strcmp(match, "god") || !strcmp(match, "gods"))
    {
	mort = FALSE;
	match[0] = 0;
    }
    else if(!strcmp(match, "wanted"))
    {
	wanted = TRUE;
	match[0] = 0;
    }
    
    if((cmd == 234) || zone)
    {
	roomp = real_roomp(ch->in_room);
	zone = !roomp ? 0 : roomp->zone;
    }
    else
	zone = -1;
    
    if(godwho)
	strcpy(bigbuf, "Players [God Version -? for help]\n\r---------\n\r");
    else if(cmd == 234)
	strcpy(bigbuf, "Players\n\r---------\n\r");
    else
	strcpy(bigbuf, 
	       "Clan       Players\n\r"
	       "------     ---------\n\r");

    EACH_CHARACTER(iter, person)
    {
	/* skip mobs or players behind polies */
	if(!IS_PC(person) || (person->in_room == 3))
	    continue;

	if(zone > -1)
	{
	    roomp = real_roomp(person->in_room);
	    if(!roomp || (roomp->zone != zone))
		continue;
	}
	
	/* can they be seen */
	if(!CAN_SEE(ch, person))
	    continue;
	
	count++;
	
	/* see if they pass any link dead tests */
	if(!person->desc)
	{
	    lcount++;
	    if(!dead)
		continue;
	}
	else if(!live)
	    continue;
	
	/* apply the filters */
	if(IS_GOD(person))
	{
	    if(!gods)
		continue;
	}
	else if(!mort)
	    continue;

	if(classes && !(classes & person->clss))
	    continue;

	/* find the real person here... */
	player = real_character(person);
	
	if(match[0] && !name_match(match, GET_REAL_NAME(player)))
	    continue;

	if(wanted &&
	   !(person->flags & (PLR_PKILLER|PLR_LOSER|PLR_THIEF)))
	    continue;
	
	listed++;
	    
	/* gonna display them, figure out how */
	if(cmd == 234)
	{
	    char* name, namebuf[256];
	    if(IS_NPC(person))
		sprintf(name = namebuf, "%s (%s)",
			GET_NAME(person), GET_NAME(player));
	    else
		name = GET_NAME(person);
	    
	    roomp = real_roomp(person->in_room);
	    if(IS_GOD(ch))
		sprintf(buf, "%-32s - %s [%ld]\n\r",
			name,
			roomp ? roomp->name : "god only knows",
			person->in_room);
	    else
		sprintf(buf, "%-40s - %s\n\r",
			name,
			roomp ? roomp->name : "god only knows");
	    strcat(bigbuf, buf);
	}
	else if(!godwho)
	{
	    char *ptr = buf;
	    CGuild* guild = CGuild::FindGuild(player);
	    
	    sprintf(buf, "%-10.10s %s %s",
		    guild ? ss_data(guild->Name()) : "",
		    GET_NAME(player),
		    ss_data(player->title));

	    if(strlen(buf) > 70) {
		strcpy(buf + 67, "...");
	    }

	    if(IS_GOD(ch) && person->invis_level > 0)
	    {
		char invis[16];
		sprintf(invis, " (I:%d)", person->invis_level);
		strcat(buf, invis);
	    }

	    if(IS_GOD(ch) || wanted)
	    {
		if(IS_SET(person->flags, PLR_LOSER))
		    strcat(buf, " (OPEN)");
		if(IS_SET(person->flags, PLR_PKILLER))
		    strcat(buf, " (KILLER)");
		if(IS_SET(person->flags, PLR_THIEF))
		    strcat(buf, " (THIEF)");
	    }
	    
	    if(IS_AFK(player))
                strcat(buf, " (AFK)");
            if(IS_WRITING(player))
                strcat(buf, " (WRITING)");
	    if(IS_SET(player->mob_act, ACT_IT))
		strcat(buf, " (IT)");

            strcat(buf, "\n\r");     
	    strcat(bigbuf, buf);
	}
	else
	{
	    if(rname)
	    {
		sprintf(buf, "%-14s ", GET_REAL_NAME(person));
		strcat(bigbuf, buf);
	    }
	    else
	    {
		sprintf(buf, "%-14s ", GET_NAME(player));
		strcat(bigbuf, buf);
	    }
	    
	    if(idle)
	    {
		sprintf(buf, "Idle: %3d ", person->timer);
		strcat(bigbuf, buf);
	    }
	    if(levels)
	    {
		sprintf(buf,"Level:[%2d/%2d/%2d/%2d/%2d/%2d/%2d/%2d/%2d] ",
			person->level[0],person->level[1],
			person->level[2],person->level[3],
			person->level[4],person->level[5],
			person->level[6],person->level[7],
                        person->level[8]);
		strcat(bigbuf, buf);
	    }
	    if(hits)
	    {
		sprintf(buf,"Hit:[%3d] Mana:[%3d] Move:[%3d] ",
			GET_HIT(person),GET_MANA(person),GET_MOVE(person));
		strcat(bigbuf, buf);
	    }
	    if(stats)
	    {
		sprintf(buf,"[S:%2d I:%2d W:%2d C:%2d D:%2d] ",
			GET_STR(person),GET_INT(person),GET_WIS(person),
			GET_CON(person),GET_DEX(person));
		strcat(bigbuf, buf);
	    }
	    if(title)
	    {
		sprintf(buf," %s",ss_data(player->title));
		strcat(bigbuf, buf);
	    }
	    if(flags)
	    {
		if(player->invis_level > 0)
		{
		    sprintf(buf,"(I: %d) ", player->invis_level);
		    strcat(bigbuf, buf);
		}
		if(IS_AFK(player))
		    strcat(bigbuf, "(AFK) ");
		if(IS_WRITING(player))
		    strcat(bigbuf, "(WRITING) ");
	    }
	    strcat(bigbuf, "\n\r");
	}
    }
    END_AITER(iter);
    
    if(!godwho)
    {
	sprintf(buf, "\n\rTotal visible %s: %d\n\r\n\r",
		mort ? "players" : "heroes", listed);
	strcat(bigbuf, buf);
    }
    else if(listed == 0)
    {
	sprintf(buf, "\n\rTotal players / Link dead [%d/%d] (%2.0f%%)\n\r",
		count,lcount,
		count ? ((double)lcount / (double)count) * 100. : 0.);
	strcat(bigbuf, buf);
    }
    else
    {
	sprintf(buf, "\n\rTotal players / Link dead [%d/%d] (%2.0f%%) Number Listed: %d\n\r",
		count,lcount,
		count ? ((double)lcount / (double)count) * 100. : 0.,listed);
	strcat(bigbuf, buf);
    }

    page_string(ch->desc, bigbuf, 1);
}

struct user_info
{
    int		socket;
    char*	name;
    char*	host;
};

int users_by_host(const void* a, const void* b)
{
    return strcmp(((const struct user_info*) a)->host,
		  ((const struct user_info*) b)->host);
}

int users_by_socket(struct user_info* a, struct user_info* b)
{
    return a->socket - b->socket;
}

int users_by_name(struct user_info* a, struct user_info* b)
{
    return str_cmp(a->name, b->name);
}

void do_users(struct char_data *ch, char *argument, int)
{
    char buf[MAX_STRING_LENGTH], *line;
    char* name;
    int arg_len;
    struct descriptor_data *d;
    struct user_info	infos[256];
    struct user_info*	info;

    if(!ch->desc)
	return;
    
    strcpy(buf, "Connections:\n\r------------\n\r");
    
    argument = skip_spaces(argument);
  
    arg_len = strlen(argument);
  
    info = infos;
    
    EACH_DESCRIPTOR(d_iter, d)
    {
	info->socket = d->descriptor;
	
	if (d->character && GET_REAL_NAME(d->character)){
	    name = GET_REAL_NAME(d->character);
      
	    /* check name start  and visibility */
	    if((arg_len &&
		strn_cmp(argument, name, arg_len)) ||
	       (d->character->invis_level > GET_TRUST(ch)))
		continue;
      
	    info->name = name;
	}
	else if(*argument)	/* specified a name pattern, but no name */
	    continue;
	else
	    info->name = "[UNKNOWN]";
	
	if (d->hostname)
	    info->host = ss_data(d->hostname);
	else
	    info->host = "[UNKNOWN]";

	info++;
    }
    END_ITER(d_iter);

    qsort(infos, info - infos, sizeof(*info), users_by_host);

    info->name = NULL;

    for(info = infos, line = buf + strlen(buf) ; info->name ; info++)
    {
	sprintf(line, "[%2d] %-16s : %s\n\r",
		info->socket, info->name, info->host);
	line += strlen(line);
    }
    
    page_string(ch->desc,buf,1);
}



void do_inventory(struct char_data *ch, char *argument, int cmd)
{ 
  send_to_char("You are carrying:\n\r", ch);
  list_obj_in_heap(ch->carrying, ch);
}

void do_equipment(struct char_data *ch, char *argument, int cmd)
{
  send_to_char("You are using:\n\r", ch);
  show_equiped(ch, ch);
}


void do_policy(struct char_data *ch, char *argument, int cmd)
{
    page_string(ch->desc, policy, 0);
}

void do_credits(struct char_data *ch, char *argument, int cmd)
{
    page_string(ch->desc, credits, 0);
}


void do_news(struct char_data *ch, char *argument, int cmd)
{
    page_string(ch->desc, news, 0);
}


void do_info(struct char_data *ch, char *argument, int cmd)
{
    page_string(ch->desc, info, 0);
}


void do_wizlist(struct char_data *ch, char *argument, int cmd)
{
    page_string(ch->desc, wizlist, 0);
}


void do_herolist(struct char_data *ch, char *argument, int cmd)
{
  int i;
  char buf[MAX_STRING_LENGTH];
  static string_block *herolist = new string_block;
  static string_block *immherolist = new string_block;
  struct hero_info *info;
  int days_off;

  if(herolist_changed)
  {
    herolist_changed=0;

    delete immherolist;
    immherolist = new string_block;

    delete herolist;
    herolist = new string_block;
    
    center(buf, "*** HEROES OF PANCEA ***\n\r", 41);
    immherolist->append(buf);
    herolist->append(buf);
        
    for(i = 1, info = heroes ; info->name && i <= MAX_HEROES ; info++, i++)
    {
      days_off=(time(0) - info->logon) / (60*60*24);

      immherolist->printf("%2i  [%3i days] %2i %5.1f mil  %s the %s %s\n\r",
			   i, days_off, info->level, info->exp / 1000000.,
			   ss_data(info->name),info->race,info->titles);

      herolist->printf("%2i  %2i %5.1f mil  %s the %s %s\n\r",
	      i, info->level, info->exp / 1000000.,
	      ss_data(info->name),
	      info->race,info->titles);
    }

    center(buf, "***** *****  ***** *****\n\r", 41);
    immherolist->append(buf);
    herolist->append(buf);
  }

  if (IS_GOD(ch))
    immherolist->page_string(ch);
  else
    herolist->page_string(ch);
}


static int which_number_mobile(struct char_data *ch, struct char_data *mob)
{
    struct char_data	*i = 0;
    char *name;
    int	number = 0;
  
    name = fname(GET_REAL_NAME(mob));
    EACH_CHARACTER(iter, i)
    {
	if (isname(name, GET_REAL_NAME(i)) && i->in_room != NOWHERE)
	{
	    number++;
	    if (i==mob)
		break;
	}
    }
    END_AITER(iter);

    return i ? number : 0;
}

char *numbered_person(struct char_data *ch, 
		      struct char_data *person,
		      char* buf)
{
    if (IS_NPC(person) && IS_GOD(ch)) {
	sprintf(buf, "%d.%s", which_number_mobile(ch, person),
		fname(GET_REAL_NAME(person)));
    } else {
	strcpy(buf, PERS(person, ch));
    }
    return buf;
}

static void do_where_person(char_data *ch, char_data *person, string_block *sb)
{
    sb->printf("%-30s- %s ", PERS(person, ch),
       (person->in_room > -1 ? real_roomp(person->in_room)->name : "Nowhere"));
  
    if (IS_GOD(ch))
	sb->printf("[%ld]", person->in_room);
  
    sb->append("\n\r");
}

static void do_where_object(char_data *ch, obj_data *obj, int recurse,
			    string_block *sb)
{
  char buf[MAX_STRING_LENGTH];

  if (obj->in_room != NOWHERE) { /* object in a room */
      sb->printf("%-30s- %s [%d]\n\r",
		 OBJ_SHORT(obj),
		 real_roomp(obj->in_room)->name,
		 obj->in_room);
  } else if (obj->carried_by != NULL) { /* object carried by monster */
      sb->printf("%-30s- carried by %s\n\r",
		 OBJ_SHORT(obj),
		 numbered_person(ch, obj->carried_by, buf));
  } else if (obj->equipped_by != NULL) { /* object equipped by monster */
      sb->printf("%-30s- equipped by %s\n\r",
		 OBJ_SHORT(obj),
		 numbered_person(ch, obj->equipped_by, buf));
  } else if (obj->in_obj) { /* object in object */
      sb->printf("%-30s- in %s\n\r",
		 OBJ_SHORT(obj),
		 OBJ_SHORT(obj->in_obj));
  } else {
      sb->printf("%-30s- god doesn't even know where...\n\r", OBJ_SHORT(obj));
  }
  
  if (recurse) {
    if (obj->in_room != NOWHERE)
      return;
    else if (obj->carried_by != NULL)
      do_where_person(ch, obj->carried_by, sb);
    else if (obj->equipped_by != NULL)
      do_where_person(ch, obj->equipped_by, sb);
    else if (obj->in_obj != NULL)
      do_where_object(ch, obj->in_obj, TRUE, sb);
  }
}

void do_where(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_STRING_LENGTH];
    char	*nameonly;
    register struct char_data *i;
    register struct obj_data *k;
    struct descriptor_data *d;
    int	number, count, vnum;
    string_block sb;
  
    only_argument(argument, name);
  
    if (!*name) {
	if (!IS_GOD(ch)) {
	    send_to_char("Only gods can perform this action!\n\r", ch);
	} else 	{
	    sb.append("Players:\n\r--------\n\r");
      
	    EACH_DESCRIPTOR(d_iter, d)
	    {
		if (d->character && (d->connected == CON_PLAYING) && 
		    (d->character->in_room != NOWHERE)) {
		    if (d->character->orig) /* If switched */
			sb.printf("%-20s - %s [%ld] In body of %s\n\r",
				  GET_REAL_NAME(d->character),
				  real_roomp(d->character->in_room)->name,
				  d->character->in_room,
				  fname(GET_IDENT(d->character)));

		    else if (GET_TRUST(ch) >= d->character->invis_level)
			sb.printf("%-20s - %s [%ld]\n\r",
				  GET_REAL_NAME(d->character),
				  real_roomp(d->character->in_room)->name,
				  d->character->in_room);

		}
	    }
	    END_ITER(d_iter);
	    sb.page_string(ch);
	}
    }
    else
    {
	vnum = count = number = 0;
    
	if (isdigit(*name))
	{
	    if(strchr(name, '.'))
	    {
		nameonly = name;
		count = number = get_number(&nameonly);
	    }
	    else
		vnum = atoi(name);
	}
  
	if(!vnum)
	{
	    EACH_CHARACTER(iter, i)
	    {
		if (isname(name, GET_REAL_NAME(i)) && CAN_SEE(ch, i))
		{
		    if ((i->in_room != NOWHERE) &&
			(IS_GOD(ch) ||
			 (real_roomp(i->in_room)->zone ==
			  real_roomp(ch->in_room)->zone)))
		    {
			if (number==0 || (--count) == 0) {
			    if (number==0)
				sb.printf("[%2d] ", ++count);

			    do_where_person(ch, i, &sb);
			    if (number!=0)
				break;
			}
			if (!IS_GOD(ch))
			    break;
		    }
		}
	    }
	    END_AITER(iter);
	
	    if (IS_GOD(ch))
	    {
		EACH_OBJECT(iter, k)
		{
		    if (isname(name, OBJ_NAME(k)) && CAN_SEE_OBJ(ch, k))
		    {
			if (number==0 || (--count)==0) {
			    if (number==0)
				sb.printf("[%2d] ", ++count);

			    do_where_object(ch, k, number!=0, &sb);
			    if (number!=0)
				break;
			}
		    }
		}
		END_AITER(iter);
	    }
	}
	else if(GET_TRUST(ch) >= TRUST_LORD)
	{
	    int rnum = real_object(vnum);
	    
	    EACH_OBJECT(iter, k)
	    {
		if(k->item_number == rnum)
		    do_where_object(ch, k, 0, &sb);
	    }
	    END_AITER(iter);
	}
	
	if (sb.is_empty())
	    send_to_char("Couldn't find any such thing.\n\r", ch);
	else
	    sb.page_string(ch);
    }
}




void do_levels(struct char_data *ch, char *argument, int cmd)
{
    char 		buf[200];
    string_block	sb;
    int			scale;
    
    if (IS_NPC(ch))
    {
	send_to_char("You ain't nothin' but a hound-dog.\n\r", ch);
	return;
    }
  
    int	start = 0;
    int total = 0;
    int end = 50;
    
    argument = one_argument(argument, buf);
    if(*buf)
    {
	start = atoi(buf);
	argument = one_argument(argument, buf);
	if(*buf)
	    end = atoi(buf);
	else
	    end = start + 10;
    }
    else if(GET_MAX_LEVEL(ch) > 40)
    {
	start = GET_MAX_LEVEL(ch);
	end = start + 20;
    }
    
    if(start < 0 || end < 0)
    {
	send_to_char("level start end\n\r", ch);
	return;
    }

    if(start > 200)	start = 200;
    if(end > 200)	end = 200;

    scale = GET_TRUST(ch) ? 1 : MultiScale(ch);
    
    while(start++ < end)
    {  
	int	need = EXP_TO_LEVEL(NULL, start) * scale;
	
	total += need;
	if(GET_TRUST(ch))
	    sb.printf("[%2d] %9d %9d\n\r", 
		      start, need, total);
	else
	    sb.printf("[%2d] %9d\n\r", start, need);
    }

    sb.page_string(ch);
}



void do_consider(struct char_data *ch, char *argument, int cmd)
{
  struct char_data *victim;
  char name[MAX_STRING_LENGTH];
  int diff, w_typem, w_typec;
  int damc=0;
  int damm=0;
  int i=0;
  struct obj_data *wieldedc;
  struct obj_data *wieldedm;
 
  only_argument(argument, name);
  
  if (!(victim = get_char_room_vis(ch, name))) {
    send_to_char("Consider killing who?\n\r", ch);
    return;
  }
  
  if (victim == ch) {
    send_to_char("Easy! Very easy indeed!\n\r", ch);
    return;
  }
  
  if (IS_PC(victim)) {
    send_to_char("Would you like to borrow a cross and a shovel?\n\r", ch);
    return;
  }

  diff = GET_MAX_LEVEL(victim) - GET_MAX_LEVEL(ch);

  send_to_char("Level comparison:  ",ch);
  if (diff <= -10)
    send_to_char("Too easy to be believed.\n\r", ch);
  else if (diff <= -5)
    send_to_char("Not a problem.\n\r", ch);
  else if (diff <= -3)
    send_to_char("Rather easy.\n\r",ch);
  else if (diff <= -2)
    send_to_char("Easy.\n\r", ch);
  else if (diff <= -1)
    send_to_char("Fairly easy.\n\r", ch);
  else if (diff == 0)
    send_to_char("The perfect match!\n\r", ch);
  else if (diff <= 1)
    send_to_char("You would need some luck!\n\r", ch);
  else if (diff <= 2)
    send_to_char("You would need a lot of luck!\n\r", ch);
  else if (diff <= 3)
    send_to_char("You would need a lot of luck and great equipment!\n\r", ch);
  else if (diff <= 5)
    send_to_char("Do you feel lucky, punk?\n\r", ch);
  else if (diff <= 10)
    send_to_char("Are you crazy?  Is that your problem?\n\r", ch);
  else if (diff <= 100)
    send_to_char("You ARE mad!\n\r", ch);

  
  diff = GET_HIT(victim) - GET_HIT(ch);

  if (diff <= -200)
    send_to_char("This mobile does not have near as many hitpoints as you do.\n\r", ch);
  else if (diff <= -150)
    send_to_char("This mobile has very little hitpoints in comparison to you.\n\r", ch);
  else if (diff <= -100)
    send_to_char("This mobile's hitpoints are much lower than yours.\n\r",ch);
  else if (diff <= -50)
    send_to_char("This mobile's hitpoints could use a boost to compare to yours.\n\r", ch);
  else if (diff <= -25)
    send_to_char("This mobile has lower hitpoints than you do, but is catching up.\n\r", ch);
  else if (diff <= 0)
    send_to_char("This mobile has almost as many or the same amount of hitpoints as you do.\n\r", ch);
  else if (diff <= 15)
    send_to_char("This mobile has slightly greater hitpoints than you do.\n\r", ch);
  else if (diff <= 35)
    send_to_char("This mobile has a little more hitpoints than you do.\n\r", ch);
  else if (diff <= 75)
    send_to_char("This mobile has quite a few more hitpoints than you do.\n\r", ch);
  else if (diff <= 115)
    send_to_char("This mobile has much more hitpoints than you do.\n\r", ch);
  else if (diff <= 155)
    send_to_char("This mobile has many more hitpoints than you do!\n\r", ch);
  else if (diff > 155)
    send_to_char("As far as hit points go, this mobile blows you away!\n\r", ch);

  for (i=0; i<10; i++) 
  {
      w_typem = GetWeaponType(victim, &wieldedm);
      damm += GetWeaponDam(victim, ch, wieldedm,w_typem);
      w_typec = GetWeaponType(ch, &wieldedc);
      damc += GetWeaponDam(ch, victim, wieldedc,w_typec);
  }
  damm /= i;
  damc /= i;
  
  diff=damm-damc;


  if (diff <= -25)
    send_to_char("This mobile's average damage is MUCH less than yours.\n\r", ch);
  else if (diff <= -20)
    send_to_char("This mobile's average damage is a lot less than yours.\n\r", ch);
  else if (diff <= -15)
    send_to_char("This mobile's average damage is quite a bit less than yours!\n\r",ch);
  else if (diff <= -10)
    send_to_char("This mobile's average damage is not as much as yours.\n\r", ch);
  else if (diff <= -5)
    send_to_char("This mobile's average damage is catching up to yours.\n\r", ch);
  else if (diff <= 0)
    send_to_char("This mobile's average damage is the same, or almost the same, as yours.\n\r", ch);
  else if (diff <= 5)
    send_to_char("This mobile's average damage is slightly greater than yours.\n\r", ch);
  else if (diff <= 10)
    send_to_char("This mobile's average damage is a little bit greater than yours.\n\r", ch);
  else if (diff <= 15)
    send_to_char("This mobile's average damage is greater than yours!\n\r", ch);
  else if (diff <= 20)
    send_to_char("This mobile's average damage is much greater than yours!\n\r", ch);
  else if (diff <= 25)
    send_to_char("This mobile's average damage kicks your butt!\n\r", ch);
  else if (diff > 25)
    send_to_char("This mobile's average damage blows you away!\n\r", ch);

  if(victim->specials)
    send_to_char("This mobile has special powers, and you might proceed with caution.\n\r", ch);


}

void do_spells(struct char_data *ch, char *argument, int cmd)
{
    int i;
    struct spell_info* spell;
    string_block sb;
  
    if (!IS_PC(ch))    
    {
	send_to_char("You ain't nothin' but a hound-dog.\n\r", ch);
	return;
    }

    sb.printf("     # %-25s  M  C  W  T Pa  D Ps  R  H\n\r", "Name");
  
    for (i = 1, spell = spell_list ; spell->name ; spell++, i++)
    {
	sb.printf("S%c %3d %-25s %2d %2d %2d %2d %2d %2d %2d %2d %2d\n\r",
		  spell->targets & TAR_SKILL ? 'k' : 'p',
		  spell->number, spell->name,
		  spell->min_level[MAGE_LEVEL_IND],
		  spell->min_level[CLERIC_LEVEL_IND], 
		  spell->min_level[WARRIOR_LEVEL_IND],
		  spell->min_level[THIEF_LEVEL_IND],
		  spell->min_level[PALADIN_LEVEL_IND],
		  spell->min_level[DRUID_LEVEL_IND],
		  spell->min_level[PSI_LEVEL_IND],
		  spell->min_level[RANGER_LEVEL_IND],
		  spell->min_level[SHIFTER_LEVEL_IND]);
    }

    sb.page_string(ch);
}

void do_world(struct char_data *ch, char *argument, int cmd)
{
  long ct, ot;
  char *tmstr, *otmstr;
  struct tm* tm;
  char* tz;

  extern event_t *shutdown_event;
  extern int shutdown_time;
  
  ot = Uptime;
  otmstr = asctime(tm = localtime(&ot));
#if defined(HAVE_TM_ZONE)
  tz = tm->tm_zone;
#elif defined(HAVE_TZNAME)
  tz = tzname[tm->tm_isdst];
#else
  tz = TM_ZONE;
#endif
  *(otmstr + strlen(otmstr) - 1) = '\0';
  print_ch(ch, "Start time was: %s (%s)\n\r", otmstr, tz);
  
  ct = time(0);
  tmstr = asctime(tm = localtime(&ct));
  *(tmstr + strlen(tmstr) - 1) = '\0';
  print_ch(ch, "Current time is: %s (%s)\n\r", tmstr, tz);

  if (shutdown_event)
  {
      int stm = shutdown_event->when - pulse;
      print_ch(ch, "Automatic reboot will occur in %.1f minutes.\n\r",
	       (float) stm / (60 * PULSE_PER_REAL_SEC) +
	       (float) shutdown_time);
  }
#if HASH  
  print_ch(ch, "Total number of rooms in world: %d\n\r", room_db.klistlen);
#else
  print_ch(ch, "Total number of rooms in world: %ld\n\r", room_count);
#endif
  print_ch(ch, "Total number of zones in world: %d\n\r\n\r",
	   top_of_zone_table + 1);
  print_ch(ch, "Total number of distinct mobiles in world: %d\n\r",
	  unique_mob);
  print_ch(ch, "Total number of distinct objects in world: %d\n\r",
	  unique_obj);
  print_ch(ch, "Total number of distinct scripts in world: %d\n\r\n\r",
	   unique_script);
  print_ch(ch, "Total number of registered players: %d\n\r",player_count);
  
  print_ch(ch,  "Total number of monsters in game: %ld\n\r", mob_count);

  print_ch(ch,  "Total number of objects in game: %ld\n\r", obj_count);

  print_ch(ch, "Total number of scripts in game: %ld\n\r", script_count);
  
  if (IS_GOD(ch))
  {
      print_ch(ch, "Current amount of gold in Casino Bank: %d\n\r", 
	      CASINO_BANK);
      print_ch(ch, "Amount of gold earned at the Pawn Shop: %d\n\r", 
	      PAWN_SHOP);
      print_ch(ch, "Chaos variables: %s\n\r", CHAOS ? "ON" : "OFF");
      print_ch(ch, "Maximum exp command limit: %d\n\r", MAX_EXP_REIMB);
  }
  if (GET_TRUST(ch) >= TRUST_LORD) {
    print_ch(ch, "Perform pirate quest: %d  How many executed: %d\n\r",
          PIRATEQST, PIRATENUM);
    print_ch(ch, "Perform disaster: %d  How many executed: %d\n\r",
          DISASTER, DISASTERNUM);
    print_ch(ch, "Amount of gold given at womb: %d\n\r", START_GOLD);
    print_ch(ch, "Amount of levels given at womb: %d\n\r", START_LEVEL);
  }
}

void do_attribute(struct char_data *ch, char *argument, int cmd)
{
  char buf[MAX_STRING_LENGTH];
  struct affected_type *aff;
  int type;
  
  print_ch(ch,
	   "You are %d years and %d months, %d cms, and you weigh %d lbs.\n\r",
	   GET_AGE(ch), age(ch).month,
	   ch->height,
	   ch->weight);

  
  print_ch(ch, "You are carrying %d lbs of equipment.  ", IS_CARRYING_W(ch));

  if((GET_MAX_LEVEL(ch) <= 2) && !IS_GOD(ch))
    return;

  print_ch(ch, "Your alignment is %d (-1000 to 1000).\n\r",
	  GET_ALIGNMENT(ch));

  if((GET_MAX_LEVEL(ch) <= 5) && !IS_GOD(ch))
    return;
  
  print_ch(ch,"Your armor is %d (-200 to 200).\n\r",MAX(-200, MIN(200, ch->armor)));

  if((GET_MAX_LEVEL(ch) <= 8) && !IS_GOD(ch))
    return;
  
  print_ch(ch, "You can carry a maximum of %d lbs.\n\r", CAN_CARRY_W(ch));

  print_ch(ch,"You have %d STR, %d INT, %d WIS, %d DEX, %d CON.\n\r",
	  GET_STR(ch), GET_INT(ch), GET_WIS(ch), GET_DEX(ch), GET_CON(ch));

  if((GET_MAX_LEVEL(ch) <= 11) && !IS_GOD(ch))
    return;
  
  print_ch(ch,
	  "Your bare hand damage is %dd%d."
	  "  Your maximum weapon weight is: %d pounds.\n\r",
	  ch->damnodice, ch->damsizedice,
	  str_app[GET_STR(ch)].wield_w);
  print_ch(ch, "Your hitroll and damroll are %d and %d respectively (including strength).\n\r\n\r",
	  GET_HITROLL(ch)+str_app[GET_STR(ch)].tohit, 
          GET_DAMROLL(ch)+str_app[GET_STR(ch)].todam);

  if((GET_MAX_LEVEL(ch) <= 14) && !IS_GOD(ch))
    return;
  
  print_ch(ch,"Apply to saving throws:  [%d against paralyzation]    [%d against rod]\n\r",
	  ch->apply_saving_throw[0],
	  ch->apply_saving_throw[1]);
  print_ch(ch,"-----------------------  [%d against petrification]   [%d against breath]\n\r",
	  ch->apply_saving_throw[2],
	  ch->apply_saving_throw[3]);
  print_ch(ch,"                         [%d against spell]\n\r\n\r",
	  ch->apply_saving_throw[4]);
      
  if (ch->affected)
  {
    send_to_char("\n\rAffecting Spells/Skills:\n\r------------------------\n\r", ch);
    type = 0;
    for(aff = ch->affected; aff; aff = aff->next)
    {
      if(aff->type != type)
      {
	if (IS_SET(spell_by_number(aff->type)->targets, TAR_SKILL))
	  print_ch(ch, "Skill : '%s'\n\r", spell_name(aff->type));
	else
	  print_ch(ch, "Spell : '%s'\n\r", spell_name(aff->type));
	type = aff->type;
      }
    }
  }

  if (ch->affected_by)
  {
    send_to_char("\n\rAffects Summary:\n\r----------------\n\r", ch);
    sprintbit(ch->affected_by & ~(AFF_SNEAK | AFF_HIDE),affected_bits,buf);
    strcat(buf,"\n\r");
    send_to_char(buf, ch);
  }

  if((GET_MAX_LEVEL(ch) <= 19) && !IS_GOD(ch))
    return;
  
  /* immunities */
  send_to_char("\n\rYou are immune to:  ",ch); 
  sprintbit(ch->M_immune, immunity_names, buf);
  strcat(buf,".\n\r");
  send_to_char(buf,ch);
  /* resistances */
  send_to_char("You are resistant to:  ",ch); 
  sprintbit(ch->immune, immunity_names, buf);
  strcat(buf,".\n\r");
  send_to_char(buf,ch);
  /* Susceptible */
  send_to_char("You are susceptible to:  ",ch); 
  sprintbit(ch->susc, immunity_names, buf);
  strcat(buf,".\n\r");
  send_to_char(buf,ch);
}

/* change a character's "short name"  the one that appears
   whenever they do anything */
void do_name(struct char_data* ch, char* argument, int cmd)
{
    send_to_char("The name command has been replaced by \"set name\"\n\r",
		 ch);
}

void do_last(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH];
    struct char_data* target;
    int	loaded;
    
    while((argument = one_argument(argument, name)) && *name)
    {
	loaded = 0;
	
	if(!(target = find_player_in_world(name)))
	{
	    if(!(target = LoadChar(NULL, name, READ_PLAYER)))
	    {
		print_ch(ch, "%s: No Such Player\n\r", name);
		continue;
	    }
	    loaded = 1;
	}

	if(target == ch)
	    print_ch(ch, "Have a little too much to drink last night?\n\r");
	else if(IS_GOD(target) && (GET_TRUST(ch) < target->invis_level))
	    print_ch(ch, "Leave %s their privacy\n\r", GET_NAME(target));
	else if(target->desc)
	{
	    if(CAN_SEE(ch, target))
		print_ch(ch, "%s is around right now.\n\r", GET_NAME(target));
	    else
		print_ch(ch, "You seem to have seen %s around recently\n\r",
			GET_NAME(target));
	}
	else if(!loaded)
	    print_ch(ch, "%s is link dead\n\r", GET_NAME(target));
	else 
	    print_ch(ch, "%s was last seen %s\r",
		    GET_NAME(target), ctime(&target->logon));

	if(loaded)
	    delete target;
    }
}
void do_read_motd(struct char_data* ch, char* argument, int cmd)
{
    page_string(ch->desc, motd, 0);
    ch->motd = motd_time;
}

void do_terrain (struct char_data *ch, char *argument, int cmd)
{
    char buf[MAX_STRING_LENGTH];

    if (OUTSIDE(ch))
	strcpy(buf, "The terrain of this outdoor area is ");
    else
	strcpy(buf, "The terrain of this indoor area is ");


    switch (real_roomp(ch->in_room)->sector_type) {
    case SECT_INSIDE:
	strcat(buf, "inside");
	break;
    case SECT_CITY:
	strcat(buf, "city");
	break;
    case SECT_FIELD:
	strcat(buf, "field");
	break;
    case SECT_FOREST:
	strcat(buf, "forest");
	break;
    case SECT_HILLS:
	strcat(buf, "hills");
	break;
    case SECT_MOUNTAIN:
	strcat(buf, "mountain");
	break;
    case SECT_WATER_SWIM:
	strcat(buf, "water");
	break;
    case SECT_WATER_NOSWIM:
	strcat(buf, "river");
	break;
    case SECT_AIR:
	strcat(buf, "air");
	break;
    case SECT_UNDERWATER:
	strcat(buf, "underwater");
	break;
    case SECT_DESERT:  
	strcat(buf, "desert");
	break;
    default:
	print_log("Illegal sector type in room %ld", ch->in_room); 
	strcpy(buf, "Ack! Please report this room to a god, it's undefined");
	break;
    }
    strcat(buf, ".\n\r");
    send_to_char(buf, ch);
}


void do_diagnose(struct char_data *ch, char *argument, int)
{
    struct char_data *vict;
    char buffer[150];
    int percent;

    while(*argument == ' ')
        argument++;

    if(!*argument)
        vict = FindChar(ch->fighting);
    else
        vict = get_char_room_vis(ch, argument);

    if(vict)
    {
        if (GET_MAX_HIT(vict) > 0)
	    percent = (100*GET_HIT(vict))/GET_MAX_HIT(vict);
	else
	    percent = -1;	/* How could MAX_HIT be < 1?? */
    
        strcpy(buffer, PERS(vict, ch));
    
	if (percent >= 100)
	    strcat(buffer, " is in top form.\n\r");
	else if (percent >= 75)
	    strcat(buffer, " is barely scratched.\n\r");
	else if (percent >= 50)
	    strcat(buffer, " is weakening.\n\r");
	else if (percent >= 40)
	    strcat(buffer, " is wounded.\n\r");
        else if (percent >= 30)
	    strcat(buffer, " looks seriously injured.\n\r");
	else if (percent >= 25)
	    strcat(buffer, " looks very bad.\n\r");
	else if (percent >= 0)
	    strcat(buffer, " is in awful condition.\n\r");
	else
	    strcat(buffer, " is about to be welcomed to DIKU!!\n\r");

	CAP(buffer);
        send_to_char(buffer, ch);
  } 
  else
      send_to_char("Who would you like to diagnose?\n\r", ch);
}

void delete_player(const char* name, struct char_data* ch)
{
    char	path[256];
    char*	n = lower(name);
    
    sprintf(path, "players.d/%c/%s", *n, n);
    if(unlink(path) && (errno != ENOENT))
    {
	print_log("%s: %s", path, strerror[errno]);
    }

    print_log("%s has been deleted", path);
    print_log("%s has been deleted", name);

    if(ch)
    {
	act("$n disappears in a slimy puff of smoke.",
	    true, ch, NULL, NULL, TO_ROOM);
	send_to_char("You have been deleted.\n\r", ch);

	remove_char_from_hero_list(ch);
	extract_char(ch);
    }
}

void do_delete(struct char_data* ch, char* arg, int cmd)
{
    struct char_data*	target;

    if (IS_NPC(ch) || !ch->desc)
    {
	send_to_char("You pretend the world disappears.", ch);
	act("$n pretends the world disappears.",
	    true, ch, NULL, NULL, TO_ROOM);
	return;
    }
    
    while(isspace(*arg))
	arg++;
    
    if(!*arg)
    {
	send_to_char("To delete yourself you must use \"delete yes\"\n\r", ch);
	return;
    }
    else if(!strcmp(arg, "yes")) 
    {
	if(IS_AFFECTED(ch, AFF_CHARM))
	    send_to_char("Suicide is no way to live.\n\r", ch);
	else
	    delete_player(GET_IDENT(ch), ch);
    }
    else if(GET_TRUST(ch) < TRUST_IMP)
    {
	send_to_char("To delete yourself you must use \"delete yes\"\n\r", ch);
	return;
    }
    else if((target = find_player_in_world(arg)) != 0)
	delete_player(arg, target);
    else
	delete_player(arg, NULL);
}
    
