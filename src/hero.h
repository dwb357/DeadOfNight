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
*  $Date: 1999/11/24 21:06:33 $
*  $Revision: 1.5.2.1 $
************************************************************************* */

#include "structs.h"
#include "vnum.h"

/**  Used to create AND to update the hero list. **/
void add_char_to_hero_list(struct char_data *ch);
void remove_char_from_hero_list(struct char_data *ch);
void kill_hero_list(void);

/** Inspect hero lists **/
int is_hero(struct char_data *ch);
int is_top_hero(struct char_data *ch);

#endif
