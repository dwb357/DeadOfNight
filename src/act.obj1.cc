/* ************************************************************************
*  file: act.obj1.c , Implementation of commands.         Part of DIKUMUD
*  Usage : Commands mainly moving around objects.
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
*  Copyright (C) 1998-1999 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:34 $
*  $Revision: 1.56 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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

bool get(char_data *ch,
        obj_data *obj_object,
        obj_data *sub_object,
        bool hide_from_others) {
    if (sub_object) {
        if (!IS_SET(sub_object->value[1], CONT_CLOSED)) {
            if((obj_object->type_flag != ITEM_MONEY) ||
                    can_carry_gold(ch, NULL, obj_object->value[0], true)) {
                obj_from_obj(obj_object);
                obj_to_char(obj_object, ch);
                act("You get $p from $P.",0,ch,obj_object,sub_object,TO_CHAR);
                if(!hide_from_others)
                    act("$n gets $p from $P.",1,ch,obj_object,sub_object,TO_ROOM);
                if(ScanAffects(ch,obj_object))
                    act("$p disrupts your stealth...",0,ch,obj_object,0,TO_CHAR);
            } else {
                return false;
            }
        } else {
            act("$P must be opened first.",1,ch,0,sub_object,TO_CHAR);
            return false;
        }
    } else {
        /*  jdb -- 11-9 */
        if (obj_object->in_room == NOWHERE)
            obj_object->in_room = ch->in_room;

        if((obj_object->type_flag != ITEM_MONEY) ||
                can_carry_gold(ch, NULL, obj_object->value[0], true)) {
            obj_from_room(obj_object);
            obj_to_char(obj_object, ch);
            act("You get $p.", false, ch, obj_object, 0, TO_CHAR);
            if(!hide_from_others)
                act("$n gets $p.", true, ch, obj_object, 0, TO_ROOM);
            if(ScanAffects(ch, obj_object))
                act("$p disrupts your stealth...", false,ch,obj_object,0,TO_CHAR);
        } else {
            return false;
        }
    }

    if((obj_object->type_flag == ITEM_MONEY) &&
            (obj_object->value[0]>=1)) {
        obj_from_char(obj_object);
        if(obj_object->value[0] == 1)
            print_ch(ch, "There was a single lousy coin.\n\r");
        else
            print_ch(ch, "There were %ld coins.\n\r", obj_object->value[0]);

        GET_GOLD(ch) += obj_object->value[0];

        if(GET_GOLD(ch) > 500000 &&
                obj_object->value[0] > 100000 &&
                (GET_TRUST(ch) < TRUST_IMP)) {
            print_log("%s just got %ld coins",
                      GET_REAL_NAME(ch).c_str(),obj_object->value[0]);
        }

        extract_obj(obj_object);
    }
    return true;
}

bool get_object(char_data* ch,
                obj_data* obj,
                obj_data* sub_object,
                bool hide_from_others) {
    /*
      check for a trap (traps fire often)
    */
    if(!IsLevelOk(ch, obj, false))
        return false;

    if (CheckForAnyTrap(ch, obj))
        return false;

    // bypass normal carrying restrictions for money
    if(obj->type_flag != ITEM_MONEY&&!IS_GOD(ch)) {
        if ((IS_CARRYING_N(ch) + 1) > CAN_CARRY_N(ch)) {
            print_ch(ch, "%s : You can't carry that many items.\n\r",
                     OBJ_SHORT(obj).c_str());
            return false;
        }

        if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) > CAN_CARRY_W(ch)) {
            print_ch(ch,"%s : You can't carry that much weight.\n\r",
                     OBJ_SHORT(obj).c_str());
            return false;
        }
    }

    if (!CAN_WEAR(obj,ITEM_TAKE) && (GET_TRUST(ch)<=TRUST_SAINT)) {
        send_to_char("You can't take that!\n\r", ch);
        return false;
    }

    return get(ch, obj, sub_object, hide_from_others);
}

