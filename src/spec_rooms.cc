/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:21:30 $
*  $Revision: 1.67 $
*/
#include "config.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif
#if USE_errno
#include <cerrno>
#endif

#include <map>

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
#include "spec.h"
#include "cmdtab.h"
#include "magicutils.h"

/* ********************************************************************
*  Special procedures for rooms                                       *
******************************************************************** */

int pet_shops(room_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char buf[MAX_STRING_LENGTH], pet_name[MAX_INPUT_LENGTH];
    char *argument;
    int pet_room, count=0;
    char_data *pet;

    if(type != occurCommand)
        return FALSE;

    if(!IS_PC(ch))
        return FALSE;

    pet_room = targ->number + 1;

    if (cmd==59) {		/* List */
        send_to_char("Available pets are:\n\r", ch);
        CHAR_IN_CHARLIST(pet, real_roomp(pet_room)->people)
        if(!IS_PC(pet) && (6 * GET_EXP(pet)) > 0)
            print_ch(ch, "%8ld - %s\n\r", 6*GET_EXP(pet), GET_NAME(pet));
        END;
        return(TRUE);
    } else if (cmd==56) {	/* Buy */

        if(!IS_PC(ch)) {
            send_to_char("Not in my store!\n\r", ch);
            return TRUE;
        }

        argument = one_argument((char *)arg, buf);
        only_argument(argument, pet_name);
        /* Pet_Name is for later use when I feel like it */

        if(!CountFollowers(ch, NULL))
            return(TRUE);

        EACH_FOLLOWER(ch, pet)
        if (!IS_PC(pet))
            count++;
        END;

        if (count>=3) {
            send_to_char("Sorry, but SPCA rules forbid ownership of more than three pets.\n\r", ch);
            return (TRUE);
        }

        if (!(pet = get_char_room(buf, pet_room))) {
            send_to_char("There is no such pet!\n\r", ch);
            return(TRUE);
        }

        if (((GET_EXP(pet) * 6) < 0) ||
                (GET_GOLD(ch) < (GET_EXP(pet)*6))) {
            send_to_char("You don't have enough gold!\n\r", ch);
            return(TRUE);
        }

        GET_GOLD(ch) -= GET_EXP(pet)*6;

        pet = make_mobile(pet->nr, REAL);
        GET_EXP(pet) = 0;

        char_to_room(pet, ch->in_room);

        if (*pet_name) {
            snprintf(buf, sizeof(buf),"%s %s", GET_IDENT(pet), pet_name);
            pet->name = buf;

            snprintf(buf, sizeof(buf),
                     "%s"
                     "A small sign on a chain around the neck says:\n\r"
                     "  My Name is %s\n\r"
                     "  I belong to %s\n\r",
                     pet->description.data(),
                     pet_name,
                     GET_REAL_NAME(ch));
            pet->description = buf;
        } else {
            snprintf(buf, sizeof(buf),
                     "%s"
                     "A small sign on a chain around the neck says:\n\r"
                     "  I belong to %s\n\r",
                     pet->description.data(),
                     GET_REAL_NAME(ch));
            pet->description = buf;
        }

        MakeCharmed(ch, pet, FALSE);

        IS_CARRYING_W(pet) = 0;
        IS_CARRYING_N(pet) = 0;

        send_to_char("May you enjoy your pet.\n\r", ch);
        act("$n bought $N as a pet.",FALSE,ch,0,pet,TO_ROOM);

        return(TRUE);
    }

    /* All commands except list and buy */
    return(FALSE);
}

