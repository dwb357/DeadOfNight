#ifndef __VALUES_H
#define __VALUES_H

/* ************************************************************************
 * Copyright 1995-2002 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/04/10 11:05:17 $
*  $Revision: 1.67 $
************************************************************************* */

// max level (this really should be set to 127)
#define MAX_LEVEL	127

/*
 **  Newbie authorization stuff
 */

#define NEWBIE_REQUEST 1
#define NEWBIE_START   100
#define NEWBIE_AXE     0
#define NEWBIE_CHANCES 3

/*
 **  multiclassing stuff
 */

#define MAGE_LEVEL_IND    0
#define CLERIC_LEVEL_IND  1
#define WARRIOR_LEVEL_IND 2
#define THIEF_LEVEL_IND   3
#define PALADIN_LEVEL_IND 4
#define DRUID_LEVEL_IND   5
#define PSI_LEVEL_IND     6
#define RANGER_LEVEL_IND  7
#define SHIFTER_LEVEL_IND 8
#define BARD_LEVEL_IND	  9
#define MAX_LEVEL_IND     10
#define NCLASS		  (MAX_LEVEL_IND)
#define MAX_CLASS	  16

#define FIRE_DAMAGE 1
#define COLD_DAMAGE 2
#define ELEC_DAMAGE 3
#define BLOW_DAMAGE 4
#define ACID_DAMAGE 5

#define HATE_SEX   1
#define HATE_RACE  2
#define HATE_CHAR  4
#define HATE_CLASS 8
#define HATE_EVIL  16
#define HATE_GOOD  32
#define HATE_VNUM  64

#define FEAR_SEX   1
#define FEAR_RACE  2
#define FEAR_CHAR  4
#define FEAR_CLASS 8
#define FEAR_EVIL  16
#define FEAR_GOOD  32
#define FEAR_VNUM  64

#define OP_SEX   1
#define OP_RACE  2
#define OP_CHAR  3
#define OP_CLASS 4
#define OP_EVIL  5
#define OP_GOOD  6
#define OP_VNUM  7

#define TRUST_CREATOR	1
#define TRUST_SAINT	2
#define TRUST_DEMIGOD	3
#define TRUST_LRGOD	4
#define TRUST_GOD	5
#define TRUST_GRGOD	6
#define TRUST_LORD	7
#define TRUST_IMP	8
#define MAX_TRUST	9

#define IMM_FIRE	1l
#define IMM_COLD        2l
#define IMM_ELEC        4l
#define IMM_ENERGY      8l
#define IMM_BLUNT	0x10l
#define IMM_PIERCE      0x20l
#define IMM_SLASH       0x40l
#define IMM_ACID        0x80l
#define IMM_POISON	0x100l
#define IMM_DRAIN	0x200l
#define IMM_SLEEP	0x400l
#define IMM_CHARM	0x800l
#define IMM_HOLD	0x1000l
#define IMM_NONMAG	0x2000l
#define IMM_PLUS1	0x4000l
#define IMM_PLUS2	0x8000l
#define IMM_PLUS3	0x10000l
#define IMM_PLUS4	0x20000l
#define IMM_FEAR	0x40000l
#define IMM_PSIONIC	0x80000l
#define IMM_SHIFT	0x100000l
#define IMM_SONIC	0x200000l

#define MESS_ATTACKER 		1
#define MESS_VICTIM   		2
#define MESS_ROOM     		3

/* The following defs are for skills disruption - Rob */

#define HIDE_NOISE_LIMIT	4
#define HIDE_NOISE_PENALTY	30
#define SNEAK_NOISE_LIMIT	4
#define SNEAK_NOISE_PENALTY	30
#define CAMO_NOISE_LIMIT	8
#define CAMO_NOISE_PENALTY	10
#define CAMO_GLOW_LIMIT		8
#define CAMO_GLOW_PENALTY	5
#define CHAM_NOISE_LIMIT	9
#define CHAM_NOISE_PENALTY	3
#define CHAM_GLOW_LIMIT		5
#define CHAM_GLOW_PENALTY	20