void do_get(COMMAND_ARGS) {
    char arg1[MAX_STRING_LENGTH];
    char arg2[MAX_STRING_LENGTH];
    obj_data *sub;
    obj_data *obj;
    char_data* carrier;
    bool found = false;
    bool fail  = false;
    int type   = 3;
    char newarg[MAX_INPUT_LENGTH];
    int num, p;

    argument_interpreter(argument, arg1, arg2);

    if(IS_UID_OBJ(arg1) && GET_TRUST(ch) >= 7) {
        // get the object
        if((obj = get_obj_vis_world(ch, arg1, NULL)) == NULL) {
            send_to_char("Can't find it.\n\r", ch);
            return;
        }

        // find the top-level object
        for(sub = obj ; FindObject(sub->in_obj) ; sub = FindObject(sub->in_obj))
            ;

        // make sure it's not something bigger than we are
        if((carrier=FindChar(sub->carried_by)) && (GET_TRUST(carrier) > GET_TRUST(ch))) {
            send_to_char("They'd probably be annoyed.\n\r", ch);
            return;
        }

        // scarf it from wherever it is right now
        if(obj->carried_by)
            obj_from_char(obj);
        else if((carrier=FindChar(obj->equipped_by)))
            unequip_char(carrier, obj->eq_pos);
        else if(obj->in_obj)
            obj_from_obj(obj);
        else if(obj->in_room >= 0)
            obj_from_room(obj);

        // give it to the obnoxious twit
        obj_to_char(obj, ch);

        // print some messages
        act("$n reaches into a fold in space and grabs $p.",
            true, ch, obj, NULL, TO_ROOM);
        act("You grab $p from a fold in space.",
            true, ch, obj, NULL, TO_CHAR);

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
    case 0: {
            send_to_char("Get what?\n\r", ch);
        }
        break;
        /* get all */
    case 1: {
            sub = 0;
            found = false;
            fail = false;
            OBJ_IN_GDLIST(obj2, real_roomp(ch->in_room)->contents) {
                if (CAN_SEE_OBJ(ch, obj2)) {
                    found = true;
                    fail = get_object(ch, obj2, NULL, false);
                }
	    } END;

            if (found)
                send_to_char("OK.\n\r", ch);
            else if (!fail)
                send_to_char("You see nothing here.\n\r", ch);
        }
        break;
        /* get ??? (something) */
    case 2: {
            sub = 0;
            found = false;
            fail = false;
            if (getnall(arg1,newarg,sizeof(newarg))) {
                strncpy(arg1,newarg,sizeof(arg1));
                num = -1;
            } else if ((p = getabunch(arg1,newarg)) != 0) {
                strncpy(arg1,newarg,sizeof(arg1));
                num = p;
            } else {
                num = 1;
            }

            while (num != 0) {
                obj = get_obj_in_list_vis(ch, arg1,
                                          real_roomp(ch->in_room)->contents);
                if (obj) {
                    found = true;
                    if(get_object(ch, obj, NULL, false)) {
                        if (num > 0)
                            num--;
                    } else {
                        num = 0;
                        fail = true;
                    }
                } else
                    num = 0;
            }
            if(!found && !fail) {
                print_ch(ch, "You don't see %s\n\r", arg1);
            }
        }
        break;
        /* get all all */
    case 3: {
            send_to_char("You must be joking?!\n\r", ch);
        }
        break;
        /* get all ??? */
    case 4: {
            found = false;
            fail = false;
            sub = (obj_data *) get_obj_vis_accessible(ch, arg2);
            if (sub) {
                if (GET_ITEM_TYPE(sub)==ITEM_CONTAINER) {
                    if (IS_SET(sub->value[1], CONT_CLOSED)) {
                        act("$P must be opened first.",1,ch,0,sub,TO_CHAR);
                        fail = true;
                    } else {
                        OBJ_IN_GDLIST(obj2, sub->contains) {
                            /* check for trap (jdb - 11/9) */
                            if(CAN_SEE_OBJ(ch, obj2)) {
                                found = true;
                                fail = !get_object(ch, obj2, sub, false);
                            }
			} END;
                    }
                    if (!found && !fail) {
                        print_ch(ch,"You do not see anything in %s.\n\r",
                                 OBJ_SHORT(sub).c_str());
                        fail = true;
                    }
                } else {
                    print_ch(ch, "%s is not a container.\n\r",
                             OBJ_SHORT(sub).c_str());
                    fail = true;
                }
            } else {
                print_ch(ch, "You do not see or have the %s.\n\r", arg2);
                fail = true;
            }
        }
        break;
    case 5: {
            send_to_char("You can't take a thing from more than one container.\n\r",
                         ch);
        }
        break;
        /*
           take ??? from ???   (is it??)
           */

    case 6: {
            found = false;
            fail	= false;
            sub = (obj_data *)
                  get_obj_vis_accessible(ch, arg2);
            if (sub) {
                if (GET_ITEM_TYPE(sub) == ITEM_CONTAINER) {
                    if (IS_SET(sub->value[1], CONT_CLOSED)) {
                        act("$P must be opened first.",1,ch,0,sub,TO_CHAR);
                        fail = true;
                        num = 0;
                    } else if (getnall(arg1,newarg,sizeof(newarg))) {
                        num = -1;
                        strncpy(arg1,newarg,sizeof(arg1));
                    } else if ((p = getabunch(arg1,newarg)) != 0) {
                        num = p;
                        strncpy(arg1,newarg,sizeof(arg1));
                    } else {
                        num = 1;
                    }

                    while (num != 0) {

                        obj = get_obj_in_list_vis(ch, arg1,
                                                  sub->contains);
                        if (obj) {
                            found = true;
                            if(get_object(ch, obj, sub, false)) {
                                if(num>0)
                                    num--;
                            } else {
                                fail = true;
                                num = 0;
                            }
                        } else
                            num = 0;
                    }

                    if(!found && !fail) {
                        print_ch(ch,"%s does not contain the %s.\n\r",
                                 OBJ_SHORT(sub).c_str(), arg1);
                    }
                } else {
                    print_ch(ch, "%s is not a container.\n\r",
                             OBJ_SHORT(sub).c_str());
                    fail = true;
                }
            } else {
                print_ch(ch, "You do not see or have the %s.\n\r", arg2);
                fail = true;
            }
        }
        break;
    }
}

