/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/11/12 21:04:39 $
*  $Revision: 1.85.2.3 $
*/

#include "system.h"

#include <cstdio>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "recept.h"
#include "utility.h"
#include "comm.h"
#include "spec.h"
#include "race.h"
#include "util_str.h"
#include "handler.h"
#include "magicutils.h"
#include "multiclass.h"
#include "act.h"
#include "interp.h"
#include "hero.h"
#include "util_mem.h"
#include "utils.h"
#include "periodic.h"
#include "CGuild.h"

#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>

#include "XMLFile.h"
#include "XMLUtils.h"

/*
 * auto and default rent rates
 */
#define DEFAULT_RENT_NORMAL	0
#define DEFAULT_RENT_LIMITED	35
#define MAX_OBJ_SAVE		50


rent_info_t auto_rent_info =	{ 100, 100 };	// way high auto-rent rent
rent_info_t crash_rent_info =	{ 0, 0 };	// no rent for crash saves

rent_info_t default_rent_info = { DEFAULT_RENT_NORMAL, DEFAULT_RENT_LIMITED };

static void drop_unrented_obj(char_data* ch, obj_data* obj);
static void drop_unrented_obj(char_data* ch, GDLIST& list);

int SaveChar(char_data* recep, char_data* ch,
             int in_room, int get_offer) {
    int status = 0;
    char_data*	rch;
    obj_data* was_equip[MAX_WEAR];
    int	i;
    char file[256], new_file[256], bak_file[256];
#ifdef NUKE_OLD_PFILES
    char old_file[256];
#endif
    char *name;
    int hit, mana, move, old_room;

    if(!IS_PC(ch))
        return 1;

    rch = real_character(ch);
    hit = GET_HIT(ch);
    mana = GET_MANA(ch);
    move = GET_MOVE(ch);
    old_room = ch->in_room;

    if(get_offer) {
        obj_cost cost;

        OfferChar(recep, ch, &cost, in_room);
    }

    if(rch != ch) {
        for(i = 1 ; i < MAX_WEAR ; ++i)
            was_equip[i] = FindObject(ch->equipment[i]);

        SwitchStuff(ch, rch);

        rch->desc = ch->desc;
    }

    name = lower(GET_IDENT(rch));
    snprintf(file, sizeof(file), "players.d/%c/%s.xml", *name, name);
    snprintf(new_file, sizeof(new_file), "players.d/%c/%s.tmp", *name, name);
    snprintf(bak_file, sizeof(bak_file), "players.d/%c/%s.bak", *name, name);

#ifdef NUKE_OLD_PFILES
    snprintf(old_file, sizeof(old_file), "players.d/%c/%s", *name, name);
#endif

    errno = 0;

    try
    {
	XMLFile	writer;
	DOMDocument*document = writer.createDocument("player",
						     "-//dead.greenwing.com//Area File 1.0//EN",
						     "DeadOfNight.dtd");
	
	ch->in_room = in_room;

	DOMElement*	docElt = document->getDocumentElement();
	document->removeChild(docElt);

	DOMElement*	element = rch->buildDOM(document);
	document->appendChild(element);

	if(!writer.write(new_file))
	{
	    print_log("%s", writer.GetError().c_str());
	    throw -1;
	}

	if(!access(bak_file, F_OK) && unlink(bak_file)) 
	{
	    print_log("%s: Can't unlink %s", strerror(errno), bak_file);
	    throw -1;
	}

	if(!access(file, F_OK) && rename(file, bak_file)) 
	{
	    print_log("%s: Can't rename(%s,%s)",
		      strerror(errno), file, bak_file);
	    throw -1;
	}

	if(rename(new_file, file)) 
	{
	    print_log("%s: Can't rename(%s, %s)",
		      strerror(errno), new_file, file);
	    throw -1;
	}

	if(!access(bak_file, F_OK) && unlink(bak_file)) 
	{
	    print_log("%s: Can't unlink(%s) after save",
		      strerror(errno), bak_file);
	}

#ifdef NUKE_OLD_PFILES
	if(!access(old_file, F_OK) && unlink(old_file))
	{
	    print_log("%s: Can't unlink(%s) after save",
		      strerror(errno), bak_file);
	}
#endif
    }
    catch(...)
    {
	status = -1;
    }

    ch->in_room = old_room;

    if(rch != ch) {
        SwitchStuff(rch, ch);
        rch->desc = 0;

        for(i = 1 ; i < MAX_WEAR ; ++i) {
            if(was_equip[i]) {
                obj_from_char(was_equip[i]);
                raw_equip(ch, was_equip[i], i);
            }
        }
    }

    ch->hit = hit;
    ch->move = move;
    ch->mana = mana;

    return status;
}

