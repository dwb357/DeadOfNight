/*
*
*  $Author: dwb $
*  $Date: 1996/12/06 08:06:35 $
*  $Revision: 1.17 $
*/
#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#include "structs.h"
#include "db.h"
#include "find.h"
#include "comm.h"
#include "spells.h"
#include "util_str.h"
#include "handler.h"
#include "multiclass.h"
#include "act.h"
#include "hero.h"
#include "utils.h"
#include "interp.h"
#include "utility.h"
#include "periodic.h"
#include "occur.h"
#include "recept.h"
#include "util_mem.h"
#include "sblock.h"

/* ********************************************************************
*  Special procedures for objects                                     *
******************************************************************** */


int soap(struct obj_data* targ, struct char_data *ch,
	 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *t;
    struct obj_data *obj;
    char dummy[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], *argument;

    if (type != occurCommand || cmd != 172) return(FALSE);
  
    if((obj = ch->equipment[WEAR_OFFHAND]) != targ)
	return FALSE;
    
    argument = one_argument((char *) arg, dummy);
    if(!(*dummy)) return(FALSE);
    only_argument(argument, name);
    if(!(*name)) return(FALSE);
  
    if (!(t = get_char_room_vis(ch, name))) return(FALSE);

    if (affected_by_spell(t,SPELL_WEB)) {
	affect_from_char(t,SPELL_WEB);
	act("$n washes some webbing off $N with $p.",TRUE,ch,obj,t,TO_ROOM);
	act("You wash some webbing off $N with $p.",FALSE,ch,obj,t,TO_CHAR);
    }
    else {
	act("$n gives $N a good lathering with $p.",TRUE,ch,obj,t,TO_ROOM);
	act("You give $N a good lathering with $p.",FALSE,ch,obj,t,TO_CHAR);
    }
  
    obj->value[0]--;
    if(!obj->value[0]) {
	act("That used up $p.",FALSE,ch,obj,t,TO_CHAR);
	extract_obj(obj);
    }
    return FALSE;
}  

int nodrop(struct obj_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *name, *argument;
    bool do_all;
    int j, num;
    struct char_data* t = 0;
    
    if(type != occurCommand)
	return FALSE;
    
    switch(cmd) {
    case 10:			/* Get */
    case 60:			/* Drop */
    case 72:			/* Give */
    case 156:			/* Steal */
	break;
    default:
	return(FALSE);
    }
  
    argument = one_argument((char *) arg, obj_name);
    if (!*obj_name) return(FALSE);

    obj = NULL;
    do_all = FALSE;

    if(!(strncmp(obj_name,"all",3))) {
	do_all = TRUE;
	num = IS_CARRYING_N(ch);
    }
    else {
	strcpy(buf,obj_name);
	name = buf;
	if(!(num = get_number(&name))) return(FALSE);
    }

    /* Look in the room first, in get case */
    if(cmd == 10)
	for (i=real_roomp(ch->in_room)->contents,j=1;i&&(j<=num);i=i->next_content)
	    if (i->item_number>=0)
		if (do_all || isname(name, OBJ_NAME(i)))
		    if(do_all || j == num) {
			if(ObjHasProc(i, nodrop))
			{
			    obj = i;
			    break;
			}
		    }
		    else ++j;
  
    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
	/* Don't bother with get anymore */
	if(cmd == 10) return(FALSE);
    for (i = ch->carrying,j=1;i&&(j<=num);i=i->next_content)
	if (i->item_number>=0)
	    if (do_all || isname(name, OBJ_NAME(i)))
		if(do_all || j == num) {
		    if (ObjHasProc(i, nodrop)) {
			obj = i;
			break;
		    }
		    else if(!do_all) return(FALSE);
		}
		else ++j;
  
    /* Musta been something else */
    if(!obj) return(FALSE);
  
    if((cmd == 72) || (cmd == 156)) {
	only_argument(argument, vict_name);
	if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
	    return(FALSE);
    }
  
    switch(cmd) {
    
    case 10:
	if(!IS_IMMORTAL(ch)) {
	    act("$p disintegrates when you try to pick it up!",
		FALSE, ch, obj, 0, TO_CHAR);
	    act("$n tries to get $p, but it disintegrates in his hand!",
		FALSE, ch, obj, 0, TO_ROOM);
	    extract_obj(obj);
	    if(do_all) return(FALSE);
	    else return(TRUE);
	}
	else return(FALSE);

    case 60:
	if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
	    act("You drop $p to the ground, and it shatters!",
		FALSE, ch, obj, 0, TO_CHAR);
	    act("$n drops $p, and it shatters!", FALSE, ch, obj, 0, TO_ROOM);
	    i = make_object(OBJ_SCRAPS, VIRTUAL);
	    sprintf(buf, "Scraps from %s lie in a pile here.",
		    OBJ_SHORT(obj));
	    ss_free(i->description);
	    i->description = ss_make(buf);
	    obj_to_room(i, ch->in_room);
	    obj_from_char(obj);
	    extract_obj(obj);
	    if(do_all) return(FALSE);
	    else return(TRUE);
	}
	else return(FALSE);
    
    case 72:
	if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
	    if(!IS_IMMORTAL(ch)) {
		act("You try to give $p to $N, but it vanishes!",
		    FALSE, ch, obj, t, TO_CHAR);
		act("$N tries to give $p to you, but it fades away!",
		    FALSE, t, obj, ch, TO_CHAR);
		act("As $n tries to give $p to $N, it vanishes!",
		    FALSE, ch, obj, t, TO_ROOM);
		extract_obj(obj);
		if(do_all) return(FALSE);
		else return(TRUE);
	    }
	    else return(FALSE);
	}
	else return(FALSE);
    
    case 156:			/* Steal */
	if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
	    act("You cannot seem to steal $p from $N.",
		FALSE, ch, obj, t, TO_CHAR);
	    act("$N tried to steal something from you!",FALSE,t,obj,ch,TO_CHAR);
	    act("$N tried to steal something from $n!",FALSE,t,obj,ch,TO_ROOM);
	    return(TRUE);
	}
	else return(FALSE);
    
    default:
	return(FALSE);
    }
  
    return(FALSE);
}

