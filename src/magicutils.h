#ifndef MAGICUTILS_H
#define MAGICUTILS_H

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/16 07:36:24 $
*  $Revision: 1.14.2.3 $
*/

#include "structs.h"
#include "utils.h"

void SwitchStuff(char_data* giver, char_data* taker);
void FailCharm(char_data* victim, char_data* ch);
void FailSleep(char_data* victim, char_data* ch);
void FailPara(char_data* victim, char_data* ch);
void FailCalm(char_data* victim, char_data* ch);
void RawSummon(char_data* v, char_data* ch);

void MakeCharmed(char_data* caster, char_data* victim,
                 int level, int spell_type, int bonus,
                 int mana_cost, bool summoned);

inline int  CHARM_COST(char_data* vict, char_data* cast) {
    return (GET_MAX_LEVEL(vict) + 9) / 10;
};

inline void MakeCharmed(char_data* caster, char_data* victim,
                        int level, int spell_type, int bonus,
                        bool summoned = TRUE) {
    MakeCharmed(caster, victim, level, spell_type,
                bonus, CHARM_COST(victim, caster), summoned);
}

inline void MakeCharmed(char_data* caster, char_data* victim,
                        bool summoned = TRUE) {
    MakeCharmed(caster, victim, GET_MAX_LEVEL(caster),
                0, 0, 0, summoned);
}

affected_type* MakeAffect(game_data* caster,
                          game_data* target,
                          int spell_type, int aff_type,
                          int duration, int mana_cost,
                          ...);		// modifier, location, bitvector
affected_type* MakeAffect(game_data* caster,
			  game_data* target,
			  int spell_type,
			  int aff_type,
			  int duration,
			  int mana_cost,
			  int affect_count,
			  affected_type::raw_affect* affects);
affected_type* MakeAffect(game_data* caster,
			  game_data* target,
			  int spell_type,
			  int aff_type,
			  int duration,
			  int mana_cost,
			  int affect_count,
			  affected_type::raw_affect* affects);

int summon_check(char_data* ch);
void identify(char_data* ch, obj_data* obj);

#endif