static char_data* OldLoadChar(const char* file, const char* name) 
{
    FILE*	fp;
    bool	good = true;
    char_data*	ch = NULL;

    if(!(fp = fopen(file, "r")))
        return NULL;

    setvbuf(fp, 0, _IOFBF, 8192);

    ch = new char_data;

    if(ch->skills.empty())
        SpaceForSkills(ch);

    good = 0 == read_player(ch, fp);

    fclose(fp);

    if(!good)
    {
        print_log("%s: Error reading char %s", strerror(errno), name);
	delete ch;
	return NULL;
    }

    return ch;
}

static char_data* NewLoadChar(const char* file, const char* name)
{
    XMLFile		parser;

    DOMDocument*	doc = parser.parse(file, "player");
    if(NULL == doc)
    {
	print_log("%s: %s", file, parser.GetError().c_str());
	return NULL;
    }

    DOMElement*		elt = doc->getDocumentElement();
	
    char_data*		ch = new char_data(elt);

    return ch;
}

char_data* LoadChar(const char* name)
{
    char	file[256];
    char*	ln = lower(name);
    char_data*	ch = NULL;

    snprintf(file, sizeof(file), "players.d/%c/%s.xml", *ln, ln);
    if(0 == access(file, R_OK))
	ch = NewLoadChar(file, name);
    else
    {
	snprintf(file, sizeof(file), "players.d/%c/%s", *ln, ln);
	if(0 == access(file, R_OK))
	    ch = OldLoadChar(file, name);
    }

    if(ch && !IS_NPC(ch))
        add_char_to_hero_list(ch);

    return ch;
}

void add_obj_cost(char_data *ch, char_data *re,
                  obj_data *obj, obj_cost *cost,
                  int rent_reg, int rent_lim);


void add_obj_cost(char_data *ch, char_data *re,
                  GDLIST& list, obj_cost *cost,
                  int rent_reg, int rent_lim) {
    OBJ_IN_GDLIST(obj, list) {
        add_obj_cost(ch, re, obj, cost, rent_reg, rent_lim);
    } END;
}

void add_obj_cost(char_data *ch, char_data *re,
                  obj_data *obj, obj_cost *cost,
                  int rent_reg, int rent_lim) {
    int  temp;

    /* Add cost for an item and it's contents, and next->contents */

    if (obj) {
        if(obj->cost_per_day < 0) {
            if (re) {
                act("$n tells you 'I refuse storing $p'",
                    false,re,obj,ch,TO_VICT);
            }
        } else {
            // make money expensive to rent since they shouldn't be
            // able to create it anyway
            if(obj->type_flag == ITEM_MONEY) {
                obj->cost_per_day = obj->value[0];
                obj->extra_flags |= ITEM_RARE;
            }

            temp = obj->cost_per_day;
            if(IS_SET(obj->extra_flags, ITEM_RARE)) {
                temp = temp * rent_lim / 100;
                cost->lims++;
            } else
                temp = temp * rent_reg / 100;
            cost->total_cost += temp;
            if (re && temp > 0) {
                print_ch(ch, "%30s : %6d coins/day%s\n\r",
                         OBJ_SHORT(obj).c_str(), temp,
                         IS_SET(obj->extra_flags, ITEM_RARE) ?
                         "    (limited item)" : "");
            }
            cost->no_carried++;
            add_obj_cost(ch, re, obj->contains, cost, rent_reg, rent_lim);
        }
    }
}

