/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1996/11/30 06:02:10 $
*  $Revision: 1.12 $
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

char *ClassNames(struct char_data *ch, char* buf)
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

struct hero_info heroes[MAX_HEROES];

int herolist_changed=1;

void remove_char_from_hero_list(struct char_data* ch)
{
    struct char_data* rch;
    int j;
    
    if(!ch || !(rch = real_character(ch)) || !rch->name)
    {
	log("remove_char_from_hero:  illegal character");
	return;
    }

    for(j = 0 ; j < MAX_HEROES && heroes[j].name ; j++)
    {
	if(ss_match(rch->name, heroes[j].name, 1))
	    break;
    }

    if(j == MAX_HEROES || !heroes[j].name)
	return;
    
    /* release anything held by this entry */
    ss_free(heroes[j].name);
    FREE(heroes[j].titles);
    FREE(heroes[j].race);
    
    /* move up all the following entries */
    while(j < (MAX_HEROES - 1))
    {
	heroes[j] = heroes[j + 1];
	j++;
    }

    if(j < MAX_HEROES)
    {
	heroes[j].name = 0;
	heroes[j].titles = 0;
	heroes[j].race = 0;
    }
    
    herolist_changed = 1;
}

void add_char_to_hero_list(struct char_data *ch)
{
    int max_level;
    long exp;
    int insert = -1, j, match = -1;
    char title[MAX_STRING_LENGTH];
    struct char_data* rch = 0;
    
    if(!ch || !(rch = real_character(ch)) || !rch->name)
    {
	log("add_char_to_hero:  illegal character");
	return;
    }
    
    exp = GET_EXP(rch);
    max_level = GET_MAX_LEVEL(rch);

    if(IS_GOD(rch))
	return;
    
    for(j = 0 ; j < MAX_HEROES && heroes[j].name ; j++)
    {
	// see if we're already on the list
	if(match < 0 && 
	   heroes[j].name &&
	   ss_match(rch->name, heroes[j].name, 1))
	    match = j;

	// see if this is where we belong on the list
	if(insert < 0 &&
	   (max_level > heroes[j].level ||
	    (max_level == heroes[j].level && exp >= heroes[j].exp)))
	    insert = j;
    }

    // if we don't belong on the list
    if(insert < 0)
    {
	// if the list isn't full, just tack us on
	if(j < MAX_HEROES)
	    insert = j;
	
	// and we aren't on the list
	else if(match < 0)
	    return;		// just quit
    }
    
    herolist_changed=1;

    /*
     *  If match == insertion point, just change the exp.
     */
    if(insert == match)
    {
	heroes[match].exp = exp;
	heroes[match].level = max_level;
	heroes[match].logon = ch->logon;
	return;
    }

    /*
     * else if we're on the list, remove us
     */
    if(match >= 0)
    {
	// release any strings held
	if(heroes[match].name)		ss_free(heroes[match].name);
	if(heroes[match].titles)	FREE(heroes[match].titles);
	if(heroes[match].race)		FREE(heroes[match].race);

	// correct insertion point if it will move
	if(insert > match)
	    insert--;
	
	// copy up the other entries
	if(match < (MAX_HEROES - 1))
	    memmove(heroes + match, 
		    heroes + match + 1,
		    sizeof(struct hero_info) * (MAX_HEROES - 1 - match));

	// clear out the last entry
	heroes[MAX_HEROES - 1].name = NULL;
    }

    /*
     * if insertion < MAX_HEROES then insert the dude into the list
     */
    if(insert >= 0)
    {
	// if the list is full, nuke the bottom
	if(heroes[MAX_HEROES - 1].name)
	{
	    ss_free(heroes[MAX_HEROES-1].name);
	    if(heroes[MAX_HEROES-1].titles)
		FREE(heroes[MAX_HEROES-1].titles);
	    if(heroes[MAX_HEROES-1].race)
		FREE(heroes[MAX_HEROES-1].race);
	}
	
	// do the chattanooga shuffle
	if(insert < (MAX_HEROES - 1))
	    memmove(heroes + insert + 1,
		    heroes + insert,
		    sizeof(struct hero_info) * (MAX_HEROES - 1 - insert));

	// add bonzo
	heroes[insert].name = ss_share(rch->name);
	heroes[insert].clss = GET_CLASS(rch);
	heroes[insert].race = str_dup(GET_RACE_NAME(rch));
	heroes[insert].exp = exp;
	heroes[insert].level = max_level;
	heroes[insert].titles = str_dup(ClassNames(rch, title));
	heroes[insert].logon = ch->logon;
    }
}

void kill_hero_list(void)
{
    int			i;
    struct hero_info*	hero;

    for(i = MAX_HEROES, hero = heroes ; i > 0 && hero->name ; --i, ++hero)
    {
	ss_free(hero->name);
	if(hero->titles)	FREE(hero->titles);
	if(hero->race)		FREE(hero->race);
    }
}

int is_top_hero(struct char_data *ch)
{
    if(heroes[0].name &&
       ss_match(heroes[0].name, real_character(ch)->name, 1))
	return TRUE;
    return FALSE;
}

int is_hero(struct char_data *ch)
{
    int i;

    for(i = 0 ; i < MAX_HEROES && heroes[i].name ; i++)
	if(ss_match(heroes[i].name, real_character(ch)->name, 1))
	    return (i+1);

    return 0;
}