int dump(room_data* rp, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *k;
    int value=0;

    if(!rp)
        return FALSE;

    /* clean up the room just in case trash got left around somehow */
    while(!rp->contents.empty()) {
        k = FindObject(rp->contents.back());
        if (k) {
            if(!rp->people.empty())
                act("$p vanishes in a puff of smoke.",
                    TRUE, FindChar(rp->people.back()), k, NULL, ACT_TO_CHAR | TO_ROOM);
            extract_obj(k);
        } else {
            print_log("Bad stuff happening with room contents in dump proc");
            rp->contents.pop_back();
        }
    }

    if(type != occurCommand || cmd != 60)
        return FALSE;

    do_drop(ch, (char *) arg, cmd);

    value = 0;

    while(!rp->contents.empty()) {
        k = FindObject(rp->contents.back());
        if (k) {
            act("$p vanishes in a puff of smoke.",
                TRUE, ch, k, NULL, ACT_TO_ROOM | ACT_TO_CHAR);

            if((k->cost <= 0) || (k->type_flag == ITEM_SCROLL))
                value += 1;
            else
                value += bound(1, (int) k->cost / 4, 1000);

            extract_obj(k);
        } else {
            print_log("Bad stuff happening with room contents in dump proc - message 2");
            rp->contents.pop_back();
        }
    }

    if (value) {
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
int Donation(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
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
obj_data *find_key(char_data *ch, int key) {
    obj_data* o;

    if((o=FindObject(ch->equipment[WEAR_OFFHAND])))
        if(ObjVnum(o) == key)
            return o;

    OBJ_IN_OBJLIST(o, ch->carrying)
    if(ObjVnum(o) == key)
        return o;
    END;

    return 0;
}

int feed_lock(room_data* rp, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj;
    int door;
    room_direction_data* exit;

    if ((type != occurCommand) || (cmd != 102))
        return FALSE;

    if(find_container(ch, (char *) arg, NULL, &door))
        return FALSE;
    exit = EXIT(real_roomp(ch->in_room), door);
    if (!(obj=find_key(ch, exit->key)))
        return FALSE;
    if (IS_SET(exit->exit_info, EX_LOCKED)) {
        do_unlock(ch, (char *)arg, cmd);
        act("The Lock looks at $p.\n\rthe Lock grins evily.\n\r\n\r",
            TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
        act("Hey!. The Lock has eaten $p.\n\r",
            TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
        act("The Lock says 'more food ..more food.. I'm still hungry'\n\r",
            TRUE,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);

        if (ch->equipment[WEAR_OFFHAND]==obj->Ident())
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

int pray_for_items(room_data* rp, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char buf[256];
    int key_room, gold;
    bool found;
    obj_data *obj;
    vector<extra_descr_data>::iterator ext;

    if (type != occurCommand || cmd != 176) /* pray to get the stuff */
        return FALSE;

    key_room = 1 + rp->number;

    strncpy(buf, "item_for_",sizeof(buf));
    strncat(buf, GET_NAME(ch),sizeof(buf));

    gold = 0;
    found = FALSE;

    rp = real_roomp(key_room);
    OBJ_IN_OBJLIST(tmp_obj, rp->contents)
    for(ext = tmp_obj->ex_descriptions.begin() ;
            ext != tmp_obj->ex_descriptions.end() ;
            ext++)
        if (isname(buf, (*ext).keyword)) {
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
    END;


    if (found) {
        GET_GOLD(ch) -= gold;
        GET_GOLD(ch) = max((dword) 0, GET_GOLD(ch));
        return TRUE;
    }

    return FALSE;
}

int kings_hall(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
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

int bank (room_data* rp, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int money;

    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
        return FALSE;

    money = atoi((char *) arg);

    if (IS_NPC(ch)) {
        send_to_char("I'm sorry, but we don't deal with monsters!  Shoo!\n\r",
                     ch);
        return(TRUE);
    }

    if(check_convict(ch, NULL)) {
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
            send_to_char("I'm sorry, Regulations only allow us to insure 800000 coins per level.\n\r",ch);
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
            if(can_carry_gold(ch, NULL, money, true)) {
                send_to_char("Thank you.\n\r",ch);
                GET_GOLD(ch) = GET_GOLD(ch) + money;
                GET_BANK(ch) = GET_BANK(ch) - money;
                print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
                return(TRUE);
            }
        }
    } else if (cmd == 221) {
        print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
        return(TRUE);
    }
    return(FALSE);
}


int pawnshop (room_data* rp, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *temp1;
    int cost, discount, vone, vtwo;
    char argm[MAX_INPUT_LENGTH];

    if (type != occurCommand || (cmd != 56) && (cmd != 57) && (cmd != 58))
        return(FALSE);

    switch(cmd) {
    case 56:
        send_to_char("Sorry bud, I only BUY stuff!", ch);
        break;

    case 58:
        only_argument((char *) arg, argm);
        if(!(*argm)) {
            send_to_char("What do you want to value??\n\r", ch);
            return TRUE;
        }

        if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
            send_to_char("You are not carrying that item!\n\r", ch);
            return TRUE;
        }

        if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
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
        if(temp1->type_flag==ITEM_SCROLL) {
            vone = 1;
            vtwo = 50;
        }

        print_ch(ch,"I value this item at %d to %d coins.'\n\r", vone, vtwo);
        break;

    case 57:
        only_argument((char *) arg, argm);

        if(!(*argm)) {
            send_to_char("What do you want to pawn??\n\r", ch);
            return TRUE;
        }

        if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
            send_to_char("You are not carrying that item!\n\r", ch);
            return TRUE;
        }

        if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
            send_to_char
            ("You can't let go of it, it must be CURSED!\n\r", ch);
            return TRUE;
        }

        cost = temp1->cost;
        discount = 7 + number(7,24);
        cost = cost * discount / 100;
        if(temp1->type_flag==ITEM_SCROLL)
            cost = number(1,50);

        if(cost>100000)
            cost=100000;

        if(!can_carry_gold(ch, NULL, cost, true))
            return true;

        print_ch(ch,"Slick Willy gives you %d coins!\n\r", cost);
        act("$n pawns $p.", FALSE, ch, temp1, 0, TO_ROOM);

        GET_GOLD(ch) += cost;
        PAWN_SHOP += cost;	/* keep track of all this money,
        				   make sure nothing goes out of control */
        obj_from_char(temp1);
        if (temp1 == NULL) {
            send_to_char("As far as I am concerned, you are out..\n\r",ch);
            return TRUE;
        }

        extract_obj(temp1);
        break;
    }

    return TRUE;
}


void SaveRoomObjects(room_data* rp) {
    char	buf[256];
    CBitMap	map(mob_index.size());

    snprintf(buf, sizeof(buf),  "rooms/%ld", rp->number);

    CTaggedFile	file(buf, ios::out);
    if(!file.is_open()) {
        print_log("SaveRoomObjects: %s: %s", buf, strerror(errno));
        return;
    }


    OBJ_IN_OBJLIST(obj, rp->contents)
    if(!obj->cost || !obj->cost_per_day ||
            obj->type_flag == ITEM_KEY || obj->type_flag == ITEM_TRASH)
        extract_obj(obj);
    else if(!map[obj->item_number]) {
        map.Set(obj->item_number);
        obj->WriteObject(file);
    }
    END;
}

void LoadRoomObjects(room_data* rp) {
    char	buf[256];
    MTaggedObject*	tag;

    snprintf(buf, sizeof(buf),  "rooms/%ld", rp->number);

    CTaggedFile	file(buf, ios::in, CTaggedFactory::gFactory);
    if(!file.is_open()) {
        print_log("LoadRoomObjects: %s: %s", buf, strerror(errno));
        return;
    }

    while((tag = file.ReadObject()) != NULL) {
        if(tag->GetClass() != "obj_data")
            print_log("Room File: Bad object class: %s",
                      tag->GetClass().c_str());
        else {
            obj_data*	obj = (obj_data*) tag->GetBase();

            obj_to_world(obj);
            obj_to_room(obj, rp->number);
        }
    }
}

class rs_event_t : public event_t {
public:
    rs_event_t(dword room, SpecialProc* proc) :
    event_t("room saver: %d", room) {
        m_room = room;
        m_proc = proc;
    }

    ~rs_event_t(void) {
        m_proc->extra = 0;
    }

    void process(int now) {
        room_data*		rp = real_roomp(m_room);

        if(rp)
            SaveRoomObjects(rp);

        delete this;
    }

private:
    dword		m_room;
    SpecialProc*	m_proc;
};

int room_saver(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int loading = 0;

    switch(type) {
    case occurDelete:
        if(sp->extra) {
            delete (rs_event_t*) sp->extra;
            sp->extra = 0;
        }
        break;

    case occurCreate:
        loading++;
        LoadRoomObjects(rp);
        loading--;
        break;

    case occurDropped: {
            obj_data* obj = (obj_data*) arg;

            if(obj->type_flag == ITEM_KEY) {
                send_to_room("The key shatters as it hits the floor.\n\r",
                             rp->number);
                extract_obj(obj);
                return TRUE;
            }
            if(obj->type_flag == ITEM_TRASH || !obj->cost || !obj->cost_per_day) {
                send_to_room("The trash disappears as it hits the floor.\n\r",
                             rp->number);
                extract_obj(obj);
                return TRUE;
            }

            // fall through
        }

    case occurPicked:
        if(!loading && !sp->extra) {
            rs_event_t*	event = new rs_event_t(rp->number, sp);
            event->queue(next_pulse(1), TRUE);
            sp->extra = (dword) event;
        }
        return TRUE;
    }

    return FALSE;
}

class reclose_event_t : public event_t {
public:
    reclose_event_t(dword room, int dir, int delay = 12)
            : event_t("recloser: %ld, %d", room, dir) {
        m_room = room;
        m_dir = dir;
        queue(next_pulse(delay), TRUE);
    }

    void process(int now) {
        room_data*		rp = real_roomp(m_room);
        room_direction_data*	exit;

        if(rp &&
                (exit = rp->dir_option[m_dir]) &&
                !IS_SET(exit->exit_info, EX_CLOSED)) {
            char			mesg[256];

            snprintf(mesg, sizeof(mesg),
                     "The %s closes.\n\r", exit->keyword.data());
            SET_BIT(exit->exit_info, EX_CLOSED);
            send_to_room(mesg, rp->number);

            if((rp = real_roomp(exit->to_room)) &&
                    (exit = rp->dir_option[rev_dir[m_dir]])) {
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

class password_room : public special_procedure<room_data> {
private:
    char*	mKeyword;
    char*	mMessage;
    char*	mCommand;
    int		mCmdNo;
    int		mReclose;
    int		mTarget;
    room_data*	mRoom;
    bool	mExit;
    bool	mHide;		// hide if invisible arg to act

    static base_special_procedure::option_list	mOptions[];

public:
    password_room(room_data* rp, const char*& options);
    ~password_room(void) {
        kill_options(mOptions);

        FREE(mKeyword);
        FREE(mMessage);
        FREE(mCommand);
    }

    virtual bool Huh(room_data* targ, char_data* ch,
                     int cmd, const void* arg,
                     SpecialProc* sp) {
        char buf[256];
        const char* argument = (const char*) arg;

        // check if this is an arbitrary command
        if(mCmdNo != -1 || mCommand == NULL)
            return false;

        // get the command itself
        argument = one_argument(argument, buf);

        // see if it's our command
        if(strcmp(buf, mCommand))
            return false;

        // skip space
        while(isspace(*argument))
            argument++;

        // check arguments
        if(mKeyword && strcmp(argument, mKeyword))
            return false;

        // do it!
        action(ch);

        return true;
    }

    virtual bool Command(room_data* targ, char_data* ch,
                         int cmd, const void* arg,
                         SpecialProc* sp) {
        const char* argument = (const char*) arg;

        if(mCmdNo == -1 || cmd != mCmdNo)
            return false;

        while(isspace(*argument))
            argument++;

        if(strcmp(argument, mKeyword))
            return false;

        // do it!
        action(ch);

        return true;
    }

    void action(char_data* ch) {
        if(mMessage) {
            act(mMessage, FALSE, ch, NULL, NULL, TO_CHAR);
            act(mMessage, mHide, ch, NULL, NULL, TO_ROOM);
        }

        if(!mExit)
            teleport(ch);
        else
            open(ch);
    }

    void teleport(char_data* ch) {
        room_data*	dest = real_roomp(mTarget);

        if(!dest)
            error(real_roomp(ch->in_room), "invalid target", mTarget);
        else {
            act("$n fades from sight.", TRUE, ch, NULL, NULL, TO_ROOM);
            send_to_char("The world shifts around you.\n\r", ch);
            char_from_room(ch);
            char_to_room(ch, mTarget);
            do_look(ch, "", 0);
        }
    }

    void open(char_data* ch) {
        room_direction_data*	exit;

        if(((exit = mRoom->dir_option[mTarget]) != 0) &&
                IS_SET(exit->exit_info, EX_CLOSED)) {
            room_data*		r = 0;
            char		mesg[256];

            snprintf(mesg, sizeof(mesg),
                     "The %s opens.\n\r", exit->keyword.data());
            REMOVE_BIT(exit->exit_info, EX_CLOSED);
            send_to_room(mesg, mRoom->number);

            if((r = real_roomp(exit->to_room)) &&
                    (exit = r->dir_option[rev_dir[mTarget]])) {
                REMOVE_BIT(exit->exit_info, EX_CLOSED);
                send_to_room(mesg, r->number);
            }

            if(mReclose)
                new reclose_event_t(mRoom->number, mTarget, mReclose);
        }
    }

protected:
    void usage(room_data* rp) {
        print_log("password(%d): usage "
                  "\"password [-reclose <time>] [-cmdNo <cmdno] <room>|<dir> <password>\"",
                  rp->number);
    }

    void error(room_data* rp, const char* error, const char* mesg) {
        print_log("password(%d): %s: %s", rp->number, error, mesg);
    }

    void error(room_data* rp, const char* error, int mesg) {
        print_log("password(%d): %s: %d", rp->number, error, mesg);
    }
};

base_special_procedure::option_list	password_room::mOptions[] = {
            BSP_OPTION("-reclose", opt_int, password_room::mReclose, 0),
            BSP_OPTION("-hide", opt_bool, password_room::mHide, false),
            { NULL }
        };

password_room::password_room(room_data* rp, const char*& options)
        : special_procedure<room_data>(rp) {
    mKeyword = 0;
    mMessage = 0;
    mCommand = 0;
    mCmdNo = -1;
    mTarget = -1;
    mExit = false;
    mRoom = rp;

    if(!parse_options(options, mOptions))
        usage(rp);

    char buf[MAX_STRING_LENGTH];

    // get exit or target
    options = one_argument(options, buf);
    if(!*buf) {
        usage(rp);
        return;
    }
    if(isdigit(buf[0]))
        mTarget = atoi(buf);
    else if((mTarget = search_block(buf, dirs, false)) < 0) {
        usage(rp);
        return;
    } else
        mExit = true;

    // get command
    options = one_argument(options, buf);
    if(!*buf) {
        usage(rp);
        return;
    }
    command_info* cmd;
    if((cmd = lookup_command(buf, 0)) == 0) {
        mCmdNo = -1;
        mCommand = str_dup(buf);
    } else {
        mCmdNo = cmd->index;
        mCommand = NULL;
    }

    // get command args
    options = get_quoted(options, buf);
    mKeyword = str_dup(buf);

    // get message
    while(isspace(*options))
        options++;
    mMessage = str_dup(options);
}

int password(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return special_glue(rp, ch, type, cmd, arg, sp, (password_room*) 0);
}

class magic_path_room : public special_procedure<room_data> {
private:
    bool 	mValid;
    int		mStart;
    int 	mPoint;
    bool	mNoisy;
    bool	mEnd;
    bool	mExit;
    int 	mDirect;
    int 	mTarget;

    static base_special_procedure::option_list	mOptions[];
    static map<int, map<CHARACTER,int> > mPaths;

public:
    magic_path_room(room_data* rp, const char*& options);
    ~magic_path_room(void) {
        kill_options(mOptions);
    }

    virtual bool Enter(room_data* targ, char_data* ch,
                       int cmd, const void* arg,
                       SpecialProc* sp) {
        if (mValid) {
            map<CHARACTER,int>& thisPath = mPaths[mStart];
            map<CHARACTER,int>::iterator whatPoint;
            if(targ->number==mStart) {
                if((whatPoint=thisPath.find(ch->Ident()))!=thisPath.end()) {
                    (*whatPoint).second=mPoint;
                    if(mNoisy)
                        send_to_char("You feel as if you have returned to the start of your path.\n\r",ch);
                } else {
                    thisPath.insert(make_pair(ch->Ident(),mPoint));
                    if(mNoisy)
                        send_to_char("You feel as if you have found the start of some kind of magic path.\n\r",ch);
                }
            } else {
                if((whatPoint=thisPath.find(ch->Ident()))!=thisPath.end()) {
                    if((*whatPoint).second==mPoint-1) {
                        (*whatPoint).second=mPoint;
                        if(mEnd&&!mExit) {
                            room_data* test=real_roomp(mTarget);
                            if (test!=NULL) {
                                char_from_room(ch);
                                char_to_room(ch, mTarget);
                                thisPath.erase(whatPoint);
                                if(mNoisy) {
                                    send_to_char("A mysterious force transports you as you reach the end of the path.\n\r",ch);
                                }
                            } else
                                mValid=false;
                        } else if(mNoisy)
                            send_to_char("Somehow, you just know you are on the right path.\n\r",ch);
                    } else {
                        thisPath.erase(whatPoint);
                        if(mNoisy)
                            send_to_char("You have this feeling that you have left the path.\n\r",ch);
                    }
                } else
                    return false;
            }
            return true;
        }
        return false;
    }

    virtual bool Command(room_data* targ, char_data* ch,
                         int cmd, const void* arg,
                         SpecialProc* sp) {
        if (mValid) {
            if(!mEnd||!mExit)
                return false;
            if(cmd<1||cmd>6)
                return false;
            map<CHARACTER,int>& thisPath = mPaths[mStart];
            map<CHARACTER,int>::iterator whatPoint;
            if((whatPoint=thisPath.find(ch->Ident()))==thisPath.end() || (*whatPoint).second!=mPoint)
                return false;
            if (cmd-1==mDirect) {
                room_data* test=real_roomp(mTarget);
                if(test!=NULL) {
                    char_from_room(ch);
                    char_to_room(ch, mTarget);
                    thisPath.erase(whatPoint);
                    if (mNoisy)
                        send_to_char("You dont seem to be going where you intended.\n\r",ch);
                    do_look(ch, "",15);
                    return true;
                } else
                    mValid=false;
            }
        }
        return false;
    }

protected:
    void usage(room_data* rp) {
        mValid=false;
        print_log("magic_path(%d): usage "
                  "\"magic_path <start> <point> [noisy] [end [exit <direction>] <toroom>]\"",
                  rp->number);
    }

    void error(room_data* rp, const char* error, const char* mesg) {
        print_log("magic_path(%d): %s: %s", rp->number, error, mesg);
    }

    void error(room_data* rp, const char* error, int mesg) {
        print_log("magic_path(%d): %s: %d", rp->number, error, mesg);
    }
};

base_special_procedure::option_list	magic_path_room::mOptions[] = {
            { NULL }
        };

map<int, map<CHARACTER,int> > magic_path_room::mPaths;


magic_path_room::magic_path_room(room_data* rp, const char*& options)
        : special_procedure<room_data>(rp) {
    mValid=true;
    if(!parse_options(options, mOptions))
        usage(rp);

    char buf[MAX_STRING_LENGTH];

    // get start num - unique identifier
    options = one_argument(options, buf);
    if(!*buf) {
        usage(rp);
        return;
    }
    if(isdigit(buf[0])) {
        mStart = atoi(buf);
        map<CHARACTER,int> blah;
        mPaths.insert(make_pair(mStart,blah));
    } else {
        usage(rp);
        return;
    }

    // get point num - distance along path
    options = one_argument(options, buf);
    if(!*buf) {
        usage(rp);
        return;
    }
    if(isdigit(buf[0])) {
        mPoint = atoi(buf);
    } else {
        usage(rp);
        return;
    }
    // Noisy? - inform walker of stuff.
    options = one_argument(options, buf);
    if(!*buf) {
        mNoisy = false;
        mEnd = false;
        mExit = false;
        return;
    }
    if(!strcmp(buf,"noisy")) {
        mNoisy = true;
        options = one_argument(options, buf);
    } else {
        mNoisy = false;
    }
    // end? - has the path ended?
    if(!*buf) {
        mEnd = false;
        mExit = false;
        return;
    }
    if(!strcmp(buf,"end")) {
        mEnd = true;
        // Exit to finish?
        options = one_argument(options, buf);
        if(!*buf) {
            usage(rp);
            return;
        }
        if(!strcmp(buf,"exit")) {
            mExit=true;
            options = one_argument(options, buf);
            if (!*buf) {
                usage(rp);
                return;
            }
            if (isdigit(buf[0])) {
                mDirect=atoi(buf);
                options = one_argument(options, buf);
            } else {
                usage(rp);
                return;
            }
        } else {
            mExit=false;
        }
        if (!*buf) {
            usage(rp);
            return;
        }
        if (isdigit(buf[0])) {
            mTarget = atoi(buf);
        } else {
            usage(rp);
            return;
        }
    } else {
        usage(rp);
        return;
    }
}

int magic_path(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return special_glue(rp, ch, type, cmd, arg, sp, (magic_path_room*) 0);
}

int kill_shift(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    if(type == occurCommand && cmd == 381) {
        send_to_char("A strange force holds your cells in place.\n\r", ch);
        return TRUE;
    }
    return FALSE;
}

int god_protected(room_data* rp, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return FALSE;
}
