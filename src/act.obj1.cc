/* ************************************************************************
*  file: act.obj1.c , Implementation of commands.         Part of DIKUMUD
*  Usage : Commands mainly moving around objects.
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
*  Copyright (C) 1998-1999 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:02 $
*  $Revision: 1.30 $
************************************************************************* */

#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "trap.h"
#include "multiclass.h"
#include "utility.h"
#include "constants.h"
#include "utility.h"
#include "act.h"
#include "fight.h"
#include "find.h"
#include "util_str.h"
#include "recept.h"
#include "spells.h"
#include "race.h"
#include "utils.h"
#include "occur.h"
#include "vnum.h"
#include "util_num.h"

int get(char_data *ch,
	obj_data *obj_object, 
	obj_data *sub_object,
	bool hide_from_others) 
{
    if (sub_object) 
    {
	if (!IS_SET(sub_object->value[1], CONT_CLOSED)) 
	{
	    if((obj_object->type_flag == ITEM_MONEY &&
		((GET_GOLD(ch) < CARRY_GOLD) || 
		 (GET_TRUST(ch)>TRUST_SAINT))) ||
	       (obj_object->type_flag != ITEM_MONEY)) 
	    {
		obj_from_obj(obj_object);
		obj_to_char(obj_object, ch);
		act("You get $p from $P.",0,ch,obj_object,sub_object,TO_CHAR);
		if(!hide_from_others)
		    act("$n gets $p from $P.",1,ch,obj_object,sub_object,TO_ROOM);
		if(ScanAffects(ch,obj_object))
		    act("$p disrupts your stealth...",0,ch,obj_object,0,TO_CHAR);
	    }
	    else 
	    {
		send_to_char(
"You can not possibly carry any more coins!  Visit the bank.\n\r", ch);
		return 0;
	    }
	}
	else 
	{
	    act("$P must be opened first.",1,ch,0,sub_object,TO_CHAR);
	    return 0;
	}
    } 
    else 
    {
	/*  jdb -- 11-9 */
	if (obj_object->in_room == NOWHERE) 
	    obj_object->in_room = ch->in_room;

	if((obj_object->type_flag == ITEM_MONEY &&
	    ((GET_GOLD(ch)<CARRY_GOLD) || (GET_TRUST(ch)>TRUST_SAINT))) ||
	   (obj_object->type_flag != ITEM_MONEY)) 
	{
	    obj_from_room(obj_object);
	    obj_to_char(obj_object, ch);
	    act("You get $p.", 0, ch, obj_object, 0, TO_CHAR);
	    if(!hide_from_others)
		act("$n gets $p.", 1, ch, obj_object, 0, TO_ROOM);
	    if(ScanAffects(ch, obj_object))
		act("$p disrupts your stealth...", 0,ch,obj_object,0,TO_CHAR);
	}
	else 
	{
	    send_to_char(
"You can not possibly carry any more coins!  Visit the bank.\n\r", ch);
	    return 0;
	}
    }

    if((obj_object->type_flag == ITEM_MONEY) && 
       (obj_object->value[0]>=1))
    {
	obj_from_char(obj_object);
	if(obj_object->value[0] == 1)
	    print_ch(ch, "There was a single lousy coin.\n\r");
	else
	    print_ch(ch, "There were %d coins.\n\r", obj_object->value[0]);

	if(HARD_CARRY_LIMIT &&
	   (GET_GOLD(ch) + obj_object->value[0]) > CARRY_GOLD &&
	   (GET_TRUST(ch) <= TRUST_SAINT))
	{
	    int	more = CARRY_GOLD - GET_GOLD(ch);
	    obj_data* money = create_money(obj_object->value[0] - more);

	    GET_GOLD(ch) += more;
	    obj_object->value[0] = more;

	    print_ch(ch, "You get %d coins and drop the rest.\n\r", more);

	    act("$n drops $p on the ground.", 
		TRUE, ch, money, NULL, TO_ROOM);

	    obj_to_room(money, ch->in_room);
	}
	else
	{
	    GET_GOLD(ch) += obj_object->value[0];
	}

	if(GET_GOLD(ch) > 500000 &&
	   obj_object->value[0] > 100000 &&
	   (GET_TRUST(ch) < TRUST_IMP)) 
	{
	    print_log("%s just got %ld coins",
		      GET_REAL_NAME(ch),obj_object->value[0]);
	}

	extract_obj(obj_object);
    }
    return 1;
}

