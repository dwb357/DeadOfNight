/*
*
*  $Author: dwb $
*  $Date: 1998/06/20 02:23:47 $
*  $Revision: 1.43 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_errno
#include <errno.h>
#endif

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "interp.h"
#include "util_str.h"
#include "multiclass.h"
#include "act.h"
#include "utility.h"
#include "util_num.h"
#include "recept.h"
#include "utils.h"
#include "find.h"
#include "spell_util.h"
#include "occur.h"
#include "vnum.h"
#include "CTaggedFile.h"
#include "CTaggedFactory.h"
#include <fstream.h>
#include "util_mem.h"
#include "CBitMap.h"
#include "constants.h"

/* ********************************************************************
*  Special procedures for rooms                                       *
******************************************************************** */

int pet_shops(struct room_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char buf[MAX_STRING_LENGTH], pet_name[MAX_INPUT_LENGTH];
    char *argument;
    int pet_room, count=0;
    struct char_data *pet;
  
    if(type != occurCommand)
	return FALSE;
    
    if(!IS_PC(ch))
	return FALSE;

    pet_room = targ->number + 1;
  
    if (cmd==59) {		/* List */
	send_to_char("Available pets are:\n\r", ch);
	for(pet = real_roomp(pet_room)->people; pet; pet = pet->next_in_room) {
	    if(!IS_PC(pet) && (6 * GET_EXP(pet)) > 0)
		print_ch(ch, "%8ld - %s\n\r", 6*GET_EXP(pet), GET_NAME(pet));
	}
	return(TRUE);
    } else if (cmd==56) {	/* Buy */
    
	if(!IS_PC(ch))
	{
	    send_to_char("Not in my store!\n\r", ch);
	    return TRUE;
	}

	argument = one_argument((char *)arg, buf);
	only_argument(argument, pet_name);
	/* Pet_Name is for later use when I feel like it */

	if(!CountFollowers(ch, NULL))
	    return(TRUE);

	EACH_FOLLOWER(iter, pet, ch)
	    {
		if (!IS_PC(pet))
		    count++;
	    }
	END_AITER(iter);

        if (count>=3) {
            send_to_char("Sorry, but SPCA rules forbid ownership of more than three pets.\n\r", ch);
            return (TRUE);
        }

        if (!(pet = get_char_room(buf, pet_room))) {
	    send_to_char("There is no such pet!\n\r", ch);
	    return(TRUE);
	}
    
	if (((GET_EXP(pet) * 6) < 0) ||
	    (GET_GOLD(ch) < (GET_EXP(pet)*6)))
	{
	    send_to_char("You don't have enough gold!\n\r", ch);
	    return(TRUE);
	}
    
	GET_GOLD(ch) -= GET_EXP(pet)*6;
    
	pet = make_mobile(pet->nr, REAL);
	GET_EXP(pet) = 0;
	SET_BIT(pet->affected_by, AFF_CHARM);
    
	if (*pet_name) {
	    sprintf(buf,"%s %s", GET_IDENT(pet), pet_name);
	    ss_free(pet->name);
	    pet->name = ss_make(buf);
      
	    sprintf(buf,"%sA small sign on a chain around the neck says 'My Name is %s'\n\r",
		    ss_data(pet->description), pet_name);
	    ss_free(pet->description);
	    pet->description = ss_make(buf);
	}
    
	char_to_room(pet, ch->in_room);
	add_follower(pet, ch, false);
    
	IS_CARRYING_W(pet) = 0;
	IS_CARRYING_N(pet) = 0;
    
	send_to_char("May you enjoy your pet.\n\r", ch);
	act("$n bought $N as a pet.",FALSE,ch,0,pet,TO_ROOM);
    
	return(TRUE);
    }
  
    /* All commands except list and buy */
    return(FALSE);
}

