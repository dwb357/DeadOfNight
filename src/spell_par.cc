/**************************************************************************
 *  file: spell_parser.c , Basic routines and parsing      Part of DIKUMUD *
 *  Usage : Interpreter of spells                                          *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1996/04/18 23:18:46 $
*  $Revision: 1.16 $
 ************************************************************************* */

#include "config.h"

#include <stdio.h>
#include <assert.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <string.h>
    
#include "structs.h"
#include "comm.h"
#include "db.h"
#include "spells.h"
#include "handler.h"
#include "multiclass.h"
#include "spelltab.h"
#include "constants.h"
#include "utility.h"
#include "fight.h"
#include "act.h"
#include "sound.h"
#include "spec.h"
#include "modify.h"
#include "find.h"
#include "periodic.h"
#include "util_str.h"
#include "race.h"
#include "utils.h"
#include "util_mem.h"
#include "cmdtab.h"
#include "spell_util.h"

#define MANA_MU 1
#define MANA_CL 1

/* forward declarations */
int CanLearn(struct char_data* ch, struct spell_info* spell);

/* 100 is the MAX_MANA for a character */
#define USE_MANA(ch, si) (si->min_usesmana)


int saving_para(struct char_data *ch)
{
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_MAGIC_USER));
    if (HasClass(ch, CLASS_CLERIC))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_CLERIC));
    if (HasClass(ch, CLASS_WARRIOR))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_WARRIOR));
    if (HasClass(ch, CLASS_THIEF))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_THIEF));
    if (HasClass(ch, CLASS_PALADIN))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_PALADIN));
    if (HasClass(ch, CLASS_DRUID))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_DRUID));
    if (HasClass(ch, CLASS_PSI))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_PSI));
    if (HasClass(ch, CLASS_RANGER))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_RANGER));
    if (HasClass(ch, CLASS_SHIFTER))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_SHIFTER));

    return save;
}


int saving_rod(struct char_data *ch)
{
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_MAGIC_USER));
    if (HasClass(ch, CLASS_CLERIC))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_CLERIC));
    if (HasClass(ch, CLASS_WARRIOR))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_WARRIOR));
    if (HasClass(ch, CLASS_THIEF))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_THIEF));
    if (HasClass(ch, CLASS_PALADIN))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_PALADIN));
    if (HasClass(ch, CLASS_DRUID))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_DRUID));
    if (HasClass(ch, CLASS_PSI))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_PSI));
    if (HasClass(ch, CLASS_RANGER))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_RANGER));
    if (HasClass(ch, CLASS_SHIFTER))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_SHIFTER));

    return save;
}


int saving_petri(struct char_data *ch)
{
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_MAGIC_USER));
    if (HasClass(ch, CLASS_CLERIC))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_CLERIC));
    if (HasClass(ch, CLASS_WARRIOR))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_WARRIOR));
    if (HasClass(ch, CLASS_THIEF))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_THIEF));
    if (HasClass(ch, CLASS_PALADIN))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_PALADIN));
    if (HasClass(ch, CLASS_DRUID))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_DRUID));
    if (HasClass(ch, CLASS_PSI))
	save = MIN(save, 80 - GET_LEVEL(ch, CLASS_PSI));
    if (HasClass(ch, CLASS_RANGER))
	save = MIN(save, 70 - GET_LEVEL(ch, CLASS_RANGER));
    if (HasClass(ch, CLASS_SHIFTER))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_SHIFTER));

    return save;
}


