#ifndef CGUILDMEMBER_H
#define CGUILDMEMBER_H

/* ************************************************************************
*  file: hero.h , Herolist(s).
*  Usage: Creating/Maintaining/Inspecting herolists.                      *
*
* Copyright (C) Paul Cole  1994
* Copyright 1996 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

#include "structs.h"
#include "vnum.h"

/**  Used to create AND to update the hero list. **/
void add_char_to_clan_member_list(char_data *ch);
void remove_char_from_clan_member_list(char_data *ch);
void kill_clan_member_list(void);
void doClanList(char_data* ch);

#endif
