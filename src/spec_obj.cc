/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/11 04:07:35 $
*  $Revision: 1.50 $
*/
#include "system.h"

#include <cstdio>
#include <cstdlib>

#include <cctype>

#include "structs.h"
#include "config.h"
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
#include "spec.h"
#include "util_num.h"
#include "XMLFile.h"
#include "XMLUtils.h"
#include <xercesc/dom/DOMElement.hpp>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMNodeList.hpp>
#include <xercesc/dom/DOMText.hpp>

/* ********************************************************************
*  Special procedures for objects                                     *
******************************************************************** */


bool soap(obj_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char_data *t;
    obj_data *obj;
    char dummy[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], *argument;

    if (type != occurCommand || cmd != 172)
        return false;

    if((obj = FindObject(ch->equipment[WEAR_OFFHAND])) != targ)
        return false;

    argument = one_argument((const char *) arg, dummy);
    if(!(*dummy))
        return false;
    only_argument(argument, name);
    if(!(*name))
        return false;

    if (!(t = get_char_room_vis(ch, name)))
        return false;

    if (affected_by_spell(t,SPELL_WEB)) {
        affect_from_char(t,SPELL_WEB);
        act("$n washes some webbing off $N with $p.",true,ch,obj,t,TO_ROOM);
        act("You wash some webbing off $N with $p.",false,ch,obj,t,TO_CHAR);
    } else {
        act("$n gives $N a good lathering with $p.",true,ch,obj,t,TO_ROOM);
        act("You give $N a good lathering with $p.",false,ch,obj,t,TO_CHAR);
    }

    obj->value[0]--;
    if(!obj->value[0]) {
        act("That used up $p.",false,ch,obj,t,TO_CHAR);
        extract_obj(obj);
    }
    return false;
}

bool nodrop(obj_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *argument;
    const char* name;
    bool do_all;
    int j = 0, num;
    char_data* t = 0;

    if(type != occurCommand)
        return false;

    switch(cmd) {
    case 10:			/* Get */
    case 60:			/* Drop */
    case 72:			/* Give */
    case 156:			/* Steal */
        break;
    default:
        return false;
    }

    argument = one_argument((const char *) arg, obj_name);
    if (!*obj_name)
        return false;

    obj = NULL;
    do_all = false;

    if(!(strncmp(obj_name,"all",3))) {
        do_all = true;
        num = IS_CARRYING_N(ch);
    } else {
        strncpy(buf,obj_name, sizeof(buf));
        name = buf;
        if(!(num = get_number(&name)))
            return false;
    }

    /* Look in the room first, in get case */
    if(cmd == 10) {
        room_data* rp = real_roomp(ch->in_room);
        j = 1;
        OBJ_IN_GDLIST(i2, rp->contents) {
            if (i2->item_number>=0)
                if (do_all || isname(name, OBJ_NAME(i2)))
                    if(do_all || j == num) {
                        if(ObjHasProc(i2, nodrop)) {
                            obj = i2;
                            break;
                        }
                    } else
                        ++j;
	} END;
    }

    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
        /* Don't bother with get anymore */
        if(cmd == 10)
            return false;

    OBJ_IN_GDLIST(i2, ch->carrying) {
        if (i2->item_number>=0)
            if (do_all || isname(name, OBJ_NAME(i2)))
                if(do_all || j == num) {
                    if (ObjHasProc(i2, nodrop)) {
                        obj = i2;
                        break;
                    } else if(!do_all)
                        return false;
                } else
                    ++j;
    } END;

    /* Musta been something else */
    if(!obj)
        return false;

    if((cmd == 72) || (cmd == 156)) {
        only_argument(argument, vict_name);
        if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
            return false;
    }

    switch(cmd) {

    case 10:
        if(!IS_IMMORTAL(ch)) {
            act("$p disintegrates when you try to pick it up!",
                false, ch, obj, 0, TO_CHAR);
            act("$n tries to get $p, but it disintegrates in his hand!",
                false, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
            if(do_all)
                return false;
            else
                return true;
        } else
            return false;

    case 60:
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You drop $p to the ground, and it shatters!",
                false, ch, obj, 0, TO_CHAR);
            act("$n drops $p, and it shatters!", false, ch, obj, 0, TO_ROOM);
            i = make_object(OBJ_SCRAPS, VIRTUAL);
            snprintf(buf, sizeof(buf),  "Scraps from %s lie in a pile here.",
                     OBJ_SHORT(obj).c_str());
            i->description = buf;
            obj_to_room(i, ch->in_room);
            obj_from_char(obj);
            extract_obj(obj);
            if(do_all)
                return false;
            else
                return true;
        } else
            return false;

    case 72:
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            if(!IS_IMMORTAL(ch)) {
                act("You try to give $p to $N, but it vanishes!",
                    false, ch, obj, t, TO_CHAR);
                act("$N tries to give $p to you, but it fades away!",
                    false, t, obj, ch, TO_CHAR);
                act("As $n tries to give $p to $N, it vanishes!",
                    false, ch, obj, t, TO_ROOM);
                extract_obj(obj);
                if(do_all)
                    return false;
                else
                    return true;
            } else
                return false;
        } else
            return false;

    case 156:			/* Steal */
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You cannot seem to steal $p from $N.",
                false, ch, obj, t, TO_CHAR);
            act("$N tried to steal something from you!",false,t,obj,ch,TO_CHAR);
            act("$N tried to steal something from $n!",false,t,obj,ch,TO_ROOM);
            return true;
        } else
            return false;

    default:
        return false;
    }

    return false;
}

