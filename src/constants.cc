/* ************************************************************************
*  file: constants.c                                      Part of DIKUMUD *
*  Usage: For constants used by the game.                                 *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: egreen $
*  $Date: 1996/03/26 05:10:15 $
*  $Revision: 1.27 $
************************************************************************* */

#include "config.h"

#include "structs.h"
#include "limits.h"
#include "trap.h"
#include "constants.h"

const char *spell_wear_off_msg[MAX_SKILLS] =
{
    "RESERVED DB.C",
    "You feel less protected.",
    "!Teleport!",
    "You feel that the blessing bestowed on you has faded.",
    "Your clarity of vision returns.",
    "!Burning Hands!",
    "!Call Lightning",
    "You feel more independent.",
    "!Chill Touch!",
    "!Clone!",
    "!Chain Electrocution!",
    "!Control Weather!",
    "!Create Food!",
    "!Create Water!",
    "!Cure Blind!",
    "!Cure Critic!",
    "!Cure Light!",
    "You feel that the curse has faded.",
    "!Fire Wind!",
    "Your ability to detect invisibility wears off.",
    "!Frost Cloud!",
    "!Detect Poison!",
    "!Harmful Touch!",
    "!Earthquake!",
    "!Enchant Weapon!",
    "!Energy Drain!",
    "!Fireball!",
    "!Rupture!",
    "!Heal",
    "Your invisibility wears off and you feel exposed.",
    "!Implode!",
    "!Locate object!",
    "!Acid Rain!",
    "You recover from the poisoning.",
    "!Poison Gas!",
    "!Remove Curse!",
    "The white aura around your body fades.",
    "!Shocking Grasp!",
    "You feel fully rested after your involuntary sleep.",
    "Your strength seems to wain.",
    "!Summon!",
    "!Electrocute!",
    "!Word of Recall!",
    "!Remove Poison!",
    "You feel less aware of your suroundings.",
    "You feel less sneaky now.",
    "You don't feel well hidden anymore.",
    "!Steal!",
    "!Backstab!",
    "!Pick Lock!",
    "!Kick!",
    "!Bash!",
    "!Rescue!",
    "!Identify!",
    "Your ability to see in the dark wears off.",
    "!empty spell!",
    "The regenerative force surrounding you fades away.",
    "!flamestrike!",
    "!Electric Fire!",
    "You feel stronger now.",
    "!Dispel Magic!",
    "!Knock!",
    "Your perceptiveness of other beings fades.",
    "!animate dead!",
    "You feel freedom of movement.",
    "!remove paralysis!",
    "!fear!",
    "!acid blast!",
    "You feel a tightness at your throat.",
    "You feel heavier as your flying ability leaves you.",
    "!Decay!",
    "!Wind Storm!",
    "!Ice Storm!",
    "Your shield of protection flickers, and then disappears.",
    "!Vampyric Touch!",
    "!Empathic Heal!",
    "!Monsum!",
    "!Heat Metal!",
    "!Rot!",
    "Your skin loses its petrified properties.",
    "You no longer blend in with the surrounding foliage.",
    "The red glow around your body fades.",
    "!empty spell!",
    "!Cure Serious!",
    "Your fire ward wears off.",
    "!Refresh!",
    "Your cold ward wears off.",
    "!Turn!",
    "!Succor!",
    "!Create Light!",
    "!Empty Spell!",
    "!Calm!",
    "Your skin returns to normal.",
    "!Conjure Elemental!",
    "You lose your clarity of vision.",
    "!Minor Creation!",
    "You don't feel so vulnerable anymore.",
    "!Faerie Fog!",
    "!Possession!" ,
    "!Polymorph!" ,
    "!Mana!",
    "!Astral Walk!",
    "!Resurrection!",
    "!Heroes Feast!",
    "!Group Fly!",
    "Your electric ward wears off.",
    "!Web!",
    "You lose your minor tracking ability.",
    "Your major tracking ability fades away.",
    "!Disintegrate!",
    "!Lava Storm!",
    "!Knowledge!",
    "!Group Armor!",
    "!Group Detect Invis!",
    "!Group Invis!",
    "!Group Cure Light!",
    "!Golem!",
    "!Mount!",
    "!Group Waterbreath!",
    "!Group Recall!",
    "!Sunray!",
    "!Windwalk!",
    "!Moonbeam!",
    "!Goodberry!",
    "!Tree!",
    "!Ansum!",
    "!Thorn!",
    "!Creeping Doom!",
    "!Vine!",
    "!Nature Walk!",
    "spell 130 please report.",
    "Your meditative state wears off.",
    "spell 132 please report.",
    "Your adrenalin rush fades away.",
    "spell 134 please report.",
    "spell 135 please report.",
    "You fade back into visibility.",
    "spell 137 please report.",
    "spell 138 please report.",
    "Your shroud of illusion fades away.",
    "spell 140 please report.",
    "Your energy ward wears off.",
    "Your great sight abandons you.",
    "Your spell shield wears off.",
    "spell 144 please report.",
    "spell 145 please report.",
    "spell 146 please report.",
    "spell 147 please report.",
    "spell 148 please report.",
    "spell 149 please report.",
    "spell 150 please report.",
    "spell 151 please report.",
    "spell 152 please report.",
    "spell 153 please report.",
    "Your stunned state wears off.",
    "spell 155 please report.",
    "spell 156 please report.",
    "spell 157 please report.",
    "You settle back down to the ground.",
    "spell 159 please report.",
    "spell 160 please report.",
    "spell 161 please report.",
    "spell 162 please report.",
    "Your acid ward wears off.",
    "Your fists return to normal.",
    "Your arms and hands melt and shift, returning to normal.",
    "You become visible as your skin returns to normal.",
    "spell 167 please report.",
    "spell 168 please report.",
    "You return to your original form.",
    "spell 170 please report.",
    "spell 171 please report.",
    "Your armor plating returns to normal skin.",
    "spell 173 please report.",
    "You feet touch the ground as you lose your wings.",
    "Your ability to breathe underwater leaves you.",
    "You come out of deep prayer.",
    "You suddenly feel naked to the world as your defenses leave you.",
    "spell 188 please report.",
    "spell 189 please report.",
    "spell 182 please report.",
    "spell 183 please report.",
    "spell 184 please report.",
    "spell 185 please report.",
    "spell 186 please report.",
    "spell 187 please report.",
    "spell 188 please report.",
    "spell 189 please report.",
    "\n"  
    };


