/*
*
*  $Author: dwb $
*  $Date: 1998/11/18 04:27:58 $
*  $Revision: 1.22 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "interp.h"
#include "util_str.h"
#include "multiclass.h"
#include "utility.h"
#include "recept.h"
#include "utils.h"
#include "find.h"
#include "occur.h"
#include "vnum.h"
#include "util_mem.h"
#include "handler.h"
#include "constants.h"
#include "race.h"
#include "act.h"
#include "periodic.h"

#include <ctype.h>

#define	DEF_WOMB_COUNT	10

int START_LEVEL = 1;
int START_GOLD = 2500;

enum
{
    need_class = 1,
    need_race = 2,
    need_sex = 4,

    need_start = need_class | need_race | need_sex
    };

const char* womb_states[] = 
{
    "class",
    "race",
    "sex",
    "\n"
    };

struct womb_state
{
    CHARACTER	id;
    dword	state;
};

struct womb_info
{
    int		size;
    womb_state	states[0];
};

womb_info*	make_womb_info(int size, womb_info* old);
womb_info*	add_womb(womb_info* info, char_data* ch);
void		remove_womb(womb_info* info, char_data* ch);
womb_state*	find_womb(womb_info* info, char_data* ch);
int		womb_huh(womb_state* info, char_data* ch, 
			 const char* cmd);
void		womb_fetuses(womb_info* info, char_data* ch);
int		womb_quit(womb_info* info, char_data* ch);

void		womb_class(womb_state* info, char_data* ch, const char* cmd);
void		womb_race(womb_state* info, char_data* ch, const char* cmd);
void		womb_sex(womb_state* info, char_data* ch, const char* cmd);
void		womb_done(womb_state* info, char_data* ch, const char* cmd);
void		womb_status(womb_state* info, char_data* ch);

int womb(struct room_data* targ, char_data *ch,
	 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    womb_info*		info = (womb_info*) sp->extra;
    womb_state*		state = 0;
    
    if(info && ch)
	state = find_womb(info, ch);

    switch(type)
    {
    case occurCreate:
	sp->extra = (dword) make_womb_info(DEF_WOMB_COUNT, 0);
	break;
	
    case occurEnter:
	if(!GET_CLASS(ch))
	{
	    print_log("%s enters the womb", GET_NAME(ch));

	    info = add_womb(info, ch);
	    sp->extra = (dword) info;
	    state = find_womb(info, ch);
	    
	    /* everybody needs a title now and then */
	    ch->title = ss_make("the unborn");

	    /* make sure they're not needy for a while */
	    GET_COND(ch, DRUNK) = 0;
	    GET_COND(ch, FULL) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
	    GET_COND(ch, THIRST) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
    
	    /* set up flags correctly */
	    ch->flags = PLR_ECHO | PLR_WIMPY | PLR_AUTOEXIT;

	    /* heal up their hit point */
	    GET_HIT(ch) = GET_MAX_HIT(ch);
	    GET_MANA(ch) = GET_MAX_MANA(ch);
	    GET_MOVE(ch) = GET_MAX_MOVE(ch);
	    update_regens(ch, updateAll);

	    /* show what they have yet to do (everything :) */
	    womb_status(state, ch);
	}
	break;

    case occurHuh:
	if(state)
	    return womb_huh(state, ch, (char *) arg);
	break;
	
    case occurLeft:
	remove_womb(info, ch);
	break;

    case occurCommand:
	switch(cmd)
	{
	case 59:		// list
	    womb_fetuses(info, ch);
	    return 1;
	    break;

	case 73:		// quit, don't save if they aren't complete!
	    return womb_quit(info, ch);
	    break;

	case 7:			// enter
	case 103:		// leave
	    womb_done(state, ch, (const char*) arg);
	    return 1;
	}
    }

    return 0;
}

womb_info*	make_womb_info(int size, womb_info* old)
{
    int		cnt;
    
    if(old)
    {
	if(size > old->size)
	{
	    cnt = sizeof(womb_info) + sizeof(womb_state) * size;
	    old = (womb_info*) debug_realloc(old, cnt, 1);
	    old->size = size;
	}
    }
    else
    {
	cnt = sizeof(womb_info) + sizeof(womb_state) * size;
	old = (womb_info*) debug_calloc(cnt, 1);
	old->size = size;
    }

    return old;
}

