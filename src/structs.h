#ifndef STRUCTS_H
#define STRUCTS_H

/*************************************************************************
 *  file: structs.h , Structures        .                  Part of DIKUMUD *
 *  Usage: Declarations of central data structures                         *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
*  Copyright (C) 1998-1999 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/27 11:02:07 $
*  $Revision: 1.82.2.3.2.1 $
 ************************************************************************* */

#include <sys/types.h>

#if !defined(__GNUC__) || __GNUC__ < 2 || (__GNUC_MINOR__ < 6 && __GNUC__ == 2)
typedef ubyte bool;
#endif

typedef	long	CHARACTER;
typedef long	OBJECT;

#include "config.h"
#include <cstdio>
#include "util_mem.h"

#include "sstring.h"
#include "values.h"
#include "MTaggedObject.h"

#include <vector>
#include <algorithm>
#include <list>
#include <map>

#define MAX_STRING_LENGTH   4096
#define MAX_INPUT_LENGTH     160
#define MAX_MESSAGES          60
#define MAX_OBJ_AFFECT		5
#define OBJ_NOTIMER    -7000000

class event_t;

/* This structure is purely intended to be an easy way to transfer */
/* and return information about time (real or mudwise).            */
struct time_info_data
{
    word hours, day, month;
    word year;
};


/*
 * memory stuff 
 */
typedef struct
{
    vector<CHARACTER, ptrfree>	clist;
    int    		sex;	/*number 1=male,2=female,3=both,
				  4=neut,5=m&n,6=f&n,7=all*/
    int    		race;	/*number */
    uword  		clss;	/* 1=m,2=c,4=f,8=t */
    dword    		vnum;	/* # */
    int    		evil;	/* align < evil = attack */
    int    		good;	/* align > good = attack */
}  Opinion;


struct SpecialProc
{
    SpecialProc(const char* iName, dword iInterest,
		dword iExtra, void* iProc) {
	next = NULL;
	name = iName;
	proc = iProc;
	interest = iInterest;
	extra = iExtra;
    }
    SpecialProc(const SpecialProc& iSrc) {
	next = NULL;
	name = iSrc.name;
	proc = iSrc.proc;
	interest = iSrc.interest;
	extra = iSrc.extra;
    }
    ~SpecialProc(void) {
    }

    struct SpecialProc*	next;
    sstring_t		name;
    void*		proc;	// type checked BEFORE we create
    dword		interest;
    dword		extra;
};

/* ======================================================================= */
/* class game_data: the base class for room_data, obj_data, and char_data  */
class game_data
{
protected:
    game_data(bool iStack = false) {
	mLive = true;
	mStack = iStack;
    };


public:
    virtual ~game_data(void);

    virtual void kill(void);

    virtual byte type(void) = 0;
    virtual const char *GetName(void) = 0;

    bool	live(bool iLive) { return mLive = iLive; }

    bool	live(void) { return mLive; }
    bool	stack(void) { return mStack; }

private:
    bool	mLive;
    bool	mStack;
};

class obj_data;
class room_data;
class char_data;

template <class T, class Alloc = collectable>
class game_list : public list<T, Alloc>
{
public:
    typedef list<T, Alloc>::iterator iterator;

    void erase(iterator it) {
	list<T, Alloc>::erase(it);
    }
    void erase(T targ) {
	iterator	it;

	if((it = find(begin(), end(), targ)) != end())
	    erase(it);
    }
    void push_front(T& targ) {
	list<T, Alloc>::insert(begin(), targ);
    }
};

class OBJLIST : public list<OBJECT>
{
public:
    typedef list<OBJECT>::iterator iterator;

    void erase(iterator it) {
	list<OBJECT>::erase(it);
    }
    void erase(OBJECT targ) {
	iterator	it;

	if((it = find(begin(), end(), targ)) != end())
	    erase(it);
    }
    void push_front(OBJECT targ) {
	list<OBJECT>::insert(begin(), targ);
    }
};

class CHARLIST : public list<CHARACTER>
{
public:
    typedef list<CHARACTER>::iterator iterator;

    void erase(iterator it) {
	list<CHARACTER>::erase(it);
    }
    void erase(CHARACTER targ) {
	iterator	it;

	if((it = find(begin(), end(), targ)) != end())
	    erase(it);
    }
    void push_front(CHARACTER targ) {
	list<CHARACTER>::insert(begin(), targ);
    }
};

