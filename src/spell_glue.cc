/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/07/23 05:51:54 $
*  $Revision: 1.44 $
 */

#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <ctype.h>

#include "structs.h"
#include "spells.h"
#include "parse.h"
#include "spelltab.h"
#include "spell_proc.h"
#include "eng_procs.h"
#include "cmdtab.h"
#include "multiclass.h"

typedef  void (*spell_proc)(byte level, struct char_data *ch,
			    int type, struct char_data *tar_ch,
			    struct obj_data *tar_obj);
typedef int  (*logic_proc)(struct char_data *ch, struct char_data *vict);
typedef void (*pre_call_proc)(struct char_data *ch, struct char_data *vict);

class GlueSpell_t : public spell_info
{
public:
    GlueSpell_t(const char* iName,
		int iNumber,
		int iBeats,
		int iMana,
		int iMinPos,
		int iFlags,
		spell_proc iSpell,
		logic_proc iLogic,
		pre_call_proc iPreCall,
		byte* iLevels)
	: spell_info(iName, iNumber, iBeats, iMana, iMinPos,
		     iFlags, iLevels) {
	mSpell = iSpell;
	mLogic = iLogic;
	mPreCall = iPreCall;
    }

    void spell(byte level, char_data *ch,
	       int type, char_data *tar_ch,
	       obj_data *tar_obj) {
	if(mSpell)
	    (*mSpell)(level, ch, type, tar_ch, tar_obj);
	else
	    spell_info::spell(level, ch, type, tar_ch, tar_obj);
    }

    int logic(char_data *ch, char_data *vict) {
	if(mLogic)
	    return (*mLogic)(ch, vict);
	else
	    return spell_info::logic(ch, vict);
    }

    void pre_call(char_data *ch, char_data *vict) {
	if(mPreCall)
	    (*mPreCall)(ch, vict);
	else
	    spell_info::pre_call(ch, vict);
    }

private:
    spell_proc mSpell;
    logic_proc mLogic;
    pre_call_proc mPreCall;
};
    
/* MACHINE GENERATED STARTS HERE */

