/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/12/27 15:49:13 $
*  $Revision: 1.68.2.1.2.2 $
*/

#include "config.h"

#include <cstdio>
#if USE_unistd
#include <unistd.h>
#endif
#if USE_stdlib
#include <cstdlib>
#endif
#include <cctype>
#if USE_errno
#include <cerrno>
#endif

#include "structs.h"
#include "db.h"
#include "recept.h"
#include "utility.h"
#include "comm.h"
#include "spec.h"
#include "race.h"
#include "util_str.h"
#include "magicutils.h"
#include "multiclass.h"
#include "handler.h"
#include "act.h"
#include "interp.h"
#include "hero.h"
#include "util_mem.h"
#include "utils.h"
#include "periodic.h"
#include "CGuild.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef HPUX
    time_t time(time_t*);
#endif
    char* crypt(const char*, const char*);
    
#ifdef __cplusplus
}
#endif

/*
 * auto and default rent rates
 */
#define DEFAULT_RENT_NORMAL	0
#define DEFAULT_RENT_LIMITED	35

rent_info_t auto_rent_info =	{ 100, 100 };	// way high auto-rent rent
rent_info_t crash_rent_info =	{ 0, 0 };	// no rent for crash saves

rent_info_t default_rent_info = { DEFAULT_RENT_NORMAL, DEFAULT_RENT_LIMITED };


int char_data::SaveChar(char_data* recep,
	     int in_room_l, int get_offer) {
    int status = 0;
    char_data*	rch;
    obj_data* was_equip[MAX_WEAR];
    int	i;
    char file[256], new_file[256], bak_file[256];
    char *name_l;
    FILE* fp;
    int hit_l, mana_l, move_l, old_room_l;
    
    if(!IS_PC(this))
	return 1;
    
    rch = real_character(this);
    hit_l = GET_HIT(this);
    mana_l = GET_MANA(this);
    move_l = GET_MOVE(this);
    old_room_l = in_room;
    
    if(get_offer)
    {
	obj_cost cost;
	
	OfferChar(recep, &cost, in_room, FALSE);
    }
    
    if(rch != this)
    {
	for(i = 1 ; i < MAX_WEAR ; ++i)
	    was_equip[i] = FindObject(equipment[i]);
	
	SwitchStuff(rch);
	
	rch->desc = desc;
    }
    
    name_l = lower(GET_IDENT(rch));
    snprintf(file, sizeof(file), "players.d/%c/%s", *name_l, name_l);
    snprintf(new_file, sizeof(new_file), "players.d/%c/%s.tmp", *name_l, name_l);
    snprintf(bak_file, sizeof(bak_file), "players.d/%c/%s.bak", *name_l, name_l);
    
    errno = 0;
    
    if(!(fp = fopen(new_file, "w")))
    {
	print_log("%s: Can't create %s", strerror(errno), new_file);
	status = -1;
	goto cleanup;
    }
    
    setvbuf(fp, 0, _IOFBF, 8192);
	
    in_room = in_room_l;
    
    if(rch->write_player(fp) || (fflush(fp), ferror(fp)))
    {
	print_log("%s: Error saving %s", strerror(errno), GET_NAME(this));
	status = -1;
    }
    
    fclose(fp);
    
 cleanup:

    in_room = old_room_l;
    
    if(rch != this)
    {
	rch->SwitchStuff(this);
	rch->desc = 0;
	
	for(i = 1 ; i < MAX_WEAR ; ++i)
	{
	    if(was_equip[i])
	    {
		obj_from_char(was_equip[i]);
		raw_equip(was_equip[i], i);
	    }
	}
    }
    
    GET_HIT(this) = hit_l;
    GET_MOVE(this) = move_l;
    GET_MANA(this) = mana_l;
    
    if(status)
	return status;
    
    if(!access(bak_file, F_OK) && unlink(bak_file))
    {
	print_log("%s: Can't unlink %s", strerror(errno), bak_file);
	return -1;
    }
    
    if(!access(file, F_OK) && rename(file, bak_file))
    {
	print_log("%s: Can't rename(%s,%s)", strerror(errno), file, bak_file);
	return -1;
    }
    
    if(rename(new_file, file))
    {
	print_log("%s: Can't rename(%s, %s)", strerror(errno), new_file, file);
	return -1;
    }

    if(!access(bak_file, F_OK) && unlink(bak_file))
    {
      print_log("%s: Can't unlink(%s) after save", strerror(errno), bak_file);
    }
    
    return 0;
}

