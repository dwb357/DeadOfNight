#ifndef STRUCTS_H
#define STRUCTS_H

/*************************************************************************
 *  file: structs.h , Structures        .                  Part of DIKUMUD *
 *  Usage: Declarations of central data structures                         *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
*  Copyright (C) 1998-2002 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/03/02 20:46:30 $
*  $Revision: 1.109 $
 ************************************************************************* */

#include <sys/types.h>

#if !defined(__GNUC__) || __GNUC__ < 2 || (__GNUC_MINOR__ < 6 && __GNUC__ == 2)
typedef ubyte bool;
#endif

#include <cstdio>
#include <vector>
#include <algorithm>
#include <list>
#include <deque>
#include <map>

typedef long	GAMEDATA;
typedef long 	EVENTDATA;
typedef dword	experience_t;

#include "util_mem.h"
#include "sstring.h"
#include "values.h"
#include "occur_types.h"
#include "CAliases.h"
#include "cmdtab.h"

#define MAX_STRING_LENGTH   4096
#define MAX_INPUT_LENGTH     160
#define MAX_MESSAGES          60
#define MAX_OBJ_AFFECT		5
#define OBJ_NOTIMER    -7000000

class event_t;

/* This structure is purely intended to be an easy way to transfer */
/* and return information about time (real or mudwise).            */
class time_info_data {
public:
    word hours, day, month;
    word year;
};

/*
 * memory stuff
 */
class Opinion {
public:
    vector<GAMEDATA, ptrfree>	clist;
    int    		sex;	/*number 1=male,2=female,3=both,
    				  4=neut,5=m&n,6=f&n,7=all*/
    int    		race;	/*number */
    uword  		clss;	/* 1=m,2=c,4=f,8=t */
    dword    		vnum;	/* # */
    int    		evil;	/* align < evil = attack */
    int    		good;	/* align > good = attack */
};

class DOMElement;
class DOMDocument;

template <typename __type>
class SpecialProc {
public:
    typedef bool (*__proc)(__type* targ,
			   char_data* ch,
			   OccurType type,
			   CmdType cmd,
			   const void* arg,
			   SpecialProc<__type>* sp);

    SpecialProc(const char* iName,
		dword iInterest,
                dword iExtra,
		__proc iProc)
        : name(iName),
	  proc(iProc),
	  interest(iInterest),
	  extra(iExtra)
    {
    }
    SpecialProc(const SpecialProc& iSrc)
        : name(iSrc.name),
	  proc(iSrc.proc),
	  interest(iSrc.interest),
	  extra(iSrc.extra)
    {
    }
    ~SpecialProc(void) {}

    sstring_t		name;
    __proc		proc;
    dword		interest;
    dword		extra;
};

class affected_type;

/* ======================================================================= */
/* class game_data: the base class for room_data, obj_data, and char_data  */
class game_data {
protected:
    game_data(bool iStack = false) {
        game_hash.insert(pair<long,game_data*>(currentMax,this));
        mIdent=currentMax;
        currentMax++;
        mLive = true;
        mStack = iStack;
        mStrIdent_Ident=0;
    };


public:
    virtual ~game_data(void);

    virtual void kill(void);

    virtual byte type(void) const = 0;
    virtual const char *GetName(void) const = 0;

    bool	live(bool iLive) {
        return mLive = iLive;
    }

    bool	live(void) const {
        return mLive;
    }
    bool	stack(void) const {
        return mStack;
    }
    GAMEDATA Ident() const{
        return mIdent;
    }

    void NewIdentity() {
        game_hash.erase(mIdent);
        game_hash.insert(pair<long,game_data*>(currentMax,this));
        mIdent=currentMax;
        currentMax++;
    }
    const sstring_t&	StrIdent(void) const;

    virtual void affect_modify(byte loc, long mod, long bitv, bool add);
    static long currentMax;
    static map<GAMEDATA, game_data*> game_hash;
    static game_data* FindGame(GAMEDATA in) {
         if (in==0) return NULL;
         map<GAMEDATA, game_data*>::iterator temp = game_hash.find(in);
         if (temp!=game_hash.end())
             return (*temp).second;
         else
             return NULL;
    }
    list<affected_type*> affected;

private:
    GAMEDATA	mIdent;
    bool	mLive;
    bool	mStack;
    sstring_t	mStrIdent;
    GAMEDATA	mStrIdent_Ident;
};

class obj_data;
class room_data;
class char_data;

