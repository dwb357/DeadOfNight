#ifndef DB_H
#define DB_H

/* ************************************************************************
*  file: db.h , Database module.                          Part of DIKUMUD *
*  Usage: Loading/Saving chars booting world.                             *
*
*  $Author: dwb $
*  $Date: 1998/12/30 00:37:38 $
*  $Revision: 1.43 $
************************************************************************* */

#include "structs.h"
#include "utils.h"

#define WORLD_SIZE 50000

/* info about saving and restoring players */
#define READ_PLAYER	1
#define READ_OBJECTS	2
#define READ_ALIASES	4
#define READ_DO_COUNT	128
#define	READ_ALL       	(READ_PLAYER | READ_OBJECTS | READ_ALIASES)

#define READ_FIRST	(READ_PLAYER)
#define READ_SECOND	(READ_OBJECTS | READ_ALIASES)
#define PLAYER_MAGIC	0x1badc0de

/* public procedures in db.c */

void boot_db(void);
void boot_objects(const char* file);
void boot_mobiles(const char* file);
void boot_players(const char* dir);
void boot_world(const char* file);

void boot_scripts(const char* file);
void kill_scripts(void);

void boot_zones(const char* file);
void kill_zones(void);

void boot_songs(const char* file);
void unload_songs(void);

int create_entry(char *name);
void zone_update(void);
void renum_zone_table(void);
void clear_aliases(struct char_data *ch);
void reset_char(struct char_data *ch);
#define fread_string(fl)	__fread_string(fl, __FILE__, __LINE__)
char *__fread_string(FILE *fl, char* file, int line);
void completely_cleanout_room(struct room_data* rp);
void cleanout_room(struct room_data* rp);
void set_title(struct char_data* ch);
void reset_zone(int zone, int init);
int load_one_room(FILE* fl, struct room_data* p);
int UnderLimit(int rnum, int most, int init);
void extract_obj(struct obj_data *obj);
struct obj_data *get_obj_num(int nr);

#define REAL 0
#define VIRTUAL 1

struct obj_data *create_money( int amount );
struct obj_data* make_object(int nr, int type);

struct script_data* make_script(int nr, int type);
void free_var_list(struct trig_var_data *var_list);
void free_script(struct script_data *script);
int script_rnum_from_name(char *name);

void obj_to_room(struct obj_data *object, int room);
void obj_from_room(struct obj_data *object);
void obj_to_obj(struct obj_data *obj, struct obj_data *obj_to);
void obj_from_obj(struct obj_data *obj);
void obj_to_char(struct obj_data *object, struct char_data *ch);
void obj_from_char(struct obj_data *object);
void char_from_room(struct char_data *ch);
void char_to_room(struct char_data *ch, int room);
void char_lurk_room(struct char_data* ch, int room);

void raw_equip(struct char_data *ch, struct obj_data *obj, int pos);
struct obj_data *unequip_char(struct char_data *ch, int pos);

void advance_level(struct char_data* ch, int clss);

struct char_data* make_mobile(int nr, int type);

int write_player(struct char_data* ch, FILE* fp);
int read_player(struct char_data* ch, FILE* fp, int parts);

/* structure for the reset commands */
struct reset_com
{
    char command;   /* current command                      */ 
    char if_flag;   // relative index of command back to cond on
    bool succ;	// TRUE if this command succeeded
    int arg1;       /*                                      */
    int arg2;       /* Arguments to the command             */
    int arg3;       /*                                      */

    reset_com(void) {
	command = 0;
    }

    /* 
	*  Commands:              *
	*  'M': Read a mobile     *
	*  'O': Read an object    *
	*  'G': Give obj to mob   *
	*  'P': Put obj in obj    *
	*  'G': Obj to char       *
	*  'E': Obj to char equip *
	*  'D': Set state of door *
	*/
};



/* zone definition structure. for the 'zone-table'   */
struct zone_data
{
    char *name;			/* name of this zone                  */
    int lifespan;		/* how long between resets (minutes)  */
    int age;			/* current age of this zone (minutes) */
    int top;			/* upper limit for rooms in this zone */