const int rev_dir[] = 
{
    2,
    3,
    0,
    1,	
    5,
    4
    }; 

const int TrapDir[] = 
{
    TRAP_EFF_NORTH,
    TRAP_EFF_EAST,
    TRAP_EFF_SOUTH,
    TRAP_EFF_WEST,	
    TRAP_EFF_UP,
    TRAP_EFF_DOWN
    }; 

const int movement_loss[]=
{
    1,				/* Inside     */
    2,				/* City       */
    2,				/* Field      */
    3,				/* Forest     */
    4,				/* Hills      */
    6,				/* Mountains  */
    8,				/* Swimming   */
    10,				/* Unswimable */
    2,				/* Flying     */
    20				/* Submarine  */
    };

const char *dirs[] = 
{
    "north",
    "east",
    "south",
    "west",
    "up",
    "down",
    "\n"
    };

const char *dir_desc[] =
{
  "to the north",
  "to the east",
  "to the south",
  "to the west",
  "upwards",
  "downwards"
};

const char *dir_from[] =
{
  "from the south",
  "from the west",
  "from the north",
  "from the east",
  "from below",
  "from above"
};

const char *ItemDamType[] = 
{
    "seared",
    "frozen",
    "electrified",
    "crushed",
    "corroded"
    };

const char *weekdays[7] =
{ 
    "the Day of the Moon",
    "the Day of the Bull",
    "the Day of the Deception",
    "the Day of Thunder",
    "the Day of Freedom",
    "the Day of the Great Gods",
    "the Day of the Sun" };

const char *month_name[17] =
{
    "Month of Winter",		/* 0 */
    "Month of the Winter Wolf",
    "Month of the Frost Giant",
    "Month of the Old Forces",
    "Month of the Grand Struggle",
    "Month of the Spring",
    "Month of Nature",
    "Month of Futility",
    "Month of the Dragon",
    "Month of the Sun",
    "Month of the Heat",
    "Month of the Battle",
    "Month of the Dark Shades",
    "Month of the Shadows",
    "Month of the Renegade",	/* used to be Long Shadows */
    "Month of the Ancient Darkness",
    "Month of the Great Evil"
    };

const int sharp[] =
{
    0,
    0,
    0,
    1,				/* Slashing */
    0,
    0,
    0,
    0,				/* Bludgeon */
    0,
    0,
    0,
    0				/* Pierce   */
    };

const char *where[] =
{
    "<used as light>    ",
    "<worn on finger>   ",
    "<worn on finger>   ",
    "<worn around neck> ",
    "<worn around neck> ",
    "<worn on body>     ",
    "<worn on head>     ",
    "<worn on legs>     ",
    "<worn on feet>     ",
    "<worn on hands>    ",
    "<worn on arms>     ",
    "<worn as shield>   ",
    "<worn about body>  ",
    "<worn about waist> ",
    "<worn on wrist>    ",
    "<worn on wrist>    ",
    "<held in onhand>   ",
    "<held in offhand>  ", 
    "<loaded>           ",
    "<worn on back>     ",
    "<worn on ear>      ",
    "<worn on ear>      ",
    "<worn over eyes>   "
    };

