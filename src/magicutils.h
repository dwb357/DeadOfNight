/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

#ifndef MAGICUTILS_H
#define MAGICUTILS_H

void SwitchStuff(struct char_data* giver, struct char_data* taker);
void FailCharm(struct char_data* victim, struct char_data* ch);
void FailSleep(struct char_data* victim, struct char_data* ch);
void FailPara(struct char_data* victim, struct char_data* ch);
void FailCalm(struct char_data* victim, struct char_data* ch);
void RawSummon(struct char_data* v, struct char_data* ch);
int wilderness(struct char_data *ch);
void MakeCharmed(struct char_data* caster, struct char_data* victim,
		 int level, int spell_type, int bonus);
affected_type* MakeAffect(struct char_data* caster,
			  struct char_data* target,
			  int spell_type, int aff_type,
			  int duration, int mana_cost,
			  ...);		// modifier, location, bitvector

int underwater(struct char_data *ch);

#endif
