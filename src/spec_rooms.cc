/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/13 21:08:36 $
*  $Revision: 1.92.2.3 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include <map>

#include "structs.h"
#include "config.h"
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
#include <fstream>
#include "util_mem.h"
#include "constants.h"
#include "spec.h"
#include "cmdtab.h"
#include "handler.h"
#include "magicutils.h"
#include "XMLFile.h"
#include "XMLTranscode.h"
#include <xercesc/dom/DOM.hpp>
#include <xercesc/util/XMLUniDefs.hpp>
#include <iostream>

/* ********************************************************************
*  Special procedures for rooms                                       *
******************************************************************** */

bool pet_shops(room_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char buf[MAX_STRING_LENGTH], pet_name[MAX_INPUT_LENGTH];
    char *argument;
    int pet_room, count=0;
    char_data *pet;

    if(type != occurCommand)
        return false;

    if(!IS_PC(ch))
        return false;

    pet_room = targ->number + 1;

    if (cmd==59) {		/* List */
        send_to_char("Available pets are:\n\r", ch);
        CHAR_IN_GDLIST(pet2, real_roomp(pet_room)->people) {
            if(!IS_PC(pet2) && (6 * GET_EXP(pet2)) > 0)
                print_ch(ch, "%8ld - %s\n\r", 6*GET_EXP(pet2), GET_NAME(pet2).c_str());
        } END;
        return true;
    } else if (cmd==56) {	/* Buy */

        if(!IS_PC(ch)) {
            send_to_char("Not in my store!\n\r", ch);
            return true;
        }

        argument = one_argument((const char *)arg, buf);
        only_argument(argument, pet_name);
        /* Pet_Name is for later use when I feel like it */

        if(!CountFollowers(ch, NULL))
            return true;

        EACH_FOLLOWER(ch, pet2) {
            if (!IS_PC(pet2))
                count++;
        } END;

        if (count>=3) {
            send_to_char("Sorry, but SPCA rules forbid ownership of more than three pets.\n\r", ch);
            return true;
        }

        if (!(pet = get_char_room(buf, pet_room))) {
            send_to_char("There is no such pet!\n\r", ch);
            return true;
        }

        if (((GET_EXP(pet) * 6) < 0) ||
                (GET_GOLD(ch) < (GET_EXP(pet)*6))) {
            send_to_char("You don't have enough gold!\n\r", ch);
            return true;
        }

        GET_GOLD(ch) -= GET_EXP(pet)*6;

        pet = make_mobile(pet->nr, REAL);
        GET_EXP(pet) = 0;

        char_to_room(pet, ch->in_room);

        if (*pet_name) {
	    pet->name += ' ';
	    pet->name += pet_name;

            snprintf(buf, sizeof(buf),
                     "%s"
                     "A small sign on a chain around the neck says:\n\r"
                     "  My Name is %s\n\r"
                     "  I belong to %s\n\r",
                     pet->description.c_str(),
                     pet_name,
                     GET_REAL_NAME(ch).c_str());
            pet->description = buf;
        } else {
            snprintf(buf, sizeof(buf),
                     "%s"
                     "A small sign on a chain around the neck says:\n\r"
                     "  I belong to %s\n\r",
                     pet->description.c_str(),
                     GET_REAL_NAME(ch).c_str());
            pet->description = buf;
        }

        MakeCharmed(ch, pet, false);

        IS_CARRYING_W(pet) = 0;
        IS_CARRYING_N(pet) = 0;

        send_to_char("May you enjoy your pet.\n\r", ch);
        act("$n bought $N as a pet.",false,ch,0,pet,TO_ROOM);

        return true;
    }

    /* All commands except list and buy */
    return false;
}

bool dump(room_data* rp, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *k;
    int value=0;

    if(!rp)
        return false;

    /* clean up the room just in case trash got left around somehow */
    while(!rp->contents.empty()) {
        k = FindObject(rp->contents.back());
        if (k) {
            if(!rp->people.empty())
                act("$p vanishes in a puff of smoke.",
                    true, FindChar(rp->people.back()), k, NULL, ACT_TO_CHAR | TO_ROOM);
            extract_obj(k);
        } else {
            print_log("Bad stuff happening with room contents in dump proc");
            rp->contents.pop_back();
        }
    }

    if(type != occurCommand || cmd != 60)
        return false;

    do_drop(ch, (const char *) arg, cmd);

    value = 0;

    while(!rp->contents.empty()) {
        k = FindObject(rp->contents.back());
        if (k) {
            act("$p vanishes in a puff of smoke.",
                true, ch, k, NULL, ACT_TO_ROOM | ACT_TO_CHAR);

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
            false, ch, 0, 0, TO_CHAR);
        act("$n has been awarded for being a good citizen.",
            true, ch, 0,0, TO_ROOM);

        if (GET_MAX_LEVEL(ch) < 3)
            gain_exp(ch, min(100, value), true);
        else
            GET_GOLD(ch) += value;
    }

    return true;
}



