/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/08 05:46:44 $
*  $Revision: 1.44 $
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

/* ********************************************************************
*  Special procedures for objects                                     *
******************************************************************** */


int soap(obj_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char_data *t;
    obj_data *obj;
    char dummy[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], *argument;

    if (type != occurCommand || cmd != 172)
        return(FALSE);

    if((obj = FindObject(ch->equipment[WEAR_OFFHAND])) != targ)
        return FALSE;

    argument = one_argument((char *) arg, dummy);
    if(!(*dummy))
        return(FALSE);
    only_argument(argument, name);
    if(!(*name))
        return(FALSE);

    if (!(t = get_char_room_vis(ch, name)))
        return(FALSE);

    if (affected_by_spell(t,SPELL_WEB)) {
        affect_from_char(t,SPELL_WEB);
        act("$n washes some webbing off $N with $p.",TRUE,ch,obj,t,TO_ROOM);
        act("You wash some webbing off $N with $p.",FALSE,ch,obj,t,TO_CHAR);
    } else {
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

int nodrop(obj_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *argument;
    const char* name;
    bool do_all;
    int j = 0, num;
    char_data* t = 0;

    if(type != occurCommand)
        return FALSE;

    switch(cmd) {
    case 10:			/* Get */
    case 60:			/* Drop */
    case 72:			/* Give */
    case 156:			/* Steal */
        break;
    default:
        return FALSE;
    }

    argument = one_argument((char *) arg, obj_name);
    if (!*obj_name)
        return FALSE;

    obj = NULL;
    do_all = false;

    if(!(strncmp(obj_name,"all",3))) {
        do_all = true;
        num = IS_CARRYING_N(ch);
    } else {
        strncpy(buf,obj_name, sizeof(buf));
        name = buf;
        if(!(num = get_number(&name)))
            return FALSE;
    }

    /* Look in the room first, in get case */
    if(cmd == 10) {
        room_data* rp = real_roomp(ch->in_room);
        j = 1;
        OBJ_IN_GDLIST(i, rp->contents)
            if (i->item_number>=0)
                if (do_all || isname(name, OBJ_NAME(i)))
                    if(do_all || j == num) {
                        if(ObjHasProc(i, nodrop)) {
                            obj = i;
                            break;
                        }
                    } else
                        ++j;
        END;
    }

    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
        /* Don't bother with get anymore */
        if(cmd == 10)
            return(FALSE);

    OBJ_IN_GDLIST(i, ch->carrying)
    if (i->item_number>=0)
        if (do_all || isname(name, OBJ_NAME(i)))
            if(do_all || j == num) {
                if (ObjHasProc(i, nodrop)) {
                    obj = i;
                    break;
                } else if(!do_all)
                    return FALSE;
            } else
                ++j;
    END;

    /* Musta been something else */
    if(!obj)
        return FALSE;

    if((cmd == 72) || (cmd == 156)) {
        only_argument(argument, vict_name);
        if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
            return FALSE;
    }

    switch(cmd) {

    case 10:
        if(!IS_IMMORTAL(ch)) {
            act("$p disintegrates when you try to pick it up!",
                FALSE, ch, obj, 0, TO_CHAR);
            act("$n tries to get $p, but it disintegrates in his hand!",
                FALSE, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
            if(do_all)
                return FALSE;
            else
                return TRUE;
        } else
            return FALSE;

    case 60:
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You drop $p to the ground, and it shatters!",
                FALSE, ch, obj, 0, TO_CHAR);
            act("$n drops $p, and it shatters!", FALSE, ch, obj, 0, TO_ROOM);
            i = make_object(OBJ_SCRAPS, VIRTUAL);
            snprintf(buf, sizeof(buf),  "Scraps from %s lie in a pile here.",
                     OBJ_SHORT(obj).c_str());
            i->description = buf;
            obj_to_room(i, ch->in_room);
            obj_from_char(obj);
            extract_obj(obj);
            if(do_all)
                return FALSE;
            else
                return TRUE;
        } else
            return FALSE;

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
                if(do_all)
                    return FALSE;
                else
                    return TRUE;
            } else
                return FALSE;
        } else
            return FALSE;

    case 156:			/* Steal */
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You cannot seem to steal $p from $N.",
                FALSE, ch, obj, t, TO_CHAR);
            act("$N tried to steal something from you!",FALSE,t,obj,ch,TO_CHAR);
            act("$N tried to steal something from $n!",FALSE,t,obj,ch,TO_ROOM);
            return TRUE;
        } else
            return FALSE;

    default:
        return FALSE;
    }

    return FALSE;
}