void OfferChar(char_data* recep, char_data* ch,
              obj_cost* cost, int room, rent_info_t* ri) {
    char buf[256];
    int i;
    obj_data* item;

    cost->total_cost = 0;
    cost->no_carried = 0;
    cost->lims = 0;

    if(!ri) {
        switch(room) {
        case AUTO_RENT:
            ri = &auto_rent_info;
            break;
        case CRASH_RENT:
            ri = &crash_rent_info;
            break;
        default:
            ri = &default_rent_info;
            break;
        }
    }

    for(i = 1 ; i < MAX_WEAR ; ++i) {
        if((item=FindObject(ch->equipment[i])))
            add_obj_cost(ch, recep, item, cost,
                         ri->normal, ri->limited);
    }

    if(!ch->carrying.empty())
        add_obj_cost(ch, recep, ch->carrying, cost, ri->normal, ri->limited);

    if(recep) {
        snprintf(buf, sizeof(buf),
                 "$n tells you 'Rent is now at %d%% for regular items, %d%% for limited items!'", ri->normal, ri->limited);
        act(buf, false, recep, 0, ch, TO_VICT);
        snprintf(buf, sizeof(buf),
                 "$n tells you 'It will cost you %d coins per day'\n\r"
                 "$n tells you 'or %d to checkin for long-term storage'",
                 cost->total_cost, cost->total_cost * LONG_TERM_MULT);
        act(buf,false,recep,0,ch,TO_VICT);

        if(ri->limited > 0)
            send_to_char("", ch);
    }

    ch->rent_cost = cost->total_cost;

}

/*
  house routine for saved items.
  */
class player_house : public special_procedure<room_data> {
protected:
    sstring_t	mOwner;
    bool	mNoRent;
    int		mNormal;
    int		mLimited;
    long	mRentLimit;
    int		mLimitedLimit;
    int		mLimit;

    static base_special_procedure::option_list	mOptions[];

public:
    player_house(room_data* rp, const char*& options)
            : special_procedure<room_data>(rp) {
        mOwner = "";

        if(!parse_options(options, mOptions)) {
            usage(rp);
            return;
        }

        if(*options)
            mOwner = options;
        else {
            char	arg[80];

            one_argument(rp->name, arg);
            mOwner = arg;
        }
    }

    virtual ~player_house(void) {}