int saving_breath(struct char_data *ch)
{
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
	save = MIN(save, 75 - (GET_LEVEL(ch, CLASS_MAGIC_USER) >> 1));
    if (HasClass(ch, CLASS_CLERIC))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_CLERIC));
    if (HasClass(ch, CLASS_WARRIOR))
	save = MIN(save, 70 - (3 * (GET_LEVEL(ch, CLASS_WARRIOR) >> 1)));
    if (HasClass(ch, CLASS_THIEF))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_THIEF));
    if (HasClass(ch, CLASS_PALADIN))
	save = MIN(save, 70 - (3 * (GET_LEVEL(ch, CLASS_PALADIN) >> 1)));
    if (HasClass(ch, CLASS_DRUID))
	save = MIN(save, 80 - (GET_LEVEL(ch, CLASS_DRUID) >> 1));
    if (HasClass(ch, CLASS_PSI))
	save = MIN(save, 80 - (GET_LEVEL(ch, CLASS_PSI) >> 1));
    if (HasClass(ch, CLASS_RANGER))
	save = MIN(save, 70 - (3 * (GET_LEVEL(ch, CLASS_RANGER) >> 1)));
    if (HasClass(ch, CLASS_SHIFTER))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_SHIFTER));

    return save;
}


int saving_spell(struct char_data *ch)
{
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
	save = MIN(save, 75 - (3 * (GET_LEVEL(ch, CLASS_MAGIC_USER) >> 1)));
    if (HasClass(ch, CLASS_CLERIC))
	save = MIN(save, 75 - (3 * (GET_LEVEL(ch, CLASS_CLERIC) >> 1)));
    if (HasClass(ch, CLASS_WARRIOR))
	save = MIN(save, 75 - (GET_LEVEL(ch, CLASS_WARRIOR) >> 1));
    if (HasClass(ch, CLASS_THIEF))
	save = MIN(save, 75 - (GET_LEVEL(ch, CLASS_THIEF) >> 1));
    if (HasClass(ch, CLASS_PALADIN))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_PALADIN));
    if (HasClass(ch, CLASS_DRUID))
	save = MIN(save, 75 - (3 * (GET_LEVEL(ch, CLASS_DRUID) >> 1)));
    if (HasClass(ch, CLASS_PSI))
	save = MIN(save, 75 - (3 * (GET_LEVEL(ch, CLASS_PSI) >> 1)));
    if (HasClass(ch, CLASS_RANGER))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_RANGER));
    if (HasClass(ch, CLASS_SHIFTER))
	save = MIN(save, 75 - GET_LEVEL(ch, CLASS_SHIFTER));

    return save;
}


byte saving_throws(struct char_data *ch, byte type)
{
    char buf[100];
    int save;
    int stat_mod[] = {
	16,   14,   12,    10,    9,   /* 4  */
	 7,    4,    2,     1,    0,   /* 9  */
	 0,    0,    0,     0,    0,   /* 14 */
	 0,    0,   -1,    -2,   -3,   /* 19 */
	-4,   -5,   -6,    -8,  -10,   /* 24 */
       -12,   -13,  -14,   -15, -16,   /* 29 */
       -20
    };

    switch (type)
    {
    case SAVING_PARA:
	save = saving_para(ch);
	save += stat_mod[GET_WIS(ch)];
	break;
    case SAVING_ROD:
	save = saving_rod(ch);
	save += stat_mod[GET_WIS(ch)];
	break;
    case SAVING_PETRI:
	save = saving_petri(ch);
	save += stat_mod[GET_CON(ch)];
	break;
    case SAVING_BREATH:
	save = saving_breath(ch);
	save += stat_mod[GET_DEX(ch)];
	break;
    case SAVING_SPELL:
	save = saving_spell(ch);
	save += stat_mod[GET_INT(ch)];
	break;
    default:
	sprintf(buf, "SYSERR: Invalid save type %d passed to saving_throws()",
		type);
	log(buf);
	save = 100;
	break;
    }

    if (GET_POS(ch) < POSITION_RESTING)
	save += 20;

    return MAX(1, save);
}



int SPELL_LEVEL(struct char_data *ch, struct spell_info* spell)
{
    int i, lev = 61, mask = 1;
    
    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i, mask <<= 1)
    {
	if(HasClass(ch, mask) && (spell->min_level[i] < lev))
	    lev = spell->min_level[i];
    }

    return lev;
}



