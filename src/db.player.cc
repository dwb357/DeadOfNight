/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: egreen $
*  $Date: 1996/05/05 02:16:05 $
*  $Revision: 1.41 $
 */


#include "config.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif
#include <assert.h>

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
#include "opinion.h"
#include "track.h"
#include "actor.h"
#include "util_mem.h"
#include "utils.h"
#include "timers.h"
#include "periodic.h"

#define PLAYER_VERSION		6
#define TANNED_GEAR_WEAPON      6648
#define BOWYERY_WEAPON          6657
#define FLETCHERY_ARROW         6659
#define PROMPT_DELAY		3

static long file_version;
int player_count = 0;

char wizlist[MAX_STRING_LENGTH*2];    /* the wizlist */

/* forward declarations */
void clear_char(struct char_data *ch);
DIR* open_sub_dir(char* path, char sub);
char *ClassTitles(struct char_data *ch, char* buf);
struct obj_data* object_from_data(struct char_data* ch, struct obj_data* tmpl);

int putint(uqword number, int bytes, FILE* fp);
int getint(uqword* number, int bytes, FILE* fp);

void SetRacialAttribs ( struct char_data *ch);

/* object mapping stuff */
typedef struct
{
    struct obj_data**	objects;
    int			count;
    int			max;
} object_map;

object_map* new_object_map(void);
void kill_object_map(object_map* map);
int map_add_object(object_map* map, struct obj_data* obj);
void map_add_ident(object_map* map, int index, struct obj_data* obj);
struct obj_data* map_map_ident(object_map* map, int index);

#define GOD_FLAGS	(PLR_NOHASSLE|PLR_STEALTH)

/*************************************************************************
*  stuff related to the save/load player system
*********************************************************************** */


/* release memory allocated for a char struct */
void free_char(struct char_data *ch)
{
    struct obj_data* obj;
    struct affected_type* aff;
    
    int i;

    assert(!RIDDEN(ch) &&
	   !MOUNTED(ch) &&
	   !ch->followers &&
	   !ch->master);
    
    ss_free(ch->title);
    ss_free(ch->long_descr);
    ss_free(ch->description);
    ss_free(ch->sounds);
    ss_free(ch->distant_snds);

    FreeHates(ch);
    FreeFears(ch);

    if(ch->aliases)
    {
	for(i = 0; i < MAX_ALIAS_SAVE; i++)
	{
	    if(ch->aliases->pattern[i])
		FREE(ch->aliases->pattern[i]);
	    if(ch->aliases->alias[i])
		FREE(ch->aliases->alias[i]);
	}
	FREE(ch->aliases->pattern[MAX_ALIAS_SAVE]);
	FREE(ch->aliases);
    }

    if(ch->skills)
	FREE(ch->skills);

    if(ch->hostname)
	FREE(ch->hostname);

    if(ch->pwd)
	FREE(ch->pwd);

    while((obj = ch->carrying) != 0)
	extract_obj(obj);

    for(i = 0 ; i < MAX_WEAR ; ++i)
	if((obj = ch->equipment[i]) != 0)
	    extract_obj(obj);

    while((aff = ch->affected) != 0)
	affect_remove(ch, aff);

    /* kill the tracking information */
    if(ch->hunt_info)	path_kill(ch->hunt_info);
    
    /* leave this for last for error messages */
    ss_free(ch->name);
    ss_free(ch->short_descr);

    /* make sure we don't leave events dangling around */
    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	if(ch->timers[i])
	{
	    event_cancel(ch->timers[i], 1);
	    ch->timers[i] = 0;
	}
    
    /* free the special proc structures */
    while(SpecialProc* proc = ch->specials)
    {
	ch->specials = proc->next;
	FREE(proc);
    }
    
    FREE(ch);
}

/* clear some of the the working variables of a char */
void reset_char(struct char_data *ch)
{
    int i;
  
    for (i = 0; i < MAX_WEAR; i++) /* Initializing */
	ch->equipment[i] = 0;
  
    ch->followers = 0;
    ch->master = 0;
    ch->carrying = 0;
  
    ch->immune = 0;
    ch->M_immune = 0;
    ch->susc = 0;
    ch->mult_att = 0;
  
    if (!GET_RACE(ch))
	GET_RACE(ch) = RACE_HUMAN;
    ch->affected_by = 0;

    SetClassAttribs(ch);
    
    /* If the amount of intrinsic class affects and the like goes up
       much more, we may want to set them all in a function to make things
       neater. -Rob */   

    SetRacialAttribs(ch);    /* This sets intrinsic attributes - Rob */

    for (i=0;i<=MAX_CLASS;i++) {
	if (GET_LEVEL(ch, i) > MAX_LEVEL) {
	    GET_LEVEL(ch,i) = MAX_LEVEL;
	}
    }

    if (GET_TRUST(ch) > MAX_TRUST)
      ch->trust = 0;
    
    ch->hatefield = 0;
    ch->fearfield = 0;
    ch->hates.clist = 0;
    ch->fears.clist = 0;
  
    /* AC adjustment */
    GET_AC(ch) = 200;
    GET_AC(ch) += dex_app[GET_DEX(ch)].defensive;
    if (GET_AC(ch) > 200)
	GET_AC(ch) = 200;
    for(i = 0 ; i < 5 ; ++i)
	ch->apply_saving_throw[i] = 0;
    
    GET_HITROLL(ch)=0;
    GET_DAMROLL(ch)=0;
  
    ch->next_in_room = 0;
    ch->fighting = 0;
    ch->position = POSITION_STANDING;
    ch->default_pos = POSITION_STANDING;
    ch->carry_weight = 0;
    ch->carry_items = 0;

    ch->damnodice=1;
    ch->damsizedice=2;

    ch->binding=0;
    ch->binded_by=0;

    path_kill(ch->hunt_info);
    ch->hunt_info = 0;
    
    if (GET_HIT(ch) <= 0)
	GET_HIT(ch) = 1;
    if (GET_MOVE(ch) <= 0)
	GET_MOVE(ch) = 1;
    if (GET_MANA(ch) <= 0)
	GET_MANA(ch) = 1;

    /*  ch->max_mana = 0; */
    ch->max_move = 0;
  
    if (IS_IMMORTAL(ch)) {
	GET_BANK(ch) = 0;
	GET_GOLD(ch) = 100000;
    }

    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	ch->timers[0] = 0;
}

