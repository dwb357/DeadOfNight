#ifndef CONSTANTS_H
#define CONSTANTS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

#include "structs.h"
#include "race.h"

class size_info_struct {
public:
    uword			min_ht;
    uword			max_ht;
    uword			min_wt;
    uword			max_wt;
};

class race_info_struct {
public:
    sstring_t			name;
    char_ability_data	stat_max;
    char_ability_data	stat_min;
    char_ability_data	stat_adjust;
    size_info_struct		size_info[3];
    char			class_mod[NCLASS];
    bool			pc;		// a pc can have this race
}
;

/* Attacktypes with grammar */

class attack_hit_type {
public:
    sstring_t singular;
    sstring_t plural;
};

#define NORTH	0
#define	EAST	1
#define	SOUTH	2
#define	WEST	3
#define	UP	4
#define	DOWN	5

extern const sstring_t spell_wear_off_msg[];
extern const int rev_dir[];
extern const int TrapDir[];
extern const int movement_loss[];
extern const sstring_t dirs[];
extern const sstring_t dir_desc[];
extern const sstring_t dir_from[];
extern const sstring_t ItemDamType[];
extern const sstring_t weekdays[];
extern const sstring_t month_name[];
extern const int sharp[];
extern const sstring_t where[];
extern const sstring_t drinknames[];
extern const int ItemSaveThrows[25][5];
extern const int drink_aff[][3];
extern const sstring_t color_liquid[];
extern const sstring_t fullness[];
extern const sstring_t item_types[];
extern const sstring_t wear_bits[];
extern const sstring_t extra_bits[];
extern const sstring_t rest_bits[];
extern const sstring_t room_bits[];
extern const sstring_t exit_bits[];
extern const sstring_t sector_types[];
extern const sstring_t equipment_types[];
extern const sstring_t affected_bits[];
extern const sstring_t immunity_names[];
extern const sstring_t apply_types[];
extern const sstring_t pc_class_types[];
extern const sstring_t pc_class_plurals[];
extern const sstring_t action_bits[];
extern const sstring_t player_bits[];
extern const sstring_t position_types[];
extern const sstring_t connected_types[];
extern const race_info_struct race_info[];
extern const str_app_type str_app[];
extern const dex_skill_type dex_app_skill[];
extern const dex_app_type dex_app[];
extern const con_app_type con_app[];
extern const int_app_type int_app[];
extern const wis_app_type wis_app[];
extern const sstring_t sex_types[];
extern const sstring_t zone_resets[];
extern const sstring_t zn_door_states[];
extern const sstring_t tel_types[];
extern const sstring_t contain_bits[];
extern const sstring_t moon_stages[];
extern const sstring_t instrument_types[];
extern const long damage_immunities[];
extern const attack_hit_type attack_hit_text[];

#endif
