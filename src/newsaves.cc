/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/08 05:46:43 $
*  $Revision: 1.31 $
 */

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "newsaves.h"
#include "utils.h"
#include "utility.h"
#include "multiclass.h"
#include "spelltab.h"
#include "util_num.h"

/* positive extraMods makes the save easier, decreasing
   the chance of successful skill usage */

bool NewSkillSave(char_data* ch, char_data* vic,
                 int skillNo, int extraMods, long immunes) {
    double skill = 100.;	// default to a scaling factor of 1.0
    double chance;		// chance of NOT saving, ie., chance
    // of the spell or whatever succeeding

    if(GET_TRUST(ch) < GET_TRUST(vic))
        return true;
    if(GET_TRUST(ch) > GET_TRUST(vic))
        return false;

    if(IsImmune(vic, immunes))	/* if victim is immune don't bother */
        return true;		/* with anything more... */

    if(skillNo &&
       (ch->skills.empty() ||
	GET_SKILL(ch, skillNo) == 0))
        return true;		/* if they don't have the skill yet */
				/* they automatically fail */

    skill = static_cast<double>(GET_SKILL(ch, skillNo));

    // positive extra mods reduce the chance of the spell succeeding
    chance = 50. - extraMods * 5.;

    if(GET_MAX_LEVEL(ch) > GET_MAX_LEVEL(vic))
        // if the caster is higher level increase the chance of
        // success 2.5 percent per level of advantage he has (note
        // that the right side will always be positive or zero)
        chance += 2.5 * (GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(vic));
    else
        // if the caster is lower level decrease the chance of success
        // by 5 percent per level of advantage the defender has (note
        // that the right side will always be negative)
        chance += 5. * (GET_MAX_LEVEL(ch) - GET_MAX_LEVEL(vic));

    // if a skill is involved scale the chance of success by the
    // attackers level in the skill
    chance = chance * skill / 100.;

    // convert the chance of success to a chance of failure
    chance = bound(1., 100. - chance, 90.);

    // default they get one try
    int tries = 1;

    // if they're resistant they get an extra try
    if(immunes && IsResist(vic, immunes))
        tries++;

    // if they're susceptible they lose an attempt.  Note that this
    // means that a resist and a susc cancel each other out
    if(immunes && IsSusc(vic, immunes))
        tries--;

    // give them the proper number of attempts at saving
    bool succ = false;
    while(tries-- > 0)
        if (number(1,100) <= chance) {
            // if they've saved flag the momentous occasion and
            // terminate the loop.  We could just return here but
            // sometimes we want to spam the log with debugging
            // messages.
            succ = true;
            break;
        }

    return succ;
}