/* The following defs are for obj_data  */

/* For 'type_flag' */

#define ITEM_LIGHT      	1
#define ITEM_SCROLL     	2
#define ITEM_WAND       	3
#define ITEM_STAFF      	4
#define ITEM_WEAPON     	5
#define ITEM_FIREWEAPON 	6
#define ITEM_MISSILE    	7
#define ITEM_TREASURE   	8
#define ITEM_ARMOR      	9
#define ITEM_POTION    		10
#define ITEM_WORN      		11
#define ITEM_OTHER     		12
#define ITEM_TRASH     		13
#define ITEM_TRAP      		14
#define ITEM_CONTAINER 		15
#define ITEM_NOTE      		16
#define ITEM_DRINKCON  		17
#define ITEM_KEY       		18
#define ITEM_FOOD      		19
#define ITEM_MONEY     		20
#define ITEM_PEN       		21
#define ITEM_BOAT      		22
#define ITEM_AUDIO     		23
#define ITEM_BOARD     		24
#define ITEM_INSTRUMENT		25

/* Bitvector For 'wear_flags' */

#define ITEM_TAKE		1l
#define ITEM_WEAR_FINGER	2l
#define ITEM_WEAR_NECK		4l
#define ITEM_WEAR_BODY		8l
#define ITEM_WEAR_HEAD		16l
#define ITEM_WEAR_LEGS		32l
#define ITEM_WEAR_FEET		64l
#define ITEM_WEAR_HANDS		128l
#define ITEM_WEAR_ARMS		256l
#define ITEM_WEAR_ABOUT		1024l
#define ITEM_WEAR_WAIST		2048l
#define ITEM_WEAR_WRIST		4096l
#define ITEM_WEAR_ONHAND	8192l
#define ITEM_WEAR_OFFHAND	16384l
#define ITEM_THROW		32768l
#define ITEM_WEAR_BACK		131072l
#define ITEM_WEAR_EAR		262144l
#define ITEM_WEAR_EYE		524288l
#define ITEM_WEAR_HOVER		1048576l

/* Bitvector for 'extra_flags' */

#define ITEM_GLOW		(1l<<0)
#define ITEM_HUM		(1l<<1)
#define ITEM_METAL		(1l<<2)  /* undefined...  */
#define ITEM_MINERAL		(1l<<3)  /* undefined?    */
#define ITEM_ORGANIC		(1l<<4) /* undefined?    */
#define ITEM_INVISIBLE		(1l<<5)
#define ITEM_MAGIC		(1l<<6)
#define ITEM_NODROP		(1l<<7)
#define ITEM_BLESS		(1l<<8)
#define ITEM_NOPURGE		(1l<<9)
#define ITEM_BRITTLE		(1l<<16)
				/* weapons that break after 1 hit */
				/* armor that breaks when hit?    */
#define ITEM_RARE		(1l<<25)
#define ITEM_RESISTANT		(1l<<26)
#define ITEM_IMMUNE		(1l<<27)
#define ITEM_NO_LOCATE		(1l<<28)
#define ITEM_TWO_HANDED		(1l<<29)
#define ITEM_PLAYER_MADE	(1l<<30)
				// don't update stats, they were level-based