    int reset_mode;		/* conditions for reset (see below)   */
    vector<reset_com, ptrfree> cmd;

    int pcs_in_zone;		/* count of pc's in this zone	      */
    
    zone_data(void) {
	name = 0;
    }

    /*
     *  Reset mode:                              *
     *  0: Don't reset, and don't update age.    *
     *  1: Reset if no PC's are located in zone. *
     *  2: Just reset.                           *
     */
};


/* element in monster and object index-tables   */
template <class T> struct index_entry
{
    long pos;		/* file position of this field              */
    int number;		/* number of existing units of this mob/obj */
    int limit;		/* maximum to load */
    sstring_t *name;
    T proto;

    index_entry(void) {
	pos = 0;
	number = 0;
	limit = 0;
	name = 0;
	proto = 0;
    }
};

template <class T> class index_table :
    public vector<index_entry<T>, collectable >
{
public:
    index_table(void) {}

    int generate(FILE* fl, const char* type);
    void kill(void);

    dword vtor(dword virt);
    dword rtov(dword real);

    dword lookup(const char* name);
};

void update_time(void);
int parse_dice(const char* file, int ident,
	       const char** ptr,
	       long* cnt, long* size, long* mod);
int parse_number(const char* file, const char* field, int ident,
		 const char**ptr, long* num);
void log_expect(const char* file, int ident,
		const char* expect, const char* found);
void log_syntax(const char* file, int ident,
		const char* message, const char* found);

#include <sys/dir.h>

typedef struct
{
    char	subdir;
    DIR*	dirfd;
    char*	dirName;
} PlayerDir;

PlayerDir*		OpenPlayers(const char* dirName);
struct char_data*	ReadPlayer(PlayerDir* desc, int flags);
void			ClosePlayers(PlayerDir* desc);
void SpaceForSkills(struct char_data* ch);
int DetermineExp(struct char_data* mob, int exp_flags);
FILE* MakeZoneFile(struct char_data* ch);
int MobVnum(struct char_data* ch);
void Zwrite(FILE* fp, char chmd, int tf, int a1, int a2, int a3,
	    const char* desc);
void RecZwriteObj(FILE* fp, struct obj_data* o);
void RoomLoad(char_data* ch, int start, int end, const char* fname);
void RoomSave(char_data* ch, int start, int end, const char* fname);

int real_script(int virt);
int virt_script(int real);

int real_object(int virt);
int virt_object(int real);
int ObjVnum(struct obj_data *o);
typedef void (*obj_iterate_func)(int index, obj_data* obj, void *c_data);
void object_iterate(obj_iterate_func func, void *cdata);

int real_mobile(int virt);
int virt_mobile(int real);
int MobVnum(struct char_data *m);

void init_world(void);
void close_world(void);

room_data *real_roomp(int virt);
int room_enter(int key, room_data *rp);
room_data *room_find_or_create(int key);
int room_remove(int key);
typedef void (*room_iterate_func)(int index, room_data* rd, void* c_data);
void room_iterate(room_iterate_func func, void *cdata);
int same_zone(char_data* ch, char_data* vict);
int room_of_object(obj_data* obj);
void free_dir(struct room_direction_data *dir);
void free_extra_descr(struct extra_descr_data *extra);

int getFreeAffSlot(struct obj_data* obj);

void SetClassAttribs(struct char_data* ch);
void SetRacialAttribs(struct char_data *ch);
int LearnModifier(struct char_data *ch, int skillno);
bool IsRacialWeapon(struct char_data *ch, struct obj_data *weapon);
int RacialAttackType ( struct char_data *ch);

extern struct time_info_data time_info;
extern struct weather_data weather_info;

extern char_list character_list;

#define EACH_CHARACTER(ch)	CHAR_IN_LIST(ch, character_list)

