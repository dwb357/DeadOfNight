/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: thrytis $
*  $Date: 1995/04/29 08:09:09 $
*  $Revision: 2.30 $
 */

#ifndef NEWSAVES_H
#define NEWSAVES_H

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(struct char_data* ch, struct char_data* vic,
		 int skillNo, int extraMods, long immunes);

#endif