// restrictions
#define REST_ANTI_MAGE	   (1l << MAGE_LEVEL_IND)
#define REST_ANTI_CLERIC   (1l << CLERIC_LEVEL_IND)
#define REST_ANTI_WARRIOR  (1l << WARRIOR_LEVEL_IND)
#define REST_ANTI_THIEF    (1l << THIEF_LEVEL_IND)
#define REST_ANTI_PALADIN  (1l << PALADIN_LEVEL_IND)
#define REST_ANTI_DRUID    (1l << DRUID_LEVEL_IND)
#define REST_ANTI_PSI      (1l << PSI_LEVEL_IND)
#define REST_ANTI_RANGER   (1l << RANGER_LEVEL_IND)
#define REST_ANTI_SHIFTER  (1l << SHIFTER_LEVEL_IND)
#define REST_ANTI_BARD     (1l << BARD_LEVEL_IND)
// gap here alocate additional restrictions from top down, leaving
//	further class restrictions to come up from bottom
#define REST_ONLY_CLASS	   (1l << 21)
#define REST_ANTI_MEN	   (1l << 22)
#define REST_ANTI_WOMEN	   (1l << 23)
#define REST_GREATER10	   (1l << 24)
#define REST_GREATER20	   (1l << 25)
#define REST_GREATER30	   (1l << 26)
#define REST_GREATER40	   (1l << 27)
#define REST_GREATER50	   (1l << 28)
#define REST_ANTI_NEUTRAL  (1l << 29)
#define REST_ANTI_EVIL	   (1l << 30)
#define REST_ANTI_GOOD	   (1l << 31)


/* Some different kind of liquids */
#define LIQ_WATER      0
#define LIQ_BEER       1
#define LIQ_WINE       2
#define LIQ_ALE        3
#define LIQ_DARKALE    4
#define LIQ_WHISKY     5
#define LIQ_LEMONADE   6
#define LIQ_FIREBRT    7
#define LIQ_LOCALSPC   8
#define LIQ_SLIME      9
#define LIQ_MILK       10
#define LIQ_TEA        11
#define LIQ_COFFE      12
#define LIQ_BLOOD      13
#define LIQ_SALTWATER  14
#define LIQ_COKE       15
#define LIQ_VODKA      16

/* special addition for drinks */
#define DRINK_POISON  (1<<0)
#define DRINK_PERM    (1<<1)


/* for containers  - value[1] */

#define CONT_CLOSEABLE      1
#define CONT_PICKPROOF      2
#define CONT_CLOSED         4
#define CONT_LOCKED         8
#define CONT_POISONED      (1<<28)
#define CONT_COLDBLOOD     (1<<29)
#define CONT_BADBLOOD      (1<<30)
#define CONT_BLOODLESS     (1<<31)

/* The following defs are for room_data  */

#define NOWHERE    -1		// nil reference for room-database
#define AUTO_RENT  -2		// other special room, for auto-renting
#define CRASH_RENT -3		// saved by the panic saver

/* Bitvector For 'room_flags' */

#define DARK			1l
#define DEATH			2l
#define NO_MOB			4l
#define INDOORS			8l
#define PEACEFUL		16l		/* No fighting */
#define NOSTEAL			32l		/* No Thieving */
#define NO_TRAVEL_OUT		64l		/* no summoning */
#define NO_MAGIC		128l
#define TUNNEL			256l		/* ? */
#define NO_TRAVEL_IN		512l
#define SILENCE			1024l
#define NO_PUSH			2048l
#define IMMORT_RM		4096l
#define GOD_RM			8192l
#define NO_RECALL		16384l
#define	HOSPITAL		32768l
#define LARGE_RM		(1l << 16)
#define NO_DEATH		(1l << 17)
#define SACRED			(1l << 18)
#define CIVILIZED		(1l << 19)
#define NO_SUMMON		(1l << 20)

/* For 'dir_option' */

#define NORTH          0
#define EAST           1
#define SOUTH          2
#define WEST           3
#define UP             4
#define DOWN           5

#define EX_ISDOOR		1l
#define EX_CLOSED		2l
#define EX_LOCKED		4l
#define EX_SECRET		8l
#define EX_RSLOCKED		16l
#define EX_PICKPROOF		32l
#define EX_CLIMB		64l

/* For 'Sector types' */

#define SECT_INSIDE          0
#define SECT_CITY            1
#define SECT_FIELD           2
#define SECT_FOREST          3
#define SECT_HILLS           4
#define SECT_MOUNTAIN        5
#define SECT_WATER_SWIM      6
#define SECT_WATER_NOSWIM    7
#define SECT_AIR             8
#define SECT_UNDERWATER      9
#define SECT_DESERT          10

