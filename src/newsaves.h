#ifndef NEWSAVES_H
#define NEWSAVES_H

/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.6 $
 */

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
bool NewSkillSave(char_data* ch, char_data* vic,
                 int skillNo, int extraMods, long immunes);

#endif