void do_donate(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    obj_data *object;
    int room;

    only_argument(argument, buf);

    if (!*buf) {
        send_to_char("What do you wish to donate?\n\r", ch);
        return;
    }

    if (!(object=get_obj_in_list_vis(ch, buf, ch->carrying))) {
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
    act("$p materializes thanks to $n's generosity.",true,ch,object,0,TO_ROOM);

    char_from_room(ch);
    char_to_room(ch, room);
    act("$n donates $p.", true, ch, object, 0, TO_ROOM);
    act("You generously donate $p.", true, ch, object, 0, TO_CHAR);
    obj_from_char(object);
    obj_to_room(object, DONATION_ROOM);
}

bool drop_object(char_data* ch, obj_data* obj, bool hide_from_others) {
    if (IS_SET(obj->extra_flags, ITEM_NODROP) && !IS_IMMORTAL(ch)) {
        send_to_char("You can't drop it, it must be CURSED!\n\r", ch);
        return false;
    }

    if(OccurToObj(obj, ch, occurDrop, cmd_fake, NULL))
        return false;

    act("You drop $p.", false, ch, obj, 0, TO_CHAR);
    if(!hide_from_others)
        act("$n drops $p.", false, ch, obj, 0, TO_ROOM);

    obj_from_char(obj);

    if(obj->type_flag == ITEM_TRASH) {
        act("$p disappears with a puff of greasy smoke",
            true, ch, obj, 0, TO_CHAR);
        act("$p disappears with a puff of greasy smoke",
            true, ch, obj, 0, TO_ROOM);
        extract_obj(obj);
    } else
        obj_to_room(obj,ch->in_room);

    return true;
}

void do_drop(COMMAND_ARGS) {
    char targ[MAX_INPUT_LENGTH];
    int amount;
    obj_data *tmp;
    char newarg[MAX_INPUT_LENGTH];
    int num, p = 0;

    argument = one_argument(argument, targ);
    argument = one_argument(argument, newarg);

    if(!str_cmp("coins", newarg) || !str_cmp("coin", newarg)) {
        amount = atoi(targ);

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

        act("$n drops some gold.", false, ch, 0, 0, TO_ROOM);
        tmp = create_money(amount);
        obj_to_room(tmp,ch->in_room);
        GET_GOLD(ch)-=amount;
        return;
    }

    if (*targ) {
        if (!str_cmp(targ,"all")) {
            if (ch->carrying.empty()) {
                send_to_char("You do not seem to have anything.\n\r", ch);
            } else {
                OBJ_IN_GDLIST(tmp2, ch->carrying) {
                    drop_object(ch, tmp2, false);
                } END;

                if(NODUPLICATES)
                    do_save(ch, "", cmd_fake);
            }
        } else {
            /* &&&&&& */
            if (getnall(targ, newarg, sizeof(newarg))) {
                num = -1;
                strncpy(targ, newarg,sizeof(targ));
            } else if ((p = getabunch(argument,newarg)) != 0) {
                num = p;
                strncpy(targ,newarg,sizeof(targ));
            } else {
                num = 1;
            }

            while (num != 0) {
                tmp = get_obj_in_list_vis(ch, targ, ch->carrying);
                if (tmp) {
                    if(!drop_object(ch, tmp, false))
                        num = 0;
                } else {
                    if (num > 0)
                        send_to_char("You do not have that item.\n\r", ch);

                    num = 0;
                }
                if (num > 0)
                    num--;
            }
            if(NODUPLICATES)
                do_save(ch, "", cmd_fake);
        }
    } else {
        send_to_char("Drop what?\n\r", ch);
    }
}

bool put_object(char_data* ch, obj_data* obj, obj_data* cont, bool hide) {
    if (IS_OBJ_STAT(obj, ITEM_NODROP) && !IS_IMMORTAL(ch)) {
        send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
        return false;
    } else if (GET_ITEM_TYPE(cont) != ITEM_CONTAINER) {
        print_ch(ch,"%s is not a container.\n\r",
                 OBJ_SHORT(cont).c_str());
        return false;
    } else if (IS_SET(cont->value[1], CONT_CLOSED)) {
        send_to_char("It seems to be closed.\n\r", ch);
        return false;
    } else if (obj == cont) {
        send_to_char("You attempt to fold it into itself, but fail.\n\r", ch);
        return false;
    } else if ((cont->cont_weight + obj->weight) > cont->value[0]) {
        send_to_char("It won't fit.\n\r", ch);
        return false;
    } else {
        act("You put $p in $P",true, ch, obj, cont, TO_CHAR);
        if(obj->carried_by) {
            obj_from_char(obj);
            obj_to_obj(obj, cont);
        } else {
            obj_from_room(obj);
            obj_to_obj(obj, cont);
        }

        if(!hide)
            act("$n puts $p in $P.",true, ch, obj, cont, TO_ROOM);
    }

    return true;
}

void do_put(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    obj_data *obj;
    obj_data *cont;
    char_data *tmp_char;
    int bits;
    char newarg[MAX_INPUT_LENGTH];
    int num, p;

    argument_interpreter(argument, arg1, arg2);

    if (!*arg1)
        send_to_char("Put what in what?\n\r",ch);
    else if (!*arg2)
        print_ch(ch, "Put %s in what?\n\r", arg1);
    else {
        if (getnall(arg1, newarg, sizeof(newarg))) {
            num = -1;
            strncpy(arg1, newarg,sizeof(arg1));
        } else if ((p = getabunch(arg1,newarg)) != 0) {
            num = p;
            strncpy(arg1, newarg,sizeof(arg1));
        } else
            num = 1;

        if (!strcmp(arg1,"all")) {
            send_to_char("sorry, you can't do that (yet)\n\r",ch);
            return;
        } else {
            while (num != 0) {
                bits = generic_find(arg1, FIND_OBJ_INV,
                                    ch, &tmp_char, &obj);
                if (!obj) {
                    if ((num > 0) || (num == -1)) {
                        print_ch(ch, "You don't have the %s.\n\r", arg1);
                    }
                    break;
                }

                bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM,
                                    ch, NULL, &cont);
                if (!cont) {
                    print_ch(ch, "You don't have the %s.\n\r", arg2);
                    break;
                } else if(!put_object(ch, obj, cont, false)) {
                    break;
                }
                num--;
            }
            if(NODUPLICATES)
                do_save(ch, "", cmd_fake);
        }
    }
}