char_data* char_data::LoadChar(const char* name_l, int parts)
{
    FILE*	fp;
    char	file[256];
    char*	ln;
    
    ln = lower(name_l);
    snprintf(file, sizeof(file), "players.d/%c/%s", *ln, ln);
    
    if(!(fp = fopen(file, "r")))
	return NULL;
    
    setvbuf(fp, 0, _IOFBF, 8192);
	
    if(!skills)
	SpaceForSkills();
    
    if(read_player(fp, parts))
    {
	print_log("%s: Error reading char %s", strerror(errno), name_l);
	delete this;
        fclose(fp);
        return NULL;
    }
    
    fclose(fp);

    if(!IS_NPC(this))
	add_char_to_hero_list();

    return this;
}

void add_obj_cost(char_data *ch, char_data *re,
                  obj_data *obj, obj_cost *cost,
		  int rent_reg, int rent_lim);

void add_obj_cost(char_data *ch, char_data *re,
                  OBJLIST& list, obj_cost *cost,
		  int rent_reg, int rent_lim)
{
    OBJ_IN_OBJLIST(obj, list)
	add_obj_cost(ch, re, obj, cost, rent_reg, rent_lim);
    END;
}

void add_obj_cost(char_data *ch, char_data *re,
                  obj_data *obj, obj_cost *cost,
		  int rent_reg, int rent_lim)
{
    int  temp;
    
    /* Add cost for an item and it's contents, and next->contents */
    
    if (obj)
    {
	if(obj->cost_per_day < 0)
	{
	    if (re)
	    {
		act("$n tells you 'I refuse storing $p'",
		    FALSE,re,obj,ch,TO_VICT);
	    }
	}	    
	else
	{
	    // make money expensive to rent since they shouldn't be
	    // able to create it anyway
	    if(obj->type_flag == ITEM_MONEY)
	    {
		obj->cost_per_day = obj->value[0];
		obj->extra_flags |= ITEM_RARE;
	    }

	    temp = obj->cost_per_day;
	    if(IS_SET(obj->extra_flags, ITEM_RARE))
	    {
		temp = temp * rent_lim / 100;
		cost->lims++;
	    }
	    else
		temp = temp * rent_reg / 100;
	    cost->total_cost += temp;
	    if (re && temp > 0)
	    {
		print_ch(ch, "%30s : %6d coins/day%s\n\r",
			 OBJ_SHORT(obj), temp,
			 IS_SET(obj->extra_flags, ITEM_RARE) ?
			 "    (limited item)" : "");
	    }
	    cost->no_carried++;
	    add_obj_cost(ch, re, obj->contains, cost, rent_reg, rent_lim);
	}
    }
}

int char_data::OfferChar(char_data* recep,
	      obj_cost* cost, int room, int noisy,
	      rent_info_t* ri) {
    char buf[256];
    int i;
    obj_data* item;
  
    cost->total_cost = 0;
    cost->no_carried = 0;
    cost->lims = 0;

    if(!ri)
    {
	switch(room)
	{
	case AUTO_RENT:		ri = &auto_rent_info;		break;
	case CRASH_RENT:	ri = &crash_rent_info;		break;
	default:		ri = &default_rent_info;	break;
	}
    }

    for(i = 1 ; i < MAX_WEAR ; ++i)
    {
	if((item=FindObject(equipment[i])))
	    add_obj_cost(this, recep, item, cost, 
			 ri->normal, ri->limited);
    }
    
    if(!carrying.empty())
	add_obj_cost(this, recep, carrying, cost, ri->normal, ri->limited);
    
    if(recep)
    {
	snprintf(buf, sizeof(buf),
		 "$n tells you 'Rent is now at %d%% for regular items, %d%% for limited items!'", ri->normal, ri->limited);
	act(buf, FALSE, recep, 0, this, TO_VICT);
	snprintf(buf, sizeof(buf), 
		"$n tells you 'It will cost you %d coins per day'\n\r"
		"$n tells you 'or %d to checkin for long-term storage'",
		cost->total_cost, cost->total_cost * LONG_TERM_MULT);
	act(buf,FALSE,recep,0,this,TO_VICT);

	if(ri->limited > 0)
	    send_to_char("");
    }
    
    rent_cost = cost->total_cost;
    
    return 0;
}