#define HERO_EXP_RESTORE 20000000l
bool obj_hero_ring(obj_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *argument;
    const char* name;
    bool do_all;
    int j, num, action;
    char_data* t = 0;

    if(type != occurCommand)
        return false;

    switch(cmd) {
    case 10:			/* Get */
    case 60:			/* Drop */
    case 72:			/* Give */
    case 156:			/* Steal */
    case 172:			/* Use */
        break;
    default:
        return false;
    }

    argument = one_argument((const char *) arg, obj_name);
    if (!*obj_name)
        return false;

    obj = 0x0;
    do_all = false;

    if(!(strncmp(obj_name,"all",3))) {
        do_all = true;
        num = IS_CARRYING_N(ch);
    } else {
        strncpy(buf,obj_name,sizeof(buf));
        name = buf;
        if(!(num = get_number(&name)))
            return false;
    }

    /* Look in the room first, in get case */
    if(cmd == 10) {
        room_data* rp = real_roomp(ch->in_room);

        j = 1;
        OBJ_IN_GDLIST(i2, rp->contents) {
            if (i2->item_number>=0)
                if (do_all || isname(name, OBJ_NAME(i2)))
                    if(do_all || j == num) {
                        if (ObjHasProc(i2, obj_hero_ring)) {
                            obj = i2;
                            break;
                        }
                    } else
                        ++j;
	} END;
    }

    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
        /* Don't bother with get anymore */
        if(cmd == 10)
            return false;

    j = 1;
    OBJ_IN_GDLIST(i2, ch->carrying) {
        if (i2->item_number>=0)
            if (do_all || isname(name, OBJ_NAME(i2)))
                if(do_all || j == num) {
                    if (ObjHasProc(i2, obj_hero_ring)) {
                        obj = i2;
                        break;
                    } else if(!do_all)
                        return false;
                } else
                    ++j;
    } END;

    /* Musta been something else unless cmd==USE of course.*/
    if( (!obj) && (cmd!=172) )
        return false;

    if((cmd == 72) || (cmd == 156)) {
        only_argument(argument, vict_name);
        if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
            return false;
    }

    switch(cmd) {

    case 10:
        if(!IS_IMMORTAL(ch)) {
            act("$p disintegrates when you try to pick it up!",
                false, ch, obj, 0, TO_CHAR);
            act("$n tries to get $p, but it disintegrates in his hand!",
                false, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
            if(do_all)
                return false;
            else
                return true;
        } else
            return false;

    case 60:
        if (!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You drop $p to the ground, and it shatters!",
                false, ch, obj, 0, TO_CHAR);
            act("$n drops $p, and it shatters!", false, ch, obj, 0, TO_ROOM);
            i = make_object(OBJ_SCRAPS, VIRTUAL);
            snprintf(buf, sizeof(buf),  "Scraps from %s lie in a pile here.",
                     OBJ_SHORT(obj).c_str());
            i->description = buf;
            obj_to_room(i, ch->in_room);
            obj_from_char(obj);
            extract_obj(obj);
            if(do_all)
                return false;
            else
                return true;
        } else
            return false;

    case 72:
        if (!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            if(!IS_IMMORTAL(ch)) {
                act("You try to give $p to $N, but it vanishes!",
                    false, ch, obj, t, TO_CHAR);
                act("$N tries to give $p to you, but it fades away!",
                    false, t, obj, ch, TO_CHAR);
                act("As $n tries to give $p to $N, it vanishes!",
                    false, ch, obj, t, TO_ROOM);
                extract_obj(obj);
                if(do_all)
                    return false;
                else
                    return true;
            } else
                return false;
        } else
            return false;

    case 156:			/* Steal */
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You cannot seem to steal $p from $N.",
                false, ch, obj, t, TO_CHAR);
            act("$N tried to steal something from you!",false,t,obj,ch,TO_CHAR);
            act("$N tried to steal something from $n!",false,t,obj,ch,TO_ROOM);
            return true;
        } else
            return false;

    case 172:
        /*
         *  If the ring is not being held, abort.
         */

        if(targ != FindObject(ch->equipment[WEAR_OFFHAND]))
            return false;

        if(GET_EXP(ch)<HERO_EXP_RESTORE)
            action=0;
        else
            action=1;

        if (IS_IMMORTAL(ch))
            action=1;

        switch(action) {
        case 0:
            /*
             * Not enough exp to power the ring.
             */
            act("As you hold the $p up, nothing happens...",true,ch,targ,NULL,TO_CHAR);
            act("As $N holds $S $p up, $s gets an unhappy look upon $m face.",true,ch,targ,ch,TO_ROOM);
            break;

        case 1:
            /*
             *  act(you twist the ring or somethign like that)
             *  restore the wearer to full hps/mana/move
             */
            if(!IS_IMMORTAL(ch))
                GET_EXP(ch)-=HERO_EXP_RESTORE;
            act("As you hold the $p up towards the heavens,",
                true,ch,targ,NULL,TO_CHAR);
            act("you feel drained of energy but then...",
                true,ch,targ,NULL,TO_CHAR);
            act("you feel a rush of power flow through you.",
                true,ch,obj,NULL,TO_CHAR);
            act("As $N holds $S $p up towards the sky, an aura of power forms about $m.",true,ch,targ,ch,TO_ROOM);

            ch->mana=GET_MAX_MANA(ch);
            ch->hit=GET_MAX_HIT(ch);
            ch->move=GET_MAX_MOVE(ch);
            update_regens(ch, updateAll);
            add_char_to_hero_list(ch);
            break;
        }
        return true;
    default:
        return false;
    }
}


