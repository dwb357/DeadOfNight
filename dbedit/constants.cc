#include "constants.h"

#ifndef NULL
#define NULL 0
#endif

#define	TABLE_SIZE(name)	int name##_count = sizeof(name) / sizeof(*name)

const char *dirs[] = 
{
    "north",
    "east",
    "south",
    "west",
    "up",
    "down"
    };
TABLE_SIZE(dirs);

const char *drinknames[]=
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
    "vodka"
    };
TABLE_SIZE(drinknames);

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
    "INSTRUMENT"
    };
TABLE_SIZE(item_types);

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
    "LIGHT",
    "BACK",
    "EAR",
    "EYE",
    "HOVER"
    };
TABLE_SIZE(wear_bits);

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
    "NO-PURGE",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "BRITTLE",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "deprecated",
    "RARE",
    "RESISTANT",
    "IMMUNE",
    "deprecated",
    "TWO-HANDED",
    "PLAYER-MADE"
    };
TABLE_SIZE(extra_bits);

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
    "!BARD",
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
    "!GOOD"
};
TABLE_SIZE(rest_bits);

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
    "!SUMMON"
    };
TABLE_SIZE(room_bits);

const char *exit_bits[] =
{
    "IS-DOOR",
    "CLOSED",
    "LOCKED",
    "SECRET",
    "RSLOCKED",
    "PICKPROOF",
    "CLIMB"
    };
TABLE_SIZE(exit_bits);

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
    "Underwater"
    };
TABLE_SIZE(sector_types);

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
    "HOLY-VEIL",
    "FIRESHIELD",
    "BLACKMANTLE",
    "MEDITATE",
    "GREAT-SIGHT",
    "BLADE-BARRIER"
    };
TABLE_SIZE(affected_bits);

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
    "SHIFT"
    };
TABLE_SIZE(immunity_names);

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
    "DRUNK"
    };
TABLE_SIZE(apply_types);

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
    "INTERRUPTIBLE",
    "IMMOBILE"
    };
TABLE_SIZE(action_bits);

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
    "UNIMP"
    };
TABLE_SIZE(player_bits);
    
const char *position_types[] =
{
    "Dead",
    "Mortally wounded",
    "Incapacitated",
    "Stunned",
    "Sleeping",
    "Resting",
    "Sitting",
    "Standing"
    };
TABLE_SIZE(position_types);

const char *zone_resets[]=
{
    "No Reset",
    "Reset deserted",
    "Reset always"
    };
TABLE_SIZE(zone_resets);

const char *tel_type[]=
{
    "LOOK",
    "COUNT",
    "RANDOM",
    "SPIN"
    };
TABLE_SIZE(tel_type);

const char *contain_bits[]=
{
    "CLOSABLE",
    "PICKPROOF",
    "CLOSED",
    "LOCKED"
    };
TABLE_SIZE(contain_bits);

const char *sex_type[]=
{
    "NEUTER",
    "MALE",
    "FEMALE"
    };
TABLE_SIZE(sex_type);

const char* instrument_types[] = 
{
    "NONE",
    "WOODWIND",
    "STRING",
    "PERCUSSION",
    "PIANO"
    };
TABLE_SIZE(instrument_types);

const char* race_names[] =
{
    "HUMAN",
    "ELF",
    "DWARF",
    "HOBBIT",
    "GNOME",
    "LYCANTH",
    "HALFELF",
    "HALFORC",
    "REPTILE",
    "INSECT",
    "AVIAN",
    "MARINE",
    "AMPHIBIAN",
    "CARNIVORE",
    "HERBIVORE",
    "OMNIVORE",
    "FLORA",
    "ELEMENTAL",
    "PLANAR",
    "OGRE",
    "GIANT",
    "TROLL",
    "ORC",
    "GOBLIN",
    "DRAGON",
    "UNDEAD",
    "UNDERWORLD",
    "HEAVEN",
    "GHOST",
    "DROW",
    "GOLEM",
    "ENFAN",
    "MINOTAUR",
    "CYCLOPS",
    "MINDFLAYER",
    "GARGOYLE",
    "SKEXIE",
    "TROGLODYTE",
    "GNOLL",
    "SLIME",
    "QUICKLING",
    "PATRYN",
    "SARTAN",
    "TYTAN",
    "HALFBREED",
    "KOBOLD",
    "RODENT",
    "GITHYANKI",
    "TREANT",
    "HALFOGRE"
};
TABLE_SIZE(race_names);