#define HERO_EXP_RESTORE 20000000l
int obj_hero_ring(obj_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data *obj, *i;
    char buf[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
    char vict_name[MAX_INPUT_LENGTH], *argument;
    const char* name;
    bool do_all;
    int j, num, action;
    char_data* t = 0;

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
        return FALSE;
    }

    argument = one_argument((char *) arg, obj_name);
    if (!*obj_name)
        return FALSE;

    obj = 0x0;
    do_all = false;

    if(!(strncmp(obj_name,"all",3))) {
        do_all = true;
        num = IS_CARRYING_N(ch);
    } else {
        strncpy(buf,obj_name,sizeof(buf));
        name = buf;
        if(!(num = get_number(&name)))
            return FALSE;
    }

    /* Look in the room first, in get case */
    if(cmd == 10) {
        room_data* rp = real_roomp(ch->in_room);

        j = 1;
        OBJ_IN_GDLIST(i, rp->contents)
            if (i->item_number>=0)
                if (do_all || isname(name, OBJ_NAME(i)))
                    if(do_all || j == num) {
                        if (ObjHasProc(i, obj_hero_ring)) {
                            obj = i;
                            break;
                        }
                    } else
                        ++j;
        END;
    }

    /* Check the character's inventory for give, drop, steal. */
    if(!obj)
        /* Don't bother with get anymore */
        if(cmd == 10)
            return(FALSE);

    j = 1;
    OBJ_IN_GDLIST(i, ch->carrying)
        if (i->item_number>=0)
            if (do_all || isname(name, OBJ_NAME(i)))
                if(do_all || j == num) {
                    if (ObjHasProc(i, obj_hero_ring)) {
                        obj = i;
                        break;
                    } else if(!do_all)
                        return FALSE;
                } else
                    ++j;
    END;

    /* Musta been something else unless cmd==USE of course.*/
    if( (!obj) && (cmd!=172) )
        return FALSE;

    if((cmd == 72) || (cmd == 156)) {
        only_argument(argument, vict_name);
        if((!*vict_name) || (!(t = get_char_room_vis(ch, vict_name))))
            return FALSE;
    }

    switch(cmd) {

    case 10:
        if(!IS_IMMORTAL(ch)) {
            act("$p disintegrates when you try to pick it up!",
                FALSE, ch, obj, 0, TO_CHAR);
            act("$n tries to get $p, but it disintegrates in his hand!",
                FALSE, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
            if(do_all)
                return FALSE;
            else
                return TRUE;
        } else
            return FALSE;

    case 60:
        if (!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You drop $p to the ground, and it shatters!",
                FALSE, ch, obj, 0, TO_CHAR);
            act("$n drops $p, and it shatters!", FALSE, ch, obj, 0, TO_ROOM);
            i = make_object(OBJ_SCRAPS, VIRTUAL);
            snprintf(buf, sizeof(buf),  "Scraps from %s lie in a pile here.",
                     OBJ_SHORT(obj).c_str());
            i->description = buf;
            obj_to_room(i, ch->in_room);
            obj_from_char(obj);
            extract_obj(obj);
            if(do_all)
                return FALSE;
            else
                return TRUE;
        } else
            return FALSE;

    case 72:
        if (!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            if(!IS_IMMORTAL(ch)) {
                act("You try to give $p to $N, but it vanishes!",
                    FALSE, ch, obj, t, TO_CHAR);
                act("$N tries to give $p to you, but it fades away!",
                    FALSE, t, obj, ch, TO_CHAR);
                act("As $n tries to give $p to $N, it vanishes!",
                    FALSE, ch, obj, t, TO_ROOM);
                extract_obj(obj);
                if(do_all)
                    return FALSE;
                else
                    return TRUE;
            } else
                return FALSE;
        } else
            return FALSE;

    case 156:			/* Steal */
        if(!IS_SET(obj->extra_flags,ITEM_NODROP)) {
            act("You cannot seem to steal $p from $N.",
                FALSE, ch, obj, t, TO_CHAR);
            act("$N tried to steal something from you!",FALSE,t,obj,ch,TO_CHAR);
            act("$N tried to steal something from $n!",FALSE,t,obj,ch,TO_ROOM);
            return TRUE;
        } else
            return FALSE;

    case 172:
        /*
         *  If the ring is not being held, abort.
         */

        if(targ != FindObject(ch->equipment[WEAR_OFFHAND]))
            return FALSE;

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
            act("As you hold the $p up, nothing happens...",TRUE,ch,targ,NULL,TO_CHAR);
            act("As $N holds $S $p up, $s gets an unhappy look upon $m face.",TRUE,ch,targ,ch,TO_ROOM);
            break;

        case 1:
            /*
             *  act(you twist the ring or somethign like that)
             *  restore the wearer to full hps/mana/move
             */
            if(!IS_IMMORTAL(ch))
                GET_EXP(ch)-=HERO_EXP_RESTORE;
            act("As you hold the $p up towards the heavens,",
                TRUE,ch,targ,NULL,TO_CHAR);
            act("you feel drained of energy but then...",
                TRUE,ch,targ,NULL,TO_CHAR);
            act("you feel a rush of power flow through you.",
                TRUE,ch,obj,NULL,TO_CHAR);
            act("As $N holds $S $p up towards the sky, an aura of power forms about $m.",TRUE,ch,targ,ch,TO_ROOM);

            ch->mana=GET_MAX_MANA(ch);
            ch->hit=GET_MAX_HIT(ch);
            ch->move=GET_MAX_MOVE(ch);
            update_regens(ch, updateAll);
            add_char_to_hero_list(ch);
            break;
        }
        return TRUE;
    default:
        return FALSE;
    }
}