/* Check if making CH follow VICTIM will create an illegal */
/* Follow "Loop/circle"                                    */
bool circle_follow(struct char_data *ch, struct char_data *victim)
{
	struct char_data *k;

	for(k=victim; k; k=k->master) {
		if (k == ch)
			return(TRUE);
	}

	return(FALSE);
}

/* Called when stop following persons, or stopping charm */
/* This will NOT do if a character quits/dies!!          */
void stop_follower(struct char_data *ch, char* args, int cmd)
{
  struct follow_type *j, *k;

  if (!ch->master) return;

  if (IS_AFFECTED(ch, AFF_CHARM)) {
    act("You no longer follow $N!", FALSE, ch, 0, ch->master, TO_CHAR);
    act("$n no longer follows $N!", FALSE, ch, 0, ch->master, TO_ROOM);
    act("$n no longer follows you!", FALSE, ch, 0, ch->master, TO_VICT);

    bit_affect_from_char(ch, AFF_CHARM);
  }
  else
  {
    act("You stop following $N.", FALSE, ch, 0, ch->master, TO_CHAR);
    if (!IS_SET(ch->flags,PLR_STEALTH)) {
      act("$n stops following $N.", FALSE, ch, 0, ch->master, TO_NOTVICT);
      act("$n stops following you.", FALSE, ch, 0, ch->master, TO_VICT);
    }
  }
  
  if (ch->master->followers->follower == ch) { /* Head of follower-list? */
    k = ch->master->followers;
    ch->master->followers = k->next;
    FREE(k);
  } else { /* locate follower who is not head of list */
    
    for(k = ch->master->followers; k->next && k->next->follower!=ch; 
	k=k->next)  
      ;
    
    if (k->next) {
      j = k->next;
      k->next = j->next;
      FREE(j);
    }
  }
  
  ch->master = 0;
  REMOVE_BIT(ch->affected_by, AFF_CHARM | AFF_GROUP);
}



/* Called when a character that follows/is followed dies */
void die_follower(struct char_data *ch)
{
    struct follow_type *j, *k;

    if (ch->master)
	stop_follower(ch, NULL, 0);

    for (k=ch->followers; k; k=j) {
	j = k->next;
	stop_follower(k->follower, NULL, 0);
    }
}



/* Do NOT call this before having checked if a circle of followers */
/* will arise. CH will follow leader                               */
void add_follower(struct char_data *ch, struct char_data *leader)
{
	struct follow_type *k;

	assert(!ch->master);

	ch->master = leader;

	CREATE(k, struct follow_type, 1);

	k->follower = ch;
	k->next = leader->followers;
	leader->followers = k;

        
	act("You now follow $N.", FALSE, ch, 0, leader, TO_CHAR);

	/* remove group flag !  7-16-92 mb */

	if(IS_AFFECTED(ch, AFF_GROUP))
	  REMOVE_BIT(ch->affected_by, AFF_GROUP);

        if (!IS_SET(ch->flags, PLR_STEALTH)) {
	   act("$n starts following you.", TRUE, ch, 0, leader, TO_VICT);
	   act("$n now follows $N.", TRUE, ch, 0, leader, TO_NOTVICT);
	}
}