/*
**  donation room
*/
bool Donation(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char check[MAX_INPUT_LENGTH], *tmp;

    if ((type != occurCommand) || ((cmd != 10) && (cmd != 167)))
        return false;

    tmp = one_argument((const char *)arg, check);

    if (*check) {
        if (strncmp(check, "all", 3)==0) {
            send_to_char("Now now, that would be greedy!\n\r", ch);
            return true;
        }
    }
    return false;
}


/* Function related to the feed_lock special procedure */
obj_data *find_key(char_data *ch, int key) {
    obj_data* o;

    if((o=FindObject(ch->equipment[WEAR_OFFHAND])))
        if(ObjVnum(o) == key)
            return o;

    OBJ_IN_GDLIST(o2, ch->carrying) {
        if(ObjVnum(o2) == key)
            return o2;
    } END;

    return NULL;
}

bool feed_lock(room_data* rp, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj;
    int door;
    room_direction_data* exit;

    if ((type != occurCommand) || (cmd != 102))
        return false;

    if(find_container(ch, (const char *) arg, NULL, &door))
        return false;
    exit = EXIT(real_roomp(ch->in_room), door);
    if (!(obj=find_key(ch, exit->key)))
        return false;
    if (IS_SET(exit->exit_info, EX_LOCKED)) {
        do_unlock(ch, (const char *)arg, cmd);
        act("The Lock looks at $p.\n\rthe Lock grins evily.\n\r\n\r",
            true,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
        act("Hey!. The Lock has eaten $p.\n\r",
            true,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);
        act("The Lock says 'more food ..more food.. I'm still hungry'\n\r",
            true,ch,obj,0,ACT_TO_ROOM|ACT_TO_CHAR);

        if (ch->equipment[WEAR_OFFHAND]==obj->Ident())
            unequip_char(ch, WEAR_OFFHAND);
        extract_obj(obj);
        return true;
    }
    return false;
}


/* Idea of the LockSmith is functionally similar to the Pet Shop */
/* The problem here is that each key must somehow be associated  */
/* with a certain  My idea is that the players name will  */
/* appear as the another Extra description keyword, prefixed     */
/* by the words 'item_for_' and followed by the player name.     */
/* The (keys) must all be stored in a room which is (virtually)  */
/* adjacent to the room of the lock smith.                       */

bool pray_for_items(room_data* rp, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char buf[256];
    int key_room, gold;
    bool found;
    obj_data *obj;
    vector<extra_descr_data>::iterator ext;

    if (type != occurCommand || cmd != 176) /* pray to get the stuff */
        return false;

    key_room = 1 + rp->number;

    strncpy(buf, "item_for_",sizeof(buf));
    strncat(buf, GET_NAME(ch),sizeof(buf));

    gold = 0;
    found = false;

    rp = real_roomp(key_room);
    OBJ_IN_GDLIST(tmp_obj, rp->contents) {
        for(ext = tmp_obj->ex_descriptions.begin() ;
                ext != tmp_obj->ex_descriptions.end() ;
                ext++)
            if (isname(buf, (*ext).keyword)) {
                if (gold == 0) {
                    gold = 1;
                    act("$n kneels and at the altar and chants a prayer to Odin.",
                        false, ch, 0, 0, TO_ROOM);
                    act("You notice a faint light in Odin's eye.",
                        false, ch, 0, 0, TO_CHAR);
                }
                if(!(obj = make_object(tmp_obj->item_number, REAL)))
                    return true;
                obj_to_room(obj, ch->in_room);
                act("$p slowly fades into existence.",true,ch,obj,0,TO_ROOM);
                act("$p slowly fades into existence.",true,ch,obj,0,TO_CHAR);
                gold += obj->cost;
                found = true;
            }
    } END;


    if (found) {
        GET_GOLD(ch) -= gold;
        GET_GOLD(ch) = max((dword) 0, GET_GOLD(ch));
        return true;
    }

    return false;
}

bool kings_hall(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    if (type != occurCommand || cmd != 176)
        return false;

    do_action(ch, (const char *) arg, 176);

    send_to_char("Your feel a strong force pull at your being!\n\r", ch);
    act("$n is struck by a bright beam of light.", true, ch, 0, 0,
        TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, ROOM_ASTRAL_ENTRY);
    do_look(ch, "", 15);
    return true;
}

bool bank (room_data* rp, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int money;

    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
        return false;

    money = atoi((const char *) arg);

    if (IS_NPC(ch)) {
        send_to_char("I'm sorry, but we don't deal with monsters!  Shoo!\n\r",
                     ch);
        return true;
    }

    if(check_convict(ch, NULL)) {
        act("The teller looks pointedly between you and a poster on the wall.",
            true, ch, NULL, NULL, TO_CHAR);
        act("The teller looks pointedly between $n and a poster on the wall.",
            true, ch, NULL, NULL, TO_ROOM);
        return true;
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
            return true;
        } else if (money <= 0) {
            send_to_char("Go away, you bother me.\n\r", ch);
            return true;
        } else if (money + GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000) {
            send_to_char("I'm sorry, Regulations only allow us to insure 800000 coins per level.\n\r",ch);
            return true;
        } else {
            send_to_char("Thank you.\n\r",ch);
            GET_GOLD(ch) = GET_GOLD(ch) - money;
            GET_BANK(ch) = GET_BANK(ch) + money;
            print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
	    OfferChar(ch, AUTO_RENT);
            SaveChar(ch, AUTO_RENT);
            return true;
        }
        /*withdraw*/

    } else if (cmd==220) {

        if (money > GET_BANK(ch)) {
            send_to_char("You don't have enough in the bank for that!\n\r", ch);
            return true;
        } else if (money <= 0) {
            send_to_char("Go away, you bother me.\n\r", ch);
            return true;
        } else {
            if(can_carry_gold(ch, NULL, money, true)) {
                send_to_char("Thank you.\n\r",ch);
                GET_GOLD(ch) = GET_GOLD(ch) + money;
                GET_BANK(ch) = GET_BANK(ch) - money;
                print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
                return true;
            }
        }
    } else if (cmd == 221) {
        print_ch(ch,"Your balance is %ld.\n\r", GET_BANK(ch));
        return true;
    }
    return false;
}