#define TELE_LOOK		1l
#define TELE_COUNT		2l
#define TELE_RANDOM		4l
#define TELE_SPIN		8l

/* For 'equipment' */

#define WEAR_FINGER_R   1
#define WEAR_FINGER_L   2
#define WEAR_NECK_1     3
#define WEAR_NECK_2     4
#define WEAR_BODY       5
#define WEAR_HEAD       6
#define WEAR_LEGS       7
#define WEAR_FEET       8
#define WEAR_HANDS      9
#define WEAR_ARMS      10
#define WEAR_BACK      11
#define WEAR_ABOUT     12
#define WEAR_WAIST     13
#define WEAR_WRIST_R   14
#define WEAR_WRIST_L   15
#define	WEAR_ONHAND    16
#define	WEAR_OFFHAND   17
#define LOADED         18
#define WEAR_EAR_R     19
#define WEAR_EAR_L     20
#define WEAR_EYES      21
#define WEAR_HOVER     22
#define MAX_WEAR       23

/* Predifined  conditions */
#define DRUNK        0
#define FULL         1
#define THIRST       2

/* Bitvector for 'affected_by' */
#define AFF_BLIND		0x00000001l
#define AFF_INVISIBLE		0x00000002l
#define AFF_REGENERATE		0x00000004l
#define AFF_DETECT_INVISIBLE	0x00000008l
#define AFF_SENSE_AURA		0x00000010l
#define AFF_SENSE_LIFE		0x00000020l
#define AFF_LIFE_PROT		0x00000040l
#define AFF_SANCTUARY		0x00000080l
#define AFF_GROUP		0x00000100l
#define AFF_BERSERK		0x00000200l
#define AFF_CURSE		0x00000400l
#define AFF_FLYING		0x00000800l
#define AFF_POISON		0x00001000l
#define AFF_ILLUSION		0x00002000l
#define AFF_PARALYSIS		0x00004000l
#define AFF_INFRAVISION		0x00008000l
#define AFF_WATERBREATH		0x00010000l
#define AFF_SLEEP		0x00020000l
#define AFF_DODGE		0x00040000l
#define AFF_SNEAK		0x00080000l
#define AFF_HIDE		0x00100000l
#define AFF_SILENCE		0x00200000l
#define AFF_CHARM		0x00400000l
#define AFF_ANIMAL_INVIS	0x00800000l	// UNIMPL
#define AFF_MASQUERADE		0x01000000l
#define AFF_TRUE_SIGHT		0x02000000l
#define AFF_HOLY_VEIL		0x04000000l
#define AFF_FIRESHIELD		0x08000000l
#define AFF_FREEACTION		0x10000000l
#define AFF_MEDITATE		0x20000000l
#define AFF_GREAT_SIGHT		0x40000000l
#define AFF_DANCING		0x80000000l

/* modifiers to char's abilities */

