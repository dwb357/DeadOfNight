#ifndef NEWSAVES_H
#define NEWSAVES_H

/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 */

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(struct char_data* ch, struct char_data* vic,
		 int skillNo, int extraMods, long immunes);

#endif
