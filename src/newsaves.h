#ifndef NEWSAVES_H
#define NEWSAVES_H

/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.5.4.1 $
 */

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(char_data* ch, char_data* vic,
                 int skillNo, int extraMods, long immunes);

#endif