bool get_object(char_data* ch,
		obj_data* obj,
		obj_data* sub_object,
		bool hide_from_others)
{
    /*
      check for a trap (traps fire often)
    */
    if(!IsLevelOk(ch, obj, false))
	return FALSE;
  
    if (CheckForAnyTrap(ch, obj)) 
	return FALSE;

    // bypass normal carrying restrictions for money
    if(obj->type_flag != ITEM_MONEY) 
    {
	if ((IS_CARRYING_N(ch) + 1) > CAN_CARRY_N(ch)) 
	{
	    print_ch(ch, "%s : You can't carry that many items.\n\r", 
		     OBJ_SHORT(obj));
	    return FALSE;
	}

	if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) > CAN_CARRY_W(ch)) 
	{
	    print_ch(ch,"%s : You can't carry that much weight.\n\r", 
		     OBJ_SHORT(obj));
	    return FALSE;
	}
    }

    if (!CAN_WEAR(obj,ITEM_TAKE) && (GET_TRUST(ch)<=TRUST_SAINT)) 
    {
	send_to_char("You can't take that!\n\r", ch);
	return FALSE;
    }

    return get(ch, obj, sub_object, hide_from_others);
}

void do_get(char_data *ch, char *argument, int cmd)
{
    char arg1[MAX_STRING_LENGTH];
    char arg2[MAX_STRING_LENGTH];
    obj_data *sub;
    obj_data *obj;
    obj_data *next_obj;
    bool found = FALSE;
    bool fail  = FALSE;
    int type   = 3;
    char newarg[MAX_INPUT_LENGTH];
    int num, p;
  
    argument_interpreter(argument, arg1, arg2);
  
    if(IS_UID_OBJ(arg1) && GET_TRUST(ch) >= 7)
    {
	// get the object
	if((obj = get_obj_vis_world(ch, arg1, NULL)) == NULL)
	{
	    send_to_char("Can't find it.\n\r", ch);
	    return;
	}

	// find the top-level object
	for(sub = obj ; sub->in_obj ; sub = sub->in_obj)
	    ;

	// make sure it's not something bigger than we are
	if(sub->carried_by && (GET_TRUST(sub->carried_by) > GET_TRUST(ch)))
	{
	    send_to_char("They'd probably be annoyed.\n\r", ch);
	    return;
	}

	// scarf it from wherever it is right now
	if(obj->carried_by)
	    obj_from_char(obj);
	else if(obj->equipped_by)
	    unequip_char(obj->equipped_by, obj->eq_pos);
	else if(obj->in_obj)
	    obj_from_obj(obj);
	else if(obj->in_room >= 0)
	    obj_from_room(obj);

	// give it to the obnoxious twit
	obj_to_char(obj, ch);

	// print some messages
	act("$n reaches into a fold in space and grabs $p.",
	    TRUE, ch, obj, NULL, TO_ROOM);
	act("You grab $p from a fold in space.",
	    TRUE, ch, obj, NULL, TO_CHAR);

	return;
    }

    /* get type */
    if (!*arg1) {
	type = 0;
    }
    if (*arg1 && !*arg2) {
	if (!str_cmp(arg1,"all")) {
	    type = 1;
	} else {
	    type = 2;
	}
    }
    if (*arg1 && *arg2) {
	if (!str_cmp(arg1,"all")) {
	    if (!str_cmp(arg2,"all")) {
		type = 3;
	    } else {
		type = 4;
	    }
	} else {
	    if (!str_cmp(arg2,"all")) {
		type = 5;
	    } else {
		type = 6;
	    }
	}
    }
  
    switch (type) {
	/* get */
    case 0:{ 
	send_to_char("Get what?\n\r", ch); 
    } break;
	/* get all */
    case 1:{ 
	obj_data* obj;

	sub = 0;
	found = FALSE;
	fail = FALSE;
	OBJ_IN_LIST(obj, real_roomp(ch->in_room)->contents)
	    if (CAN_SEE_OBJ(ch, obj)) {
		found = TRUE;
		fail = get_object(ch, obj, NULL, false);
	    }
	END

	if (found)
	    send_to_char("OK.\n\r", ch);
	else if (!fail)
	    send_to_char("You see nothing here.\n\r", ch);
    } break;
	/* get ??? (something) */
    case 2:{
	sub = 0;
	found = FALSE;
	fail = FALSE;
	if (getall(arg1,newarg)) {
	    strcpy(arg1,newarg);
	    num = -1;
	} else if ((p = getabunch(arg1,newarg)) != 0) {
	    strcpy(arg1,newarg);
	    num = p;
	} else {
	    num = 1;
	}
    
	while (num != 0) {
	    obj = get_obj_in_list_vis(ch, arg1, 
					     real_roomp(ch->in_room)->contents);
	    if (obj){
		found = TRUE;
		if(get_object(ch, obj, NULL, false)){
		    if (num > 0) num--;
		}else{
		    num = 0;
		    fail = TRUE;
		}
	    }
	    else
		num = 0;
	}
	if(!found && !fail){
	    print_ch(ch, "You don't see %s\n\r", arg1);
	}
    } break;
	/* get all all */
    case 3:{ 
	send_to_char("You must be joking?!\n\r", ch);
    } break;
	/* get all ??? */
    case 4:{
	found = FALSE;
	fail	= FALSE; 
	sub = (obj_data *) get_obj_vis_accessible(ch, arg2);
	if (sub) {
	    if (GET_ITEM_TYPE(sub)==ITEM_CONTAINER){
		if (IS_SET(sub->value[1], CONT_CLOSED)) {
		    act("$P must be opened first.",1,ch,0,sub,TO_CHAR);
		    fail = TRUE;
		}
		else {
		    OBJ_IN_LIST(obj, sub->contains)
			/* check for trap (jdb - 11/9) */
			if(CAN_SEE_OBJ(ch, obj)){
			    found = TRUE;
			    fail = !get_object(ch, obj, sub, false);
			}
		    END;
		}
		if (!found && !fail) {
		    print_ch(ch,"You do not see anything in %s.\n\r", 
			    OBJ_SHORT(sub));
		    fail = TRUE;
		}
	    } else {
		print_ch(ch, "%s is not a container.\n\r",
			OBJ_SHORT(sub));
		fail = TRUE;
	    }
	} else { 
	    print_ch(ch, "You do not see or have the %s.\n\r", arg2);
	    fail = TRUE;
	}
    } break;
    case 5:{ 
	send_to_char("You can't take a thing from more than one container.\n\r", 
		     ch);
    } break;
	/*  
	   take ??? from ???   (is it??) 
	   */
    
    case 6:{
	found = FALSE;
	fail	= FALSE;
	sub = (obj_data *)
	    get_obj_vis_accessible(ch, arg2);
	if (sub) {
	    if (GET_ITEM_TYPE(sub) == ITEM_CONTAINER) {
		if (IS_SET(sub->value[1], CONT_CLOSED)) {
		    act("$P must be opened first.",1,ch,0,sub,TO_CHAR);
		    fail = TRUE;
		    num = 0;
		} else if (getall(arg1,newarg)) {
		    num = -1;
		    strcpy(arg1,newarg);
		} else if ((p = getabunch(arg1,newarg)) != 0) {
		    num = p;                     
		    strcpy(arg1,newarg);
		} else {
		    num = 1;
		}
	
		while (num != 0) {
	  
		    obj = get_obj_in_list_vis(ch, arg1, 
						     sub->contains);
		    if (obj){
			found = TRUE;
			if(get_object(ch, obj, sub, false)){
			    if(num>0) num--;
			}else{
			    fail = TRUE;
			    num = 0;
			}
		    }
		    else
			num = 0;
		}

		if(!found && !fail){
		    print_ch(ch,"%s does not contain the %s.\n\r",
			    OBJ_SHORT(sub), arg1);
		}
	    } else {
		print_ch(ch, "%s is not a container.\n\r",
			 OBJ_SHORT(sub));
		fail = TRUE;
	    }
	} else {
	    print_ch(ch, "You do not see or have the %s.\n\r", arg2);
	    fail = TRUE;
	}
    } break;
    }
}

