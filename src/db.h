#ifndef DB_H
#define DB_H

/* ************************************************************************
*  file: db.h , Database module.                          Part of DIKUMUD *
*  Usage: Loading/Saving chars booting world.                             *
*
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/04/21 17:13:42 $
*  $Revision: 1.75 $
************************************************************************* */

#include "structs.h"
// move this up here - either that or move IS_WRITING into here.
descriptor_data*	FindDescriptor(GAMEDATA id);
#include "utils.h"

#define WORLD_SIZE 50000

/* info about saving and restoring players */
#define PLAYER_MAGIC	0x1badc0de

extern long file_version;

/* public procedures in db.c */

void boot_db(void);
void boot_players(const char* dir);
void boot_arealist(const char* file);
void boot_areas();
void verify_areas();

char_data* parse_mobile(FILE* fl, int nr);
obj_data* parse_object(FILE* fl, int nr);

void kill_zones(void);

void boot_songs(const char* file);
void unload_songs(const char* file);

void zone_update(void);
void renum_zone_table(void);
void clear_aliases(char_data *ch);
void reset_char(char_data *ch);
#define fread_string(fl)	__fread_string(fl, __FILE__, __LINE__)
char *__fread_string(FILE *fl, const char* file, int line);
void completely_cleanout_room(room_data* rp);
void cleanout_room(room_data* rp);
void set_title(char_data* ch);
void reset_zone(int zone);
bool load_one_room(FILE* fl, room_data* p, unsigned int zone_num);
bool UnderLimit(int rnum, int most);
void extract_obj(obj_data *obj);
obj_data *get_obj_num(int nr);

#define REAL 0
#define VIRTUAL 1

obj_data *create_money( int amount );
obj_data* make_object(int nr, int type);
char_data* make_mobile(int nr, int type);

void obj_to_room(obj_data *object, int room);
void obj_from_room(obj_data *object);
void obj_to_obj(obj_data *obj, obj_data *obj_to);
void obj_from_obj(obj_data *obj);
void obj_to_char(obj_data *object, char_data *ch);
void obj_from_char(obj_data *object);
void char_from_room(char_data *ch);
void char_to_room(char_data *ch, int room);
void char_lurk_room(char_data* ch, int room);

void raw_equip(char_data *ch, obj_data *obj, int pos);
obj_data *unequip_char(char_data *ch, int pos);

void advance_level(char_data* ch, int clss);

int read_player(char_data* ch, FILE* fp);

/* structure for the reset commands */
class reset_com {
public:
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
class zone_data {
public:
    sstring_t filename;         /* name of the location of file */
    sstring_t name;			/* name of this zone          */
    int lifespan;		/* how long between resets (minutes)  */
    int age;			/* current age of this zone (minutes) */
    int bottom;			/* lower limit for rooms in this zone */
    int top;			/* upper limit for rooms in this zone */

    int reset_mode;		/* conditions for reset (see below)   */
    vector<reset_com, ptrfree> cmd;

    bool loaded;

    int pcs_in_zone;		/* count of pc's in this zone	      */

    zone_data(void) : filename(), name() {
        loaded=false;
    }

    /*
     *  Reset mode:                              *
     *  0: Don't reset, and don't update age.    *
     *  1: Reset if no PC's are located in zone. *
     *  2: Just reset.                           *
     */
};


/* element in monster and object index-tables   */
template <class T>
class index_entry {
public:
    long pos;		/* file position of this field              */
    int number;		/* number of existing units of this mob/obj */
    int limit;		/* maximum to load */
    sstring_t name;
    T proto;

    index_entry(void) {
        pos = 0;
        number = 0;
        limit = 0;
        proto = 0;
    }
    ~index_entry(void) {
        if(proto)
            delete proto;
    }
};

template <class T>
class index_table :
    public vector<index_entry<T>, collectable > {
public:
    typedef typename vector<index_entry<T>, collectable >::iterator iterator;

    index_table(void) {}

    int generate(FILE* fl, const char* type);
    void kill(void);

    dword vtor(dword virt);
    dword rtov(dword real);

    dword lookup(const char* name);
};

void update_time(void);
bool parse_dice(const char* file, int ident,
               const char** ptr,
               long* cnt, long* size, long* mod);
bool parse_number(const char* file, const char* field, int ident,
                 const char**ptr, long* num);
void log_expect(const char* file, int ident,
                const char* expect, const char* found);
void log_syntax(const char* file, int ident,
                const char* message, const char* found);

#ifndef HAVE_DIRENT_H
#include <sys/dir.h>
#else
#include <dirent.h>
#endif

class PlayerDir {
public:
    char	subdir;
    DIR*	dirfd;
    sstring_t	dirName;
};

PlayerDir*	OpenPlayers(const char* dirName);
char_data*	ReadPlayer(PlayerDir* desc);
void		ClosePlayers(PlayerDir* desc);
void SpaceForSkills(char_data* ch);
FILE* MakeZoneFile(char_data* ch);
int MobVnum(const char_data* ch);
void Zwrite(FILE* fp, char chmd, int tf, int a1, int a2, int a3,
            const char* desc);
void RecZwriteObj(FILE* fp, obj_data* o);
void RoomLoad(char_data* ch, int start, int end, const char* fname);
void RoomSave(char_data* ch, int start, int end, const char* fname);

int real_object(int virt);
int virt_object(int real);
int ObjVnum(const obj_data *o);

class ObjectIterator
{
public:
    ObjectIterator(void) {}
    virtual ~ObjectIterator(void) {}