womb_info*	add_womb(womb_info* info, char_data* ch)
{
    int		i;
    
    for(i = 0 ; i < info->size ; ++i)
    {
	if(!info->states[i].id)
	    break;
    }

    if(i >= info->size)
	info = make_womb_info(info->size + 1, info);
    
    info->states[i].id = ch->Ident();
    info->states[i].state = need_start;

    return info;
}

void		remove_womb(womb_info* info, char_data* ch)
{
    for(int i = 0 ; i < info->size ; ++i)
    {
	if(info->states[i].id == ch->Ident())
	{
	    info->states[i].id = 0;
	    info->states[i].state = 0;
	    break;
	}
    }
}

int womb_huh(womb_state* info, char_data* ch, const char* cmd)
{
    char	com[MAX_STRING_LENGTH];
    
    cmd = one_argument(cmd, com);
    
    if(is_abbrev(com, "class"))
	womb_class(info, ch, cmd);
    else if(is_abbrev(com, "race"))
	womb_race(info, ch, cmd);
    else if(is_abbrev(com, "sex"))
	womb_sex(info, ch, cmd);
    else if(is_abbrev(com, "done"))
	womb_done(info, ch, cmd);
    else
	return 0;

    womb_status(info, ch);
    
    return 1;
}

void womb_fetuses(womb_info* info, char_data* ch)
{
    int		count = 0;
    
    print_ch(ch, "Name              State\n\r");

    for(int i = 0 ; i < info->size ; ++i)
    {
	if(info->states[i].id)
	{
	    char_data*	who = FindChar(info->states[i].id);
	    char*		name;
	    char		buf[32];
	    
	    if(who)
		name = GET_NAME(who);
	    else
	    {
		sprintf(buf, "#%ld", info->states[i].id);
		name = buf;
	    }
	    
	    print_ch(ch, "%-15.15s %d\n\r", name, info->states[i].state);

	    count++;
	}
    }

    print_ch(ch, "Using %d/%d slots\n\r", count, info->size);
}

int		womb_quit(womb_info* info, char_data* ch)
{
    connected--;

    ch->desc->character = 0;

    close_socket(ch->desc);
    ch->desc = 0;
    
    print_log("%s stillborn", GET_NAME(ch));
    
    extract_char(ch);
    
    return 1;
}


void	womb_class(womb_state* state, char_data* ch, const char* cmd)
{
    char		buf[256];
    
    while(isspace(*cmd))
	cmd++;
    
    if(!*cmd)
    {
	if(GET_CLASS(ch))
	{
	    sprintbit(GET_CLASS(ch), pc_class_types, buf);
	    print_ch(ch, "Your class is: %s\n\r", buf);
	}
	else
	{
	    print_ch(ch, "You have not yet chosen a class\n\r");
	}
    }
    else
    {
	ch->clss = GET_RACE(ch) == RACE_LYCANTH ? CLASS_SHIFTER : 0;
	
	do
	{
	    const char**	names;

	    cmd = one_argument(cmd, buf);

	    for(names = pc_class_types ; **names != '\n' ; names++)
	    {
		if(is_abbrev(buf, *names))
		    break;
	    }

	    int			clss = (names - pc_class_types);

	    if(**names == '\n'
#ifndef ALLOW_BARD
	       || (clss > SHIFTER_LEVEL_IND)
#endif
	       )
	    {
		print_ch(ch, "%s is not a valid class\n\r", buf);
		print_ch(ch, "Please use one of:\n\r");
#ifdef ALLOW_BARD
		for(names = pc_class_types ; **names != '\n' ; names++)
		    print_ch(ch, "    %s\n\r", *names);
#else
		int i = SHIFTER_LEVEL_IND;
		
		for(names = pc_class_types ; i >= 0  ; names++, i--)
		    print_ch(ch, "    %s\n\r", *names);
#endif
	    }
	    else
	    {
		if(clss == SHIFTER_LEVEL_IND)
		{
		    GET_RACE(ch) = RACE_LYCANTH;
		    state->state &= ~need_race;
		}

		GET_CLASS(ch) |= 1 << clss;
	    }
	    
	    while(*cmd && isspace(*cmd))
		cmd++;
	} while(*cmd);

	if(ch->clss)
	    state->state &= ~need_class;
    }
}

