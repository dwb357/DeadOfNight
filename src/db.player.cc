/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/22 02:00:15 $
*  $Revision: 1.140 $
 */


#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "race.h"
#include "constants.h"
#include "handler.h"
#include "spelltab.h"
#include "channels.h"
#include "multiclass.h"
#include "util_num.h"
#include "util_str.h"
#include "utility.h"
#include "spells.h"
#include "hero.h"
#include "track.h"
#include "actor.h"
#include "util_mem.h"
#include "utils.h"
#include "timers.h"
#include "periodic.h"
#include "CAliases.h"
#include "sblock.h"
#include "comm.h"
#include "CGuild.h"

const int PLAYER_VERSION	= 21;

#define TANNED_GEAR_WEAPON      6648

long file_version;
int player_count = 0;

/* forward declarations */
DIR* open_sub_dir(const char* path, char sub);
char *ClassTitles(char_data *ch, char* buf, int max);
obj_data* object_from_data(char_data* ch, obj_data* tmpl);

int putint(uqword number, int bytes, FILE* fp);
int getint(uqword* number, int bytes, FILE* fp);

void SetRacialAttribs ( char_data *ch);

/* object mapping stuff */
typedef map<int,obj_data*,less<int>,collectable>	object_map;

object_map* new_object_map(void);
void kill_object_map(object_map* map);
int map_add_object(object_map* map, obj_data* obj);
void map_add_ident(object_map* map, int index, obj_data* obj);
obj_data* map_map_ident(object_map* map, int index);

#define GOD_FLAGS	(PLR_NOHASSLE|PLR_STEALTH)

/*************************************************************************
*  stuff related to the save/load player system
*********************************************************************** */

/* clear some of the the working variables of a char */
void reset_char(char_data *ch) {
    int i;

    for (i = 1; i < MAX_WEAR; i++) /* Initializing */
        ch->equipment[i] = 0;

    ch->master = 0;
    ch->carrying.clear();

    ch->resist = 0;
    ch->immune = 0;
    ch->susc = 0;

    ch->i_resist = 0;
    ch->i_immune = 0;
    ch->i_susc = 0;

    ch->mult_att = 0;

    if (!GET_RACE(ch))
        GET_RACE(ch) = RACE_HUMAN;
    ch->affected_by = 0;
    ch->i_affected_by = 0;

    SetClassAttribs(ch);

    /* If the amount of intrinsic class affects and the like goes up
       much more, we may want to set them all in a function to make things
       neater. -Rob */

    SetRacialAttribs(ch);    /* This sets intrinsic attributes - Rob */

#if defined(MAX_LEVEL) && (MAX_LEVEL < 127)
    for (i=0;i<=MAX_CLASS;i++) {
        if (GET_LEVEL(ch, i) > MAX_LEVEL) {
            GET_LEVEL(ch,i) = MAX_LEVEL;
        }
    }
#endif

    if (GET_TRUST(ch) > MAX_TRUST)
        ch->trust = 0;

    ch->hatefield = 0;
    ch->fearfield = 0;
    ch->hates.clist.erase(ch->hates.clist.begin(), ch->hates.clist.end());
    ch->fears.clist.erase(ch->fears.clist.begin(), ch->fears.clist.end());

    /* AC adjustment */
    ch->armor = default_ac(ch);

    for(i = 0 ; i < 5 ; ++i)
        ch->apply_saving_throw[i] = 0;

    GET_HITROLL(ch)=0;
    ch->damroll = 0;

    ch->fighting = 0;
    ch->position = POSITION_STANDING;
    ch->default_pos = POSITION_STANDING;
    ch->carry_weight = 0;
    ch->carry_items = 0;

    ch->damnodice=1;
    ch->damsizedice=2;

    ch->binding=0;
    ch->binded_by=0;

    ClearHunt(ch);

    if (GET_HIT(ch) <= 0)
        ch->hit = 1;
    if (GET_MOVE(ch) <= 0)
        ch->move = 1;
    if (GET_MANA(ch) <= 0)
        ch->mana = 1;

    /*  ch->max_mana = 0; */
    ch->max_move = 0;

    if (IS_IMMORTAL(ch)) {
        GET_BANK(ch) = 0;
        GET_GOLD(ch) = 100000;
    }

    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
        ch->timers[i] = 0;

    ch->guild = 0;
    ch->guild_level = 0;
}

int putbyte(byte data, FILE* fp) {
    return fwrite(&data, sizeof(byte), 1, fp) != 1;
}

