/*
*  Legend.cc - based off hero.cc - Gareth Pearce
*  $Author: smith $
*  $Date: 2001/07/07 14:53:13 $
*  $Revision: 1.17 $
*/
#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif

#include "structs.h"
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

// Notes - should use one from hero.cc since its same *FIXME*
// either that or make it 'legendary style'
char *ClassNames2( char_data *ch, char* buf);

bool is_legend( char_data *ch) {
    
    char_data* rch;

    if(!ch || !(rch = real_character(ch)))
    {
	log("is_legend:  illegal character");
	return false;
    }
    return IS_SET(rch->flags,PLR_LEGEND);
}

struct legend_info {
public:
    legend_info(char_data* ch) {
	char buf[MAX_STRING_LENGTH];

	name = ch->name;
	clss = GET_CLASS(ch);
	race = race_info[ch->race].name;
	titles = ClassNames2(ch, buf);
	logon = ch->logon;
    }

    legend_info(const legend_info& src) {
	name = src.name;
	clss = src.clss;
	race = src.race;
	titles = src.titles;
	logon = src.logon;
    }

    legend_info& operator=(const legend_info& src) {
	name = src.name;
	clss = src.clss;
	race = src.race;
	titles = src.titles;
	logon = src.logon;

	return *this;
    }

    sstring_t name;
    uword clss;
    sstring_t race;
    sstring_t titles;
    time_t logon;
};

static list<legend_info> legends;
static int legends_changed;

bool operator!=(legend_info& info, char_data* ch)
{
    return info.name != ch->name;
}

void remove_char_from_legend_list(char_data* ch)
{
    char_data* rch;
    
    if(!ch || !(rch = real_character(ch)))
    {
	log("remove_char_from_legend:  illegal character");
	return;
    }

    list<legend_info>::iterator it = find(legends.begin(), legends.end(), rch);
    if(it == legends.end())
	return;

    legends.erase(it);
    legends_changed = 1;
}

void add_char_to_legend_list(char_data *ch)
{
    char_data* rch = 0;
    
    if(!ch || !(rch = real_character(ch)) || !rch->name)
    {
	log("add_char_to_legend:  illegal character");
	return;
    }

    if(IS_GOD(rch))
	return;

    if(!is_legend(rch))
        return;
    
    list<legend_info>::iterator	current = find(legends.begin(),
					       legends.end(),
					       rch);
    
    if(current == legends.end())
    {
        legends.push_back(legend_info(rch));
        // flag the list as changed
        legends_changed = 1;
    }

    return;

}

void kill_legend_list(void)
{
    legends.erase(legends.begin(), legends.end());
}

void do_legendlist(COMMAND_ARGS)
{
    int i;
    static string_block legendlist;
    static string_block immlegendlist;
    int days_off;
    list<legend_info>::iterator	it;

    if(legends_changed)
    {
	legends_changed = 0;

	legendlist.empty();
	immlegendlist.empty();

	immlegendlist.center("*** GREAT HEROES OF PANCEA ***\n\r", 41);
	legendlist.center("*** GREAT HEROES OF PANCEA ***\n\r", 41);
        
	for(i = 1, it = legends.begin() ; it != legends.end() ; ++it, ++i)
	{
	    legend_info&	info = *it;

	    days_off=(time(0) - info.logon) / (60*60*24);

	    immlegendlist.printf("%2i [%3i days]  %s the %s %s\n\r",
			       i, days_off,
			       info.name.data(),
			       info.race.data(),
			       info.titles.data());

	    legendlist.printf("%2i  %s the %s %s\n\r",
			    i, 
			    info.name.data(),
			    info.race.data(),
			    info.titles.data());
	}

	immlegendlist.center("***** *****  ***** *****\n\r", 78);
	legendlist.center("***** *****  ***** *****\n\r", 78);
    }

    if (IS_GOD(ch))
	immlegendlist.page_string(ch);
    else
	legendlist.page_string(ch);
}

char *ClassNames2( char_data *ch, char* buf)
{
    int i;
    char*	dst = buf;
    const char*	src;
    
    for(i = 0; i <= MAX_LEVEL_IND; i++) 
    {
	if(GET_LEVEL(ch, i)) 
	{
	    if(dst != buf)
		*dst++ = '/';
	    for(src = pc_class_types[i] ; *src ; src++)
		*dst++ = *src;
	}
    }

    *dst = 0;
    
    return(buf);
}