void	womb_race(womb_state* state, char_data* ch, const char* cmd)
{
    while(isspace(*cmd))
	cmd++;
    
    if(!*cmd)
    {
	if(state->state & need_race)
	{
	    print_ch(ch, "You have not yet chosen a race\n\r");
	}
	else
	{
	    print_ch(ch, "Your race is: %s\n\r", 
		     race_info[GET_RACE(ch)].name);
	}
    }
    else
    {
	const struct race_info*	info;
	int		cnt;
	
	for(cnt = MAX_RACE, info = race_info ; cnt >= 0 ; cnt--, info++)
	{
	    if(info->pc && is_abbrev(cmd, info->name))
		break;
	}

	if(cnt < 0)
	{
	    print_ch(ch, "%s is not a valid race\n\r", cmd);
	    print_ch(ch, "Please use one of:\n\r");
	    for(cnt = MAX_RACE, info = race_info ; cnt >= 0 ; cnt--, info++)
		if(info->pc)
		    print_ch(ch, "    %s\n\r", info->name);
	}
	else
	{
	    int		race = (info - race_info);

	    GET_RACE(ch) = race;
	    state->state &= ~need_race;

	    if(race == RACE_LYCANTH)
	    {
		GET_CLASS(ch) |= CLASS_SHIFTER;
		state->state &= ~need_class;
	    }
	    else if(GET_CLASS(ch) & CLASS_SHIFTER)
	    {
		GET_CLASS(ch) &= ~CLASS_SHIFTER;
		if(!GET_CLASS(ch))
		    state->state |= need_class;
	    }
	}
    }
}

void	womb_sex(womb_state* state, char_data* ch, const char* cmd)
{
    while(isspace(*cmd))
	cmd++;
    
    if(!*cmd)
    {
	if(state->state & need_sex)
	{
	    print_ch(ch, "You have not yet chosen a sex.\n\r");
	}
	else
	{
	    print_ch(ch, "Your sex is: %s\n\r", sex_types[GET_SEX(ch)]);
	}
    }
    else if(is_abbrev(cmd, "male"))
    {
	GET_SEX(ch) = SEX_MALE;
	state->state &= ~need_sex;
    }
    else if(is_abbrev(cmd, "female"))
    {
	GET_SEX(ch) = SEX_FEMALE;
	state->state &= ~need_sex;
    }
    else
    {
	print_ch(ch, "%s is not a valid sex\n\r", cmd);
	print_ch(ch, "Please choose either male or female.\n\r");
    }
}

void womb_done(womb_state* state, char_data* ch, const char* cmd)
{
    if(state->state)
    {
	print_ch(ch,"You aren't ready to go yet.\n\r");
    }
    else
    {
	print_log("%s entering game", GET_NAME(ch));
	
	char_from_room(ch);
	char_from_world(ch);

	do_start(ch);

	GET_EXP(ch) = total_exp(START_LEVEL) - EXP_TO_LEVEL(NULL, 1);
	GET_GOLD(ch) = START_GOLD;

	if(GET_EXP(ch) > 1)
	    print_ch(ch,
"You've been granted %d exp, go to your guild and gain\n\r", GET_EXP(ch));
	
	SaveChar(NULL, ch, AUTO_RENT, TRUE);

	char_to_world(ch);
	char_to_room(ch, ROOM_PORTAL);

	ch->tick = plr_tick_count++;
	if (plr_tick_count == PLR_TICK_WRAP)
	    plr_tick_count=0;

	do_read_motd(ch, "", 0);
	
	do_look(ch, "", 0);

	ch->desc->prompt_timer = 1;

	start_eating(ch);

	print_ch(ch, "Enjoy the game.\n\r");
    }
}

void	womb_status(womb_state* state, char_data* ch)
{
    if(!GET_CLASS(ch))
	state->state |= need_class;
    
    womb_class(state, ch, "");
    womb_race(state, ch, "");
    womb_sex(state, ch, "");
}

womb_state* find_womb(womb_info* info, char_data* ch)
{
    int		cnt;
    womb_state*	state;
    
    for(cnt = info->size, state = info->states ; cnt > 0 ; cnt--, state++)
	if(state->id == ch->Ident())
	    return state;
    
    return 0;
}