const char *drinks[]=
{
    "water",
    "beer",
    "wine",
    "ale",
    "dark ale",
    "whisky",
    "lemonade",
    "firebreather",
    "local speciality",
    "slime mold juice",
    "milk",
    "tea",
    "coffee",
    "blood",
    "salt water",
    "coca cola",
    "\n"
    };

const char *drinknames[]=
{
    "water",
    "beer",
    "wine",
    "ale",
    "ale",
    "whisky",
    "lemonade",
    "firebreather",
    "local",
    "juice",
    "milk",
    "tea",
    "coffee",
    "blood",
    "salt",
    "cola",
    "\n"
    };

/*  fire cold elec blow acid */
const int ItemSaveThrows[24][5] =
{
    {3,   1,  3,  3,  6 }, /* light */
    {10,  1,  5,  1,  10}, /* scroll */
    {5,   2,  5,  2,  10}, /* wand */
    {5,   1,  3,  1,  10}, /* staff */
    {5,   1,  3,  1,  10}, /* weapon */
    {5,   1,  3,  1,  10}, /* fire weapon */
    {5,   2,  5,  2,  10}, /* missile */
    {3,   1,  3,  1,  6 }, /* treasure */
    {3,   1,  1,  1,  6 }, /* armor */
    {6,   6,  6,  6,  6 }, /* potion */
    {10,  1,  5,  1,  10}, /* worn */
    {5,   5,  5,  5,  5 }, /* other */
    {5,   5,  5,  5,  5 }, /* trash */
    {5,   2,  5,  2,  5 }, /* trap */
    {5,   1,  3,  1,  5 }, /* container */
    {10,  1,  5,  1,  10}, /* note */
    {10,  1,  5,  1,  10}, /* drink container */
    {1,   1,  1,  1,  1 }, /* key */
    {3,   1,  3,  3,  6 }, /* food */
    {1,   1,  1,  1,  1 }, /* money */
    {5,   2,  5,  2,  10}, /* pen */
    {3,   1,  3,  3,  6 }, /* boat */
    {1,   1,  1,  1,  1 }, /* audio */
    {1,   1,  1,  1,  1 }  /* board */
};


const int drink_aff[][3] =
{
    { 0,1,10 },			/* Water    */
    { 3,2,5 },			/* beer     */
    { 5,2,5 },			/* wine     */
    { 2,2,5 },			/* ale      */
    { 1,2,5 },			/* ale      */
    { 6,1,4 },			/* Whiskey  */
    { 0,1,8 },			/* lemonade */
    { 10,0,0 },			/* firebr   */
    { 3,3,3 },			/* local    */
    { 0,4,-8 },			/* juice    */
    { 0,3,6 },
    { 0,1,6 },
    { 0,1,6 },
    { 0,2,-1 },
    { 0,1,-2 },
    { 0,1,5 },
    { 0, 0, 0}
};

const char *color_liquid[]=
{
    "clear",
    "brown",
    "clear",
    "brown",
    "dark",
    "golden",
    "red",
    "green",
    "clear",
    "light green",
    "white",
    "brown",
    "black",
    "red",
    "clear",
    "black",
    "\n"
    };

const char *fullness[] =
{
    "less than half ",
    "about half ",
    "more than half ",
    ""
    };

/* the following are used for the relative description stuff -RBB */

const char *rel_racename[] =
{
    "human",
    "elf",
    "dwarf",
    "hobbit",
    "gnome",
    "freak",
    "half elf",
    "half orc",
    "creature",
    "\n"
    };

const char *item_types[] =
{
    "UNDEFINED",
    "LIGHT",
    "SCROLL",
    "WAND",
    "STAFF",
    "WEAPON",
    "FIRE WEAPON",
    "MISSILE",
    "TREASURE",
    "ARMOR",
    "POTION",
    "WORN",
    "OTHER",
    "TRASH",
    "TRAP",
    "CONTAINER",
    "NOTE",
    "LIQUID CONTAINER",
    "KEY",
    "FOOD",
    "MONEY",
    "PEN",
    "BOAT",
    "AUDIO",
    "BOARD",
    "\n"
    };

const char *wear_bits[] =
{
    "TAKE",
    "FINGER",
    "NECK",
    "BODY",
    "HEAD",
    "LEGS",
    "FEET",
    "HANDS",
    "ARMS",
    "SHIELD",
    "ABOUT",
    "WAIST",
    "WRIST",
    "WIELD",
    "HOLD",
    "THROW",
    "LIGHT-SOURCE",
    "\n"
    };

