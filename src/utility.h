#ifndef UTILITY_H
#define UTILITY_H

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:19 $
*  $Revision: 1.57 $
*/

#include "structs.h"
#include "utils.h"

void slog(const char* str);
void log(const char* str);
int print_log(const char* fmt, ...);
int print_see_log(char_data* ch, const char* fmt, ...);
int print_slog(const char* fmt, ...);
int print_ch(char_data* ch, const char* fmt, ...);
int print_room(int room, const char* fmt, ...);
void RiverPulseStuff(int pulse);
void TeleportPulseStuff(int pulse);
void WriteToImmort(const char* mesg, int invis_level);
int CheckColor(char_data* s);
int apply_soundproof(char_data* ch);
int check_soundproof(char_data* ch);
int check_nomagic(char_data* ch, int noisy = 1);
time_info_data age(char_data* ch);

inline int MobCountInRoom(room_data* rp) {
    return rp->people.size();
}

int RideCheck(char_data* ch, int mod);
int MountEgoCheck(char_data* ch, char_data* horse);
void FallOffMount(char_data* ch, char_data* vict);
int CountFollowers(char_data* ch, char_data* target);
int get_average_level(char_data* ch);
int IsLevelOk(char_data* ch, obj_data* obj, bool quiet);
int GetItemClassRestrictions(obj_data* obj);
int IsPerson(char_data* ch);
int IsHumanoid(char_data* ch);
int HasHands(char_data* ch);
int IsImmune(char_data* ch, int bit);
void SetHunting(char_data* ch, char_data *tch);
int IsRideable(char_data* ch);
int IsAnimal(char_data* ch);
int IsUndead(char_data* ch);
int IsExtraPlanar(char_data* ch);
int IsVampire(char_data* ch);

int ObjVnum(obj_data* o);
int LearnFromMistake(char_data* ch, int sknum, int silent);
int CheckMeditating(char_data* s);
char in_group(char_data* ch, char_data* ch2);
int IsImmune(char_data* ch, int bit);
int IsResist(char_data* ch, int bit);
int IsSusc(char_data* ch, int bit);
void DevelopHatred(char_data* ch, char_data* vict);
void GrowPlants(int nothing);
void do_area_attack(int level, char_data* ch,
                    void (*proc)(byte level, char_data* ch, int type,
                                 char_data* victim,
                                 obj_data* obj), int type);
void do_area_spell(int level, char_data* ch,
                   void (*proc)(byte level, char_data* ch, int type,
                                char_data* victim,
                                obj_data* obj), int type);
int NoSummon(char_data* ch);
void RestoreChar(char_data* ch);
obj_data* HasObject(char_data* ch, int ob_num);
void CallForGuard(char_data* ch, char_data* vict,
                  int lev, int area);
int StandUp(char_data* ch);
int CheckForBlockedMove(char_data* ch, int cmd,
                        char* arg, int room, int dir, int clss);
char_data* char_holding(obj_data* obj);
void FighterMove(char_data* ch);
time_info_data mud_time_passed(time_t t2, time_t t1);
int can_wear_test(char_data *ch, obj_data *obj);
int can_wear_pos(obj_data *obj, int pos);
void ObjFromCorpse(obj_data* c);
void gain_exp(char_data* ch, experience_t gain, bool quiet);
void drop_level(char_data* ch, int clss);
int IsOoze(char_data *ch);
int IsFeathered( char_data *ch);
int IsLarge( char_data *ch);
int SecurityCheck(char *arg, char *site);
void CountChBits(char_data *ch, int flag, int fail, int *count);
void ShifterTargetReaction (char_data *ch, char_data *targ);
void DoesDisruptSpellAff(char_data *ch, obj_data *obj, int flag, int skillnum, int limit, int *count);
void DoesDisruptAffect(char_data *ch, obj_data *obj, int *count);
int IsGiantish( char_data *ch);

void push_character(char_data* ch, char_data* new_ch);
char_data* pop_character(char_data* ch);
char_data* real_character(char_data* ch);
char_data* curr_character(char_data* ch);
void StuffToRoom(char_data* ch, int in_room);

void set_descriptor(char_data* ch, descriptor_data* desc);
int check_convict(char_data* ch, char_data* keeper);
void launch_hunter(int level);

time_info_data real_time_passed(time_t t2, time_t t1);

experience_t total_exp(int level);

int travel_check(char_data* ch, char_data* vict);
int track_to_room(char_data* ch, int room_nr,
                  int depth, int flags);
int track_to_char(char_data* ch, char_data* vict,
                  int depth, int flags);

int GetRealLevel(char_data* ch);

time_t file_mtime(const char* fname);

int IsEncumbered(char_data *ch, int *encamt);
int IsRacialEnviro(char_data *ch, room_data *from_here,
                   room_data *to_here, int sect);

int ScanAffects(char_data *ch, obj_data *o);
int LegitImp( char_data *ch);

#define UseColor(vict, color)	\
	(IS_SET(vict->flags, PLR_COLOR) ? color : "")

void update_hostname(descriptor_data* desc);
void check_hostname(descriptor_data* desc);

int MultiScale(char_data* ch);

int wilderness(char_data *ch);
int underwater(char_data *ch);
bool indoors(char_data* ch);

bool IsCorpse(obj_data* obj);

void ClearHunt (char_data *ch);

int GetDamage(obj_data *w, char_data *ch);
int GetArmor(obj_data *w, char_data *ch);
int GetDamBonus(obj_data *w);
int GetHandDamage(char_data *ch);

void appear(char_data* ch);
void unmeditate(char_data* ch);
void unsneak(char_data* ch);
void unhide(char_data* ch);

int SkillCap(char_data* ch, int skillno);

char_data* FindAnnoy(char_data* ch);

bool is_mobname(const char* name);
bool legal_name(const char* name);

void LoadIllegalNames(void);
void UnLoadIllegalNames(void);
void MakeIllegalName(const char* name, int days = DEFAULT_BLACKLIST);

void ConditionMessages(char_data* ch);

inline bool IsHungry(char_data* ch) {
    // vampires don't get hungry, just thirsty
    if(IsVampire(ch))
        return false;

    return ch->conditions[FULL] != -1 && ch->conditions[FULL] < 2;
}

inline bool IsThirsty(char_data* ch) {
    return ch->conditions[THIRST] != -1 && ch->conditions[THIRST] < 2;
}

inline bool IsStarved(char_data* ch) {
    // vampires don't get hungry, just thirsty
    return (IS_NPC(ch) || IsVampire(ch)) ? false : ch->conditions[FULL] == 0;
}

inline bool IsParched(char_data* ch) {
    return IS_NPC(ch) ? false : ch->conditions[THIRST] == 0;
}

inline bool IsDrunk(char_data* ch) {
    return ch->conditions[DRUNK] > 0;
}

int get_raw_con(char_data* ch);

inline bool is_stealthy(char_data* looker, char_data* lookee) {
    return (IS_SET(lookee->flags, PLR_STEALTH) &&
            GET_TRUST(lookee) > GET_TRUST(looker));
}

void	CreateUndead(int room, int vnum);
void	RaiseUndead(void);
void	SettleUndead(void);
void	count_spirit(obj_data* obj);

bool	IsPhysicalDamage(int type);

char*	ClassNames( char_data *ch, char* buf);

bool	can_carry_gold(char_data* ch, char_data* giver, int gold, bool verbose);

experience_t	MaxExpPerKill(char_data* ch);

#endif