void do_donate(char_data *ch, char *argument, int cmd) 
{
    char arg[MAX_INPUT_LENGTH];
    obj_data *object;
    int room;
  
    only_argument(argument, arg);

    if (!*arg) {
	send_to_char("What do you wish to donate?\n\r", ch);
	return;
    }
  
    if (!(object=get_obj_in_list_vis(ch, arg, ch->carrying))) {
	send_to_char("You can't donate what you don't have.\n\r", ch);
	return;
    }

    if (IS_SET(object->extra_flags, ITEM_NODROP) && !IS_IMMORTAL(ch)) {
	send_to_char("You can't donate it, it must be CURSED!\n\r", ch);
	return;
    }

    if(object->cost<1) {	/*can't donate corpses, worthless stuff*/
	send_to_char("Try donating something with a bit of value.\n\r",ch);
	return;
    }

    room=ch->in_room;
    char_from_room(ch);
    char_to_room(ch, DONATION_ROOM);
    act("$p materializes thanks to $n's generosity.",TRUE,ch,object,0,TO_ROOM);

    char_from_room(ch);
    char_to_room(ch, room);
    act("$n donates $p.", TRUE, ch, object, 0, TO_ROOM);
    act("You generously donate $p.", TRUE, ch, object, 0, TO_CHAR);
    obj_from_char(object);
    obj_to_room(object, DONATION_ROOM);
}