void throw_weapon(obj_data *o, int dir, char_data *targ,
                  char_data *ch, int att_type) {
    int range, maxrange, room;
    obj_data* item;

    maxrange=1;
    if (att_type==SKILL_ARCHERY) /* fired missile from weapon */
        if ((item=FindObject(ch->equipment[WEAR_ONHAND])))
            maxrange=item->value[2];

    range=0;
    bool found=false;
    room=ch->in_room;

    while (range<maxrange && !found) {
        range++;
        room=real_roomp(room)->dir_option[dir]->to_room;
        if (room!=targ->in_room) {
            print_ch(ch,"%s from %s flies by!\n\r",
		     OBJ_SHORT(o).c_str(), dir_from[dir]);
        } else {
            found=true;
        }
    }

    if (!found) {
        send_to_char("Your attempt falls short of your target.\n\r", ch);
        act("$n's attempt falls short of $s target.\n\r",true,ch,0,0,TO_ROOM);
        if (att_type==SKILL_ARCHERY && number(1, 100) < o->value[0]) {
            print_ch(ch,"%s from %s hits the ground and snaps.\n\r",
                     OBJ_SHORT(o).c_str(), dir_from[dir]);
            extract_obj(o);
        } else {
            print_ch(ch,"%s from %s hits the ground.\n\r",
                     OBJ_SHORT(o).c_str(), dir_from[dir]);
            obj_to_room(o, room);
        }
        return;
    }

    range_hit(ch, targ, o, dir, range);
}

