/*
 * Copr. 1995-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/11 07:19:26 $
*  $Revision: 1.38 $
 */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "recept.h"

/*
 *  Default port to use
 */
int DFLT_PORT		= 5000;


/*
 *  Default database directory
 */
char* DFLT_DIR		= "lib";

/*
##  To force new players to be authorized
## 0 for no authorization
## -1 for no new characters
## 1 for authorization
*/
int AUTH_PLAYER		= 0;

/*
##  To add some commands for locking out specific hosts
*/
int SITELOCK		= 1;

/*
##  To modify some commands to make item duplication near impossible:
*/
int NODUPLICATES	= 1;

/*
## from here on down is various maximum table sizes and other
## tunable constants
*/
/*
##  Site locking stuff.. written by Scot Gardner
*/
int MAX_BAN_HOSTS	= 65;

/*
**  Limited item Stuff
*/
int LONG_TERM_MULT	= 4;	// multiply normal rent by
// this to get long term rent

/*
##  To 
*/
int NOTRACK		= 0;	// to eliminate tracking all-together
int MIN_GLOB_TRACK_LEV	= 31;	// under this can NEVER track out of zone
int MAX_ROOMS		= 10000; // max rooms to ever track

/*
## limits for logging *ALL* commands
*/
int LOW_LOG_ALL		= 0;
int HIGH_LOG_ALL	= 8;

/*
## how to deal with damage for immune (immunity)
## alternatives are (0) or (dam / 4)
*/
int USE_real_immunity	= 1;

int IMMUNE_DAMAGE(int dam) {
    return USE_real_immunity ? 0 : dam / 4;
}

/*
 * The maximum level to allow free grouping, and the maximum
 *  range to allow to group at all
 */
int MAX_FREE_GROUP	= 50;
int MAX_GROUP_RANGE	= 0;	// 0 to allow free grouping

/*
 * set 1 to take rent out of players bank account.
 */
int PLUNDER_BANK	= 0;

/*
 * how much extra to charge a player to repair a weapon
 */
int SCALE_WEAPON_COST(int cost) {
    return cost;
}


/*
 * whether or not to include a fancy line editor...
 */
int LINE_EDITOR		= 1;
char* LINE_EDITOR_TOPIC	= "lineeditor";

/*
 * if mobs should trigger teleport rooms too
 */
int MOBS_TRIGGER_TELEPORT= 1;

/*
 * if objs should trigger teleport rooms too
 */
int OBJS_TRIGGER_TELEPORT= 1;

/*
 * max_exist in .zon file indicates once pre reboot
 */
int ONCE_PER_REBOOT	= 0;

/*
 * percent chance of once-per-reboot items loading each reset
 */
int RANDOM_LOAD_PERCENT	= 20;
int OVERLOAD_PERCENT	= 5;

/*
 * turn whod on and off
 */
int USE_whod		= 0;

/*
 * turn off imp site checks 
*/
int IMP_SECURITY	= 0;

/*
 * shutdown game for high loads
 */
int lawful		= 0;

//
// how much exp can the exp command restore
//
experience_t MAX_EXP_REIMB = 100000l;

/*
 * check for memory leaks when we shut it all down
 */
int CHECK_MEMORY_LEAKS	= 1;

/*
 * maximum objects to allow in save file
 */
int MAX_OBJ_SAVE	= 50;

// how well can skills and spells be learned
int MaxSkill		= 90;
int MaxSpell		= 95;

// how frequently do weapons spells fire
int PercentWeaponSpell	= 5;

// how much light do glowing objects create
int glow_brightness	= 10;

// how long between parry attempts
int ParryLag		= PULSE_VIOLENCE;

// how close to objects level do you need to be to use it
int OBJ_LEVEL_SLOP	= 5;

/*
 * timing and game speed things, changing these can really
 *	spoil your day, so make sure you know what you're
 *	changing
 */
int TICK_WRAP_COUNT	= 3;
int PLR_TICK_WRAP	= 24;

int SECS_PER_REAL_MIN	= 60;
int SECS_PER_REAL_HOUR	= (60*SECS_PER_REAL_MIN);
int SECS_PER_REAL_DAY	= (24*SECS_PER_REAL_HOUR);
int SECS_PER_REAL_YEAR	= (365*SECS_PER_REAL_DAY);

int SECS_PER_MUD_HOUR	= 75;
int SECS_PER_MUD_DAY	= (24*SECS_PER_MUD_HOUR);
int SECS_PER_MUD_MONTH	= (35*SECS_PER_MUD_DAY);
int SECS_PER_MUD_YEAR	= (17*SECS_PER_MUD_MONTH);

int PULSE_PER_REAL_SEC	= 4;
int PULSE_PER_MUD_HOUR	= (PULSE_PER_REAL_SEC * SECS_PER_MUD_HOUR);

int PULSE_ZONE     	= PULSE_PER_MUD_HOUR;
int PULSE_MOBILE	= 10;
int PULSE_VIOLENCE	= 12;
int PULSE_SOUND		= 15;

// how much gold a player can carry
int CARRY_GOLD		= 2000000;
bool HARD_CARRY_LIMIT	= FALSE;


// how long to blacklist names for by default
int DEFAULT_BLACKLIST	= 15;

int BIND_THRASH_REDUCTION_FACTOR = 4;
int ALLOW_RES_NOT_PLAYING = 0;
int MAX_QUEUE_LENGTH = 5000;