bool drop_object(char_data* ch, obj_data* obj, bool hide_from_others)
{
    if (IS_SET(obj->extra_flags, ITEM_NODROP) && !IS_IMMORTAL(ch))
    {
	send_to_char("You can't drop it, it must be CURSED!\n\r", ch);
	return false;
    }

    if(OccurToObj(obj, ch, occurDrop, 0, NULL))
	return false;

    act("You drop $p.", FALSE, ch, obj, 0, TO_CHAR);
    if(!hide_from_others)
	act("$n drops $p.", FALSE, ch, obj, 0, TO_ROOM);

    obj_from_char(obj);

    if(obj->type_flag == ITEM_TRASH) 
    {
	act("$p disappears with a puff of greasy smoke",
	    TRUE, ch, obj, 0, TO_CHAR);
	act("$p disappears with a puff of greasy smoke",
	    TRUE, ch, obj, 0, TO_ROOM);
	extract_obj(obj);
    }
    else 
	obj_to_room(obj,ch->in_room);

    return true;
}

void do_drop(char_data *ch, char *argument, int cmd) 
{
    char arg[MAX_INPUT_LENGTH];
    int amount;
    obj_data *tmp;
    obj_data *next_obj;
    bool test = FALSE;
    char newarg[MAX_INPUT_LENGTH];
    int num, p;
  
    argument = one_argument(argument, arg);
    argument = one_argument(argument, newarg);

    if(!str_cmp("coins", newarg) || !str_cmp("coin", newarg)) {
	amount = atoi(arg);
    
	if(amount<0)  	{
	    send_to_char("Sorry, you can't do that!\n\r",ch);
	    return;
	}
	if(GET_GOLD(ch)<amount)	 {
	    send_to_char("You haven't got that many coins!\n\r",ch);
	    return;
	}
	send_to_char("OK.\n\r",ch);
	if(amount==0)
	    return;
    
	act("$n drops some gold.", FALSE, ch, 0, 0, TO_ROOM);
	tmp = create_money(amount);
	obj_to_room(tmp,ch->in_room);
	GET_GOLD(ch)-=amount;
	return;
    }
  
    if (*arg) {
	if (!str_cmp(arg,"all")) {
	    if (ch->carrying.empty()) {
		send_to_char("You do not seem to have anything.\n\r", ch);
	    } else {
		OBJ_IN_LIST(tmp, ch->carrying)
		    drop_object(ch, tmp, false);
		END;

		if(NODUPLICATES)
		    do_save(ch, "", 0);
	    }
	} else {
	    /* &&&&&& */
	    if (getall(arg,newarg)) {
		num = -1;
		strcpy(arg,newarg);
	    } else if ((p = getabunch(arg,newarg)) != 0) {
		num = p;                     
		strcpy(arg,newarg);
	    } else {
		num = 1;  
	    }
      
	    while (num != 0) {
		tmp = get_obj_in_list_vis(ch, arg, ch->carrying);
		if (tmp) {
		    if(!drop_object(ch, tmp, false))
			num = 0;
		} else {
		    if (num > 0)
			send_to_char("You do not have that item.\n\r", ch);
	  
		    num = 0;
		}
		if (num > 0) num--;
	    }
	    if(NODUPLICATES)
		do_save(ch, "", 0);
	}
    } else {
	send_to_char("Drop what?\n\r", ch);
    }
}