void do_load(COMMAND_ARGS) {
    obj_data *fw, *ms;
    char arg1[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];

    fw = FindObject(ch->equipment[WEAR_ONHAND]);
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
            act("You first unload $p.",true,ch,ms,0,TO_CHAR);
            obj_to_char(ms, ch);
            act("$n unloads $p.",false,ch,ms,0,TO_ROOM);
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
        act("$p is not a valid missile.",true,ch,ms,0,TO_CHAR);
        return;
    }
    if (ms->value[3]!=fw->value[3]) {
        act("You can't load $p in that sort of weapon.",true,ch,ms,0,TO_CHAR);
        return;
    }

    obj_from_char(ms);
    equip_char(ch,ms,LOADED);
    act("You load $p.",true,ch,ms,0,TO_CHAR);
    act("$n loads $p.",false,ch,ms,0,TO_ROOM);
    WAIT_STATE(ch, PULSE_VIOLENCE);
}

int clearpath(char_data *ch, int room, int direc) {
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

bool give_object(char_data* ch, obj_data* obj, char_data* vict, bool hide) {
    room_data*	rp=real_roomp(vict->in_room);

    if (IS_OBJ_STAT(obj, ITEM_NODROP) && !IS_IMMORTAL(ch)) {
        send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
        return false;
    }

    if ((1+IS_CARRYING_N(vict)) > CAN_CARRY_N(vict)) {
        act("$N seems to have $S hands full.", 0, ch, 0, vict, TO_CHAR);
        return false;
    }

    if(!IsLevelOk(vict, obj, hide)) {
        act("$N is too much of a wimp.", 0, ch, 0, vict, TO_CHAR);
        return false;
    }

    if ((GET_OBJ_WEIGHT(obj)+IS_CARRYING_W(vict)) >
            CAN_CARRY_W(vict)) {
        act("$E can't carry that much weight.",
            0, ch, 0, vict, TO_CHAR);
        return false;
    }
    if(OccurToObj(obj, vict, occurGive, cmd_fake, NULL))
        return false;

    obj_from_char(obj);
    obj_to_char(obj, vict);

    if( !IS_PC( vict ) &&
	rp &&
	obj->cost_per_day == -1 &&
	IS_SET( rp->room_flags, PEACEFUL ) )
	print_log("%s just gave %s to a mob in a peace room.",
		GET_REAL_NAME(ch).c_str(), OBJ_NAME(obj).c_str());
	

    if(!hide) {
        act("$n gives $p to $N.", 1, ch, obj, vict, TO_NOTVICT);
        act("$n gives you $p.", 0, ch, obj, vict, TO_VICT);
    }
    act("You give $p to $N", 0, ch, obj, vict, TO_CHAR);

    OccurToMob(vict, ch, occurReceive, cmd_fake, (const char*) obj);

    if(ScanAffects(vict,obj))
        send_to_char("Your stealth is disrupted by your newfound item...\n\r", vict);

    return true;
}

void do_give(COMMAND_ARGS) {
    char obj_name[MAX_INPUT_LENGTH], vict_name[MAX_INPUT_LENGTH];
    char targ[MAX_INPUT_LENGTH], newarg[MAX_STRING_LENGTH];
    int amount, num, p;
    char_data *vict;
    obj_data *obj;

    argument=one_argument(argument,obj_name);
    if(is_number(obj_name)) {
        if(newstrlen(obj_name) >= 10)
            obj_name[10] = '\0';
        amount = atoi(obj_name);
        argument=one_argument(argument, targ);
        if (str_cmp("coins",targ) && str_cmp("coin",targ)) {
            send_to_char("Sorry, you can't do that (yet)...\n\r",ch);
            return;
        }
        if(amount<0) {
            send_to_char("Sorry, you can't do that!\n\r",ch);
            return;
        }
        if((GET_GOLD(ch)<amount) &&
                (IS_NPC(ch) || (GET_TRUST(ch) < TRUST_DEMIGOD))) {
            send_to_char("You haven't got that many coins!\n\r",ch);
            return;
        }

        argument=one_argument(argument, vict_name);

        if(!*vict_name) {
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

        if (ch == vict) {
            send_to_char(
                "Why would you want to give something to yourself?!\n\r", ch);
            return;
        }

        if(can_carry_gold(vict, ch, amount, true)) {
            send_to_char("Ok.\n\r",ch);
            print_ch(vict,"%s gives you %d gold coins.\n\r",
                     PERS(ch,vict).c_str(),amount);
            act("$n gives some gold to $N.", 1, ch, 0, vict, TO_NOTVICT);
            if (IS_NPC(ch) || (GET_TRUST(ch) < TRUST_DEMIGOD))
                GET_GOLD(ch)-=amount;
            GET_GOLD(vict)+=amount;

            OccurToMob(vict, ch, occurPay, cmd_fake, (const char*) amount);

            SaveChar(NULL, ch, AUTO_RENT, 0);

            if ((GET_GOLD(vict) >= 500000) &&
                    (amount > 100000) &&
                    (GET_TRUST(ch) < TRUST_IMP)) {
                print_see_log(ch, "%s gave %d coins to %s",
                              GET_REAL_NAME(ch).c_str(),
			      amount, GET_REAL_NAME(vict).c_str());
            }
        }
    } else {
        bool found = false;

        argument=one_argument(argument, vict_name);

        if (!*obj_name || !*vict_name)	{
            send_to_char("Give what to who?\n\r", ch);
            return;
        }
        /* &&&& */
        if (getnall(obj_name,newarg,sizeof(newarg))) {
            num = -1;
            strncpy(obj_name,newarg,sizeof(obj_name));
        } else if ((p = getabunch(obj_name,newarg)) != 0) {
            num = p;
            strncpy(obj_name,newarg,sizeof(obj_name));
        } else
            num = 1;

        if (!(vict = get_char_room_vis(ch, vict_name))) {
            send_to_char("No one by that name around here.\n\r", ch);
            return;
        }

        if (IS_SET(vict->mob_act, ACT_LIQUID)) {
            send_to_char("You can't give anything to that.\n\r", ch);
            return;
        }

        if (vict == ch) {
            send_to_char("Ok.\n\r", ch);
            return;
        }
        // actually count items - stop procs from causing infinite loop by
        // returning items as we go when doing give all.object
        if (num==-1) {
            num++;
            OBJ_IN_GDLIST(obj2, ch->carrying) {
                if(isname(obj_name, OBJ_NAME(obj2)) && CAN_SEE_OBJ(ch, obj2)) {
                    num++;
                }
	    } END;
        }

        while (num != 0) {
            // Fix some cases where you dont seem to have is an invalid
            // message - Smith
            if (!(obj = get_obj_in_list_vis(ch, obj_name, ch->carrying)))
                break;
            found += 1;
            if (!give_object(ch, obj, vict, false))
                break;

            if (num > 0)
                num--;

        }

        if(!found)
            send_to_char("You do not seem to have that.\n\r", ch);

        if(NODUPLICATES) {
            do_save(ch, "", cmd_fake);
            do_save(vict, "", cmd_fake);
        }
    }
}

