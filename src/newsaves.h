#ifndef NEWSAVES_H
#define NEWSAVES_H

/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.4 $
 */

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(struct char_data* ch, struct char_data* vic,
                 int skillNo, int extraMods, long immunes);

#endif
