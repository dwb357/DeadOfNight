#ifndef NEWSAVES_H
#define NEWSAVES_H

/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:49 $
*  $Revision: 1.5 $
 */

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */
int NewSkillSave(char_data* ch, char_data* vic,
                 int skillNo, int extraMods, long immunes);

#endif