#define HERO_EXP_RESTORE 20000000
int obj_hero_ring(struct obj_data* targ, struct char_data *ch,
		  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *name, *argument;
    bool do_all;
    int j, num, action;
    struct char_data* t = 0;
  
    if(type != occurCommand)
	return FALSE;
    
    switch(cmd) {
    case 10:			/* Get */
    case 60:			/* Drop */
    case 72:			/* Give */
    case 156:			/* Steal */
    case 172:			/* Use */
	break;
    default:
	return(FALSE);
    }
  
    argument = one_argument((char *) arg, obj_name);
    if (!*obj_name) return(FALSE);

    obj = 0x0;
    do_all = FALSE;

    if(!(strncmp(obj_name,"all",3))) {
	do_all = TRUE;
	num = IS_CARRYING_N(ch);
    }
    else {
	strcpy(buf,obj_name);
	name = buf;
	if(!(num = get_number(&name))) return(FALSE);
    }

    /* Look in the room first, in get case */
    if(cmd == 10)
	for (i=real_roomp(ch->in_room)->contents,j=1;i&&(j<=num);i=i->next_content)
	    if (i->item_number>=0)
		if (do_all || isname(name, OBJ_NAME(i)))
		    if(do_all || j == num) {
			if (ObjHasProc(i, obj_hero_ring)) {
			    obj = i;
			    break;
			}
		    }
		    else ++j;
  
    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
	/* Don't bother with get anymore */
	if(cmd == 10) return(FALSE);
    for (i = ch->carrying,j=1;i&&(j<=num);i=i->next_content)
	if (i->item_number>=0)
	    if (do_all || isname(name, OBJ_NAME(i)))
		if(do_all || j == num) {
		    if (ObjHasProc(i, obj_hero_ring)) {
			obj = i;
			break;
		    }
		    else if(!do_all) return(FALSE);
		}
		else ++j;
  
    /* Musta been something else unless cmd==USE of course.*/
    if( (!obj) && (cmd!=172) ) return(FALSE);
  
    if((cmd == 72) || (cmd == 156)) {
	only_argument(argument, vict_name);
	if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
	    return(FALSE);
    }
  
    switch(cmd) {
    
    case 10:
	if(!IS_IMMORTAL(ch)) {
	    act("$p disintegrates when you try to pick it up!",
		FALSE, ch, obj, 0, TO_CHAR);
	    act("$n tries to get $p, but it disintegrates in his hand!",
		FALSE, ch, obj, 0, TO_ROOM);
	    extract_obj(obj);
	    if(do_all) return(FALSE);
	    else return(TRUE);
	}
	else return(FALSE);

    case 60:
	if (!IS_SET(obj->extra_flags,ITEM_NODROP)) 
	{
	    act("You drop $p to the ground, and it shatters!",
		FALSE, ch, obj, 0, TO_CHAR);
	    act("$n drops $p, and it shatters!", FALSE, ch, obj, 0, TO_ROOM);
	    i = make_object(OBJ_SCRAPS, VIRTUAL);
	    sprintf(buf, "Scraps from %s lie in a pile here.",
		    OBJ_SHORT(obj));
	    ss_free(i->description);
	    i->description = ss_make(buf);
	    obj_to_room(i, ch->in_room);
	    obj_from_char(obj);
	    extract_obj(obj);
	    if(do_all) return(FALSE);
	    else return(TRUE);
	}
	else return(FALSE);
    
    case 72:
	if (!IS_SET(obj->extra_flags,ITEM_NODROP))
	{
	    if(!IS_IMMORTAL(ch)) {
		act("You try to give $p to $N, but it vanishes!",
		    FALSE, ch, obj, t, TO_CHAR);
		act("$N tries to give $p to you, but it fades away!",
		    FALSE, t, obj, ch, TO_CHAR);
		act("As $n tries to give $p to $N, it vanishes!",
		    FALSE, ch, obj, t, TO_ROOM);
		extract_obj(obj);
		if(do_all) return(FALSE);
		else return(TRUE);
	    }
	    else return(FALSE);
	}
	else return(FALSE);
    
    case 156:			/* Steal */
	if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
	    act("You cannot seem to steal $p from $N.",
		FALSE, ch, obj, t, TO_CHAR);
	    act("$N tried to steal something from you!",FALSE,t,obj,ch,TO_CHAR);
	    act("$N tried to steal something from $n!",FALSE,t,obj,ch,TO_ROOM);
	    return(TRUE);
	}
	else return(FALSE);

    case 172:
	/*
	 *  If the ring is not being held, abort.
	 */
	
	if(targ != ch->equipment[WEAR_OFFHAND]) return FALSE;

	if(GET_EXP(ch)<HERO_EXP_RESTORE)
	    action=0;
	else
	    action=1;

	if (IS_IMMORTAL(ch))
	    action=1;

	switch(action)
	{
	case 0:
	    /*
	     * Not enough exp to power the ring.
	     */
	    act("As you hold the $o up, nothing happens...",TRUE,ch,obj,NULL,TO_CHAR);
	    act("As $N holds $S $o up, $s gets an unhappy look upon $m face.",TRUE,ch,obj,ch,TO_ROOM);
	    break;

	case 1:
	    /*
	     *  act(you twist the ring or somethign like that)
	     *  restore the wearer to full hps/mana/move
	     */
	    if(!IS_IMMORTAL(ch))
		GET_EXP(ch)-=HERO_EXP_RESTORE;
	    act("As you hold the $o up towards the heavens,",
		TRUE,ch,obj,NULL,TO_CHAR);
	    act("you feel drained of energy but then...",
		TRUE,ch,obj,NULL,TO_CHAR);
	    act("you feel a rush of power flow through you.",
		TRUE,ch,obj,NULL,TO_CHAR);
	    act("As $N holds $S $o up towards the sky, an aura of power forms about $m.",TRUE,ch,obj,ch,TO_ROOM);

	    GET_MANA(ch)=GET_MAX_MANA(ch);
	    GET_HIT(ch)=GET_MAX_HIT(ch);
	    GET_MOVE(ch)=GET_MAX_MOVE(ch);
	    update_regens(ch, updateAll);
	    add_char_to_hero_list(ch);
	    break;
	}
	return(TRUE);
    default:
	return(FALSE);
    }
}