int getbyte(ubyte* ptr, FILE* fp) {
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int getbyte(byte* ptr, FILE* fp) {
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int putbytearray(byte* ptr, size_t len, FILE* fp) {
    return fwrite(ptr, sizeof(byte), len, fp) != len;
}

int getbytearray(byte* ptr, size_t len, FILE* fp) {
    return fread(ptr, sizeof(byte), len, fp) != len;
}

int putword(word data, FILE* fp) {
    return putint(data, sizeof(word), fp);
}

int getword(word* ptr, FILE* fp) {
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(word), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int getword(uword* ptr, FILE* fp) {
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(word), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int putwordarray(word* array, int len, FILE* fp) {
    int error;

    while(len-- > 0) {
        if((error = putint(*array, sizeof(word), fp)) != 0)
            return error;
    }
    return 0;
}

int getwordarray(word* array, int len, FILE* fp) {
    int		error;

    while(len-- > 0) {
        uqword	temp;

        if((error = getint(&temp, sizeof(word), fp)) != 0)
            return error;
        *array++ = temp;
    }
    return 0;
}

int putdword(dword data, FILE* fp) {
    return putint(data, sizeof(dword), fp);
}

int getdword(dword* ptr, FILE* fp) {
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(dword), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int getdword(udword* ptr, FILE* fp) {
    return getdword((dword*) ptr, fp);
}

#ifdef TIME_T_ISNT_DWORD
int getdword(time_t* ptr, FILE* fp) {
    return getdword((dword*) ptr, fp);
}
#endif

int putqword(qword data, FILE* fp) {
    return putint(data, sizeof(qword), fp);
}

int getqword(qword* ptr, FILE* fp) {
    return getint((uqword*) ptr, sizeof(qword), fp);
}

int getqword(uqword* ptr, FILE* fp) {
    return getqword((qword*) ptr, fp);
}

int putint(uqword word, int bytes, FILE* fp) {
    int error = 0;

    while(bytes-- > 0) {
        if((error = putbyte(word >> (bytes * 8), fp)) != 0)
            return error;
    }

    return 0;
}

int getint(uqword* word, int bytes, FILE* fp) {
    int error = 0;

    *word = 0;

    while(bytes-- > 0) {
        unsigned char byte;

        if((error = getbyte(&byte, fp)) != 0)
            return error;
        *word |= (uqword) byte << (8 * bytes);
    }

    return 0;
}

int putsstring(const sstring_t& string, FILE* fp) 
{
    size_t len;

    if(!string)
        return putbyte(0, fp);

    len = string.length();

    if(len > 254)
        return (putbyte(255, fp) ||
                putword(len, fp) ||
                fwrite(string.c_str(), sizeof(char), len, fp) != len);
    else
        return (putbyte(len, fp) ||
                (fwrite(string.c_str(), sizeof(char), len, fp) != len));
}

int getstring(char** string, FILE* fp) {
    uword               len;
    ubyte               data;

    if(getbyte(&data, fp))
        return 1;

    if(file_version > 5 && data == 255) {
        if(getword(&len, fp))
            return 1;
    } else
        len = data;

    if(len == 0) {
        *string = 0;
        return 0;
    }

    CREATE(*string, char, len + 1);

    (*string)[len] = 0;

    return fread(*string, sizeof(char), len, fp) != len;
}

int getsstring(sstring_t& string, FILE* fp) 
{
    word len;
    unsigned char data;

    if(getbyte(&data, fp))
        return 1;

    if (data == 0) {
        string = "";
        return 0;
    }

    if(file_version > 5 && data == 255) {
        if(getword(&len, fp))
            return 2;
    } else
        len = data;

    char	buf[len+1];
    buf[len]=0;

    if(fread(buf, 1, len, fp) != (unsigned) len)
        return 3;

    string = buf;

    return 0;
}


int putstring(const char* string, FILE* fp) {
    size_t	len;

    if(!string)
        return putbyte(0, fp);

    len = strlen(string);


    if(len > 254)
        return (putbyte(255, fp) ||
                putword(len, fp) ||
                fwrite(string, sizeof(char), len, fp) != len);
    else
        return (putbyte(len, fp) ||
                (fwrite(string, sizeof(char), len, fp) != len));
}

int putabilities(char_ability_data* abil, FILE* fp) {
    return (putbyte(abil->str, fp) ||
            putbyte(abil->intel, fp) ||
            putbyte(abil->wis, fp) ||
            putbyte(abil->dex, fp) ||
            putbyte(abil->con, fp));
}

int getabilities(char_ability_data* abil, FILE* fp) {
    int ret;

    ret = (getbyte(&abil->str, fp) ||
           getbyte(&abil->intel, fp) ||
           getbyte(&abil->wis, fp) ||
           getbyte(&abil->dex, fp) ||
           getbyte(&abil->con, fp));

    return ret;
}

int putskills(vector<char_skill_data>& p, FILE* fp) {
    word	i, cnt = 0;

    if(!p.empty())
        for(i = 0 ; i < MAX_SKILLS ; ++i)
            if(p[i].learned || p[i].recognize)
                cnt = i + 1;

    if(putword(cnt, fp))
        return 1;

    for(i = 0 ; i < cnt ; ++i) {
        word	data = (p[i].learned << 1) | p[i].recognize;
        if(putword(data, fp))
            return 1;
    }

    return 0;
}

int getskills(char_data* ch, FILE* fp) {
    int			i;
    word		size;

    if(getword(&size, fp))
        return 1;

    for(i = 0 ; i < size ; ++i) {
        word tmp;
        if(getword(&tmp, fp))
            return 1;
	SET_SKILL(ch, i, tmp >> 1, tmp & 1);
    }

    while(i++ < MAX_SKILLS)
	SET_SKILL(ch, i, 0, false);

    if(spell_count > 0 && !IS_GOD(ch)) {
        for(i = 0; i < MAX_SKILLS ; ++i) {
            spell_info*	info;

            if((info = spell_by_number(i)) != 0) {
                int max = SkillCap(ch, i);

                if(GET_SKILL(ch, i) > max) {
                    print_see_log(ch, "%s illegal value: %s (%d>%d)",
                                  GET_IDENT(ch).c_str(),
				  info->name, GET_SKILL(ch, i), max);
		    SET_SKILL(ch, i, max);
                }
            } else if(GET_SKILL(ch, i)) {
                print_see_log(ch, "%s knows non-existent skill: %d, %d",
                              GET_IDENT(ch).c_str(), i, GET_SKILL(ch, i));
		SET_SKILL(ch, i, 0);
            }
        }
    }

    return 0;
}

int putaffects(list<affected_type*>& aff, FILE* fp) {
#if 0
    for(; aff ; aff = aff->next()) {
        if(aff->mana_cost())		/* don't save mana costing spells */
            continue;

        if(putbyte(1, fp) ||
                putword(aff->type(), fp) ||
                putword(aff->duration(), fp) ||
                putbyte(aff->count(), fp))
            return 1;

        for(int i = 0 ; i < aff->count() ; ++i) {
            if(putdword(aff->modifier(i), fp) ||
                    putbyte(aff->location(i), fp) ||
                    putdword(aff->bitvector(i), fp))
                return 1;
        }
    }
#endif
    return putbyte(0, fp);
}

int getaffects(char_data* ch, FILE* fp) {
    affected_type::raw_affect	*affs = 0, *aff;
    ubyte valid;
    word type;
    word duration;
    byte count = 1;
    int i;

    while(1) {
        if(getbyte(&valid, fp))
            return 1;

        if(!valid)
            return 0;

        if(getword(&type, fp) ||
                getword(&duration, fp))
            return 1;

        if(file_version < 9)
            count = 1;
        else if(getbyte(&count, fp))
            return 1;

        affs = new affected_type::raw_affect[count];

        for(i = 0, aff = affs ; i < count ; ++i, ++aff)
            if(getdword(&aff->m_modifier, fp) ||
                    getbyte(&aff->m_location, fp) ||
                    getdword(&aff->m_bitvector, fp)) {
                delete[] affs;
                return 1;
            }

#if 0
        new affected_type(ch, NULL, SPELL_TYPE_SPELL,
                          type, duration, 0,
                          count, affs);
#endif

        delete[] affs;
    }
}

int putobject(obj_data* obj, int pos, int own, object_map* map, FILE* fp);

int putobject(GDLIST& list, int own, object_map* map, FILE* fp) {

    OBJ_IN_GDLIST(obj, list)
    if(putobject(obj, -1, own, map, fp))
        return 1;
    END;

    return 0;
}

int putobject(obj_data* obj, int pos, int own,
              object_map* map, FILE* fp) {
    int i;
    int me;

    if(obj->cost_per_day >= 0) {
        me = map_add_object(map, obj);

        if(putdword(virt_object(obj->item_number), fp) ||
                putbyte(obj->type_flag, fp) ||
                putdword(obj->wear_flags, fp) ||
                putdword(obj->value[0], fp) ||
                putdword(obj->value[1], fp) ||
                putdword(obj->value[2], fp) ||
                putdword(obj->value[3], fp) ||
                putdword(obj->extra_flags, fp) ||
                putdword(obj->rest_flags, fp) ||
                putbyte(obj->level, fp) ||
                putdword(obj->weight, fp) ||
                putdword(obj->timer, fp) ||
                putdword(obj->cost_per_day, fp) ||
                putsstring(obj->name, fp) ||
                putsstring(obj->short_description, fp) ||
                putsstring(obj->description, fp) ||
                putsstring(obj->action_description, fp) ||
                putword(pos, fp) ||
                putword(own, fp) ||
                putword(me, fp) ||
                putsstring(obj->loader, fp))
            return 1;

        for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i) {
            if(putword(obj->affected[i].location, fp) ||
                    putdword(obj->affected[i].modifier, fp))
                return 1;
        }

        // save the extra descriptions
        if(putword(obj->ex_descriptions.size(), fp))
            return 1;

        vector<extra_descr_data>::iterator	it;
        for(it = obj->ex_descriptions.begin() ;
                it != obj->ex_descriptions.end() ;
                ++it)
            if(putsstring((*it).keyword, fp) ||
                    putsstring((*it).description, fp))
                return 1;

        if(putobject(obj->contains, me, map, fp))
            return 1;
    }

    return 0;
}

extern void split_object_flags(obj_data* obj);

int getobject(obj_data** objP, obj_data* cont,
              object_map* map, char_data* ch, FILE* fp) {
    int i;
    obj_data* obj;
    short pos, own, me;
    dword weight;
    obj_data tmpl(true);

    if(file_version < 3) {
        word	temp;
        if(getword(&temp, fp))
            return 2;
        tmpl.item_number = temp;
    } else if(getdword(&tmpl.item_number, fp))
        return 3;

    if(getbyte(&tmpl.type_flag, fp) ||
            getdword(&tmpl.wear_flags, fp) ||
            getdword(&tmpl.value[0], fp) ||
            getdword(&tmpl.value[1], fp) ||
            getdword(&tmpl.value[2], fp) ||
            getdword(&tmpl.value[3], fp) ||
            getdword(&tmpl.extra_flags, fp) ||
            (file_version >= 2 && getdword(&tmpl.rest_flags, fp)) ||
            (file_version >= 5 && getbyte(&tmpl.level, fp)) ||
            getdword(&weight, fp) ||
            getdword(&tmpl.timer, fp) ||
            getdword(&tmpl.cost_per_day, fp) ||
            getsstring(tmpl.name, fp) ||
            getsstring(tmpl.short_description, fp) ||
            getsstring(tmpl.description, fp) ||
            getsstring(tmpl.action_description, fp) ||
            getword(&pos, fp) ||
            getword(&own, fp) ||
            getword(&me, fp) ||
            (file_version >= 7 && getsstring(tmpl.loader, fp)))
        return 1;

    if(file_version >= 21)
	tmpl.weight = weight;

    if(file_version < 2)
        split_object_flags(&tmpl);

    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i) {
        if(getword(&tmpl.affected[i].location, fp) ||
                getdword(&tmpl.affected[i].modifier, fp))
            return 1;
    }

    if(file_version >= 20) {
        word	count;

        if(getword(&count, fp))
            return 1;

        while(count-- > 0) {
            extra_descr_data	tmp;
            if(getsstring(tmp.keyword, fp) ||
                    getsstring(tmp.description, fp))
                return 1;

            tmpl.ex_descriptions.push_back(tmp);
        }
    }

    if(tmpl.name.length() == 0)
        tmpl.name = "Miscellaneous trash";
    if(tmpl.short_description.length() == 0)
        tmpl.short_description = "Some trash that should be pitched";
    if(tmpl.description.length() == 0)
        tmpl.description =
            "If a god sees this, confiscate it immediately\n";
    if(tmpl.loader.length() == 0)
        tmpl.loader = "pre-dawn";

    obj = object_from_data(ch, &tmpl);

    obj->eq_pos = -1;

    map_add_ident(map, me, obj);
    if(pos != -1)
        raw_equip(ch, obj, pos);
    else if(own && (cont = map_map_ident(map, own)))
        obj_to_obj(obj, cont);
    else
        obj_to_char(obj, ch);

    *objP = obj;

    return 0;
}

int putobjects(char_data* ch, FILE* fp) {
    int i;
    object_map*	map;
    dword start, end;

    start = ftell(fp);

    putword(0, fp);

    map = new_object_map();

    for(i = 1 ; i < MAX_WEAR ; ++i) {
        obj_data* item;
        if((item=FindObject(ch->equipment[i])))
            if(putobject(item, i, 0, map, fp)) {
                kill_object_map(map);
                return 1;
            }
    }

    if(!ch->carrying.empty())
        if(putobject(ch->carrying, 0, map, fp)) {
            kill_object_map(map);
            return 1;
        }

    end = ftell(fp);
    fseek(fp, start, 0);

    putword(map->size(), fp);

    fseek(fp, end, 0);

    kill_object_map(map);

    return 0;
}

int getobjects(char_data* ch, FILE* fp) {
    object_map*	map;
    short	count;
    short	i;
    obj_data* obj;
    dword	rm = ch->in_room;

    ch->in_room = 0;

    if(getword(&count, fp))
        return 1;

    map = new_object_map();

    for(i = 0 ; i < count ; ++i) {
        if(getobject(&obj, 0, map, ch, fp))
            return 1;
    }

    kill_object_map(map);

    ch->in_room = rm;

    return 0;
}

int putaliases(char_data* ch, FILE* fp) {
    if(!ch->aliases.empty())
        return ch->aliases.Write(fp);
    else
        return putbyte(0, fp);
}

int getaliases(char_data* ch, FILE* fp) {
    if(!ch->aliases.empty()) {
        ch->aliases.erase();
    }
    return ch->aliases.Read(fp);
}

/* new single file code */
int write_player(char_data* ch, FILE* fp) {
    int	now, status;
    dword directory_off = 0, player_off = 0, objects_off, aliases_off;

    now = time(0);
    ch->played += (now - ch->logon);
    ch->logon = now;

    /* remove all spell affects */
    /* subtract effect of the spell or the effect will be doubled */
    enable_affects(ch, false);

    // minor diagnostics
    if(ch->armor != default_ac(ch))
    {
	print_log("%s: ac not reset to default %d != %d",
		  GET_NAME(ch).c_str(), ch->armor, default_ac(ch));
    }

    status = 0;

    if(putdword(PLAYER_MAGIC, fp) ||
            putdword(PLAYER_VERSION, fp)) {
        status = 8;
        goto wrapup;
    }

    directory_off = ftell(fp);
    if(putdword(0, fp) ||		/* offset of player */
            putdword(0, fp) ||		/* offset of objects */
            putdword(0, fp))			/* offset of aliases */
    {
        status = 9;
        goto wrapup;
    }

    player_off = ftell(fp);
    if(putdword(ch->rent_cost, fp) || /* place holder for rent per day */
            putsstring(ch->name, fp) ||
            putsstring(ch->short_descr, fp) ||
            putsstring(ch->description, fp) ||
            putsstring(ch->title, fp) ||
            putbytearray(ch->talks, MAX_TONGUE, fp) ||
            putsstring(ch->password, fp) ||
            putdword(ch->birth, fp) ||
            putdword(ch->played, fp) ||
            putdword(ch->logon, fp) ||
            putdword(GET_HOME(ch), fp) ||
            putdword(ch->in_room, fp) ||
            putword(ch->weight, fp) ||
            putword(ch->height, fp) ||
            putbyte(GET_SEX(ch), fp) ||
            putword(ch->clss, fp) ||
            putbytearray(ch->level, MAX_CLASS, fp) ||
            putbytearray(ch->high_level, MAX_CLASS, fp) ||
            putbyte(ch->trust, fp) ||
            putword(GET_RACE(ch), fp) ||
            putabilities(&ch->abilities, fp) ||
            putword(ch->mana, fp) ||
            putword(ch->max_mana, fp) ||
            putword(ch->hit, fp) ||
            putword(ch->max_hit, fp) ||
            putword(ch->flee, fp) ||
            putword(ch->move, fp) ||
            putword(ch->max_move, fp) ||
            putword(ch->armor, fp) ||
            putdword(ch->gold, fp) ||
            putdword(ch->bankgold, fp) ||
            putdword(ch->exp, fp) ||
            putbyte(ch->hitroll, fp) ||
            putbyte(ch->damroll, fp) ||
            putword(ch->alignment, fp) ||
            putbyte(ch->spells_to_learn, fp) ||
            putqword(ch->god_cmds, fp) ||
            putdword(ch->flags, fp) ||
            putbyte(ch->invis_level, fp) ||
            putskills(ch->skills, fp) ||
            putwordarray(ch->apply_saving_throw, 5, fp) ||
            putbytearray(ch->conditions, 3, fp) ||
            putaffects(ch->affected, fp) ||
            putword(ch->delete_flag, fp) ||
            putsstring(ch->prompt, fp) ||
            putdword(ch->channels, fp) ||
            putsstring(ch->hostname, fp) ||
            putbyte(ch->res_info.valid, fp) ||
            (ch->res_info.valid &&
             (putbyte(ch->res_info.clss, fp) ||
              putbyte(ch->res_info.level, fp) ||
              putdword(ch->res_info.exp, fp))) ||
            putdword(ch->motd, fp) ||
            putdword(ch->imotd, fp) ||
            putword(ch->c_alignment, fp) ||
            putword(ch->prompt_delay, fp) ||
            putword(ch->guild, fp) ||
            putword(ch->guild_level, fp)
      )
        status = 10;

wrapup:
    /* restore the affects */
    enable_affects(ch, true);

    if(status)
        return status;

    objects_off = ftell(fp);
    if(putobjects(ch, fp))
        return 11;

    aliases_off = ftell(fp);
    if(putaliases(ch, fp))
        return 12;

    fflush(fp);

    if(ferror(fp) || fseek(fp, directory_off, 0) ||
            putdword(player_off, fp) ||
            putdword(objects_off, fp) ||
            putdword(aliases_off, fp))
        return 13;

    if(ferror(fp))
        status = 14;

    return status;
}

int read_player(char_data* ch, FILE* fp, int flags) {
    int	status;
    dword	player_off, objects_off, aliases_off;
    dword	magic;
    byte  tmp;

    status = 0;

    if(getdword(&magic, fp) ||
            getdword(&file_version, fp) ||
            getdword(&player_off, fp) ||
            getdword(&objects_off, fp) ||
            getdword(&aliases_off, fp))
        return 8;

    if((magic != PLAYER_MAGIC) || (file_version > PLAYER_VERSION))
        return 15;

    ch->file_version = file_version;

    if(flags & READ_PLAYER) {
        reset_char(ch);

        if(fseek(fp, player_off, 0))
            return 9;

        ch->in_room = 0;

        if(getdword(&ch->rent_cost, fp) || /* important to leave this first */
                getsstring(ch->name, fp) ||
                getsstring(ch->short_descr, fp) ||
                getsstring(ch->description, fp) ||
                getsstring(ch->title, fp) ||
                getbytearray(ch->talks, MAX_TONGUE, fp) ||
                getsstring(ch->password, fp) ||
                getdword(&ch->birth, fp) ||
                getdword(&ch->played, fp) ||
                getdword(&ch->logon, fp) ||
                getdword(&GET_HOME(ch), fp) ||
                getdword(&ch->in_room, fp) ||
                getword(&ch->weight, fp) ||
                getword(&ch->height, fp) ||
                getbyte(&GET_SEX(ch), fp) ||
                getword(&ch->clss, fp) ||
                getbytearray(ch->level, MAX_CLASS, fp) ||
                getbytearray(ch->high_level, MAX_CLASS, fp) ||
                (file_version <= 14 && getbyte(&ch->max_level, fp)) ||
                (file_version < 4 && getbyte(&tmp, fp)) ||
                (file_version > 3 && getbyte(&ch->trust, fp)) ||
                getword(&GET_RACE(ch), fp) ||
                getabilities(&ch->abilities, fp) ||
                getword(&ch->mana, fp) ||
                getword(&ch->max_mana, fp) ||
                getword(&ch->hit, fp) ||
                getword(&ch->max_hit, fp) ||
                (file_version > 0 && getword(&ch->flee, fp)) ||
                getword(&ch->move, fp) ||
                getword(&ch->max_move, fp) ||
                getword(&ch->armor, fp) ||
                getdword(&ch->gold, fp) ||
                getdword(&ch->bankgold, fp) ||
                getdword(&ch->exp, fp) ||
                getbyte(&ch->hitroll, fp) ||
                getbyte(&ch->damroll, fp) ||
                getword(&ch->alignment, fp) ||
                getbyte(&ch->spells_to_learn, fp) ||
                (file_version > 3 && getqword(&ch->god_cmds, fp)) ||
                getdword(&ch->flags, fp) ||
                getbyte(&ch->invis_level, fp) ||
                getskills(ch, fp) ||
                getwordarray(ch->apply_saving_throw, 5, fp) ||
                getbytearray(ch->conditions, 3, fp) ||
                getaffects(ch, fp) ||
                getword(&ch->delete_flag, fp) ||
                getsstring(ch->prompt, fp) ||
                getdword(&ch->channels, fp) ||
                getsstring(ch->hostname, fp) ||
                getbyte(&ch->res_info.valid, fp) ||
                (ch->res_info.valid &&
                 (getbyte(&ch->res_info.clss, fp) ||
                  getbyte(&ch->res_info.level, fp) ||
                  getdword(&ch->res_info.exp, fp))) ||
                getdword(&ch->motd, fp) ||
                (file_version > 15 && getdword(&ch->imotd, fp)) ||
                getword(&ch->c_alignment, fp) ||
                getword(&ch->prompt_delay, fp) ||
                (file_version > 7 &&
                 (getword(&ch->guild, fp) ||
                  getword(&ch->guild_level, fp)))
          )
            return 10;

        if(ch->guild) {
            // fix up old clan numbers to jive with new ones
            if(file_version < 18) {
                switch(ch->guild) {
                case 1:			// immortals doesn't change
                    break;

                case 12:		// builders becomes clan 2
                    ch->guild = 2;
                    break;

                default:		// everybody else just clear the clan
                    ch->guild = 0;	// and level
                    ch->guild_level = 0;
                    break;
                }
            } else if(file_version < 19) {
                switch(ch->guild) {
                case 1:
                    ch->guild = 0;
                    ch->guild_level = 0;
                    break;

                case 2:
                    SET_BIT(ch->flags, PLR_BUILDER);
                    ch->guild = 0;
                    ch->guild_level = 0;
                    break;
                }
            } else if((ch->guild>=0)&&(NULL == CGuild::FindGuild(ch->guild))) {
                print_log("%s: invalid guild: #%d", GET_REAL_NAME(ch).c_str(), ch->guild);

                // make sure guild field is valid, clear it if not
                ch->guild = 0;
                ch->guild_level = 0;
            }
        }

        if(!IS_GOD(ch))
            ch->flags &= ~GOD_FLAGS;

	// ignore saved affects and immunities, should be zero, but
	// older file versions might be bugged
	ch->affected_by = 0;
	ch->immune = 0;
	ch->resist = 0;
	ch->susc = 0;

        SET_MAX_LEVEL(ch);
        SET_MOB_LEVEL(ch);
        SetRacialAttribs(ch);
        SetClassAttribs(ch);

        // limit flee to 1/3rd of hps
        if(ch->flee > GET_MAX_HIT(ch) / 3)
            ch->flee = GET_MAX_HIT(ch) / 3;

        {
            int armor = default_ac(ch);

            if(ch->armor != armor) 
	    {
                print_see_log(ch, "%s has invalid ac %d should be %d (fixed)",
                              GET_IDENT(ch).c_str(), ch->armor, armor);
                ch->armor = armor;
            }
        }
    }

    if(flags & READ_ALIASES) {
        if(fseek(fp, aliases_off, 0))
            return 13;

        if(getaliases(ch, fp))
            return 14;
    }

    if(flags & READ_OBJECTS) {
        if(fseek(fp, objects_off, 0))
            return 11;

        if(!(flags & READ_DO_COUNT))
            count_objects = FALSE;

        if(getobjects(ch, fp))
            return 12;

        count_objects = TRUE;
    }

    // fix up old multi's hit points
    {
        int cnt;
        if(file_version < 17 && (cnt = HowManyClasses(ch)) > 1) {
            cnt = (GetTotLevel(ch) + cnt) / cnt;
            print_log("%s: +%d hps", GET_NAME(ch).c_str(), cnt);
            ch->max_hit += cnt;
        }
    }

    SET_MAX_LEVEL(ch);
    SET_MOB_LEVEL(ch);

    if(ferror(fp))
        status = 15;

    update_speed(ch);

    return status;
}

PlayerDir* OpenPlayers(const char* dirName) {
    PlayerDir*	pd;

    if(access(dirName, X_OK)) {
        perror(dirName);
        return NULL;
    }

    pd = new PlayerDir;
    pd->dirfd = 0;
    pd->subdir = 'a' - 1;
    pd->dirName = dirName;

    return pd;
}

void ClosePlayers(PlayerDir* pd) {
    if(pd->dirfd)
        closedir(pd->dirfd);
    delete pd;
}

char_data* ReadPlayer(PlayerDir* pd, int flags) {
    char_data* 	ch = 0;
#ifndef HAVE_DIRENT_H
    direct*	dir;
#else
    dirent*	dir;
#endif
    FILE*		fp;
    char		buf[256];
    int			status;
    char*		p;

    do {
        while(!pd->dirfd && (pd->subdir < 'z'))
            pd->dirfd = open_sub_dir(pd->dirName, ++pd->subdir);

        if(!pd->dirfd)
            return NULL;

        if(!(dir = readdir(pd->dirfd))) {
            closedir(pd->dirfd);
            pd->dirfd = 0;
            continue;
        }

        if(!strcmp(dir->d_name, ".") || !strcmp(dir->d_name, ".."))
            continue;

        if((p = strrchr(dir->d_name, '.')) && !strcmp(p, ".bak"))
            continue;

        snprintf(buf, sizeof(buf), "%s/%c/%s", (const char*) pd->dirName, pd->subdir, dir->d_name);

        if(!(fp = fopen(buf, "r"))) {
            perror(buf);
            continue;
        }

        setvbuf(fp, 0, _IOFBF, 8196);

        ch = new char_data;
        SpaceForSkills(ch);

        status = read_player(ch, fp, flags);
        char_to_world(ch);
        fclose(fp);

        if((status == 8) || (status == 15)) {
            print_log("%s: is not a player file", buf);
            extract_char(ch);
            fclose(fp);
            continue;
        } else if(status) {
            print_log("%s: error %d parsing player file", buf, status);
            extract_char(ch);
            continue;
        } else if(str_cmp(GET_IDENT(ch), dir->d_name)) {
            print_log("%s: file contains wrong player (%s)", buf,
                      GET_IDENT(ch).c_str());
            extract_char(ch);
            continue;
        }

        return ch;
    } while (1);
}


DIR* open_sub_dir(const char* path, char sub) {
    char		buf[256];
    DIR*		dd;

    snprintf(buf, sizeof(buf), "%s/%c", path, sub);
    if(!(dd = opendir(buf)))
        perror(buf);
    return dd;
}

void SpaceForSkills(char_data *ch) {
    /*
      create space for the skills for some mobile or character.
      */

    if(spell_count < MAX_SKILLS)
        ch->skills.resize(MAX_SKILLS);
    else
        ch->skills.resize(spell_count + 1);
}

void set_title(char_data *ch) {
    char buf[256], buf2[256];

    snprintf(buf, sizeof(buf),
             "the %s %s", GET_RACE_NAME(ch), ClassTitles(ch, buf2, sizeof(buf2)));

    ch->title = buf;
}

char *ClassTitles(char_data *ch, char* buf, int max) {
    int i;
    char* ptr;

    buf[0] = 0;

    for(i = 0, ptr = buf ; i <= MAX_LEVEL_IND ; i++) {
        if (GET_LEVEL(ch, i)) {
            if(buf[0])
                snprintf(ptr, max, "/%s", (const char*) pc_class_types[i]);
            else
                strncpy(ptr, pc_class_types[i], max);
            while(*ptr++)
                max--;
        }
    }

    return(buf);
}

object_map* new_object_map(void) {
    return new object_map;
}

void kill_object_map(object_map* map) {
    delete map;
}

int map_add_object(object_map* map, obj_data* obj) {
    int		index = map->size()+1;

    (*map)[index] = obj;

    return index;
}

void map_add_ident(object_map* map, int index, obj_data* obj) {
    (*map)[index] = obj;
}

obj_data* map_map_ident(object_map* map, int index) {
    object_map::iterator	it = map->find(index);

    if(it != map->end())
        return (*it).second;
    else
        return NULL;
}

obj_data* object_from_data(char_data* ch, obj_data* tmpl) {
    obj_data* obj = 0;

    if(IS_SET(tmpl->extra_flags, ITEM_PLAYER_MADE)) {
        obj = new obj_data(tmpl);
        obj->item_number = -1;
        obj_to_world(obj);
        return obj;
    }

    if((tmpl->item_number < 0) ||
            !(obj = make_object(tmpl->item_number, VIRTUAL))) {
        obj = new obj_data(tmpl);
        obj->item_number = -1;
        obj_to_world(obj);
        print_see_log(ch, "%s: Made %s from whole cloth!",
                      GET_IDENT(ch).c_str(), OBJ_NAME(obj).c_str());
        return obj;
    }

    obj->name = tmpl->name;
    obj->description = tmpl->description;
    obj->short_description = tmpl->short_description;
    obj->action_description = tmpl->action_description;
    obj->loader = tmpl->loader;

    // extra descriptions
    obj->ex_descriptions = tmpl->ex_descriptions;

    /* if the old one and the new one aren't the same type, punt it all */
    if(tmpl->type_flag != obj->type_flag) {
        print_see_log(ch, "%s: Object changed type?  %s",
                      GET_IDENT(ch).c_str(), OBJ_NAME(obj).c_str());
        return obj;
    }

    if(tmpl->level)
        obj->level = tmpl->level;

    /* copy the NODROP and GLOW flag from the template to save state of
       curse/remove curse, create light/dark */
    obj->extra_flags &= ~(ITEM_NODROP | ITEM_GLOW);
    obj->extra_flags |= tmpl->extra_flags & (ITEM_NODROP | ITEM_GLOW);

    // assume correct weight for reasonably new file versions
    if(file_version >= 21)
	obj->weight = tmpl->weight;

    // it's also correct if it's not a container or drink container
    else if(obj->type_flag != ITEM_CONTAINER &&
	    obj->type_flag != ITEM_DRINKCON)
	obj->weight = tmpl->weight;

    switch(obj->type_flag) {
    case ITEM_WEAPON:
        obj->value[0] = tmpl->value[0];

        if(ObjVnum(obj) == OBJ_TANNED_WHIP)
            SET_BIT(obj->extra_flags, ITEM_PLAYER_MADE);

        if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE)) {
            /* maintain damage and type */
            obj->value[1] = tmpl->value[1];
            obj->value[2] = tmpl->value[2];
            obj->value[3] = tmpl->value[3];

            /* maintain damage bonus */
            if(tmpl->affected[0].location == APPLY_HITNDAM &&
                    obj->affected[0].location == APPLY_HITNDAM)
                obj->affected[0].modifier = tmpl->affected[0].modifier;

        } else {
            // maintain weapon damage - Smith
            obj->value[2] = min(obj->value[2],tmpl->value[2]);
        }
        /* if the weapon has been enchanted, find the last
           HND apply and copy it over */
        if(!IS_SET(obj->extra_flags, ITEM_MAGIC) &&
                IS_SET(tmpl->extra_flags, ITEM_MAGIC)) {
            int i, aff = 0;
            for(i = MAX_OBJ_AFFECT - 1 ; i >= 0 ; --i)
                if((tmpl->affected[i].location == APPLY_HITNDAM) &&
                        ((aff = getFreeAffSlot(obj)) >= 0)) {
                    obj->affected[aff] = tmpl->affected[i];
                    /* also copy over the magic, and any gained
                       alignment flags */
                    obj->extra_flags |= tmpl->extra_flags & ITEM_MAGIC;
                    obj->rest_flags |=
                        tmpl->rest_flags & (REST_ANTI_GOOD | REST_ANTI_EVIL);
                    break;
                }
        }

        break;

    case ITEM_ARMOR:
        /* maintain armor damage on BOTH fields (to support regular repair man) */
        if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE)) {
            obj->value[0] = tmpl->value[0];
            obj->value[1] = tmpl->value[1];
        } else {
            obj->value[0] = min(obj->value[1], tmpl->value[0]);
            obj->value[1] = min(obj->value[1], tmpl->value[1]);
        }
        break;

    case ITEM_STAFF:
    case ITEM_WAND:
        /* wand and staff charges */
        obj->value[2] = min(obj->value[2],
                            tmpl->value[2]);
        break;

    case ITEM_LIGHT:
        /* remaining light duration */
        obj->value[2] = tmpl->value[2];
        break;

    case ITEM_MISSILE:
    case ITEM_FIREWEAPON:
        if (ObjVnum(obj) == OBJ_BOW ||
                ObjVnum(obj) == OBJ_ARROW) {
            obj->value[0] = tmpl->value[0];
            obj->value[1] = tmpl->value[1];
            obj->value[2] = tmpl->value[2];
            obj->value[3] = tmpl->value[3];
            obj->cost = tmpl->cost;
            obj->cost_per_day = tmpl->cost_per_day;
        }
        break;

    case ITEM_DRINKCON:
    case ITEM_FOOD:
        /* contents and quantity */
        obj->value[0] = tmpl->value[0];
        obj->value[1] = tmpl->value[1];
        obj->value[2] = tmpl->value[2];
        obj->value[3] = tmpl->value[3];
        break;

    case ITEM_CONTAINER:
        /* save locked state */
        obj->value[1] = tmpl->value[1];
        break;

    case ITEM_MONEY:
        // make sure it has the correct weight, really shouldn't have
        // to bother with this because there shouldn't be any way for
        // a player to be carrying an ITEM_MONEY, but...
        obj->weight = (obj->value[0] + 99) / 100;
        break;

    case ITEM_INSTRUMENT:
        // restore damage status of instrument
        obj->value[1] = min(tmpl->value[1], obj->value[2]);
        break;
    }

    return obj;
}