/* clear ALL the working variables of a char and do NOT free any space alloc'ed*/
void clear_char(struct char_data *ch)
{
    memset(ch, '\0', sizeof(struct char_data));

    ch->in_room = NOWHERE;
    ch->was_in_room = NOWHERE;
    ch->position = POSITION_STANDING;
    ch->default_pos = POSITION_STANDING;
    GET_AC(ch) = 200;		/* Basic Armor */
    ch->prompt_delay = PROMPT_DELAY;
    ch->attack_type = TYPE_HIT;
}

void clear_aliases(struct char_data *ch)
{
    int i;

    CREATE(ch->aliases, struct alias_data, 1);
    for(i = 0; i < MAX_ALIAS_SAVE; i++)
    {
	ch->aliases->pattern[i] = str_dup("!");
	ch->aliases->alias[i]   = NULL;
    }
    ch->aliases->pattern[MAX_ALIAS_SAVE] = str_dup("\n");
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

int putsstring(const sstring_t* string, FILE* fp)
{
    size_t len;
    
    if(!string)
	return putbyte(0, fp);

    len = ss_length(string);

    if(len > 254)
	return (putbyte(255, fp) ||
		putword(len, fp) ||
		fwrite(ss_data(string), sizeof(char), len, fp) != len);
    else
	return (putbyte(len, fp) ||
		(fwrite(ss_data(string), sizeof(char), len, fp) != len));
}

int getsstring(sstring_t** string, FILE* fp)
{
    uword	len;
    unsigned char data;
    sstring_t*	str;

    if(*string)
	ss_free(*string);
    
    if(getbyte(&data, fp))
	return 1;

    if (data == 0)
    {
	*string = NULL;
	return 0;
    }
    
    if(file_version > 5 && data == 255)
    {
	if(getword(&len, fp))
	    return 1;
    }
    else
	len = data;
    
    str = ss_empty(len);
    
    if(fread(ss_data(str), 1, len, fp) != len)
	return 1;

    *string = str;
    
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

int putabilities(struct char_ability_data* abil, FILE* fp)
{
    return (putbyte(abil->str, fp) ||
	    putbyte(abil->intel, fp) ||
	    putbyte(abil->wis, fp) ||
	    putbyte(abil->dex, fp) ||
	    putbyte(abil->con, fp));
}

int getabilities(struct char_ability_data* abil, FILE* fp)
{
  int ret;
  
  ret = (getbyte(&abil->str, fp) ||
	 getbyte(&abil->intel, fp) ||
	 getbyte(&abil->wis, fp) ||
	 getbyte(&abil->dex, fp) ||
	 getbyte(&abil->con, fp));

  return ret;
}

int putskills(struct char_skill_data *p, FILE* fp)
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

int getskills(struct char_data* ch, FILE* fp)
{
    int			i, check, x;
    word		size;
    struct char_skill_data *p = ch->skills;
    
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

    if(spell_count && !IS_GOD(ch))
    {
	for(i = 0, p = ch->skills ; i < MAX_SKILLS ; ++i, ++p)
	{
	    struct spell_info*	info;
	    int			max;
	    
	    if(spell_count > 0)
	    {
		if((info = spell_by_number(i)) != 0)
		{
		    max = (info->targets & TAR_SKILL) ? MaxSkill : MaxSpell;
		    max -= RacialLearnModifier(ch);
		    if(p->learned > max)
		    {
			print_log("%s skill has illegal value: %s (%d)",
				  GET_IDENT(ch), info->name, p->learned);
			p->learned = max;
		    }
		}
		else if(p->learned)
		{
		    print_log("%s knows non-existent skill: %d, %d",
			      GET_IDENT(ch), i, p->learned);
		    p->learned = 0;
		}

		if (info && p->learned) {
		    for (x=0, check=FALSE; x<=MAX_LEVEL_IND && !check; x++) {
			if (info->min_level[x] <= MAX_LEVEL &&
			    GET_LEVEL(ch, x) > 0)
			    check=TRUE;
		    }
		    if (!check) {
			print_log("%s has skill outside of class: %s",
				  GET_IDENT(ch), info->name);
			p->learned=0;
		    }
		}
	    }
	    
	}
    }	    

    return 0;
}

int putaffects(struct affected_type *aff, FILE* fp)
{
    for(; aff ; aff = aff->next)
    {
	if(aff->mana_cost)		/* don't save mana costing spells */
	    continue;
	
	if(putbyte(1, fp) ||
	   putword(aff->type, fp) ||
	   putword(aff->duration, fp) ||
	   putdword(aff->modifier, fp) ||
	   putbyte(aff->location, fp) ||
	   putdword(aff->bitvector, fp))
	    return 1;
    }
    return putbyte(0, fp);
}

int getaffects(struct char_data* ch, FILE* fp)
{
    struct affected_type	aff;
    ubyte valid;
    
    while(1)
    {
	if(getbyte(&valid, fp))
	    return 1;

	if(!valid)
	    return 0;

	if(getword(&aff.type, fp) ||
	   getword(&aff.duration, fp) ||
	   getdword(&aff.modifier, fp) ||
	   getbyte(&aff.location, fp) ||
	   getdword(&aff.bitvector, fp))
	    return 1;

	aff.mana_cost = 0;
	aff.caster = 0;
	aff.save_bonus = 0;
	aff.expire_proc_pointer = 0;
	
	affect_to_char(ch, &aff, NULL);
    }
}

int putobject(struct obj_data* obj, int pos, int own,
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
	   putword(me, fp))
	    return 1;

	for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	{
	    if(putword(obj->affected[i].location, fp) ||
	       putdword(obj->affected[i].modifier, fp))
		return 1;
	}

	if(obj->contains && putobject(obj->contains, -1, me, map, fp))
	    return 1;

    }

    if(obj->next_content && putobject(obj->next_content, -1, own, map, fp))
	return 1;
    
    return 0;
}