int Fountain(struct obj_data* targ, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int bits, water, max_exp;
    char buf[MAX_INPUT_LENGTH];
    struct char_data *tmp_char;
    struct obj_data* obj;
    
    if(type != occurCommand)
	return FALSE;
    
    if(cmd == 248)
    {
	one_argument((char *) arg, buf); /* buf = object */
	bits = generic_find(buf, FIND_OBJ_INV | FIND_OBJ_ROOM |
			    FIND_OBJ_EQUIP, ch, &tmp_char, &obj);
  
	if (!bits) return(FALSE);

	if (ITEM_TYPE(obj) !=ITEM_DRINKCON) 
	{
	    send_to_char("Thats not a drink container!\n\r", ch);
	    return(TRUE);
	}
  
	/* Calculate water it can contain */
	water = obj->value[0]-obj->value[1];

	if (water > 0) 
	{
	    if ((obj->value[2] != LIQ_WATER) && (obj->value[1] != 0)) 
	    {
		name_from_drinkcon(obj);
		obj->value[2] = LIQ_SLIME;
		name_to_drinkcon(obj);
	    }

	    name_from_drinkcon(obj);
	    obj->value[2] = LIQ_WATER;
	    obj->value[1] += water;
	    weight_change_object(obj, water);
	    name_to_drinkcon(obj);
	    act("$p is filled.", FALSE, ch,obj,0,TO_CHAR);
	    act("$n fills $p with water.", FALSE, ch,obj,0,TO_ROOM);
	}
    }
    else if(cmd == 11)
    {
	only_argument((char*) arg,buf);

	if (str_cmp(buf, "fountain") && str_cmp(buf, "water")) 
	{
	    return(FALSE);
	}

	if((GET_COND(ch,DRUNK)>15)&&(GET_COND(ch,THIRST)>0)) 
	{
	    /* The pig is drunk */
	    act("You're just sloshed.", FALSE, ch, 0, 0, TO_CHAR);
	    act("$n looks really drunk.", TRUE, ch, 0, 0, TO_ROOM);
	    return TRUE;
	}
  
	if((GET_COND(ch,FULL)>20)&&(GET_COND(ch,THIRST)>0)) /* Stomach full */
	{
	    act("Your stomach can't contain anymore!",FALSE,ch,0,0,TO_CHAR);
	    return TRUE;
	}
    
	send_to_char("You drink from the fountain\n\r", ch);

	if (GET_COND(ch,THIRST) != -1)
	    GET_COND(ch,THIRST) = 24;
	if (GET_COND(ch,FULL) != -1)
	    GET_COND(ch,FULL)+=12;

	if (GET_COND(ch,FULL)>24)
	    GET_COND(ch,FULL)=24;

	if(GET_COND(ch,THIRST)>20)
	    act("You do not feel thirsty.",FALSE,ch,0,0,TO_CHAR);
	if(GET_COND(ch,FULL)>20)
	    act("You are full.",FALSE,ch,0,0,TO_CHAR);
    }
    else
	return FALSE;

    return TRUE;
}

