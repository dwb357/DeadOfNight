/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/04/10 10:59:56 $
*  $Revision: 1.64 $
*/

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "utility.h"
#include "track.h"
#include "occur.h"
#include "handler.h"
#include "spelltab.h"
#include "CGuild.h"
#include "recept.h"

#include <cstdarg>

game_list<event_t*>             delete_event_list;
long event_t::currentMax = 1;
map<EVENTDATA, event_t*> event_t::event_hash;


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

int print_slog(const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    slog(print_buffer);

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

int get_speed(char_data*) {
    return 1;
}

void InitABoard(obj_data* obj) {}

void act(const char *str, bool hide_invisible, char_data *ch,
         const obj_data *obj, const void *vict_obj, int type) {}

void add_follower(char_data* mob, char_data* master, bool quiet) {
    log("add_follower stub called!  You said that would never happen");
    abort();
}

void send_to_char(const char* mesg, const char_data* ch) {
    fprintf(stderr, "%s: %s", GET_NAME(ch).c_str(), mesg);
}

void do_return(COMMAND_ARGS) {}

void write_to_q(const char *txt, txt_q *queue) {}

bool CAN_SEE(const char_data* ch, const char_data* vict) {
    return true;
}


/* Calculate the MUD time passed over the last t2-t1 centuries (secs) */
time_info_data mud_time_passed(time_t t2, time_t t1) {
    time_t secs;
    time_info_data now;

    secs = (t2 - t1);

    now.hours = (secs/SECS_PER_MUD_HOUR) % 24; /* 0..23 hours */
    secs -= SECS_PER_MUD_HOUR*now.hours;

    now.day = (secs/SECS_PER_MUD_DAY) % 35; /* 0..34 days  */
    secs -= SECS_PER_MUD_DAY*now.day;

    now.month = (secs/SECS_PER_MUD_MONTH) % 17; /* 0..16 months */
    secs -= SECS_PER_MUD_MONTH*now.month;

    now.year = (secs/SECS_PER_MUD_YEAR); /* 0..XX? years */

    return now;
}



time_info_data age(const char_data *ch) {
    time_info_data player_age;

    player_age = mud_time_passed(time(0),ch->birth);

    player_age.year += 17;	/* All players start at 17 */

    return player_age;
}

void stop_fighting(char_data* ch) {}

void die_follower(char_data* ch) {}

void Dismount(char_data* ch, int pos) {}

void ThrowRider(char_data* ch, int pos) {}

char_data* pop_character(char_data* ch) {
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

int NewSkillSave(char_data* ch, char_data* vict,
		 int skillNo, int extraMods, long immunes) {
    return 0;
}

void do_look(COMMAND_ARGS) {}

void do_death_trap(char_data* v) {}

void stop_follower(char_data* ch, bool expire) {}

void path_kill(track_path* path) {}

void stop_opponents(char_data* ch, int was_room) {}

int next_pulse(int wait) {
    return 0;
}

bool AddMobProc(char_data*, char const*) {
    return false;
}

bool AddObjProc(obj_data*, char const*) {
    return false;
}

bool AddRoomProc(room_data*, char const*) {
    return false;
}

bool OccurToMob(char_data*, char_data*, OccurType, CmdType, const char*) {
    return false;
}

bool OccurToObj(obj_data*, char_data*, OccurType, CmdType, const char*) {
    return false;
}

bool OccurToRoom(room_data*, char_data*, OccurType, CmdType, const char*) {
    return false;
}

experience_t EXP_TO_LEVEL(char_data* ch, int level) {
    return 0;
}

void add_char_to_hero_list(char_data *ch) {}

void add_char_to_legend_list(char_data *ch) {}

void char_to_world(char_data* ch) {}

void char_from_world(char_data* ch) {}

void obj_to_world(obj_data* ch, bool recurse) {}

void obj_from_world(obj_data* ch) {}

void update_regens(char_data* ch, int flags) {}

void stop_charging(char_data* ch) {}

void queue_mobile_activity(char_data* ch) {}

obj_data* get_obj_num(int id) {
    return 0;
}

void queue_teleports(room_data*, const char_data*) {}
void queue_teleports(room_data*, const obj_data*) {}

void update_pos(char_data*) {}

void affected_type::unaffect(void) {}

void affected_type::affect(void) {}

int print_ch(char_data* ch, const char* fmt, ...) {
    return 0;
}

void ClearHunt(char_data* ch) {}

int SkillCap(char_data* ch, int sknum) {
    return 100;
}

spell_info* spell_info::SpellByNumber(int iNumber) {
    return 0;
}

void StartVampire(char_data* rp) {}

//void die(char_data* ch, bool b) {}

void SET_POS(char_data* ch, int pos) {
    ch->position = pos;
}

void count_spirit(obj_data*) {}

CGuild* CGuild::FindGuild(int num) {
    return 0;
}

void CGuild::AddMember(char_data* ch)
{
}

void CGuild::RemoveMember(char_data* ch)
{
}

bool wilderness(char_data* in) {
    return false;
}

sstring_t ClassTitles(char_data *ch)
{
    return sstring_t("");
}

void randomize_mob(char_data*)
{
}

void SwitchStuff(char_data* from, char_data* to)
{
}

void die(char_data *ch, bool loselevel) {
    fprintf(stderr, "die(\"%s\", %d)\n", ch->GetName(), loselevel);
}

void OfferChar(char_data* ch,
	       int in_room,
	       char_data* recept,
	       obj_cost* cost,
	       rent_info_t* rate)
{
}

void read_shop(FILE* fl)
{
}

void verify_shops()
{
}