bool Fountain(obj_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int bits, water;
    char buf[MAX_INPUT_LENGTH];
    char_data *tmp_char;
    obj_data* obj;

    if(type != occurCommand)
        return false;

    if(cmd == 248) {
        one_argument((const char *) arg, buf); /* buf = object */
        bits = generic_find(buf, FIND_OBJ_INV | FIND_OBJ_ROOM |
                            FIND_OBJ_EQUIP, ch, &tmp_char, &obj);

        if (!bits)
            return false;

        if (ITEM_TYPE(obj) !=ITEM_DRINKCON) {
            send_to_char("Thats not a drink container!\n\r", ch);
            return true;
        }

        if (IS_SET(obj->value[3], DRINK_PERM)) {
            send_to_char("No way you can fill that bottomless thing.\n\r", ch);
            return true;
        }
        /* Calculate water it can contain */
        water = obj->value[0]-obj->value[1];

        if (water > 0) {
        /* this code is useless as is so commented out */
/*            if ((obj->value[2] != LIQ_WATER) && (obj->value[1] != 0)) {
                name_from_drinkcon(obj);
                obj->value[2] = LIQ_SLIME;
                name_to_drinkcon(obj);
            }
*/
            name_from_drinkcon(obj);
            obj->value[2] = LIQ_WATER;
            obj->value[1] += water;
            weight_change_object(obj, water);
            name_to_drinkcon(obj);
            act("$p is filled.", false, ch,obj,0,TO_CHAR);
            act("$n fills $p with water.", false, ch,obj,0,TO_ROOM);
        }
    } else if(cmd == 11) {
        only_argument((const char*) arg,buf);

        if (str_cmp(buf, "fountain") && str_cmp(buf, "water")) {
            return false;
        }

        if((GET_COND(ch,DRUNK)>15)&&(GET_COND(ch,THIRST)>0)) {
            /* The pig is drunk */
            act("You're just sloshed.", false, ch, 0, 0, TO_CHAR);
            act("$n looks really drunk.", true, ch, 0, 0, TO_ROOM);
            return true;
        }

        if((GET_COND(ch,FULL)>20)&&(GET_COND(ch,THIRST)>0)) /* Stomach full */
        {
            act("Your stomach can't contain anymore!",false,ch,0,0,TO_CHAR);
            return true;
        }

        send_to_char("You drink from the fountain\n\r", ch);

        if(!IsVampire(ch)) {
            if (GET_COND(ch,THIRST) != -1)
                SET_COND(ch,THIRST, 24);
            if (GET_COND(ch,FULL) != -1)
                SET_COND(ch,FULL,GET_COND(ch, FULL) + 12);

            if (GET_COND(ch,FULL)>24)
                SET_COND(ch,FULL,24);
        }

        if(GET_COND(ch,THIRST)>20)
            act("You do not feel thirsty.",false,ch,0,0,TO_CHAR);
        if(GET_COND(ch,FULL)>20)
            act("You are full.",false,ch,0,0,TO_CHAR);
    } else
        return false;

    return true;
}