void say_spell( struct char_data *ch, struct spell_info* spell)
{
  char buf[MAX_STRING_LENGTH], splwd[MAX_BUF_LENGTH];
  char buf2[MAX_STRING_LENGTH];

  int j, offs;
  struct char_data *temp_char;

  struct syllable {
    char org[10];
    char repl[10];
  };

  struct syllable syls[] = {
    { " ", " " },
    { "ar", "abra"   },
    { "au", "kada"    },
    { "bless", "fido" },
    { "blind", "nose" },
    { "bur", "mosa" },
    { "cu", "judi" },
    { "ca", "jedi" },
    { "de", "oculo"},
    { "en", "unso" },
    { "light", "dies" },
    { "lo", "hi" },
    { "mor", "zak" },
    { "move", "sido" },
    { "ness", "lacri" },
    { "ning", "illa" },
    { "per", "duda" },
    { "ra", "gru"   },
    { "re", "candus" },
    { "son", "sabru" },
    { "se",  "or"},
    { "tect", "infra" },
    { "tri", "cula" },
    { "ven", "nofo" },
    {"a", "a"},{"b","b"},{"c","q"},{"d","e"},{"e","z"},{"f","y"},{"g","o"},
    {"h", "p"},{"i","u"},{"j","y"},{"k","t"},{"l","r"},{"m","w"},{"n","i"},
    {"o", "a"},{"p","s"},{"q","d"},{"r","f"},{"s","g"},{"t","h"},{"u","j"},
    {"v", "z"},{"w","x"},{"x","n"},{"y","l"},{"z","k"}, {"",""}
  };

  strcpy(buf, "");
  strcpy(splwd, spell->name);

  offs = 0;

  while(*(splwd+offs)) {
    for(j=0; *(syls[j].org); j++)
      if (strncmp(syls[j].org, splwd+offs, strlen(syls[j].org))==0) {
	strcat(buf, syls[j].repl);
	if (strlen(syls[j].org))
	  offs+=strlen(syls[j].org);
	else
	  ++offs;
      }
  }


  sprintf(buf2,"$n utters the words, '%s'", buf);
  sprintf(buf, "$n utters the words, '%s'", spell->name);

  for(temp_char = real_roomp(ch->in_room)->people;
      temp_char;
      temp_char = temp_char->next_in_room)
    if(temp_char != ch) {
      /*
       **  Remove-For-Multi-Class
       */
      if (ch->clss == temp_char->clss)
	act(buf, FALSE, ch, 0, temp_char, TO_VICT);
      else
	act(buf2, FALSE, ch, 0, temp_char, TO_VICT);

    }

}

bool saves_spell(struct char_data *ch,
		 word save_type,
		 long immune_type)
{
  int save;
  int tries = 1;
  
  if(immune_type)
  {
    if(IsImmune(ch, immune_type))	/* immune always saves */
      return TRUE;
    if(IsResist(ch, immune_type))	/* resist gets more saves */
      tries *= 2;
    if(IsSusc(ch, immune_type))		/* suscept gets fewer saves */
      tries /= 2;
  }
  
  /* Negative apply_saving_throw makes saving throw better! */
  save = ch->apply_saving_throw[save_type] * 2;

  if (immune_type==IMM_CHARM || immune_type==IMM_HOLD)
    save -= 2 * (GET_MAX_LEVEL(ch)/5);

  if (!IS_NPC(ch)) {
    /*
     **  Remove-For-Multi-Class
     */
    save += saving_throws(ch, save_type);
    if (IS_GOD(ch))
      return(TRUE);
  }

  save = MAX(1, save);
  
  while(tries-- > 0)
  {
    if(save < number(1, 100))
      return TRUE;
  }
  
  return FALSE;
}

bool ImpSaveSpell(struct char_data *ch, word save_type,
		  int mod, long immune_type)
{
  int save;
  int tries = 1;
  
  if(immune_type)
  {
    if(IsImmune(ch, immune_type))	/* immune always saves */
      return TRUE;
    if(IsResist(ch, immune_type))	/* resist gets more saves */
      tries *= 2;
    if(IsSusc(ch, immune_type))		/* suscept gets fewer saves */
      tries /= 2;
  }
  
  /* Positive mod is better for save */

  /* Negative apply_saving_throw makes saving throw better! */

  save = ch->apply_saving_throw[save_type] - mod;


  if (!IS_NPC(ch)) {
    /*
     **  Remove-For-Multi-Class
     */
    save += saving_throws(ch, save_type);
    if (IS_GOD(ch))
      return(TRUE);
  }

  save = MAX(1, save);
  
  while(tries-- > 0)
  {
    if(save < number(1, 50))
      return TRUE;
  }
  
  return FALSE;
}



