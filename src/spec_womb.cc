/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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

#include <cctype>
#include <map>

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

static sstring_t state_names[] = {
                                       "class",
                                       "race",
                                       "sex",
                                       "\n"
                                   };

typedef map<GAMEDATA, dword, less<GAMEDATA>, ptrfree>	womb_states_t;
womb_states_t	womb_states;

void		add_womb(char_data* ch);
void		remove_womb(char_data* ch);

int		womb_huh(char_data* ch, const char* cmd);
void		womb_fetuses(char_data* ch);
int		womb_quit(char_data* ch);

void		womb_class(char_data* ch, const char* cmd);
void		womb_race(char_data* ch, const char* cmd);
void		womb_sex(char_data* ch, const char* cmd);
void		womb_done(char_data* ch, const char* cmd);
void		womb_status(char_data* ch);

int womb(room_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    switch(type) {

    case occurEnter:
        if(!GET_CLASS(ch)) {
            print_log("%s enters the womb", GET_NAME(ch));

            add_womb(ch);

            /* everybody needs a title now and then */
            ch->title = "the unborn";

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
            womb_status(ch);
        }
        break;

    case occurHuh:
        return womb_huh(ch, (char *) arg);
        break;

    case occurLeft:
        remove_womb(ch);
        break;

    case occurCommand:
        switch(cmd) {
        case 59:		// list
            womb_fetuses(ch);
            return 1;
            break;

        case 73:		// quit, don't save if they aren't complete!
            return womb_quit(ch);
            break;

        case 7:			// enter
        case 103:		// leave
            womb_done(ch, (const char*) arg);
            return 1;
        }
    }

    return 0;
}

void add_womb(char_data* ch) {
    womb_states[ch->Ident()] = need_start;
}

void remove_womb(char_data* ch) {
    womb_states_t::iterator	it = womb_states.find(ch->Ident());

    if(it != womb_states.end())
        womb_states.erase(it);
}

int womb_huh(char_data* ch, const char* cmd) {
    char	com[MAX_STRING_LENGTH];

    cmd = one_argument(cmd, com);

    if(is_abbrev(com, "class"))
        womb_class(ch, cmd);
    else if(is_abbrev(com, "race"))
        womb_race(ch, cmd);
    else if(is_abbrev(com, "sex"))
        womb_sex(ch, cmd);
    else if(is_abbrev(com, "done"))
        womb_done(ch, cmd);
    else
        return 0;

    womb_status(ch);

    return 1;
}

void womb_fetuses(char_data* ch) {
    womb_states_t::const_iterator	it;

    print_ch(ch, "Name              State\n\r");

    for(it = womb_states.begin() ; it != womb_states.end() ; it++) {
        char_data*	who = FindChar((*it).first);
        char		buf[256];

        snprintbit((*it).second, state_names, buf,sizeof(buf));

        if(who)
            print_ch(ch, "%-15.15s  %2d - %s\n\r",
                     GET_NAME(who), (*it).second, buf);
        else
            print_ch(ch, "#%-15ld  %2d - %s\n\r",
                     (*it).first, (*it).second, buf);
    }
}

int womb_quit(char_data* ch) {
    connected--;
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if (tmp_desc) {
        tmp_desc->character = 0;
        close_socket(tmp_desc);
    }
    ch->desc = 0;

    print_log("%s stillborn", GET_NAME(ch));

    extract_char(ch);

    return 1;
}


void	womb_class(char_data* ch, const char* cmd) {
    char		buf[256];

    while(isspace(*cmd))
        cmd++;

    if(!*cmd) {
        if(GET_CLASS(ch)) {
            snprintbit(GET_CLASS(ch), pc_class_types, buf,sizeof(buf));
            print_ch(ch, "Your class is: %s\n\r", buf);
        } else {
            print_ch(ch, "You have not yet chosen a class\n\r");
        }
    } else {
        ch->clss = GET_RACE(ch) == RACE_LYCANTH ? CLASS_SHIFTER : 0;

        do {
            const sstring_t*	names;

            cmd = one_argument(cmd, buf);

            for(names = pc_class_types ; **names != '\n' ; names++) {
                if(is_abbrev(buf, *names))
                    break;
            }

            int			clss = (names - pc_class_types);

            if(**names == '\n') {
                print_ch(ch, "%s is not a valid class\n\r", buf);
                print_ch(ch, "Please use one of:\n\r");
                for(names = pc_class_types ; **names != '\n' ; names++)
                    print_ch(ch, "    %s\n\r", (const char*) *names);
            } else {
                if(clss == SHIFTER_LEVEL_IND) {
                    GET_RACE(ch) = RACE_LYCANTH;
                    womb_states[ch->Ident()] &= ~need_race;
                }

                GET_CLASS(ch) |= 1 << clss;
            }

            while(*cmd && isspace(*cmd))
                cmd++;
        } while(*cmd);

        if(ch->clss)
            womb_states[ch->Ident()] &= ~need_class;
    }
}

