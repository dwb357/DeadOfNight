#ifndef CONSTANTS_H
#define CONSTANTS_H

#define STRING_TABLE(name)		\
	extern const char* name[];	\
	extern int name##_count;

STRING_TABLE(dirs)
STRING_TABLE(drinknames)
STRING_TABLE(item_types)
STRING_TABLE(wear_bits)
STRING_TABLE(extra_bits)
STRING_TABLE(rest_bits)
STRING_TABLE(room_bits)
STRING_TABLE(exit_bits)
STRING_TABLE(sector_types)
STRING_TABLE(affected_bits)
STRING_TABLE(immunity_names)
STRING_TABLE(apply_types)
STRING_TABLE(action_bits)
STRING_TABLE(player_bits)
STRING_TABLE(position_types)
STRING_TABLE(zone_reset)
STRING_TABLE(tel_type)
STRING_TABLE(contain_bit)
STRING_TABLE(sex_type)
STRING_TABLE(instrument_types)
STRING_TABLE(race_names)

#endif
