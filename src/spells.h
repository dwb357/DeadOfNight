/**************************************************************************
*  file: spells.h , Implementation of magic spells.       Part of DIKUMUD *
*  Usage : Spells                                                         *
*
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:52 $
*  $Revision: 1.30 $
************************************************************************* */

#ifndef SPELLS_H
#define SPELLS_H

#define MAX_BUF_LENGTH              240

#define TYPE_UNDEFINED               -1
#define SPELL_RESERVED_DBC            0
#define SPELL_ARMOR                   1
#define SPELL_TELEPORT                2
#define SPELL_BLESS                   3
#define SPELL_BLINDNESS               4
#define SPELL_BURNING_HANDS           5
#define SPELL_CALL_LIGHTNING          6
#define SPELL_CHARM	              7
#define SPELL_CHILL_TOUCH             8
#define SPELL_CLONE                   9
#define SPELL_CHAIN_ELECTROCUTION    10
#define SPELL_CONTROL_WEATHER        11
#define SPELL_CREATE_FOOD            12
#define SPELL_CREATE_WATER           13
#define SPELL_CURE_BLIND             14
#define SPELL_CURE_CRITIC            15
#define SPELL_CURE_LIGHT             16
#define SPELL_CURSE                  17
#define SPELL_FIRE_WIND              18
#define SPELL_DETECT_INVISIBLE       19
#define SPELL_FROST_CLOUD            20
#define SPELL_DETECT_POISON          21
#define SPELL_HARMFUL_TOUCH          22
#define SPELL_EARTHQUAKE             23
#define SPELL_ENCHANT_WEAPON         24
#define SPELL_ENERGY_DRAIN           25
#define SPELL_FIREBALL               26
#define SPELL_RUPTURE                27
#define SPELL_HEAL                   28
#define SPELL_INVISIBLE              29
#define SPELL_IMPLODE                30
#define SPELL_LOCATE_OBJECT          31
#define SPELL_ACID_RAIN              32
#define SPELL_POISON                 33
#define SPELL_POISON_GAS             34
#define SPELL_REMOVE_CURSE           35
#define SPELL_SANCTUARY              36
#define SPELL_SHOCKING_GRASP         37
#define SPELL_SLEEP                  38
#define SPELL_STRENGTH               39
#define SPELL_SUMMON                 40
#define SPELL_ELECTROCUTE            41
#define SPELL_WORD_OF_RECALL         42
#define SPELL_REMOVE_POISON          43
#define SPELL_SENSE_LIFE             44

#define SKILL_SNEAK                  45
#define SKILL_HIDE                   46
#define SKILL_STEAL                  47
#define SKILL_BACKSTAB               48
#define SKILL_PICK_LOCK              49
#define SKILL_KICK                   50
#define SKILL_BASH                   51
#define SKILL_RESCUE                 52

#define SPELL_IDENTIFY               53
#define SPELL_INFRAVISION            54
#define SPELL_GEYSER		     55
#define SPELL_REGEN		     56
#define SPELL_FLAMESTRIKE            57
#define SPELL_ELECTRIC_FIRE          58
#define SPELL_WEAKNESS               59
#define SPELL_DISPEL_MAGIC           60
#define SPELL_KNOCK                  61
#define SPELL_SENSE_AURA             62
#define SPELL_ANIMATE_DEAD           63
#define SPELL_PARALYSIS              64
#define SPELL_REMOVE_PARALYSIS       65
#define SPELL_FEAR                   66
#define SPELL_ACID_BLAST             67
#define SPELL_WATER_BREATH           68
#define SPELL_FLY                    69
#define SPELL_WITHER                 70
#define SPELL_WIND_STORM             71
#define SPELL_ICE_STORM              72
#define SPELL_SHIELD                 73
#define SPELL_VAMPYRIC_TOUCH         74
#define SPELL_EMPATHIC_HEAL          75
#define SPELL_MONSUM                 76
#define SPELL_HEAT_METAL             77
#define SPELL_ROT                    78
#define SPELL_PETRIFY                79
#define SKILL_CAMOUFLAGE             80
#define SPELL_FIRESHIELD             81
#define SPELL_LIFE_DRAIN             82
#define SPELL_CURE_SERIOUS           83
#define SPELL_WARD_FIRE              84
#define SPELL_REFRESH                85
#define SPELL_WARD_COLD              86
#define SPELL_TURN                   87
#define SPELL_SUCCOR                 88
#define SPELL_LIGHT                  89
#define SPELL_TRUE_SEEING_GROUP      90
#define SPELL_CALM                   91
#define SPELL_STONE_SKIN             92
#define SPELL_CONJURE_ELEMENTAL      93
#define SPELL_TRUE_SIGHT             94
#define SPELL_MINOR_CREATE           95
#define SPELL_FAERIE_FIRE            96
#define SPELL_FAERIE_FOG             97
#define SPELL_POSSESSION             98
#define SPELL_POLY_SELF              99
#define SPELL_MANA                  100
#define SPELL_ASTRAL_WALK           101
#define SPELL_RESURRECTION          102
#define SPELL_H_FEAST               103
#define SPELL_FLY_GROUP             104
#define SPELL_WARD_ELEC             105
#define SPELL_WEB                   106
#define SPELL_MINOR_TRACK           107
#define SPELL_MAJOR_TRACK           108

