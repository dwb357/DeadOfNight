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
    uword		min_ht;
    uword		max_ht;
    uword		min_wt;
    uword		max_wt;
};

class race_info_struct {
public:
    const char*		name;
    char_ability_data	stat_max;
    char_ability_data	stat_min;
    char_ability_data	stat_adjust;
    size_info_struct	size_info[3];
    char		class_mod[NCLASS];
    bool		pc;		// a pc can have this race
}
;

/* Attacktypes with grammar */

class attack_hit_type {
public:
    const char*		singular;
    const char*		plural;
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
extern const char* pc_class_plurals[];
extern const char* pc_class_abbrev;
extern const char* action_bits[];
extern const char* player_bits[];
extern const char* position_types[];
extern const char* connected_types[];
extern const race_info_struct race_info[];
extern const str_app_type str_app[];
extern const dex_skill_type dex_app_skill[];
extern const dex_app_type dex_app[];
extern const con_app_type con_app[];
extern const int_app_type int_app[];
extern const wis_app_type wis_app[];
extern const char* sex_types[];
extern const char* sex_hisher[];
extern const char* sex_heshe[];
extern const char* sex_himher[];
extern const char* zone_resets[];
extern const char* zn_door_states[];
extern const char* tel_types[];
extern const char* contain_bits[];
extern const char* moon_stages[];
extern const char* instrument_types[];
extern const long damage_immunities[];
extern const attack_hit_type attack_hit_text[];
extern const char* wizard_titles[];

#endif
