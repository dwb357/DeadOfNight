#ifndef SPELLTAB_H
#define SPELLTAB_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 16:38:43 $
*  $Revision: 1.22 $
*/

#include <map>
#include "structs.h"
#include "spell_proc.h"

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
/* #define TAR_NAME	 (1<<11) - removed - better ways exist then
fudge */
#define TAR_VIOLENT	 (1<<12)
#define TAR_ROOM         (1<<13) /* spells which target the room  */
#define TAR_SKILL	 (1<<14) /* spell is really a skill in disguise... */
#define TAR_AREA	 (1<<15) /* spell is area affect */
#define TAR_NOTEACH	 (1<<16) /* not taught by normal guildmasters */
#define TAR_SONG	 (1<<17) /* really a song, changes some rules, like
makes TAR_AREA iterate the room */
#define TAR_OBJ_OPTION  (1<<18)	 /* target obj is optional */
#define TAR_RACIAL	 (1<<19) // racial skill don't show in normal lists
#define TAR_DEFAULT_ROOM (1<<20) // no arg= curr room.
#define TAR_NOCAP        (1<<21) // practice level isnt caped by race/class limitations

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

    virtual void do_spell(SPELL_ARGS);

#define SPELL_CLASS_CAST_ARGS byte level, char_data *ch, const char *arg, \
                              int type, game_data* target
    virtual void cast(SPELL_CLASS_CAST_ARGS);


    virtual void spell(SPELL_ARGS);
    virtual int logic(char_data *ch, char_data *vict);
    virtual void pre_call(char_data *ch, char_data *vict);

    virtual void do_area_attack(byte level, char_data* caster, int type);
    virtual void do_area_spell(byte level, char_data* caster, int type);

    virtual bool CanLearn(char_data* ch);
    virtual const char* stype(void) const {
        switch(type()) {
        case SPELL_TYPE_SPELL:
            return "Spell";
        case SPELL_TYPE_SKILL:
            return "Skill";
        case SPELL_TYPE_SONG:
            return "Song";
        }
        return "Unknown";
    }
    virtual int type(void) const {
        return (targets & TAR_SKILL) ? SPELL_TYPE_SKILL :
               ((targets & TAR_SONG) ? SPELL_TYPE_SONG : SPELL_TYPE_SPELL);
    }

    typedef vector<spell_info*, collectable>	spell_list_t;
    typedef spell_list_t::iterator		iterator;
    typedef spell_list_t::const_iterator	const_iterator;

    static iterator		begin(void);
    static iterator		end(void);

private:
    static void Register(spell_info* iSkill);
    static void Unregister(spell_info* iSkill);
    static void MakeList(void);

public:
    const char*	name;
    short	skill;
    byte	beats;
    dword	minimum_position;
    short	min_usesmana;
    int		targets;
    byte*	min_level;
};

inline spell_info* locate_spell(const char* name, int exact) {
    return spell_info::SpellByName(name);
}

inline spell_info* spell_by_number(int no) {
    return spell_info::SpellByNumber(no);
}

inline const char* spell_name(int no) {
    return spell_info::SpellName(no);
}

bool spell_target(char_data* ch,
                  int bits, const char* args,
                  game_data** target);

inline bool CanLearn(char_data* ch, spell_info* spell) {
    return spell ? spell->CanLearn(ch) : false;
}

inline bool CanLearn(char_data* ch, int spellNo) {
    return CanLearn(ch, spell_info::SpellByNumber(spellNo));
}

inline void cast_spell(int spellNo, int level, char_data *ch, const char *arg,
                       int type, game_data* target) {
    if(level > MAX_LEVEL)
        level = MAX_LEVEL;
    spell_info*	spell = spell_info::SpellByNumber(spellNo);
    if(spell)
        spell->cast(level, ch, arg, type, target);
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
                 (iFlags | TAR_SKILL) & ~TAR_SONG, iLevels) {}
}
;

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
                 iMinPos, iFlags & ~(TAR_SKILL | TAR_SONG), iLevels) {}
}
;

#define SPELL_CLASS(name)	name##_class

#define REGISTER_SPELL(name, ma, cl, wa, th, pa, dr, ps, ra, sh, ba)	\
byte SPELL_CLASS(name)::levels[] = { ma, cl, wa, th, pa, dr, ps, ra, sh, ba};\
static SPELL_CLASS(name) name##_register;

#define REGISTER_SKILL(name, num, tar, ma, cl, wa, th, pa, dr, ps, ra, sh, ba) \
static byte name##_levels[] = { ma, cl, wa, th, pa, dr, ps, ra, sh, ba};\
static SkillInfo name##_register(#name, num, tar, name##_levels);


#endif