int dump(struct room_data* rp, struct char_data *ch,
	 OccurType type, int cmd, const void *arg, SpecialProc *sp) 
{
    struct obj_data *k;
    int value=0;
    
    if(!rp)
	return FALSE;
    
    /* clean up the room just in case trash got left around somehow */
    while((k = rp->contents) != NULL)
    {
	if(rp->people)
	    act("$p vanishes in a puff of smoke.", 
		TRUE, rp->people, k, NULL, TO_ROOM);
	extract_obj(k);
    }

    if(type != occurCommand || cmd != 60)
	return FALSE;

    do_drop(ch, (char *) arg, cmd);
  
    value = 0;
  
    while((k = rp->contents) != NULL)
    {
	act("$p vanishes in a puff of smoke.", 
	    TRUE, ch, k, NULL, ACT_TO_ROOM | ACT_TO_CHAR);

	if((k->cost <= 0) || (k->type_flag == ITEM_SCROLL))
	    value += 1;
	else
	    value += bound(1, (int) k->cost / 4, 1000);

	extract_obj(k);
    }
  
    if (value) 	
    {
	act("You are awarded for outstanding performance.", 
	    FALSE, ch, 0, 0, TO_CHAR);
	act("$n has been awarded for being a good citizen.", 
	    TRUE, ch, 0,0, TO_ROOM);
    
	if (GET_MAX_LEVEL(ch) < 3)
	    gain_exp(ch, min(100, value), TRUE);
	else
	    GET_GOLD(ch) += value;
    }

    return TRUE;
}



/*
**  donation room
*/
int Donation(struct room_data* rp, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp) 
{
    char check[MAX_INPUT_LENGTH], *tmp;

    if ((type != occurCommand) || ((cmd != 10) && (cmd != 167)))
	return(FALSE);

    tmp = one_argument((char *)arg, check);

    if (*check) {
	if (strncmp(check, "all", 3)==0) {
	    send_to_char("Now now, that would be greedy!\n\r", ch);
	    return(TRUE);
	}
    }
    return(FALSE);
}


/* Function related to the feed_lock special procedure */
struct obj_data *find_key(struct char_data *ch, int key)
{
    struct obj_data* o;
    
    if(ch->equipment[WEAR_OFFHAND])
	if(ObjVnum(ch->equipment[WEAR_OFFHAND]) == key)
	    return ch->equipment[WEAR_OFFHAND];

    for(o=ch->carrying; o; o=o->next_content)
	if(ObjVnum(o) == key)
	    return o;

    return 0;
}