bool pawnshop (room_data* rp, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *temp1;
    int cost, discount, vone, vtwo;
    char argm[MAX_INPUT_LENGTH];

    if (type != occurCommand || (cmd != 56) && (cmd != 57) && (cmd != 58))
        return false;

    switch(cmd) {
    case 56:
        send_to_char("Sorry bud, I only BUY stuff!", ch);
        break;

    case 58:
        only_argument((const char *) arg, argm);
        if(!(*argm)) {
            send_to_char("What do you want to value??\n\r", ch);
            return true;
        }

        if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
            send_to_char("You are not carrying that item!\n\r", ch);
            return true;
        }

        if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
            send_to_char
            ("You can't let go of it, it must be CURSED!\n\r", ch);
            return true;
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
        only_argument((const char *) arg, argm);

        if(!(*argm)) {
            send_to_char("What do you want to pawn??\n\r", ch);
            return true;
        }

        if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
            send_to_char("You are not carrying that item!\n\r", ch);
            return true;
        }

        if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
            send_to_char
            ("You can't let go of it, it must be CURSED!\n\r", ch);
            return true;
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
        act("$n pawns $p.", false, ch, temp1, 0, TO_ROOM);

        GET_GOLD(ch) += cost;
        PAWN_SHOP += cost;	/* keep track of all this money,
        				   make sure nothing goes out of control */
        obj_from_char(temp1);
        if (temp1 == NULL) {
            send_to_char("As far as I am concerned, you are out..\n\r",ch);
            return true;
        }

        extract_obj(temp1);
        break;
    }

    return true;
}

static void DumpNode(const DOMNode* node, int indent = 0)
{
    XMLTranscode	name(node->getNodeName());
    XMLTranscode	value(node->getNodeValue());

    for(int i = 0 ; i < indent ; ++i)
	putchar(' ');

    printf("name='%s' type=%d\n",
	   name.c_str(), node->getNodeType());

    for(node = node->getFirstChild() ; node ; node = node->getNextSibling())
	DumpNode(node, indent + 2);
}