    virtual bool Command(room_data *targ,
                         char_data *ch,
                         int cmd,
                         void const *arg,
                         SpecialProc *sp) {
        obj_cost cost;

        // if (cmd != rent) ignore
        if(cmd != 92)
            return false;

        // at least make 'em return first
        if(IS_NPC(ch)) {
            send_to_char("Mobs can't rent!\n\r", ch);
            return false;
        }

        // verify the owner
        if(mOwner != GET_IDENT(ch)) {
            send_to_char("Sorry, you'll have to find your own house.\n\r",ch);
            return false;
        }

        // can't rent while you're tagged
        if(IS_SET(ch->mob_act, ACT_IT)) {
            send_to_char("You can not rent now!  Tag someone first!!\n\r", ch);
            return true;
        }

        // figure out how much it'll be
        rent_info_t	mRate = { mNormal, mLimited };
        OfferChar(NULL, ch, &cost, targ->number, &mRate);

        if (cost.no_carried > mLimit) {
            print_ch(ch, "You can only store %d items but have %d items.",
                     mLimit, cost.no_carried);
            return true;
        }

        if(mNoRent) {
            if (cost.lims > mLimitedLimit) {
                send_to_char("I'm sorry, but you have more than 22 \n\r"
                             "limited items.  Due to hoarding problems\n\r"
                             "I have been forced to restrict the houses\n\r",
                             ch);
                return true;
            }

            if (cost.total_cost > mRentLimit) {
                send_to_char("Only 1 million coins rent is free\n\r", ch);
                cost.total_cost -= 1000000;
                print_ch(ch, "It will cost you %d coins per day\n\r",
                         cost.total_cost);
            } else
                cost.total_cost = 0;
        } else {
            print_ch(ch, "It will cost you %d coins per day\n\r",
                     cost.total_cost);
        }

        ch->rent_cost = cost.total_cost;

        if(!IS_GOD(ch))
            ch->hometown = ch->in_room;

        if(SaveChar(NULL, ch, ch->in_room, false))
            return true;

        connected--;

        drop_unrented(ch);

        print_see_log(ch,
                      "rent: %s: house: offer: %ld  gold: %ld  room: %ld",
                      GET_REAL_NAME(ch).c_str(), ch->rent_cost,
                      GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
                      ch->in_room);

        extract_char(ch);

        return true;
    }

protected:
    void usage(room_data* rp) const {
        print_log(
            "room %ld: usage: house [-norent] [-normal=<rate>] [-limited=<rate>] <owner>",
            rp->number);
    }
};

base_special_procedure::option_list	player_house::mOptions[] =
{
    BSP_BOOL("-norent", player_house::mNoRent, 0),
    BSP_INT("-normal", player_house::mNormal, DEFAULT_RENT_NORMAL),
    BSP_INT("-limited", player_house::mLimited, DEFAULT_RENT_LIMITED),
    BSP_INT("-rentcap", player_house::mRentLimit, 1000000),
    BSP_INT("-limitcap", player_house::mLimitedLimit, 22),
    BSP_INT("-limit", player_house::mLimit, MAX_OBJ_SAVE),
    { NULL }
};

bool House(room_data *targ, char_data *ch,
          OccurType type, int cmd, void const *arg, SpecialProc *sp) {
    return special_glue(targ, ch, type, cmd, arg, sp, (player_house*) 0);
}

/*
  receptionist object
  */
class receptionist_purge_timer : public event_t {
public:
    receptionist_purge_timer(char_data* recept)
            : event_t("receptionist purge: %s", GET_NAME(recept).c_str()) {
        mRecept = recept->Ident();
    }

    virtual void process(int pulse_in) {
        char_data*	ch = FindChar(mRecept);
        if(!ch) {
            delete this;
            return;
        }

        room_data*	rp = real_roomp(ch->in_room);
        if(!rp) {
            delete this;
            return;
        }

        {
            CHAR_IN_GDLIST(mob, rp->people) {
                if(mob != ch && !IS_PC(mob) && !MobHasProc(mob, bounty_hunter)) {
                    act("You shoo $N from the inn.",
                        true, ch, NULL, mob, TO_CHAR);
                    act("$n shoos you from the inn.",
                        true, ch, NULL, mob, TO_VICT);
                    act("$n shoos $N from the inn.",
                        true, ch, NULL, mob, TO_ROOM);

                    extract_char(mob);
                }
	    } END;
        }

        if(rp->contents.size() != 0) {
            act("$n you clean up the inn.",
                true, ch, NULL, NULL, TO_CHAR);
            act("$n busily cleans up the inn.",
                true, ch, NULL, NULL, TO_ROOM);

            OBJ_IN_GDLIST(obj, rp->contents) {
		extract_obj(obj);
            } END;
        }
        delete this;
    }

private:
    GAMEDATA	mRecept;
};

class receptionist_object : public special_procedure<char_data> {
protected:
    int		mNormal;
    int		mLimited;
    int		mLimit;
    int		mHome;
    sstring_t	mGuildName;
    int		mGuild;
    bool	mBuilder;

