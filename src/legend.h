#ifndef LEGEND_H
#define LEGEND_H

/* ************************************************************************
*  Based on hero.h - Gareth Pearce
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:19 $
*  $Revision: 1.1.12.1 $
************************************************************************* */

#include "structs.h"
#include "vnum.h"

/**  Used to create AND to update the legend list. **/
void add_char_to_legend_list(char_data *ch);
void remove_char_from_legend_list(char_data *ch);
void kill_legend_list(void);

/*  Test if character is a legend */
bool is_legend(char_data *ch);

#endif
