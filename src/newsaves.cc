/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/01/05 01:15:18 $
*  $Revision: 1.7 $
 */

#include "config.h"

#include <stdio.h>

#include "structs.h"
#include "newsaves.h"
#include "utility.h"
#include "multiclass.h"
#include "utils.h"
#include "spelltab.h"

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */

int NewSkillSave(struct char_data* ch, struct char_data* vic,
		 int skillNo, int extraMods, long immunes)
{
    int chance, skill = 0, tries = 0;
    int	succ = FALSE;
 
    if(IsImmune(vic, immunes))	/* if victim is immune don't bother */
      return TRUE;		/* with anything more... */	
    
    if(skillNo && (!ch->skills || !(skill = ch->skills[skillNo].learned)))
      return TRUE;		/* if they don't have the skill yet */
				/* they automatically fail */

    chance = GET_MAX_LEVEL(ch) - (extraMods + GET_MAX_LEVEL(vic));
    chance = chance * 100 / 20 + 50;
    if(skillNo)
	chance = chance * ch->skills[skillNo].learned / 100;
    chance = MAX(MIN(chance, 95), 5);
    chance = 100 - chance;
    
    tries = 1;
    if(immunes && IsResist(vic, immunes))
	tries++;
    if(immunes && IsSusc(vic, immunes))
	tries--;

    while(tries-- > 0)
    {
	if (number(1,100) <= chance)
	{
	    succ = TRUE;
	    break;
	}
    }

#if 0
    print_slog("NS: %20.20s(%2d) %20.20s(%2d) %10.10s(%2d) %2d %s",
	       GET_NAME(ch), GET_MAX_LEVEL(ch),
	       GET_NAME(vic), GET_MAX_LEVEL(vic),
	       skillNo ? spell_name(skillNo) : "general",
	       skillNo ? ch->skills[skillNo].learned : 0,
	       chance, succ ? "S" : "F");
#endif

    return succ;
}