bool put_object(char_data* ch, obj_data* obj, obj_data* cont, bool hide)
{
    if (IS_OBJ_STAT(obj, ITEM_NODROP) && !IS_IMMORTAL(ch)) 
    {
	send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
	return false;
    }
    else if (GET_ITEM_TYPE(cont) != ITEM_CONTAINER) 
    {
	print_ch(ch,"%s is not a container.\n\r",
		 OBJ_SHORT(cont));
	return false;
    }
    else if (IS_SET(cont->value[1], CONT_CLOSED)) 
    {
	send_to_char("It seems to be closed.\n\r", ch);
	return false;
    }
    else if (obj == cont) 
    {
	send_to_char("You attempt to fold it into itself, but fail.\n\r", ch);
	return false;
    }
    else if ((cont->cont_weight + obj->weight) > cont->value[0]) 
    {
	send_to_char("It won't fit.\n\r", ch);
	return false;
    }
    else
    {
	act("You put $p in $P",TRUE, ch, obj, cont, TO_CHAR);
	if(obj->carried_by)
	{
	    obj_from_char(obj);
	    obj_to_obj(obj, cont);
	}
	else
	{
	    obj_from_room(obj);
	    obj_to_obj(obj, cont);
	}

	if(!hide)
	    act("$n puts $p in $P",TRUE, ch, obj, cont, TO_ROOM);
    }

    return true;
}

void do_put(char_data *ch, char *argument, int cmd)
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    obj_data *obj;
    obj_data *cont;
    char_data *tmp_char;
    int bits,ocweight,sweight;
    char newarg[MAX_INPUT_LENGTH];
    int num, p;
  
    argument_interpreter(argument, arg1, arg2);
  
    if (!*arg1) 
	send_to_char("Put what in what?\n\r",ch);
    else if (!*arg2) 
	print_ch(ch, "Put %s in what?\n\r", arg1);
    else
    {
	if (getall(arg1, newarg)) 
	{
	    num = -1;
	    strcpy(arg1, newarg);
	}
	else if ((p = getabunch(arg1,newarg)) != 0) 
	{
	    num = p;                     
	    strcpy(arg1, newarg);
	}
	else
	    num = 1;  
      
	if (!strcmp(arg1,"all")) 
	{
	    send_to_char("sorry, you can't do that (yet)\n\r",ch);
	    return;
	}
	else 
	{
	    while (num != 0) 
	    {
		bits = generic_find(arg1, FIND_OBJ_INV,
				    ch, &tmp_char, &obj);
		if (!obj) 
		{
		    if ((num > 0) || (num == -1)) 
		    { 
			print_ch(ch, "You don't have the %s.\n\r", arg1);
		    }
		    break;
		}

		bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM,
				    ch, NULL, &cont);
		if (!cont) 
		{
		    print_ch(ch, "You don't have the %s.\n\r", arg2);
		    break;
		}
		else if(!put_object(ch, obj, cont, false))
		{
		    break;
		}
		num--;
	    }
	    if(NODUPLICATES)
		do_save(ch, "", 0);
	}
    }
}

void throw_weapon(obj_data *o, int dir, char_data *targ, 
                  char_data *ch, int att_type)
{
    int range, maxrange, found, room;

    maxrange=1;
    if (att_type==SKILL_ARCHERY) /* fired missile from weapon */
      maxrange=ch->equipment[WEAR_ONHAND]->value[2];

    range=0;
    found=FALSE;
    room=ch->in_room;

    while (range<maxrange && !found) {
      range++;
      room=real_roomp(room)->dir_option[dir]->to_room;
      if (room!=targ->in_room) {
	print_ch(ch,"%s from %s flies by!\n\r",OBJ_SHORT(o),dir_from[dir]);
      } else {
        found=TRUE;
      }
    }

    if (!found) {
      send_to_char("Your attempt falls short of your target.\n\r", ch);
      act("$n's attempt falls short of $s target.\n\r",TRUE,ch,0,0,TO_ROOM);
      if (att_type==SKILL_ARCHERY && number(1, 100) < o->value[0]) {
	print_ch(ch,"%s from %s hits the ground and snaps.\n\r",
		OBJ_SHORT(o),dir_from[dir]);
        extract_obj(o);
      } else {
        print_ch(ch,"%s from %s hits the ground.\n\r",
		OBJ_SHORT(o),dir_from[dir]);
        obj_to_room(o, room);
      }
      return;
    }

    range_hit(ch, targ, o, dir, range);
}

