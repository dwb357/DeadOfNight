#ifndef LEGEND_H
#define LEGEND_H

/* ************************************************************************
*  Based on hero.h - Gareth Pearce
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:16 $
*  $Revision: 1.6 $
************************************************************************* */

#include "structs.h"
#include "vnum.h"

/**  Used to create AND to update the legend list. **/
void add_char_to_legend_list(struct char_data *ch);
void remove_char_from_legend_list(struct char_data *ch);
void kill_legend_list(void);

/*  Test if character is a legend */
bool is_legend(struct char_data *ch);

#endif
