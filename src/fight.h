#ifndef FIGHT_H
#define FIGHT_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*  $Author: smith $
*  $Date: 2002/01/18 15:54:47 $
*  $Revision: 1.25 $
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
void range_hit(char_data *ch, char_data *targ, obj_data
               *missile, int dir, int range);
int check_peaceful(char_data* ch, const char* msg);
void hit(char_data* ch, char_data* victim, int type);
void raw_kill(char_data* ch);
int damage(char_data* ch, char_data* vict,
           int dam, int attacktype, obj_data* wpn);
int DamageOneItem(char_data* ch, int dam_type, obj_data* obj);
void stop_fighting(char_data* ch);
void set_fighting(char_data* ch, char_data* opp, char_data* bad_guy);
void switch_fighting(char_data* ch, char_data* opp, char_data* bad_guy);
void stop_opponents(char_data* ch, int was_room);
int StartFight(char_data* ch, char_data* opp, bool verbose, bool attack, char_data* bad_guy);
void shoot(char_data* ch, char_data* victim);
void update_pos(char_data* vict);
void death_cry(char_data* ch);
void death_cries(char_data* ch, char_data* victim, int death_type);
void load_messages(void);
void kill_messages(void);
char_data* FindAnAttacker(char_data* ch);
char_data* FindVictim(char_data* ch, bool metaAgg = false);
void RemAllAffects(char_data* ch);
void die(char_data* ch);
void make_corpse(char_data* ch);
void MakeScrap(char_data* ch, obj_data* obj, int dam_type);
void DamageStuff(char_data* v, int type, int dam);
int SkipImmortals(char_data* v, char_data* ch, int amnt);
int SetVictFighting(char_data *ch, char_data *v);
int SetCharFighting(char_data *ch, char_data *v);
void DamageMessages( char_data *ch, char_data *v, int dam,
                     int attacktype);
int DamageEpilog(char_data *ch, char_data *victim, int death_type);
int is_charging(char_data* charger, char_data* chargee);
void stop_charging(char_data* charger);
void set_charging(char_data* ch, char_data* targ, int dir);
int next_combat(char_data* ch);
int get_speed(char_data* ch);
int Getw_type(obj_data *wielded);
bool IsPiercing(obj_data* weapon);
bool IsPiercing(int dam_type);
void player_attack(char_data* ch, char_data* vict, char_data* bad_guy);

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