void do_load(char_data *ch, char *argument, int cmd)
{
   obj_data *fw, *ms;
   char arg1[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];

   fw = ch->equipment[WEAR_ONHAND];
   if ((!fw)||(fw->type_flag!=ITEM_FIREWEAPON)) { 
      send_to_char("You must be wielding the projectile weapon you want to load.\n\r",ch);
      return;
   }
   if (GET_STR(ch)<fw->value[0]) {
      send_to_char("You aren't strong enough to draw such a mighty weapon.\n\r",ch);
      return;
   }
   if (ch->equipment[LOADED]) {
      if (CAN_CARRY_N(ch)!=IS_CARRYING_N(ch)) {
         ms = unequip_char(ch, LOADED);
         act("You first unload $p.",TRUE,ch,ms,0,TO_CHAR);
         obj_to_char(ms, ch);
         act("$n unloads $p.",FALSE,ch,ms,0,TO_ROOM);
      } else {
         send_to_char("Your hands are to full to unload.\n\r",ch);
         return;
      }
   }

   half_chop(argument, arg1, arg2);
   if (!*arg1) {
      send_to_char("You must specify the projectile to load!\n\r",ch);
      return;
   }
   ms = get_obj_in_list_vis(ch, arg1, ch->carrying); 
   if (!ms) {
      send_to_char("You don't seem to have that.\n\r",ch);
      return;
   }
   if (ms->type_flag!=ITEM_MISSILE) {
      act("$p is not a valid missile.",TRUE,ch,ms,0,TO_CHAR);
      return;
   }
   if (ms->value[3]!=fw->value[3]) {
      act("You can't load $p in that sort of weapon.",TRUE,ch,ms,0,TO_CHAR);
      return;
   }

   obj_from_char(ms);
   equip_char(ch,ms,LOADED);
   act("You load $p.",TRUE,ch,ms,0,TO_CHAR);
   act("$n loads $p.",FALSE,ch,ms,0,TO_ROOM);
   WAIT_STATE(ch, PULSE_VIOLENCE);
}

int clearpath(char_data *ch, int room, int direc)
{
   room_data*		from;
   room_direction_data*	fromexit = 0;
   room_direction_data*	toexit = 0;
   room_data*		to = 0;
   
   if(!(from = real_roomp(room)) ||
      !(fromexit = from->dir_option[direc]) ||
      !(to = real_roomp(fromexit->to_room)) ||
      !CAN_GO(from, direc) ||
      from->zone != to->zone ||
      IS_SET(fromexit->exit_info, EX_CLOSED) ||
      (!IS_SET(fromexit->exit_info, EX_ISDOOR) && fromexit->exit_info > 0) ||
      !(toexit = to->dir_option[rev_dir[direc]]) ||
      (toexit->to_room != room))
       return 0;

   return to->number;
}

bool give_object(char_data* ch, obj_data* obj, char_data* vict, bool hide)
{
    if (IS_OBJ_STAT(obj, ITEM_NODROP) && !IS_IMMORTAL(ch)) 
    {
	send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
	return false;
    }
      
    if ((1+IS_CARRYING_N(vict)) > CAN_CARRY_N(vict))	
    {
	act("$N seems to have $S hands full.", 0, ch, 0, vict, TO_CHAR);
	return false;
    }

    if(!IsLevelOk(vict, obj, hide))
    {
	act("$N is too much of a wimp.", 0, ch, 0, vict, TO_CHAR);
	return false;
    }

    if ((GET_OBJ_WEIGHT(obj)+IS_CARRYING_W(vict)) >
	CAN_CARRY_W(vict))   
    {
	act("$E can't carry that much weight.",
	    0, ch, 0, vict, TO_CHAR);
	return false;
    }
    if(OccurToObj(obj, vict, occurGive, 0, NULL))
	return false;

    obj_from_char(obj);
    obj_to_char(obj, vict);

    if(!hide)
    {
	act("$n gives $p to $N.", 1, ch, obj, vict, TO_NOTVICT);
	act("$n gives you $p.", 0, ch, obj, vict, TO_VICT);
    }
    act("You give $p to $N", 0, ch, obj, vict, TO_CHAR);
            
    OccurToMob(vict, ch, occurReceive, 0, (const char*) obj);
	    
    if(ScanAffects(vict,obj))
	send_to_char("Your stealth is disrupted by your newfound item...\n\r", vict);

    return true;
}

