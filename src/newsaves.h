/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:35 $
*  $Revision: 1.2.10.1 $
 */

#ifndef NEWSAVES_H
#define NEWSAVES_H

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(struct char_data* ch, struct char_data* vic,
		 int skillNo, int extraMods, long immunes);

#endif