int RacialAttackType ( char_data *ch) {
    int n;

    n = number(1, 100);
    switch(GET_RACE(ch)) {
    case RACE_RODENT:
    case RACE_HERBIVORE:
    case RACE_CARNIVORE:
    case RACE_OMNIVORE:
    case RACE_REPTILE:
        if (n <= 50)
            return(TYPE_CLAW);
        else
            return(TYPE_BITE);
        break;
    case RACE_DRAGON:
    case RACE_TROLL:
        if(n <= 66)
            return(TYPE_CLAW);
        else
            return(TYPE_BITE);
        break;
    case RACE_INSECT:
        if(n <= 50)
            return(TYPE_BITE);
        else
            return(TYPE_STING);
        break;
    case RACE_AVIAN:
    case RACE_TROGLODYTE:
    case RACE_UNDERWORLD:
    case RACE_SKEXIE:
        return(TYPE_CLAW);
        break;
    case RACE_HALFOGRE:
    case RACE_GIANT:
    case RACE_OGRE:
    case RACE_GOLEM:
    case RACE_CYCLOPS:
        if(n <= 25)
            return(TYPE_SMASH);
        else if(n <= 50)
            return(TYPE_BLUDGEON);
        else if(n <= 75)
            return(TYPE_CRUSH);
        else
            return(TYPE_HIT);
        break;
    case RACE_MINOTAUR:
        if(n <= 66)
            return(TYPE_BLUDGEON);
        else
            return(TYPE_BITE);
        break;
    case RACE_MINDFLAYER:
        if(n <= 60)
            return(TYPE_WHIP);
        else if(n <= 80)
            return(TYPE_BITE);
        else
            return(TYPE_HIT);
        break;
    case RACE_MARINE:
        return(TYPE_BITE);
        break;
    case RACE_TREANT:
        if(n <= 50)
            return(TYPE_SMITE);
        else
            return(TYPE_CRUSH);
        break;
    default:
        return(TYPE_HIT);
        break;
    }
}

