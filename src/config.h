#ifndef CONFIG_H
#define CONFIG_H

/*
 * Copr. 1995-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/09 06:55:42 $
*  $Revision: 1.29 $
 */

/*
 *  Default port to use
 */
extern int	DFLT_PORT;


/*
 *  Default database directory
 */
extern const char*	DFLT_DIR;

/*
##  To make some optimizations, you need to add things to the line above.
##  to use hash tables for rooms  (More cpu, less storage), add
*/
#define	HASH    	0

/*
##  To get rid of tracking (lower cpu)
*/
extern bool	NOTRACK;
extern int	MIN_GLOB_TRACK_LEV;

/*
##  To force new players to be authorized
*/
extern int	PLAYER_AUTH;

/*
##  To add some commands for locking out specific hosts
*/
extern bool	SITELOCK;

/*
##  To modify some commands to make item duplication near impossible:
*/
extern bool	NODUPLICATES;

/*
## from here on down is various maximum table sizes and other
## tunable constants
*/
/*
##  Site locking stuff.. written by Scot Gardner
*/
extern int	MAX_BAN_HOSTS;

/*
**  Limited item Stuff
*/
extern int	LONG_TERM_MULT;	// multiply normal rent by
// this to get long term rent

/*
##
*/
extern int	MAX_ROOMS;

/*
## limits for logging *ALL* commands
*/
extern int	LOW_LOG_ALL;
extern int	HIGH_LOG_ALL;

/*
## how to deal with damage for M_immune (immunity)
## alternatives are (0) or (dam / 4)
*/
extern bool	USE_real_immunity;

extern int	IMMUNE_DAMAGE(int dam);

/*
 * The maximum level to allow free grouping, and the maximum
 *  range to allow to group at all
 */
extern int	MAX_FREE_GROUP;
extern int	MAX_GROUP_RANGE;

/*
 * set true to take rent out of players bank account.
 */
extern bool	PLUNDER_BANK;

/*
 * how much extra to charge a player to repair a weapon
 */
extern int	SCALE_WEAPON_COST(int cost);


/*
 * whether or not to include a fancy line editor...
 */
extern bool	LINE_EDITOR;
extern const char*	LINE_EDITOR_TOPIC;

/*
 * if mobs should trigger teleport rooms too
 */
extern bool	MOBS_TRIGGER_TELEPORT;

/*
 * if objs should trigger teleport rooms too
 */
extern bool	OBJS_TRIGGER_TELEPORT;

/*
 * max_exist in .zon file indicates once pre reboot
 */
extern int	ONCE_PER_REBOOT;

/*
 * percent chance of once-per-reboot items loading each reset
 */
extern int	RANDOM_LOAD_PERCENT;
extern int	OVERLOAD_PERCENT;

/*
 * turn whod on and off
 */
extern bool	USE_whod;

/*
 * turn off imp site checks
*/
extern bool	IMP_SECURITY;

/*
 * shutdown game for high loads
 */
extern bool	lawful;

//
// how much exp can the exp command restore
//
extern experience_t MAX_EXP_REIMB;

/*
 * check for memory leaks when we shut it all down
 */
extern bool	CHECK_MEMORY_LEAKS;

/*
 * timing and game speed things
 */

extern int	TICK_WRAP_COUNT;

extern int	PLR_TICK_WRAP;

extern int	SECS_PER_REAL_MIN;
extern int	SECS_PER_REAL_HOUR;
extern int	SECS_PER_REAL_DAY;
extern int	SECS_PER_REAL_YEAR;

extern int	SECS_PER_MUD_HOUR;
extern int	SECS_PER_MUD_DAY;
extern int	SECS_PER_MUD_MONTH;
extern int	SECS_PER_MUD_YEAR;

extern int	PULSE_PER_REAL_SEC;
extern int	PULSE_PER_MUD_HOUR;

extern int	PULSE_ZONE;
extern int	PULSE_MOBILE;
extern int	PULSE_VIOLENCE;
extern int	PULSE_SOUND;

extern int	MaxSkill;
extern int	MaxSpell;
extern int	PercentWeaponSpell;
extern int	glow_brightness;
extern int	ParryLag;

extern int	OBJ_LEVEL_SLOP;

// how much gold a player can carry
extern int	CARRY_GOLD;
extern bool	HARD_CARRY_LIMIT;

// how long to blacklist names for by default
extern int	DEFAULT_BLACKLIST;

/*
 * factor by which to reduce bind damage from 3dLevel
 */
extern int	BIND_THRASH_REDUCTION_FACTOR;

/*
 * Alow players to be ressurrected while not loged in.
 */
extern bool	ALLOW_RES_NOT_PLAYING;

/*
 * Maximum Queue length for comm.cc
 */
extern int MAX_QUEUE_LENGTH;

#endif /* CONFIG_H */
