#ifndef DB_H
#define DB_H

/* ************************************************************************
*  file: db.h , Database module.                          Part of DIKUMUD *
*  Usage: Loading/Saving chars booting world.                             *
*
*  $Author: dwb $
*  $Date: 1997/06/03 00:10:09 $
*  $Revision: 1.29 $
************************************************************************* */

#include "structs.h"
#include "array.h"
#include "events.h"
#include "utils.h"

/* data files used by the game system */

#define WORLD_FILE        "tinyworld.wld" /* room definitions           */
#define MOB_FILE          "tinyworld.mob" /* monster prototypes         */
#define OBJ_FILE          "tinyworld.obj" /* object prototypes          */
#define ZONE_FILE         "tinyworld.zon" /* zone defs & command tables */
#define SCRIPT_FILE	  "tinyworld.scr" /* script prototypes		*/
#define CREDITS_FILE      "credits"       /* for the 'credits' command  */
#define NEWS_FILE         "news"          /* for the 'news' command     */
#define POLICY_FILE	  "policy"	  /* for the 'policy' command   */
#define MOTD_FILE         "motd"          /* messages of today          */
#define PLAYER_DIR	  "players.d"	  /* directory of saved players */
#define PLAYER_FILE       "players"       /* the player database        */
#define TIME_FILE         "time"          /* game calendar information  */
#define IDEA_FILE         "ideas"         /* for the 'idea'-command     */
#define TYPO_FILE         "typos"         /*         'typo'             */
#define BUG_FILE          "bugs"          /*         'bug'              */
#define MESS_FILE         "messages"      /* damage message             */
#define SOCMESS_FILE      "actions"       /* messgs for social acts     */
#define HELP_KWRD_FILE    "help_table"    /* for HELP <keywrd>          */
#define HELP_PAGE_FILE    "help"          /* for HELP <CR>              */
#define INFO_FILE         "info"          /* for INFO                   */
#define WIZLIST_FILE      "wizlist"       /* for WIZLIST                */
#define POSEMESS_FILE     "poses"         /* for 'pose'-command         */
#define BAN_FILE          "ban.list"      /* to save wizlock list       */
#define GREETING	  "greeting"	  /* connection banner		*/
#define	SONG_FILE	  "songs"	  /* bardic songs and lyrics    */
#define CLAN_FILE	  "clan"	  /* clan definitions		*/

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
struct index_data* generate_indices(FILE* fl, int* top, const char* type);
void kill_index(struct index_data* index, int top);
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
    struct reset_com *cmd;	/* command table for reset	           */

    int pcs_in_zone;		/* count of pc's in this zone	      */
    
    /*
     *  Reset mode:                              *
     *  0: Don't reset, and don't update age.    *
     *  1: Reset if no PC's are located in zone. *
     *  2: Just reset.                           *
     */
};


/* element in monster and object index-tables   */
struct index_data
{
	long pos;		/* file position of this field              */
	int number;		/* number of existing units of this mob/obj */
	int limit;		/* maximum to load */
	sstring_t *name;
	game_data* proto;
};

struct help_index_element
{
	char *keyword;
	long pos;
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
int RacialLearnModifier(struct char_data *ch, int skillno);
bool IsRacialWeapon(struct char_data *ch, struct obj_data *weapon);
int RacialAttackType ( struct char_data *ch);

/* global variables */
extern char policy[MAX_STRING_LENGTH];
extern char credits[MAX_STRING_LENGTH];
extern char news[MAX_STRING_LENGTH*4];
extern char motd[MAX_STRING_LENGTH];
extern char help[MAX_STRING_LENGTH];
extern char info[MAX_STRING_LENGTH];
extern char wizlist[MAX_STRING_LENGTH * 2];
extern char greeting[MAX_STRING_LENGTH];
extern time_t motd_time;
extern struct time_info_data time_info;
extern struct weather_data weather_info;

extern int top_of_helpt;
extern struct help_index_element* help_index;
extern FILE* help_fl;

extern array_t		character_list;

#define EACH_CHARACTER(iter, ch) \
    AITER_B(iter, ch, struct char_data*, &character_list)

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
		_nch = _rp->people;					\
		while(_nch)						\
		{							\
		    _v = _nch;						\
		    _nch = _nch->next_in_room;		    

		
#define END_CIZ								\
		}							\
	    }								\
	}								\
    }
	    
// use the above two macros as:
//	CHAR_IN_ZONE(zone#, vict)
//	{
//	    send_to_char("some message\n\r", vict);
//	}
//	END_CIZ

extern struct index_data* mob_index;
extern int top_of_mobt;
extern long mob_count;
extern long unique_mob;
extern int top_of_p_table;
extern int top_of_p_file;

extern array_t object_list;
#define EACH_OBJECT(iter, obj) \
    AITER_B(iter, obj, struct obj_data*, &object_list)

extern struct index_data* obj_index;
extern int top_of_objt;
extern long obj_count;
extern long unique_obj;

extern struct index_data* script_index;
extern int top_of_scriptt;
extern long script_count;
extern long unique_script;

#if HASH
extern struct hash_header room_db;
#else
extern struct room_data *room_db[];
#endif
extern int top_of_world;
extern long room_count;

extern int top_of_zone_table;
extern struct zone_data* zone_table;

extern int player_count;

extern struct message_list fight_messages[];

/* if true, object counting should be done by extract_obj and
   make_object */
extern int count_objects;

struct time_info_data age(struct char_data *ch);

void purge_rooms(void);
void purge_objects(void);
void purge_mobiles(void);

void char_to_world(struct char_data* ch);
void char_from_world(struct char_data* ch);

struct char_data*	FindChar(CHARACTER id);
struct obj_data*	FindObject(OBJECT id);

void obj_to_world(struct obj_data* obj);
void obj_from_world(struct obj_data* obj);

void queue_mobile_activity(struct char_data* mob);
void cancel_mobile_activity(struct char_data* mobile);

int is_empty(int zone_nr);

SpecialProc*	ProcInList(SpecialProc* head, void* proc);

class object_event : public event_t
{
public:
    object_event(obj_data* object, const char* type)
	: event_t("%s: %s", type, OBJ_NAME(object))
    {
	m_object = object;
    }

    obj_data*			obj() const	{ return m_object;}
    OBJECT			obj_id() const	{ return m_object->myIdent; }

    void		requeue(void);

private:
    obj_data* m_object;
};

class mobile_event : public event_t
{
public:
    mobile_event(char_data* mob, const char* type)
	: event_t("%s: %s", type, GET_NAME(mob))
    {
	m_mob = mob->myIdent;
    }

    char_data*			mob() const	{ return FindChar(m_mob); }
    CHARACTER			mob_id() const	{ return m_mob; }

private:
    CHARACTER m_mob;
};

class corpse_timer : public object_event
{
public:
    corpse_timer(obj_data* object);
    ~corpse_timer(void);

    void		process(int now);

    void		requeue(void);
};

#endif


