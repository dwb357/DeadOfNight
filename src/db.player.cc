/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/26 14:39:37 $
*  $Revision: 1.124.2.2 $
 */


#include "config.h"

#include <cstdio>
#include <cctype>
#include <time.h>
#if USE_stdlib
#include <cstdlib>
#endif
#if USE_unistd
#include <unistd.h>
#endif

#include "structs.h"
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

const int PLAYER_VERSION	= 20;

#define TANNED_GEAR_WEAPON      6648

long file_version;
int player_count = 0;

/* forward declarations */
DIR* open_sub_dir(char* path, char sub);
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
void char_data::reset_char()
{
    int i;
  
    for (i = 1; i < MAX_WEAR; i++) /* Initializing */
	equipment[i] = 0;
  
    master = 0;
    carrying.clear();
  
    resist = 0;
    immune = 0;
    susc = 0;
    mult_att = 0;
  
    if (!GET_RACE(this))
	GET_RACE(this) = RACE_HUMAN;
    affected_by = 0;

    SetClassAttribs();
    
    /* If the amount of intrinsic class affects and the like goes up
       much more, we may want to set them all in a function to make things
       neater. -Rob */   

    SetRacialAttribs();    /* This sets intrinsic attributes - Rob */

#if defined(MAX_LEVEL) && (MAX_LEVEL < 127)
    for (i=0;i<=MAX_CLASS;i++) {
	if (GET_LEVEL(this, i) > MAX_LEVEL) {
	    GET_LEVEL(this,i) = MAX_LEVEL;
	}
    }
#endif

    if (GET_TRUST(this) > MAX_TRUST)
      trust = 0;
    
    hatefield = 0;
    fearfield = 0;
    hates.clist.erase(hates.clist.begin(), hates.clist.end());
    fears.clist.erase(fears.clist.begin(), fears.clist.end());
  
    /* AC adjustment */
    armor = default_ac();

    for(i = 0 ; i < 5 ; ++i)
	apply_saving_throw[i] = 0;
    
    GET_HITROLL(this)=0;
    damroll = 0;
  
    fighting = 0;
    position = POSITION_STANDING;
    default_pos = POSITION_STANDING;
    carry_weight = 0;
    carry_items = 0;

    damnodice=1;
    damsizedice=2;

    binding=0;
    binded_by=0;

    ClearHunt(this);
    
    if (GET_HIT(this) <= 0)
	GET_HIT(this) = 1;
    if (GET_MOVE(this) <= 0)
	GET_MOVE(this) = 1;
    if (GET_MANA(this) <= 0)
	GET_MANA(this) = 1;

    /*  max_mana = 0; */
    max_move = 0;
  
    if (IS_IMMORTAL(this)) {
	GET_BANK(this) = 0;
	GET_GOLD(this) = 100000;
    }

    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	timers[i] = 0;

    guild = 0;
    guild_level = 0;
}

int putbyte(byte data, FILE* fp)
{
    return fwrite(&data, sizeof(byte), 1, fp) != 1;
}

