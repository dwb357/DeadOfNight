/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: sedmonds $
*  $Date: 2003/02/11 19:51:44 $
*  $Revision: 1.1 $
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
#include "CGuildMember.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"
#include <list>
#include "sblock.h"
#include "act.h"
#include "legend.h"

class clan_member_info {
public:
    clan_member_info(char_data* ch) {
        name = ch->name;
	clanNum = ch->guild;
        if( clanNum < 0 )
          clanNum = -clanNum;
	clanLevel = ch->guild_level;
	logon = ch->logon;
    }

    clan_member_info(const clan_member_info& src) {
        name = src.name;
	clanNum = src.clanNum;
	clanLevel = src.clanLevel;
	logon = src.logon;
    }

    clan_member_info& operator=(const clan_member_info& src) {
        name = src.name;
	clanNum = src.clanNum;
	clanLevel = src.clanLevel;
	logon = src.logon;

        return *this;
    }

    sstring_t name;
    int clanNum;
    int clanLevel;
    time_t logon;
};

static list<clan_member_info> clanMembers;

bool operator!=(clan_member_info& info, char_data* ch) {
    return info.name != ch->name;
}

/* g++ 3 uses == for find rather then != */
bool operator==(clan_member_info& info, char_data* ch) {
    return info.name == ch->name;
}

void remove_char_from_clan_member_list(char_data* ch) {
    char_data* rch;

    if(!ch || !(rch = real_character(ch))) {
        log("remove_char_from_clan_member_list:  illegal character");
        return;
    }

    list<clan_member_info>::iterator it = find(clanMembers.begin(), clanMembers.end(), rch);
    if(it == clanMembers.end())
        return;

    clanMembers.erase(it);
}

void add_char_to_clan_member_list(char_data *ch) {
    char_data* rch = 0;

    if(!ch || !(rch = real_character(ch)) || !rch->name) {
        log("add_char_to_clan_member_list:  illegal character");
        return;
    }
    print_log("%s , %d, %d",rch->name.c_str(),rch->guild,rch->guild_level);
    list<clan_member_info>::iterator	current = find(clanMembers.begin(),
                                        clanMembers.end(),
                                        rch);

    list<clan_member_info>::iterator	belong;

    if( rch->guild == 0 )
      remove_char_from_clan_member_list(ch);

    // find out where in the list we belong now
    for(belong = clanMembers.begin() ; belong != clanMembers.end() ; ++belong) {
        if(rch->guild_level >= (*belong).clanLevel)
            break;
    }

    // if we don't need to move on the list, just bail
    if(current == belong &&
            (current != clanMembers.end())) {
            *current = clan_member_info(rch);

        return;
    }

    // remove us from our current position
    if(current != clanMembers.end()) {
        clanMembers.erase(current);

        // now find out where to put us in the list, we have to do
        // this again because iterators aren't valid after erase
        for(belong = clanMembers.begin() ; belong != clanMembers.end() ; ++belong) {
            if(rch->guild_level >= (*belong).clanLevel)
                break;
        }
    }

    // put us where we found
    if(belong != clanMembers.end())
        clanMembers.insert(belong, clan_member_info(rch));

}

void kill_clan_member_list(void) {
    clanMembers.erase(clanMembers.begin(), clanMembers.end());
}

void doClanList(char_data* ch) {
    int i;
    string_block clanMemberList;
    int days_off;
    int gnum = ch->guild;

    if( gnum < 0 )
      gnum = -gnum;

    list<clan_member_info>::iterator    it;
    clanMemberList.empty();

    clanMemberList.center("*** Guild Members ***\n\r",43);
    clanMemberList.printf("Last Login   Guild Level   Name\n\r");
    for(i = 1, it = clanMembers.begin() ;
            it != clanMembers.end() ;
            ++it, ++i) {
      clan_member_info&		info = *it;
      if(/* gnum == info.clanNum */ 1 ) {
        days_off=(time(0) - info.logon) / (60*60*24);
 
        clanMemberList.printf("[%3i days]     %3i     %s\n\r",
             days_off, info.clanLevel, info.name.c_str());
      }
    }
    clanMemberList.center("*** *** *** *** *** ***",41);
    clanMemberList.page_string(ch);
}