/*
  house routine for saved items.
  */
class player_house : public special_procedure<room_data>
{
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
	: special_procedure<room_data>(rp)
    {
	mOwner = NULL;

	if(!parse_options(options, mOptions))
	{
	    usage(rp);
	    return;
	}

	if(*options)
	    mOwner = options;
	else
	{
	    char	arg[80];
	    
	    one_argument(rp->name, arg);
	    mOwner = arg;
	}
    }

    virtual ~player_house(void)
    {
    }

    virtual bool Command(room_data *targ, 
			 char_data *ch,
			 int cmd,
			 void const *arg,
			 SpecialProc *sp)
    {
	obj_cost cost;

	// if (cmd != rent) ignore
	if(cmd != 92)
	    return(FALSE);
    
	// at least make 'em return first
	if(IS_NPC(ch))
	{
	    ch->send_to_char("Mobs can't rent!\n\r");
	    return(FALSE);
	}

	// verify the owner
	if(mOwner != ch->name)
	{
	    ch->send_to_char("Sorry, you'll have to find your own house.\n\r");
	    return(FALSE);
	}

	// can't rent while you're tagged
	if(IS_SET(ch->mob_act, ACT_IT))
	{
	    ch->send_to_char("You can not rent now!  Tag someone first!!\n\r");
	    return TRUE;
	}

	// figure out how much it'll be
	rent_info_t	mRate = { mNormal, mLimited };
	ch->OfferChar(NULL, &cost, targ->number, 0, &mRate);
    
	if (cost.no_carried > mLimit)
	{
	    print_ch(ch, "You can only store %d items but have %d items.",
		    mLimit, cost.no_carried);
	    return TRUE;
	}
    
	if(mNoRent)
	{
	    if (cost.lims > mLimitedLimit)
	    {
		ch->send_to_char("I'm sorry, but you have more than 22 \n\r"
			     "limited items.  Due to hoarding problems\n\r"
			     "I have been forced to restrict the houses\n\r");
		return TRUE;
	    }

	    if (cost.total_cost > mRentLimit)
	    {
		ch->send_to_char("Only 1 million coins rent is free\n\r");
		cost.total_cost -= 1000000;
		print_ch(ch, "It will cost you %d coins per day\n\r",
			 cost.total_cost);
	    }
	    else
		cost.total_cost = 0;
	}
	else
	{
	    print_ch(ch, "It will cost you %d coins per day\n\r",
		     cost.total_cost);
	}

	ch->rent_cost = cost.total_cost;
    
	if(!IS_GOD(ch))
	    ch->hometown = ch->in_room;
    
	if(ch->SaveChar(NULL, ch->in_room, FALSE))
	    return TRUE;

	connected--;

	ch->drop_unrented();
    
	print_see_log(ch,
		      "rent: %s: house: offer: %d  gold: %ld  room: %d",
		      GET_REAL_NAME(ch), ch->rent_cost,
		      GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
		      ch->in_room);

	ch->extract_char();
    
	return TRUE;
    }

protected:
    void usage(room_data* rp) const {
	print_log(
	    "room %d: usage: house [-norent] [-normal=<rate>] [-limited=<rate>] <owner>",
	    rp->number);
    }
};

base_special_procedure::option_list	player_house::mOptions[] = {
    BSP_OPTION("-norent", opt_bool, player_house::mNoRent, 0),
    BSP_OPTION("-normal", opt_int, player_house::mNormal, DEFAULT_RENT_NORMAL),
    BSP_OPTION("-limited", opt_int,
	       player_house::mLimited, DEFAULT_RENT_LIMITED),
    BSP_OPTION("-rentcap", opt_int, player_house::mRentLimit, 1000000),
    BSP_OPTION("-limitcap", opt_int, player_house::mLimitedLimit, 22),
    BSP_OPTION("-limit", opt_int, player_house::mLimit, MAX_OBJ_SAVE),
    { NULL }
};

int House(room_data *targ, char_data *ch,
	  OccurType type, int cmd, void const *arg, SpecialProc *sp) 
{
    return special_glue(targ, ch, type, cmd, arg, sp, (player_house*) 0);
}

/*
  receptionist object
  */
class receptionist_purge_timer : public event_t
{
public:
    receptionist_purge_timer(char_data* recept)
	: event_t("receptionist purge: %s", GET_NAME(recept)) {
	mRecept = recept->Ident();
    }