#define	CHAR_IN_ZONE(_start, _v)					\
    {									\
	struct room_data*	_rp = real_roomp(_start);		\
	struct zone_data*	_zp = &zone_table[_rp->zone];		\
	int			_room;					\
									\
	for(_room = _zp[-1].top + 1 ; _room < _zp[0].top ; _room++)	\
	{								\
	    struct char_data*	_nch;					\
									\
	    if((_rp = real_roomp(_room)) != NULL)			\
	    {								\
                CHAR_IN_LIST(_v, _rp->people)

		
#define END_CIZ								\
                END;							\
	    }								\
	}								\
    }
	    
// use the above two macros as:
//	CHAR_IN_ZONE(zone#, vict)
//	{
//	    send_to_char("some message\n\r", vict);
//	}
//	END_CIZ

extern index_table<char_data*> mob_index;
extern long mob_count;
extern long unique_mob;

extern obj_list	object_list;
#define EACH_OBJECT(obj)	OBJ_IN_LIST(obj, object_list)

extern index_table<obj_data*> obj_index;
extern long obj_count;
extern long unique_obj;

extern index_table<script_data*> script_index;
extern long unique_script;
extern long script_count;

#if HASH
extern struct hash_header room_db;
#else
extern struct room_data *room_db[];
#endif
extern int top_of_world;
extern long room_count;

extern vector<zone_data, collectable> zone_table;

extern int player_count;

extern struct message_list fight_messages[];

/* if true, object counting should be done by extract_obj and
   make_object */
extern int count_objects;

struct time_info_data age(struct char_data *ch);

void purge_rooms(void);
void purge_objects(void);
void purge_mobiles(void);

void purge_deleted(void);

void char_to_world(struct char_data* ch);
void char_from_world(struct char_data* ch);

struct char_data*	FindChar(CHARACTER id);
struct obj_data*	FindObject(OBJECT id);

void obj_to_world(struct obj_data* obj);
void obj_from_world(struct obj_data* obj);

void queue_mobile_activity(struct char_data* mob);
void cancel_mobile_activity(struct char_data* mobile);

void queue_teleports(room_data* rp, char_data* ch);

void SetAttributes(char_data* mob);

int is_empty(int zone_nr);

int default_ac(char_data* ch);

SpecialProc*	ProcInList(SpecialProc* head, void* proc);

int getstring(char** string, FILE* fp);
int putstring(const char* string, FILE* fp);

extern const int PLAYER_VERSION;

/* generate index table for object or monster file */
template <class T> 
int index_table<T>::generate(FILE *fl, const char* type)
{
    index_entry<T>	entry;

    long virt;
    char buf[MAX_INPUT_LENGTH];
  
    rewind(fl);
  
    resize(WORLD_SIZE);

    while (fgets(buf, sizeof(buf), fl))
    {
	if (*buf == '#')
	{
	    virt = atoi(buf + 1);
	    
	    if((*this)[virt].pos)
	    {
		print_log("Duplicate %s #%d defined", type, virt);
	    }
	    else
	    {
		(*this)[virt].pos = ftell(fl);
		(*this)[virt].limit = -1;
		(*this)[virt].name = ss_fread(fl);
	    }
	}
    }

    int unique = 0;

    for(iterator it = begin() ; it != end() ; ++it)
	if((*it).name)
	    unique++;

    return unique;
}

template <class T>
void index_table<T>::kill(void)
{
    for(iterator it = begin() ; it != end() ; ++it)
    {
	if((*it).name)
	    ss_free((*it).name);
	if((*it).proto)
	    (*it).proto->kill();
    }

    erase(begin(), end());
}

template <class T>
dword index_table<T>::vtor(dword virt)
{
    if(virt < 0 || virt >= (dword) size() || !(*this)[virt].name)
	return -1;
    else
	return virt;
}

template <class T>
dword index_table<T>::rtov(dword real)
{
    if(real < 0 || real >= (dword) size() || !(*this)[real].name)
	return -1;
    else
	return real;
}

template <class T>
dword index_table<T>::lookup(const char* name)
{
    iterator	it;

    for(it = begin() ; it != end() ; ++it)
	if((*it).name && isname(name, ss_data((*it).name)))
	   return it - begin();

    return -1;
}

#endif