#define SPELL_DISINTEGRATE          109
#define SPELL_LAVA_STORM            110
#define SPELL_KNOWLEDGE             111
#define SPELL_ARMOR_GROUP           112
#define SPELL_DINVIS_GROUP          113
#define SPELL_INVIS_GROUP           114
#define SPELL_CURE_LIGHT_GROUP      115
#define SPELL_GOLEM                 116
#define SPELL_MOUNT                 117

#define SPELL_WATERBREATH_GROUP     118
#define SPELL_RECALL_GROUP          119

#define SPELL_SUNRAY        120
#define SPELL_WINDWALK      121
#define SPELL_MOONBEAM      122
#define SPELL_GOODBERRY     123
#define SPELL_TREE          124
#define SPELL_ANSUM         125
#define SPELL_THORN         126
#define SPELL_CREEPING_DOOM 127
#define SPELL_VINE          128
#define SPELL_NATURE_WALK   129

#define SKILL_HYPNOSIS      130
#define SKILL_MEDITATE      131
#define SKILL_SCRY          132
#define SKILL_ADRENALIZE    133
#define SKILL_GREATER_GATE  134
#define SKILL_THROW         135   /* thief throw, psi thought throw is 160 */
#define SKILL_INVIS         136
#define SKILL_LESSER_GATE   137
#define SKILL_CANIBALIZE    138
#define SKILL_ILLUSIONARY_SHROUD  139
#define SKILL_PHANTASMAL    140
#define SPELL_WARD_ENERGY   141
#define SKILL_GREAT_SIGHT   142
#define SKILL_SPELL_SHIELD  143

#define SKILL_BREW          144
#define SKILL_TAN           145
#define SKILL_PSIONIC_BLAST 146

#define SKILL_LAY_ON_HANDS  147
#define SKILL_HOLY_WARCRY   148
#define SKILL_BLESSING      149
#define SKILL_HEROIC_RESCUE 150

#define SKILL_THRUST        151
#define SKILL_RATION        152
#define SKILL_ANIMAL_FRIENDSHIP 153
#define SKILL_STUN          154
#define SKILL_RIDE          155
#define SKILL_DOORBASH      156

#define SKILL_DRAIN_MANA    157
#define SKILL_LEVITATE      158
#define SKILL_COMBUSTION    159
#define SKILL_THOUGHT_THROW 160
#define SKILL_CONSTRICT     161
#define SKILL_RETREAT       162
#define SPELL_WARD_ACID     163
#define SPELL_STONE_FIST    164
#define SKILL_FORM          165
#define SKILL_CHAMELEON     166
#define SKILL_MELT          167
#define SKILL_REGEN         168
#define SKILL_SHIFT         169
#define SKILL_BIND          170
#define SKILL_CONTRACT      171
#define SKILL_PLATE         172
#define SKILL_BRAINSTORM    173
#define SKILL_WINGS         174
#define SKILL_GILLS         175
#define SKILL_PRAYER        176

#define SKILL_THOUGHT_FORTRESS      177

#define SKILL_PARRY                  178
#define SKILL_ARCHERY                179
#define SKILL_HUNT                   180
#define SKILL_CONSECRATE	     181
#define SKILL_LAST_RITE		     182
#define SKILL_DISARM                 183
#define SONG_LUMBERJACK		     184
#define SKILL_PUSH                   185
#define SKILL_DODGE                  186
#define SKILL_BERSERK                187

#define SKILL_DUAL_WIELD	     188
#define SKILL_QUICK_DRAW	     189
#define SKILL_TRIP		     190
#define SKILL_CIRCLE		     191
#define SKILL_SEARCH		     192
#define SKILL_BOWYERY                193
#define SKILL_FLETCHERY              194

#define	SPELL_HOLY_VEIL		     195

#define	SKILL_SING		     196
#define	SONG_SUGAR_PLUM		     197