int atm_machine(struct obj_data* rp, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int money;
  
    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
	return FALSE;
	
    money = atoi((char *) arg);
  
    if (IS_NPC(ch))
    {
	send_to_char("We're sorry, but you don't have an account here.\n\r", 
		     ch);
	return(TRUE);
    }

    if (GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000) 
    {
	send_to_char("We're sorry, mud law limits deposits to 800k/level.\n\r",
		     ch);
	GET_GOLD(ch) += GET_BANK(ch)-GET_MAX_LEVEL(ch)*800000;
	GET_BANK(ch) = GET_MAX_LEVEL(ch)*800000;
    }


    switch(cmd)
    {
    case 219:			// deposit
	if (money > GET_GOLD(ch))
	    send_to_char("You can't afford that.\n\r", ch);
	else if (money <= 0)
	    send_to_char("User Error\n\r", ch);
	else if (money + GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000)
	    send_to_char(
"We're sorry, mud law limits deposits to 800k/level.\n\r", ch);
	else {
	    send_to_char("Thank you.\n\r",ch);
	    GET_GOLD(ch) = GET_GOLD(ch) - money;
	    GET_BANK(ch) = GET_BANK(ch) + money;
	    print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	    SaveChar(NULL, ch, ch->in_room, FALSE);
	}
	break;

    case 220:			// withdraw
	if (money > GET_BANK(ch))
	    send_to_char("You don't have enough in the bank for that!\n\r", 
			 ch);
	else if (money <= 0)
	    send_to_char("User Error\n\r", ch);
	else if((GET_GOLD(ch)>=2000000) && (GET_TRUST(ch)<=TRUST_SAINT))
	    send_to_char("You can not possibly carry any more coins!\n\r", ch);
	else
	{
	    send_to_char("Thank you.\n\r",ch);
	    GET_GOLD(ch) = GET_GOLD(ch) + money;
	    GET_BANK(ch) = GET_BANK(ch) - money;
	    print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	}
	break;

    case 221:
	print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	break;
    }

    return TRUE;
}