#define APPLY_LAST	      (-1)
#define APPLY_NONE              0
#define APPLY_STR               1
#define APPLY_DEX               2
#define APPLY_INT               3
#define APPLY_WIS               4
#define APPLY_CON               5
#define APPLY_SEX               6
#define APPLY_CLASS             7
#define APPLY_LEVEL             8
#define APPLY_AGE               9
#define APPLY_CHAR_WEIGHT      10
#define APPLY_CHAR_HEIGHT      11
#define APPLY_MANA             12
#define APPLY_HIT              13
#define APPLY_MOVE             14
#define APPLY_GOLD             15
#define APPLY_EXP              16
#define APPLY_AC               17
#define APPLY_ARMOR            17
#define APPLY_HITROLL          18
#define APPLY_DAMROLL          19
#define APPLY_SAVING_PARA      20
#define APPLY_SAVING_ROD       21
#define APPLY_SAVING_PETRI     22
#define APPLY_SAVING_BREATH    23
#define APPLY_SAVING_SPELL     24
#define APPLY_SAVE_ALL         25
#define APPLY_RESIST           26
#define APPLY_SUSC             27
#define APPLY_IMMUNE           28
#define APPLY_SPELL            29
#define APPLY_WEAPON_SPELL     30
#define APPLY_EAT_SPELL        31
#define APPLY_BACKSTAB         32
#define APPLY_KICK             33
#define APPLY_SNEAK            34
#define APPLY_HIDE             35
#define APPLY_BASH             36
#define APPLY_PICK             37
#define APPLY_STEAL            38
#define APPLY_TRACK            39
#define APPLY_HITNDAM          40
#define APPLY_BHD              41
#define APPLY_NUM_DICE         42
#define APPLY_SIZE_DICE        43
#define APPLY_ATTACK_TYPE      44
#define APPLY_SKILL	       45
#define APPLY_SPEED	       46
#define APPLY_RIDE             47
#define APPLY_RACE_SLAYER      48
#define APPLY_ALIGN_SLAYER     49
#define APPLY_MANA_REGEN       50
#define APPLY_HIT_REGEN        51
#define APPLY_MOVE_REGEN       52
#define APPLY_THIRST           53
#define APPLY_HUNGER           54
#define APPLY_DRUNK	       55
#define APPLY_LIGHT            56
#define APPLY_RACIAL_WEAPON    57
#define APPLY_BIGGEST          APPLY_RACIAL_WEAPON

/* 'class' for PC's */
#define CLASS_MAGIC_USER		1l
#define CLASS_CLERIC			2l
#define CLASS_WARRIOR			4l
#define CLASS_THIEF			8l
#define CLASS_PALADIN			0x10l
#define CLASS_DRUID			0x20l
#define CLASS_PSI			0x40l
#define CLASS_RANGER			0x80l
#define CLASS_SHIFTER			0x100l
#define CLASS_BARD			0x200l
#define CLASS_MASK			0x3ffl

/* sex */
#define SEX_NEUTRAL   0
#define SEX_MALE      1
#define SEX_FEMALE    2

/* positions */
#define POSITION_DEAD		0
#define POSITION_MORTALLYW	1
#define POSITION_INCAP		2
#define POSITION_STUNNED	3
#define POSITION_SLEEPING	4
#define POSITION_RESTING	5
#define POSITION_SITTING	6
#define POSITION_STANDING	7

// only used for command bit masks
#define PS_POSITION_BUSY       27
#define PS_POSITION_DANCING    28
#define	PS_POSITION_ACTING     29
#define PS_POSITION_MOUNTED    30
#define PS_POSITION_FIGHTING   31


/* for mobile actions: mob_act */
#define ACT_IDLE       (1l << 0)  /* special routine gets idle time          */
#define ACT_SENTINEL   (1l << 1)  /* this mobile not to be moved             */
#define ACT_SCAVENGER  (1l << 2)  /* pick up stuff lying around              */
#define ACT_ISNPC      (1l << 3)  /* This bit is set for use with IS_NPC()   */
#define ACT_NICE_THIEF (1l << 4)  /* Set if a thief should NOT be kiled     */
#define ACT_AGGRESSIVE (1l << 5)  /* Set if automatic attack on NPC's        */
#define ACT_STAY_ZONE  (1l << 6)  /* MOB Must stay inside its own zone       */
#define ACT_WIMPY      (1l << 7)  /* MOB Will flee when injured, and if      */
			       /* aggressive only attack sleeping players */
#define ACT_ANNOYING   (1l << 8)  /* MOB is so utterly irritating that other */
			       /* monsters will attack it...              */
#define ACT_HATEFUL    (1l << 9)  /* MOB will attack a PC or NPC matching a  */
			       /* specified name                          */
#define ACT_AFRAID    (1l << 10)  /* MOB is afraid of a certain PC or NPC,   */
			       /* and will always run away ....           */
