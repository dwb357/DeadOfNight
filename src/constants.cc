/* ************************************************************************
*  file: constants.c                                      Part of DIKUMUD *
*  Usage: For constants used by the game.                                 *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1995-9 - David W. Berry - All Rights Reserved
*
*  $Author: sedmonds $
*  $Date: 2002/01/02 05:15:55 $
*  $Revision: 1.85 $
************************************************************************* */

#include "config.h"

#include "structs.h"
#include "trap.h"
#include "constants.h"
#include "values.h"
#include "race.h"
#include "spells.h"

const char *spell_wear_off_msg[MAX_SKILLS] = {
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
            "Your strength seems to wane.",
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
            "You free your self from the slimy web.",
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
            "The breeze supporting you fails and allows you to float to the ground.",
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
            "Your adrenaline rush fades away.",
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
            "spell 154 please report.",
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
            "spell 178 please report.",
            "spell 179 please report.",
            "spell 180 please report.",
            "spell 181 please report.",
            "spell 182 please report.",
            "spell 183 please report.",
            "You no longer feel quite as daring.",
            "spell 185 please report.",
            "spell 186 please report.",
            "spell 187 please report.",
            "spell 188 please report.",
            "spell 189 please report.",
            "spell 190 please report.",				// 190
            "spell 191 please report.",
            "spell 192 please report.",
            "spell 193 please report.",
            "spell 194 please report.",
            "Your veil of holy light subsides.",
            "spell 196 please report.",
            "spell 197 please report.",
            "Your nerves calm as you slow down.",
            "The feeling of being encased in jello subsides.",
            "!CLIMB!",						// 200
            "!DIRT!",
            "!APPRAISE!",
            "!SLEIGHT!",
            "!SPY!",
            "!TRAIL!",						// 205
            "FORGE",
            "REPAIR",
            "CHARGE",
            "PLAY",
            "TUNE",						// 210
            "INSTRUMENT",
            "ACAPPELLA",
            "LORE",
            "RIDDLE",
            "You calm down and regain your sense of proportion.", // 215
            "JUGGLE",
            "SWINDLE",
            "HARMONY",
            "DANCE",
            "RETURN",						// 220
            "WABBIT",
            "You feel less observant.",
            "HIHO",
            "SANDMAN",
            "ERIK",						// 225
            "DRINK",
            "HOME",
            "You feel strangely exposed.",
            "ANGEL",
            "The fog in your mouth dissipates.",		// 230
            "You suddenly feel more vulnerable.",
            "You lose the blessings of a bard.",
            "BANSHEE",
            "BRAIN_DAMAGE",
            "You realize you've been manipulated!",		// 235
            "You stop dancing.",
        };


const int rev_dir[] = {
                          2,
                          3,
                          0,
                          1,
                          5,
                          4
                      };

const int TrapDir[] = {
                          TRAP_EFF_NORTH,
                          TRAP_EFF_EAST,
                          TRAP_EFF_SOUTH,
                          TRAP_EFF_WEST,
                          TRAP_EFF_UP,
                          TRAP_EFF_DOWN
                      };