int feed_lock(struct room_data* rp, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{	
    struct obj_data *obj;
    int door;
    struct room_direction_data* exit;
    
    if ((type != occurCommand) || (cmd != 102))
	return FALSE;

    if(find_container(ch, (char *) arg, NULL, &door)) return FALSE;
    exit = EXIT(real_roomp(ch->in_room), door);
    if (!(obj=find_key(ch, exit->key))) return FALSE;
    if (IS_SET(exit->exit_info, EX_LOCKED))
    {
	do_unlock(ch, (char *)arg, cmd);
	act("The Lock looks at $p.\n\rthe Lock grins evily.\n\r\n\r",
	    TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
	act("Hey!. The Lock has eaten $p.\n\r",
	    TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
	act("The Lock says 'more food ..more food.. I'm still hungry'\n\r",
	    TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR); 

	if (ch->equipment[WEAR_OFFHAND]==obj)
	    unequip_char(ch, WEAR_OFFHAND);
	extract_obj(obj); 
	return TRUE;
    } 
    return FALSE;
}


/* Idea of the LockSmith is functionally similar to the Pet Shop */
/* The problem here is that each key must somehow be associated  */
/* with a certain  My idea is that the players name will  */
/* appear as the another Extra description keyword, prefixed     */
/* by the words 'item_for_' and followed by the player name.     */
/* The (keys) must all be stored in a room which is (virtually)  */
/* adjacent to the room of the lock smith.                       */

int pray_for_items(struct room_data* rp, struct char_data *ch,
		   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char buf[256];
    int key_room, gold;
    bool found;
    struct obj_data *tmp_obj, *obj;
    struct extra_descr_data *ext;
  
    if (type != occurCommand || cmd != 176) /* pray to get the stuff */
	return FALSE;
  
    key_room = 1 + rp->number;
  
    strcpy(buf, "item_for_");
    strcat(buf, GET_NAME(ch));
  
    gold = 0;
    found = FALSE;
  
    for (tmp_obj = real_roomp(key_room)->contents; tmp_obj; tmp_obj = tmp_obj->next_content)
	for(ext = tmp_obj->ex_description; ext; ext = ext->next)
	    if (str_cmp(buf, ss_data(ext->keyword)) == 0) {
		if (gold == 0) {
		    gold = 1;
		    act("$n kneels and at the altar and chants a prayer to Odin.",
			FALSE, ch, 0, 0, TO_ROOM);
		    act("You notice a faint light in Odin's eye.",
			FALSE, ch, 0, 0, TO_CHAR);
		}
		if(!(obj = make_object(tmp_obj->item_number, REAL)))
		    return TRUE;
		obj_to_room(obj, ch->in_room);
		act("$p slowly fades into existence.",TRUE,ch,obj,0,TO_ROOM);
		act("$p slowly fades into existence.",TRUE,ch,obj,0,TO_CHAR);
		gold += obj->cost;
		found = TRUE;
	    }
  
  
    if (found) {
	GET_GOLD(ch) -= gold;
	GET_GOLD(ch) = max((dword) 0, GET_GOLD(ch));
	return TRUE;
    }
  
    return FALSE;
}

int kings_hall(struct room_data* rp, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (type != occurCommand || cmd != 176)
	return(0);

    do_action(ch, (char *) arg, 176);

    send_to_char("Your feel a strong force pull at your being!\n\r", ch);
    act("$n is struck by a bright beam of light.", TRUE, ch, 0, 0,
	TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, ROOM_ASTRAL_ENTRY);
    do_look(ch, "", 15);
    return(1);
}

int bank (struct room_data* rp, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int money;
  
    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
	return FALSE;
	
    money = atoi((char *) arg);
  
    if (IS_NPC(ch))
    {
	send_to_char("I'm sorry, but we don't deal with monsters!  Shoo!\n\r",
		     ch);
	return(TRUE);
    }

    if(check_convict(ch, NULL))
    {
	act("The teller looks pointedly between you and a poster on the wall.",
	    TRUE, ch, NULL, NULL, TO_CHAR);
	act("The teller looks pointedly between $n and a poster on the wall.",
	    TRUE, ch, NULL, NULL, TO_ROOM);
	return TRUE;
    }	

    if (GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000) {
	send_to_char("I'm sorry, but we can no longer hold more than 800000 coins per level.\n\r", ch);
	GET_GOLD(ch) += GET_BANK(ch)-GET_MAX_LEVEL(ch)*800000;
	GET_BANK(ch) = GET_MAX_LEVEL(ch)*800000;
    }

    /*deposit*/
    if (cmd==219) {
	if (money > GET_GOLD(ch)) {
	    send_to_char("You don't have enough for that!\n\r", ch);
	    return(TRUE);
	} else if (money <= 0) {
	    send_to_char("Go away, you bother me.\n\r", ch);
	    return(TRUE);
	} else if (money + GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000) {
	    send_to_char("I'm sorry, Regulations only allow us to ensure 800000 coins per level.\n\r",ch);
	    return(TRUE);
	} else {
	    send_to_char("Thank you.\n\r",ch);
	    GET_GOLD(ch) = GET_GOLD(ch) - money;
	    GET_BANK(ch) = GET_BANK(ch) + money;
	    print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	    SaveChar(NULL, ch, ch->in_room, FALSE);
	    return(TRUE);
	}
	/*withdraw*/

    } else if (cmd==220) {

	if (money > GET_BANK(ch)) {
	    send_to_char("You don't have enough in the bank for that!\n\r", ch);
	    return(TRUE);
	} else if (money <= 0) {
	    send_to_char("Go away, you bother me.\n\r", ch);
	    return(TRUE);
	} else {
	    if((GET_GOLD(ch)<2000000) || (GET_TRUST(ch)>TRUST_SAINT)) {
		send_to_char("Thank you.\n\r",ch);
		GET_GOLD(ch) = GET_GOLD(ch) + money;
		GET_BANK(ch) = GET_BANK(ch) - money;
		print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
		return(TRUE);
	    } else {
		send_to_char("You can not possibly carry any more coins!  Make a deposit.\n\r", ch);
	    }
	}
    } else if (cmd == 221) {
	print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	return(TRUE);
    }
    return(FALSE);
}


int pawnshop (struct room_data* rp, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *temp1;
    int cost, discount, vone, vtwo;
    char argm[MAX_INPUT_LENGTH];

    if (type != occurCommand || (cmd != 56) && (cmd != 57) && (cmd != 58))
	return(FALSE);
 
    switch(cmd)
    {
    case 56:
	send_to_char("Sorry bud, I only BUY stuff!", ch);
	break;

    case 58:
	only_argument((char *) arg, argm);
	if(!(*argm))	
	{
	    send_to_char("What do you want to value??\n\r", ch);
	    return TRUE;
	}
  
	if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) 	
	{
	    send_to_char("You are not carrying that item!\n\r", ch);
	    return TRUE;
	}
  
	if (IS_OBJ_STAT(temp1, ITEM_NODROP)) 
	{
	    send_to_char
		("You can't let go of it, it must be CURSED!\n\r", ch);
	    return TRUE;
	}

	cost = temp1->cost;
	vone = (int)(cost*.15);
	vtwo = (int)(cost*.31);

	if(vtwo>100000)
	    vtwo=100000;	/* max of 100k for any single item */

	/* stop people from selling scrolls they create for too much */
	if(temp1->type_flag==ITEM_SCROLL) 
	{
	    vone = 1;
	    vtwo = 50;
	}

        print_ch(ch,"I value this item at %d to %d coins.'\n\r", vone, vtwo);
	break;
	
    case 57:
	only_argument((char *) arg, argm);
  
	if(!(*argm))	
	{
	    send_to_char("What do you want to pawn??\n\r", ch);
	    return TRUE;
	}
  
	if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) 
	{
	    send_to_char("You are not carrying that item!\n\r", ch);
	    return TRUE;
	}
  
	if (IS_OBJ_STAT(temp1, ITEM_NODROP)) 
	{
	    send_to_char
		("You can't let go of it, it must be CURSED!\n\r", ch);
	    return TRUE;
	}

	if (GET_GOLD(ch)>2000000) 
	{
	    send_to_char("My, your pouch is full, visit a bank.\n\r", ch);
	    return TRUE;
	}

	cost = temp1->cost;
	discount = 7 + number(7,24);
	cost = cost * discount / 100;
	if(temp1->type_flag==ITEM_SCROLL)
	    cost = number(1,50);

	if(cost>100000)
	    cost=100000;

	print_ch(ch,"Slick Willy gives you %d coins!\n\r", cost);
	act("$n pawns $p.", FALSE, ch, temp1, 0, TO_ROOM);

	GET_GOLD(ch) += cost;
	PAWN_SHOP += cost;	/* keep track of all this money,
				   make sure nothing goes out of control */ 
	obj_from_char(temp1);
	if (temp1 == NULL) 
	{
	    send_to_char("As far as I am concerned, you are out..\n\r",ch);
	    return TRUE;
	}

	extract_obj(temp1);
	break;
    }
    
    return TRUE;
}


void SaveRoomObjects(room_data* rp)
{    
    char	buf[256];
    CBitMap	map(top_of_objt);
    obj_data*	next;
    obj_data*	obj;

    sprintf(buf, "rooms/%ld", rp->number);
    
    fstream	stream(buf, ios::out);
    if(!stream.is_open())
    {
	print_log("SaveRoomObjects: %s: %s", buf, strerror(errno));
	return;
    }

    CTaggedFile	file(&stream);
    
    for(obj = rp->contents ; obj ; obj = next)
    {
	next = obj->next_content;
	
	if(!obj->cost || !obj->cost_per_day || 
	   obj->type_flag == ITEM_KEY || obj->type_flag == ITEM_TRASH)
	    extract_obj(obj);
	else if(!map[obj->item_number])
	{
	    map.Set(obj->item_number);
	    obj->WriteObject(file);
	}
    }
}

void LoadRoomObjects(room_data* rp)
{    
    char	buf[256];
    MTaggedObject*	tag;
    
    sprintf(buf, "rooms/%ld", rp->number);
    
    fstream	stream(buf, ios::in);
    if(!stream.is_open())
    {
	print_log("LoadRoomObjects: %s: %s", buf, strerror(errno));
	return;
    }

    CTaggedFile	file(&stream, CTaggedFactory::gFactory);
    
    while((tag = file.ReadObject()) != NULL)
    {
	if(tag->GetClass() != "obj_data")
	    print_log("Room File: Bad object class: %s",
		      tag->GetClass().c_str());
	else
	{
	    obj_data*	obj = (obj_data*) tag->GetBase();
	    
	    obj_to_world(obj);
	    obj_to_room(obj, rp->number);
	}
    }
}

class rs_event_t : public event_t
{
public:
    rs_event_t(dword room, SpecialProc* proc) :
	event_t("room saver: %d", room)
    {
	m_room = room;
	m_proc = proc;
    }

    ~rs_event_t(void)
    {
	m_proc->extra = 0;
    }

    void process(int now)
    {
	room_data*		rp = real_roomp(m_room);
    
	if(rp)
	    SaveRoomObjects(rp);

	delete this;
    }

private:
    dword		m_room;
    SpecialProc*	m_proc;
};

int room_saver(struct room_data* rp, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    static int loading = 0;
    
    switch(type)
    {
    case occurDelete:
	if(sp->extra)
	{
	    delete (rs_event_t*) sp->extra;
	    sp->extra = 0;
	}
	break;

    case occurCreate:
	loading++;
	LoadRoomObjects(rp);
	loading--;
	break;
	
    case occurDropped:
    {
	obj_data* obj = (obj_data*) arg;

	if(obj->type_flag == ITEM_KEY)
	{
	    send_to_room("The key shatters as it hits the floor.\n\r", 
			 rp->number);
	    extract_obj(obj);
	    return TRUE;
	}
	if(obj->type_flag == ITEM_TRASH || !obj->cost || !obj->cost_per_day)
	{
	    send_to_room("The trash disappears as it hits the floor.\n\r",
			 rp->number);
	    extract_obj(obj);
	    return TRUE;
	}

	// fall through
    }

    case occurPicked:
	if(!loading && !sp->extra)
	{
	    rs_event_t*	event = new rs_event_t(rp->number, sp);
	    event->queue(next_pulse(1), TRUE);
	    sp->extra = (dword) event;
	}
	return TRUE;
    }

    return FALSE;
}

class reclose_event_t : public event_t
{
public:
    reclose_event_t(dword room, int dir) 
	: event_t("recloser: %ld, %d", room, dir)
    {
	m_room = room;
	m_dir = dir;
	queue(next_pulse(12), TRUE);
    }
    
    void process(int now) {
	room_data*		rp = real_roomp(m_room);
	room_direction_data*	exit;

	if(rp &&
	   (exit = rp->dir_option[m_dir]) && 
	   !IS_SET(exit->exit_info, EX_CLOSED))
	{
	    char			mesg[256];

	    sprintf(mesg, "The %s closes.\n\r", exit->keyword);
	    SET_BIT(exit->exit_info, EX_CLOSED);
	    send_to_room(mesg, rp->number);

	    if((rp = real_roomp(exit->to_room)) &&
	       (exit = rp->dir_option[rev_dir[m_dir]]))
	    {
		SET_BIT(exit->exit_info, EX_CLOSED);
		send_to_room(mesg, rp->number);
	    }
	}

	delete this;
    }

private:
    dword	m_room;
    int		m_dir;
};

int diablo_gate(struct room_data* rp, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type == occurHuh && !strcmp((char*) arg, "kneel"))
    {
	char			buf[256];
	room_direction_data*	exit;

	send_to_char("You kneel before the statue.\n\r", ch);
	act("$n kneels before the statue.",
	    TRUE, ch, 0, 0, TO_ROOM);

	if(((exit = rp->dir_option[DOWN]) != 0) &&
	   IS_SET(exit->exit_info, EX_CLOSED))
	{
	    room_data*		r = 0;
	    char		mesg[256];

	    sprintf(mesg, "The %s opens.\n\r", exit->keyword);
	    REMOVE_BIT(exit->exit_info, EX_CLOSED);
	    send_to_room(mesg, rp->number);

	    if((r = real_roomp(exit->to_room)) &&
	       (exit = r->dir_option[rev_dir[DOWN]]))
	    {
		REMOVE_BIT(exit->exit_info, EX_CLOSED);
		send_to_room(mesg, r->number);
	    }

	    new reclose_event_t(rp->number, DOWN);
	}

	return TRUE;
    }

    return FALSE;
}


int lunar_boat(struct room_data* rp, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char *room, what[MAX_INPUT_LENGTH];
    switch(type)
    {
    case occurInit:
	room = (char *) arg;
	while (*room && isspace(*room)) room++;
	sp->extra = atoi(room);
	break;

    case occurCommand:
	room = one_argument((char *)arg, what);
	
	if(cmd == 282 &&           // jump
	   (!strcmp(what, "overboard") || !strcmp(what, "ship")))
	    if (real_roomp(sp->extra) != NULL) {
		act("$n jumps over the side of the ship!",
		    TRUE, ch, 0, 0, TO_ROOM);
		send_to_char("You dive over the side of the ship!\n\r", ch);

		char_from_room(ch);
		char_to_room(ch, sp->extra);
		do_look(ch, "", 15);
		
		return TRUE;
	    }
	break;
    }

    return FALSE;
}

int kill_shift(struct room_data* rp, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
     if(type == occurCommand && cmd == 381)
     {
	 send_to_char("A strange force holds your cells in place.\n\r", ch);
	 return TRUE;
     }
     return FALSE;
}
