#ifndef HERO_H
#define HERO_H

/* ************************************************************************
*  file: hero.h , Herolist(s).
*  Usage: Creating/Maintaining/Inspecting herolists.                      *
*
* Copyright (C) Paul Cole  1994
* Copyright 1996 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/04/07 22:23:29 $
*  $Revision: 1.4 $
************************************************************************* */

#include "structs.h"
#include "vnum.h"

#define MAX_HEROES 20

extern int herolist_changed;

struct hero_info {
    long exp;
    word level;
    uword clss;
    char *race;
    sstring_t* name;
    char *titles;
    time_t logon;
};

extern struct hero_info heroes[MAX_HEROES];

/**  Used to create AND to update the hero list. **/
void add_char_to_hero_list(struct char_data *ch);
void remove_char_from_hero_list(struct char_data *ch);
void kill_hero_list(void);

/** Inspect hero lists **/
int is_hero(struct char_data *ch);
int is_top_hero(struct char_data *ch);

#endif