const char *extra_bits[] =
{
    "GLOW",
    "HUM",
    "METAL",
    "MINERAL",
    "ORGANIC",
    "INVISIBLE",
    "MAGIC",
    "NODROP",
    "BLESS",
    "ANTI-GOOD",
    "ANTI-EVIL",
    "ANTI-NEUTRAL",
    "ANTI-CLERIC",
    "ANTI-MAGE",
    "ANTI-THIEF",
    "ANTI-WARRIOR",
    "BRITTLE",
    "ANTI-PALADIN",
    "ANTI-DRUID",
    "ANTI-PSIONIST",
    "ANTI-RANGER",
    "GREATER10",
    "GREATER20",
    "GREATER30",
    "GREATER40",
    "RARE",
    "RESISTANT",
    "IMMUNE",
    "GREATER50",
    "TWO-HANDED",
    "\n"
    };

const char* rest_bits[] =
{
    "!MAGE",			// 0
    "!CLERIC",
    "!WARRIOR",
    "!THIEF",
    "!PALADIN",
    "!DRUID",			// 5
    "!PSI",
    "!RANGER",
    "!SHIFTER",
    "",
    "",				// 10
    "",
    "",
    "",
    "",
    "",				// 15
    "",
    "",
    "",
    "",
    "",				// 20
    "ONLY-CLASS",
    "!MEN",
    "!WOMEN",
    ">=10",
    ">=20",
    ">=30",
    ">=40",
    ">=50",
    "!NEUTRAL",
    "!EVIL",
    "!GOOD",
    "\n"
};

const char *room_bits[] =
{
    "DARK",
    "DEATH",
    "!MOB",
    "INDOORS",
    "PEACEFUL",
    "!STEAL",
    "!OUT",
    "!MAGIC",
    "TUNNEL",
    "!IN",
    "SILENCE",
    "!PUSH",
    "IMMORT_RM",
    "GOD_RM",
    "!RECALL",
    "HOSPITAL",
    "LARGE",
    "!DEATH",
    "SACRED",
    "CIVILIZED",
    "\n"
    };


const char *exit_bits[] =
{
    "IS-DOOR",
    "CLOSED",
    "LOCKED",
    "SECRET",
    "RSLOCKED",
    "PICKPROOF",
    "CLIMB",
    "\n"
    };

const char *sector_types[] =
{
    "Inside",
    "City",
    "Field",
    "Forest",
    "Hills",
    "Mountains",
    "Water Swim",
    "Water NoSwim",
    "Air",
    "Underwater",
    "\n"
    };

const char *equipment_types[] =
{
    "",
    "Worn on right finger",
    "Worn on left finger",
    "First worn around Neck",
    "Second worn around Neck",
    "Worn on body",
    "Worn on head",
    "Worn on legs",
    "Worn on feet",
    "Worn on hands",
    "Worn on arms",
    "Worn on back",
    "Worn about body",
    "Worn around waist",
    "Worn around right wrist",
    "Worn around left wrist",
    "Wielded",
    "Held",
    "Loaded",
    "Worn on right ear",
    "Worn on left ear",
    "Worn over eyes",
    "\n"
    };

const char *affected_bits[] =
{
    "BLIND",
    "INVISIBLE",
    "REGENERATION",
    "DETECT-INVISIBLE",
    "SENSE-AURA",
    "SENSE-LIFE",
    "LIFE-PROTECTION",
    "SANCTUARY",
    "GROUP",
    "BERSERK",
    "CURSE",
    "FLYING",
    "POISON",
    "ILLUSION",
    "PARALYSIS",
    "INFRAVISION",
    "WATER-BREATH",
    "SLEEP",
    "DODGE",
    "SNEAK",
    "HIDE",
    "FEAR",
    "CHARM",
    "ANIMAL-INVIS",
    "MYSTIC-LINK",
    "TRUESIGHT",
    "SCRYING",
    "FIRESHIELD",
    "BLACKMANTLE",
    "MEDITATE",
    "GREAT-SIGHT",
    "BLADE-BARRIER",
    "\n"
    };

const char *immunity_names[] =
{
    "FIRE",
    "COLD",
    "ELECTRICITY",
    "ENERGY",
    "BLUNT",
    "PIERCE",
    "SLASH",
    "ACID",
    "POISON",
    "DRAIN",
    "SLEEP",
    "CHARM",
    "HOLD",
    "NON-MAGIC",
    "+1",
    "+2",
    "+3",
    "+4",
    "FEAR",
    "PSIONICS",
    "\n"
    };

