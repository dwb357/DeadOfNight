/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:47 $
*  $Revision: 1.44 $
*/

#include "config.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "utils.h"
#include "utility.h"
#include "track.h"
#include "occur.h"
#include "handler.h"
#include "spelltab.h"
#include "CGuild.h"

#include <cstdarg>

#ifdef __cplusplus
extern "C" {
#endif

    time_t time(time_t*);

#ifdef __cplusplus
}
#endif

int spell_count = 0;
int pulse = 0;

static	char	print_buffer[MAX_STRING_LENGTH];

int print_log(const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    log(print_buffer);

    return len;
}

int print_see_log(char_data*, const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    log(print_buffer);

    return len;
}

void log(const char* mess) {
    fprintf(stderr, "LOG: %s\n", mess);
}

void slog(const char* mess) {
    fprintf(stderr, "SLOG: %s\n", mess);
}

int get_speed(struct char_data*) {
    return 1;
}

void InitABoard(struct obj_data* obj) {}

void act(const char *str, int hide_invisible, char_data *ch,
         obj_data *obj, const void *vict_obj, int type) {}

void add_follower(struct char_data* mob, struct char_data* master, bool quiet) {
    log("add_follower stub called!  You said that would never happen");
    abort();
}

void send_to_char(const char* mesg, struct char_data* ch) {
    fprintf(stderr, "%s: %s", GET_NAME(ch), mesg);
}

void do_return(struct char_data* ch, const char* arg, int cmd) {}

              void write_to_q(const char *txt, struct txt_q *queue) {}

              int CAN_SEE(struct char_data* ch, struct char_data* vict) {
                  return 1;
              }


              /* Calculate the MUD time passed over the last t2-t1 centuries (secs) */
              struct time_info_data mud_time_passed(time_t t2, time_t t1) {
                  long secs;
                  struct time_info_data now;

                  secs = (long) (t2 - t1);

                  now.hours = (secs/SECS_PER_MUD_HOUR) % 24; /* 0..23 hours */
                  secs -= SECS_PER_MUD_HOUR*now.hours;

                  now.day = (secs/SECS_PER_MUD_DAY) % 35; /* 0..34 days  */
                  secs -= SECS_PER_MUD_DAY*now.day;

                  now.month = (secs/SECS_PER_MUD_MONTH) % 17; /* 0..16 months */
                  secs -= SECS_PER_MUD_MONTH*now.month;

                  now.year = (secs/SECS_PER_MUD_YEAR); /* 0..XX? years */

                  return now;
              }



              struct time_info_data age(struct char_data *ch) {
                  struct time_info_data player_age;

                  player_age = mud_time_passed(time(0),ch->birth);

                  player_age.year += 17;	/* All players start at 17 */

                  return(player_age);
              }

              void stop_fighting(struct char_data* ch) {}

              void die_follower(struct char_data* ch) {}

              void Dismount(struct char_data* ch, int pos) {}

              void ThrowRider(struct char_data* ch, int pos) {}

              struct char_data* pop_character(struct char_data* ch) {
                  return NULL;
              }

#if 0
              int total_exp(int level) {
                  extern int exp_table[];

                  int		i, exp;

                  for(i = 0, exp = 0 ; i < level ; ++i)
                      exp += EXP_

                             return exp;
              }
#endif

              int NewSkillSave(struct char_data* ch, struct char_data* vict,
                               int skillNo, int extraMods, long immunes) {
                  return 0;
              }

              void do_look(struct char_data* ch, char* arg, int cmd) {}

              void do_death_trap(struct char_data* v) {}

              void stop_follower(struct char_data* ch, bool expire) {}

              void path_kill(track_path* path) {}

              void stop_opponents(struct char_data* ch, int was_room) {}

              int next_pulse(int wait) {
                  return 0;
              }

              int AddMobProc(char_data*, char const*) {
                  return 0;
              }

              int AddObjProc(obj_data*, char const*) {
                  return 0;
              }

              int AddRoomProc(room_data*, char const*) {
                  return 0;
              }

              bool OccurToMob(char_data*, char_data*, OccurType, long, const char*) {
                  return false;
              }

              bool OccurToObj(obj_data*, char_data*, OccurType, long, const char*) {
                  return false;
              }

              bool OccurToRoom(room_data*, char_data*, OccurType, long, const char*) {
                  return false;
              }

              int EXP_TO_LEVEL(struct char_data* ch, int level) {
                  return 0;
              }

              void add_char_to_hero_list(struct char_data *ch) {}

              void add_char_to_legend_list(struct char_data *ch) {}

              void char_to_world(struct char_data* ch) {}

              void char_from_world(struct char_data* ch) {}

              void obj_to_world(struct obj_data* ch) {}

              void obj_from_world(struct obj_data* ch) {}

              void update_regens(struct char_data* ch, int flags) {}

              void stop_charging(struct char_data* ch) {}

              void queue_mobile_activity(struct char_data* ch) {}

              struct char_data* FindChar(CHARACTER id) {
                  return 0;
              }

              struct obj_data* FindObject(CHARACTER id) {
                  return 0;
              }

              struct obj_data* get_obj_num(int id) {
                  return 0;
              }

              void queue_teleports(room_data*, char_data*) {}
              void queue_teleports(room_data*, obj_data*) {}

              void update_pos(char_data*) {}

              void affected_type::unaffect(void) {}

              void affected_type::affect(void) {}

              int print_ch(struct char_data* ch, const char* fmt, ...) {
                  return 0;
              }

              void ClearHunt(struct char_data* ch) {}

              int SkillCap(struct char_data* ch, int sknum) {
                  return 100;
              }

              spell_info* spell_info::SpellByNumber(int iNumber) {
                  return 0;
              }

              void StartVampire(char_data* rp) {}

              void die(char_data* ch) {}


              void SET_POS(char_data* ch, int pos) {
                  ch->position = pos;
              }

              void count_spirit(obj_data*) {}

              CGuild* CGuild::FindGuild(int num) {
                  return 0;
              }

              int wilderness(char_data* in) {
                  return 0;
              }

              int can_wear_pos(obj_data* obj,int pos) {
                  return FALSE;
              }
