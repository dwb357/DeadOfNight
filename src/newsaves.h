/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
 */

#ifndef NEWSAVES_H
#define NEWSAVES_H

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(struct char_data* ch, struct char_data* vic,
		 int skillNo, int extraMods, long immunes);

#endif