int getbyte(ubyte* ptr, FILE* fp)
{
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int getbyte(byte* ptr, FILE* fp)
{
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int putbytearray(byte* ptr, size_t len, FILE* fp)
{
    return fwrite(ptr, sizeof(byte), len, fp) != len;
}

int getbytearray(byte* ptr, size_t len, FILE* fp)
{
    return fread(ptr, sizeof(byte), len, fp) != len;
}

int putword(word data, FILE* fp)
{
    return putint(data, sizeof(word), fp);
}

int getword(word* ptr, FILE* fp)
{
    uqword	temp;
    int		error;
    
    if((error = getint(&temp, sizeof(word), fp)) != 0)
	return error;

    *ptr = temp;
    return 0;
}

int getword(uword* ptr, FILE* fp)
{
    uqword	temp;
    int		error;
    
    if((error = getint(&temp, sizeof(word), fp)) != 0)
	return error;

    *ptr = temp;
    return 0;
}

int putwordarray(word* array, int len, FILE* fp)
{
    int error;
    
    while(len-- > 0)
    {
	if((error = putint(*array, sizeof(word), fp)) != 0)
	    return error;
    }
    return 0;
}

int getwordarray(word* array, int len, FILE* fp)
{
    int		error;

    while(len-- > 0)
    {
	uqword	temp;
	
	if((error = getint(&temp, sizeof(word), fp)) != 0)
	    return error;
	*array++ = temp;
    }
    return 0;
}

int putdword(dword data, FILE* fp)
{
    return putint(data, sizeof(dword), fp);
}

int getdword(dword* ptr, FILE* fp)
{
    uqword	temp;
    int		error;
    
    if((error = getint(&temp, sizeof(dword), fp)) != 0)
	return error;

    *ptr = temp;
    return 0;
}

int getdword(udword* ptr, FILE* fp)
{
    return getdword((dword*) ptr, fp);
}

int putqword(qword data, FILE* fp)
{
    return putint(data, sizeof(qword), fp);
}

int getqword(qword* ptr, FILE* fp)
{
    return getint((uqword*) ptr, sizeof(qword), fp);
}

int getqword(uqword* ptr, FILE* fp)
{
    return getqword((qword*) ptr, fp);
}

int putint(uqword word, int bytes, FILE* fp)
{
    int error = 0;
    
    while(bytes-- > 0)
    {
	if((error = putbyte(word >> (bytes * 8), fp)) != 0)
	    return error;
    }

    return 0;
}

int getint(uqword* word, int bytes, FILE* fp)
{
    int error = 0;

    *word = 0;
    
    while(bytes-- > 0)
    {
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
		fwrite(string.data(), sizeof(char), len, fp) != len);
    else
	return (putbyte(len, fp) ||
		(fwrite(string.data(), sizeof(char), len, fp) != len));
}

int getsstring(sstring_t& string, FILE* fp)
{
    word len;
    unsigned char data;

    if(getbyte(&data, fp))
	return 1;

    if (data == 0)
    {
	string = "";
	return 0;
    }
    
    if(file_version > 5 && data == 255)
    {
	if(getword(&len, fp))
	    return 2;
    }
    else
	len = data;

    char	buf[len];

    if(fread(buf, 1, len, fp) != (unsigned) len)
	return 3;

    string = buf;
    
    return 0;
}

    
int putstring(const char* string, FILE* fp)
{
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

int getstring(char** string, FILE* fp)
{
    uword		len;
    ubyte		data;
    
    if(getbyte(&data, fp))
	return 1;

    if(file_version > 5 && data == 255)
    {
	if(getword(&len, fp))
	    return 1;
    }
    else
	len = data;

    if(len == 0)
    {
	*string = 0;
	return 0;
    }
    
    CREATE(*string, char, len + 1);

    (*string)[len] = 0;
    
    return fread(*string, sizeof(char), len, fp) != len;
}

int putabilities(char_ability_data* abil, FILE* fp)
{
    return (putbyte(abil->str, fp) ||
	    putbyte(abil->intel, fp) ||
	    putbyte(abil->wis, fp) ||
	    putbyte(abil->dex, fp) ||
	    putbyte(abil->con, fp));
}

int getabilities(char_ability_data* abil, FILE* fp)
{
  int ret;
  
  ret = (getbyte(&abil->str, fp) ||
	 getbyte(&abil->intel, fp) ||
	 getbyte(&abil->wis, fp) ||
	 getbyte(&abil->dex, fp) ||
	 getbyte(&abil->con, fp));

  return ret;
}

int putskills(char_skill_data *p, FILE* fp)
{
    word	i, cnt = 0;

    if(p)
	for(i = 0 ; i < MAX_SKILLS ; ++i)
	    if(p[i].learned || p[i].recognize)
		cnt = i + 1;

    if(putword(cnt, fp))
	return 1;

    for(i = 0 ; i < cnt ; ++i, p++)
    {
	word	data = (p->learned << 1) | p->recognize;
	if(putword(data, fp))
	    return 1;
    }
    
    return 0;
}

int getskills(char_data* ch, FILE* fp)
{
    int			i;
    word		size;
    char_skill_data *p = ch->skills;
    
    if(getword(&size, fp))
	return 1;
    
    for(i = 0 ; i < size ; ++i, p++)
    {
	word tmp;
	if(getword(&tmp, fp))
	    return 1;
	p->learned = tmp >> 1;
	p->recognize = tmp & 1;
    }
    
    while(i++ < MAX_SKILLS)
    {
	p->learned = 0;
	p->recognize = 0;
	p++;
    }

    if(spell_count > 0 && !IS_GOD(ch))
    {
	for(i = 0, p = ch->skills ; i < MAX_SKILLS ; ++i, ++p)
	{
	    spell_info*	info;

	    if((info = spell_by_number(i)) != 0)
	    {
		int max = SkillCap(ch, i);

		if(p->learned && p->learned > max)
		{
		    print_see_log(ch, "%s illegal value: %s (%d>%d)",
				  GET_IDENT(ch), info->name, p->learned, max);
		    p->learned = max;
		}
	    }
	    else if(p->learned)
	    {
		print_see_log(ch, "%s knows non-existent skill: %d, %d",
			      GET_IDENT(ch), i, p->learned);
		p->learned = 0;
	    }
	}
    }	    

    return 0;
}

int putaffects(affected_type *aff, FILE* fp)
{
#if 0
    for(; aff ; aff = aff->next())
    {
	if(aff->mana_cost())		/* don't save mana costing spells */
	    continue;
	
	if(putbyte(1, fp) ||
	   putword(aff->type(), fp) ||
	   putword(aff->duration(), fp) ||
	   putbyte(aff->count(), fp))
	    return 1;

	for(int i = 0 ; i < aff->count() ; ++i)
	{
	    if(putdword(aff->modifier(i), fp) ||
	       putbyte(aff->location(i), fp) ||
	       putdword(aff->bitvector(i), fp))
		return 1;
	}
    }
#endif
    return putbyte(0, fp);
}

int getaffects(char_data* ch, FILE* fp)
{
    affected_type::raw_affect	*affs = 0, *aff;
    ubyte valid;
    word type;
    word duration;
    byte count = 1;
    int i;

    while(1)
    {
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
	       getdword(&aff->m_bitvector, fp))
	    {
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

int putobject(OBJLIST& list, int own, object_map* map, FILE* fp)
{

    OBJ_IN_OBJLIST(obj, list)
	if(putobject(obj, -1, own, map, fp))
	    return 1;
    END;

    return 0;
}

int putobject(obj_data* obj, int pos, int own,
	      object_map* map, FILE* fp)
{
    int i;
    int weight;
    int me;

    if(obj->cost_per_day >= 0)
    {
	weight = obj->weight;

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
	   putdword(weight, fp) ||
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

	for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	{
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
	      object_map* map, char_data* ch, FILE* fp)
{
    int i;
    obj_data* obj;
    short pos, own, me;
    dword weight;
    obj_data tmpl(true);
    
    if(file_version < 3)
    {
	word	temp;
	if(getword(&temp, fp))
	    return 2;
	tmpl.item_number = temp;
    }
    else if(getdword(&tmpl.item_number, fp))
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

    if(file_version < 2)
	split_object_flags(&tmpl);
    
    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
    {
	if(getword(&tmpl.affected[i].location, fp) ||
	   getdword(&tmpl.affected[i].modifier, fp))
	    return 1;
    }

    if(file_version >= 20)
    {
	word	count;

	if(getword(&count, fp))
	    return 1;

	while(count-- > 0)
	{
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
	ch->raw_equip(obj, pos);
    else if(own && (cont = map_map_ident(map, own)))
	obj_to_obj(obj, cont);
    else
	obj_to_char(obj, ch);
    
    *objP = obj;
    
    return 0;
}

int putobjects(char_data* ch, FILE* fp)
{
    int i;
    object_map*	map;
    dword start, end;

    start = ftell(fp);
    
    putword(0, fp);
    
    map = new_object_map();
    
    for(i = 1 ; i < MAX_WEAR ; ++i)
    {
        obj_data* item;
	if((item=FindObject(ch->equipment[i])))
	    if(putobject(item, i, 0, map, fp))
	    {
		kill_object_map(map);
		return 1;
	    }
    }

    if(!ch->carrying.empty())
	if(putobject(ch->carrying, 0, map, fp))
	{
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

int getobjects(char_data* ch, FILE* fp)
{
    object_map*	map;
    short	count;
    short	i;
    obj_data* obj;
    dword	rm = ch->in_room;
    
    ch->in_room = 0;
    
    if(getword(&count, fp))
	return 1;

    map = new_object_map();

    for(i = 0 ; i < count ; ++i)
    {
	if(getobject(&obj, 0, map, ch, fp))
	    return 1;
    }

    kill_object_map(map);

    ch->in_room = rm;
    
    return 0;
}

int putaliases(char_data* ch, FILE* fp)
{
    if(ch->aliases)
	return ch->aliases->Write(fp);
    else
	return putbyte(0, fp);
}

int getaliases(char_data* ch, FILE* fp)
{
    if(ch->aliases)
    {
	delete ch->aliases;
	ch->aliases = 0;
    }
    
    ch->aliases = new CAliases;
    return ch->aliases->Read(fp);
}

/* new single file code */
int char_data::write_player(FILE* fp)
{
    int	now, status;
    obj_data* char_eq[MAX_WEAR];
    dword directory_off = 0, player_off = 0, objects_off, aliases_off;
    
    now = time(0);
    played += (now - logon);
    logon = now;

    /* unwear everything to avoid misleading saves.  Otherwise
       we could wind up with things doubling effect */
    disable_equipment(this, char_eq);

    /* likewise, remove all spell affects */
    /* subtract effect of the spell or the effect will be doubled */
    enable_affects(this, false);

    status = 0;
    
    if(putdword(PLAYER_MAGIC, fp) ||
       putdword(PLAYER_VERSION, fp))
    {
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
    if(putdword(rent_cost, fp) || /* place holder for rent per day */
       putsstring(name, fp) ||
       putsstring(short_descr, fp) ||
       putsstring(description, fp) ||
       putsstring(title, fp) ||
       putbytearray(talks, MAX_TONGUE, fp) ||
       putsstring(password, fp) ||
       putdword(birth, fp) ||
       putdword(played, fp) ||
       putdword(logon, fp) ||
       putdword(GET_HOME(this), fp) ||
       putdword(in_room, fp) ||
       putword(weight, fp) ||
       putword(height, fp) ||
       putbyte(GET_SEX(this), fp) ||
       putword(clss, fp) ||
       putbytearray(level, MAX_CLASS, fp) ||
       putbytearray(high_level, MAX_CLASS, fp) ||
       putbyte(trust, fp) ||
       putword(GET_RACE(this), fp) ||
       putabilities(&abilities, fp) ||
       putword(mana, fp) ||
       putword(max_mana, fp) ||
       putword(hit, fp) ||
       putword(max_hit, fp) ||
       putword(flee, fp) ||
       putword(move, fp) ||
       putword(max_move, fp) ||
       putword(armor, fp) ||
       putdword(gold, fp) ||
       putdword(bankgold, fp) ||
       putdword(exp, fp) ||
       putbyte(hitroll, fp) ||
       putbyte(damroll, fp) ||
       putword(alignment, fp) || 
       putbyte(spells_to_learn, fp) ||
       putqword(god_cmds, fp) ||
       putdword(flags, fp) ||
       putbyte(invis_level, fp) ||
       putskills(skills, fp) ||
       putwordarray(apply_saving_throw, 5, fp) ||
       putbytearray(conditions, 3, fp) ||
       putaffects(affected, fp) ||
       putword(delete_flag, fp) ||
       putsstring(prompt, fp) ||
       putdword(channels, fp) ||
       putsstring(hostname, fp) ||
       putbyte(res_info.valid, fp) ||
       (res_info.valid &&
	(putbyte(res_info.clss, fp) ||
	 putbyte(res_info.level, fp) ||
	 putdword(res_info.exp, fp))) ||
       putdword(motd, fp) ||
       putdword(imotd, fp) ||
       putword(c_alignment, fp) ||
       putword(prompt_delay, fp) ||
       putword(guild, fp) ||
       putword(guild_level, fp)
       )
	status = 10;

 wrapup:
    /* restore the affects */
    enable_affects(this, true);

    /* and the equipment */
    enable_equipment(this, char_eq);

    if(status)
	return status;
    
    objects_off = ftell(fp);
    if(putobjects(this, fp))
	return 11;

    aliases_off = ftell(fp);
    if(putaliases(this, fp))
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

int char_data::read_player(FILE* fp, int flags_in)
{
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

  if(flags_in & READ_PLAYER)
  {
    reset_char();
    
    if(fseek(fp, player_off, 0))
      return 9;

    in_room = 0;

    if(getdword(&rent_cost, fp) || /* important to leave this first */
       getsstring(name, fp) ||
       getsstring(short_descr, fp) ||
       getsstring(description, fp) ||
       getsstring(title, fp) ||
       getbytearray(talks, MAX_TONGUE, fp) ||
       getsstring(password, fp) ||
       getdword(&birth, fp) ||
       getdword(&played, fp) ||
       getdword(&logon, fp) ||
       getdword(&GET_HOME(this), fp) ||
       getdword(&in_room, fp) ||
       getword(&weight, fp) ||
       getword(&height, fp) ||
       getbyte(&GET_SEX(this), fp) ||
       getword(&clss, fp) ||
       getbytearray(level, MAX_CLASS, fp) ||
       getbytearray(high_level, MAX_CLASS, fp) ||
       (file_version <= 14 && getbyte(&max_level, fp)) ||
       (file_version < 4 && getbyte(&tmp, fp)) ||
       (file_version > 3 && getbyte(&trust, fp)) ||
       getword(&GET_RACE(this), fp) ||
       getabilities(&abilities, fp) ||
       getword(&mana, fp) ||
       getword(&max_mana, fp) ||
       getword(&hit, fp) ||
       getword(&max_hit, fp) ||
       (file_version > 0 && getword(&flee, fp)) ||
       getword(&move, fp) ||
       getword(&max_move, fp) ||
       getword(&armor, fp) ||
       getdword(&gold, fp) ||
       getdword(&bankgold, fp) ||
       getdword(&exp, fp) ||
       getbyte(&hitroll, fp) ||
       getbyte(&damroll, fp) ||
       getword(&alignment, fp) ||
       getbyte(&spells_to_learn, fp) ||
       (file_version > 3 && getqword(&god_cmds, fp)) ||
       getdword(&flags, fp) ||
       getbyte(&invis_level, fp) ||
       getskills(this, fp) ||
       getwordarray(apply_saving_throw, 5, fp) ||
       getbytearray(conditions, 3, fp) ||
       getaffects(this, fp) ||
       getword(&delete_flag, fp) ||
       getsstring(prompt, fp) ||
       getdword(&channels, fp) ||
       getsstring(hostname, fp) ||
       getbyte(&res_info.valid, fp) ||
       (res_info.valid &&
	(getbyte(&res_info.clss, fp) ||
	 getbyte(&res_info.level, fp) ||
	 getdword(&res_info.exp, fp))) ||
       getdword(&motd, fp) ||
       (file_version > 15 && getdword(&imotd, fp)) ||
       getword(&c_alignment, fp) ||
       getword(&prompt_delay, fp) ||
       (file_version > 7 &&
	(getword(&guild, fp) ||
	 getword(&guild_level, fp)))
       )
      return 10;

    if(guild)
    {
	// fix up old clan numbers to jive with new ones
	if(file_version < 18)
	{
	    switch(guild) {
	    case 1:			// immortals doesn't change
		break;

	    case 12:		// builders becomes clan 2
		guild = 2;
		break;

	    default:		// everybody else just clear the clan
		guild = 0;	// and level
		guild_level = 0;
		break;
	    }
	}
	else if(file_version < 19)
	{
	    switch(guild)
	    {
	    case 1:
		guild = 0;
		guild_level = 0;
		break;

	    case 2:
		SET_BIT(flags, PLR_BUILDER);
		guild = 0;
		guild_level = 0;
		break;
	    }
	}
	else if((guild>=0)&&(NULL == CGuild::FindGuild(guild)))
	{
	    print_log("%s: invalid guild: #%d", GET_REAL_NAME(this), guild);

	    // make sure guild field is valid, clear it if not
	    guild = 0;
	    guild_level = 0;
	}
    }

    if(!IS_GOD(this))
      flags &= ~GOD_FLAGS;

    affected_by &= ~AFF_MEDITATE;

    SET_MAX_LEVEL(this);
    SET_MOB_LEVEL(this);
    SetRacialAttribs();
    SetClassAttribs();

    // limit flee to 1/3rd of hps
    if(flee > GET_MAX_HIT(this) / 3)
	flee = GET_MAX_HIT(this) / 3;

    {
	int armor_tmp = default_ac();

	if(armor != armor_tmp)
	{
	    if(file_version > 13)
		print_see_log(this, "%s has invalid ac %d should be %d",
			  GET_IDENT(this), armor, armor_tmp);
	    else
	    {
		print_see_log(this, "%s has invalid ac %d should be %d (fixed)",
			  GET_IDENT(this), armor, armor_tmp);
		armor = armor_tmp;
	    }
	}
    }
  }

  if(flags_in & READ_ALIASES)
  {
    if(fseek(fp, aliases_off, 0))
      return 13;

    if(getaliases(this, fp))
      return 14;
  }
    
  if(flags_in & READ_OBJECTS)
  {
      if(fseek(fp, objects_off, 0))
	  return 11;

      if(!(flags_in & READ_DO_COUNT))
	  count_objects = FALSE;
	
      if(getobjects(this, fp))
	  return 12;

      count_objects = TRUE;
  }

  // fix up old multi's hit points
  {
      int cnt;
      if(file_version < 17 && (cnt = HowManyClasses(this)) > 1)
      {
	  cnt = (GetTotLevel(this) + cnt) / cnt;
	  print_log("%s: +%d hps", GET_NAME(this), cnt);
	  max_hit += cnt;
      }
  }

  SET_MAX_LEVEL(this);
  SET_MOB_LEVEL(this);

  if(ferror(fp))
    status = 15;

  update_speed(this);
  
  return status;
}

PlayerDir* OpenPlayers(const char* dirName)
{
    PlayerDir*	pd;

    if(access(dirName, X_OK))
    {
	perror(dirName);
	return NULL;
    }
    
    CREATE(pd, PlayerDir, 1);
    pd->dirfd = 0;
    pd->subdir = 'a' - 1;
    pd->dirName = str_dup(dirName);

    return pd;
}

void ClosePlayers(PlayerDir* pd)
{
    if(pd->dirfd)
	closedir(pd->dirfd);
    if(pd->dirName)
	FREE(pd->dirName);
    FREE(pd);
}

char_data* ReadPlayer(PlayerDir* pd, int flags)
{
    char_data* 	ch = 0;
    direct*	dir;
    FILE*		fp;
    char		buf[256];
    int			status;
    char*		p;
    
    do
    {
	while(!pd->dirfd && (pd->subdir < 'z'))
	    pd->dirfd = open_sub_dir(pd->dirName, ++pd->subdir);

	if(!pd->dirfd)
	    return NULL;

	if(!(dir = readdir(pd->dirfd)))
	{
	    closedir(pd->dirfd);
	    pd->dirfd = 0;
	    continue;
	}

	if(!strcmp(dir->d_name, ".") || !strcmp(dir->d_name, ".."))
	    continue;

	if((p = strrchr(dir->d_name, '.')) && !strcmp(p, ".bak"))
	    continue;
	
	snprintf(buf, sizeof(buf), "%s/%c/%s", pd->dirName, pd->subdir, dir->d_name);
	
	if(!(fp = fopen(buf, "r")))
	{
	    perror(buf);
	    continue;
	}

	setvbuf(fp, 0, _IOFBF, 8196);
	
	ch = new char_data;
	ch->SpaceForSkills();
	
	status = ch->read_player(fp, flags);
	fclose(fp);
        ch->char_to_world();
	
	if((status == 8) || (status == 15))
	{
	    print_log("%s: is not a player file", buf);
	    extract_char(ch);
	    fclose(fp);
	    continue;
	}
	else if(status)
	{
	    print_log("%s: error %d parsing player file", buf, status);
	    extract_char(ch);
	    continue;
	}
	else if(str_cmp(GET_IDENT(ch), dir->d_name))
	{
	    print_log("%s: file contains wrong player (%s)", buf,
		      GET_IDENT(ch));
	    extract_char(ch);
	    continue;
	}

	return ch;
    } while (1);
}


DIR* open_sub_dir(char* path, char sub)
{
    char		buf[256];
    DIR*		dd;
    
    snprintf(buf, sizeof(buf), "%s/%c", path, sub);
    if(!(dd = opendir(buf)))
	perror(buf);
    return dd;
}

void char_data::SpaceForSkills()
{
    /*
      create space for the skills for some mobile or character.
      */

    if(spell_count < MAX_SKILLS)
	CREATE(skills, char_skill_data, MAX_SKILLS);
    else
	CREATE(skills, char_skill_data, spell_count + 1);
}

void char_data::set_title()
{
    char buf[256], buf2[256];
  
    snprintf(buf, sizeof(buf),
	     "the %s %s", GET_RACE_NAME(this), ClassTitles(this, buf2, sizeof(buf2)));
  
    title = buf;
}

char *ClassTitles(char_data *ch, char* buf, int max)
{
    int i;
    char* ptr;

    buf[0] = 0;
    
    for(i = 0, ptr = buf ; i <= MAX_LEVEL_IND ; i++) 
    {
	if (GET_LEVEL(ch, i)) 
	{
	    if(buf[0])
		snprintf(ptr, max, "/%s", pc_class_types[i]);
	    else
		strncpy(ptr, pc_class_types[i], max);
	    while(*ptr++)
		max--;
	}
    }

    return(buf);
}

object_map* new_object_map(void)
{
    return new object_map;
}

void kill_object_map(object_map* map)
{
    delete map;
}

int map_add_object(object_map* map, obj_data* obj)
{
    int		index = map->size()+1;

    (*map)[index] = obj;

    return index;
}

void map_add_ident(object_map* map, int index, obj_data* obj)
{
    (*map)[index] = obj;
}

obj_data* map_map_ident(object_map* map, int index)
{
    object_map::iterator	it = map->find(index);

    if(it != map->end())
	return (*it).second;
    else
	return NULL;
}

obj_data* object_from_data(char_data* ch, obj_data* tmpl)
{
    obj_data* obj = 0;
  
    if(IS_SET(tmpl->extra_flags, ITEM_PLAYER_MADE))
    {
	obj = new obj_data(tmpl);
	obj->item_number = -1;
	obj_to_world(obj);
	return obj;
    }

    if((tmpl->item_number < 0) ||
       !(obj = make_object(tmpl->item_number, VIRTUAL)))
    {
	obj = new obj_data(tmpl);
	obj->item_number = -1;
	obj_to_world(obj);
	print_see_log(ch, "%s: Made %s from whole cloth!",
		      GET_IDENT(ch), OBJ_NAME(obj));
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
    if(tmpl->type_flag != obj->type_flag)
    {
	print_see_log(ch, "%s: Object changed type?  %s",
		      GET_IDENT(ch), OBJ_NAME(obj));
	return obj;
    }
  
    if(tmpl->level)
	obj->level = tmpl->level;
  
    /* copy the NODROP and GLOW flag from the template to save state of
       curse/remove curse, create light/dark */
    obj->extra_flags &= ~(ITEM_NODROP | ITEM_GLOW);
    obj->extra_flags |= tmpl->extra_flags & (ITEM_NODROP | ITEM_GLOW);

    switch(obj->type_flag)
    {
    case ITEM_WEAPON:
	obj->value[0] = tmpl->value[0];

	if(ObjVnum(obj) == OBJ_TANNED_WHIP)
	    SET_BIT(obj->extra_flags, ITEM_PLAYER_MADE);

	if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
	{
	    /* maintain damage and type */
	    obj->value[1] = tmpl->value[1];
	    obj->value[2] = tmpl->value[2];
	    obj->value[3] = tmpl->value[3];

	    /* maintain damage bonus */
	    if(tmpl->affected[0].location == APPLY_HITNDAM &&
	       obj->affected[0].location == APPLY_HITNDAM)
		obj->affected[0].modifier = tmpl->affected[0].modifier;
		
	}
	else
	{
	    // maintain weapon damage - Smith
	    obj->value[2] = min(obj->value[2],tmpl->value[2]);
	}
	/* if the weapon has been enchanted, find the last
	   HND apply and copy it over */
	if(!IS_SET(obj->extra_flags, ITEM_MAGIC) &&
	   IS_SET(tmpl->extra_flags, ITEM_MAGIC))
	{
	    int i, aff = 0;
	    for(i = MAX_OBJ_AFFECT - 1 ; i >= 0 ; --i)
		if((tmpl->affected[i].location == APPLY_HITNDAM) &&
		   ((aff = getFreeAffSlot(obj)) >= 0))
		{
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
	if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
	{
	    obj->value[0] = tmpl->value[0];
	    obj->value[1] = tmpl->value[1];
	}
	else
	{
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
	    obj->weight = tmpl->weight;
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

int char_data::RacialAttackType()
{
    int n;
   
    n = number(1, 100);
    switch(GET_RACE(this)) {
    case RACE_RODENT:
    case RACE_HERBIVORE:
    case RACE_CARNIVORE:
    case RACE_OMNIVORE:
    case RACE_REPTILE:
      if (n <= 50)
        return TYPE_CLAW;
      else
        return TYPE_BITE;
      break;
    case RACE_DRAGON:
    case RACE_TROLL:
      if(n <= 66)
        return TYPE_CLAW;
      else
        return TYPE_BITE;
      break;
    case RACE_INSECT:
      if(n <= 50)
        return TYPE_BITE;
      else
        return TYPE_STING;
      break;
    case RACE_AVIAN:
    case RACE_TROGLODYTE:
    case RACE_UNDERWORLD:
    case RACE_SKEXIE:
      return TYPE_CLAW;
      break;
    case RACE_HALFOGRE:
    case RACE_GIANT:
    case RACE_OGRE:
    case RACE_GOLEM:
    case RACE_CYCLOPS:
      if(n <= 25)
        return TYPE_SMASH;
      else if(n <= 50)
        return TYPE_BLUDGEON;
      else if(n <= 75)
        return TYPE_CRUSH;
      else
        return TYPE_HIT;
      break;
    case RACE_MINOTAUR:
      if(n <= 66)
        return TYPE_BLUDGEON;
      else
        return TYPE_BITE;    
      break;
    case RACE_MINDFLAYER:
      if(n <= 60)
        return TYPE_WHIP;
      else if(n <= 80)
        return TYPE_BITE;
      else
        return TYPE_HIT;
      break;
    case RACE_MARINE:
      return TYPE_BITE;
      break;
    case RACE_TREANT:
      if(n <= 50)
        return TYPE_SMITE;
      else
        return TYPE_CRUSH;
      break;
    default:
      return TYPE_HIT;
      break;
    }
}     

void char_data::SetClassAttribs()
{
    if (HasClass(this, CLASS_PALADIN) && GET_MAX_LEVEL(this) > 20)
        if (!IS_AFFECTED(this, AFF_SENSE_AURA))
            SET_BIT(affected_by, AFF_SENSE_AURA);

    if (HasClass(this, CLASS_PALADIN) && GET_MAX_LEVEL(this) < 25)
        SET_BIT(resist, IMM_FEAR);
    else if(HasClass(this, CLASS_PALADIN) && GET_MAX_LEVEL(this) >= 25)
        SET_BIT(immune, IMM_FEAR);
}

void AddWeaponsImmunities(char_data* ch, long bits)
{
    int	level = GET_MAX_LEVEL(ch);

    if(level < 20)
	return;
    ch->immune |= bits & IMM_NONMAG;

    if(level < 40)
	return;
    ch->immune |= bits & IMM_PLUS1;

    if(level < 60)
	return;
    ch->immune |= bits & IMM_PLUS2;

    if(level < 80)
	return;
    ch->immune |= bits & IMM_PLUS3;

    if(level < 100)
	return;
    ch->immune |= bits & IMM_PLUS4;
}

void char_data::SetRacialAttribs ()
{
    if(IS_PC(this) && !skills)
	SpaceForSkills();
	
    switch(GET_RACE(this)) {
    case RACE_ELF:
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(immune, IMM_CHARM);
	SET_BIT(affected_by, AFF_INFRAVISION);
	if (IS_PC(this) && HasClass(this, CLASS_RANGER) && 
	    skills[SKILL_ARCHERY].learned == 0) 
	    skills[SKILL_ARCHERY].learned = 10;
	break;
    case RACE_DWARF:
	SET_BIT(affected_by, AFF_INFRAVISION);
	SET_BIT(resist, IMM_POISON);
	if(IS_PC(this) && HasClass(this, CLASS_WARRIOR) &&
	    skills[SKILL_FORGE].learned == 0)
	    skills[SKILL_FORGE].learned = 10;
	break;
    case RACE_HOBBIT:
	SET_BIT(affected_by, AFF_INFRAVISION);
	SET_BIT(resist, IMM_POISON);
	if (IS_PC(this) && HasClass(this, CLASS_THIEF) &&
	    skills[SKILL_THROW].learned == 0)
	    skills[SKILL_THROW].learned = 10;
	break;
    case RACE_GNOME:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_LYCANTH:
	AddWeaponsImmunities(this, IMM_NONMAG);
	break;
    case RACE_HALFELF:
	SET_BIT(resist, IMM_SLEEP);
	SET_BIT(resist, IMM_CHARM);
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_HALFORC:
	SET_BIT(affected_by, AFF_INFRAVISION);
	if(IS_PC(this) && HasClass(this, CLASS_THIEF) &&
	    skills[SKILL_BACKSTAB].learned == 0)
	    skills[SKILL_BACKSTAB].learned = 20;
	break;
    case RACE_VAMPIRE:
	SET_BIT(affected_by, AFF_TRUE_SIGHT);
	SET_BIT(immune, IMM_CHARM | IMM_SLEEP);
	AddWeaponsImmunities(this, IMM_NONMAG);
	if(skills)
	{
	    if(skills[SKILL_BLEED].learned == 0)
		skills[SKILL_BLEED].learned = 20 + GET_INT(this);
	    if(skills[SKILL_SHAPESHIFT].learned == 0)
		skills[SKILL_SHAPESHIFT].learned = GET_INT(this);
	}
	break;
    case RACE_REPTILE:
	SET_BIT(resist, IMM_FIRE);
	SET_BIT(susc, IMM_COLD);
	break;
    case RACE_INSECT:
	SET_BIT(affected_by, AFF_FLYING);
	SET_BIT(resist, IMM_CHARM);
	break;
    case RACE_AVIAN:
	SET_BIT(affected_by, AFF_FLYING);
	break;
    case RACE_MARINE:
	SET_BIT(affected_by, AFF_WATERBREATH);
	break;
    case RACE_AMPHIBIAN:
	SET_BIT(affected_by, AFF_WATERBREATH);
	break;
    case RACE_FLORA:
	SET_BIT(susc, IMM_FIRE);
	max_move -= 50;
	break;
    case RACE_ELEMENTAL:
	AddWeaponsImmunities(this, IMM_NONMAG | IMM_PLUS1);
	SET_BIT(resist, IMM_SHIFT);
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_OGRE:
	SET_BIT(affected_by, AFF_INFRAVISION);
	SET_BIT(resist, IMM_POISON);
	break;
    case RACE_GIANT:
	break;
    case RACE_TROLL:
	SET_BIT(affected_by, AFF_INFRAVISION);
	SET_BIT(affected_by, AFF_REGENERATE);
	SET_BIT(immune, IMM_POISON);
	SET_BIT(resist, IMM_COLD);
	SET_BIT(susc, IMM_ACID);
	SET_BIT(susc, IMM_FIRE);
	break;
    case RACE_ORC:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_GOBLIN:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_DRAGON:
	SET_BIT(affected_by, AFF_TRUE_SIGHT);
	SET_BIT(affected_by, AFF_FLYING);
	AddWeaponsImmunities(this, IMM_NONMAG);
	SET_BIT(resist, IMM_CHARM);
	SET_BIT(immune, IMM_POISON);
	SET_BIT(susc, IMM_SLEEP);
	break;
    case RACE_GHOST:
	weight = number(1, 5);
	SET_BIT(resist, IMM_SLASH);
	SET_BIT(resist, IMM_PIERCE);
	// NOTE: Fall through
    case RACE_UNDEAD:
	SET_BIT(immune, IMM_DRAIN);
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(immune, IMM_HOLD);
	SET_BIT(immune, IMM_CHARM);
	SET_BIT(immune, IMM_SHIFT); 
	SET_BIT(immune, IMM_PSIONIC);
	/* SET_BIT(immune, IMM_SONIC); no reason so removed */
	AddWeaponsImmunities(this, IMM_NONMAG);
	SET_BIT(affected_by, AFF_SENSE_LIFE);
	SET_BIT(affected_by, AFF_TRUE_SIGHT);
	SET_BIT(susc, IMM_FIRE);
	break;
    case RACE_UNDERWORLD:
    case RACE_HEAVEN:
    case RACE_PLANAR:
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(immune, IMM_CHARM);
	SET_BIT(immune, IMM_DRAIN);
	SET_BIT(resist, IMM_SHIFT);
	AddWeaponsImmunities(this, IMM_NONMAG | IMM_PLUS1);
	break;
    case RACE_DROW:
	SET_BIT(affected_by, AFF_INFRAVISION);
	SET_BIT(affected_by, AFF_DETECT_INVISIBLE);
	SET_BIT(affected_by, AFF_SENSE_LIFE);
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(immune, IMM_CHARM);
	break;
    case RACE_GOLEM:
	if(GET_MAX_LEVEL(this) > 15) 
	{
	    SET_BIT(resist, IMM_CHARM);
	    SET_BIT(resist, IMM_HOLD);
	    SET_BIT(resist, IMM_SLEEP);
	    SET_BIT(resist, IMM_FIRE);
	    SET_BIT(resist, IMM_COLD);
	    SET_BIT(resist, IMM_ENERGY);
	    SET_BIT(resist, IMM_ELEC);
	    SET_BIT(resist, IMM_ACID);
	}
	SET_BIT(immune, IMM_PSIONIC);
	AddWeaponsImmunities(this, IMM_NONMAG);
	break;
    case RACE_ENFAN:
	SET_BIT(affected_by, AFF_DETECT_INVISIBLE);
	break;
    case RACE_MINOTAUR:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_CYCLOPS:
	break;
    case RACE_MINDFLAYER:
	if(GET_MAX_LEVEL(this) >= 25)
	    SET_BIT(affected_by, AFF_ILLUSION);
	AddWeaponsImmunities(this, IMM_NONMAG);
	SET_BIT(immune, IMM_CHARM);
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(affected_by, AFF_TRUE_SIGHT);
	break;
    case RACE_GARGOYLE:
	SET_BIT(resist, IMM_PIERCE);
	AddWeaponsImmunities(this, IMM_NONMAG);
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_SKEXIE:
	SET_BIT(affected_by, AFF_FLYING);
	SET_BIT(susc, IMM_FIRE);
	break;
    case RACE_TROGLODYTE:
	SET_BIT(affected_by, AFF_WATERBREATH);
	if(number(1,3) == 1)
	    SET_BIT(affected_by, AFF_HIDE);
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_GNOLL:
	break;
    case RACE_SLIME:
	SET_BIT(immune, IMM_BLUNT);
	SET_BIT(immune, IMM_PIERCE);
	SET_BIT(resist, IMM_SLASH);
	SET_BIT(immune, IMM_CHARM);
	SET_BIT(immune, IMM_SLEEP);
	SET_BIT(immune, IMM_SHIFT);
	SET_BIT(immune, IMM_PSIONIC);
	SET_BIT(resist, IMM_HOLD);
	break;
    case RACE_QUICKLING:
	SET_BIT(affected_by, AFF_DODGE);
	SET_BIT(immune, IMM_HOLD);
	break;
    case RACE_TYTAN:
	SET_BIT(affected_by, AFF_REGENERATE);
	break;
    case RACE_KOBOLD:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_RODENT:
	SET_BIT(affected_by, AFF_INFRAVISION);
	break;
    case RACE_TREANT:
	SET_BIT(affected_by, AFF_SENSE_LIFE);
	SET_BIT(susc, IMM_FIRE);
	AddWeaponsImmunities(this, IMM_NONMAG | IMM_PLUS1);
	break;
    case RACE_HALFOGRE:
	SET_BIT(affected_by, AFF_REGENERATE);
	SET_BIT(affected_by, AFF_TRUE_SIGHT);
	SET_BIT(resist, IMM_PIERCE);
	SET_BIT(resist, IMM_SLASH);
	break;  

    default:
	break;
    }
}

/* This function is entirely dependent upon the item file. If the item
file is changed such that vnums change or weapons are added, this function
needs to be updated. This is the hacked solution to our lack of individual
weapon types such as TYPE_LONG_SWORD. */

bool char_data::IsRacialWeapon(obj_data *weapon)
{

  int virt;

  virt = ObjVnum(weapon);
  

  switch(GET_RACE(this)) {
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
     return TRUE;
    if (GET_RACE(this) == RACE_DROW) 
      if(virt == 5102 || virt == 5103 || virt == 5104 || virt == 5106 ||
         virt == 5107 || virt == 5113) 
      return TRUE;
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
    return TRUE;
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
    return TRUE;
    break;
  default:
    return FALSE;
    break;
  }                     

  return FALSE;

}

char_data* real_character(char_data* ch)
{
    if(!ch)
	return NULL;
    
    while(ch && ch->orig)
	ch = FindChar(ch->orig);

    return ch;
}

char_data* curr_character(char_data* ch)
{
    if(!ch)
	return NULL;

    while(ch && ch->curr)
	ch = FindChar(ch->curr);

    return ch;
}

void set_descriptor(char_data* ch, descriptor_data* desc)
{
    ch->desc = desc;
}

