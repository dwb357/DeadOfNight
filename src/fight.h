#ifndef FIGHT_H
#define FIGHT_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*  $Author: smith $
*  $Date: 2001/12/25 14:03:42 $
*  $Revision: 1.22.4.1 $
*/

#include "structs.h"

int MissileDamage(char_data *ch, char_data *victim,
	          int dam, int attacktype, obj_data* wpn);
void perform_violence(int pulse);
int GetWeaponType(char_data*ch, obj_data **wielded);
int GetWeaponDam(char_data*ch, char_data* vic,
		 obj_data* wielded, int w_type);
int PreProcDam(char_data* ch, int type, int dam);
int WeaponCheck(char_data* ch, char_data* v,
		int type, int dam, obj_data* wpn);
int DamageOneItem(char_data* ch, int dam_type, obj_data* obj);
void death_cries(char_data* ch, char_data* victim, int death_type);
void die(char_data* ch);
void load_messages(void);
void kill_messages(void);
void MakeScrap(char_data* ch, obj_data* obj, int dam_type);
void DamageStuff(char_data* v, int type, int dam);
int SkipImmortals(char_data* v, char_data* ch, int amnt);
int SetVictFighting(char_data *ch, char_data *v);
int SetCharFighting(char_data *ch, char_data *v);
void DamageMessages( char_data *ch, char_data *v, int dam,
		    int attacktype);
int DamageEpilog(char_data *ch, char_data *victim, int death_type);
int Getw_type(obj_data *wielded);
bool IsPiercing(obj_data* weapon);
bool IsPiercing(int dam_type);
void player_attack(char_data* ch, char_data* vict);

extern char PeacefulFlag;

int HitOrMiss(char_data *ch, char_data *victim, int calc_thaco);
int CalcThaco(char_data *ch, obj_data* wpn);
int GetWeaponDam(char_data *ch, char_data *v, 
		 obj_data *wielded, int w_type);
void HitVictim(char_data *ch, char_data *v, int dam, 
	       int type, int w_type, obj_data* w);
void MissVictim(char_data *ch, char_data *v, int type,
	       int w_type, obj_data* w);

int sneak_test(char_data *looker, char_data *ch);

bool parry_check(char_data* attack, char_data* vict, int type);

#endif

