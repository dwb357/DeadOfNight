/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:14:59 $
*  $Revision: 1.25 $
*/

#include "system.h"
#include "structs.h"
#include "spells.h"
#include "engine.h"
#include "smart_mobs.h"
#include "spec.h"
#include "multiclass.h"
#include "utils.h"
#include "interp.h"
#include "timers.h"
#include "db.h"
#include "find.h"
#include "vnum.h"
/*** smart procs for rivendell mobs ***/

bool rivendell_guard (char_data *targ, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BASH, SKILL_KICK, SKILL_HOLY_WARCRY, SKILL_DISARM, 0},
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_CRITIC,
                                            SPELL_CURE_SERIOUS, SKILL_LAY_ON_HANDS, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
                                            SPELL_CURE_CRITIC, SKILL_LAY_ON_HANDS, 0},
                                           {0}
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 100, 100);
        init_skills(targ, PALADIN_LEVEL_IND);
        return true;

    case occurIdle:
        if(attack_evil(targ, ch, type, cmd, arg, sp))
            return true;

    case occurCombat:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}

bool rivendell_gandalf(char_data *targ, char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_ICE_STORM, SPELL_CHAIN_ELECTROCUTION,
                                            SPELL_ACID_RAIN, SPELL_LAVA_STORM, 0},
                                           {SPELL_DISPEL_MAGIC, 0},
                                           {SPELL_FROST_CLOUD, SPELL_ACID_BLAST, SPELL_FIREBALL,
                                            SPELL_ELECTRIC_FIRE, SPELL_ENERGY_DRAIN, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, SPELL_FIRESHIELD, SPELL_STONE_FIST, 0},
                                           {SPELL_HEAL, SPELL_INVISIBLE, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 200, 100);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, MAGE_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);
    default:
        return false;
    }

    return false;
}

bool weaponsmaster(char_data *targ, char_data *ch,
                  OccurType type, int cmd, const void *arg,
                  SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_THRUST, SKILL_BASH, SKILL_BERSERK, SKILL_KICK, 0},
                                           {SPELL_HEAL, SPELL_DISINTEGRATE, SKILL_DISARM, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, SPELL_HEAL, SKILL_CAMOUFLAGE, 0},
                                           {0}
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 200, 200);
        init_skills(targ, WARRIOR_LEVEL_IND);
        init_skills(targ, RANGER_LEVEL_IND);
        init_skills(targ, CLERIC_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);
    default:
        return false;
    }

    return false;
}

bool nightmare (char_data *targ, char_data *ch,
               OccurType type, int cmd, const void *arg,
               SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_CREEPING_DOOM, SPELL_LAVA_STORM, SPELL_ICE_STORM,
                                            SPELL_ACID_RAIN, SPELL_POISON_GAS, SPELL_CHAIN_ELECTROCUTION, 0},
                                           {SPELL_DISPEL_MAGIC, 0},
                                           {SPELL_FROST_CLOUD, SPELL_ACID_BLAST, SPELL_FIREBALL,
                                            SPELL_ELECTRIC_FIRE, SPELL_VAMPYRIC_TOUCH, SPELL_DISINTEGRATE,
                                            SKILL_PSIONIC_BLAST, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, SPELL_FIRESHIELD, SPELL_STONE_FIST, SPELL_HEAL, 0},
                                           {SPELL_INVISIBLE, SKILL_THOUGHT_FORTRESS, 0},
                                           {SKILL_HIDE, SKILL_SNEAK, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 200, 200);
        init_skills(targ, DRUID_LEVEL_IND);
        init_skills(targ, MAGE_LEVEL_IND);
        init_skills(targ, PSI_LEVEL_IND);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, RANGER_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);
    default: 
        return false;
    }

    return false;
}

/*** generic procs for use with standard single class mobs ***/
bool generic_smart_mob(char_data* targ, char_data* opp,
                      OccurType type, int clss,
                      int fight[][MAX_SET_SIZE], int peace[][MAX_SET_SIZE]) {
    switch(type) {
    case occurCreate:
        init_atts(targ, 100, 100);
        init_skills(targ, clss);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, opp, fight, peace);

    default:
        return false;
    }

    return false;
}

bool generic_mage(char_data *targ, char_data *ch,
                 OccurType type, int cmd, const void *arg,
                 SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_DISPEL_MAGIC, 0},
                                           {SPELL_ICE_STORM, SPELL_CHAIN_ELECTROCUTION, SPELL_ACID_RAIN,
                                            SPELL_LAVA_STORM, 0},
                                           {SPELL_ELECTRIC_FIRE, SPELL_ACID_BLAST, SPELL_FIREBALL,
                                            SPELL_FROST_CLOUD, 0},
                                           {SPELL_CHILL_TOUCH, SPELL_BURNING_HANDS, SPELL_SHOCKING_GRASP,
                                            SPELL_ENERGY_DRAIN, SPELL_ELECTROCUTE, SPELL_FIRE_WIND,
                                            SPELL_FLAMESTRIKE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_FIRESHIELD, SPELL_STONE_FIST, SPELL_INVISIBLE, 0},
                                           {SPELL_ASTRAL_WALK, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, MAGE_LEVEL_IND, fight, peace);
}