    static base_special_procedure::option_list	mOptions[];

public:
    receptionist_object(char_data* rp, const char*& options);
    ~receptionist_object(void) {
        kill_options(mOptions);
    }

    virtual bool Enter(char_data* targ, char_data* ch,
                       int cmd, const void* arg,
                       SpecialProc* sp) {
        if(!ch) {
            if(!mHome)
                mHome = targ->in_room;
        } else if(!IS_PC(ch))
            (new receptionist_purge_timer(targ))->queue(next_pulse(1), true);

        return false;
    }

    virtual bool Dropped(char_data* targ, char_data* ch,
                         int cmd, const void* arg,
                         SpecialProc* sp) {
        (new receptionist_purge_timer(targ))->queue(next_pulse(1), true);

        return false;
    }

    virtual bool Command(char_data *targ,
                         char_data *ch,
                         int cmd,
                         void const *arg,
                         SpecialProc *sp) {
        obj_cost cost;
        int everything;

        // if not in right room punt
        if(mHome != targ->in_room)
            return false;

        // if (cmd != rent) ignore
        if(cmd != 92 && cmd != 177 && cmd != 93 && cmd != 255)
            return false;

        if (!AWAKE(targ) && cmd != 255) {
            act("$e isn't able to talk to you...",
                false, targ, 0, ch, TO_VICT);
            return true;
        }

        if (!CAN_SEE(targ, ch) && !IS_GOD(ch) && cmd != 255) {
            act("$n says, 'I don't deal with people I can't see!'",
                false, targ, 0, 0, TO_ROOM);
            return true;
        }

        if(IS_NPC(ch) && cmd != 255) {
            act("$n says, 'I don't deal with monsters!'",
                false, targ, 0, 0, TO_ROOM);
            return true;
        }

        if(mBuilder && !IS_SET(ch->flags, PLR_BUILDER) && cmd != 255) {
            act("$n says, 'You don't seem to be on the guest list!'",
                false, targ, 0, 0, TO_ROOM);
            return true;
        }

        if(mGuild >= 0 && ch->guild != mGuild && cmd != 255) {
            act("$n says, 'I can't seem to find your membership!'",
                false, targ, 0, 0, TO_ROOM);
            return true;
        }

        if(IS_SET(ch->mob_act, ACT_SWINDLER) && cmd != 255) {
            do_say(targ, "I don't deal with swindling thieves.", 0);
            return true;
        }

        switch(cmd) {
        case 255:
            act("$n says, 'I'll have none of that here!'",
                false, targ, 0, 0, TO_ROOM);
            break;
        case 92:
            // can't rent while you're tagged
            if(IS_SET(ch->mob_act, ACT_IT)) {
                send_to_char("You can not rent now!  Tag someone first!!\n\r",
                             ch);
                return true;
            }

            // figure out how much it'll be
            {
                rent_info_t	mRate = { mNormal, mLimited };
                OfferChar(targ, ch, &cost, ch->in_room, &mRate);
            }

            everything = GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0);

            if (cost.total_cost > everything) {
                if (!IS_GOD(ch)) {
                    act("$n tells you 'Which I can see you can't afford'",
                        false,targ,0,ch,TO_VICT);
                    return true;
                } else {
                    act("$n tells you 'Well, since you're a God, I guess it's okay'",
                        false,targ,0,ch,TO_VICT);
                    cost.total_cost = 0;
                }
            }

            if (cost.no_carried > mLimit) {
                char buf[256];
                snprintf(buf, sizeof(buf),
                         "$n tells you 'Sorry, but I can't store more than %d items.  You have %d items.",
                         mLimit, cost.no_carried);
                act(buf,false,targ,0,ch,TO_VICT);
                return true;
            }

            act("$n stores your stuff in the safe, and helps you into your chamber.",
                false, targ, 0, ch, TO_VICT);
            act("$n helps $N into $S private chamber.",false, targ,0,ch,TO_NOTVICT);

            if(!IS_GOD(ch))
                ch->hometown = ch->in_room;

            if(SaveChar(targ, ch, ch->in_room, false))
                return true;

            connected--;

            drop_unrented(ch);

            print_see_log(ch,
                          "rent: %s: receptionist: offer: %ld  gold: %ld  room: %ld",
                          GET_REAL_NAME(ch).c_str(), ch->rent_cost,
                          GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
                          ch->in_room);

            extract_char(ch);
            break;

        case 177:
            if(IS_SET(ch->mob_act, ACT_IT)) {
                send_to_char("You can not check in now!  Tag someone first!\n\r",
                             ch);
                return true;
            }

            {
                rent_info_t	mRate = { mNormal, mLimited };
                OfferChar(targ, ch, &cost, ch->in_room, &mRate);
            }

            cost.total_cost *= LONG_TERM_MULT;

            if (cost.no_carried > mLimit) {
                char buf[256];
                snprintf(buf, sizeof(buf),
                         "$n tells you 'Sorry, but I can't store more than %d items.  You have %d items.",
                         mLimit, cost.no_carried);
                act(buf,false,targ,0,ch,TO_VICT);
                return true;
            }

            if(GET_GOLD(ch) < cost.total_cost) {
                act("$n tells you 'You can't afford long-term rent now.'",
                    false, targ, 0, ch, TO_VICT);
                return true;
            }
            GET_GOLD(ch) -= cost.total_cost;

            ch->rent_cost = 0;

            act("$n tells you 'You will be put into long-term rent now.'",
                false, targ, 0, ch, TO_VICT);
            act("$n stores your stuff in the safe, and helps you into your chamber.",
                false, targ, 0, ch, TO_VICT);
            act("$n helps $N into $S private chamber.",
                false, targ,0,ch,TO_NOTVICT);

            if(!IS_SET(ch->delete_flag, HOUSED))
                SET_BIT(ch->delete_flag, HOUSED);

            if(!IS_GOD(ch))
                ch->hometown = ch->in_room;

            if(SaveChar(targ, ch, ch->in_room, false))
                return true;

            connected--;

            drop_unrented(ch);

            print_see_log(ch,
                          "rent: %s: checkout: offer: %ld  gold: %ld  room: %ld",
                          GET_REAL_NAME(ch).c_str(), ch->rent_cost,
                          GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
                          ch->in_room);

            extract_char(ch);
            break;

        case 93: {
                rent_info_t	mRate = { mNormal, mLimited };
                OfferChar(targ, ch, &cost, ch->in_room, &mRate);
            }
            act("$N gives $n an offer.", false, ch, 0, targ, TO_ROOM);
            break;
        }