#define ACT_IMMORTAL  (1l << 11)  /* MOB is a natural event, can't be kiled  */
#define ACT_ILLUSION  (1l << 12)  /* used to be ACT_HUNTING */
#define ACT_DEADLY    (1l << 13)  /* MOB has deadly poison                   */
#define ACT_POLYSELF  (1l << 14)  /* MOB is a polymorphed person             */
#define ACT_META_AGG  (1l << 15)  /* MOB is _very_ aggressive                */
#define ACT_GUARDIAN  (1l << 16)  /* MOB will guard master                   */
#define ACT_IT        (1l << 17)  /* this player is IT                       */
#define ACT_PATTACK   (1l << 18)  /* initiated player combat                 */
#define ACT_LIQUID    (1l << 19)  /* is in liquid form                       */
#define ACT_SHIFTER   (1l << 20)  /* is a shapeshifter                       */
#define ACT_STEED     (1l << 21)  /* MOB can be used as a mount              */
#define ACT_HUGE      (1l << 22)  /* too big to go indoors                   */
#define ACT_LURKER    (1l << 23)  /* not actually in the room		  */
#define ACT_INTER     (1l << 24)  // hitting us stops action
#define ACT_IMMOBILE  (1l << 25)  /* we don't move for NOBODY */
#define ACT_TRAILING  (1l << 26)  // trailing, not following
#define ACT_CONCEN    (1l << 27)  // concentrating, limit action selection
#define ACT_SWINDLER  (1l << 28)	// been caught swindling lately?
#define ACT_BLOODLESS (1l << 29) // mob has no blood

/* For players : const FLAGS */
#define PLR_BRIEF     (1l << 0)
#define PLR_CONTINUOUS (1l << 1)  /* don't page output... */
#define PLR_COMPACT   (1l << 2)
#define PLR_PKILLER   (1l << 3)   /* player has pkilled */
#define PLR_LOSER     (1l << 4)	/* player can be killed at will w/no flag */
#define PLR_NOHASSLE  (1l << 5) /* char won't be attacked by aggressives.      */
#define PLR_STEALTH   (1l << 6) /* char won't be announced in a variety of situations */
#define PLR_WIMPY     (1l << 7)
#define PLR_THIEF     (1l << 8)	/* player has stolen from other players */
#define PLR_ECHO      (1l << 9) /* Messages (tells, shout,etc) echo back */
#define PLR_DISPLAY   (1l << 10)/* chnages prompt to hp,mana,move being showed */
#define PLR_AGGR      (1l << 11)/* makes the player aggr to aggr mobs */
#define PLR_COLOR     (1l << 12) /* ANSI color mode */
// #define PLR_MASK      (1l << 13) /* immortal is masked to players */
#define PLR_NOSHOUT   (1l << 14)/* the player is not allowed to shout */
#define PLR_BUILDER   (1l << 15)	/* the player is a builder */
#define PLR_NOTELL    (1l << 16) /* the player won't receive ANY tells */
#define PLR_AUTOEXIT  (1l << 17) /* the player will see visible exits */
#define PLR_AFK       (1l << 18) /* for the AFK code */
#define PLR_LOGALL    (1l << 19) /* log all commands by player */
#define PLR_LEGEND    (1l << 20) /* player is a legend */
#define PLR_NOTITLE   (1l << 21) /* player is not allowed to set title/name*/
#define PLR_UID_WHERE (1l << 22) /* player will (or not) see uid's in 'where'*/
#define PLR_ANON      (1l << 23) // player does not wish to be
				     // shown in hero list (or who?)
#define PLR_DEFAULT_ISAY (1l << 24) // player wants isay to be default

/* These are for the deletion flag of a character */
#define DELETE        1
#define PROTECT       2
#define HOUSED        4

/* How much light is in the land ? */

#define SUN_DARK	0
#define SUN_RISE	1
#define SUN_LIGHT	2
#define SUN_SET		3
#define MOON_SET	4
#define MOON_RISE	5

/* And how is the sky ? */

#define SKY_CLOUDLESS	0
#define SKY_CLOUDY	1
#define SKY_RAINING	2
#define SKY_LIGHTNING	3