void SetClassAttribs(char_data* ch) {
    if (HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) > 20)
        if (!IS_AFFECTED(ch, AFF_SENSE_AURA))
	{
            SET_BIT(ch->affected_by, AFF_SENSE_AURA);
            SET_BIT(ch->i_affected_by, AFF_SENSE_AURA);
	}

    if (HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) < 25)
    {
        SET_BIT(ch->resist, IMM_FEAR);
        SET_BIT(ch->i_resist, IMM_FEAR);
    }
    else if(HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) >= 25)
    {
        SET_BIT(ch->immune, IMM_FEAR);
        SET_BIT(ch->i_immune, IMM_FEAR);
    }
}

void AddWeaponsImmunities(char_data* ch, long bits) {
    int	level = GET_MAX_LEVEL(ch);

    if(level >= 20 && (bits & IMM_NONMAG))
    {
	ch->immune |= IMM_NONMAG;
	ch->i_immune |= IMM_NONMAG;
    }

    if(level >= 40 && (bits & IMM_PLUS1))
    {
	ch->immune |= IMM_PLUS1;
	ch->i_immune |= IMM_PLUS1;
    }

    if(level >= 60 && (bits & IMM_PLUS2))
    {
	ch->immune |= IMM_PLUS2;
	ch->i_immune |= IMM_PLUS2;
    }

    if(level >= 80 && (bits & IMM_PLUS3))
    {
	ch->immune |= IMM_PLUS3;
	ch->i_immune |= IMM_PLUS3;
    }

    if(level >= 100 && (bits & IMM_PLUS4))
    {
	ch->immune |= IMM_PLUS4;
	ch->i_immune |= IMM_PLUS4;
    }
}