    virtual void process(int pulse) {
	char_data*	ch = FindChar(mRecept);
	if(!ch)		return;

	room_data*	rp = real_roomp(ch->in_room);
	if(!rp)		return;

	{
	    CHAR_IN_CHARLIST(mob, rp->people) {
		if(mob != ch && !IS_PC(mob) && !mob->MobHasProc(bounty_hunter))
		{
		    act("You shoo $N from the inn.", 
			TRUE, ch, NULL, mob, TO_CHAR);
		    act("$n shoos you from the inn.",
			TRUE, ch, NULL, mob, TO_VICT);
		    act("$n shoos $N from the inn.",
			TRUE, ch, NULL, mob, TO_ROOM);

		    mob->extract_char();
		}
	    } END;
	}

	if(rp->contents.size() != 0)
	{
	    act("$n you clean up the inn.",
		TRUE, ch, NULL, NULL, TO_CHAR);
	    act("$n busily cleans up the inn.",
		TRUE, ch, NULL, NULL, TO_ROOM);
	    
	    OBJ_IN_OBJLIST(obj, rp->contents) 
		extract_obj(obj);
	    END;
	}
    }

private:
    CHARACTER	mRecept;
};

class receptionist_object : public special_procedure<char_data>
{
protected:
    int		mNormal;
    int		mLimited;
    int		mLimit;
    int		mHome;
    char*	mGuildName;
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
		       SpecialProc* sp)
    {
	if(!ch)
	{
	    if(!mHome)
		mHome = targ->in_room;
	}
	else if(!IS_PC(ch))
	    (new receptionist_purge_timer(targ))->queue(next_pulse(1), TRUE);

	return false;
    }

    virtual bool Dropped(char_data* targ, char_data* ch,
			 int cmd, const void* arg,
			 SpecialProc* sp) {
	(new receptionist_purge_timer(targ))->queue(next_pulse(1), TRUE);

	return false;
    }

    virtual bool Command(char_data *targ, 
			    char_data *ch,
			    int cmd,
			    void const *arg,
			    SpecialProc *sp)
    {
	obj_cost cost;
	int everything;

	// if not in right room punt
	if(mHome != targ->in_room)
	    return FALSE;
    
	// if (cmd != rent) ignore
	if(cmd != 92 && cmd != 177 && cmd != 93 && cmd != 255)
	    return FALSE;

	if (!AWAKE(targ) && cmd != 255)
	{
	    act("$e isn't able to talk to you...",
		FALSE, targ, 0, ch, TO_VICT);
	    return(TRUE);
	}
  
	if (!CAN_SEE(targ, ch) && !IS_GOD(ch) && cmd != 255)
	{
	    act("$n says, 'I don't deal with people I can't see!'",
		FALSE, targ, 0, 0, TO_ROOM);
	    return(TRUE);
	}

	if(IS_NPC(ch) && cmd != 255)
	{
	    act("$n says, 'I don't deal with monsters!'",
		FALSE, targ, 0, 0, TO_ROOM);
	    return TRUE;
	}

        if(mBuilder && !IS_SET(ch->flags, PLR_BUILDER) && cmd != 255)
        {
            act("$n says, 'You don't seem to be on the guest list!'",
                FALSE, targ, 0, 0, TO_ROOM);
            return TRUE;
        }

	if(mGuild >= 0 && ch->guild != mGuild && cmd != 255)
	{
	    act("$n says, 'I can't seem to find your membership!'",
		FALSE, targ, 0, 0, TO_ROOM);
	    return TRUE;
	}

	if(IS_SET(ch->mob_act, ACT_SWINDLER) && cmd != 255)
	{
	    do_say(targ, "I don't deal with swindling thieves.", 0);
	    return TRUE;
	}

	switch(cmd)
	{
	case 255:
            act("$n says, 'I'll have none of that here!'",
                FALSE, targ, 0, 0, TO_ROOM);
	    break;
	case 92:
	    // can't rent while you're tagged
	    if(IS_SET(ch->mob_act, ACT_IT))
	    {
		ch->send_to_char("You can not rent now!  Tag someone first!!\n\r");
		return TRUE;
	    }

	    // figure out how much it'll be
	    {
	    rent_info_t	mRate = { mNormal, mLimited };
	    if(ch->OfferChar(targ, &cost, ch->in_room, TRUE, &mRate))
		return TRUE;
	    }

	    everything = GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0);

	    if (cost.total_cost > everything)
	    {
		if (!IS_GOD(ch))
		{
		    act("$n tells you 'Which I can see you can't afford'",
			FALSE,targ,0,ch,TO_VICT);
		    return 1;
		}
		else
		{
		    act("$n tells you 'Well, since you're a God, I guess it's okay'",
			FALSE,targ,0,ch,TO_VICT);
		    cost.total_cost = 0;
		}
	    }
    
	    if (cost.no_carried > mLimit)
	    {
		char buf[256];
		snprintf(buf, sizeof(buf), 
			"$n tells you 'Sorry, but I can't store more than %d items.  You have %d items.",
			mLimit, cost.no_carried);
		act(buf,FALSE,targ,0,ch,TO_VICT);
		return TRUE;
	    }
    
	    act("$n stores your stuff in the safe, and helps you into your chamber.",
		FALSE, targ, 0, ch, TO_VICT);
	    act("$n helps $N into $S private chamber.",FALSE, targ,0,ch,TO_NOTVICT);
      
	    if(!IS_GOD(ch))
		ch->hometown = ch->in_room;
		
	    if(ch->SaveChar(targ, ch->in_room, FALSE))
		return TRUE;

	    connected--;
	    
	    ch->drop_unrented();
    
	    print_see_log(ch,
			  "rent: %s: receptionist: offer: %d  gold: %ld  room: %d",
			  GET_REAL_NAME(ch), ch->rent_cost,
			  GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
			  ch->in_room);

	    ch->extract_char();
	    break;

	case 177:
	    if(IS_SET(ch->mob_act, ACT_IT))
	    {
		ch->send_to_char("You can not check in now!  Tag someone first!\n\r");
		return TRUE;
	    }

	    {
	    rent_info_t	mRate = { mNormal, mLimited };
	    if(ch->OfferChar(targ, &cost, ch->in_room, TRUE, &mRate))
		return TRUE;
	    }

	    cost.total_cost *= LONG_TERM_MULT;

	    if (cost.no_carried > mLimit)
	    {
		char buf[256];
		snprintf(buf, sizeof(buf), 
			"$n tells you 'Sorry, but I can't store more than %d items.  You have %d items.",
			mLimit, cost.no_carried);
		act(buf,FALSE,targ,0,ch,TO_VICT);
		return TRUE;
	    }
    
	    if(GET_GOLD(ch) < cost.total_cost)
	    {
		act("$n tells you 'You can't afford long-term rent now.'",
		    FALSE, targ, 0, ch, TO_VICT);
		return TRUE;
	    }
	    GET_GOLD(ch) -= cost.total_cost;

	    ch->rent_cost = 0;
      
	    act("$n tells you 'You will be put into long-term rent now.'",
		FALSE, targ, 0, ch, TO_VICT);
	    act("$n stores your stuff in the safe, and helps you into your chamber.",
		FALSE, targ, 0, ch, TO_VICT);
	    act("$n helps $N into $S private chamber.",
		FALSE, targ,0,ch,TO_NOTVICT);
      
	    if(!IS_SET(ch->delete_flag, HOUSED))
		SET_BIT(ch->delete_flag, HOUSED);

	    if(!IS_GOD(ch))
		ch->hometown = ch->in_room;
		
	    if(ch->SaveChar(targ, ch->in_room, FALSE))
		return TRUE;

	    connected--;

	    ch->drop_unrented();
    
	    print_see_log(ch,
			  "rent: %s: checkout: offer: %d  gold: %ld  room: %d",
			  GET_REAL_NAME(ch), ch->rent_cost,
			  GET_GOLD(ch) + (PLUNDER_BANK ? GET_BANK(ch) : 0),
			  ch->in_room);

	    ch->extract_char();
	    break;

	case 93:
	    {
	    rent_info_t	mRate = { mNormal, mLimited };
	    ch->OfferChar(targ, &cost, ch->in_room, TRUE, &mRate);
	    }
	    act("$N gives $n an offer.", FALSE, ch, 0, targ, TO_ROOM);
	    break;
	}

	return TRUE;
    }