int Fountain(obj_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int bits, water;
    char buf[MAX_INPUT_LENGTH];
    char_data *tmp_char;
    obj_data* obj;

    if(type != occurCommand)
        return FALSE;

    if(cmd == 248) {
        one_argument((char *) arg, buf); /* buf = object */
        bits = generic_find(buf, FIND_OBJ_INV | FIND_OBJ_ROOM |
                            FIND_OBJ_EQUIP, ch, &tmp_char, &obj);

        if (!bits)
            return FALSE;

        if (ITEM_TYPE(obj) !=ITEM_DRINKCON) {
            send_to_char("Thats not a drink container!\n\r", ch);
            return TRUE;
        }

        if (IS_SET(obj->value[3], DRINK_PERM)) {
            send_to_char("No way you can fill that bottomless thing.\n\r", ch);
            return TRUE;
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
            act("$p is filled.", FALSE, ch,obj,0,TO_CHAR);
            act("$n fills $p with water.", FALSE, ch,obj,0,TO_ROOM);
        }
    } else if(cmd == 11) {
        only_argument((char*) arg,buf);

        if (str_cmp(buf, "fountain") && str_cmp(buf, "water")) {
            return(FALSE);
        }

        if((GET_COND(ch,DRUNK)>15)&&(GET_COND(ch,THIRST)>0)) {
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

        if(!IsVampire(ch)) {
            if (GET_COND(ch,THIRST) != -1)
                SET_COND(ch,THIRST, 24);
            if (GET_COND(ch,FULL) != -1)
                SET_COND(ch,FULL,GET_COND(ch, FULL) + 12);

            if (GET_COND(ch,FULL)>24)
                SET_COND(ch,FULL,24);
        }

        if(GET_COND(ch,THIRST)>20)
            act("You do not feel thirsty.",FALSE,ch,0,0,TO_CHAR);
        if(GET_COND(ch,FULL)>20)
            act("You are full.",FALSE,ch,0,0,TO_CHAR);
    } else
        return FALSE;

    return TRUE;
}

int atm_machine(obj_data* rp, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int money;

    if(type != occurCommand || (cmd != 219 && cmd != 220 && cmd != 221))
        return FALSE;

    money = atoi((char *) arg);

    if (IS_NPC(ch)) {
        send_to_char("We're sorry, but you don't have an account here.\n\r",
                     ch);
        return(TRUE);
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

    return TRUE;
}

class book_data {
public:
    book_data(int vnum);
    ~book_data(void);

    void	read(char_data* ch, const char* name, const char* arg);

private:
    vector<sstring_t, collectable>	iChapText;
};

int book(obj_data* obj, char_data *ch,
         OccurType type, int cmd, const void *args, SpecialProc *sp) {
    switch(type) {
    case occurCreate:		// read in the book and built it's index
        sp->extra = (long) new book_data(virt_object(obj->item_number));
        break;

    case occurDelete:		// release our extra structures
        delete (book_data*) sp->extra;
        break;

    case occurCommand: {
            obj_data*	target;
            char			name[MAX_INPUT_LENGTH];
            const char*		arg = one_argument((const char*) args, name);

            if(cmd == 63 &&		// "read"
                    (target = get_obj_vis_accessible(ch, name)) &&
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
    string_block	sb;
    string_block	titles;
    bool		titled = false;

    snprintf(buf, sizeof(buf), "books/%d", vnum);

    if(!(fp = fopen(buf, "r"))) {
        print_log("Can't open book datafile: %s", buf);
        iChapText.push_back("You seem to have found an empty book");
        return;
    }

    while(fgets(buf, sizeof(buf), fp)) {
        if(!strcmp(buf, "#\n")) {
            if(titled) {
                iChapText.push_back(sb.make_string());
                sb.empty();
                titled = false;
            }
        } else {
            if(!titled) {
                titled = true;
                titles.printf("%2d.  %s\r", iChapText.size() + 1, buf);
            }

            sb.append(buf);
            sb.append("\r");
        }
    }

    if(titled) {
        iChapText.push_back(sb.make_string());
        sb.empty();
    }

    iChapText.insert(iChapText.begin(), titles.make_string());

    fclose(fp);
}

book_data::~book_data(void) {
    iChapText.erase(iChapText.begin(), iChapText.end());
}

void book_data::read(char_data* ch, const char* name, const char* arg) {
    int	idx = atoi(arg);

    if(idx < 0 || idx >= (int) iChapText.size())
        idx = 0;

    send_to_char(iChapText[idx], ch);

    if(idx == 0)
        print_ch(ch,
                 "\n\rTo read a chapter type \"read %s <chapter>\"\n\r",
                 name);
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
                    AddTarget(start++, FALSE);
            } else
                AddTarget(start, TRUE);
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
            print_log("range_gate (%s) has invalid target: %d",
                      OBJ_NAME(obj).c_str(), vnum);
            return true;
        }

        // print some messages
        act("You step into $p and the world shifts around you.\n\r",
            FALSE, ch, obj, NULL, TO_CHAR);
        act("$n steps into $p and fades from existence.\n\r",
            TRUE, ch, obj, NULL, TO_ROOM);

        // transfer them
        char_from_room(ch);
        char_to_room(ch, rp->number);

        // print some more messages
        act("With a loud pop, $n appears from nowhere.\n\r",
            FALSE, ch, NULL, NULL, TO_ROOM);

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

int range_gate(obj_data* obj, char_data* ch,
               OccurType type, int cmd, const void* arg, SpecialProc* sp) {
    return special_glue(obj, ch, type, cmd, arg, sp, (range_gate_proc*) 0);
}