inline void SetMinSkill(char_data* ch, int skill_no, int value)
{
    if(GET_SKILL(ch, skill_no) < value)
	SET_SKILL(ch, skill_no, value);
}

void SetRacialAttribs ( char_data *ch) {
    if(IS_PC(ch) && ch->skills.empty())
        SpaceForSkills(ch);

    switch(GET_RACE(ch)) {
    case RACE_ELF:
        SET_BIT(ch->immune, IMM_SLEEP | IMM_CHARM);
        SET_BIT(ch->i_immune, IMM_SLEEP | IMM_CHARM);
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        if (IS_PC(ch) && HasClass(ch, CLASS_RANGER))
	    SetMinSkill(ch, SKILL_ARCHERY, 10);
        break;
    case RACE_DWARF:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        SET_BIT(ch->resist, IMM_POISON);
        SET_BIT(ch->i_resist, IMM_POISON);
        if(IS_PC(ch) && HasClass(ch, CLASS_WARRIOR))
	    SetMinSkill(ch, SKILL_FORGE, 10);
        break;
    case RACE_HOBBIT:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        SET_BIT(ch->resist, IMM_POISON);
        SET_BIT(ch->i_resist, IMM_POISON);
        if (IS_PC(ch) && HasClass(ch, CLASS_THIEF))
	    SetMinSkill(ch, SKILL_THROW, 10);
        break;
    case RACE_GNOME:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_LYCANTH:
        AddWeaponsImmunities(ch, IMM_NONMAG);
        break;
    case RACE_HALFELF:
        SET_BIT(ch->resist, IMM_SLEEP | IMM_CHARM);
        SET_BIT(ch->i_resist, IMM_SLEEP | IMM_CHARM);
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_HALFORC:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        if(IS_PC(ch) && HasClass(ch, CLASS_THIEF))
	    SetMinSkill(ch, SKILL_BACKSTAB, 20);
        break;
    case RACE_VAMPIRE:
        SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
        SET_BIT(ch->i_affected_by, AFF_TRUE_SIGHT);
        SET_BIT(ch->immune, IMM_CHARM | IMM_SLEEP);
        SET_BIT(ch->i_immune, IMM_CHARM | IMM_SLEEP);
        AddWeaponsImmunities(ch, IMM_NONMAG);
	SetMinSkill(ch, SKILL_BLEED, 20 + GET_INT(ch));
	SetMinSkill(ch, SKILL_SHAPESHIFT, 20 + GET_INT(ch));
        break;
    case RACE_REPTILE:
        SET_BIT(ch->resist, IMM_FIRE);
        SET_BIT(ch->i_resist, IMM_FIRE);
        SET_BIT(ch->susc, IMM_COLD);
        SET_BIT(ch->i_susc, IMM_COLD);
        break;
    case RACE_INSECT:
        SET_BIT(ch->affected_by, AFF_FLYING);
        SET_BIT(ch->i_affected_by, AFF_FLYING);
        SET_BIT(ch->resist, IMM_CHARM);
        SET_BIT(ch->i_resist, IMM_CHARM);
        break;
    case RACE_AVIAN:
        SET_BIT(ch->affected_by, AFF_FLYING);
        SET_BIT(ch->i_affected_by, AFF_FLYING);
        break;
    case RACE_MARINE:
        SET_BIT(ch->affected_by, AFF_WATERBREATH);
        SET_BIT(ch->i_affected_by, AFF_WATERBREATH);
        break;
    case RACE_AMPHIBIAN:
        SET_BIT(ch->affected_by, AFF_WATERBREATH);
        SET_BIT(ch->i_affected_by, AFF_WATERBREATH);
        break;
    case RACE_FLORA:
        SET_BIT(ch->susc, IMM_FIRE);
        SET_BIT(ch->i_susc, IMM_FIRE);
        ch->max_move -= 50;
        break;
    case RACE_ELEMENTAL:
        AddWeaponsImmunities(ch, IMM_NONMAG | IMM_PLUS1);
        SET_BIT(ch->resist, IMM_SHIFT);
        SET_BIT(ch->i_resist, IMM_SHIFT);
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_OGRE:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        SET_BIT(ch->resist, IMM_POISON);
        SET_BIT(ch->i_resist, IMM_POISON);
        break;
    case RACE_GIANT:
        break;
    case RACE_TROLL:
        SET_BIT(ch->affected_by, AFF_INFRAVISION | AFF_REGENERATE);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION | AFF_REGENERATE);
        SET_BIT(ch->immune, IMM_POISON);
        SET_BIT(ch->i_immune, IMM_POISON);
        SET_BIT(ch->resist, IMM_COLD);
        SET_BIT(ch->i_resist, IMM_COLD);
        SET_BIT(ch->susc, IMM_ACID | IMM_FIRE);
        SET_BIT(ch->i_susc, IMM_ACID | IMM_FIRE);
        break;
    case RACE_ORC:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_GOBLIN:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_DRAGON:
        SET_BIT(ch->affected_by, AFF_TRUE_SIGHT | AFF_FLYING);
        SET_BIT(ch->i_affected_by, AFF_TRUE_SIGHT | AFF_FLYING);
        AddWeaponsImmunities(ch, IMM_NONMAG);
        SET_BIT(ch->resist, IMM_CHARM);
        SET_BIT(ch->i_resist, IMM_CHARM);
        SET_BIT(ch->immune, IMM_POISON);
        SET_BIT(ch->i_immune, IMM_POISON);
        SET_BIT(ch->susc, IMM_SLEEP);
        SET_BIT(ch->i_susc, IMM_SLEEP);
        break;
    case RACE_GHOST:
        ch->weight = number(1, 5);
        SET_BIT(ch->resist, IMM_SLASH | IMM_PIERCE);
        SET_BIT(ch->i_resist, IMM_SLASH | IMM_PIERCE);
        // NOTE: Fall through
    case RACE_UNDEAD:
        SET_BIT(ch->immune, IMM_DRAIN | IMM_SLEEP | IMM_HOLD | IMM_CHARM | IMM_SHIFT | IMM_PSIONIC);
        SET_BIT(ch->i_immune, IMM_DRAIN | IMM_SLEEP | IMM_HOLD | IMM_CHARM | IMM_SHIFT | IMM_PSIONIC);
        AddWeaponsImmunities(ch, IMM_NONMAG);
        SET_BIT(ch->affected_by, AFF_SENSE_LIFE | AFF_TRUE_SIGHT);
        SET_BIT(ch->i_affected_by, AFF_SENSE_LIFE | AFF_TRUE_SIGHT);
        SET_BIT(ch->susc, IMM_FIRE);
        SET_BIT(ch->i_susc, IMM_FIRE);
        break;
    case RACE_UNDERWORLD:
    case RACE_HEAVEN:
    case RACE_PLANAR:
        SET_BIT(ch->immune, IMM_SLEEP | IMM_CHARM | IMM_DRAIN | IMM_SHIFT);
        SET_BIT(ch->i_immune, IMM_SLEEP | IMM_CHARM | IMM_DRAIN | IMM_SHIFT);
        AddWeaponsImmunities(ch, IMM_NONMAG | IMM_PLUS1);
        break;
    case RACE_DROW:
        SET_BIT(ch->affected_by, AFF_INFRAVISION | AFF_DETECT_INVISIBLE | AFF_SENSE_LIFE);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION | AFF_DETECT_INVISIBLE | AFF_SENSE_LIFE);
        SET_BIT(ch->immune, IMM_SLEEP | IMM_CHARM);
        SET_BIT(ch->i_immune, IMM_SLEEP | IMM_CHARM);
        break;
    case RACE_GOLEM:
        if(GET_MAX_LEVEL(ch) > 15) {
            SET_BIT(ch->resist, IMM_CHARM | IMM_HOLD | IMM_SLEEP | IMM_FIRE | IMM_COLD | IMM_ENERGY | IMM_ELEC | IMM_ACID);
            SET_BIT(ch->i_resist, IMM_CHARM | IMM_HOLD | IMM_SLEEP | IMM_FIRE | IMM_COLD | IMM_ENERGY | IMM_ELEC | IMM_ACID);
        }
        SET_BIT(ch->immune, IMM_PSIONIC);
        SET_BIT(ch->i_immune, IMM_PSIONIC);
        AddWeaponsImmunities(ch, IMM_NONMAG);
        break;
    case RACE_ENFAN:
        SET_BIT(ch->affected_by, AFF_DETECT_INVISIBLE);
        SET_BIT(ch->i_affected_by, AFF_DETECT_INVISIBLE);
        break;
    case RACE_MINOTAUR:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_CYCLOPS:
        break;
    case RACE_MINDFLAYER:
        if(GET_MAX_LEVEL(ch) >= 25)
	{
            SET_BIT(ch->affected_by, AFF_ILLUSION);
            SET_BIT(ch->i_affected_by, AFF_ILLUSION);
	}
        AddWeaponsImmunities(ch, IMM_NONMAG);
        SET_BIT(ch->immune, IMM_CHARM | IMM_SLEEP);
        SET_BIT(ch->i_immune, IMM_CHARM | IMM_SLEEP);
        SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
        SET_BIT(ch->i_affected_by, AFF_TRUE_SIGHT);
        break;
    case RACE_GARGOYLE:
        SET_BIT(ch->resist, IMM_PIERCE);
        SET_BIT(ch->i_resist, IMM_PIERCE);
        AddWeaponsImmunities(ch, IMM_NONMAG);
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_SKEXIE:
        SET_BIT(ch->affected_by, AFF_FLYING);
        SET_BIT(ch->i_affected_by, AFF_FLYING);
        SET_BIT(ch->susc, IMM_FIRE);
        SET_BIT(ch->i_susc, IMM_FIRE);
        break;
    case RACE_TROGLODYTE:
        SET_BIT(ch->affected_by, AFF_WATERBREATH);
        SET_BIT(ch->i_affected_by, AFF_WATERBREATH);
        if(number(1,3) == 1)
	{
            SET_BIT(ch->affected_by, AFF_HIDE);
            SET_BIT(ch->i_affected_by, AFF_HIDE);
	}
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_GNOLL:
        break;
    case RACE_SLIME:
        SET_BIT(ch->immune, IMM_BLUNT | IMM_PIERCE | IMM_CHARM | IMM_SLEEP | IMM_SHIFT | IMM_PSIONIC);
        SET_BIT(ch->i_immune, IMM_BLUNT | IMM_PIERCE | IMM_CHARM | IMM_SLEEP | IMM_SHIFT | IMM_PSIONIC);
        SET_BIT(ch->resist, IMM_SLASH | IMM_HOLD);
        SET_BIT(ch->i_resist, IMM_SLASH | IMM_HOLD);
        break;
    case RACE_QUICKLING:
        SET_BIT(ch->affected_by, AFF_DODGE);
        SET_BIT(ch->i_affected_by, AFF_DODGE);
        SET_BIT(ch->immune, IMM_HOLD);
        SET_BIT(ch->i_immune, IMM_HOLD);
        break;
    case RACE_TYTAN:
        SET_BIT(ch->affected_by, AFF_REGENERATE);
        SET_BIT(ch->i_affected_by, AFF_REGENERATE);
        break;
    case RACE_KOBOLD:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_RODENT:
        SET_BIT(ch->affected_by, AFF_INFRAVISION);
        SET_BIT(ch->i_affected_by, AFF_INFRAVISION);
        break;
    case RACE_TREANT:
        SET_BIT(ch->affected_by, AFF_SENSE_LIFE);
        SET_BIT(ch->i_affected_by, AFF_SENSE_LIFE);
        SET_BIT(ch->susc, IMM_FIRE);
        SET_BIT(ch->i_susc, IMM_FIRE);
        AddWeaponsImmunities(ch, IMM_NONMAG | IMM_PLUS1);
        break;
    case RACE_HALFOGRE:
        SET_BIT(ch->affected_by, AFF_REGENERATE | AFF_TRUE_SIGHT);
        SET_BIT(ch->i_affected_by, AFF_REGENERATE | AFF_TRUE_SIGHT);
        SET_BIT(ch->resist, IMM_PIERCE | IMM_SLASH);
        SET_BIT(ch->i_resist, IMM_PIERCE | IMM_SLASH);
        break;

    default:
        break;
    }
}

