/*
*  $Author: dwb $
*  $Date: 1997/12/19 20:50:34 $
*  $Revision: 1.6 $
*/

#ifndef MAGICUTILS_H
#define MAGICUTILS_H

void SwitchStuff(char_data* giver, char_data* taker);
void FailCharm(char_data* victim, char_data* ch);
void FailSleep(char_data* victim, char_data* ch);
void FailPara(char_data* victim, char_data* ch);
void FailCalm(char_data* victim, char_data* ch);
void RawSummon(char_data* v, char_data* ch);

void MakeCharmed(char_data* caster, char_data* victim,
		 int level, int spell_type, int bonus,
		 int mana_cost);

inline int  CHARM_COST(char_data* vict, char_data* cast) 
{
    return (GET_MAX_LEVEL(vict) + 9) / 10;
};

inline void MakeCharmed(char_data* caster, char_data* victim,
		 int level, int spell_type, int bonus)
{
    MakeCharmed(caster, victim, level, spell_type, 
		bonus, CHARM_COST(victim, caster));
}

inline void MakeCharmed(char_data* caster, char_data* victim)
{
    MakeCharmed(caster, victim, GET_MAX_LEVEL(caster), 0, 0, 0);
}

affected_type* MakeAffect(char_data* caster,
			  char_data* target,
			  int spell_type, int aff_type,
			  int duration, int mana_cost,
			  ...);		// modifier, location, bitvector

int summon_check(char_data* ch);

#endif