char *skip_spaces(char *string)
{
	for(;*string && (*string)==' ';string++);

	return(string);
}


/* show the spells the player learned */

void do_myspells(struct char_data *ch, char *argument, int cmd)
{
    char buf[16384], temp[256];
    struct spell_info* spell;
  
    if (!IS_PC(ch))    {
	send_to_char("You ain't nothin' but a hound-dog.\n\r", ch);
	return;
    }

    if (!IS_GOD(ch)) {
	if (BestMagicClass(ch) == WARRIOR_LEVEL_IND) {
	    send_to_char("Think you had better stick to fighting...\n\r", ch);
	    return;
	} else if (BestMagicClass(ch) == THIEF_LEVEL_IND) {
	    send_to_char("Think you should stick to robbing and killing...\n\r", ch);
	    return;
	}
    }
  
    *buf=0;

    for (spell = spell_list ; spell->name ; spell++)
    {
	if (CanLearn(ch, spell) && (ch->skills[spell->number].learned > 0))
	{
	    sprintf(temp, "%-20s  Mana: %3d,%s\n\r",
		    spell->name, USE_MANA(ch, spell), 
		    how_good(ch->skills[spell->number].learned));
	    if((strlen(temp) + strlen(buf) + 1) > sizeof(buf))
	    {
		send_to_char("You just know too many spells...\n\r", ch);
		break;
	    }
	    strcat(buf, temp);
	}
    }
  
    strcat(buf, "\n\r");
    page_string(ch->desc, buf, 1);
}

int CanLearn(struct char_data* ch, struct spell_info* spell)
{
    int i, mask;

    if(IS_GOD(ch))
	return 1;
    
    for(i = 0, mask = 1 ; i <= MAX_LEVEL_IND ; ++i, mask <<= 1)
	if(HasClass(ch, mask) &&
	   spell->min_level[i] &&
	   (GET_LEVEL(ch, i) >= spell->min_level[i]))
	    return 1;
    return 0;
}

/* Assumes that *argument does start with first letter of chopped string */