// this function is outdated, no longer in use, and merely here to
// maintain the list of vnums until somebody gets the weapons all
// flagged with APPLY_RACIAL_WEAPON
bool IsRacialWeapon(char_data *ch, obj_data *weapon) 
{
    if(weapon->type_flag != ITEM_WEAPON)
	return false;

    for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	if(weapon->affected[i].location == APPLY_RACIAL_WEAPON &&
	   weapon->affected[i].modifier == GET_RACE(ch))
	    return true;

    return false;

#if 0
    int virt;

    virt = ObjVnum(weapon);


    switch(GET_RACE(ch)) {
    case RACE_ELF:
    case RACE_DROW:
        if(virt == 5 || virt == 44 || virt == 2022 || virt == 3022 || virt == 16200
                || virt == 2918 || virt == 2921 || virt == 6231 || virt == 6241 ||
                virt == 6607 || virt == 6914 || virt == 9426 || virt == 12456 ||
                virt == 16063 || virt == 18244 || virt == 24000 || virt == 24001 ||
                virt == 24002 || virt == 24003 || virt == 24004 || virt == 24005 ||
                virt == 24006 || virt == 24007 || virt == 24008 || virt == 24009 ||
                virt == 24010 || virt == 25101 || virt == 25607 || virt == 29801 ||
                virt == 5100 || virt == 5101 || virt == 5105 || virt == 4 || virt == 45
                || virt == 6204 || virt == 7211 || virt == 16200 || virt == 19208 ||
                virt == 2107 || virt == 2209 || virt == 2239 || virt == 755)
            return(TRUE);
        if (GET_RACE(ch) == RACE_DROW)
            if(virt == 5102 || virt == 5103 || virt == 5104 || virt == 5106 ||
                    virt == 5107 || virt == 5113)
                return(TRUE);
        break;
    case RACE_DWARF:
    case RACE_MINOTAUR:
        if(virt == 46 || virt == 1107 || virt == 2109 || virt == 2245 ||
                virt == 2265 || virt == 2922 || virt == 3025 || virt == 3091 ||
                virt == 6509 || virt == 9401 || virt == 9410 || virt == 12451 ||
                virt == 19203 || virt == 25239 || virt == 25510 || virt == 6504 ||
                virt == 6508 || virt == 9209 || virt == 2086 || virt == 2946 ||
                virt == 3024 || virt == 3554 || virt == 3686 || virt == 9443 ||
                virt == 12472 || virt == 25608 || virt == 7)
            return(TRUE);
        break;
    case RACE_HOBBIT:
        if(virt == 4 || virt == 45 || virt == 6204 || virt == 7211 || virt == 16200
                || virt == 19208 || virt == 2107 || virt == 2209 || virt == 2239 ||
                virt == 3 || virt == 127 || virt == 167 || virt == 711 || virt == 1109 ||
                virt ==  1594 || virt == 2001 || virt == 2932 || virt == 3020 ||
                virt == 4132 || virt == 5313 || virt == 6402 || virt == 7607 ||
                virt == 8702 || virt == 9500 || virt == 9502 || virt == 9503 ||
                virt == 9504 || virt == 9509 || virt == 9520 || virt == 10063 ||
                virt == 16747 || virt == 18246 || virt == 21012 || virt == 25014 ||
                virt == 25019)
            return(TRUE);
        break;
    default:
        return(FALSE);
        break;
    }

    return(FALSE);
#endif
}

char_data* real_character(char_data* ch) {
    if(!ch)
        return NULL;

    while(ch && ch->orig)
        ch = FindChar(ch->orig);

    return ch;
}

char_data* curr_character(char_data* ch) {
    if(!ch)
        return NULL;

    while(ch && ch->curr)
        ch = FindChar(ch->curr);

    return ch;
}

void set_descriptor(char_data* ch, descriptor_data* desc) {
    if (desc)
        ch->desc = desc->Ident();
    else
        ch->desc = 0;
}