    virtual bool	operator()(obj_data* obj) = 0;

    bool	iterate(void);
};

int real_mobile(int virt);
int virt_mobile(int real);

class MobileIterator
{
public:
    MobileIterator(void) {}
    virtual ~MobileIterator(void) {}

    virtual bool	operator()(char_data* mob) = 0;

    bool	iterate(void);
};

void init_world(void);
void close_world(void);

room_data *real_roomp(int virt);
bool room_enter(int key, room_data *rp);
room_data *room_find_or_create(int key);
void room_remove(int key);

class RoomIterator
{
public:
    RoomIterator(void) {}
    virtual ~RoomIterator(void) {}

    virtual bool	operator()(room_data* rp) = 0;

    virtual bool	iterate();
};

class PlayerIterator
{
public:
    PlayerIterator(void) {}
    virtual ~PlayerIterator(void) {}

    virtual bool	operator()(char_data* rp) = 0;

    virtual bool	iterate();
};

bool same_zone(const char_data* ch, const char_data* vict);
int room_of_object(const obj_data* obj);
char_data* get_obj_owner(const obj_data* obj);

void SetClassAttribs(char_data* ch);
void SetRacialAttribs(char_data *ch);
int LearnModifier(const char_data *ch, int skillno);
bool IsRacialWeapon(const char_data *ch, const obj_data *weapon);
int RacialAttackType (const char_data *ch);

extern time_info_data time_info;
extern weather_data weather_info;

extern char_list character_list;

#define EACH_CHARACTER(ch)	CHAR_IN_LIST(ch, character_list)

#define	CHAR_IN_ZONE(_start, _v)					\
    {									\
	room_data*	_rp = real_roomp(_start);		\
	zone_data*	_zp = &zone_table[_rp->zone];		\
	int			_room;					\
									\
	for(_room = _zp[-1].top + 1 ; _room < _zp[0].top ; _room++)	\
	{								\
	    if((_rp = real_roomp(_room)) != NULL)			\
	    {								\
                CHAR_IN_GDLIST(_v, _rp->people)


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

#if defined(HASH) && HASH
extern hash_header room_db;
#else
extern room_data *room_db[];
#endif
extern int top_of_world;
extern long room_count;

extern vector<zone_data, collectable> zone_table;

extern int player_count;

extern message_list fight_messages[];

/* if true, object counting should be done by extract_obj and
   make_object */
extern bool count_objects;

time_info_data age(const char_data *ch);

void purge_rooms(void);
void purge_objects(void);
void purge_mobiles(void);

void purge_deleted(void);

void char_to_world(char_data* ch);
void char_from_world(char_data* ch);

char_data*	FindChar(GAMEDATA id);
char_data*      FindLiveChar(GAMEDATA id);
obj_data*	FindObject(GAMEDATA id);
room_data*	FindRoom(GAMEDATA id);

void obj_to_world(obj_data* obj, bool deep = false);
void obj_from_world(obj_data* obj);

void queue_mobile_activity(char_data* mob);
void cancel_mobile_activity(char_data* mobile);

void queue_teleports(room_data* rp, const char_data* ch);
void queue_teleports(room_data* rp, const obj_data* obj);

void SetAttributes(char_data* mob);

bool is_empty(int zone_nr);

int default_ac(const char_data* ch);

void ComputeExp(char_data* mob);

extern const int PLAYER_VERSION;

void weight_change_object(obj_data *obj, int weight);
void contweight_change_object(obj_data *obj, int weight);

/* generate index table for object or monster file */
template <class T>
int index_table<T>::generate(FILE *fl, const char* type) {
    index_entry<T>	entry;

    long virt;
    char buf[MAX_INPUT_LENGTH];

    rewind(fl);

    resize(WORLD_SIZE);

    while (fgets(buf, sizeof(buf), fl)) {
        if (*buf == '#') {
            virt = atoi(buf + 1);

            if((*this)[virt].pos) {
                print_log("Duplicate %s #%ld defined", type, virt);
            } else {
                (*this)[virt].pos = ftell(fl);
                (*this)[virt].limit = -1;
                (*this)[virt].name.fread(fl);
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
void index_table<T>::kill(void) {
    erase(begin(), end());
}

template <class T>
dword index_table<T>::vtor(dword virt) {
    if(virt < 0 ||
       virt >= static_cast<dword>(size()) ||
       !(*this)[virt].name)
        return -1;
    else
        return virt;
}

template <class T>
dword index_table<T>::rtov(dword real) {
    if(real < 0 ||
       real >= static_cast<dword>(size()) ||
       !(*this)[real].name)
        return -1;
    else
        return real;
}

template <class T>
dword index_table<T>::lookup(const char* name) {
    iterator	it;

    for(it = begin() ; it != end() ; ++it)
        if((*it).name && isname(name, (*it).name))
            return it - begin();

    return -1;
}

void SetObjectLevel(obj_data* obj, int level);
int GetObjectLevel(const obj_data* obj);

struct rent_info_t;
bool AutoSave(char_data* ch,
	      char_data* targ,
	      int room,
	      bool force,
	      bool silent,
	      obj_cost* cost = 0);

void SetPlayerDatabase(const sstring_t& dir);
char_data* LoadChar(sstring_t name, sstring_t file = "");
bool SaveChar(char_data* ch, int in_room, bool force = false);
bool CharExists(sstring_t name);

#endif
