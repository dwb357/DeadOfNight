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
*  $Date: 2002/06/12 08:32:12 $
*  $Revision: 1.7 $
************************************************************************* */

#include "structs.h"
#include "vnum.h"

/**  Used to create AND to update the hero list. **/
void add_char_to_hero_list(char_data *ch);
void remove_char_from_hero_list(char_data *ch);
void kill_hero_list(void);

/** Inspect hero lists **/
bool is_hero(char_data *ch);
bool is_top_hero(char_data *ch);

#endif