template <class T, class Alloc = collectable>
class game_list : public list<T, Alloc> {
public:
    typedef typename list<T, Alloc>::iterator iterator;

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

class GDLIST : public list<GAMEDATA> {
public:
    typedef list<GAMEDATA>::iterator iterator;
    typedef list<GAMEDATA>::const_iterator const_iterator;

    void erase(iterator it) {
        list<GAMEDATA>::erase(it);
    }
    void erase(GAMEDATA targ) {
        iterator	it;

        if((it = find(begin(), end(), targ)) != end())
            erase(it);
    }
    void push_front(GAMEDATA targ) {
        list<GAMEDATA>::insert(begin(), targ);
    }
};

typedef game_list<obj_data*>	obj_list;
typedef game_list<char_data*>	char_list;
typedef std::vector<GAMEDATA>	GAMEDATAS;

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
    GAMEDATAS	__list = ch->followers;					\
    GAMEDATA __tempIdent = ch->Ident();					\
    for(GAMEDATAS::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	char_data* follower = FindChar(*__it);				\
	if (follower==NULL || follower->master!=__tempIdent)		\
	    continue;							\

#define CHAR_IN_GDLIST(ch, list)					\
{									\
    GDLIST	__list = list;					\
    for(GDLIST::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	char_data* ch = FindChar(*__it);				\
	if (ch==NULL || !ch->live())					\
	    continue;							\

#define OBJ_IN_GDLIST(obj, list)					\
{									\
    GDLIST	__list = list;					\
    for(GDLIST::iterator __it = __list.begin() ; __it != __list.end() ; ++__it) \
    {									\
	obj_data* obj = FindObject(*__it);				\
	if (obj==NULL || !obj->live())					\
	    continue;							\


extern game_list<game_data*>		delete_list;
extern game_list<event_t*>		delete_event_list;

/* ======================== Structure for object ========================= */
class extra_descr_data {
public:
    sstring_t keyword;		/* Keyword in look/examine          */
    sstring_t description;	/* What to see                      */

    extra_descr_data(void) {}

    extra_descr_data(const sstring_t& key, const sstring_t& descr)
            : keyword(key), description(descr) {}

    extra_descr_data(const extra_descr_data& src) {
        keyword = src.keyword;
        description = src.description;
    }

    extra_descr_data& operator=(const extra_descr_data& src) {
        keyword = src.keyword;
        description = src.description;
        return *this;
    }

    extra_descr_data(DOMElement* node);
    DOMElement*	buildDOM(DOMDocument* document);
};

class obj_affected_type {
public:
    short location;		/* Which ability to change (APPLY_XXX) */
    long modifier;		/* How much it changes by              */

    obj_affected_type(short loc, long mod) :
	location(loc), modifier(mod)
    {}

    obj_affected_type(void) : location(APPLY_NONE), modifier(0) {}

    obj_affected_type(const obj_affected_type& src)
	: location(src.location), modifier(src.modifier) {}

    obj_affected_type& operator=(const obj_affected_type& src)
    {
	location = src.location;
	modifier = src.modifier;
	return *this;
    }

    obj_affected_type(DOMElement* node);
    DOMElement*	buildDOM(DOMDocument* document);
};

class obj_data : public game_data {
public:
    obj_data(bool stack = false);
    obj_data(obj_data *obj, bool stack = false);
    virtual ~obj_data(void);

    byte		type(void) const {
        return DATATYPE_OBJ;
    };
    const char*		GetName(void) const {
        return name.c_str();
    };
    void affect_modify(byte loc, long mod, long bitv, bool add);

    void		CopyFields(obj_data* src);

    obj_data(DOMElement* node);
    DOMElement*	buildDOM(DOMDocument* document);

    dword item_number;		/* Where in data-base               */
    dword char_vnum;		/* for ressurection     */
    dword value[4];		/* Values of the item (see list)    */
    byte type_flag;		/* Type of item                     */
    byte   eq_pos;		/* what is the equip. pos?          */
    byte level;			// minimum level to use object
    bool auto_level;		// level was guessed at
    FLAGS wear_flags;		/* Where you can wear it            */
    FLAGS extra_flags;		/* If it hums,glows etc             */
    dword weight;		/* Weight what else                 */
    dword cont_weight;		/* contained weight		    */
    dword cost;			/* Value when sold (gp.)            */
    dword cost_per_day;		/* Cost to keep pr. real day        */
    dword timer;		/* Timer for object                 */
    FLAGS rest_flags;		// restrictions

    int in_room;		/* In what room -1 when conta/carr  */
    vector<obj_affected_type>	affected; /* Which abilities in PC to change  */

    sstring_t name;		/* Title of object :get etc.        */
    sstring_t description ;	/* When in room                     */
    sstring_t short_description; /* when worn/carry/in cont.         */
    sstring_t action_description; /* What to write when used          */
    sstring_t loader;		   // who originally loaded this object
    vector<extra_descr_data>	ex_descriptions;
    GAMEDATA carried_by;	/* Carried by :0 in room/conta   */
    GAMEDATA equipped_by;     /* equipped by :0 in room/conta  */

    GAMEDATA in_obj;		/* In what object NULL when none    */
    GDLIST contains;		/* Contains objects                 */

    sstring_t char_name;
    EVENTDATA   corpse_timer;
    EVENTDATA   sound_timer;

    vector<SpecialProc<obj_data> >	specials;

    void		set_modified(void);

private:
    void clear(void);
};

/* ============  Auxilliary structures for rooms =====================*/

class room_direction_data {
public:
    sstring_t general_description;	/* When look DIR.                  */
    sstring_t keyword;		/* for open/close                  */
    word exit_info;		/* Exit info                       */
    dword key;			/* Key's number (-1 for no key)    */
    dword to_room;		/* Where direction leeds (NOWHERE) */

    room_direction_data(void) {}

    room_direction_data(const room_direction_data& src)
	: general_description(src.general_description),
	  keyword(src.keyword),
	  exit_info(src.exit_info),
	  key(src.key),
	  to_room(src.to_room)
    {}

    room_direction_data& operator=(const room_direction_data& src)
    {
	general_description = src.general_description;
	keyword = src.keyword;
	exit_info = src.exit_info;
	key = src.key;
	to_room = src.to_room;
	return *this;
    }

    room_direction_data(DOMElement* node);
    DOMElement*	buildDOM(DOMDocument* document);
};

class mob_death {
public:
    mob_death(dword mob_in) {
        mob = mob_in;
        count = 1;
    }

    dword	mob;
    int		count;
};

enum DirType {
    DirNorth = 0,
    DirEast = 1,
    DirSouth = 2,
    DirWest = 3,
    DirUp = 4,
    DirDown = 5,
    DirInvalid = -1
};

/* ========================= Structure for room ========================== */
class room_data : public game_data {
public:
    room_data(bool stack = false);
    ~room_data(void);

    byte type(void) const{
        return DATATYPE_ROOM;
    };
    const char *GetName(void) const {
        return name.c_str();
    };
    void affect_modify(byte loc, long mod, long bitv, bool add);

    room_data(DOMElement* node);
    DOMElement* buildDOM(DOMDocument* doc);

    dword number;               /* Rooms number                       */
    word zone;			/* Room zone (for resetting)          */
    int sector_type;		/* sector type (move/hide)            */

    int river_dir;		/* dir of flow on river               */
    int river_speed;		/* speed of flow on river             */

    dword light;		// relative lightness of room, can see at 32

    unsigned char moblim;	/* # of mobs allowed in room.         */

    FLAGS tele_mask;		/* flags for use with teleport        */

    int  tele_time;		/* time to a teleport                 */
    int  tele_targ;		/* target room of a teleport          */
    int  tele_cnt;		/* countdown teleports                */
    EVENTDATA tele_event;	/* event trigger for timed teleports  */
    EVENTDATA river_event;	/* event trigger for river drifting   */

    sstring_t name;		/* Rooms name 'You are ...'           */
    sstring_t description;	/* Shown when entered                 */
    vector<extra_descr_data>	ex_descriptions;
    room_direction_data *dir_option[6]; /* Directions           */
    FLAGS room_flags;		/* DEATH,DARK ... etc                 */

    vector<SpecialProc<room_data> > specials;	// special proc list

    GDLIST contents;		/* List of items in room              */
    GDLIST people;	
/* List of NPC / PC in room           */

    int mob_count;		/* how many in room		       */
    int pcs_in_room;

    GDLIST lurkers;		// list of mobs that will be back in the
    // room come nightfall

    vector<mob_death> deaths;	// record of who's died here lately
}
;
/* ======================================================================== */

/* The following defs and structures are related to char_data   */

#define MAX_AFFECT  25

class char_ability_data {
public:
    byte str;
    byte intel;
    byte wis;
    byte dex;
    byte con;
};
#define MAX_STAT	30

/* ================== Structure for player/non-player ===================== */
class CAliases;
class Board;
class track_path;

class char_data : public game_data {
public:
    char_data(bool stack = false);
    char_data(char_data *ch, bool stack = false);
    ~char_data(void);

    byte type(void) const {
        return DATATYPE_CHAR;
    };
    const char *GetName(void) const {
        return name.c_str();
    };
    void affect_modify(byte loc, long mod, long bitv, bool add);

    char_data(DOMElement* node);
    DOMElement* buildDOM(DOMDocument* doc);

    void		CopyFields(char_data* src);

    sstring_t	password;

    dword in_room;		/* Location                    */
    dword in_room_saved;
    Board* board;

    FLAGS resist;		/* Resistances                  */
    FLAGS immune;		/* Meta Immunities             */
    FLAGS susc;			/* susceptibilities            */

    FLAGS i_resist;		// inherent resists and susc
    FLAGS i_immune;
    FLAGS i_susc;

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

    byte file_version;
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

    char_ability_data abilities;	/* Abilities                  */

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
    experience_t exp;		/* The experience of the player            */

    byte position;		/* Standing or ...                         */
    byte default_pos;		/* Default position for NPC                */
    ubyte spells_to_learn;	/* How many can you learn yet this level   */
    byte carry_items;		/* Number of items carried                 */
    byte damnodice;		/* The number of damage dice's            */
    byte damsizedice;		/* The size of the damage dice's          */
    byte i_damsizedice;		/* The size of the damage dice's          */
    byte last_direction;	/* The last direction the monster went    */

    byte conditions[3];		/* Drunk full etc.                        */

    int carry_weight;		/* Carried weight                          */
    int timer;			/* Timer for update                        */
    dword was_in_room;		/* storage of location for linkdead people */
    int attack_type;		/* The Attack Type Bitvector for NPC's    */
    word alignment;		/* +-1000 for alignments                  */
    word c_alignment;           /* +-1000 for chosen alignments -Bel     */

    GAMEDATA	fighting;	/* Opponent                             */
    GAMEDATA	hunting;	/* Hunting person..                     */
    GAMEDATA	was_fighting;	// who was beating on us when we lost link

    GAMEDATA	binding;	/* binding shapeshifter */
    GAMEDATA	binded_by;	/* bound */
    GAMEDATA	ridden_by;
    GAMEDATA	mounted_on;

    uqword god_cmds;		/* Bitvector of god commands               */

    FLAGS affected_by;		/* Bitvector for spells/skills affected by */
    FLAGS i_affected_by;	/* affects not from spells or equipment */

    FLAGS mob_act;		/* flags for NPC behavior                  */
    FLAGS flags;		/* pc flags, used to be shared with act */

    word apply_saving_throw[5]; /* Saving throw (Bonuses)             */

    word	prompt_delay;
    sstring_t	prompt;
    sstring_t	hostname;

    vector<word> skills;	/* Skills                     */

    GAMEDATA equipment[MAX_WEAR]; /* Equipment array            */

    GDLIST carrying;

    GAMEDATA desc; /* NULL for mobiles           */
    GAMEDATA orig;		/* Special for polymorph      */
    GAMEDATA curr;

    GAMEDATA master;		// Who is char following?
    GAMEDATAS followers;	// who's following us
    GAMEDATA ordered_by;	// who ordered us to do stuff?

    dword rent_cost;		/* cost of last offer... */

    CAliases aliases;
    int freeze;			/* char cant do anything      */

    FLAGS channels;		/* channels this character has blocked */
    word guild;			// guild membership
    word guild_level;		// guild level

    class {
    public:
        byte			valid;
        byte			clss;
        byte			level;
        experience_t		exp;
    }
    res_info;

#define	MAX_CHAR_TIMERS		20

    EVENTDATA			timers[MAX_CHAR_TIMERS];

    track_path*		hunt_info;

    GAMEDATA			other_gate;

    GAMEDATA			reply_to;

    vector<SpecialProc<char_data> >		specials;

    sstring_t			notes;

    static void			save_modified(void);

    bool			is_modified(void) const;
    void			set_modified(void);
    void			clr_modified(void);

private:
    void clear(void);
    bool			modified;
};


/* ======================================================================== */

class weather_data {
public:
    int pressure;		/* How is the pressure ( Mb ) */
    int change;			/* How fast and what way does it change. */
    int sky;			/* How is the sky. */
    int sunlight;		/* And how much sun. */
};

class obj_cost		/* used in act.other.c:do_save as
    			   well as in reception2.c */ {
public:
    int total_cost;
    int no_carried;
    int lims;
    bool ok;
};

/* ***********************************************************
 *  The following structures are related to descriptor_data   *
 *********************************************************** */



class txt_block {
public:
    sstring_t text;
    int	start;
};

typedef deque<txt_block*> txt_q;

class snoop_data {
public:
    GAMEDATA snooping;
    /* Who is this char snooping */
    GAMEDATA snoop_by;
    /* And who is snooping on this char */
};

class process_t;

class descriptor_data : public game_data {
public:
    descriptor_data(bool stack = false);
    ~descriptor_data(void);

    byte		type(void) const {
        return DATATYPE_DESC;
    };
    const char*		GetName(void) const {
        return hostname.c_str();
    };
    void affect_modify(byte loc, long mod, long bitv, bool add);

    int descriptor;		/* file descriptor for socket */
    sstring_t	name;
    sstring_t	hostname;
    int connected;		/* mode of 'connectedness'    */
    int wait;			/* wait for how many loops    */
    sstring_t showstr_head;		/* for paging through texts   */
    int showstr_point;	/*       -                    */
    int max_str;		/* -                          */
    sstring_t* sstr;		/* alternate form...		*/
    void (*input_fun)(descriptor_data *, char *);
    /* for editors etc.           */
    short prompt_timer;	/* control of prompt-printing */
    char buf[MAX_STRING_LENGTH]; /* buffer for raw input       */
    char last_input[MAX_INPUT_LENGTH]; /* the last input         */
    txt_q output;	       /* q of strings to send       */
    txt_q input;		       /* q of unprocessed input     */

    GAMEDATA character;       /* linked to char             */

    snoop_data snoop;	       /* to snoop people.	    */
    int pwd_attempt;
    int auth_state;		// how authorized are they
    process_t*	ns_proc;

};

class msg_type {
public:
    sstring_t attacker_msg;		/* message to attacker */
    sstring_t victim_msg;		/* message to victim   */
    sstring_t room_msg;		/* message to room     */
};

class message_type {
public:
    msg_type die_msg;	/* messages when death            */
    msg_type miss_msg;	/* messages when miss             */
    msg_type hit_msg;	/* messages when hit              */
    msg_type sanctuary_msg; /* messages when hit on sanctuary */
    msg_type god_msg;	   /* messages when hit on god       */
};

class message_list {
public:
    int a_type;			/* Attack type */
    int number_of_attacks;	/* How many attack messages to chose from. */
    vector<message_type> msg;	/* List of messages. */
};

class dex_skill_type {
public:
    byte	p_pocket;
    byte	p_locks;
    byte	traps;
    byte	sneak;
    byte	hide;
};

class dex_app_type {
public:
    byte	reaction;
    byte	miss_att;
    byte	defensive;
};

class str_app_type {
public:
    byte	tohit;		/* To Hit (THAC0) Bonus/Penalty        */
    byte	todam;		/* Damage Bonus/Penalty                */
    word	carry_w;	/* Maximum weight that can be carrried */
    word	wield_w;	/* Maximum weight that can be wielded  */
};

class wis_app_type {
public:
    int bonus;			/* how many bonus skills a player can */
    /* practice pr. level                 */
};

class int_app_type {
public:
    byte learn;			/* how many % a player learns a spell/skill */
};

class con_app_type {
public:
    byte	hitp;
    byte	shock;
};

class stat_cap_type {
public:
    byte	str;
    byte	intel;
    byte	wis;
    byte	dex;
    byte	con;
};


/************************************************************/

class social_messg {
public:
    int act_nr;
    int hide;
    int min_victim_position;	/* Position of victim */

    /* No argument was supplied */
    sstring_t char_no_arg;
    sstring_t others_no_arg;

    bool short_version;
    /* An argument was there, and a victim was found */
    sstring_t char_found;		/* if NULL, read no further, ignore args */
    sstring_t others_found;
    sstring_t vict_found;

    /* An argument was there, but no victim was found */
    sstring_t not_found;

    /* The victim turned out to be the character */
    sstring_t char_auto;
    sstring_t others_auto;
};



#endif