const char *apply_types[] =
{
    "NONE",
    "STR",
    "DEX",
    "INT",
    "WIS",
    "CON",
    "SEX",
    "CLASS",
    "LEVEL",
    "AGE",
    "CHAR_WEIGHT",
    "CHAR_HEIGHT",
    "MANA",
    "HIT",
    "MOVE",
    "GOLD",
    "EXP",
    "ARMOR",
    "HITROLL",
    "DAMROLL",
    "SAVING_PARA",
    "SAVING_ROD",
    "SAVING_PETRI",
    "SAVING_BREATH",
    "SAVING_SPELL",
    "SAVING_ALL",
    "RESISTANCE",
    "SUSCEPTIBILITY",
    "IMMUNITY",
    "SPELL AFFECT",
    "WEAPON SPELL",
    "EAT SPELL",
    "BACKSTAB",
    "KICK",
    "SNEAK",
    "HIDE",
    "BASH",
    "PICK",
    "STEAL",
    "TRACK",
    "HIT-N-DAM",
    "BARE-HAND-DAM",
    "NUM-DICE",
    "SIZE-DICE",
    "ATTACK-TYPE",
    "SKILL",
    "SPEED",
    "RIDE",
    "RACE-SLAYER",
    "ALIGN-SLAYER",
    "MANA-REGEN",
    "HIT-REGEN",
    "MOVE-REGEN",
    "THIRST",
    "HUNGER",
    "DRUNK",
    "\n"
    };

const char *pc_class_types[] =
{
    "Mage",
    "Cleric",
    "Warrior",
    "Thief",
    "Paladin",
    "Druid",
    "Psionist",
    "Ranger",
    "Shifter",
    "\n"
    };

const char *action_bits[] =
{
    "SPEC",
    "SENTINEL",
    "SCAVENGER",
    "ISNPC",
    "NICE-THIEF",
    "AGGRESSIVE",
    "STAY-ZONE",
    "WIMPY",
    "ANNOYING",
    "HATEFUL",
    "AFRAID",
    "IMMORTAL",
    "UNUSED-HUNTING",
    "DEADLY",
    "POLYMORPHED",
    "META_AGG",
    "GUARDING",
    "IT",
    "P-ATTACK",
    "LIQUID",
    "SHIFTER",
    "STEED",
    "HUGE",
    "LURKER",
    "\n"
    };

const char *player_bits[] =
{
    "BRIEF",
    "CONTINUOUS",
    "COMPACT",
    "P-KILLER",
    "LOSER",
    "NOHASSLE",
    "STEALTH",
    "WIMPY",
    "THIEF",
    "ECHO",
    "DISPLAY",
    "AGGR",
    "COLOR",
    "MASK",
    "NOSHOUT",
    "BUILDER",
    "NOTELL",
    "AUTOEXIT",
    "AFK",
    "UNIMP",
    "\n"
    };
    
const char *position_types[] =
{
    "Dead",
    "Mortally wounded",
    "Incapacitated",
    "Stunned",
    "Sleeping",
    "Resting",
    "Sitting",
    "Standing",
    "\n"
    };

const char *connected_types[]	=
{
    "Playing",
    "Get Name",
    "Get Password",
    "Confirm Password",
    "Authorize",
    "MOTD",
    "IMOTD",
    "Ident",
    "\n"
    };