protected:
    void usage(char_data* rp) {
	print_log(
"room %d: usage: receptionist [-normal=<rate>] [-limited=<rate>] [-home=<home>]",
	    rp->MobVnum());
    }
};

base_special_procedure::option_list	receptionist_object::mOptions[] = {
    BSP_OPTION("-normal", opt_int, 
	       receptionist_object::mNormal, DEFAULT_RENT_NORMAL),
    BSP_OPTION("-limited", opt_int,
	       receptionist_object::mLimited, DEFAULT_RENT_LIMITED),
    BSP_OPTION("-limit", opt_int, receptionist_object::mLimit, MAX_OBJ_SAVE),
    BSP_OPTION("-home", opt_int, receptionist_object::mHome, 0),
    BSP_OPTION("-guild", opt_str, receptionist_object::mGuildName, 0),
    BSP_OPTION("-builder", opt_bool, receptionist_object::mBuilder, false),
    { NULL }
};

receptionist_object::receptionist_object(char_data* rp, const char*& options)
: special_procedure<char_data>(rp)
{
    if(!parse_options(options, mOptions))
    {
	usage(rp);
	return;
    }

    if(mGuildName)
    {
	CGuild* guild = CGuild::FindGuild(mGuildName);

	if(!guild)
	    print_log("receptionist: unknown guild: %s", mGuildName);
	else
	    mGuild = guild->Number();
    }
    else
	mGuild = -1;
}

