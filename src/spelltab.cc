/*
 * Copr. 1993-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:18 $
*  $Revision: 1.60 $
 */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "parse.h"
#include "spelltab.h"
#include "spell_proc.h"
#include "eng_procs.h"
#include "util_mem.h"
#include "cmdtab.h"
#include "utils.h"
#include "utility.h"
#include "util_str.h"
#include "multiclass.h"
#include "fight.h"
#include "db.h"
#include "util_num.h"

static spell_info::spell_list_t *spell_list;
int spell_count;

spell_info::spell_info(const char* iName,
                       int iNumber,
                       int iBeats,
                       int iMana,
                       int iMinPos,
                       int iFlags,
                       byte* iLevels) {
    name = iName;
    skill = iNumber;
    beats = iBeats;
    min_usesmana = iMana;
    minimum_position = iMinPos;
    targets = iFlags;
    min_level = iLevels;

    Register(this);
}

spell_info::~spell_info(void) {
    Unregister(this);
}

void spell_info::MakeList(void) {
    if(!spell_list) {
        spell_list = new spell_list_t;
        spell_list->resize(FIRST_WEAPON_DAMAGE, 0);
    }
}

void spell_info::Register(spell_info* spell) {
    MakeList();

    if(spell->skill < 0 || spell->skill >= (int) spell_list->size()) {
        print_log("Illegal spell #%d: %s", spell->skill, spell->name);
        return;
    }

    spell_info** it = &(*spell_list)[spell->skill];

    if(*it && (*it != spell)) {
        print_log("Duplicate spell #%d: %s != %s",
                  spell->skill, spell->name, (*it)->name);
    }

    (*spell_list)[spell->skill] = spell;

    if(spell->skill >= spell_count)
        spell_count = spell->skill + 1;
}

void spell_info::Unregister(spell_info* spell) {
    if(!spell_list)
        return;

    if(spell->skill < 0 || spell->skill >= (int) spell_list->size()) {
        print_log("Illegal spell #%d: %s", spell->skill, spell->name);
        return;
    }

    spell_info** it = &(*spell_list)[spell->skill];

    if(*it == spell)
        *it = 0;
}

spell_info::iterator	spell_info::begin(void) {
    MakeList();

    return spell_list->begin();
}

spell_info::iterator	spell_info::end(void) {
    MakeList();


    return spell_list->end();
}

spell_info* spell_info::SpellByNumber(int iNumber) {
    if(!spell_list)
        return NULL;
    else if(iNumber >= 0 && iNumber < (int) spell_list->size())
        return (*spell_list)[iNumber];
    else
        return NULL;
}

spell_info* spell_info::SpellByName(const char* name, bool* oAmbig) {
    iterator	it;
    int		len = strlen(name);
    spell_info*	found = NULL;

    if(oAmbig)
        *oAmbig = false;

    for(it = spell_list->begin() ; it != spell_list->end() ; ++it) {
        spell_info*	info = *it;
        if(info) {
            int		match;

            /* check for exact, full match */
            if((match = matchlen(name, info->name)) == len) {
                /* exact match? */
                if(info->name[len] == 0)
                    return info;

                /* partial match */
                if(found) {
                    if(oAmbig)
                        *oAmbig = true;
                } else
                    found = info;
            }
        }
    }

    return found;
}

const char* spell_info::SpellName(int iNumber) {
    spell_info* spell = 0;
    static char buf[64];

    if((spell = SpellByNumber(iNumber)) != 0)
        return spell->name;

    snprintf(buf, sizeof(buf),  "Illegal Spell #%d", iNumber);

    return buf;
}

void spell_info::cast(byte level, char_data *ch, const char *arg,
                      int type, char_data *tar_ch,
                      obj_data *tar_obj) {
    do_spell(level, ch, type, tar_ch, tar_obj);
}

void spell_info::do_spell(byte level, struct char_data* ch, int type,
                          struct char_data *victim, struct obj_data *obj) {
    switch(type) {

    case SPELL_TYPE_SPELL :	/* affect the target */
    case SPELL_TYPE_SCROLL:	/* or */
    case SPELL_TYPE_WAND  :	/* affect caster if no target */
        if (victim || obj)
            ;
        else if(!obj)
            victim = ch;
        break;

    case SPELL_TYPE_POTION:	/* affect the quaffer */
        victim = ch;
        obj = 0;
        break;

    case SPELL_TYPE_STAFF:	/* area affect */
staff:
        if(IS_SET(targets, TAR_AREA))
            spell(level, ch, type, victim, obj);
        else if(IS_SET(targets, TAR_SELF_ONLY))
            spell(level, ch, type, ch, NULL);
        else if(IS_SET(targets, TAR_VIOLENT))
            do_area_attack(level, ch, type);
        else
            do_area_spell(level, ch, type);
        return;

    case SPELL_TYPE_SONG:
        if(!IS_SET(targets, TAR_SONG))
            goto staff;
        if(!IS_SET(targets, TAR_AREA))
            spell(level, ch, type, ch, obj);
        else if(IS_SET(targets, TAR_VIOLENT))
            do_area_attack(level, ch, type);
        else
            do_area_spell(level, ch, type);
        return;

    default:
        print_log("Screw-up in do_spell : spell=%d, type=%d", number, type);
        return;
    }

    if(IS_SET(targets, TAR_VIOLENT) &&
            !IS_SET(targets, TAR_AREA) &&
            (ch != victim) &&
            victim &&
            !StartFight(ch, victim, 1, false))
        return;

    spell(level, ch, type, victim, obj);
}

void spell_info::spell(byte level, char_data *ch,
                       int type, char_data *tar_ch,
                       obj_data *tar_obj) {
    print_log("invalid spell invoked: %s by %s", name, GET_REAL_NAME(ch));
}

int spell_info::logic(char_data *ch, char_data *vict) {
    return 0;
}

void spell_info::pre_call(char_data *ch, char_data *vict) {
    print_log("invalid spell autoed: %s by %s", name, GET_REAL_NAME(ch));
}

bool spell_info::CanLearn(char_data* ch) {
    int i, mask;

    if(IS_GOD(ch))
        return 1;

    // racial skills can only be learned if they already know them...
    if(targets & TAR_RACIAL) {
        if(!ch->skills || !ch->skills[skill].learned)
            return 0;
    }

    for(i = 0, mask = 1 ; i <= MAX_LEVEL_IND ; ++i, mask <<= 1)
        if(HasClass(ch, mask) &&
                min_level[i] &&
                (GET_LEVEL(ch, i) >= min_level[i]))
            return 1;
    return 0;
}

void spell_info::do_area_attack(byte level, char_data* ch, int type) {
    room_data* roomp;

    if(!(roomp = real_roomp(ch->in_room))) {
        print_log("%s used area affect in non-existent room: %ld",
                  GET_NAME(ch), ch->in_room);
    }

    CHAR_IN_CHARLIST(victim, roomp->people)
    if (CanHurt(ch, victim) && !in_group(ch, victim))
        spell(level, ch, type, victim, 0);
    END;
}

void spell_info::do_area_spell(byte level, char_data* ch, int type) {
    room_data* roomp;

    if(!(roomp = real_roomp(ch->in_room))) {
        print_log("%s used area affect in non-existent room: %ld",
                  GET_NAME(ch), ch->in_room);
    }

    CHAR_IN_CHARLIST(victim, roomp->people)
    if(in_group(ch, victim))
        spell(level, ch, type, victim, 0);
    END;
}

