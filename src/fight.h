#ifndef FIGHT_H
#define FIGHT_H

/*
*  $Author: dwb $
*  $Date: 1998/07/17 07:35:33 $
*  $Revision: 1.12 $
*/

int MissileDamage(struct char_data *ch, struct char_data *victim,
	          int dam, int attacktype, struct obj_data* wpn);
void perform_violence(int pulse);
int GetWeaponType(struct char_data*ch, struct obj_data **wielded);
int GetWeaponDam(struct char_data*ch, struct char_data* vic,
		 struct obj_data* wielded, int w_type);
int PreProcDam(struct char_data* ch, int type, int dam);
int WeaponCheck(struct char_data* ch, struct char_data* v,
		int type, int dam, struct obj_data* wpn);
void range_hit(struct char_data *ch, struct char_data *targ, struct obj_data
 	      *missile, int dir, int range);
int check_peaceful(struct char_data* ch, const char* msg);
void hit(struct char_data* ch, struct char_data* victim, int type);
void raw_kill(struct char_data* ch);
int damage(struct char_data* ch, struct char_data* vict,
	   int dam, int attacktype, struct obj_data* wpn);
int DamageOneItem(struct char_data* ch, int dam_type, struct obj_data* obj);
void stop_fighting(struct char_data* ch);
void set_fighting(struct char_data* ch, struct char_data* opp);
void switch_fighting(struct char_data* ch, struct char_data* opp);
void stop_opponents(struct char_data* ch, int was_room);
int StartFight(struct char_data* ch, struct char_data* opp, bool verbose, bool attack);
void shoot(struct char_data* ch, struct char_data* victim);
void update_pos(struct char_data* vict);
void death_cry(struct char_data* ch);
void load_messages(void);
void kill_messages(void);
struct char_data* FindAnAttacker(struct char_data* ch);
struct char_data* FindAnyVictim(struct char_data* ch);
struct char_data* FindVictim(struct char_data* ch);
struct char_data* FindMetaVictim(struct char_data* ch);
void RemAllAffects(struct char_data* ch);
void die(struct char_data* ch);
void make_corpse(struct char_data* ch);
void MakeScrap(struct char_data* ch, struct obj_data* obj, int dam_type);
void DamageStuff(struct char_data* v, int type, int dam);
int SkipImmortals(struct char_data* v, int amnt);
int SetVictFighting(struct char_data *ch, struct char_data *v);
int SetCharFighting(struct char_data *ch, struct char_data *v);
void DamageMessages( struct char_data *ch, struct char_data *v, int dam,
		    int attacktype);
int DamageEpilog(struct char_data *ch, struct char_data *victim);
int is_charging(struct char_data* charger, struct char_data* chargee);
void stop_charging(struct char_data* charger);
void set_charging(struct char_data* ch, struct char_data* targ, int dir);
int next_combat(struct char_data* ch);
int get_speed(struct char_data* ch);
int Getw_type(struct obj_data *wielded);
bool IsPiercing(struct obj_data* weapon);
bool IsPiercing(int dam_type);

extern char PeacefulFlag;

int HitOrMiss(struct char_data *ch, struct char_data *victim, int calc_thaco);
int CalcThaco(struct char_data *ch, struct obj_data* wpn);
int GetWeaponDam(struct char_data *ch, struct char_data *v, 
		 struct obj_data *wielded, int w_type);
void HitVictim(struct char_data *ch, struct char_data *v, int dam, 
	       int type, int w_type, struct obj_data* w);
void MissVictim(struct char_data *ch, struct char_data *v, int type,
	       int w_type, struct obj_data* w);

int sneak_test (struct char_data *looker, struct char_data *ch);

#endif

