#ifndef SPELLTAB_H
#define SPELLTAB_H

/*
*  $Author: dwb $
*  $Date: 1998/08/15 06:09:44 $
*  $Revision: 1.7 $
*/

#include <map>

#define TAR_IGNORE	 (1<< 0)
#define TAR_CHAR_ROOM	 (1<< 1)
#define TAR_CHAR_WORLD	 (1<< 2)
#define TAR_DEFAULT_SELF (1<< 3)
#define TAR_FIGHT_VICT	 (1<< 4)
#define TAR_SELF_ONLY	 (1<< 5) /* Only a check, use with ei. TAR_CHAR_ROOM */
#define TAR_SELF_NONO	 (1<< 6) /* Only a check, use with ei. TAR_CHAR_ROOM */
#define TAR_OBJ_INV	 (1<< 7)
#define TAR_OBJ_ROOM	 (1<< 8)
#define TAR_OBJ_WORLD	 (1<< 9)
#define TAR_OBJ_EQUIP	 (1<<10)
#define TAR_NAME	 (1<<11)
#define TAR_VIOLENT	 (1<<12)
#define TAR_ROOM         (1<<13) /* spells which target the room  */
#define TAR_SKILL	 (1<<14) /* spell is really a skill in disguise... */
#define TAR_AREA	 (1<<15) /* spell is area affect */
#define TAR_NOTEACH	 (1<<16) /* not taught by normal guildmasters */
#define TAR_SONG	 (1<<17) /* really a song, changes some rules, like
				    makes TAR_AREA iterate the room */
#define TAR_OBJ_OPTION  (1<<18)	 /* target obj is optional */

class spell_info {
public:
    spell_info(const char* iName,
	       int iNumber,
	       int iBeats,
	       int iMana,
	       int iMinPos,
	       int iFlags,
	       byte* iLevels);
    virtual ~spell_info(void);

    static spell_info* SpellByNumber(int iNumber);
    static spell_info* SpellByName(const char* name, bool* oAmbiguous = 0);
    static const char* SpellName(int iNumber);

    virtual void do_spell(byte level, struct char_data* ch, int type,
			  struct char_data *victim, struct obj_data *obj);

    virtual void cast(byte level, char_data *ch, char *arg,
		      int type, char_data *tar_ch,
		      obj_data *tar_obj);
    virtual void spell(byte level, char_data *ch,
		       int type, char_data *tar_ch,
		       obj_data *tar_obj);
    virtual int logic(char_data *ch, char_data *vict);
    virtual void pre_call(char_data *ch, char_data *vict);

    virtual void do_area_attack(byte level, char_data* caster, int type);
    virtual void do_area_spell(byte level, char_data* caster, int type);

    virtual bool CanLearn(char_data* ch);
    virtual const char* stype(void) const {
	switch(type())
	{
	case SPELL_TYPE_SPELL:	return "Spell";
	case SPELL_TYPE_SKILL:	return "Skill";
	case SPELL_TYPE_SONG:	return "Song";
	}
	return "Unknown";
    }
    virtual int type(void) const {
	return (targets & TAR_SKILL) ? SPELL_TYPE_SKILL :
	    ((targets & TAR_SONG) ? SPELL_TYPE_SONG : SPELL_TYPE_SPELL);
    }

    typedef map<int,spell_info*,less<int> >	spell_list_t;
    typedef spell_list_t::iterator		iterator;
    typedef spell_list_t::const_iterator	const_iterator;

    static iterator		begin(void);
    static iterator		end(void);

private:
    static void Register(spell_info* iSkill);
    static void Unregister(spell_info* iSkill);

public:
    const char*	name;
    short	skill;
    byte	beats;
    dword	minimum_position;
    short	min_usesmana;
    int		targets;
    byte*	min_level;
};

inline spell_info* locate_spell(char* name, int exact)
{
    return spell_info::SpellByName(name);
}

inline spell_info* spell_by_number(int no)
{
    return spell_info::SpellByNumber(no);
}

inline const char* spell_name(int no)
{
    return spell_info::SpellName(no);
}

bool spell_target(char_data* ch,
		  int bits, char* args,
		  char_data** tar_char, 
		  obj_data** tar_obj);

inline int CanLearn(char_data* ch, spell_info* spell)
{
    return spell ? spell->CanLearn(ch) : FALSE;
}

inline int CanLearn(char_data* ch, int spellNo)
{
    return CanLearn(ch, spell_info::SpellByNumber(spellNo));
}

inline void cast_spell(int spellNo, int level, char_data *ch, char *arg,
		       int type, char_data *tar_ch,
		       obj_data *tar_obj)
{
    if(level > 127)
	level = 127;
    spell_info*	spell = spell_info::SpellByNumber(spellNo);
    if(spell)
	spell->cast(level, ch, arg, type, tar_ch, tar_obj);
}

extern int spell_count;

class SkillInfo : public spell_info {
public:
    SkillInfo(const char* iName,
	      int iNumber,
	      int iFlags,
	      byte* iLevels,
	      int iBeats = 0,
	      int iMana = 0,
	      int iMinPos = WHILE_STANDING)
	: spell_info(iName, iNumber, iBeats, iMana, iMinPos, 
		     (iFlags | TAR_SKILL) & ~TAR_SONG, iLevels)
	{
	}
};

class SpellInfo : public spell_info {
public:
    SpellInfo(const char* iName,
	      int iNumber,
	      int iBeats,
	      int iMana,
	      int iMinPos,
	      int iFlags,
	      byte* iLevels)
	: spell_info(iName, iNumber, iBeats, iMana, 
		     iMinPos, iFlags & ~(TAR_SKILL | TAR_SONG), iLevels)
	{
	}
};

#define SPELL_CLASS(name)	name##_class

#define REGISTER_SPELL(name, ma, cl, wa, th, pa, dr, ps, ra, sh, ba)	\
byte SPELL_CLASS(name)::levels[] = { ma, cl, wa, th, pa, dr, ps, ra, sh, ba};\
static SPELL_CLASS(name) name##_register;

#define REGISTER_SKILL(name, num, tar, ma, cl, wa, th, pa, dr, ps, ra, sh, ba) \
static byte name##_levels[] = { ma, cl, wa, th, pa, dr, ps, ra, sh, ba};\
static SkillInfo name##_register(#name, num, tar, name##_levels);


//
// a couple of utility classes to enable you to get a list of skills
// sorted by level for a given class
//
#include <stack.h>

class skill_sorter
{
public:
    skill_sorter(void)		{ mClss = 0;    }

    void set_class(int iClss)	{ mClss = iClss; }

    bool operator()(const spell_info*& a, const spell_info*& b) const {
	if(a->type() < b->type())
	    return false;
	else if(a->type() > b->type())
	    return true;
	else
	    return a->min_level[mClss] > b->min_level[mClss];
    }

private:
    int mClss;
};

class sorted_skills :
    public priority_queue< vector<spell_info*>, skill_sorter>
{
public:
    sorted_skills(int clss, int max = -1) {
	spell_info*		spell;
	spell_info::iterator	it;

	comp.set_class(clss);

	for(it = spell_info::begin() ; it != spell_info::end() ; ++it)
	{
	    spell = (*it).second;
	
	    if(!spell->min_level[clss])
		continue;

	    if(max == -1 || spell->min_level[clss] <= max)
		push(spell);
	}
    }
};

#endif

