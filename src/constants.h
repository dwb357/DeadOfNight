/*
*  $Author: dwb $
*  $Date: 1997/09/30 01:33:49 $
*  $Revision: 1.17 $
*/

#ifndef CONSTANTS_H
#define CONSTANTS_H

#include "structs.h"
#include "race.h"

struct title_type
{
    char*			title_m;
    char*			title_f;
    int				exp;
};

struct size_info
{
    uword			min_ht;
    uword			max_ht;
    uword			min_wt;
    uword			max_wt;
};

struct race_info
{
    char*			name;
    struct char_ability_data	stat_max;
    struct char_ability_data	stat_min;
    struct char_ability_data	stat_adjust;
    struct size_info		size_info[3];
};

/* Attacktypes with grammar */

struct attack_hit_type 
{
    char *singular;
    char *plural;
};

#define NORTH	0
#define	EAST	1
#define	SOUTH	2
#define	WEST	3
#define	UP	4
#define	DOWN	5

extern const char* spell_wear_off_msg[];
extern const int rev_dir[];
extern const int TrapDir[];
extern const int movement_loss[];
extern const char* dirs[];
extern const char* dir_desc[];
extern const char* dir_from[];
extern const char* ItemDamType[];
extern const char* weekdays[];
extern const char* month_name[];
extern const int sharp[];
extern const char* where[];
extern const char* drinknames[];
extern const int ItemSaveThrows[25][5];
extern const int drink_aff[][3];
extern const char* color_liquid[];
extern const char* fullness[];
extern const char* item_types[];
extern const char* wear_bits[];
extern const char* extra_bits[];
extern const char* rest_bits[];
extern const char* room_bits[];
extern const char* exit_bits[];
extern const char* sector_types[];
extern const char* equipment_types[];
extern const char* affected_bits[];
extern const char* immunity_names[];
extern const char* apply_types[];
extern const char* pc_class_types[];
extern const char* action_bits[];
extern const char* player_bits[];
extern const char* position_types[];
extern const char* connected_types[];
extern const struct race_info race_info[];
extern const int race_app[MAX_LEVEL_IND + 1][MAX_PC_RACE + 1];
extern const struct str_app_type str_app[];
extern const struct dex_skill_type dex_app_skill[];
extern const struct dex_app_type dex_app[];
extern const struct con_app_type con_app[];
extern const struct int_app_type int_app[];
extern const struct wis_app_type wis_app[];
extern const char *sex_types[];
extern const char *zone_resets[];
extern const char *zn_door_states[];
extern const char *tel_types[];
extern const char *contain_bits[];
extern const char* moon_stages[];
extern const char* instrument_types[];
extern const long damage_immunities[];
extern const struct attack_hit_type attack_hit_text[];

#endif