/* modes of connectedness */
#define CON_DISCONNECT	-1
#define CON_PLAYING	0
#define CON_NAME	1
#define CON_PASSWORD	2
#define CON_CONFIRM	3
#define	CON_AUTH	4
#define	CON_MOTD	5
#define	CON_IMOTD	6
#define CON_IDENTD	7
#define CON_RECONNECT	8	// really this one's fake...
#define CON_GREETING	9

/* god commands */
#define GCMD_CMDSET 	(1ll << 1) //gcmd_1="1"
#define GCMD_BASIC 	(1ll << 2)
#define GCMD_BASIC2	(1ll << 3)
#define GCMD_ADVANCE 	(1ll << 4)
#define GCMD_ALLOW 	(1ll << 5)
#define GCMD_CSOCKET 	(1ll << 6)
#define GCMD_DEBUG 	(1ll << 7)
#define GCMD_DIR	(1ll << 8)
#define GCMD_EDIT 	(1ll << 9)
#define GCMD_EXP 	(1ll << 10)
#define GCMD_FORCE 	(1ll << 11)
#define GCMD_FREEZE 	(1ll << 12)
#define GCMD_IMP 	(1ll << 13)
#define GCMD_INSTAZONE 	(1ll << 14)
#define GCMD_JUDGE 	(1ll << 15)
#define GCMD_LOAD 	(1ll << 16)
#define GCMD_OSET 	(1ll << 17)
#define GCMD_PROC 	(1ll << 18)
#define GCMD_PURGE 	(1ll << 19)
#define GCMD_REIMB 	(1ll << 20)
#define GCMD_REROLL 	(1ll << 21)
#define GCMD_RESTORE 	(1ll << 22)
#define GCMD_RSAVE 	(1ll << 23)
#define GCMD_SET 	(1ll << 24)
#define GCMD_SHUTDOWN 	(1ll << 25)
#define GCMD_SLAY 	(1ll << 26)
#define GCMD_SNOOP 	(1ll << 27)
#define GCMD_STRING 	(1ll << 28)
#define GCMD_SWITCH 	(1ll << 29)
#define GCMD_SYSTEM 	(1ll << 30) //gcmd_1="1073741824"
#define GCMD_TRANSFER 	(1ll << 31) //gcmd_2="1"
#define GCMD_VIEWFILE 	(1ll << 32)
#define GCMD_WIZLOCK 	(1ll << 33)
#define GCMD_ZRESET 	(1ll << 34)
#define GCMD_JAVA	(1ll << 35)

/* song flags */
#define	SONG_CONCENTRATE	1	// can't do anything else
#define	SONG_INTERRUPTIBLE	2	// broken by attacks
#define SONG_IMMOBILE		4	// can't move while singing
#define SONG_REPEAT		8	// song repeats endlessly
#define SONG_INSTRUMENT		16	// song requires accompaniment

// types of instruments
#define INSTRUMENT_ANY		0
#define INSTRUMENT_STRING	1
#define INSTRUMENT_WOODWIND	2
#define INSTRUMENT_BRASS	3
#define INSTRUMENT_PERCUSSION	4

/* data type (game_data) */
#define DATATYPE_OBJ	'o'
#define DATATYPE_CHAR	'c'
#define DATATYPE_ROOM	'r'
#define DATATYPE_DESC   'd'