void SaveRoomObjects(room_data* rp)
{
    XMLFile		writer;

    DOMDocument*	doc;
    doc = writer.createDocument("object_list", XML_PUBID, XML_SYSID);

    DOMElement*		list;
    list = doc->getDocumentElement();

    XMLCh		lf[] = { chLF, chNull };

    list->appendChild(doc->createTextNode(lf));

    OBJ_IN_GDLIST(obj, rp->contents) {
	if(!obj->cost ||
	   !obj->cost_per_day ||
	   obj->type_flag == ITEM_KEY ||
	   obj->type_flag == ITEM_TRASH)
	    extract_obj(obj);
	else
	{
	    DOMElement*	elt = obj->buildDOM(doc);
	    if(NULL != elt)
	    {
		list->appendChild(elt);
		list->appendChild(doc->createTextNode(lf));
	    }
	}
    } END;


    char	buf[256];
    snprintf(buf, sizeof(buf),  "rooms/%ld.xml", rp->number);

    if(!writer.write(buf))
	print_log("%s", writer.GetError().c_str());
}

void LoadRoomObjects(room_data* rp)
{
    char		buf[256];
    snprintf(buf, sizeof(buf),  "rooms/%ld.xml", rp->number);

    XMLFile		parser;
    DOMDocument*	document = parser.parse(buf, "object_list");
    if(!document)
    {
	print_log("%s", parser.GetError().c_str());
	return;
    }

    DOMElement*		list = document->getDocumentElement();
    DOMNode*		node;
    XMLTranscode	objEltName("object");

    for(node = list->getFirstChild() ; node ; node = node->getNextSibling())
    {
	if(node->getNodeType() == DOMNode::ELEMENT_NODE &&
	   0 == XMLString::compareString(node->getNodeName(), objEltName))
	{
	    obj_data*	obj = new obj_data((DOMElement*) node);
	   
	    obj_to_world(obj, true);
	    obj_to_room(obj, rp->number);
	}
    }
}

class rs_event_t : public event_t {
public:
    rs_event_t(dword room, SpecialProc* proc) :
    event_t("room saver: %ld", room) {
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

bool room_saver(room_data* rp, char_data *ch,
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
            const obj_data* obj_tmp = (const obj_data*) arg;
            obj_data* obj = const_cast<obj_data*>(obj_tmp);
            
            if(obj->type_flag == ITEM_CONTAINER) {
                send_to_room("The container spills as it hits the floor.\n\r",
                             rp->number);
                char_data* ch2 = 0;
                if (!rp->people.empty())
                    ch2 = FindChar(rp->people.front());
                OBJ_IN_GDLIST(obj2, obj->contains) {
                    if(ch2)
                        act("$p falls to the ground.",true,ch2,obj2,0,TO_ROOM|TO_CHAR);
                   
                    obj_from_obj(obj2);
                    obj_to_room(obj2, rp->number);
                } END;
            }
            if(obj->type_flag == ITEM_KEY) {
                send_to_room("The key shatters as it hits the floor.\n\r",
                             rp->number);
                extract_obj(obj);
                return true;
            }
            if(obj->type_flag == ITEM_TRASH || !obj->cost || !obj->cost_per_day) {
                send_to_room("The trash disappears as it hits the floor.\n\r",
                             rp->number);
                extract_obj(obj);
                return true;
            }

            // fall through
        }

    case occurPicked:
        if(!loading && !sp->extra) {
            rs_event_t*	event = new rs_event_t(rp->number, sp);
            event->queue(next_pulse(1), true);
            sp->extra = (dword) event;
        }
        return true;

    default:
        return false;
    }

    return false;
}

class reclose_event_t : public event_t {
public:
    reclose_event_t(dword room, int dir, int delay = 12)
            : event_t("recloser: %ld, %d", room, dir) {
        m_room = room;
        m_dir = dir;
        queue(next_pulse(delay), true);
    }