        return true;
    }

protected:
    void usage(char_data* rp) {
        print_log(
            "room %d: usage: receptionist [-normal=<rate>] [-limited=<rate>] [-home=<home>]",
            MobVnum(rp));
    }
};

base_special_procedure::option_list	receptionist_object::mOptions[] =
{
    BSP_INT("-normal", receptionist_object::mNormal, DEFAULT_RENT_NORMAL),
    BSP_INT("-limited", receptionist_object::mLimited, DEFAULT_RENT_LIMITED),
    BSP_INT("-limit", receptionist_object::mLimit, MAX_OBJ_SAVE),
    BSP_INT("-home", receptionist_object::mHome, 0),
    BSP_SSTR("-guild", receptionist_object::mGuildName, 0),
    BSP_BOOL("-builder", receptionist_object::mBuilder, false),
    { NULL }
};

receptionist_object::receptionist_object(char_data* rp, const char*& options)
        : special_procedure<char_data>(rp) {
    if(!parse_options(options, mOptions)) {
        usage(rp);
        return;
    }

    if(mGuildName) {
        CGuild* guild = CGuild::FindGuild((const char*) mGuildName);

        if(!guild)
            print_log("receptionist: unknown guild: %s", (const char*) mGuildName);
        else
            mGuild = guild->Number();
    } else
        mGuild = -1;
}