void do_cast(struct char_data *ch, char *argument, int cmd)
{
    struct obj_data *tar_obj;
    struct char_data *tar_char;
    struct spell_info *spell;
    char	buffer[256];
    char	*ptr;
  
    if (IS_NPC(ch) && (!IS_SET(ch->mob_act, ACT_POLYSELF)))
    {
	send_to_char("You're not even a monkey!\n\r", ch);
	return;
    }

    if (!IsHumanoid(ch) && !IS_IMMORTAL(ch) &&
	!(GET_RACE(ch) == RACE_TREANT && IS_SET(ch->mob_act, ACT_POLYSELF)))
    {
	send_to_char("Sorry, you don't have the right form for that.\n\r",ch);
	return;
    }
  
    if (!IS_IMMORTAL(ch)) {
	if (BestMagicClass(ch) == WARRIOR_LEVEL_IND) {
	    send_to_char("Think you had better stick to fighting...\n\r", ch);
	    return;
	} else if (BestMagicClass(ch) == THIEF_LEVEL_IND) {
	    send_to_char("Think you should stick to robbing and killing...\n\r", ch);
	    return;
	}
    }

    if (apply_soundproof(ch))
	return;

    argument = skip_spaces(argument);
  
    /* If there is no chars in argument */
    if (!(*argument)) {
	send_to_char("Cast which what where?\n\r", ch);
	return;
    }
  
    if (*argument++ != '\'') {
	send_to_char("Magic must always be enclosed by the holy magic symbols : '\n\r",ch);
	return;
    }
  
    /* Locate the last quote && lowercase the magic words (if any) */
    for(ptr = buffer ; *argument && *argument != '\'' ; argument++)
	*ptr++ = LOWER(*argument);
    *ptr = 0;
  
    if(*argument++ != '\'')
    {
	send_to_char("Magic must always be enclosed by the holy magic symbols : '\n\r",ch);
	return;
    }
    argument = skip_spaces(argument);
  
    spell = locate_spell(buffer, 0);
  
    if (!*buffer)
    {
	send_to_char("Your lips do not move, no magic appears.\n\r",ch);
    }
    else if (!ch->skills)
    {
    }
    else if(!spell || !spell->spell_pointer)
    {
	switch (number(1,5)){
	case 1: send_to_char("Bylle Grylle Grop Gryf???\n\r", ch); break;
	case 2: send_to_char("Olle Bolle Snop Snyf?\n\r",ch); break;
	case 3: send_to_char("Olle Grylle Bolle Bylle?!?\n\r",ch); break;
	case 4: send_to_char("Gryffe Olle Gnyffe Snop???\n\r",ch); break;
	default: send_to_char("Bolle Snylle Gryf Bylle?!!?\n\r",ch); break;
	}
    }
    else if(!IS_SET(spell->minimum_position, 1 << GET_POS(ch)))
    {
	switch(GET_POS(ch)) {
	case POSITION_SLEEPING :
	    send_to_char("You dream about great magical powers.\n\r", ch);
	    break;
	case POSITION_RESTING :
	    send_to_char("You can't concentrate enough while resting.\n\r",ch);
	    break;
	case POSITION_SITTING :
	    send_to_char("You can't do this sitting!\n\r", ch);
	    break;
	default:
	    send_to_char("It seems like you're in pretty bad shape!\n\r",ch);
	    break;
	}
    }
    else if(MOUNTED(ch) && !IS_SET(spell->minimum_position, whMounted))
    {
	send_to_char("You can't concentrate aboard this beast.\n\r", ch);
    }
    else if(FIGHTING(ch) && !IS_SET(spell->minimum_position, whFighting))
    {
	send_to_char("You're a little busy right now.\n\r", ch);
    }
    else if(!IS_IMMORTAL(ch) && !CanLearn(ch, spell))
    {
	send_to_char("Sorry, you can't do that.\n\r", ch);
    }
    else if((IS_SET(spell->targets, TAR_VIOLENT) &&
	     check_peaceful(ch, "Impolite magic is banned here.\n\r")) ||
	    !spell_target(ch, spell->targets, argument, &tar_char, &tar_obj))
    {
    }
    else if(!IS_IMMORTAL(ch) &&
	    (GET_MANA(ch) < USE_MANA(ch, spell)))
    {
	send_to_char("You can't summon enough energy to cast the spell.\n\r", ch);
    }
    else
    {
	say_spell(ch, spell);
	
	if (!IS_IMMORTAL(ch))
	{
	    WAIT_STATE(ch, spell->beats);
      
	    if (number(1,101)>ch->skills[spell->number].learned &&
                !IS_IMMORTAL(ch))
	    {			/* 101% is failure */
		send_to_char("You lost your concentration!\n\r", ch);
		use_mana(ch, USE_MANA(ch, spell) / 2);
                LearnFromMistake(ch, spell->number, 0);
		return;
	    }
	}
    

	if(tar_char && (GET_POS(tar_char) == POSITION_DEAD))
	{
	    send_to_char("The magic fizzles against the dead body\n", ch);
	    return;
	}

	send_to_char("Ok.\n\r",ch);

	if(!check_nomagic(ch))
	{
	    (*spell->spell_pointer)(GET_LEVEL(ch, BestMagicClass(ch)), ch,
				    argument, SPELL_TYPE_SPELL, tar_char, tar_obj);
	}
    
	use_mana(ch, USE_MANA(ch, spell));
    }
}

bool spell_target(struct char_data* ch,
		  int targets, char* args,
		  struct char_data** tar_char, struct obj_data** tar_obj)
{
  static char name[MAX_INPUT_LENGTH];
  