    void process(int now) {
        room_data*		rp = real_roomp(m_room);
        room_direction_data*	exit;

        if(rp &&
                (exit = rp->dir_option[m_dir]) &&
                !IS_SET(exit->exit_info, EX_CLOSED)) {
            char			mesg[256];

            snprintf(mesg, sizeof(mesg),
                     "The %s closes.\n\r", exit->keyword.c_str());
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
    int		mClass;
    int		mRace;
    room_data*	mRoom;
    bool	mExit;
    bool	mGain;
    bool	mHide;		// hide if invisible arg to act

    static base_special_procedure::option_list	mOptions[];

public:
    password_room(room_data* rp, const char*& options);
    ~password_room(void) {
        kill_options(mOptions);
        if (mKeyword!=NULL)
            delete[] mKeyword;
        if (mMessage!=NULL)
            delete[] mMessage;
        if (mCommand!=NULL)
            delete[] mCommand;
    }

    virtual bool Enter(room_data* targ, char_data* ch,
                     int cmd, const void* arg,
                     SpecialProc* sp) {
        if (mClass==0&&mRace==-1)
            return false;
        if (((GET_CLASS(ch)&mClass)==0)&&(GET_RACE(ch)!=mRace))
            return false;
        if(gaincheck(ch))
            return false;
        // do it!
        action(ch);

        return true;
    }

    virtual bool Huh(room_data* targ, char_data* ch,
                     int cmd, const void* arg,
                     SpecialProc* sp) {
        char buf[256];
        const char* argument = (const char*) arg;

        // check if this is an arbitrary command
        if(mCmdNo != -1 || mCommand == NULL)
            return false;
        if(gaincheck(ch))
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
        if(gaincheck(ch))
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
            act(mMessage, false, ch, NULL, NULL, TO_CHAR);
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
            act("$n fades from sight.", true, ch, NULL, NULL, TO_ROOM);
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
                     "The %s opens.\n\r", exit->keyword.c_str());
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
        print_log("password(%ld): usage "
                  "\"password [-reclose=<time>] [-class=<classno>] [-race=<raceno>] [-gain] [-hide] [-cmdNo <cmdno>] <room>|<dir> [<password>]\"",
                  rp->number);
    }

    void error(room_data* rp, const char* error_in, const char* mesg) {
        print_log("password(%ld): %s: %s", rp->number, error_in, mesg);
    }

    void error(room_data* rp, const char* error_in, int mesg) {
        print_log("password(%ld): %s: %d", rp->number, error_in, mesg);
    }
   
    bool gaincheck(char_data* ch) {
        if (!mGain)
            return false;
        for(int i = 0 ; i <= MAX_LEVEL_IND ; ++i) {
            int level = GET_LEVEL(ch, i) + 1;
            if(level > 1 && (GET_EXP(ch) >= EXP_TO_LEVEL(ch, level)))
               return false;
        }
        return true;

    }
};

base_special_procedure::option_list	password_room::mOptions[] = {
            BSP_INT("-reclose", password_room::mReclose, 0),
            BSP_INT("-class", password_room::mClass, 0),
            BSP_INT("-race", password_room::mRace, -1),
            BSP_BOOL("-gain", password_room::mGain, false),
            BSP_BOOL("-hide", password_room::mHide, false),
            { NULL }
        };

password_room::password_room(room_data* rp, const char*& options)
        : special_procedure<room_data>(rp) {
    mKeyword = 0;
    mMessage = 0;
    mCommand = 0;
    mClass = 0;
    mRace = -1;
    mCmdNo = -1;
    mTarget = -1;
    mExit = false;
    mGain = false;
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
        if (mClass==0&&mRace==0)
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

bool password(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return special_glue(rp, ch, type, cmd, arg, sp, (password_room*) 0);
}

class magic_path_room : public special_procedure<room_data> {
private:
    bool 	mValid;
    int		mStart;
    int 	mPoint;
    bool	mNoisy;
    int 	mDirect;
    int 	mTarget;

    static base_special_procedure::option_list	mOptions[];
    static map<int, map<GAMEDATA,int> > mPaths;

public:
    magic_path_room(room_data* rp, const char*& options);
    ~magic_path_room(void) {
        kill_options(mOptions);
    }

    virtual bool Enter(room_data* targ, char_data* ch,
                       int cmd, const void* arg,
                       SpecialProc* sp) {
        if (!mValid)
	    return false;

	map<GAMEDATA,int>& thisPath = mPaths[mStart];
	map<GAMEDATA,int>::iterator whatPoint;
	if(targ->number==mStart) {
	    if((whatPoint=thisPath.find(ch->Ident()))!=thisPath.end()) {
		(*whatPoint).second=mPoint;
		if(mNoisy)
		    send_to_char(
"You feel as if you have returned to the start of your path.\n\r",ch);
	    } else {
		thisPath.insert(make_pair(ch->Ident(),mPoint));
		if(mNoisy)
		    send_to_char(
"You feel as if you have found the start of some kind of magic path.\n\r",ch);
	    }
	} else if((whatPoint=thisPath.find(ch->Ident()))!=thisPath.end()) {
	    if((*whatPoint).second==mPoint-1) {
		(*whatPoint).second=mPoint;
		if(IsEnd() && !IsExit()) {
		    room_data* test=real_roomp(mTarget);
		    if (test!=NULL) {
			char_from_room(ch);
			char_to_room(ch, mTarget);
			thisPath.erase(whatPoint);
			if(mNoisy) {
			    send_to_char(
"A mysterious force transports you as you reach the end of the path.\n\r",ch);
			}
		    } else {
			error(targ, "Invalid Target Room", mTarget);
			mValid = false;
		    }
		} else if(mNoisy)
		    send_to_char(
"Somehow, you just know you are on the right path.\n\r",ch);
	    } else {
		thisPath.erase(whatPoint);
		if(mNoisy)
		    send_to_char(
"You have this feeling that you have left the path.\n\r",ch);
	    }
	} else
		return false;
        return true;
    }

    virtual bool Command(room_data* targ, char_data* ch,
                         int cmd, const void* arg,
                         SpecialProc* sp) {
	if(!mValid)
	    return false;

	if(!IsExit())
	    return false;

	if(cmd<1||cmd>6)
	    return false;

	map<GAMEDATA,int>& thisPath = mPaths[mStart];
	map<GAMEDATA,int>::iterator whatPoint;
	if((whatPoint=thisPath.find(ch->Ident()))==thisPath.end() ||
	   (*whatPoint).second!=mPoint)
	    return false;

	if (cmd-1==mDirect) {
	    room_data* test = real_roomp(mTarget);
	    if(test!=NULL) {
		char_from_room(ch);
		char_to_room(ch, mTarget);
		thisPath.erase(whatPoint);
		if (mNoisy)
		    send_to_char(
"You dont seem to be going where you intended.\n\r",ch);
		do_look(ch, "",15);
	    } else {
		error(targ, "invalid target room", mTarget);
		mValid = false;
	    }
	}

	return true;
    }

protected:
    void usage(room_data* rp) {
        mValid=false;
        print_log("magic_path(%ld): usage "
"\"magic_path [-noisy] [-end <toroom> [-exit <direction>]] <start> <point>\"",
                  rp->number);
    }

    void error(room_data* rp, const char* error_in, const char* mesg) {
        print_log("magic_path(%ld): %s: %s", rp->number, error_in, mesg);
    }

    void error(room_data* rp, const char* error_in, int mesg) {
        print_log("magic_path(%ld): %s: %d", rp->number, error_in, mesg);
    }

    bool IsEnd(void) const {
	return -1 != mTarget;
    }

    bool IsExit(void) const {
	return -1 != mDirect;
    }
};

base_special_procedure::option_list	magic_path_room::mOptions[] = {
    BSP_BOOL("-noisy", magic_path_room::mNoisy, false),
    BSP_INT("-end", magic_path_room::mTarget, -1),
    BSP_INT("-exit", magic_path_room::mDirect, -1),
    { NULL }
};

map<int, map<GAMEDATA,int> > magic_path_room::mPaths;


magic_path_room::magic_path_room(room_data* rp, const char*& options)
        : special_procedure<room_data>(rp) {
    mValid = true;

    if(!parse_options(options, mOptions))
        usage(rp);

    char buf[MAX_STRING_LENGTH];

    // get start num - unique identifier
    options = one_argument(options, buf);
    if(!*buf || !isdigit(buf[0])) {
        usage(rp);
        return;
    }
    mStart = atoi(buf);
    map<GAMEDATA,int> blah;
    mPaths.insert(make_pair(mStart,blah));

    // get point num - distance along path
    options = one_argument(options, buf);
    if(!*buf || !isdigit(buf[0])) {
        usage(rp);
        return;
    }
    mPoint = atoi(buf);

    // -exit requires -end
    if(IsExit() && !IsEnd()) {
	usage(rp);
	return;
    }
}

bool magic_path(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return special_glue(rp, ch, type, cmd, arg, sp, (magic_path_room*) 0);
}

bool kill_shift(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    if(type == occurCommand && cmd == 381) {
        send_to_char("A strange force holds your cells in place.\n\r", ch);
        return true;
    }
    return false;
}

bool god_protected(room_data* rp, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return false;
}