bool atm_machine(obj_data* rp, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int money;

    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
        return false;

    money = atoi((const char *) arg);

    if (IS_NPC(ch)) {
        send_to_char("We're sorry, but you don't have an account here.\n\r",
                     ch);
        return true;
    }

    if (GET_BANK(ch) > GET_MAX_LEVEL(ch)*800000) {
        send_to_char("We're sorry, mud law limits deposits to 800k/level.\n\r",
                     ch);
        GET_GOLD(ch) += GET_BANK(ch)-GET_MAX_LEVEL(ch)*800000;
        GET_BANK(ch) = GET_MAX_LEVEL(ch)*800000;
    }


    switch(cmd) {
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
            SaveChar(NULL, ch, ch->in_room, false);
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
        else {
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

    return true;
}

class book_proc : public special_procedure<obj_data> {
    class chapter {
    public:
	chapter(DOMElement* element) 
	{
	    setFromAttribute(mTitle, element, "title");

	    //	    element->normalize();

	    DOMNode*	node = element->getFirstChild();
	    DOMText*	text = dynamic_cast<DOMText*>(node);
		
	    if(NULL != text)
	    {
		XMLTranscode	value(text->getNodeValue());
		mText.append(value.c_str());
	    }
	}
	chapter(const sstring_t& title,
		const sstring_t& text)
	    : mTitle(title), mText(text)
	{
	}
	chapter(const chapter& chapter)
	    : mTitle(chapter.mTitle), mText(chapter.mText)
	{
	}
	
	chapter& operator=(const chapter& chapter)
	{
	    mTitle = chapter.mTitle;
	    mText = chapter.mText;
	    return *this;
	}

	void			read(char_data* ch)
	{
	    mText.page_string(ch);
	}

	const sstring_t&	title(void) const { return mTitle; }

    private:
	sstring_t		mTitle;
	string_block		mText;
    };

public:
    book_proc(obj_data* object, const char*& options)
	: special_procedure<obj_data>(object)
    {
    }

    virtual bool Command(obj_data* obj, char_data* ch,
                         int cmd, const void* args,
                         SpecialProc* sp)
    {
	if(cmd != 63)
	   return false;

	char		name[MAX_INPUT_LENGTH];
	const char*	arg = one_argument((const char*) args, name);
	obj_data*	target;

	if((target = get_obj_vis_accessible(ch, name)) != obj)
	    return false;

	read(ch, name, arg);

	return true;
    }

private:
    void	read_book_file(void)
    {
	char	file[256];
	snprintf(file, sizeof(file), "books/%d.xml", ObjVnum(mData));

	XMLFile	parser;
	DOMDocument*	doc = parser.parse(file, "book");
	if(NULL == doc)
	{
	    print_log("%s", parser.GetError().c_str());
	    return;
	}

	// get the root element (guildlist)
	DOMElement*	book = doc->getDocumentElement();

	// process each chapter
	XMLTranscode	tag("chapter");
	DOMNodeList*	chapters = book->getElementsByTagName(tag.xml_str());
	for(unsigned int i = 0 ; i < chapters->getLength() ; ++i)
	{
	    DOMElement*	element = dynamic_cast<DOMElement*>(chapters->item(i));
	    chapter	chap(element);

	    mChapters.push_back(chap);
	}
	
	// Make Index
	make_index();
    }

    void	read(char_data* ch, const char* name, const char* arg)
    {
	if(0 == mChapters.size())
	    read_book_file();

	unsigned int	idx = atoi(arg);

	if(idx >= mChapters.size())
	{
	    send_to_char("There don't seem to be that many pages.\n\r", ch);
	    return;
	}

	mChapters[idx].read(ch);
    }

    void make_index(void)
    {
	sstring_t	index;

	for(unsigned int i = 0 ; i < mChapters.size() ; ++i)
	{
	    char	buf[256];
	    snprintf(buf, sizeof(buf), "%d.  %s\n\r", 
		     i + 1, mChapters[i].title().c_str());

	    index += buf;
	}

	index += "To read a specific chapter try 'read <book> <chapter>'\n\r";

	mChapters.insert(mChapters.begin(),
			 chapter("Table of Contents", index));
    }

    vector<chapter, collectable>	mChapters;
};


bool book(obj_data* obj, char_data* ch,
               OccurType type, int cmd, const void* arg, SpecialProc* sp) {
    return special_glue(obj, ch, type, cmd, arg, sp, (book_proc*) 0);
}

class range_gate_proc : public special_procedure<obj_data> {
private:
    vector<long>	mTargets;
    bool		mIn;
    bool		mPeace;

    static base_special_procedure::option_list	mOptions[];

public:
    range_gate_proc(obj_data* object, const char*& options)
            : special_procedure<obj_data>(object) {

        if(!parse_options(options, mOptions))
            usage(object);

        do {
            char	buf[256];
            char*	ptr = buf;

            options = one_argument(options, buf);

            if(!*ptr)
                break;

            int		start = strtol(ptr, &ptr, 10);

            if(*ptr == '-') {
                int	end = strtol(ptr + 1, &ptr, 10);

                while(start <= end)
                    AddTarget(start++, false);
            } else
                AddTarget(start, true);
        } while(*options);
    }

~range_gate_proc(void) {}

    virtual void usage(obj_data* obj) {
        print_log("range_gate(%s): usage "
                  "\"range_gate [-in] [-peace] <room>|<room>-<room> ...\"",
                  OBJ_NAME(obj).c_str());
    }

    virtual bool Command(obj_data* obj, char_data* ch,
                         int cmd, const void* arg,
                         SpecialProc* sp) {
        const char* argument = (const char*) arg;

        // only enter is important
        if(cmd != 7)
            return false;

        // skip whitespace
        while(isspace(*argument))
            argument++;

        // make sure they're entering this gate
        if(!isname((const char*) argument, OBJ_NAME(obj)))
            return false;

        // make sure there's somewhere to go
        if(mTargets.size() == 0) {
            print_log("range_gate (%s) has no targets",
                      OBJ_NAME(obj).c_str());
            return true;
        }

        // figure out where to go
        long		vnum = mTargets[number(0, mTargets.size() - 1)];
        room_data*	rp = real_roomp(vnum);

        if(!rp) {
            print_log("range_gate (%s) has invalid target: %ld",
                      OBJ_NAME(obj).c_str(), vnum);
            return true;
        }

        // print some messages
        act("You step into $p and the world shifts around you.\n\r",
            false, ch, obj, NULL, TO_CHAR);
        act("$n steps into $p and fades from existence.\n\r",
            true, ch, obj, NULL, TO_ROOM);

        // transfer them
        char_from_room(ch);
        char_to_room(ch, rp->number);

        // print some more messages
        act("With a loud pop, $n appears from nowhere.\n\r",
            false, ch, NULL, NULL, TO_ROOM);

        // make them look around
        do_look(ch, "", -1);

        return true;
    }

    void AddTarget(int iRoom, bool iVerbose) {
        room_data*	rp = real_roomp(iRoom);

        if(!rp) {
            if(iVerbose)
                print_log("range_gate: %s: non-existent room: %d",
                          OBJ_NAME(mData).c_str(), iRoom);
        } else if(!mIn && IS_SET(rp->room_flags, NO_TRAVEL_IN)) {
            if(iVerbose)
                print_log("range_gate: %s: !IN: %d",
                          OBJ_NAME(mData).c_str(), iRoom);
        } else if(IS_SET(rp->room_flags, GOD_RM | IMMORT_RM)) {
            if(iVerbose)
                print_log("range_gate: %s: restricted room: %d",
                          OBJ_NAME(mData).c_str(), iRoom);
        } else if(!mPeace && IS_SET(rp->room_flags, PEACEFUL)) {
            if(iVerbose)
                print_log("range_gate: %s: PEACEFUL: %d",
                          OBJ_NAME(mData).c_str(), iRoom);
        } else
            mTargets.push_back(iRoom);
    }
};

base_special_procedure::option_list	range_gate_proc::mOptions[] = {
            BSP_BOOL("-in", range_gate_proc::mIn, false),
            BSP_BOOL("-peace", range_gate_proc::mPeace, false),
            { NULL }
        };

bool range_gate(obj_data* obj, char_data* ch,
               OccurType type, int cmd, const void* arg, SpecialProc* sp) {
    return special_glue(obj, ch, type, cmd, arg, sp, (range_gate_proc*) 0);
}