    *tar_char = NULL;
    *tar_obj = NULL;
  
    if(IS_SET(targets, TAR_IGNORE))
	return TRUE;		/* no target is a good target */

    args = one_argument(args, name);
	
    if (*name)
    {
	if(IS_SET(targets, TAR_SELF_ONLY))
	{
	    if(get_char_room_vis(ch, name) != ch)
	    {
		send_to_char("This may only be done to yourself.\n\r",ch);
		return FALSE;
	    }
	    *tar_char = ch;
	}
	else if(IS_SET(targets, TAR_CHAR_ROOM) &&
	   (*tar_char = get_char_room_vis(ch, name)))
	{
	    if((*tar_char != ch) &&		// not me
	       ((*tar_char)->attackers > 6 &&
		ch->fighting != (*tar_char)->myIdent))
	    {
		send_to_char("Too much fighting, you can't get a clear shot.\n\r", ch);
		return FALSE;
	    }
	}
	else if(IS_SET(targets, TAR_CHAR_WORLD) &&
		(*tar_char = get_char_vis(ch, name)))
	{
	}
	else if(IS_SET(targets, TAR_OBJ_INV) &&
		(*tar_obj = get_obj_in_list_vis(ch, name, ch->carrying)))
	{
	}
	else if(IS_SET(targets, TAR_OBJ_ROOM) &&
		(*tar_obj = get_obj_in_list_vis(ch, name,
						real_roomp(ch->in_room)->contents)))
	{
	}
	else if(IS_SET(targets, TAR_OBJ_WORLD) &&
		(*tar_obj = get_obj_vis(ch, name)))
	{
	}
	else if(IS_SET(targets, TAR_OBJ_EQUIP) &&
		(*tar_obj = get_obj_in_equip_vis(ch, name)))
	{
	}
	else if (IS_SET(targets, TAR_NAME))
	{
	    *tar_obj = (struct obj_data*)name;
	}
    }
    else if(IS_SET(targets, TAR_SELF_ONLY))
    {
	*tar_char = ch;
    }
    else if(IS_SET(targets, TAR_FIGHT_VICT) && ch->fighting)
    {
	*tar_char = FindChar(ch->fighting);
    }
    else if (IS_SET(targets, TAR_DEFAULT_SELF))
    {
	*tar_char = ch;
    }
    else
    {
	if (targets < TAR_OBJ_INV)
	    send_to_char("Who should this be done to?\n\r", ch);
	else
	    send_to_char("What should this be done to?\n\r", ch);

	return FALSE;
    }
  
    if (*tar_char)		/* if we're returning a character
				   make sure it's ok to cast magic
				   at them. */
    {
	if((*tar_char != ch) &&
	   IS_IMMORTAL(*tar_char) &&
	   IS_SET(targets, TAR_VIOLENT) &&
	   ((GET_MAX_LEVEL(*tar_char) >= GET_MAX_LEVEL(ch)) ||
	    !IS_IMMORTAL(ch)))
	{
	    send_to_char("Leave the gods alone!\r\n", ch);
	    return FALSE;
	}

        if (IS_SET((*tar_char)->mob_act, ACT_LIQUID)) {
            send_to_char("You can't do anything to that.\n\r", ch);
            return FALSE;
        }

	if(*tar_char == ch)
	{
	    if(IS_SET(targets, TAR_SELF_NONO))
	    {
		send_to_char("You can not do this to yourself.\n\r", ch);
		return FALSE;
	    }
	}
	if(IS_AFFECTED(ch, AFF_CHARM) &&
	   IS_SET(targets, TAR_VIOLENT) &&
	   (ch->master == *tar_char)) {
	    send_to_char("You are afraid that it could harm your master.\n\r",
			 ch);
	    return FALSE;
	}
    }  
    else if(!*tar_obj)		/* otherwise make sure we're
				   returning something... */
    {
	if (IS_SET(targets, TAR_CHAR_WORLD))
	    send_to_char("Nobody playing by that name.\n\r", ch);
	else if (IS_SET(targets, TAR_CHAR_ROOM))
	    send_to_char("Nobody here by that name.\n\r", ch);
	else if (IS_SET(targets, TAR_OBJ_INV))
	    send_to_char("You are not carrying anything like that.\n\r", ch);
	else if (IS_SET(targets, TAR_OBJ_ROOM))
	    send_to_char("Nothing here by that name.\n\r", ch);
	else if (IS_SET(targets, TAR_OBJ_WORLD))
	    send_to_char("Nothing at all by that name.\n\r", ch);
	else if (IS_SET(targets, TAR_OBJ_EQUIP))
	    send_to_char("You are not wearing anything like that.\n\r", ch);
	else if (IS_SET(targets, TAR_OBJ_WORLD))
	    send_to_char("Nothing at all by that name.\n\r", ch);

	return FALSE;
    }
  