int receptionist(char_data *targ, char_data *ch,
		 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    return special_glue(targ, ch, type, cmd, arg, sp,
			(receptionist_object*) 0);
}

void char_data::drop_unrented() {
    int i;
    obj_data* item;
    drop_unrented_obj(carrying);

    for(i = 1 ; i < MAX_WEAR ; ++i)
    {
	if((item=FindObject(equipment[i])))
	    drop_unrented_obj(item);
    }
}

void char_data::drop_unrented_obj(OBJLIST& list)
{
    OBJ_IN_OBJLIST(obj, list)
	drop_unrented_obj(obj);
    END;
}

void char_data::drop_unrented_obj(obj_data* obj)
{

    if(obj->cost_per_day < 0)
    {
        char_data* carrier;
	if(obj->in_obj)
	    obj_from_obj(obj);
	else if(obj->carried_by)
	    obj_from_char(obj);
	else if((carrier=FindChar(obj->equipped_by)))
	    carrier->unequip_char(obj->eq_pos);
	obj_to_room(obj, in_room);
    }
    else
	drop_unrented_obj(obj->contains);
}    

int char_data::ChargeRent() {
    dword		total_rent;
    char		buf[256];
    int			gold;
    
    if(IS_SET(delete_flag, HOUSED))
    {
	total_rent = 0;
	strcpy(buf, "Char reconnected from check-in");
    }
    else if(in_room == CRASH_RENT)
    {
	total_rent = 0;
	strcpy(buf, "Char reconnecting after crash-rent");
    }
    else
    {
	long time_off = time(0) - logon;
	double hours_off = ((double) time_off) / (60. * 60.);
	double days_off = hours_off / 24.;
	total_rent = (long) ((double) rent_cost * days_off);
	snprintf(buf, sizeof(buf),  "%sRent %ld for %.1f hours",
		in_room == AUTO_RENT ? "Auto-" : "", 
		total_rent, hours_off);
    }
   
    slog(buf);
    WriteToImmort(buf, invis_level);
    strcat(buf, "\n\r");
    send_to_char(buf);

    gold = GET_GOLD(this) + (PLUNDER_BANK ? GET_BANK(this) : 0);

    if((GET_GOLD(this) + GET_BANK(this)) > 10000000)
    {
	snprintf(buf, sizeof(buf),  "Char has more than 10 mil coins (%ld)",
		GET_GOLD(this) + GET_BANK(this));
        slog(buf);
	WriteToImmort(buf, invis_level);
    }
    
    if(total_rent > gold)
    {
	send_to_char("\007\007You dead beat!  You stiffed me on my rent!\n\r");
	slog("Char ran out of money in rent");
	WriteToImmort("Char ran out of money in rent", invis_level);

	GET_GOLD(this) = 0;
	if(PLUNDER_BANK)
	    GET_BANK(this) = 0;
	return TRUE;
    }

    if(PLUNDER_BANK && total_rent > GET_GOLD(this))
    {
	GET_GOLD(this) += GET_BANK(this);
	GET_BANK(this) = 0;
	send_to_char("Your bank account has been emptied to pay your rent\n\r");
    }

    GET_GOLD(this) -= total_rent;

    return FALSE;
}