/* data files used by the game system */
#define WORLD_FILE        "tinyworld.wld" /* room definitions           */
#define MOB_FILE          "tinyworld.mob" /* monster prototypes         */
#define OBJ_FILE          "tinyworld.obj" /* object prototypes          */
#define ZONE_FILE         "tinyworld.zon" /* zone defs & command tables */
#define CREDITS_FILE      "credits"       /* for the 'credits' command  */
#define NEWS_FILE         "news"          /* for the 'news' command     */
#define POLICY_FILE	  "policy"	  /* for the 'policy' command   */
#define MOTD_FILE         "motd"          /* messages of today          */
#define IMOTD_FILE        "immmotd"	  /* messages of today          */
#define PLAYER_DIR	  "players.d"	  /* directory of saved players */
#define PLAYER_FILE       "players"       /* the player database        */
#define TIME_FILE         "time"          /* game calendar information  */
#define IDEA_FILE         "ideas"         /* for the 'idea'-command     */
#define TYPO_FILE         "typos"         /*         'typo'             */
#define BUG_FILE          "bugs"          /*         'bug'              */
#define MESS_FILE         "messages"      /* damage message             */
#define SOCMESS_FILE      "actions"       /* messgs for social acts     */
#define HELP_KWRD_FILE    "help_table"    /* for HELP <keywrd>          */
#define HELP_PAGE_FILE    "help"          /* for HELP <CR>              */
#define INFO_FILE         "info"          /* for INFO                   */
#define WIZLIST_FILE      "wizlist"       /* for WIZLIST                */
#define POSEMESS_FILE     "poses"         /* for 'pose'-command         */
#define BAN_FILE          "ban.list"      /* to save wizlock list       */
#define GREETING	  "greeting"	  /* connection banner		*/
#define	SONG_FILE	  "songs"	  /* bardic songs and lyrics    */
#define CLAN_FILE	  "clan"	  /* clan definitions		*/

#define XML_PUBID	"-//dead.greenwing.com//Area File 1.0//EN"
#define XML_SYSID	"DeadOfNight.dtd"

#define GUILD_PUBID	"-//dead.greenwing.com//Guild List 1.0//EN"
#define GUILD_SYSID	"guildlist.dtd"

#define AREAS_PUBID	"-//dead.greenwing.com//Area List 1.0//EN"
#define AREAS_SYSID	"arealist.dtd"
#define AREA_LIST_FILE  "arealist.xml"

#define WEAPON_SMITE	0
#define WEAPON_STAB	1
#define WEAPON_WHIP	2
#define WEAPON_SLASH	3
#define WEAPON_SMASH	4
#define WEAPON_CLEAVE	5
#define WEAPON_CRUSH	6
#define WEAPON_BLUDGEON	7
#define WEAPON_CLAW	8
#define WEAPON_BITE	9
#define WEAPON_STING	10
#define WEAPON_PIERCE	11
#define WEAPON_RANGED	12
#define WEAPON_SPEAR	13
#define WEAPON_HIT	14

// formerly in cmdtab.h
#define	whDead		(1 << POSITION_DEAD)
#define	whMortal	(1 << POSITION_MORTALLYW)
#define whIncap		(1 << POSITION_INCAP)
#define whStunned	(1 << POSITION_STUNNED)
#define whSleeping	(1 << POSITION_SLEEPING)
#define whResting	(1 << POSITION_RESTING)
#define whSitting	(1 << POSITION_SITTING)
#define whStanding	(1 << POSITION_STANDING)

#define whBusy		(1 << PS_POSITION_BUSY)
#define whDancing	(1 << PS_POSITION_DANCING)
#define whActing	(1 << PS_POSITION_ACTING)
#define whMounted	(1 << PS_POSITION_MOUNTED)
#define	whFighting	(1 << PS_POSITION_FIGHTING)

/* define a few common abbreviations */
#define WHILE_DEAD	(~whActing)
#define WHILE_AWAKE	(whResting | whSitting | whStanding | \
			 whMounted | whFighting | whDancing | whBusy)
#define WHILE_SLEEPING	(whSleeping | whResting | whSitting | whStanding)
#define WHILE_RESTING	(whResting | whSitting | whStanding)
#define WHILE_SITTING	(whSitting | whStanding)
#define	WHILE_STANDING	(whStanding)


#define SPELL_TYPE_SPELL   0
#define SPELL_TYPE_POTION  1
#define SPELL_TYPE_WAND    2
#define SPELL_TYPE_STAFF   3
#define SPELL_TYPE_SCROLL  4
#define SPELL_TYPE_SKILL   5
#define SPELL_TYPE_SONG	   6

#define DEATH_NORMAL		0
#define DEATH_SUN		1
#define DEATH_SACRED		2
#define DEATH_EARTHQUAKE	3
#define DEATH_GOD_PROT		4
#endif