bool receptionist(char_data *targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    return special_glue(targ, ch, type, cmd, arg, sp,
                        (receptionist_object*) 0);
}

void drop_unrented(char_data* ch) {
    int i;
    obj_data* item;
    drop_unrented_obj(ch, ch->carrying);

    for(i = 1 ; i < MAX_WEAR ; ++i) {
        if((item=FindObject(ch->equipment[i])))
            drop_unrented_obj(ch, item);
    }
}

static void drop_unrented_obj(char_data* ch, GDLIST& list) {
    OBJ_IN_GDLIST(obj, list) {
        drop_unrented_obj(ch, obj);
    } END;
}

static void drop_unrented_obj(char_data* ch, obj_data* obj) {

    if(obj->cost_per_day < 0) {
        char_data* carrier;
        if(obj->in_obj)
            obj_from_obj(obj);
        else if(obj->carried_by)
            obj_from_char(obj);
        else if((carrier=FindChar(obj->equipped_by)))
            unequip_char(carrier, obj->eq_pos);
        obj_to_room(obj, ch->in_room);
    } else
        drop_unrented_obj(ch, obj->contains);
}

bool ChargeRent(char_data* ch) {
    dword		total_rent;
    char		buf[256];
    int			gold;

    if(IS_SET(ch->delete_flag, HOUSED)) 
    {
        total_rent = 0;
        strncpy(buf, "Char reconnected from check-in",sizeof(buf));
    }
    else if(ch->in_room == CRASH_RENT) 
    {
        total_rent = 0;
        strncpy(buf, "Char reconnecting after crash-rent", sizeof(buf));
    }
    else
    {
        long time_off = time(0) - ch->logon;
        double hours_off = ((double) time_off) / (60. * 60.);
        double days_off = hours_off / 24.;
        total_rent = (long) ((double) ch->rent_cost * days_off);
        snprintf(buf, sizeof(buf),  "%sRent %ld for %.1f hours",
                 ch->in_room == AUTO_RENT ? "Auto-" : "",
                 total_rent, hours_off);
    }

    slog(buf);
    WriteToImmort(buf, ch->invis_level);
    strncat(buf, "\n\r",sizeof(buf));
    send_to_char(buf, ch);

    gold = GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0);

    if((GET_GOLD(ch) + GET_BANK(ch)) > 10000000) 
    {
        snprintf(buf, sizeof(buf),  "Char has more than 10 mil coins (%ld)",
                 GET_GOLD(ch) + GET_BANK(ch));
        slog(buf);
        WriteToImmort(buf, ch->invis_level);
    }

    if(total_rent > gold) 
    {
        send_to_char("\007\007You dead beat!  You stiffed me on my rent!\n\r",
		     ch);
        slog("Char ran out of money in rent");
        WriteToImmort("Char ran out of money in rent", ch->invis_level);

        GET_GOLD(ch) = 0;
        if(PLUNDER_BANK)
            GET_BANK(ch) = 0;

	for(int i = 1 ; i < MAX_WEAR ; ++i)
	{
	    obj_data*	obj = unequip_char(ch, i);
	    if(NULL != obj)
		extract_obj(obj);
	}

	while (!ch->carrying.empty())
	{
	    obj_data* item = FindObject(ch->carrying.back());

	    if(NULL != item)
		extract_obj(item);
	    else 
		ch->carrying.pop_back();
	}

        return true;
    }

    GET_GOLD(ch) -= total_rent;

    if(PLUNDER_BANK && GET_GOLD(ch) < 0)
    {
	GET_BANK(ch) += GET_GOLD(ch);
	GET_GOLD(ch) = 0;

	send_to_char("Your rent has been charged to your bank account\n\r",
                     ch);
    }

    return false;
}