class book_data : public mem_debug {
public:
    book_data(int vnum);
    ~book_data(void);

    void	read(char_data* ch, const char* name, const char* arg);

private:
    int		iChapCount;
    sstring_t**	iChapText;
};

int book(struct obj_data* obj, struct char_data *ch,
	 OccurType type, int cmd, const void *args, SpecialProc *sp)
{
    switch(type) {
    case occurCreate:		// read in the book and built it's index
	sp->extra = (long) new book_data(virt_object(obj->item_number));
	break;
	
    case occurDelete:		// release our extra structures
	delete (book_data*) sp->extra;
	break;

    case occurCommand:
    {
	struct obj_data*	target;
	char			name[MAX_INPUT_LENGTH];
	const char*		arg = one_argument((const char*) args, name);

	if(cmd == 63 &&		// "read"
	   (target = get_obj_in_list_vis(ch, name, ch->carrying)) &&
	   (target == obj)) {
	    ((book_data*) sp->extra)->read(ch, name, arg);
	    return TRUE;
	}
    }

    default:
	return FALSE;
    }

    return TRUE;
}

book_data::book_data(int vnum) {
    char		buf[256];
    FILE*		fp;
    sstring_t**		chapters = 0;
    int			max = 0, cnt = 1;
    string_block	sb;
    string_block	titles;
    bool		titled = false;

    snprintf(buf, sizeof(buf), "books/%d", vnum);
    
    if(!(fp = fopen(buf, "r"))) {
	print_log("Can't open book datafile: %s", buf);
	CREATE(iChapText, sstring_t*, 1);
	iChapText[0] = ss_make("You seem to have found an empty book");
	iChapCount = 1;
	return;
    }

    while(fgets(buf, sizeof(buf), fp)) {
	if(!strcmp(buf, "#\n")) {
	    if(titled) {
		if(cnt >= max) {
		    if((max += 10) <= 10) {
			CREATE(chapters, sstring_t*, max);
		    } else {
			RECREATE(chapters, sstring_t*, max);
		    }
		}
		chapters[cnt++] = sb.make_string();
		sb.empty();
		titled = false;
	    }
	} else {
	    if(!titled) {
		titled = true;
		titles.printf("%2d.  %s\r", cnt, buf);
	    }

	    sb.append(buf);
	    sb.append("\r");
	}
    }

    if(titled) {
	if(cnt >= max) {
	    if((max += 10) <= 10) {
		CREATE(chapters, sstring_t*, max);
	    } else {
		RECREATE(chapters, sstring_t*, max);
	    }
	}
	chapters[cnt++] = sb.make_string();
	sb.empty();
    }

    chapters[0] = titles.make_string();
    iChapCount = cnt;
    iChapText = chapters;

    fclose(fp);
}

book_data::~book_data(void) {
    for(int i = 0 ; i < iChapCount ; ++i)
	ss_free(iChapText[i]);
    FREE(iChapText);
}

void book_data::read(char_data* ch, const char* name, const char* arg) {
    int	idx = atoi(arg);
    
    if(idx < 0 || idx > iChapCount)
	idx = 0;

    send_to_char(ss_data(iChapText[idx]), ch);

    if(idx == 0)
       print_ch(ch, 
		"\n\rTo read a chapter type \"read %s <chapter>\"\n\r",
		name);
}