bool generic_cleric(char_data *targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_POISON_GAS, 0},
                                           {SPELL_HARMFUL_TOUCH, SPELL_WITHER, SPELL_RUPTURE, SPELL_IMPLODE,
                                            SPELL_DISINTEGRATE, SPELL_HEAL, SPELL_PARALYSIS, 0},
                                           {SPELL_WEAKNESS, SPELL_BLINDNESS, SPELL_POISON,
                                            SPELL_CURSE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, 0},
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
                                            SPELL_CURE_CRITIC, SPELL_HEAL, SPELL_REMOVE_CURSE,
                                            SPELL_TRUE_SIGHT, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, CLERIC_LEVEL_IND, fight, peace);
}

bool generic_thief(char_data *targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BACKSTAB, SKILL_CIRCLE, SKILL_DIRT_THROW, 0},
                                           {SKILL_DISARM, SKILL_TRIP, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_HIDE, SKILL_SNEAK, 0},
                                           {SKILL_STEAL, 0 },
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, THIEF_LEVEL_IND, fight, peace);
}

bool generic_warrior(char_data *targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BERSERK, 0},
                                           {SKILL_BASH, SKILL_KICK, SKILL_DISARM, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, WARRIOR_LEVEL_IND, fight, peace);
}

bool generic_paladin(char_data *targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BASH, SKILL_KICK, SKILL_HOLY_WARCRY, SKILL_DISARM, 0},
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_CRITIC,
                                            SPELL_CURE_SERIOUS, SKILL_LAY_ON_HANDS, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
                                            SPELL_CURE_CRITIC, SKILL_LAY_ON_HANDS, SPELL_TRUE_SIGHT, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, PALADIN_LEVEL_IND, fight, peace);
}

bool generic_druid(char_data *targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_CREEPING_DOOM, SPELL_GEYSER, SPELL_EARTHQUAKE,
                                            SPELL_WIND_STORM, 0},
                                           {SPELL_CALL_LIGHTNING, SPELL_THORN, SPELL_VINE, SPELL_SUNRAY, 0 },
                                           {SPELL_FAERIE_FIRE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_CAMOUFLAGE, SPELL_TRUE_SIGHT, 0},
                                           {SPELL_NATURE_WALK, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, DRUID_LEVEL_IND, fight, peace);
}

bool generic_psi(char_data *targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_DRAIN_MANA, 0},
                                           {SKILL_PSIONIC_BLAST, SKILL_PHANTASMAL, SPELL_FEAR, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_THOUGHT_FORTRESS, SKILL_SPELL_SHIELD, SKILL_INVIS,
                                            SKILL_ILLUSIONARY_SHROUD, 0},
                                           {SKILL_LESSER_GATE, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, PSI_LEVEL_IND, fight, peace);
}


bool generic_ranger(char_data *targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_STUN, 0},
                                           {SKILL_THRUST, SPELL_WEB, SPELL_FAERIE_FIRE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_CAMOUFLAGE, 0},
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, RANGER_LEVEL_IND, fight, peace);
}

bool retarded_bard(char_data *targ, char_data *ch,
                 OccurType type, int cmd, const void *arg,
                 SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_TRIP, SKILL_DISARM, SKILL_TAUNT, 0},
                                           {SKILL_DODGE, SKILL_DANCE, 0},
                                           {0}
                                       };

    static int peace[][MAX_SET_SIZE] = {
                                           {0}
                                       };

    return generic_smart_mob(targ, ch, type, BARD_LEVEL_IND, fight, peace);
}

/* slightly smarter bard */

bool generic_bard(char_data *targ, char_data *ch,
                  OccurType type, int cmd, const void *arg,
                  SpecialProc *sp) {
    room_data* rp = 0;
    bool make_drum;
    obj_data* obj = 0;

    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_TRIP, SKILL_DISARM, SKILL_TAUNT, SKILL_RIDDLE, 0},
                                           {SKILL_DODGE, SKILL_DANCE, 0},
                                           {0}
                                       };

    static int peace[][MAX_SET_SIZE] = {
                                           {SONG_SUGAR_PLUM, SONG_WAR, SONG_BLESS, SONG_ANGEL, SONG_HIHO, 0},
                                           {0}
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 100, 100);
        init_skills(targ, BARD_LEVEL_IND);
        return true;

    case occurIdle:
        make_drum = false;

        if( (targ->equipment[WEAR_ONHAND]) == 0 &&
                (targ->equipment[WEAR_OFFHAND]) == 0 )
            make_drum = true;

        if( make_drum )
            if( has_instrument( targ, INSTRUMENT_PERCUSSION ) )
                make_drum = false;

        if( make_drum )
            if( !(rp = real_roomp( targ->in_room ) ) )
                make_drum = false;

        if( make_drum )
            if( rp->sector_type != SECT_FOREST )
                make_drum = false;

        if( IS_SET(targ->mob_act, ACT_INTER) ||
                targ->timers[CRAFT_TIMER] ) {
            make_drum = false;
            return false;
        }

        if( make_drum ) {
            command_interpreter(targ, "craft drum", 1);
            return false;
        } else
            return do_abilities(targ, NULL, fight, peace);

    case occurTimeOut:
        if( (targ->equipment[WEAR_ONHAND]) == 0 &&
                (targ->equipment[WEAR_OFFHAND]) == 0 )
            if( (obj = get_obj_in_list_num(OBJ_DRUM, targ->carrying)))
                command_interpreter(targ, "hold drum", 1 );
        return true;

    case occurFume:
    case occurCombat:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}