void	womb_race(char_data* ch, const char* cmd) {
    while(isspace(*cmd))
        cmd++;

    if(!*cmd) {
        if(womb_states[ch->Ident()] & need_race) {
            print_ch(ch, "You have not yet chosen a race\n\r");
        } else {
            print_ch(ch, "Your race is: %s\n\r",
                     (const char*) race_info[GET_RACE(ch)].name);
        }
    } else {
        const race_info_struct*	info;
        int		cnt;

        for(cnt = MAX_RACE, info = race_info ; cnt >= 0 ; cnt--, info++) {
            if(info->pc && is_abbrev(cmd, info->name))
                break;
        }

        if(cnt < 0) {
            print_ch(ch, "%s is not a valid race\n\r", cmd);
            print_ch(ch, "Please use one of:\n\r");
            for(cnt = MAX_RACE, info = race_info ; cnt >= 0 ; cnt--, info++)
                if(info->pc)
                    print_ch(ch, "    %s\n\r", (const char*) info->name);
        } else {
            int		race = (info - race_info);

            GET_RACE(ch) = race;
            womb_states[ch->Ident()] &= ~need_race;

            if(race == RACE_LYCANTH) {
                GET_CLASS(ch) |= CLASS_SHIFTER;
                womb_states[ch->Ident()] &= ~need_class;
            } else if(GET_CLASS(ch) & CLASS_SHIFTER) {
                GET_CLASS(ch) &= ~CLASS_SHIFTER;
                if(!GET_CLASS(ch))
                    womb_states[ch->Ident()] |= need_class;
            }

            if(race == RACE_VAMPIRE) {
                send_to_char(
                    "WARNING:  Vampires are under test.  This character may be deleted\n\r"
                    "or modified at any time for any or no reason.\n\r", ch);
            }
        }
    }
}

void	womb_sex(char_data* ch, const char* cmd) {
    while(isspace(*cmd))
        cmd++;

    if(!*cmd) {
        if(womb_states[ch->Ident()] & need_sex) {
            print_ch(ch, "You have not yet chosen a sex.\n\r");
        } else {
            print_ch(ch, "Your sex is: %s\n\r", (const char*) sex_types[GET_SEX(ch)]);
        }
    } else if(is_abbrev(cmd, "male")) {
        GET_SEX(ch) = SEX_MALE;
        womb_states[ch->Ident()] &= ~need_sex;
    } else if(is_abbrev(cmd, "female")) {
        GET_SEX(ch) = SEX_FEMALE;
        womb_states[ch->Ident()] &= ~need_sex;
    } else {
        print_ch(ch, "%s is not a valid sex\n\r", cmd);
        print_ch(ch, "Please choose either male or female.\n\r");
    }
}

void womb_done(char_data* ch, const char* cmd) {
    if(womb_states[ch->Ident()] != 0) {
        print_ch(ch,"You aren't ready to go yet.\n\r");
    } else {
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

        do_read_motd(ch, "", 0);

        do_look(ch, "", 0);
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        if (tmp_desc) 
            tmp_desc->prompt_timer = 1;
        else
            print_log("Odd stuff in womb_done");

        start_eating(ch);

        print_ch(ch, "Enjoy the game.\n\r");

        remove_womb(ch);

        if(GET_RACE(ch) == RACE_VAMPIRE)
            send_to_char(
                "WARNING:  Vampires take extreme damage if they're outdoors during\n\r"
                "daylight hours (5am to 8pm).  You are strongly advised to make use\n\r"
                "of the time command.\n\r", ch);
    }
}

void	womb_status(char_data* ch) {
    if(!GET_CLASS(ch))
        womb_states[ch->Ident()] |= need_class;

    womb_class(ch, "");
    womb_race(ch, "");
    womb_sex(ch, "");
}
