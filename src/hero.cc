/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/26 02:02:46 $
*  $Revision: 1.31 $
*/
#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "race.h"
#include "constants.h"
#include "multiclass.h"
#include "util_str.h"
#include "hero.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"
#include <list>
#include "sblock.h"
#include "act.h"
#include "legend.h"

#define MAX_HEROES	40
#define SHOW_HEROES	20

class hero_info {
public:
    hero_info(char_data* ch) {
        name = ch->name;
        char_data* cch=ch;
        // real xp is on current shift - Smith
        while(cch&&FindChar(cch->curr))
            cch=FindChar(cch->curr);
        exp = GET_EXP(cch);
        level = GET_MAX_LEVEL(ch);
        clss = GET_CLASS(ch);
        race = race_info[ch->race].name;
        titles = ClassTitles(ch);
        logon = ch->logon;
    }

    hero_info(const hero_info& src) {
        name = src.name;
        exp = src.exp;
        level = src.level;
        clss = src.clss;
        race = src.race;
        titles = src.titles;
        logon = src.logon;
    }

    hero_info& operator=(const hero_info& src) {
        name = src.name;
        exp = src.exp;
        level = src.level;
        clss = src.clss;
        race = src.race;
        titles = src.titles;
        logon = src.logon;

        return *this;
    }

    sstring_t name;
    experience_t exp;
    word level;
    uword clss;
    sstring_t race;
    sstring_t titles;
    time_t logon;
};

static list<hero_info> heroes;
static int heroes_changed;

bool operator!=(hero_info& info, char_data* ch) {
    return info.name != ch->name;
}

/* g++ 3 uses == for find rather then != */
bool operator==(hero_info& info, char_data* ch) {
    return info.name == ch->name;
}

void remove_char_from_hero_list(char_data* ch) {
    char_data* rch;

    if(!ch || !(rch = real_character(ch))) {
        log("remove_char_from_hero:  illegal character");
        return;
    }

    list<hero_info>::iterator it = find(heroes.begin(), heroes.end(), rch);
    if(it == heroes.end())
        return;

    heroes.erase(it);
    heroes_changed = 1;
}

void add_char_to_hero_list(char_data *ch) {
    int max_level;
    experience_t exp;
    char_data* rch = 0;

    if(!ch || !(rch = real_character(ch)) || !rch->name) {
        log("add_char_to_hero:  illegal character");
        return;
    }

    // obey anonymous flag
    if(IS_SET(ch->flags, PLR_ANON))
	return;

    // ch instead of rch - as latest poly has the real amount of xp
    // scored by the player - Smith.
    exp = GET_EXP(ch);
    max_level = GET_MAX_LEVEL(rch);

    if(IS_GOD(rch))
        return;
    if(is_legend(rch))
        return;

    list<hero_info>::iterator	current = find(heroes.begin(),
                                        heroes.end(),
                                        rch);

    list<hero_info>::iterator	belong;

    // find out where in the list we belong now
    for(belong = heroes.begin() ; belong != heroes.end() ; ++belong) {
        if(max_level > (*belong).level)
            break;

        if(max_level == (*belong).level && exp > (*belong).exp)
            break;
    }

    // if we don't need to move on the list, just bail
    if(current == belong &&
            (heroes.size() >= MAX_HEROES || current != heroes.end())) {
        if(current != heroes.end()) {
            *current = hero_info(rch);
            heroes_changed = 1;
        }

        return;
    }

    // remove us from our current position
    if(current != heroes.end()) {
        heroes.erase(current);

        // now find out where to put us in the list, we have to do
        // this again because iterators aren't valid after erase
        for(belong = heroes.begin() ; belong != heroes.end() ; ++belong) {
            if(max_level > (*belong).level)
                break;

            if(max_level == (*belong).level && exp > (*belong).exp)
                break;
        }
    }

    // put us where we found
    if(belong != heroes.end() || heroes.size() < MAX_HEROES)
        heroes.insert(belong, hero_info(rch));

    // truncate the list if it's too long
    while(heroes.size() > MAX_HEROES)
        heroes.pop_back();

    // flag the list as changed
    heroes_changed = 1;
}

void kill_hero_list(void) {
    heroes.erase(heroes.begin(), heroes.end());
}

bool is_top_hero(char_data *ch) {
    return (heroes.size() > 0 &&
            (*heroes.begin()).name == real_character(ch)->name);
}

bool is_hero(char_data *ch) {
    ch = real_character(ch);

    return find(heroes.begin(), heroes.end(), ch) != heroes.end();
}

void do_herolist(COMMAND_ARGS) {
    int i;
    static string_block herolist;
    static string_block immherolist;
    int days_off;
    list<hero_info>::iterator	it;

    if(heroes_changed) {
        heroes_changed = 0;

        herolist.empty();
        immherolist.empty();

        immherolist.center("*** HEROES OF PANCEA ***\n\r", 41);
        herolist.center("*** HEROES OF PANCEA ***\n\r", 41);

        for(i = 1, it = heroes.begin() ;
                it != heroes.end() && i <= SHOW_HEROES ;
                ++it, ++i) {
            hero_info&	info = *it;

            days_off=(time(0) - info.logon) / (60*60*24);

            immherolist.printf("%2i [%3i days] %3i %5.1f mil  %s the %s %s\n\r",
                               i, days_off, info.level, info.exp / 1000000.,
                               info.name.c_str(),
                               info.race.c_str(),
                               info.titles.c_str());

            herolist.printf("%2i %3i %5.1f mil  %s the %s %s\n\r",
                            i, info.level, info.exp / 1000000.,
                            info.name.c_str(),
                            info.race.c_str(),
                            info.titles.c_str());
        }

        immherolist.center("***** *****  ***** *****\n\r", 78);
        herolist.center("***** *****  ***** *****\n\r", 78);
    }

    if (IS_GOD(ch))
        immherolist.page_string(ch);
    else
        herolist.page_string(ch);
}