extern void split_object_flags(struct obj_data* obj);

int getobject(struct obj_data** objP, struct obj_data* cont,
	      object_map* map, struct char_data* ch, FILE* fp)
{
    int i;
    struct obj_data* obj;
    short pos, own, me;
    dword weight;
    struct obj_data tmpl;
    
    memset(&tmpl, 0, sizeof(tmpl));
    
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
       getsstring(&tmpl.name, fp) ||
       getsstring(&tmpl.short_description, fp) ||
       getsstring(&tmpl.description, fp) ||
       getsstring(&tmpl.action_description, fp) ||
       getword(&pos, fp) ||
       getword(&own, fp) ||
       getword(&me, fp))
	return 1;

    if(file_version < 2)
	split_object_flags(&tmpl);
    
    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
    {
	if(getword(&tmpl.affected[i].location, fp) ||
	   getdword(&tmpl.affected[i].modifier, fp))
	    return 1;
    }

    if(!tmpl.name)
	tmpl.name = ss_make("Miscellaneous trash");
    if(!tmpl.short_description)
	tmpl.short_description = ss_make("Some trash that should be pitched");
    if(!tmpl.description)
	tmpl.description =
	    ss_make("If a god sees this, confiscate it immediately\n");

    obj = object_from_data(ch, &tmpl);
    
    ss_free(tmpl.name);
    ss_free(tmpl.short_description);
    ss_free(tmpl.description);
    if(tmpl.action_description)
	ss_free(tmpl.action_description);
    
    obj->eq_pos = -1;
    obj->next_content = 0;
    obj->contains = 0;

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

int putobjects(struct char_data* ch, FILE* fp)
{
    int i;
    object_map*	map;
    dword start, end;

    start = ftell(fp);
    
    putword(0, fp);
    
    map = new_object_map();
    
    for(i = 0 ; i < MAX_WEAR ; ++i)
    {
	if(ch->equipment[i])
	    if(putobject(ch->equipment[i], i, 0, map, fp))
	    {
		kill_object_map(map);
		return 1;
	    }
    }

    if(ch->carrying)
	if(putobject(ch->carrying, -1, 0, map, fp))
	{
	    kill_object_map(map);
	    return 1;
	}

    end = ftell(fp);
    fseek(fp, start, 0);
    
    putword(map->count, fp);

    fseek(fp, end, 0);
    
    kill_object_map(map);

    return 0;
}