void do_give(char_data *ch, char *argument, int cmd)
{
    char obj_name[MAX_INPUT_LENGTH], vict_name[MAX_INPUT_LENGTH];
    char arg[MAX_INPUT_LENGTH], newarg[MAX_STRING_LENGTH];
    int amount, num, p;
    char_data *vict;
    obj_data *obj;
  
    argument=one_argument(argument,obj_name);
    if(is_number(obj_name))
    {
        if(newstrlen(obj_name) >= 10)
          obj_name[10] = '\0';
	amount = atoi(obj_name);
	argument=one_argument(argument, arg);
	if (str_cmp("coins",arg) && str_cmp("coin",arg))
	{
	    send_to_char("Sorry, you can't do that (yet)...\n\r",ch);
	    return;
	}
	if(amount<0)
	{
	    send_to_char("Sorry, you can't do that!\n\r",ch);
	    return;
	}
	if((GET_GOLD(ch)<amount) && 
	   (IS_NPC(ch) || (GET_TRUST(ch) < TRUST_DEMIGOD)))
	{
	    send_to_char("You haven't got that many coins!\n\r",ch);
	    return;
	}

	argument=one_argument(argument, vict_name);

	if(!*vict_name)
	{
	    send_to_char("To who?\n\r",ch);
	    return;
	}

	if (!(vict = get_char_room_vis(ch, vict_name)))	{
	    send_to_char("To who?\n\r",ch);
	    return;
	}

        if (IS_SET(vict->mob_act, ACT_LIQUID)) {
	    send_to_char("You can't give anything to that.\n\r", ch);
	    return;
        }

	if (ch == vict) 
	{
	    send_to_char(
"Why would you want to give something to yourself?!\n\r", ch);
	    return;
	}

	if((GET_GOLD(vict) + (HARD_CARRY_LIMIT ? amount : 0) < CARRY_GOLD) ||
	   (GET_TRUST(vict)>TRUST_SAINT) ||
	   (GET_TRUST(ch)>TRUST_SAINT))
	{
	    send_to_char("Ok.\n\r",ch);
	    print_ch(vict,"%s gives you %d gold coins.\n\r",
		    PERS(ch,vict),amount);
	    act("$n gives some gold to $N.", 1, ch, 0, vict, TO_NOTVICT);
	    if (IS_NPC(ch) || (GET_TRUST(ch) < TRUST_DEMIGOD))
		GET_GOLD(ch)-=amount;
	    GET_GOLD(vict)+=amount;

	    OccurToMob(vict, ch, occurPay, 0, (const char*) amount);
	    
	    SaveChar(NULL, ch, AUTO_RENT, 0);

	    if ((GET_GOLD(vict) > 500000) &&
		(amount > 100000) &&
		(GET_TRUST(ch) < TRUST_IMP))
	    {
		print_see_log(ch, "%s gave %d coins to %s",
			      GET_REAL_NAME(ch), amount, GET_REAL_NAME(vict));
	    }
	}
	else
	{
	    send_to_char(
"That person can not possibly hold that many more coins.\n\r",ch);
	    send_to_char(
"You can not possibly hold that many more coins!  Visit a bank.\n\r", vict);
	}
    }
    else
    {
	bool found = false;

	argument=one_argument(argument, vict_name);
    
	if (!*obj_name || !*vict_name)	{
	    send_to_char("Give what to who?\n\r", ch);
	    return;
	}
	/* &&&& */
	if (getall(obj_name,newarg)) 
	{
	    num = -1;
	    strcpy(obj_name,newarg);
	}
	else if ((p = getabunch(obj_name,newarg)) != 0) 
	{
	    num = p;                     
	    strcpy(obj_name,newarg);
	}
	else
	    num = 1;  
    
	if (!(vict = get_char_room_vis(ch, vict_name)))	
	{
	    send_to_char("No one by that name around here.\n\r", ch);
	    return;
	}

	if (IS_SET(vict->mob_act, ACT_LIQUID)) 
	{
	    send_to_char("You can't give anything to that.\n\r", ch);
	    return;
	}

	if (vict == ch) 
	{
	    send_to_char("Ok.\n\r", ch);
	    return;
	}

	while (num != 0) 
	{
	    if (!(obj = get_obj_in_list_vis(ch, obj_name, ch->carrying))
		|| !give_object(ch, obj, vict, false))
		break;

	    if (num > 0) num--;

	    found++;
	}

	if(!found)
	    send_to_char("You do not seem to have that.\n\r", ch);

	if(NODUPLICATES)
	{
	    do_save(ch, "", 0);
	    do_save(vict, "", 0);
	}
    }
}