    return TRUE;
}

void do_dispel(struct char_data* ch, char* argument, int cmd)
{
  char		targ[MAX_INPUT_LENGTH];
  char		spell[MAX_INPUT_LENGTH];
  struct char_data*	tar;
  struct spell_info*	si;
  struct affected_type*	aff;
  int			snum, count, type;
    
  argument = one_argument(argument, targ);
  only_argument(argument, spell);

  snum = -1;
  if(*targ)
  {
    tar = get_char_room_vis(ch, targ);
    if(!tar)
    {
      count = 1;
      tar = get_char_vis_world(ch, targ, &count);
      if(!tar)
      {
	send_to_char("You can't find that person.\n\r", ch);
	return;
      }
    }

    if(*spell)
    {
      si = locate_spell(spell, 0);

      if(!si)
      {
	send_to_char("You don't know of that spell.\n\r", ch);
	return;
      }

      snum = si->number;
    }
  }
  else
    tar = ch;

  type = 0;
  for(aff = tar->affected ; aff ; aff = aff->next)
  {
    if((aff->caster == ch->myIdent) && aff->mana_cost &&
       ((snum == -1) || (snum == aff->type)))
    {
      char buf[256];
	    
      aff->caster = 0;
      if(type != aff->type)
      {
	if(ch == tar)
	{
	  print_ch(ch, "You stop paying for your %s\n\r",
		   spell_name(aff->type));
	}
	else
	{
	  sprintf(buf, "You stop paying for $S %s",
		  spell_name(aff->type));
	  act(buf, TRUE, ch, NULL, tar, TO_CHAR);
	}
      }
    }
    type = aff->type;
  }
}

void show_ongoing(struct char_data* ch, struct char_data* vict,
		  int type, int cost);

void do_ongoing_mana(struct char_data* ch, char* argument, int cmd)
{
  int			total, type, mana;
  struct affected_type*	aff;
  struct char_data*	targ;
    
  total = 0;
    
  EACH_CHARACTER(c_iter, targ)
  {
    type = 0;
    mana = 0;
    for(aff = targ->affected ; aff ; aff = aff->next)
    {
      if(aff->caster != ch->myIdent)
      {
	show_ongoing(ch, targ, type, mana);
	type = mana = 0;
	continue;
      }

      if(aff->type != type)
      {
	show_ongoing(ch, targ, type, mana);
	type = mana = 0;
      }

      type = aff->type;
      mana += aff->mana_cost;
      total += aff->mana_cost;
    }

    show_ongoing(ch, targ, type, mana);
  }
  END_AITER(c_iter);

  print_ch(ch, "%-20s %3d\n\r", "Total:", total);
}

void show_ongoing(struct char_data* ch, struct char_data* vict,
		  int type, int cost)
{
  if(type && cost)
  {
      print_ch(ch, "%-20s %3d %s\n\r",
	       GET_NAME(vict), cost,
	       spell_name(type));
  }
}