int getobjects(struct char_data* ch, FILE* fp)
{
    object_map*	map;
    short	count;
    short	i;
    struct obj_data* obj;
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

 
int putaliases(struct char_data* ch, FILE* fp)
{
    int	i, cnt = 0;
    
    if(ch->aliases)
	for(i = 0 ; i < MAX_ALIAS_SAVE ; ++i)
	    if(ch->aliases->pattern[cnt] &&
	       strcmp(ch->aliases->pattern[cnt], "!"))
		cnt++;

    if(putbyte(cnt, fp))
	return 1;
    
    if(cnt)
	for(i = 0 ; i < MAX_ALIAS_SAVE ; ++i)
	{
	    if(ch->aliases->pattern[cnt] &&
	       strcmp(ch->aliases->pattern[i], "!"))
	    {
		if(putstring(ch->aliases->pattern[i], fp) ||
		   putstring(ch->aliases->alias[i], fp))
		    return 1;
	    }
	}

    return 0;
}

int getaliases(struct char_data* ch, FILE* fp)
{
    int i;
    unsigned char cnt;

    if(getbyte(&cnt, fp))
	return 1;

    if(!ch->aliases)
	clear_aliases(ch);
    
    if(cnt > MAX_ALIAS_SAVE)
    {
	fprintf(stderr, "%s: Too many aliases restored: %d\n",
		GET_REAL_NAME(ch), cnt);
	cnt = MAX_ALIAS_SAVE;
    }
    
    for(i = 0 ; i < cnt ; ++i)
    {
	if(ch->aliases->pattern[i])
	    FREE(ch->aliases->pattern[i]);
	if(ch->aliases->alias[i])
	    FREE(ch->aliases->alias[i]);
	if(getstring(&ch->aliases->pattern[i], fp) ||
	   getstring(&ch->aliases->alias[i], fp))
	    return 1;
	if(!ch->aliases->pattern[i])
	    ch->aliases->pattern[i] = str_dup("!");
    }
    
    return 0;
}

/* new single file code */
int write_player(struct char_data* ch, FILE* fp)
{
    int	now, i, status;
    struct affected_type* af;
    struct obj_data* char_eq[MAX_WEAR];
    dword directory_off = 0, player_off = 0, objects_off, aliases_off;
    
    now = time(0);
    ch->played += (now - ch->logon);
    ch->logon = now;

    /* unwear everything to avoid misleading saves.  Otherwise
       we could wind up with things doubling effect */
    for(i=0; i<MAX_WEAR; i++) {
	if (ch->equipment[i])
	    char_eq[i] = unequip_char(ch, i);
	else
	    char_eq[i] = 0;
    }

    /* likewise, remove all spell affects */
    /* subtract effect of the spell or the effect will be doubled */
    for(af = ch->affected ; af ; af = af->next)
	affect_modify(ch, af->location, af->modifier, af->bitvector, FALSE);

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
    if(putdword(ch->rent_cost, fp) || /* place holder for rent per day */
       putsstring(ch->name, fp) ||
       putsstring(ch->short_descr, fp) ||
       putsstring(ch->description, fp) ||
       putsstring(ch->title, fp) ||
       putbytearray(ch->talks, MAX_TONGUE, fp) ||
       putstring(ch->pwd, fp) ||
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
       putbyte(ch->max_level, fp) ||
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
       putstring(ch->prompt, fp) ||
       putdword(ch->channels, fp) ||
       putstring(ch->hostname, fp) ||
       putbyte(ch->res_info.valid, fp) ||
       (ch->res_info.valid &&
	(putbyte(ch->res_info.clss, fp) ||
	 putbyte(ch->res_info.level, fp) ||
	 putdword(ch->res_info.exp, fp))) ||
       putdword(ch->motd, fp) ||
       putword(ch->c_alignment, fp) ||
       putword(ch->prompt_delay, fp)
       )
	status = 10;

 wrapup:
    /* restore the affects */
    for(af = ch->affected ; af ; af = af->next)
	affect_modify(ch, af->location, af->modifier, af->bitvector, TRUE);

    /* and the equipment */
    for(i=0; i<MAX_WEAR; i++)
    {
	if (char_eq[i])
	    raw_equip(ch, char_eq[i], i);
    }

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

int read_player(struct char_data* ch, FILE* fp, int flags)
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

  ch->file_version = file_version;
    
  if(flags & READ_PLAYER)
  {
    reset_char(ch);
    
    if(fseek(fp, player_off, 0))
      return 9;

    ch->in_room = 0;

    if(getdword(&ch->rent_cost, fp) || /* important to leave this first */
       getsstring(&ch->name, fp) ||
       getsstring(&ch->short_descr, fp) ||
       getsstring(&ch->description, fp) ||
       getsstring(&ch->title, fp) ||
       getbytearray(ch->talks, MAX_TONGUE, fp) ||
       getstring(&ch->pwd, fp) ||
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
       getbyte(&ch->max_level, fp) ||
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
       getstring(&ch->prompt, fp) ||
       getdword(&ch->channels, fp) ||
       getstring(&ch->hostname, fp) ||
       getbyte(&ch->res_info.valid, fp) ||
       (ch->res_info.valid &&
	(getbyte(&ch->res_info.clss, fp) ||
	 getbyte(&ch->res_info.level, fp) ||
	 getdword(&ch->res_info.exp, fp))) ||
       getdword(&ch->motd, fp) ||
       getword(&ch->c_alignment, fp) ||
       getword(&ch->prompt_delay, fp)
       )
      return 10;

    if(!IS_GOD(ch))
      ch->flags &= ~GOD_FLAGS;

    ch->affected_by &= ~AFF_MEDITATE;

    SetRacialAttribs(ch);
    SetClassAttribs(ch);
  }

  if(flags & READ_ALIASES)
  {
    if(fseek(fp, aliases_off, 0))
      return 13;

    if(getaliases(ch, fp))
      return 14;
  }
    
  if(flags & READ_OBJECTS)
  {
      if(fseek(fp, objects_off, 0))
	  return 11;

      if(!(flags & READ_DO_COUNT))
	  count_objects = FALSE;
	
      if(getobjects(ch, fp))
	  return 12;

      count_objects = TRUE;
  }

  if(ferror(fp))
    status = 15;

  update_speed(ch);
  
  return status;
}

	 /* generate index table for the player file */
#define GODS_PER_LEVEL 20
static struct wiz_info
{
    char* title;
    int number;
    char* members[GODS_PER_LEVEL];
}
wizards[] = 
{
    {	"Immortal" 	},
    {	"Creator" 	},
    {	"Saint" 	},
    {	"Demi-God" 	},
    {	"Lesser God" 	},
    {	"God" 		},
    {	"Greater God" 	},
    {	"Lord" 		},
    {	"Implementor" 	},
    {	"Supreme Taco" 	},
    {	0		}
};

void boot_players(const char* dir)
{
    struct char_data* ch;
    PlayerDir* pd;
    struct wiz_info* ptr;
    char buf[256];
    char* p;
    int i, max;
    int count_by_version[PLAYER_VERSION + 1];
    
    for(i = 0 ; i <= PLAYER_VERSION ; ++i)
	count_by_version[i] = 0;
    
    if(!(pd = OpenPlayers(dir)))
    {
	perror(dir);
	exit(1);
    }

    while((ch = ReadPlayer(pd, READ_ALL | READ_DO_COUNT)) != 0)
    {
	BEGIN_ACTOR(ch)
	{
	    player_count++;
	    count_by_version[file_version]++;
	
	    if(IS_GOD(ch))
	    {
		char*	line;
		ptr = wizards + GET_TRUST(ch);
		sprintf(buf, "%s %s\n\r", GET_NAME(ch), GET_TITLE(ch));
		line = str_dup(buf);
		mm_perm(line, 1);
		ptr->members[ptr->number++] = line;
	    }
	    else
		add_char_to_hero_list(ch);

	    extract_char(ch);

	    array_collapse(&object_list);
	}
	END_ACTOR;
    }
    
    ClosePlayers(pd);

    for(i = 0 ; i < PLAYER_VERSION + 1 ; ++i)
	if(count_by_version[i])
	{
	    print_log("Version %d player files: %d",
		      i, count_by_version[i]);
	}
    
    for(p = wizlist, ptr = &wizards[MAX_TRUST] ;
	ptr >= wizards ; ptr--)
    {
	if(ptr->number > 0)
	{
	    sprintf(p, "\n\r");
	    p += 2;

	    sprintf(buf, "%s%s (%d) [%d]\n\r",
		    ptr->title, (ptr->number > 1) ? "s" : "",
		    (ptr - wizards), ptr->number);
	    center(p, buf, 78);
	    p += strlen(p);

	    for(i = 0 ; i < ptr->number ; ++i)
	    {
		center(p, ptr->members[i], 78);
		p += strlen(p);
	    }
	}
    }

    strcpy(p, "\n\r");
    p += 2;
    
    max = 0;
    for(i = 0; i <= 9; i++)
	max += wizards[i].number;

    sprintf(buf, "Total Immortals: %d\n\r", max);
    center(p, buf, 78);
    p += strlen(p);

    strcpy(p, "\n\r");
    p += 2;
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

struct char_data* ReadPlayer(PlayerDir* pd, int flags)
{
    struct char_data* 	ch = 0;
    struct direct*	dir;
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
	
	sprintf(buf, "%s/%c/%s", pd->dirName, pd->subdir, dir->d_name);
	
	if(!(fp = fopen(buf, "r")))
	{
	    perror(buf);
	    continue;
	}

	setvbuf(fp, 0, _IOFBF, 8196);
	
	CREATE(ch, struct char_data, 1);
	clear_char(ch);
	clear_aliases(ch);
	SpaceForSkills(ch);
	
	status = read_player(ch, fp, flags);

	fclose(fp);
	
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
    
    sprintf(buf, "%s/%c", path, sub);
    if(!(dd = opendir(buf)))
	perror(buf);
    return dd;
}

void SpaceForSkills(struct char_data *ch)
{
    /*
      create space for the skills for some mobile or character.
      */

    if(spell_count < MAX_SKILLS)
	CREATE(ch->skills, struct char_skill_data, MAX_SKILLS);
    else
	CREATE(ch->skills, struct char_skill_data, spell_count + 1);
}

void set_title(struct char_data *ch)
{
    char buf[256], buf2[256];
  
    sprintf(buf, "the %s %s", GET_RACE_NAME(ch), ClassTitles(ch, buf2));
  
    ss_free(ch->title);
    ch->title = ss_make(buf);
}

char *ClassTitles(struct char_data *ch, char* buf)
{
    int i, count=0;

    buf[0] = 0;
    
    for (i = 0; i <= MAX_LEVEL_IND; i++) {
	if (GET_LEVEL(ch, i)) {
	    count++;
	    if (count > 1) {
		sprintf(buf + strlen(buf), "/%s", pc_class_types[i]);
	    } else {
		strcpy(buf, pc_class_types[i]);
	    }
	}
    }
    return(buf);
}

/* Gain maximum in various points */
void advance_level(struct char_data *ch, int clss)
{
    int add_hp, i;
  
    GET_LEVEL(ch, clss) += 1;

    if(GET_LEVEL(ch, clss) > GET_HIGH_LEVEL(ch, clss))
    {
	GET_HIGH_LEVEL(ch, clss) = GET_LEVEL(ch, clss);
	
	add_hp = con_app[GET_CON(ch)].hitp;

	switch(clss) {
    
	case MAGE_LEVEL_IND: 
	case PSI_LEVEL_IND:
	    {
		if (GET_LEVEL(ch, clss) < 25)
		    add_hp += number(3, 6);
		else
		    add_hp += 2;
	    }
	    break;
    
	case CLERIC_LEVEL_IND:
	case DRUID_LEVEL_IND:
	    {
		if (GET_LEVEL(ch, clss) < 25)
		    add_hp += number(3, 9);
		else
		    add_hp += 3;
	    }
	    break;
    
	case THIEF_LEVEL_IND : 
	    {
		if (GET_LEVEL(ch, clss) < 25)
		    add_hp += number(3,10);
		else
		    add_hp += 2;
	    }
	    break;
    
	case WARRIOR_LEVEL_IND : 
	    {
		if (GET_LEVEL(ch, clss) < 25)
		    add_hp += number(3,16);
		else
		    add_hp += 4;
	    }
	    break;

	case PALADIN_LEVEL_IND : 
	case RANGER_LEVEL_IND :
        case SHIFTER_LEVEL_IND :
	    {
		if(GET_LEVEL(ch, clss) < 25)
		    add_hp += number(3,12);
		else
		    add_hp += 4;			      
	    }
	    break;
	}

	add_hp /= HowManyClasses(ch);

	ch->max_hit += MAX(1, add_hp);

	if (ch->spells_to_learn < 110)
	    ch->spells_to_learn += MAX(2, wis_app[GET_WIS(ch)].bonus);
  
    }

    GET_MAX_LEVEL(ch) = GetMaxLevel(ch);
    add_char_to_hero_list(ch);
    
    if (IS_GOD(ch))
	for (i = 0; i < 3; i++)
	    ch->conditions[i] = -1;

    update_speed(ch);
}

object_map* new_object_map(void)
{
    object_map*		map;

    CREATE(map, object_map, 1);

    map->max = MAX_OBJ_SAVE;
    map->count = 0;
    CREATE(map->objects, struct obj_data*, map->max);

    return map;
}

void kill_object_map(object_map* map)
{
    FREE(map->objects);
    FREE(map);
}

int map_add_object(object_map* map, struct obj_data* obj)
{
    if(map->count >= map->max)
    {
	map->max += MAX_OBJ_SAVE;
	RECREATE(map->objects, struct obj_data*, map->max);
    }

    map->objects[map->count] = obj;

    return map->count++;
}

void map_add_ident(object_map* map, int index, struct obj_data* obj)
{
    if(index >= map->max)
    {
	map->max = index + MAX_OBJ_SAVE;
	RECREATE(map->objects, struct obj_data*, map->max);
    }

    map->objects[index] = obj;

    if(index > map->count)
	map->count = index;
}

struct obj_data* map_map_ident(object_map* map, int index)
{
    if(index >= map->count)
	return 0;

    return map->objects[index];
}

#define UPDATE_STRING(sa, sb)	\
if(!ss_match(sa, sb, 1))	\
{				\
    ss_free(sa);		\
    sa = ss_share(sb);		\
}
   
struct obj_data* object_from_data(struct char_data* ch, struct obj_data* tmpl)
{
  struct obj_data* obj = 0;
  
  if((tmpl->item_number < 0) ||
     !(obj = make_object(tmpl->item_number, VIRTUAL)))
  {
    obj = clone_object(tmpl);
    obj->item_number = -1;
    array_insert(&object_list, obj);
    print_log("%s: Made %s from whole cloth!",
	    GET_IDENT(ch), OBJ_NAME(obj));
  }

  UPDATE_STRING(obj->name, tmpl->name);
  UPDATE_STRING(obj->description, tmpl->description);
  UPDATE_STRING(obj->short_description, tmpl->short_description);
  UPDATE_STRING(obj->action_description, tmpl->action_description);

  /* if the old one and the new one aren't the same type, punt it all */
  if(tmpl->type_flag != obj->type_flag)
  {
    print_log("%s: Object changed type?  %s",
	      GET_IDENT(ch), OBJ_NAME(obj));
    return obj;
  }
  
  if(tmpl->level)
      obj->level = tmpl->level;
  
  /* if the old one isn't cursed, assume remove curse has been
     cast and remove it from the new one too */
  if(!IS_SET(tmpl->extra_flags, ITEM_NODROP))
    REMOVE_BIT(obj->extra_flags, ITEM_NODROP);

  switch(obj->type_flag)
  {
  case ITEM_WEAPON:
    obj->value[0]=tmpl->value[0];

    if(ObjVnum(obj) != TANNED_GEAR_WEAPON)
    /* maintain damage */
    obj->value[2] = MIN(obj->value[2],
				  tmpl->value[2]);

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
    obj->value[0] = MIN(obj->value[0],
				  tmpl->value[0]);
    obj->value[1] = MIN(obj->value[1],
                                  tmpl->value[1]);
    break;

  case ITEM_STAFF:
  case ITEM_WAND:
    /* wand and staff charges */
    obj->value[2] = MIN(obj->value[2],
				  tmpl->value[2]);
    break;

  case ITEM_LIGHT:
    /* remaining light duration */
    obj->value[2] = tmpl->value[2];
    break;
    
  case ITEM_MISSILE:
  case ITEM_FIREWEAPON:
    if (ObjVnum(obj) == BOWYERY_WEAPON  ||
        ObjVnum(obj) == FLETCHERY_ARROW) {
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
  }

  return obj;
}

int RacialAttackType ( struct char_data *ch)
{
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

void SetClassAttribs(struct char_data* ch)
{
    if (HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) > 20)
        if (!IS_AFFECTED(ch, AFF_SENSE_AURA))
            SET_BIT(ch->affected_by, AFF_SENSE_AURA);

    if (HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) < 25)
        SET_BIT(ch->immune, IMM_FEAR);
    else if(HasClass(ch, CLASS_PALADIN) && GET_MAX_LEVEL(ch) >= 25)
        SET_BIT(ch->M_immune, IMM_FEAR);
}

void SetRacialAttribs ( struct char_data *ch)
{
    if(IS_PC(ch) && !ch->skills)
	SpaceForSkills(ch);
	
    switch(GET_RACE(ch)) {
    case RACE_ELF:
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->M_immune, IMM_CHARM);
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	if (IS_PC(ch) && HasClass(ch, CLASS_RANGER) && 
	    ch->skills[SKILL_ARCHERY].learned == 0) 
	    ch->skills[SKILL_ARCHERY].learned = 10;
	break;
    case RACE_DWARF:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	SET_BIT(ch->immune, IMM_POISON);
	break;
    case RACE_HOBBIT:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	SET_BIT(ch->immune, IMM_POISON);
	if (IS_PC(ch) && HasClass(ch, CLASS_THIEF) &&
	    ch->skills[SKILL_THROW].learned == 0)
	    ch->skills[SKILL_THROW].learned = 10;
	break;
    case RACE_GNOME:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_LYCANTH:
	if (IS_NPC(ch))
	    SET_BIT(ch->M_immune, IMM_NONMAG);
	break;
    case RACE_HALFELF:
	SET_BIT(ch->immune, IMM_SLEEP);
	SET_BIT(ch->immune, IMM_CHARM);
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_HALFORC:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	if(IS_PC(ch) && HasClass(ch, CLASS_THIEF) &&
	   ch->skills[SKILL_BACKSTAB].learned == 0)
	    ch->skills[SKILL_BACKSTAB].learned = 20;
	break;
    case RACE_REPTILE:
	SET_BIT(ch->immune, IMM_FIRE);
	SET_BIT(ch->susc, IMM_COLD);
	break;
    case RACE_INSECT:
	SET_BIT(ch->affected_by, AFF_FLYING);
	SET_BIT(ch->immune, IMM_CHARM);
	break;
    case RACE_AVIAN:
	SET_BIT(ch->affected_by, AFF_FLYING);
	break;
    case RACE_MARINE:
	SET_BIT(ch->affected_by, AFF_WATERBREATH);
	break;
    case RACE_AMPHIBIAN:
	SET_BIT(ch->affected_by, AFF_WATERBREATH);
	break;
    case RACE_FLORA:
	SET_BIT(ch->susc, IMM_FIRE);
	ch->max_move -= 50;
	break;
    case RACE_ELEMENTAL:
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->M_immune, IMM_PLUS1);
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_OGRE:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	SET_BIT(ch->immune, IMM_POISON);
	break;
    case RACE_GIANT:
	break;
    case RACE_TROLL:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	SET_BIT(ch->affected_by, AFF_REGENERATE);
	SET_BIT(ch->M_immune, IMM_POISON);
	SET_BIT(ch->immune, IMM_COLD);
	SET_BIT(ch->susc, IMM_ACID);
	SET_BIT(ch->susc, IMM_FIRE);
	break;
    case RACE_ORC:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_GOBLIN:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_DRAGON:
	SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
	SET_BIT(ch->affected_by, AFF_FLYING);
	SET_BIT(ch->immune, IMM_NONMAG);
	SET_BIT(ch->immune, IMM_CHARM);
	SET_BIT(ch->M_immune, IMM_POISON);
	SET_BIT(ch->susc, IMM_SLEEP);
	break;
    case RACE_UNDEAD:
	SET_BIT(ch->M_immune, IMM_DRAIN);
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->M_immune, IMM_HOLD);
	SET_BIT(ch->immune, IMM_NONMAG);
	SET_BIT(ch->affected_by, AFF_SENSE_LIFE);
	SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
	SET_BIT(ch->susc, IMM_FIRE);
	break;
    case RACE_UNDERWORLD:
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->M_immune, IMM_CHARM);
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->M_immune, IMM_DRAIN);
	SET_BIT(ch->immune, IMM_PLUS1);
	break;
    case RACE_GHOST:
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->M_immune, IMM_DRAIN);
	SET_BIT(ch->M_immune, IMM_PLUS1);
	SET_BIT(ch->immune, IMM_SLASH);
	SET_BIT(ch->immune, IMM_PIERCE);
	ch->weight = number(1, 5);
	break;
    case RACE_DROW:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	SET_BIT(ch->affected_by, AFF_DETECT_INVISIBLE);
	SET_BIT(ch->affected_by, AFF_SENSE_LIFE);
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->M_immune, IMM_CHARM);
	break;
    case RACE_GOLEM:
	if(GET_MAX_LEVEL(ch) > 15) 
	{
	    SET_BIT(ch->immune, IMM_CHARM);
	    SET_BIT(ch->immune, IMM_HOLD);
	    SET_BIT(ch->immune, IMM_SLEEP);
	    SET_BIT(ch->immune, IMM_NONMAG);
	    SET_BIT(ch->immune, IMM_FIRE);
	    SET_BIT(ch->immune, IMM_COLD);
	    SET_BIT(ch->immune, IMM_ENERGY);
	    SET_BIT(ch->immune, IMM_ELEC);
	    SET_BIT(ch->immune, IMM_ACID);
	}
	break;
    case RACE_ENFAN:
	SET_BIT(ch->affected_by, AFF_DETECT_INVISIBLE);
	break;
    case RACE_MINOTAUR:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_CYCLOPS:
	break;
    case RACE_MINDFLAYER:
	if(GET_MAX_LEVEL(ch) >= 25)
	    SET_BIT(ch->affected_by, AFF_ILLUSION);
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->M_immune, IMM_CHARM);
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
	break;
    case RACE_GARGOYLE:
	SET_BIT(ch->immune, IMM_PIERCE);
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_SKEXIE:
	SET_BIT(ch->affected_by, AFF_FLYING);
	SET_BIT(ch->susc, IMM_FIRE);
	break;
    case RACE_TROGLODYTE:
	SET_BIT(ch->affected_by, AFF_WATERBREATH);
	if(number(1,3) == 1)
	    SET_BIT(ch->affected_by, AFF_HIDE);
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_GNOLL:
	break;
    case RACE_SLIME:
	SET_BIT(ch->M_immune, IMM_BLUNT);
	SET_BIT(ch->M_immune, IMM_PIERCE);
	SET_BIT(ch->immune, IMM_SLASH);
	SET_BIT(ch->M_immune, IMM_CHARM);
	SET_BIT(ch->M_immune, IMM_SLEEP);
	SET_BIT(ch->immune, IMM_HOLD);
	break;
    case RACE_QUICKLING:
	SET_BIT(ch->affected_by, AFF_DODGE);
	SET_BIT(ch->M_immune, IMM_HOLD);
	break;
    case RACE_TYTAN:
	SET_BIT(ch->affected_by, AFF_REGENERATE);
	break;
    case RACE_KOBOLD:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_RODENT:
	SET_BIT(ch->affected_by, AFF_INFRAVISION);
	break;
    case RACE_TREANT:
	SET_BIT(ch->affected_by, AFF_SENSE_LIFE);
	SET_BIT(ch->susc, IMM_FIRE);
	SET_BIT(ch->M_immune, IMM_NONMAG);
	SET_BIT(ch->M_immune, IMM_PLUS1);
	break;
    case RACE_HALFOGRE:
	SET_BIT(ch->affected_by, AFF_REGENERATE);
	SET_BIT(ch->affected_by, AFF_TRUE_SIGHT);
	SET_BIT(ch->immune, IMM_PIERCE);
	SET_BIT(ch->immune, IMM_SLASH);
	break;  

    default:
	break;
    }
}

/* This function is entirely dependent upon the item file. If the item
file is changed such that vnums change or weapons are added, this function
needs to be updated. This is the hacked solution to our lack of individual
weapon types such as TYPE_LONG_SWORD. */

bool IsRacialWeapon(struct char_data *ch, struct obj_data *weapon)
{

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

}

int RacialLearnModifier(struct char_data *ch)
{
    int x=0;

  /* Assumes that we do not have multi classing */
    if(HowManyClasses(ch) > 1) 
      return(10);

    if(GET_CLASS(ch) >= CLASS_SHIFTER)
      return(0);
   
    if(GET_RACE(ch) > RACE_HALFORC)
      return(0);
 
    x = (race_app[ParseSingleClass(ch)][GET_RACE(ch)]);
    return(x);
}

struct char_data* real_character(struct char_data* ch)
{
    if(!ch)
	return NULL;
    
    while(ch->orig)
	ch = ch->orig;

    return ch;
}

struct char_data* curr_character(struct char_data* ch)
{
    if(!ch)
	return NULL;

    while(ch->curr)
	ch = ch->curr;

    return ch;
}

void set_descriptor(struct char_data* ch, struct descriptor_data* desc)
{
    ch->desc = desc;
}