typedef game_list<obj_data*>	obj_list;
typedef game_list<char_data*>	char_list;
typedef std::vector<CHARACTER>	CHARACTERS;
typedef map<int,obj_data*,less<int>,collectable>        object_map;

#define LIVE_IN_LIST(type, obj, list)					\
{									\
    game_list<type*>		__list = list;				\
    game_list<type*>::iterator	__it;					\
									\
    for(__it = __list.begin() ; __it != __list.end() ; ++__it)		\
	if((*__it)->live())						\
	{								\
	    obj = *__it;
									    
#define END	}}

#define OBJ_IN_LIST(obj, list)	LIVE_IN_LIST(obj_data, obj, list)
#define CHAR_IN_LIST(ch, list)	LIVE_IN_LIST(char_data, ch, list)

#define EACH_FOLLOWER(ch, follower)					\
{									\
    CHARACTERS	__list = ch->followers;					\
    CHARACTER __tempIdent = ch->Ident();				\
    for(CHARACTERS::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	char_data* follower = FindChar(*__it);				\
	if (follower==NULL || follower->master!=__tempIdent)		\
	    continue;							\

#define CHAR_IN_CHARLIST(ch, list)					\
{									\
    CHARLIST	__list = list;					\
    for(CHARLIST::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	char_data* ch = FindChar(*__it);				\
	if (ch==NULL || !ch->live())					\
	    continue;							\

#define OBJ_IN_OBJLIST(obj, list)					\
{									\
    OBJLIST	__list = list;					\
    for(OBJLIST::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	obj_data* obj = FindObject(*__it);				\
	if (obj==NULL || !obj->live())					\
	    continue;							\


extern game_list<game_data*>		delete_list;

/* ======================== Structure for object ========================= */
struct extra_descr_data
{
    sstring_t keyword;		/* Keyword in look/examine          */
    sstring_t description;	/* What to see                      */

    extra_descr_data(void) {
    }

    extra_descr_data(const sstring_t& key, const sstring_t& descr)
	: keyword(key), description(descr)
    {
    }

    extra_descr_data(const extra_descr_data& src) {
	keyword = src.keyword;
	description = src.description;
    }

    extra_descr_data& operator=(const extra_descr_data& src) {
	keyword = src.keyword;
	description = src.description;
	return *this;
    }
};

struct obj_affected_type
{
    short location;		/* Which ability to change (APPLY_XXX) */
    long modifier;		/* How much it changes by              */
};

class obj_data : public game_data, virtual public MTaggedObject
{
public:
    obj_data(bool stack = false);
    obj_data(CTaggedFile* iFile, bool stack = false);
    obj_data(obj_data *obj, bool stack = false);
    virtual ~obj_data(void);

    byte		type(void)		{ return DATATYPE_OBJ; };
    const char*		GetName(void)		{ return name; };
    
    void		WriteExtra(CTaggedFile& oFile);
    void		WriteFields(CTaggedFile& oFile);
    int			SetField(const string& iField, CTaggedFile* iFile);
    void		CopyFields(obj_data* src);
    
    dword item_number;		/* Where in data-base               */
    dword char_vnum;		/* for ressurection     */
    dword value[4];		/* Values of the item (see list)    */
    byte type_flag;		/* Type of item                     */
    byte   eq_pos;		/* what is the equip. pos?          */
    byte level;			// minimum level to use object
    FLAGS wear_flags;		/* Where you can wear it            */
    FLAGS extra_flags;		/* If it hums,glows etc             */
    dword weight;		/* Weight what else                 */
    dword cont_weight;		/* contained weight		    */
    dword cost;			/* Value when sold (gp.)            */
    dword cost_per_day;		/* Cost to keep pr. real day        */
    dword timer;		/* Timer for object                 */
    FLAGS rest_flags;		// restrictions
    
    int in_room;		/* In what room -1 when conta/carr  */ 
    struct obj_affected_type
	affected[MAX_OBJ_AFFECT]; /* Which abilities in PC to change  */
    
    sstring_t name;		/* Title of object :get etc.        */
    sstring_t description ;	/* When in room                     */
    sstring_t short_description; /* when worn/carry/in cont.         */
    sstring_t action_description; /* What to write when used          */
    sstring_t loader;		   // who originally loaded this object
    vector<extra_descr_data>	ex_descriptions;
    CHARACTER carried_by;	/* Carried by :0 in room/conta   */
    CHARACTER equipped_by;     /* equipped by :0 in room/conta  */
    
    OBJECT in_obj;		/* In what object NULL when none    */
    OBJLIST contains;		/* Contains objects                 */
    
    sstring_t char_name;
    event_t*   corpse_timer;
    event_t*   sound_timer;

    SpecialProc*	specials;

    OBJECT		Ident(void);
    void		Ident(OBJECT id);

private:
    OBJECT myIdent;		// unique identifier
    void clear(void);
};

/* ============  Auxilliary structures for rooms =====================*/

struct room_direction_data
{
    sstring_t general_description;	/* When look DIR.                  */ 
    sstring_t keyword;		/* for open/close                  */
    word exit_info;		/* Exit info                       */
    dword key;			/* Key's number (-1 for no key)    */
    dword to_room;		/* Where direction leeds (NOWHERE) */
};

struct mob_death
{
    mob_death(dword mob) {
	this->mob = mob; 
	this->count = 1;
    }

    dword	mob;
    int		count;
};

/* ========================= Structure for room ========================== */
class room_data : public game_data
{
public:
    room_data(bool stack = false);
    ~room_data(void);

    byte type(void) { return DATATYPE_ROOM; };
    const char *GetName(void) { return name; };
    
    dword number;               /* Rooms number                       */
    word zone;			/* Room zone (for resetting)          */
    int sector_type;		/* sector type (move/hide)            */
    
    int river_dir;		/* dir of flow on river               */
    int river_speed;		/* speed of flow on river             */
    
    word light;			// relative lightness of room, can see at 32
    
    unsigned char moblim;	/* # of mobs allowed in room.         */
    
    FLAGS tele_mask;		/* flags for use with teleport        */
    
    int  tele_time;		/* time to a teleport                 */
    int  tele_targ;		/* target room of a teleport          */
    int  tele_cnt;		/* countdown teleports                */
    event_t* tele_event;	/* event trigger for timed teleports  */
    event_t* river_event;	/* event trigger for river drifting   */
    
    sstring_t name;		/* Rooms name 'You are ...'           */
    sstring_t description;	/* Shown when entered                 */
    vector<extra_descr_data>	ex_descriptions;
    struct room_direction_data *dir_option[6]; /* Directions           */
    FLAGS room_flags;		/* DEATH,DARK ... etc                 */ 

    SpecialProc* specials;	// special proc list

    OBJLIST contents;		/* List of items in room              */
    CHARLIST people;		/* List of NPC / PC in room           */

    int mob_count;		/* how many in room		       */
    int pcs_in_room;
    
    CHARLIST lurkers;		// list of mobs that will be back in the
				// room come nightfall

    vector<mob_death> deaths;	// record of who's died here lately
};
/* ======================================================================== */

/* The following defs and structures are related to char_data   */

#define MAX_TONGUE  3
#define MAX_AFFECT  25 

struct char_ability_data
{
    byte str; 
    byte intel;
    byte wis; 
    byte dex; 
    byte con; 
};
#define MAX_STAT	30

struct char_skill_data
{
    word learned : 15;		/* % chance for success 0 = not learned   */
    bool recognize : 1;		/* If you can recognise the scroll etc.   */
};

/* ================== Structure for player/non-player ===================== */
class affected_type;
class CAliases;

class char_data : public game_data, virtual public MTaggedObject
{
public:
    char_data(bool stack = false);
    char_data(CTaggedFile* iFile, bool stack = false);
    char_data(char_data *ch, bool stack = false);
    ~char_data(void);

    byte type(void) { return DATATYPE_CHAR; };
    const char *GetName(void) { return name; };
    
    void		WriteExtra(CTaggedFile& oFile);
    void		WriteFields(CTaggedFile& oFile);
    int			SetField(const string& iField, CTaggedFile* iFile);
    void		CopyFields(char_data* src);
    
    // from act.h - i Think all the do_* can come accross - but not yet.
    void stop_all_followers();
    void hide_test(int cmd);
    
    // from comm.h
    void check_idling();
    void send_to_char(const char* messg);
    // from db.h
    void clear_aliases(); // notused??
    void reset_char();
    void set_title();
    void char_from_room();
    void char_to_room(int room);
    void char_lurk_room(int room);
    void raw_equip(obj_data* obj, int pos);
    obj_data* unequip_char(int pos);
    void advance_level(int clss);
    int write_player(FILE* fp);
    int read_player(FILE* fp, int parts);
    void SpaceForSkills();
    int DetermineExp(int exp_flags); // notused??
    int MobVnum();
    void SetClassAttribs();
    void SetRacialAttribs();
    int LearnModifier(int skillno);
    bool IsRacialWeapon(obj_data* weapon);
    int RacialAttackType();
    time_info_data age();
    void char_to_world();
    void char_from_world();
    void queue_mobile_activity();
    void cancel_mobile_activity();
    void SetAttributes();
    int default_ac();
    int getstring(char** string, FILE* fp);
    
    // from db.player.cc - needed so they can access file_version
    int getsstring(sstring_t& string, FILE* fp);
    int getobject(obj_data** objP, obj_data* cont, object_map* map, FILE* fp);
    int getaffects(FILE* fp);
    int getaliases(FILE* fp);
        
    //engine.h got a stack to consider.
    // infact - all of engine.h could come in here if we wanted.
    
    // fight.h/fight.cc - probably could consider some more from here.
    void range_hit(char_data* targ, obj_data* missile, int dir, int range);
    int check_peaceful(const char* msg);
    void hit_mob(char_data* victim, int type);
    void raw_kill();
    int damage(char_data* vict, int dam, int attacktype, obj_data* wpn);
    void stop_fighting();
    void set_fighting(char_data* opp); //had a check for input being NULL
    void switch_fighting(char_data* opp);
    void stop_opponents(int was_room);
    int StartFight(char_data* opp, bool verbose, bool attack);
    void shoot(char_data* vict);
    void update_pos();
    void death_cry();
    char_data* FindAnAttacker();
    char_data* FindVictim(bool metaAgg=false);
    void RemAllAffects();
    void make_corpse();
    void make_head();
    void stop_charging();
    void set_charging(char_data* targ, int dir);
    int is_charging(char_data* chargee);
    int first_combat();
    int next_combat();
    int get_speed();
    int thaco();
    void deal_binding();
    void deal_bound();
    
    
    sstring_t	password;
    
    dword in_room;		/* Location                    */
    struct Board* board;
    
    FLAGS resist;		/* Resistances                  */
    FLAGS immune;		/* Meta Immunities             */
    FLAGS susc;			/* susceptibilities            */
    
    word nr;			/* monster nr (pos in file)    */
    word mult_att;		/* the number of attacks       */
    
    word race;
    
    unsigned short hatefield;
    unsigned short fearfield;
    
    Opinion hates;
    Opinion fears;
    
    word  persist;		// used by tracking code
    int     old_room;
    
    sstring_t name;		/* PC / NPC s name (kill ...  )         */
    sstring_t short_descr;	/* for 'actions'                        */
    sstring_t long_descr;	/* for 'look'.. Only here for testing   */
    sstring_t description;	/* Extra descriptions                   */
    sstring_t title;		/* PC / NPC s title                     */
    sstring_t sounds;		/* Sound that the monster makes (in room) */
    sstring_t distant_snds;	/* Sound that the monster makes (other) */
    byte level[MAX_CLASS];      /* PC / NPC s level                     */
    byte high_level[MAX_CLASS];	/* Max reached to date */
    byte max_level;		/* current highest level		*/
    byte mob_level;		// level of corpse
    byte trust;			/* trust, for gods                      */
    
    byte talks[MAX_TONGUE];	/* PC s Tounges 0 for NPC           */
    dword file_version;
    byte sex;			/* PC / NPC s sex                       */
    byte   attackers;
    char    invis_level;	/* visibility of gods         */
    
    short delete_flag;		/* 0 to not delete	    */
    uword clss;			/* PC s class or NPC alignment          */
    word weight;		/* PC / NPC s weight                    */
    word height;		/* PC / NPC s height                    */
    
    dword hometown;		/* PC s Hometown (zone)                 */
    time_t birth;		/* This represents the characters age   */
    time_t logon;		/* Time of the last logon (used to calculate played) */
    time_t played;		/* This is the total accumulated time played in secs */
    time_t motd;		/* PC last time we saw the motd		*/
    time_t imotd;		/* PC last time we saw the imotd	*/
    
    struct char_ability_data abilities;	/* Abilities                  */
    
    word flee;			// hp flee threshold
    
    word mana;         
    word max_mana;
    word regen_mana;
    
    word hit;   
    word max_hit;		/* Max hit for NPC                         */
    word regen_hit;
    
    word move;  
    word max_move;		/* Max move for NPC                        */
    word regen_move;
    
    word armor;			/* Internal -100..100, external -10..10 AC */
    byte hitroll;		/* Any bonus or penalty to the hit roll    */
    byte damroll;		/* Any bonus or penalty to the damage roll */
    
    dword parry;		// last time we parried
    
    dword gold;			/* Money carried                           */
    dword bankgold;		/* gold in the bank.                       */
    dword exp;			/* The experience of the player            */
    
    byte position;		/* Standing or ...                         */
    byte default_pos;		/* Default position for NPC                */
    ubyte spells_to_learn;	/* How many can you learn yet this level   */
    byte carry_items;		/* Number of items carried                 */
    byte damnodice;		/* The number of damage dice's            */
    byte damsizedice;		/* The size of the damage dice's          */
    byte last_direction;	/* The last direction the monster went    */
    
    byte conditions[3];		/* Drunk full etc.                        */
    
    int carry_weight;		/* Carried weight                          */
    int timer;			/* Timer for update                        */
    dword was_in_room;		/* storage of location for linkdead people */
    int attack_type;		/* The Attack Type Bitvector for NPC's    */
    word alignment;		/* +-1000 for alignments                  */
    word c_alignment;           /* +-1000 for chosen alignments -Bel     */    
    
    CHARACTER	fighting;	/* Opponent                             */
    CHARACTER	hunting;	/* Hunting person..                     */
    CHARACTER	was_fighting;	// who was beating on us when we lost link

    CHARACTER	binding;	/* binding shapeshifter */
    CHARACTER	binded_by;	/* bound */
    CHARACTER	ridden_by;
    CHARACTER	mounted_on;

    uqword god_cmds;		/* Bitvector of god commands               */
    
    FLAGS affected_by;		/* Bitvector for spells/skills affected by */ 
    
    FLAGS mob_act;		/* flags for NPC behavior                  */
    FLAGS flags;		/* pc flags, used to be shared with act */
    
    word apply_saving_throw[5]; /* Saving throw (Bonuses)             */
    
    word	prompt_delay;
    sstring_t	prompt;
    sstring_t	hostname;
    
    struct char_skill_data *skills; /* Skills                     */
    
    affected_type *affected; /* affected by what spells    */
    OBJECT equipment[MAX_WEAR]; /* Equipment array            */
    
    OBJLIST carrying;

    struct descriptor_data *desc; /* NULL for mobiles           */
    CHARACTER orig;		/* Special for polymorph      */
    CHARACTER curr;
    
    CHARACTER master;		// Who is char following?
    CHARACTERS followers;	// who's following us

    dword rent_cost;		/* cost of last offer... */
    
    CAliases *aliases;
    int freeze;			/* char cant do anything      */
    
    FLAGS channels;		/* channels this character has blocked */
    word guild;			// guild membership
    word guild_level;		// guild level
    
    struct 
    {
	byte			valid;
	byte			clss;
	byte			level;
	long			exp;
    }				res_info;
    
#define	MAX_CHAR_TIMERS		20
    
    event_t*			timers[MAX_CHAR_TIMERS];
    
    struct track_path*		hunt_info;
    
    CHARACTER			other_gate;
    
    CHARACTER			reply_to;

    SpecialProc*		specials;

    CHARACTER			Ident(void);
    void			Ident(CHARACTER);

private:
    CHARACTER		myIdent;
    void clear(void);
};


/* ======================================================================== */

struct weather_data
{
    int pressure;		/* How is the pressure ( Mb ) */
    int change;			/* How fast and what way does it change. */
    int sky;			/* How is the sky. */
    int sunlight;		/* And how much sun. */
};

struct obj_cost		/* used in act.other.c:do_save as
			   well as in reception2.c */
{
    int total_cost;
    int no_carried;
    int lims;
    bool ok;
};

/* ***********************************************************
 *  The following structures are related to descriptor_data   *
 *********************************************************** */



struct txt_block
{
    char *text;
    int	start;
    struct txt_block *next;
};

struct txt_q
{
    struct txt_block *head;
    struct txt_block *tail;
};

struct snoop_data
{
    CHARACTER snooping;	
    /* Who is this char snooping */
    CHARACTER snoop_by;
    /* And who is snooping on this char */
};

struct process_t;

class descriptor_data : public game_data
{
public:
    descriptor_data(bool stack = false);
    ~descriptor_data(void);

    byte		type(void)		{ return DATATYPE_DESC; };
    const char*		GetName(void)		{ return hostname; };

    int descriptor;		/* file descriptor for socket */
    sstring_t	hostname;
    int connected;		/* mode of 'connectedness'    */
    int wait;			/* wait for how many loops    */
    char *showstr_head;		/* for paging through texts   */
    char *showstr_point;	/*       -                    */
    char **str;			/* for the modify-str system  */
    int max_str;		/* -                          */
    sstring_t* sstr;		/* alternate form...		*/
    void (*input_fun)(struct char_data *, char *);
    /* for editors etc.           */
    short prompt_timer;	/* control of prompt-printing */
    char buf[MAX_STRING_LENGTH]; /* buffer for raw input       */
    char last_input[MAX_INPUT_LENGTH]; /* the last input         */
    struct txt_q output;	       /* q of strings to send       */
    struct txt_q input;		       /* q of unprocessed input     */

    // Cant change this to CHARACTER - because it is needed during the
    // connection process, before char_to_world occurs!
    // there is a 1-1 relationship anyway, so not so important.
    char_data* character;       /* linked to char             */

    struct snoop_data snoop;	       /* to snoop people.	    */
    int pwd_attempt;
    int auth_state;		// how authorized are they
    process_t*	ns_proc;

    int Ident(void) const { return myIdent; }
    void Ident(int id) { myIdent = id; }

    int myIdent;
};

struct msg_type 
{
    char *attacker_msg;		/* message to attacker */
    char *victim_msg;		/* message to victim   */
    char *room_msg;		/* message to room     */
};

struct message_type
{
    struct msg_type die_msg;	/* messages when death            */
    struct msg_type miss_msg;	/* messages when miss             */
    struct msg_type hit_msg;	/* messages when hit              */
    struct msg_type sanctuary_msg; /* messages when hit on sanctuary */
    struct msg_type god_msg;	   /* messages when hit on god       */
    struct message_type *next;	   /* to next messages of this kind.*/
};

struct message_list
{
    int a_type;			/* Attack type */
    int number_of_attacks;	/* How many attack messages to chose from. */
    struct message_type *msg;	/* List of messages. */
};

struct dex_skill_type
{
    byte	p_pocket;
    byte	p_locks;
    byte	traps;
    byte	sneak;
    byte	hide;
};

struct dex_app_type
{
    byte	reaction;
    byte	miss_att;
    byte	defensive;
};

struct str_app_type
{
    byte	tohit;		/* To Hit (THAC0) Bonus/Penalty        */
    byte	todam;		/* Damage Bonus/Penalty                */
    word	carry_w;	/* Maximum weight that can be carrried */
    word	wield_w;	/* Maximum weight that can be wielded  */
};

struct wis_app_type
{
    int bonus;			/* how many bonus skills a player can */
    /* practice pr. level                 */
};

struct int_app_type
{
    byte learn;			/* how many % a player learns a spell/skill */
};

struct con_app_type
{
    byte	hitp;
    byte	shock;
};

struct stat_cap_type
{
    byte	str;
    byte	intel;
    byte	wis;
    byte	dex;
    byte	con;
};


/************************************************************/

struct social_messg
{
    int act_nr;
    int hide;
    int min_victim_position;	/* Position of victim */

    /* No argument was supplied */
    char *char_no_arg;
    char *others_no_arg;

    /* An argument was there, and a victim was found */
    char *char_found;		/* if NULL, read no further, ignore args */
    char *others_found;
    char *vict_found;

    /* An argument was there, but no victim was found */
    char *not_found;

    /* The victim turned out to be the character */
    char *char_auto;
    char *others_auto;
};



#endif