#define	SPELL_HASTE		     198
#define SPELL_SLOW		     199

// thief skills added 6/10/98
#define SKILL_CLIMB		     200
#define SKILL_DIRT_THROW             201
#define SKILL_APPRAISE               202
#define SKILL_SLEIGHT                203
#define SKILL_SPY                    204
#define SKILL_TRAIL                  205

// warrior skills added 7/16/98
#define SKILL_FORGE		     206
#define SKILL_REPAIR		     207
#define SKILL_CHARGE		     208

// bard skills added 8/3/98
#define SKILL_PLAY		     209
#define SKILL_TUNE		     210
#define SKILL_INSTRUMENT	     211
#define SKILL_ACAPPELLA		     212
#define SKILL_LORE		     213
#define SKILL_RIDDLE		     214
#define SKILL_TAUNT		     215
#define SKILL_JUGGLE		     216
#define SKILL_SWINDLE		     217
#define SKILL_HARMONY		     218
#define SKILL_DANCE		     219
#define SKILL_RETURN		     220

// bard songs also added 8/3/98
#define SONG_WABBIT		     221
#define SONG_LIFE		     222
#define SONG_HIHO		     223
#define SONG_SANDMAN		     224
#define SONG_ERIK		     225
#define SONG_DRINK		     226
#define SONG_HOME		     227
#define SONG_MASQUERADE		     228
#define SONG_ANGEL		     229
#define SONG_SILENCE		     230
#define SONG_WAR		     231
#define SONG_BLESS		     232
#define SONG_BANSHEE		     233
#define SONG_BRAIN_DAMAGE	     234
#define SONG_JUDAS		     235
#define SONG_DANCING		     236

#define SPELL_DARKNESS		     237

// vampire skill added 12/26/98
#define SKILL_SHAPESHIFT	     238
#define SKILL_BLEED		     239

// new song added 1/4/99
#define SONG_MANA		     240

// add skill so compare is self documenting
#define SKILL_COMPARE                241

#define MAX_SKILLS		     300

/* from here down doesn't get stored in player stuff or other places
   because they're above MAX_SKILLS */

#define FIRST_BREATH_WEAPON	     310
#define SPELL_FIRE_BREATH            (FIRST_BREATH_WEAPON + 0)
#define SPELL_POISON_GAS_BREATH      (FIRST_BREATH_WEAPON + 1)
#define SPELL_FROST_BREATH           (FIRST_BREATH_WEAPON + 2)
#define SPELL_ACID_BREATH            (FIRST_BREATH_WEAPON + 3)
#define SPELL_LIGHTNING_BREATH       (FIRST_BREATH_WEAPON + 4)
#define LAST_BREATH_WEAPON	     (FIRST_BREATH_WEAPON + 4)


#define FIRST_WEAPON_DAMAGE	     330
#define TYPE_SMITE                   (FIRST_WEAPON_DAMAGE + 0)
#define TYPE_STAB                    (FIRST_WEAPON_DAMAGE + 1)
#define TYPE_WHIP                    (FIRST_WEAPON_DAMAGE + 2)
#define TYPE_SLASH                   (FIRST_WEAPON_DAMAGE + 3)
#define TYPE_SMASH                   (FIRST_WEAPON_DAMAGE + 4)
#define TYPE_CLEAVE                  (FIRST_WEAPON_DAMAGE + 5)
#define TYPE_CRUSH                   (FIRST_WEAPON_DAMAGE + 6)
#define TYPE_BLUDGEON                (FIRST_WEAPON_DAMAGE + 7)
#define TYPE_CLAW                    (FIRST_WEAPON_DAMAGE + 8)
#define TYPE_BITE                    (FIRST_WEAPON_DAMAGE + 9)
#define TYPE_STING                   (FIRST_WEAPON_DAMAGE + 10)
#define TYPE_PIERCE                  (FIRST_WEAPON_DAMAGE + 11)
#define TYPE_RANGEWEAPON             (FIRST_WEAPON_DAMAGE + 12)
#define TYPE_SPEAR		     (FIRST_WEAPON_DAMAGE + 13)
#define TYPE_HIT                     (FIRST_WEAPON_DAMAGE + 14)
#define LAST_WEAPON_DAMAGE	     (TYPE_HIT)

#define TYPE_SUFFERING               350
#define TYPE_MELEE		     351

/* More anything but spells and weapontypes can be insterted here! */


#define MAX_TYPES 70

#define SAVING_PARA   0
#define SAVING_ROD    1
#define SAVING_PETRI  2
#define SAVING_BREATH 3
#define SAVING_SPELL  4

#endif /* SPELLS_H */