const int movement_loss[]= {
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

const char *dirs[] = {
                         "north",
                         "east",
                         "south",
                         "west",
                         "up",
                         "down",
                         "\n"
                     };

const char *dir_desc[] = {
                             "to the north",
                             "to the east",
                             "to the south",
                             "to the west",
                             "upwards",
                             "downwards"
                         };

const char *dir_from[] = {
                             "from the south",
                             "from the west",
                             "from the north",
                             "from the east",
                             "from below",
                             "from above"
                         };

const char *ItemDamType[] = {
                                "seared",
                                "frozen",
                                "electrified",
                                "crushed",
                                "corroded"
                            };

const char *weekdays[7] = {
                              "the Day of the Moon",
                              "the Day of the Bull",
                              "the Day of the Deception",
                              "the Day of Thunder",
                              "the Day of Freedom",
                              "the Day of the Great Gods",
                              "the Day of the Sun"
                          };

const char *month_name[17] = {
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

const char *where[] = {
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
                          "<worn on back>     ",
                          "<worn about body>  ",
                          "<worn about waist> ",
                          "<worn on wrist>    ",
                          "<worn on wrist>    ",
                          "<held in onhand>   ",
                          "<held in offhand>  ",
                          "<loaded>           ",
                          "<worn on ear>      ",
                          "<worn on ear>      ",
                          "<worn over eyes>   ",
                          "<hovering about>   "
                      };

const char *drinknames[]= {
                              "water",
                              "beer",
                              "wine",
                              "ale",
                              "dark ale",
                              "whiskey",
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
                              "vodka",
                              "\n"
                          };

/*  fire cold elec blow acid */
const int ItemSaveThrows[25][5] = {
                                      {
                                          3,   1,  3,  3,  6
                                      }
                                      , /* light */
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
                                      {1,   1,  1,  1,  1 }, /* board */
                                      {3,   1,  3,  1,  6 }  /* instrument */
                                  };


const int drink_aff[][3] = {
                               {
                                   0,1,10
                               }
                               ,			/* Water    */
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
                               { 6,1,4 },			/* vodka  */
                               { 0, 0, 0}
                           };

const char *color_liquid[]= {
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
                                "clear",
                                "\n"
                            };

const char *fullness[] = {
                             "less than half ",
                             "about half ",
                             "more than half ",
                             ""
                         };

const char *item_types[] = {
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
                               "INSTRUMENT",
                               "\n"
                           };

const char *wear_bits[] = {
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
                              "HOVER",
                              "\n"
                          };

const char *extra_bits[] = {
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
                               "!LOCATE",
                               "TWO-HANDED",
                               "PLAYER-MADE",
                               "\n"
                           };

const char* rest_bits[] = {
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
                              "!GOOD",
                              "\n"
                          };

const char *room_bits[] = {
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
                              "!SUMMON",
                              "\n"
                          };


const char *exit_bits[] = {
                              "IS-DOOR",
                              "CLOSED",
                              "LOCKED",
                              "SECRET",
                              "RSLOCKED",
                              "PICKPROOF",
                              "CLIMB",
                              "\n"
                          };

const char *sector_types[] = {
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

const char *equipment_types[] = {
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
                                    "Hovering about",
                                    "\n"
                                };

const char *affected_bits[] = {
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
                                  "SILENCE",
                                  "CHARM",
                                  "ANIMAL-INVIS",
                                  "MASQUERADE",
                                  "TRUESIGHT",
                                  "HOLY-VEIL",
                                  "FIRESHIELD",
                                  "FREEACTION",
                                  "MEDITATE",
                                  "GREAT-SIGHT",
                                  "DANCING",
                                  "\n"
                              };

const char *immunity_names[] = {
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
                                   "SHIFT",
                                   "SONIC",
                                   "\n"
                               };

const char *apply_types[] = {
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

const char *pc_class_types[] = {
                                   "mage",
                                   "cleric",
                                   "warrior",
                                   "thief",
                                   "paladin",
                                   "druid",
                                   "psionist",
                                   "ranger",
                                   "shifter",
                                   "bard",
                                   "\n"
                               };

// avoid ugly hack by making an almost redundent constant - Smith
const char *pc_class_plurals[] = {
                                     "mages",
                                     "clerics",
                                     "warriors",
                                     "thieves",
                                     "paladins",
                                     "druids",
                                     "psionists",
                                     "rangers",
                                     "shifters",
                                     "bards",
                                     "\n"
                                 };

const char *action_bits[] = {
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
                                "IMMOBILE",
                                "TRAILING",
                                "CONCENTRATING",
                                "SWINDLER",
                                "\n"
                            };

const char *player_bits[] = {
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
                                "LOGALL",
                                "LEGEND",
                                "NOTITLE",
                                "UID",
                                "\n"
                            };

const char *position_types[] = {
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

const char *connected_types[]	= {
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


/* [ch] strength apply (all) */
const struct str_app_type str_app[MAX_STAT + 1] = {
            {
                -5,  0,   0,  0
            }
            ,		/* 0  */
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
            { 3,  7, 430, 31 },
            { 3,  8, 460, 33 },		/* 25 */
            { 4,  9, 490, 35 },
            { 4,  10, 520, 37 },
            { 5,  11, 550, 38 },
            { 6,  12, 580, 39 },
            { 7,  14, 1440, 40 }        /* 30 */
        };

/* [dex] skillapply (thieves only) */
const struct dex_skill_type dex_app_skill[MAX_STAT + 1] = {
            {
                -99,-99,-90,-99,-60
            }
            ,	/* 0 */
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


/* [dex] apply (all) */
const struct dex_app_type dex_app[MAX_STAT + 1] = {
            {
                -7,-7, 60
            }
            ,		/* 0 */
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
const struct con_app_type con_app[MAX_STAT + 1] = {
            {
                -10,20
            }
            ,			/* 0 */
            {-9,25},			/* 1 */
            {-8,30},
            {-7,35},
            {-6,40},
            {-5,45},			/* 5 */
            {-4,50},
            {-3,55},
            {-2,60},
            {-1,65},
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
            { 4,99},			/* 20 */
            { 5,99},
            { 5,99},
            { 5,99},
            { 6,99},
            { 6,100},			/* 25 */
            { 6,100},
            { 7,100},
            { 7,100},
            { 7,100},
            { 8,100}			/* 30 */
        };

/* [int] apply (all) */
const struct int_app_type int_app[MAX_STAT + 1] = {
            {
                1
            },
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
const struct wis_app_type wis_app[MAX_STAT + 1] = {
            {
                0
            }
            ,				/* 0 */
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

const struct race_info race_info[] = {
                                         //			 str int wis dex con
                                         {	"human",
                                             { 22, 22, 22, 22, 22  },
                                             {  3,  3,  3,  3,  1  },
                                             {  0,  0,  0,  0,  0  },
                                             {{ 160, 200, 120, 180 },
                                              { 160, 200, 120, 180 },
                                              { 150, 180, 100, 160 }},
                                             // ma   cl   wa   th   pa   dr   ps   ra   sh   ba
                                             {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 },
                                             true
                                         },
                                         {	"elf",
                                           { 20, 24, 20, 24, 22  },
                                           {  3,  3,  3,  3,  1  },
                                           { -1, +2, -1, +2,  0  },
                                           {{ 160, 200, 100, 150 },
                                            { 160, 200, 100, 150 },
                                            { 150, 180,  80, 130 }},
                                           // ma   cl   wa   th   pa   dr   ps   ra   sh   ba
                                           {  -5,  30,  15,   5,  25,  -5,  -5,  -5,   0, -10 },
                                           true
                                         },
                                         {	"dwarf",
                                           { 24, 20, 22, 20, 24  },
                                           {  3,  3,  3,  3,  1  },
                                           { +2, -1,  0, -1, +2  },
                                           {{ 100, 150, 120, 180 },
                                            { 100, 150, 120, 180 },
                                            { 100, 150, 100, 160 }},
                                           {  20,   0,  -5,  15,  15,  20,  20,  20,   0,  10 },
                                           true
                                         },
                                         {	"hobbit",
                                           { 20, 22, 21, 24, 23  },
                                           {  3,  3,  3,  3,  1  },
                                           { -1,  0, -1, +3, +1  },
                                           {{  80, 150, 100, 160 },
                                            {  80, 130, 100, 160 },
                                            {  60, 110,  80, 140 }},
                                           {  25,   5,  10,  -5,  30,   0,  20,   5,   0, -10 },
                                           true
                                         },
                                         {	"gnome",
                                           { 22, 23, 23, 20, 22  },
                                           {  3,  3,  3,  3,  1  },
                                           {  0, +2, +2, -2,  0  },
                                           {{  90, 140, 110, 170 },
                                            {  90, 140, 110, 170 },
                                            {  70, 120,  90, 150 }},
                                           {  -5,  -5,  30,   5,  25,  20,  -5,  25,   0,   5 },
                                           true
                                         },
                                         {	"lycanthrope",
                                           { 22, 22, 22, 22, 22  },
                                           {  3,  3,  3,  3,  1  },
                                           {  0,  0,  0,  0,  0  },
                                           {{ 160, 200, 120, 180 },
                                            { 160, 200, 120, 180 },
                                            { 150, 180, 100, 160 }},
                                           {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 },
                                           true
                                         },
                                         {	"half-elf",
                                           { 21, 23, 21, 23, 22  },
                                           {  3,  3,  3,  3,  1  },
                                           { -1, +2, -1, +2,  0  },
                                           {{ 160, 200, 120, 180 },
                                            { 160, 200, 120, 180 },
                                            { 150, 180, 100, 160 }},
                                           {   0,  10,  10,   5,  15,  -5,  10,  -5,   0,  -5 },
                                           true
                                         },
                                         {	"half-orc",
                                           { 25, 19, 20, 19, 25  },
                                           {  3,  3,  3,  3,  1  },
                                           { +3, -2, -1, -2, +3  },
                                           {{ 160, 200, 120, 180 },
                                            { 160, 200, 120, 180 },
                                            { 150, 180, 100, 160 }},
                                           {  30,   5, -10,  10,  40,  20,  30,   0,   0,  20 },
                                           true
                                         },
                                         {	"reptilian",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"insectoid",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"avian",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"marine",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"amphibian",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"carnivore",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"herbivore",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"omnivore",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"flora",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"elemental",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"planar",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"ogre",		{ 27, 27, 27, 27, 27 },	{  3,  3,  3,  3,  1  }},
                                         {	"giant",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"troll",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"orc",		{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"goblin",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"dragon",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"undead",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"underworld",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"heaven",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"Ghostly",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"drow",		{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"golem",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"enfan",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"minotaur",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"cyclops",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"mindflayer",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"gargoyle",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"skexie",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"troglodyte",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"gnoll",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"slime",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"quickling",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"patryn",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"sartan",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"tytan",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"halfbreed",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"kobold",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"rodent",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"githyanki",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"treant",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"humaan",	{ 24, 24, 24, 24, 24 },	{  3,  3,  3,  3,  1  }},
                                         {	"serpent",	{ 30, 30, 30, 30, 30 },	{  3,  3,  3,  3,  1  }},
                                         {	"vampire",
                                           { 27, 27, 24, 24, 24  },
                                           {  3,  3,  3,  3,  1  },
                                           { +4, +4, +2, +2, +2  },
                                           {{ 160, 200, 120, 180 },
                                            { 160, 200, 120, 180 },
                                            { 150, 180, 100, 160 }},
                                           // ma   cl   wa   th   pa   dr   ps   ra   sh   ba
                                           { -10,  50, -10,   0,  50,  50, -10,  50,   0,   0 },
                                           true
                                         },
                                         {	"half-ogre",	{ 26, 26, 26, 26, 26 },	{  3,  3,  3,  3,  1  }},
                                     };

const char *zone_resets[]= {
                               "No Reset",
                               "Reset deserted",
                               "Reset always",
                               "\n"
                           };

const char *zn_door_states[]= {
                                  "Opened",
                                  "Closed",
                                  "Locked",
                                  "\n"
                              };

const char *tel_types[]= {
                             "LOOK",
                             "COUNT",
                             "RANDOM",
                             "SPIN",
                             "\n"
                         };

const char *contain_bits[]= {
                                "CLOSABLE",
                                "PICKPROOF",
                                "CLOSED",
                                "LOCKED",
                                "\n"
                            };

const char *sex_types[]= {
                             "NEUTER",
                             "MALE",
                             "FEMALE",
                             "\n"
                         };

const char* moon_stages[] = {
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
                            }
                            ;

const char* instrument_types[] = {
                                     "NONE",
                                     "STRING",
                                     "WOODWIND",
                                     "BRASS",
                                     "PERCUSSION",
                                     "\n"
                                 };

const long damage_immunities[] = {
                                     0,
                                     IMM_FIRE,
                                     IMM_COLD,
                                     IMM_ELEC,
                                     IMM_BLUNT,
                                     IMM_ACID
                                 };

/* Weapon attack texts */
const struct attack_hit_type attack_hit_text[] = {
            {"smite",  "smites"
            }
            ,	// TYPE_SMIT
            {"stab",   "stabs"
            }
            ,	// TYPE_STAB
            {"whip",   "whips"
            }
            ,	/* TYPE_WHIP     */
            {"slash",  "slashes"},	/* TYPE_SLASH    */
            {"smash",  "smashes"},
            {"cleave", "cleaves"},
            {"crush",  "crushes"},	/* TYPE_CRUSH    */
            {"pound",  "pounds"},	/* TYPE_BLUDGEON */
            {"claw",   "claws"},	/* TYPE_CLAW     */
            {"bite",   "bites"},	/* TYPE_BITE     */
            {"sting",  "stings"},	/* TYPE_STING    */
            {"pierce", "pierces"},	/* TYPE_PIERCE   */
            {"impale", "impales"},	/* TYPE_RANGEWEAPON */
            {"spear",  "spears"},	// TYPE_SPEAR
            {"hit",    "hits"}		/* TYPE_HIT      */
        };