const int thaco[9][MAX_LEVEL + 1] =  /* [class][level] */
{   /* mage */
    { 100,35,35,35,35,35,34,34,34,34,34,33,33,33,33,33,32,32,32,32,32,
          31,31,31,31,31,30,30,30,30,30,29,29,29,29,29,28,28,28,28,28,
          27,27,27,27,27,26,26,26,26,26,25,25,25,25,25,24,24,24,24,24},
    /* cleric */
    { 100,35,35,35,35,34,34,34,34,33,33,33,33,32,32,32,32,31,31,31,31,
          30,30,30,30,29,29,29,29,28,28,28,28,27,27,27,27,26,26,26,26,
          25,25,25,25,24,24,24,24,23,23,23,23,22,22,22,22,21,21,21,21},
    /* warrior */
    { 100,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,
          15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1, 1, 1, 1,
           1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    /* thief */
    { 100,35,35,35,33,33,33,32,32,32,31,31,31,30,30,30,29,29,29,28,28,
          28,27,27,27,26,26,26,25,25,25,24,24,24,23,23,23,22,22,22,21,
          21,21,20,20,20,19,19,19,18,18,18,17,17,17,16,16,16,15,15,15},
    /* paladin */
    { 100,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,
          15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1, 1, 1, 1,
           1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    /* druid */
    { 100,35,35,35,35,34,34,34,34,33,33,33,33,32,32,32,32,31,31,31,31,
          30,30,30,30,29,29,29,29,28,28,28,28,27,27,27,27,26,26,26,26,
          25,25,25,25,24,24,24,24,23,23,23,23,22,22,22,22,21,21,21,21},
    /* psionist */
    { 100,35,35,35,35,35,34,34,34,34,34,33,33,33,33,33,32,32,32,32,32,
          31,31,31,31,31,30,30,30,30,30,29,29,29,29,29,28,28,28,28,28,
          27,27,27,27,27,26,26,26,26,26,25,25,25,25,25,24,24,24,24,24},
    /* ranger */
    { 100,35,35,34,34,33,33,32,32,31,31,30,30,29,29,28,28,27,27,26,26,
          25,25,24,24,23,23,22,22,21,21,20,20,19,19,18,18,17,17,16,16,
          14,14,13,13,12,12,11,11,10,10, 9, 9, 8, 8, 7, 7, 6, 6, 5 ,5},
    /* shifter */
    { 100,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,
          15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1, 1, 1, 1,
           1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
};

/* [ch] strength apply (all) */
const struct str_app_type str_app[MAX_STAT + 1] =
{
    {-5,  0,   0,  0 },		/* 0  */
    {-5,  0,   5,  1 },		/* 1  */
    {-5,  0,  10,  2 },
    {-3, -1,  20,  3 },		/* 3  */
    {-2, -1,  30,  4 },
    {-2, -1,  40,  5 },		/* 5  */
    {-1,  0,  50,  6 },
    { 0,  0,  60,  7 },
    { 0,  0,  70,  8 },
    { 0,  0,  80,  9 },
    { 0,  0,  90, 10 },		/* 10 */
    { 0,  0, 110, 11 },
    { 0,  0, 130, 12 },
    { 0,  0, 150, 13 },
    { 0,  0, 170, 14 },
    { 0,  0, 190, 15 },		/* 15 */
    { 0,  1, 210, 16 },
    { 1,  1, 230, 18 },
    { 1,  2, 250, 20 },		/* 18 */
    { 1,  3, 280, 22 },
    { 2,  3, 310, 24 },		/* 20 */
    { 2,  4, 340, 26 },
    { 2,  5, 370, 28 },
    { 3,  6, 400, 30 },
    { 3,  7, 320, 31 },
    { 3,  8, 360, 33 },		/* 25 */
    { 4,  9, 400, 35 },
    { 4,  10, 440, 37 },
    { 5,  11, 510, 38 },
    { 6,  12, 1250, 39 },
    { 7,  14, 1440, 40 }        /* 30 */
};

/* [dex] skillapply (thieves only) */
const struct dex_skill_type dex_app_skill[MAX_STAT + 1] =
{
    {-99,-99,-90,-99,-60},	/* 0 */
    {-90,-90,-60,-90,-50},	/* 1 */
    {-80,-80,-40,-80,-45},
    {-70,-70,-30,-70,-40},
    {-60,-60,-30,-60,-35},
    {-50,-50,-20,-50,-30},	/* 5 */
    {-40,-40,-20,-40,-25},
    {-30,-30,-15,-30,-20},
    {-20,-20,-15,-20,-15},
    {-15,-10,-10,-20,-10},
    {-10, -5,-10,-15, -5},	/* 10 */
    { -5,  0, -5,-10,  0},
    {  0,  0,  0, -5,  0},
    {  0,  0,  0,  0,  0},
    {  0,  0,  0,  0,  0},
    {  0,  0,  0,  0,  0},	/* 15 */
    {  0,  5,  0,  0,  0},
    {  5, 10,  0,  5,  5},
    { 10, 15,  5, 10, 10},
    { 15, 20, 10, 15, 15},
    { 15, 20, 10, 15, 15},	/* 20 */
    { 20, 25, 10, 15, 20},
    { 20, 25, 15, 20, 20},
    { 25, 25, 15, 20, 20},
    { 25, 30, 15, 25, 25},
    { 25, 30, 15, 25, 25},	/* 25 */
    { 30, 30, 15, 25, 25},
    { 30, 35, 15, 25, 25},
    { 30, 35, 20, 25, 25},
    { 30, 35, 20, 30, 25},
    { 30, 35, 20, 30, 30}	/* 30 */
    
};

/* [level] backstab multiplyer (thieves only) */
const byte backstab_mult[MAX_LEVEL + 1] =
{
    1,				/* 0 */
    2,				/* 1 */
    2,
    2,
    2,
    2,				/* 5 */
    2,
    2,
    3,
    3,
    3,				/* 10 */
    3,
    3,
    3,
    3,
    4,				/* 15 */
    4,
    4,
    4,
    4,
    4,				/* 20 */
    4,
    5,
    5,
    5,
    5,				/* 25 */
    5,
    5,
    5,
    6,
    6,				/* 30 */
    6,
    6,
    6,
    6,
    6,				/* 35 */
    7,
    7,
    7,
    7,
    8,				/* 40 */
    8,
    8,
    8,
    9,
    9,				/* 45 */
    9,
    10,
    10,
    10,
    12,				/* 50? */
    12,
    12,
    12,
    12,
    12,				/* 55 */
    12,
    12,
    12,
    12,
    12,				/* 60 */
    };

/* [dex] apply (all) */
const struct dex_app_type dex_app[MAX_STAT + 1] =
{
    {-7,-7, 60},		/* 0 */
    {-6,-6, 50},		/* 1 */
    {-4,-4, 50},
    {-3,-3, 40},
    {-2,-2, 30},
    {-1,-1, 20},		/* 5 */
    { 0, 0, 10},
    { 0, 0, 0},
    { 0, 0, 0},
    { 0, 0, 0},
    { 0, 0, 0},			/* 10 */
    { 0, 0, 0},
    { 0, 0, 0},
    { 0, 0, 0},
    { 0, 0, 0},
    { 0, 0,-10},		/* 15 */
    { 1, 1,-20},
    { 2, 2,-30},
    { 2, 2,-40},
    { 3, 3,-40},
    { 3, 3,-40},		/* 20 */
    { 4, 4,-50},
    { 4, 4,-50},
    { 4, 4,-50},
    { 5, 5,-60},
    { 5, 5,-60},		/* 25 */
    { 6, 6,-80},
    { 6, 6,-80},
    { 7, 7,-100},
    { 7, 7,-100},
    { 8, 8,-120}		/* 30 */
};

/* [con] apply (all) */
const struct con_app_type con_app[MAX_STAT + 1] =
{
    {-4,20},			/* 0 */
    {-3,25},			/* 1 */
    {-2,30},
    {-2,35},
    {-1,40},
    {-1,45},			/* 5 */
    {-1,50},
    { 0,55},
    { 0,60},
    { 0,65},
    { 0,70},			/* 10 */
    { 0,75},
    { 0,80},
    { 0,85},
    { 0,88},
    { 1,90},			/* 15 */
    { 2,95},
    { 3,97},
    { 3,99},
    { 4,99},
    { 5,99},			/* 20 */
    { 6,99},
    { 6,99},
    { 7,99},
    { 8,99},
    { 9,100},			/* 25 */
    { 10,100},
    { 11,100},
    { 12,100},
    { 13,100},
    { 14,100}			/* 30 */
};

/* [int] apply (all) */
const struct int_app_type int_app[MAX_STAT + 1] =
{
    { 1 },
    { 2 },				/* 1 */
    { 3 },
    { 4 },
    { 4 },
    { 5 },				/* 5 */
    { 5 },
    { 6 },
    { 6 },
    { 7 },
    { 8 },				/* 10 */
    { 9 },
    { 11 },
    { 12 },
    { 15 },
    { 17 },				/* 15 */
    { 20 },
    { 22 },
    { 25 },                         /* 18 */
    { 26 },
    { 27 },				/* 20 */
    { 28 },
    { 30 },
    { 35 },
    { 40 },
    { 45 },				/* 25 */
    { 50 },
    { 55 },
    { 60 },
    { 65 },
    { 100 }				/* 30 */
    };

/* [wis] apply (all) */
const struct wis_app_type wis_app[MAX_STAT + 1] =
{
    { 0 },				/* 0 */
    { 0 },				/* 1 */
    { 0 },
    { 0 },
    { 0 },
    { 0 },				/* 5 */
    { 1 },
    { 1 },
    { 1 },
    { 1 },
    { 1 },				/* 10 */
    { 1 },
    { 2 },
    { 2 },
    { 3 },
    { 3 },				/* 15 */
    { 3 },
    { 4 },
    { 5 },				/* 18 */
    { 6 },
    { 6 },				/* 20 */
    { 6 },
    { 6 },
    { 6 },
    { 6 },
    { 7 },				/* 25 */
    { 7 },
    { 7 },
    { 7 },
    { 7 },
    { 8 }				/* 30 */
    };

const int race_app[9][8] =
{// hum	 elf  dwa  hob  gno  lyc  
 /*  H    E    D    H    G    L   .5E  .5O     */
    {0,  -5,  20,  25,  -5,   0,   0,   30  }, // mage
    {0,  30,   0,   5,  -5,   0,  10,    5  }, // cleric
    {0,  15,  -5,  10,  30,   0,  10,  -10  }, // warrior
    {0,   5,  15,  -5,   5,   0,   5,   10  }, // thief
    {0,  25,  15,  30,  25,   0,  15,   40  }, // paladin
    {0,  -5,  20,   0,  20,   0,  -5,   20  }, // druid
    {0,  -5,  20,  20,  10,   0,  10,   30  }, // psi
    {0,  -5,  20,   5,  25,   0,  -5,    0  }, // ranger
    {0,   0,   0,   0,   0,   0,   0,    0  }  // shifter
};

const struct race_info race_info[] =
{
    //			 str int wis dex con
    {	"human",	{ 22, 22, 22, 22, 22  },
			{  3,  3,  3,  3,  3  },
			{  0,  0,  0,  0,  0  },
			{{ 160, 200, 120, 180 },
			 { 160, 200, 120, 180 },
			 { 150, 180, 100, 160 }}},
    {	"elf",		{ 20, 24, 20, 24, 22  },
			{  3,  3,  3,  3,  3  },
			{ -1, +2, -1, +2,  0  },
			{{ 160, 200, 100, 150 },
			 { 160, 200, 100, 150 },
			 { 150, 180,  80, 130 }}},
    {	"dwarf",	{ 24, 20, 22, 20, 24  },
			{  3,  3,  3,  3,  3  },
			{ +2, -1,  0, -1, +2  },
			{{ 100, 150, 120, 180 },
			 { 100, 150, 120, 180 },
			 { 100, 150, 100, 160 }}},
    {	"hobbit",	{ 20, 22, 21, 24, 23  },
			{  3,  3,  3,  3,  3  },
			{ -1,  0, -1, +3, +1  },
			{{  80, 150, 100, 160 },
			 {  80, 130, 100, 160 },
			 {  60, 110,  80, 140 }}},
    {	"gnome",	{ 22, 23, 23, 20, 22  },
			{  3,  3,  3,  3,  3  },
			{  0, +2, +2, -2,  0  },
			{{  90, 140, 110, 170 },
			 {  90, 140, 110, 170 },
			 {  70, 120,  90, 150 }}},
    {	"lycanthrope",	{ 22, 22, 22, 22, 22  },
			{  3,  3,  3,  3,  3  },
			{  0,  0,  0,  0,  0  },
			{{ 160, 200, 120, 180 },
			 { 160, 200, 120, 180 },
			 { 150, 180, 100, 160 }}},
    {	"half-elf",	{ 21, 23, 21, 23, 22  },
			{  3,  3,  3,  3,  3  },
			{ -1, +2, -1, +2,  0  },
			{{ 160, 200, 120, 180 },
			 { 160, 200, 120, 180 },
			 { 150, 180, 100, 160 }}},
    {	"half-orc",	{ 25, 19, 20, 19, 25  },
			{  3,  3,  3,  3,  3  },
			{ +3, -2, -1, -2, +3  },
			{{ 160, 200, 120, 180 },
			 { 160, 200, 120, 180 },
			 { 150, 180, 100, 160 }}},
    {	"reptilian",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"insectoid",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"avian",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"marine",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"amphibian",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"carnivore",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"herbivore",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"omnivore",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"flora",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"elemental",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"planar",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"ogre",		{ 27, 27, 27, 27, 27 },
			{  3,  3,  3,  3,  3  }},
    {	"giant",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"troll",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"orc",		{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"goblin",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"dragon",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"undead",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"underworld",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"heaven",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"Ghostly",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"drow",		{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"golem",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"enfan",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"minotaur",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"cyclops",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"mindflayer",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"gargoyle",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"skexie",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"troglodyte",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"gnoll",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"slime",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"quickling",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"patryn",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"sartan",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"tytan",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"halfbreed",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"kobold",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"rodent",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"githyanki",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }},
    {	"treant",	{ 30, 30, 30, 30, 30 },
			{  3,  3,  3,  3,  3  }},
    {	"humaan",	{ 24, 24, 24, 24, 24 },
			{  3,  3,  3,  3,  3  }}
};

const char *zone_resets[]=
{
    "No Reset",
    "Reset deserted",
    "Reset always",
    "\n"
    };

const char *zn_door_states[]=
{
    "Opened",
    "Closed",
    "Locked",
    "\n"
    };

const char *tel_types[]=
{
    "LOOK",
    "COUNT",
    "RANDOM",
    "SPIN",
    "\n"
    };

const char *contain_bits[]=
{
    "CLOSABLE",
    "PICKPROOF",
    "CLOSED",
    "LOCKED",
    "\n"
    };

const char *sex_types[]=
{
    "NEUTER",
    "MALE",
    "FEMALE",
    "\n"
    };

const char* moon_stages[] =
{
    "no moon",				// 0
    "a waxing sliver of a moon",	// 1
    "a waxing sliver of a moon",	// 2
    "a waxing sliver of a moon",	// 3
    "a waxing sliver of a moon",	// 4
    "a waxing sliver of a moon",	// 5
    "a waxing sliver of a moon",	// 6
    "a waxing sliver of a moon",	// 7
    "a waxing quarter moon",		// 8
    "a waxing gibbous moon",		// 9
    "a waxing gibbous moon",		// 10
    "a waxing gibbous moon",		// 11
    "a waxing gibbous moon",		// 12
    "a waxing gibbous moon",		// 13
    "a waxing gibbous moon",		// 14
    "a waxing gibbous moon",		// 15
    "a full moon",			// 16
    "a waning gibbous moon",		// 17
    "a waning gibbous moon",		// 18
    "a waning gibbous moon",		// 19
    "a waning gibbous moon",		// 20
    "a waning gibbous moon",		// 21
    "a waning gibbous moon",		// 22
    "a waning gibbous moon",		// 23
    "a waning quarter moon",		// 24
    "a waning sliver of a moon",	// 25
    "a waning sliver of a moon",	// 26
    "a waning sliver of a moon",	// 27
    "a waning sliver of a moon",	// 28
    "a waning sliver of a moon",	// 29
    "a waning sliver of a moon",	// 30
    "a waning sliver of a moon",	// 31
};