static byte acid_rain_levels[] = {  41, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_acid_rain(
	 "acid rain", SPELL_ACID_RAIN, 6, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_acid_rain,
	logic_acid_rain, pre_acid_rain,
	acid_rain_levels
);

static byte chill_touch_levels[] = {   1, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_chill_touch(
	 "chill touch", SPELL_CHILL_TOUCH, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_chill_touch,
	logic_chill_touch, pre_chill_touch,
	chill_touch_levels
);

static byte burning_hands_levels[] = {  10, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_burning_hands(
	 "burning hands", SPELL_BURNING_HANDS, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_burning_hands,
	logic_burning_hands, pre_burning_hands,
	burning_hands_levels
);

static byte shocking_grasp_levels[] = {   2, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_shocking_grasp(
	 "shocking grasp", SPELL_SHOCKING_GRASP, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_shocking_grasp,
	logic_shocking_grasp, pre_shocking_grasp,
	shocking_grasp_levels
);

static byte earthquake_levels[] = {  0, 0, 0, 0, 0, 30, 0, 0, 0, 0  };
static GlueSpell_t register_earthquake(
	 "earthquake", SPELL_EARTHQUAKE, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_VIOLENT | TAR_AREA,
	spell_earthquake,
	logic_earthquake, pre_earthquake,
	earthquake_levels
);

static byte implode_levels[] = {  0, 35, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_implode(
	 "implode", SPELL_IMPLODE, 6, 40,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_implode,
	logic_implode, pre_implode,
	implode_levels
);

static byte chain_electrocution_levels[] = {  31, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_chain_electrocution(
	 "chain electrocution", SPELL_CHAIN_ELECTROCUTION, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_chain_electrocution,
	logic_chain_electrocution, pre_chain_electrocution,
	chain_electrocution_levels
);

static byte harmful_touch_levels[] = {  0, 5, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_harmful_touch(
	 "harmful touch", SPELL_HARMFUL_TOUCH, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_harmful_touch,
	logic_harmful_touch, pre_harmful_touch,
	harmful_touch_levels
);

static byte fireball_levels[] = {  40, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fireball(
	 "fireball", SPELL_FIREBALL, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_fireball,
	logic_fireball, pre_fireball,
	fireball_levels
);

static byte call_lightning_levels[] = {  0, 0, 0, 0, 0, 15, 0, 0, 0, 0  };
static GlueSpell_t register_call_lightning(
	 "call lightning", SPELL_CALL_LIGHTNING, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_call_lightning,
	logic_call_lightning, pre_call_lightning,
	call_lightning_levels
);

static byte energy_drain_levels[] = {  15, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_energy_drain(
	 "energy drain", SPELL_ENERGY_DRAIN, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_energy_drain,
	logic_energy_drain, pre_energy_drain,
	energy_drain_levels
);

static byte rupture_levels[] = {  0, 25, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_rupture(
	 "rupture", SPELL_RUPTURE, 6, 30,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_rupture,
	logic_rupture, pre_rupture,
	rupture_levels
);

static byte armor_levels[] = {  2, 1, 0, 0, 4, 0, 0, 0, 0, 0  };
static GlueSpell_t register_armor(
	 "armor", SPELL_ARMOR, 12, 2,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_armor,
	0, 0,
	armor_levels
);

static byte teleport_levels[] = {  14, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_teleport(
	 "teleport", SPELL_TELEPORT, 12, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_DEFAULT_SELF,
	spell_teleport,
	logic_teleport, pre_teleport,
	teleport_levels
);

static byte bless_levels[] = {  0, 13, 0, 0, 15, 0, 0, 0, 0, 0  };
static GlueSpell_t register_bless(
	 "bless", SPELL_BLESS, 12, 2,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_bless,
	0, 0,
	bless_levels
);

static byte blindness_levels[] = {  0, 4, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_blindness(
	 "blindness", SPELL_BLINDNESS, 12, 10,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_blindness,
	logic_blindness, pre_blindness,
	blindness_levels
);

static byte charm_levels[] = {   5, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_charm(
	 "charm", SPELL_CHARM, 12, 15,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_NONO,
	spell_charm,
	0, 0,
	charm_levels
);

static byte clone_levels[] = {  35, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_clone(
	 "clone", SPELL_CLONE, 12, 20,
	WHILE_STANDING,
	TAR_OBJ_INV | TAR_OBJ_ROOM,
	spell_clone,
	0, 0,
	clone_levels
);

static byte create_food_levels[] = {  0, 8, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_create_food(
	 "create food", SPELL_CREATE_FOOD, 12, 5,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_create_food,
	0, 0,
	create_food_levels
);

static byte create_water_levels[] = {  0, 7, 0, 0, 0, 8, 0, 0, 0, 0  };
static GlueSpell_t register_create_water(
	 "create water", SPELL_CREATE_WATER, 12, 5,
	WHILE_STANDING,
	TAR_OBJ_INV | TAR_OBJ_OPTION,
	spell_create_water,
	0, 0,
	create_water_levels
);

static byte cure_blind_levels[] = {  0, 4, 0, 0, 14, 0, 0, 0, 0, 0  };
static GlueSpell_t register_cure_blind(
	 "cure blind", SPELL_CURE_BLIND, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_cure_blind,
	logic_cure_blind, pre_cure_blind,
	cure_blind_levels
);

static byte cure_critic_levels[] = {  0, 20, 0, 0, 30, 0, 0, 0, 0, 0  };
static GlueSpell_t register_cure_critic(
	 "cure critic", SPELL_CURE_CRITIC, 12, 25,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_cure_critic,
	logic_cure_critic, pre_cure_critic,
	cure_critic_levels
);

static byte cure_light_levels[] = {  0, 1, 0, 0, 10, 0, 0, 0, 0, 0  };
static GlueSpell_t register_cure_light(
	 "cure light", SPELL_CURE_LIGHT, 12, 5,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_cure_light,
	logic_cure_light, pre_cure_light,
	cure_light_levels
);

static byte curse_levels[] = {  0, 14, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_curse(
	 "curse", SPELL_CURSE, 12, 10,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_OBJ_ROOM | TAR_OBJ_INV | 	      TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_curse,
	logic_curse, pre_curse,
	curse_levels
);

static byte fire_wind_levels[] = {  20, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fire_wind(
	 "fire wind", SPELL_FIRE_WIND, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_fire_wind,
	logic_fire_wind, pre_fire_wind,
	fire_wind_levels
);

static byte detect_invisibility_levels[] = {   6, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_detect_invisibility(
	 "detect invisibility", SPELL_DETECT_INVISIBLE, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_detect_invisibility,
	0, 0,
	detect_invisibility_levels
);

static byte frost_cloud_levels[] = {  9, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_frost_cloud(
	 "frost cloud", SPELL_FROST_CLOUD, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_frost_cloud,
	logic_frost_cloud, pre_frost_cloud,
	frost_cloud_levels
);

static byte detect_poison_levels[] = {  0, 9, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_detect_poison(
	 "detect poison", SPELL_DETECT_POISON, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM | TAR_DEFAULT_SELF,
	spell_detect_poison,
	0, 0,
	detect_poison_levels
);

static byte enchant_weapon_levels[] = {  16, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_enchant_weapon(
	 "enchant weapon", SPELL_ENCHANT_WEAPON, 12, 100,
	WHILE_STANDING,
	TAR_OBJ_INV | TAR_OBJ_ROOM,
	spell_enchant_weapon,
	0, 0,
	enchant_weapon_levels
);

static byte heal_levels[] = {  0, 30, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_heal(
	 "heal", SPELL_HEAL, 12, 50,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_heal,
	logic_heal, pre_heal,
	heal_levels
);

static byte regenerate_levels[] = {  0, 25, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_regenerate(
	 "regenerate", 56, 12, 50,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_regen,
	0, 0,
	regenerate_levels
);

static byte invisibility_levels[] = {   6, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_invisibility(
	 "invisibility", SPELL_INVISIBLE, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM | TAR_OBJ_EQUIP | TAR_DEFAULT_SELF,
	spell_invisibility,
	logic_invisibility, pre_invisibility,
	invisibility_levels
);

static byte poison_levels[] = {  0, 9, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_poison(
	 "poison", SPELL_POISON, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_SELF_NONO | TAR_OBJ_INV | 	      TAR_FIGHT_VICT | TAR_VIOLENT,
	spell_poison,
	logic_poison, pre_poison,
	poison_levels
);

static byte poison_gas_levels[] = {  0, 50, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_poison_gas(
	 "poison gas", SPELL_POISON_GAS, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_poison_gas,
	logic_poison_gas, pre_poison_gas,
	poison_gas_levels
);

static byte remove_curse_levels[] = {  0, 14, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_remove_curse(
	 "remove curse", SPELL_REMOVE_CURSE, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM | TAR_DEFAULT_SELF,
	spell_remove_curse,
	logic_remove_curse, pre_remove_curse,
	remove_curse_levels
);

static byte sanctuary_levels[] = {  0, 41, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_sanctuary(
	 "sanctuary", SPELL_SANCTUARY, 12, 30,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_sanctuary,
	logic_sanctuary, pre_sanctuary,
	sanctuary_levels
);

static byte strength_levels[] = {  0, 18, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_strength(
	 "strength", SPELL_STRENGTH, 12, 2,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_strength,
	0, 0,
	strength_levels
);

static byte summon_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_summon(
	 "summon", SPELL_SUMMON, 12, 20,
	WHILE_STANDING,
	TAR_CHAR_WORLD,
	spell_summon,
	0, 0,
	summon_levels
);

static byte electrocute_levels[] = {  13, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_electrocute(
	 "electrocute", SPELL_ELECTROCUTE, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_electrocute,
	logic_electrocute, pre_electrocute,
	electrocute_levels
);

static byte word_of_recall_levels[] = {  0, 17, 0, 0, 34, 0, 0, 0, 0, 0  };
static GlueSpell_t register_word_of_recall(
	 "word of recall", SPELL_WORD_OF_RECALL, 12, 20,
	WHILE_STANDING,
	TAR_SELF_ONLY,
	spell_word_of_recall,
	0, 0,
	word_of_recall_levels
);

static byte remove_poison_levels[] = {  0, 9, 0, 0, 19, 0, 0, 0, 0, 0  };
static GlueSpell_t register_remove_poison(
	 "remove poison", SPELL_REMOVE_POISON, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM | TAR_DEFAULT_SELF,
	spell_remove_poison,
	logic_remove_poison, pre_remove_poison,
	remove_poison_levels
);

static byte sense_life_levels[] = {  0, 12, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_sense_life(
	 "sense life", SPELL_SENSE_LIFE, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY | TAR_DEFAULT_SELF,
	spell_sense_life,
	0, 0,
	sense_life_levels
);

static byte identify_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_identify(
	 "identify", SPELL_IDENTIFY, 12, 20,
	WHILE_STANDING,
	TAR_OBJ_INV | TAR_OBJ_ROOM,
	spell_identify,
	0, 0,
	identify_levels
);

static byte infravision_levels[] = {   1, 0, 0, 0, 0, 1, 0, 1, 0, 0  };
static GlueSpell_t register_infravision(
	 "infravision", 54, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_infravision,
	0, 0,
	infravision_levels
);

static byte flamestrike_levels[] = {  30, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_flamestrike(
	 "flamestrike", 57, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_flamestrike,
	logic_flamestrike, pre_flamestrike,
	flamestrike_levels
);

static byte electric_fire_levels[] = {  21, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_electric_fire(
	 "electric fire", 58, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_electric_fire,
	logic_electric_fire, pre_electric_fire,
	electric_fire_levels
);

static byte weakness_levels[] = {  0, 18, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_weakness(
	 "weakness", 59, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_weakness,
	logic_weakness, pre_weakness,
	weakness_levels
);

static byte dispel_magic_levels[] = {  26, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_dispel_magic(
	 "dispel magic", 60, 12, 20,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT,
	spell_dispel_magic,
	logic_dispel_magic, pre_dispel_magic,
	dispel_magic_levels
);

static byte sense_aura_levels[] = {  0, 1, 0, 0, 0, 0, 3, 0, 0, 0  };
static GlueSpell_t register_sense_aura(
	 "sense aura", 62, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_sense_aura,
	0, 0,
	sense_aura_levels
);

static byte animate_dead_levels[] = {  0, 11, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_animate_dead(
	 "animate dead", 63, 12, 10,
	WHILE_STANDING,
	TAR_OBJ_ROOM,
	spell_animate_dead,
	0, 0,
	animate_dead_levels
);

static byte paralyze_levels[] = {  0, 16, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_paralyze(
	 "paralyze", 64, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_paralyze,
	logic_paralyze, pre_paralyze,
	paralyze_levels
);

static byte remove_paralysis_levels[] = {  0, 16, 0, 0, 26, 0, 0, 0, 0, 0  };
static GlueSpell_t register_remove_paralysis(
	 "remove paralysis", 65, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM,
	spell_remove_paralysis,
	0, 0,
	remove_paralysis_levels
);

static byte fear_levels[] = {  5, 0, 0, 0, 0, 0, 2, 0, 0, 0  };
static GlueSpell_t register_fear(
	 "fear", 66, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_fear,
	logic_fear, pre_fear,
	fear_levels
);

static byte acid_blast_levels[] = {  11, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_acid_blast(
	 "acid blast", 67, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_acid_blast,
	logic_acid_blast, pre_acid_blast,
	acid_blast_levels
);

static byte waterbreath_levels[] = {  23, 0, 0, 0, 0, 23, 0, 0, 0, 0  };
static GlueSpell_t register_waterbreath(
	 "waterbreath", 68, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_water_breath,
	0, 0,
	waterbreath_levels
);

static byte fly_levels[] = {   7, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fly(
	 "fly", 69, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_flying,
	0, 0,
	fly_levels
);

static byte wither_levels[] = {  0, 15, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_wither(
	 "wither", 70, 6, 20,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_decay,
	logic_decay, pre_decay,
	wither_levels
);

static byte wind_storm_levels[] = {  0, 0, 0, 0, 0, 10, 0, 0, 0, 0  };
static GlueSpell_t register_wind_storm(
	 "wind storm", 71, 12, 15,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_wind_storm,
	logic_wind_storm, pre_wind_storm,
	wind_storm_levels
);

static byte ice_storm_levels[] = {  19, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_ice_storm(
	 "ice storm", 72, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_VIOLENT | TAR_AREA,
	spell_ice_storm,
	logic_ice_storm, pre_ice_storm,
	ice_storm_levels
);

static byte shield_levels[] = {  2, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_shield(
	 "shield", 73, 12, 3,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_shield,
	0, 0,
	shield_levels
);

static byte vampyric_touch_levels[] = {  45, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_vampyric_touch(
	 "vampyric touch", 74, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_vampyric_touch,
	logic_vampyric_touch, pre_vampyric_touch,
	vampyric_touch_levels
);

static byte empathic_heal_levels[] = {  0, 40, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_empathic_heal(
	 "empathic heal", 75, 12, 50,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_NONO,
	spell_empathic_heal,
	0, 0,
	empathic_heal_levels
);

static byte fireshield_levels[] = {   35, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fireshield(
	 "fireshield", 81, 12, 20,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY,
	spell_fireshield,
	logic_fireshield, pre_fireshield,
	fireshield_levels
);

static byte cure_serious_levels[] = {  0, 10, 0, 0, 20, 0, 0, 0, 0, 0  };
static GlueSpell_t register_cure_serious(
	 "cure serious", 83, 12, 13,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_cure_serious,
	logic_cure_serious, pre_cure_serious,
	cure_serious_levels
);

static byte refresh_levels[] = {  0, 19, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_refresh(
	 "refresh", 85, 12, 10,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_refresh,
	logic_refresh, pre_refresh,
	refresh_levels
);

static byte turn_levels[] = {  0, 11, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_turn(
	 "turn", 87, 12, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_turn,
	logic_turn, pre_turn,
	turn_levels
);

static byte succor_levels[] = {  0, 29, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_succor(
	 "succor", 88, 12, 20,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_succor,
	0, 0,
	succor_levels
);

static byte create_light_levels[] = {  6, 6, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_create_light(
	 "create light", 89, 12, 5,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_light,
	0, 0,
	create_light_levels
);

static byte calm_levels[] = {  0, 0, 0, 0, 0, 1, 0, 3, 0, 0  };
static GlueSpell_t register_calm(
	 "calm", 91, 12, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_SELF_NONO,
	spell_calm,
	0, 0,
	calm_levels
);

static byte stone_skin_levels[] = {  25, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_stone_skin(
	 "stone skin", 92, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_stone_skin,
	0, 0,
	stone_skin_levels
);

static byte petrify_levels[] = {  0, 0, 0, 0, 0, 26, 0, 31, 0, 0  };
static GlueSpell_t register_petrify(
	 "petrify", 79, 12, 10,
	WHILE_STANDING,
	TAR_SELF_ONLY,
	spell_petrify,
	0, 0,
	petrify_levels
);

static byte true_sight_levels[] = {  0, 24, 0, 0, 26, 24, 0, 0, 0, 0  };
static GlueSpell_t register_true_sight(
	 "true sight", 94, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_true_seeing,
	logic_true_sight, pre_true_sight,
	true_sight_levels
);

static byte faerie_fire_levels[] = {  0, 0, 0, 0, 0, 14, 0, 19, 0, 0  };
static GlueSpell_t register_faerie_fire(
	 "faerie fire", 96, 12, 10,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_faerie_fire,
	logic_faerie_fire, pre_faerie_fire,
	faerie_fire_levels
);

static byte faerie_fog_levels[] = {  0, 0, 0, 0, 0, 16, 0, 21, 0, 0  };
static GlueSpell_t register_faerie_fog(
	 "faerie fog", 97, 12, 30,
	WHILE_STANDING,
	TAR_IGNORE | TAR_AREA,
	spell_faerie_fog,
	0, 0,
	faerie_fog_levels
);

static byte possession_levels[] = {  0, 31, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_possession(
	 "possession", 98, 12, 40,
	WHILE_STANDING,
	TAR_OBJ_ROOM,
	spell_possession,
	0, 0,
	possession_levels
);

static byte mana_levels[] = {   0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_mana(
	 "mana", 100, 12, 99,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_SELF_ONLY,
	spell_mana,
	0, 0,
	mana_levels
);

static byte astral_walk_levels[] = {  28, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_astral_walk(
	 "astral walk", 101, 12, 100,
	WHILE_STANDING,
	TAR_CHAR_WORLD | TAR_SELF_NONO,
	spell_astral_walk,
	0, 0,
	astral_walk_levels
);

static byte nature_walk_levels[] = {  0, 0, 0, 0, 0, 28, 0, 0, 0, 0  };
static GlueSpell_t register_nature_walk(
	 "nature walk", 129, 12, 100,
	WHILE_STANDING,
	TAR_CHAR_WORLD | TAR_SELF_NONO,
	spell_nature_walk,
	0, 0,
	nature_walk_levels
);

static byte resurrection_levels[] = {  0, 21, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_resurrection(
	 "resurrection", 102, 12, 30,
	WHILE_STANDING,
	TAR_OBJ_ROOM,
	spell_resurrection,
	0, 0,
	resurrection_levels
);

static byte heroes_feast_levels[] = {  0, 39, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_heroes_feast(
	 "heroes feast", 103, 12, 40,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_heroes_feast,
	0, 0,
	heroes_feast_levels
);

static byte group_fly_levels[] = {  47, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_fly(
	 "group fly", 104, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_fly_group,
	0, 0,
	group_fly_levels
);

static byte web_levels[] = {  0, 0, 0, 0, 0, 11, 0, 16, 0, 0  };
static GlueSpell_t register_web(
	 "web", 106, 12, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_web,
	logic_web, pre_web,
	web_levels
);

static byte disintegrate_levels[] = {  0, 45, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_disintegrate(
	 "disintegrate", 109, 6, 50,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_disintegrate,
	logic_disintegrate, pre_disintegrate,
	disintegrate_levels
);

static byte lava_storm_levels[] = {  50, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_lava_storm(
	 "lava storm", 110, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_lava_storm,
	logic_lava_storm, pre_lava_storm,
	lava_storm_levels
);

static byte knowledge_levels[] = {  38, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_knowledge(
	 "knowledge", 111, 12, 30,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_knowledge,
	0, 0,
	knowledge_levels
);

static byte group_armor_levels[] = {  0, 47, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_armor(
	 "group armor", 112, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_armor_group,
	0, 0,
	group_armor_levels
);

static byte group_sight_levels[] = {  0, 48, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_sight(
	 "group sight", 90, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_true_seeing_group,
	0, 0,
	group_sight_levels
);

static byte group_invisible_levels[] = {  48, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_invisible(
	 "group invisible", 114, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_invis_group,
	0, 0,
	group_invisible_levels
);

static byte group_detect_invisible_levels[] = {  48, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_detect_invisible(
	 "group detect invisible", 113, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_dinvis_group,
	0, 0,
	group_detect_invisible_levels
);

static byte group_cure_light_levels[] = {  0, 46, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_cure_light(
	 "group cure light", 115, 12, 30,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_cure_light_group,
	0, 0,
	group_cure_light_levels
);

static byte group_waterbreath_levels[] = {  49, 0, 0, 0, 0, 50, 0, 0, 0, 0  };
static GlueSpell_t register_group_waterbreath(
	 "group waterbreath", 118, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_waterbreath_group,
	0, 0,
	group_waterbreath_levels
);

static byte group_recall_levels[] = {  0, 49, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_group_recall(
	 "group recall", 119, 12, 50,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_recall_group,
	0, 0,
	group_recall_levels
);

static byte golem_levels[] = {   0, 0, 0, 0, 0, 17, 0, 0, 0, 0  };
static GlueSpell_t register_golem(
	 "golem", 116, 12, 30,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_golem,
	0, 0,
	golem_levels
);

static byte mount_levels[] = {   0, 0, 0, 0, 0, 9, 0, 14, 0, 0  };
static GlueSpell_t register_mount(
	 "mount", 117, 12, 25,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_mount,
	0, 0,
	mount_levels
);

static byte fire_ward_levels[] = {  50, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fire_ward(
	 "fire ward", SPELL_WARD_FIRE, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_ward_fire,
	0, 0,
	fire_ward_levels
);

static byte cold_ward_levels[] = {  19, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_cold_ward(
	 "cold ward", SPELL_WARD_COLD, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_ward_cold,
	0, 0,
	cold_ward_levels
);

static byte electric_ward_levels[] = {  31, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_electric_ward(
	 "electric ward", SPELL_WARD_ELEC, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_ward_elec,
	0, 0,
	electric_ward_levels
);

static byte energy_ward_levels[] = {  11, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_energy_ward(
	 "energy ward", SPELL_WARD_ENERGY, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_ward_energy,
	0, 0,
	energy_ward_levels
);

static byte acid_ward_levels[] = {  41, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_acid_ward(
	 "acid ward", SPELL_WARD_ACID, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_ward_acid,
	0, 0,
	acid_ward_levels
);

static byte stone_fist_levels[] = {  20, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_stone_fist(
	 "stone fist", SPELL_STONE_FIST, 12, 10,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF | TAR_SELF_ONLY,
	spell_stone_fist,
	logic_stone_fist, pre_stone_fist,
	stone_fist_levels
);

static byte sneak_levels[] = {  0, 0, 0, 12, 0, 0, 0, 0, 0, 22, 0  };
static GlueSpell_t register_sneak(
	 "sneak", 45, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_sneak, pre_sneak,
	sneak_levels
);

static byte hide_levels[] = {  0, 0, 0, 1, 0, 0, 0, 0, 0, 11, 0  };
static GlueSpell_t register_hide(
	 "hide", 46, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_hide, pre_hide,
	hide_levels
);

static byte steal_levels[] = {  0, 0, 0, 2, 0, 0, 0, 0, 0, 5, 0  };
static GlueSpell_t register_steal(
	 "steal", 47, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	steal_levels
);

static byte throw_levels[] = {  0, 0, 0, 9, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_throw(
	 "throw", 135, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_SELF_NONO | TAR_VIOLENT,
	0,
	0, 0,
	throw_levels
);

static byte backstab_levels[] = {  0, 0, 0, 11, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_backstab(
	 "backstab", 48, 12, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_backstab, pre_backstab,
	backstab_levels
);

static byte pick_lock_levels[] = {  0, 0, 0, 3, 0, 0, 0, 0, 0, 10, 0  };
static GlueSpell_t register_pick_lock(
	 "pick lock", 49, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	pick_lock_levels
);

static byte kick_levels[] = {  0, 0, 1, 0, 1, 0, 0, 0, 0, 0  };
static GlueSpell_t register_kick(
	 "kick", 50, 3, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_FIGHT_VICT | TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_kick, pre_kick,
	kick_levels
);

static byte bash_levels[] = {  0, 0, 2, 0, 2, 0, 0, 0, 30, 0  };
static GlueSpell_t register_bash(
	 "bash", 51, 3, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_FIGHT_VICT | TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_bash, pre_bash,
	bash_levels
);

static byte retreat_levels[] = {  0, 0, 3, 0, 0, 0, 0, 0, 0, 5, 0  };
static GlueSpell_t register_retreat(
	 "retreat", 162, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	retreat_levels
);

static byte rescue_levels[] = {  0, 0, 8, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_rescue(
	 "rescue", 52, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_SELF_NONO | TAR_CHAR_ROOM,
	0,
	0, 0,
	rescue_levels
);

static byte sunray_levels[] = {  0, 0, 0, 0, 0, 4, 0, 0, 0, 0  };
static GlueSpell_t register_sunray(
	 "sunray", 120, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | 	      TAR_SELF_NONO,
	spell_sunray,
	logic_sunray, pre_sunray,
	sunray_levels
);

static byte windwalk_levels[] = {  0, 0, 0, 0, 0, 7, 0, 0, 0, 0  };
static GlueSpell_t register_windwalk(
	 "windwalk", 121, 12, 10,
	WHILE_STANDING,
	TAR_SELF_ONLY,
	spell_windwalk,
	0, 0,
	windwalk_levels
);

static byte moonbeam_levels[] = {  0, 0, 0, 0, 0, 6, 0, 0, 0, 0  };
static GlueSpell_t register_moonbeam(
	 "moonbeam", 122, 12, 5,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_moonbeam,
	0, 0,
	moonbeam_levels
);

static byte goodberry_levels[] = {  0, 0, 0, 0, 0, 5, 0, 0, 0, 0  };
static GlueSpell_t register_goodberry(
	 "goodberry", 123, 12, 5,
	WHILE_STANDING,
	TAR_IGNORE,
	spell_goodberry,
	0, 0,
	goodberry_levels
);

static byte thorn_levels[] = {  0, 0, 0, 0, 0, 1, 0, 0, 0, 0  };
static GlueSpell_t register_thorn(
	 "thorn", 126, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_thorn,
	logic_thorn, pre_thorn,
	thorn_levels
);

static byte vine_levels[] = {  0, 0, 0, 0, 0, 8, 0, 0, 0, 0  };
static GlueSpell_t register_vine(
	 "vine", 128, 6, 15,
	WHILE_STANDING | whFighting,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	spell_vine,
	logic_vine, pre_vine,
	vine_levels
);

static byte creeping_doom_levels[] = {  0, 0, 0, 0, 0, 40, 0, 0, 0, 0  };
static GlueSpell_t register_creeping_doom(
	 "creeping doom", 127, 6, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_creep,
	logic_creeping_doom, pre_creeping_doom,
	creeping_doom_levels
);

static byte camouflage_levels[] = {  0, 0, 0, 0, 0, 13, 0, 18, 0, 0  };
static GlueSpell_t register_camouflage(
	 "camouflage", 80, 12, 10,
	WHILE_STANDING | whFighting,
	TAR_SKILL,
	0,
	logic_camouflage, pre_camouflage,
	camouflage_levels
);

static byte hypnosis_levels[] = {  0, 0, 0, 0, 0, 0, 5, 0, 0, 0  };
static GlueSpell_t register_hypnosis(
	 "hypnosis", 130, 5, 25,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	hypnosis_levels
);

static byte meditate_levels[] = {  0, 0, 0, 0, 0, 0, 9, 0, 0, 0  };
static GlueSpell_t register_meditate(
	 "meditate", 131, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	meditate_levels
);

static byte scry_levels[] = {  0, 0, 0, 0, 0, 0, 7, 0, 0, 0  };
static GlueSpell_t register_scry(
	 "scry", 132, 5, 20,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	scry_levels
);

static byte adrenalize_levels[] = {  0, 0, 0, 0, 0, 0, 22, 0, 0, 0  };
static GlueSpell_t register_adrenalize(
	 "adrenalize", 133, 5, 5,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	0,
	0, 0,
	adrenalize_levels
);

static byte greater_gate_levels[] = {  0, 0, 0, 0, 0, 0, 28, 0, 0, 0  };
static GlueSpell_t register_greater_gate(
	 "greater gate", 134, 5, 120,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	greater_gate_levels
);

static byte vanish_levels[] = {  0, 0, 0, 0, 0, 0, 1, 0, 0, 0  };
static GlueSpell_t register_vanish(
	 "vanish", 136, 5, 5,
	WHILE_STANDING,
	TAR_SKILL | TAR_SELF_ONLY,
	0,
	logic_vanish, pre_vanish,
	vanish_levels
);

static byte lesser_gate_levels[] = {  0, 0, 0, 0, 0, 0, 15, 0, 0, 0  };
static GlueSpell_t register_lesser_gate(
	 "lesser gate", 137, 5, 100,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	lesser_gate_levels
);

static byte canibalize_levels[] = {  0, 0, 0, 0, 0, 0, 17, 0, 0, 0  };
static GlueSpell_t register_canibalize(
	 "canibalize", 138, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	canibalize_levels
);

static byte illusionary_shroud_levels[] = {  0, 0, 0, 0, 0, 0, 15, 0, 0, 0  };
static GlueSpell_t register_illusionary_shroud(
	 "illusionary shroud", 139, 5, 5,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_illusionary_shroud, pre_illusionary_shroud,
	illusionary_shroud_levels
);

static byte phantasmal_killer_levels[] = {  0, 0, 0, 0, 0, 0, 13, 0, 0, 0  };
static GlueSpell_t register_phantasmal_killer(
	 "phantasmal killer", 140, 5, 25,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_phantasmal, pre_phantasmal,
	phantasmal_killer_levels
);

static byte levitate_levels[] = {  0, 0, 0, 0, 0, 0, 6, 0, 0, 0  };
static GlueSpell_t register_levitate(
	 "levitate", 158, 5, 5,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	0,
	0, 0,
	levitate_levels
);

static byte great_sight_levels[] = {  0, 0, 0, 0, 0, 0, 12, 0, 0, 0  };
static GlueSpell_t register_great_sight(
	 "great sight", 142, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	great_sight_levels
);

static byte spell_shield_levels[] = {  0, 0, 0, 0, 0, 0, 18, 0, 0, 0  };
static GlueSpell_t register_spell_shield(
	 "spell shield", 143, 5, 50,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_spell_shield, pre_spell_shield,
	spell_shield_levels
);

static byte brew_levels[] = {  0, 0, 0, 0, 0, 12, 0, 0, 0, 0  };
static GlueSpell_t register_brew(
	 "brew", 144, 5, 15,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	brew_levels
);

static byte tan_levels[] = {  0, 0, 0, 0, 0, 21, 0, 5, 0, 0  };
static GlueSpell_t register_tan(
	 "tan", 145, 5, 15,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	tan_levels
);

static byte blast_levels[] = {  0, 0, 0, 0, 0, 0, 30, 0, 0, 0  };
static GlueSpell_t register_blast(
	 "blast", 146, 5, 25,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_psionic_blast, pre_psionic_blast,
	blast_levels
);

static byte brainstorm_levels[] = {  0, 0, 0, 0, 0, 0, 40, 0, 0, 0  };
static GlueSpell_t register_brainstorm(
	 "brainstorm", SKILL_BRAINSTORM, 5, 50,
	WHILE_STANDING,
	TAR_SKILL | TAR_IGNORE | TAR_VIOLENT | TAR_AREA,
	0,
	0, 0,
	brainstorm_levels
);

static byte combustion_levels[] = {  0, 0, 0, 0, 0, 0, 20, 0, 0, 0  };
static GlueSpell_t register_combustion(
	 "combustion", 159, 5, 20,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	combustion_levels
);

static byte thought_throw_levels[] = {  0, 0, 0, 0, 0, 0, 10, 0, 0, 0  };
static GlueSpell_t register_thought_throw(
	 "thought throw", 160, 5, 15,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	thought_throw_levels
);

static byte constrict_levels[] = {  0, 0, 0, 0, 0, 0, 1, 0, 0, 0  };
static GlueSpell_t register_constrict(
	 "constrict", 161, 5, 10,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	constrict_levels
);

static byte drain_mana_levels[] = {  0, 0, 0, 0, 0, 0, 23, 0, 0, 0  };
static GlueSpell_t register_drain_mana(
	 "drain mana", 157, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	drain_mana_levels
);

static byte layhands_levels[] = {  0, 0, 0, 0, 40, 0, 0, 0, 0, 0  };
static GlueSpell_t register_layhands(
	 "layhands", 147, 5, 35,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	0,
	logic_lay_on_hands, pre_lay_on_hands,
	layhands_levels
);

static byte warcry_levels[] = {  0, 0, 0, 0, 5, 0, 0, 0, 0, 0  };
static GlueSpell_t register_warcry(
	 "warcry", 148, 5, 5,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_holy_warcry, pre_holy_warcry,
	warcry_levels
);

static byte blessing_levels[] = {  0, 0, 0, 0, 30, 0, 0, 0, 0, 0  };
static GlueSpell_t register_blessing(
	 "blessing", 149, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	0,
	0, 0,
	blessing_levels
);

static byte hrescue_levels[] = {  0, 0, 0, 0, 8, 0, 0, 0, 0, 0  };
static GlueSpell_t register_hrescue(
	 "hrescue", 150, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	hrescue_levels
);

static byte thrust_levels[] = {  0, 0, 0, 0, 0, 0, 0, 1, 0, 0  };
static GlueSpell_t register_thrust(
	 "thrust", 151, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_thrust, pre_thrust,
	thrust_levels
);

static byte ration_levels[] = {  0, 0, 0, 0, 0, 0, 0, 2, 0, 0  };
static GlueSpell_t register_ration(
	 "ration", 152, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	ration_levels
);

static byte befriend_levels[] = {  0, 0, 0, 0, 0, 2, 0, 3, 0, 0  };
static GlueSpell_t register_befriend(
	 "befriend", 153, 5, 15,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_SELF_NONO | TAR_VIOLENT,
	0,
	0, 0,
	befriend_levels
);

static byte stun_levels[] = {  0, 0, 0, 0, 0, 0, 0, 5, 0, 0  };
static GlueSpell_t register_stun(
	 "stun", 154, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_stun, pre_stun,
	stun_levels
);

static byte archery_levels[] = {  0, 0, 0, 0, 0, 0, 0, 10, 0, 0  };
static GlueSpell_t register_archery(
	 "archery", 179, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	archery_levels
);

static byte ride_levels[] = {   5,  5,  5,  5,  5,  5,  5,  5,  5, 0  };
static GlueSpell_t register_ride(
	 "ride", 155, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	ride_levels
);

static byte doorbash_levels[] = {  0, 0, 8, 0, 12, 0, 0, 0, 0, 0  };
static GlueSpell_t register_doorbash(
	 "doorbash", 156, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	doorbash_levels
);

static byte track_levels[] = {  0, 0, 15, 10, 15, 0, 0, 10, 0, 0  };
static GlueSpell_t register_track(
	 "track", 180, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	track_levels
);

static byte disarm_levels[] = {  0, 0, 10, 15, 10, 0, 0, 15, 0, 0  };
static GlueSpell_t register_disarm(
	 "disarm", 183, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_disarm, pre_disarm,
	disarm_levels
);

static byte push_levels[] = {  0, 0, 5, 0, 5, 0, 0, 0, 0, 0  };
static GlueSpell_t register_push(
	 "push", 185, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_VIOLENT | TAR_CHAR_ROOM | TAR_SELF_NONO,
	0,
	0, 0,
	push_levels
);

static byte dodge_levels[] = {  0, 0, 4, 7, 8, 0, 0, 8, 0, 7, 0  };
static GlueSpell_t register_dodge(
	 "dodge", 186, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	dodge_levels
);

static byte berserk_levels[] = {  0, 0, 6, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_berserk(
	 "berserk", 187, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	logic_berserk, pre_berserk,
	berserk_levels
);

static byte dual_wield_levels[] = {  0, 0, 10, 15, 0, 0, 0, 5, 20, 25, 0  };
static GlueSpell_t register_dual_wield(
	 "dual wield", SKILL_DUAL_WIELD, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	dual_wield_levels
);

static byte quick_draw_levels[] = {  0, 0, 0, 18, 0, 0, 0, 0, 0, 28, 0  };
static GlueSpell_t register_quick_draw(
	 "quick draw", SKILL_QUICK_DRAW, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	quick_draw_levels
);

static byte trip_levels[] = {  0, 0, 0, 9, 0, 0, 0, 0, 0, 19, 0  };
static GlueSpell_t register_trip(
	 "trip", SKILL_TRIP, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	logic_trip, pre_trip,
	trip_levels
);

static byte circle_levels[] = {  0, 0, 0, 26, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_circle(
	 "circle", SKILL_CIRCLE, 5, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	circle_levels
);

static byte search_levels[] = {  0, 0, 0, 22, 0, 0, 0, 0, 0, 32, 0  };
static GlueSpell_t register_search(
	 "search", SKILL_SEARCH, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	search_levels
);

static byte geyser_levels[] = {  0, 0, 0, 0, 0, 20, 0, 0, 0, 0  };
static GlueSpell_t register_geyser(
	 "geyser", SPELL_GEYSER, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_geyser,
	logic_geyser, pre_geyser,
	geyser_levels
);

static byte fire_breath_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_fire_breath(
	 "fire breath", SPELL_FIRE_BREATH, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_fire_breath,
	0, 0,
	fire_breath_levels
);

static byte poison_gas_breath_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_poison_gas_breath(
	 "poison gas breath", SPELL_POISON_GAS_BREATH, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_poison_gas_breath,
	0, 0,
	poison_gas_breath_levels
);

static byte frost_breath_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_frost_breath(
	 "frost breath", SPELL_FROST_BREATH, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_frost_breath,
	0, 0,
	frost_breath_levels
);

static byte acid_breath_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_acid_breath(
	 "acid breath", SPELL_ACID_BREATH, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_acid_breath,
	0, 0,
	acid_breath_levels
);

static byte lightning_breath_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_lightning_breath(
	 "lightning breath", SPELL_LIGHTNING_BREATH, 12, 30,
	WHILE_STANDING | whFighting,
	TAR_IGNORE | TAR_AREA | TAR_VIOLENT,
	spell_lightning_breath,
	0, 0,
	lightning_breath_levels
);

static byte form_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 3, 0  };
static GlueSpell_t register_form(
	 "form", SKILL_FORM, 5, 5,
	WHILE_STANDING | whFighting,
	TAR_SKILL,
	0,
	0, 0,
	form_levels
);

static byte chameleon_skin_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 10, 0  };
static GlueSpell_t register_chameleon_skin(
	 "chameleon skin", SKILL_CHAMELEON, 5, 5,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	chameleon_skin_levels
);

static byte melt_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 1, 0  };
static GlueSpell_t register_melt(
	 "melt", SKILL_MELT, 5, 10,
	WHILE_RESTING,
	TAR_SKILL,
	0,
	0, 0,
	melt_levels
);

static byte cocoon_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 15, 0  };
static GlueSpell_t register_cocoon(
	 "cocoon", SKILL_REGEN, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	cocoon_levels
);

static byte shift_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 8, 0  };
static GlueSpell_t register_shift(
	 "shift", SKILL_SHIFT, 5, 20,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	shift_levels
);

static byte bind_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 20, 0  };
static GlueSpell_t register_bind(
	 "bind", SKILL_BIND, 5, 5,
	WHILE_STANDING | whFighting,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_FIGHT_VICT | TAR_VIOLENT | TAR_SELF_NONO,
	0,
	0, 0,
	bind_levels
);

static byte contract_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 25, 0  };
static GlueSpell_t register_contract(
	 "contract", SKILL_CONTRACT, 5, 5,
	WHILE_STANDING | whFighting,
	TAR_SKILL | TAR_FIGHT_VICT | TAR_VIOLENT,
	0,
	0, 0,
	contract_levels
);

static byte plate_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 5, 0  };
static GlueSpell_t register_plate(
	 "plate", SKILL_PLATE, 5, 5,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	plate_levels
);

static byte wings_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 6, 0  };
static GlueSpell_t register_wings(
	 "wings", SKILL_WINGS, 5, 5,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	wings_levels
);

static byte gills_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 7, 0  };
static GlueSpell_t register_gills(
	 "gills", SKILL_GILLS, 5, 5,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	gills_levels
);

static byte prayer_levels[] = {  0, 1, 0, 0, 1, 0, 0, 0, 0, 0  };
static GlueSpell_t register_prayer(
	 "prayer", SKILL_PRAYER, 5, 0,
	WHILE_RESTING,
	TAR_SKILL,
	0,
	0, 0,
	prayer_levels
);

static byte thought_fortress_levels[] = {  0, 0, 0, 0, 0, 0, 20, 0, 0 };
static GlueSpell_t register_thought_fortress(
	 "thought fortress", SKILL_THOUGHT_FORTRESS, 5, 30,
	WHILE_STANDING,
	TAR_SKILL | TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	0,
	logic_thought_fortress, pre_thought_fortress,
	thought_fortress_levels
);

static byte parry_levels[] = {  0, 0, 10, 0, 0, 0, 0, 0, 0 };
static GlueSpell_t register_parry(
	 "parry", SKILL_PARRY, 5, 0,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	parry_levels
);

static byte bowyery_levels[] = {  0, 0, 0, 0, 0, 0, 0, 26, 0 };
static GlueSpell_t register_bowyery(
	 "bowyery", SKILL_BOWYERY, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	bowyery_levels
);

static byte fletchery_levels[] = {  0, 0, 0, 0, 0, 0, 0, 16, 0 };
static GlueSpell_t register_fletchery(
	 "fletchery", SKILL_FLETCHERY, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	fletchery_levels
);

static byte consecrate_levels[] = {  0, 35, 0, 0, 60, 0, 0, 0, 0 };
static GlueSpell_t register_consecrate(
	 "consecrate", SKILL_CONSECRATE, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	consecrate_levels
);

static byte last_rite_levels[] = {  0, 5, 0, 0, 20, 0, 0, 0, 0 };
static GlueSpell_t register_last_rite(
	 "last rite", SKILL_LAST_RITE, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	last_rite_levels
);

static byte holy_veil_levels[] = {  0, 7, 0, 0, 20, 0, 0, 0, 0 };
static GlueSpell_t register_holy_veil(
	 "holy veil", SPELL_HOLY_VEIL, 5, 10,
	WHILE_STANDING,
	TAR_SELF_ONLY,
	spell_holy_veil,
	0, 0,
	holy_veil_levels
);

static byte haste_levels[] = {  0, 10, 0, 0, 00, 0, 0, 0, 0 };
static GlueSpell_t register_haste(
	 "haste", SPELL_HASTE, 5, 20,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_DEFAULT_SELF,
	spell_haste,
	0, 0,
	haste_levels
);

static byte slow_levels[] = {  0, 20, 0, 0, 0, 0, 0, 0, 0 };
static GlueSpell_t register_slow(
	 "slow", SPELL_SLOW, 5, 20,
	WHILE_STANDING,
	TAR_CHAR_ROOM | TAR_VIOLENT | TAR_SELF_NONO | TAR_FIGHT_VICT,
	spell_slow,
	0, 0,
	slow_levels
);

static byte sing_levels[] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };
static GlueSpell_t register_sing(
	 "sing", SKILL_SING, 5, 10,
	WHILE_STANDING,
	TAR_SKILL,
	0,
	0, 0,
	sing_levels
);

static byte climb_levels[] = {  0, 0, 0, 3, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_climb(
	 "climb", SKILL_CLIMB, 24, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	climb_levels
);

static byte dirt_throw_levels[] = {  0, 0, 0, 4, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_dirt_throw(
	 "dirt throw", SKILL_DIRT_THROW, 1, 0,
	WHILE_STANDING,
	TAR_SKILL | TAR_VIOLENT,
	NULL,
	NULL, NULL,
	dirt_throw_levels
);

static byte appraise_levels[] = {  0, 0, 0, 6, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_appraise(
	 "appraise", SKILL_APPRAISE, 12, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	appraise_levels
);

static byte sleight_levels[] = {  0, 0, 0, 8, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_sleight(
	 "sleight", SKILL_SLEIGHT, 3, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	sleight_levels
);

static byte spy_levels[] = {  0, 0, 0, 10, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_spy(
	 "spy", SKILL_SPY, 3, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	spy_levels
);

static byte trail_levels[] = {  0, 0, 0, 20, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_trail(
	 "trail", SKILL_TRAIL, 3, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	trail_levels
);

static byte forge_levels[] = {  0, 0, 50, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_forge(
	 "forge", SKILL_FORGE, 3, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	forge_levels
);

static byte repair_levels[] = {  0, 0, 60, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_repair(
	 "repair", SKILL_REPAIR, 3, 0,
	WHILE_STANDING,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	repair_levels
);

static byte charge_levels[] = {  0, 0, 30, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_charge(
	 "charge", SKILL_CHARGE, 3, 0,
	whMounted,
	TAR_SKILL,
	NULL,
	NULL, NULL,
	charge_levels
);

