#ifndef UTILITY_H
#define UTILITY_H

/*
*  $Author: dwb $
*  $Date: 1998/10/10 03:19:11 $
*  $Revision: 1.30 $
*/

void slog(const char* str);
void log(const char* str);
int print_log(const char* fmt, ...);
int print_see_log(char_data* ch, const char* fmt, ...);
int print_slog(const char* fmt, ...);
int print_ch(struct char_data* ch, const char* fmt, ...);
int print_room(int room, const char* fmt, ...);
void RiverPulseStuff(int pulse);
void TeleportPulseStuff(int pulse);
void WriteToImmort(const char* mesg, int invis_level);
int CheckColor(struct char_data* s);
int number(int from, int to);
int dice(int number, int size);
int apply_soundproof(struct char_data* ch);
int check_soundproof(struct char_data* ch);
int check_nomagic(struct char_data* ch, int noisy = 1);
struct time_info_data age(struct char_data* ch);
int MobCountInRoom(struct char_data* list);
int RideCheck(struct char_data* ch, int mod);
int MountEgoCheck(struct char_data* ch, struct char_data* horse);
void FallOffMount(struct char_data* ch, struct char_data* vict);
int CountFollowers(struct char_data* ch, struct char_data* target);
int get_average_level(struct char_data* ch);
int IsLevelOk(struct char_data* ch, struct obj_data* obj, bool quiet);
int GetItemClassRestrictions(struct obj_data* obj);
int IsPerson(struct char_data* ch);
int IsHumanoid(struct char_data* ch);
int HasHands(struct char_data* ch);
int IsImmune(struct char_data* ch, int bit);
void SetHunting(struct char_data* ch, struct char_data *tch);
int IsRideable(struct char_data* ch);
int IsAnimal(struct char_data* ch);
int IsUndead(struct char_data* ch);
int IsExtraPlanar(struct char_data* ch);
int ObjVnum(struct obj_data* o);
int LearnFromMistake(struct char_data* ch, int sknum, int silent);
int CheckMeditating(struct char_data* s);
char in_group(struct char_data* ch, struct char_data* ch2);
int IsImmune(struct char_data* ch, int bit);
int IsResist(struct char_data* ch, int bit);
int IsSusc(struct char_data* ch, int bit);
void DevelopHatred(struct char_data* ch, struct char_data* vict);
void GrowPlants(int nothing);
void do_area_attack(int level, struct char_data* ch,
		    void (*proc)(byte level, struct char_data* ch, int type,
				 struct char_data* victim,
				 struct obj_data* obj), int type);
void do_area_spell(int level, struct char_data* ch,
		   void (*proc)(byte level, struct char_data* ch, int type,
				struct char_data* victim,
				struct obj_data* obj), int type);
int NoSummon(struct char_data* ch);
void RestoreChar(struct char_data* ch);
int HasObject(struct char_data* ch, int ob_num);
void CallForGuard(struct char_data* ch, struct char_data* vict,
		  int lev, int area);
int StandUp(struct char_data* ch);
int CheckForBlockedMove(struct char_data* ch, int cmd,
			char* arg, int room, int dir, int clss);
struct char_data* char_holding(struct obj_data* obj);
void FighterMove(struct char_data* ch);
struct time_info_data mud_time_passed(time_t t2, time_t t1);
int can_wear_test(struct char_data *ch, struct obj_data *obj);
void ObjFromCorpse(struct obj_data* c);
void gain_exp(struct char_data* ch, int gain, bool quiet);
void drop_level(struct char_data* ch, int clss);
int IsOoze(struct char_data *ch);
int IsFeathered( struct char_data *ch);
int IsLarge( struct char_data *ch);
int SecurityCheck(char *arg, char *site);
void CountChBits(struct char_data *ch, int flag, int fail, int *count);
int IsMindless( struct char_data *ch);
int DoPsiSaveCheck(struct char_data *vict);
void ShifterTargetReaction (struct char_data *ch, struct char_data *targ);
void DoesDisruptSpellAff(struct char_data *ch, struct obj_data *obj, int flag, int skillnum, int limit, int *count);
void DoesDisruptAffect(struct char_data *ch, struct obj_data *obj, int *count);
int IsGiantish( struct char_data *ch);

void object_list_new_owner(struct obj_data *list, struct char_data *ch);

void push_character(struct char_data* ch, struct char_data* new_ch);
struct char_data* pop_character(struct char_data* ch);
struct char_data* real_character(struct char_data* ch);
struct char_data* curr_character(struct char_data* ch);
void StuffToRoom(struct char_data* ch, int in_room);

void set_descriptor(struct char_data* ch, struct descriptor_data* desc);
int check_convict(struct char_data* ch, struct char_data* keeper);
void launch_hunter(int level);

struct time_info_data real_time_passed(time_t t2, time_t t1);

int total_exp(int level);

int travel_check(struct char_data* ch, struct char_data* vict);
int track_to_room(struct char_data* ch, int room_nr,
		  int depth, int flags);
int track_to_char(struct char_data* ch, struct char_data* vict,
		  int depth, int flags);

int GetRealLevel(struct char_data* ch);

time_t file_mtime(const char* fname);

int IsEncumbered(struct char_data *ch, int *encamt);
int IsRacialEnviro(struct char_data *ch, struct room_data *from_here, 
                   struct room_data *to_here, int sect);

int ScanAffects(struct char_data *ch, struct obj_data *o);
int LegitImp( struct char_data *ch);

#define UseColor(vict, color)	\
	(IS_SET(vict->flags, PLR_COLOR) ? color : "")

void update_hostname(struct descriptor_data* desc);
void check_hostname(struct descriptor_data* desc);

int MultiScale(struct char_data* ch);

int wilderness(struct char_data *ch);
int underwater(struct char_data *ch);

void ClearHunt (struct char_data *ch);

int GetDamage(struct obj_data *w, struct char_data *ch);
int GetArmor(struct obj_data *w, struct char_data *ch);
int GetDamBonus(struct obj_data *w);
int GetHandDamage(struct char_data *ch);

void appear(char_data* ch);
void unmeditate(char_data* ch);
void unsneak(char_data* ch);
void unhide(char_data* ch);

int SkillCap(struct char_data* ch, int skillno);

char_data* FindAnnoy(char_data* ch);

#endif
