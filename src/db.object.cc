/*
*  $Author: egreen $
*  $Date: 1996/05/03 03:21:25 $
*  $Revision: 1.27 $
*/

#include "config.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "limits.h"
#include "race.h"
#include "opinion.h"
#include "hash.h"
#include "wizlist.h"
#include "utility.h"
#include "fight.h"
#include "act.h"
#include "occur.h"
#include "spec.h"
#include "cmdtab.h"
#include "spelltab.h"
#include "modify.h"
#include "recept.h"
#include "weather.h"
#include "spell_util.h"
#include "multiclass.h"
#include "constants.h"
#include "board.h"
#include "util_str.h"
#include "sound.h"
#include "util_mem.h"
#include "utils.h"

/* globals */
array_t object_list;
struct index_data *obj_index;	/* index table for object file     */
long obj_count=0;
long unique_obj=0;
long total_obc=0;
int count_objects = TRUE;
int top_of_objt = 10000;	/* top of object index table       */
FILE* obj_f;			/* obj prototypes                  */

/* forward declarations */
struct obj_data* read_object(int nr);
struct obj_data* parse_object(FILE* obj_f, int nr);
int obj_sound_timer(object_event* event, int now);

#define ITEM_WEAR_SHIELD     512
#define ITEM_WEAR_LIGHT	     65536

static OBJECT		next_id = 1;

#define MOB_HASH	16383
hash_header		obj_hash;

void boot_objects(const char* file)
{
    array_init(&object_list, 8196, 1024);
    
    init_hash_table(&obj_hash, 0, MOB_HASH);
    
    if (!(obj_f = fopen(file, "r")))	{
	perror(file);
	exit(0);
    }

    obj_index = generate_indices(obj_f, &top_of_objt, "object");

    for(int i = top_of_objt - 1 ; i >= 0 ; --i)
	if(obj_index[i].name)
	    unique_obj++;
}

/* create an object */
struct obj_data *create_object(void)
{
    struct obj_data* obj;

    CREATE(obj, struct obj_data, 1);
    clear_object(obj);

    obj_count++;
    
    return obj;
}

/* create a new instance of an object */
struct obj_data* make_object(int nr, int type)
{
    int rl;
    struct obj_data* obj;
    
    if(type == VIRTUAL)
    {
	if((rl = real_object(nr)) == -1)
	{
	    print_log("Object (V) %d does not exist in database.", nr);
	    return 0;
	}
    }
    else
	rl = nr;

    if((rl < 0) || (rl > top_of_objt))
	return NULL;
    
    if(!obj_index[rl].proto)
    {
	obj_index[rl].proto = read_object(rl);
	obj_count--;
    }
    
    if(obj_index[rl].proto)
	obj = clone_object((struct obj_data*) obj_index[rl].proto);
    else
	obj = 0;

    if(obj)
	obj_to_world(obj);

    return obj;
}

/* read an object from OBJ_FILE */
struct obj_data *read_object(int nr)
{
    fseek(obj_f, obj_index[nr].pos, 0);
    return parse_object(obj_f, nr);
}

#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("obj file", #fld, virt, (const char**) &ptr, &tmp)) \
	return 0; \
    fld = tmp; \
}

struct bit_fix
{
    FLAGS	oldbit;
    FLAGS	newbit;
};

void fix_bits(FLAGS* oP, FLAGS* nP, bit_fix* fix)
{
    FLAGS	o = *oP;
    FLAGS	n = *nP;
    
    while (o && fix->oldbit)
    {
	if(o & fix->oldbit)
	{
	    o &= ~fix->oldbit;
	    n |= fix->newbit;
	}
	fix++;
    }

    *oP = o;
    *nP = n;
}

// obsolete extra_flags moved to REST_ flags.  Definitions are moved
//	from structs.h to avoid confusion
#define ITEM_ANTI_GOOD     (1<<9) /* not usable by good people    */
#define ITEM_ANTI_EVIL     (1<<10) /* not usable by evil people    */
#define ITEM_ANTI_NEUTRAL  (1<<11) /* not usable by neutral people */
#define ITEM_ANTI_CLERIC   (1<<12)
#define ITEM_ANTI_MAGE     (1<<13)
#define ITEM_ANTI_THIEF    (1<<14)
#define ITEM_ANTI_FIGHTER  (1<<15)
#define ITEM_ANTI_PALADIN  (1<<17)
#define ITEM_ANTI_DRUID    (1<<18)
#define ITEM_ANTI_PSI      (1<<19)
#define ITEM_ANTI_RANGER   (1<<20)
#define ITEM_GREATER10	   (1<<21)
#define ITEM_GREATER20	   (1<<22)
#define ITEM_GREATER30	   (1<<23)
#define ITEM_GREATER40	   (1<<24)
#define ITEM_ANTI_SHIFTER  (1<<30)
#define ITEM_GREATER50     (1<<31)

void split_object_flags(struct obj_data* obj)
{
    bit_fix bits_fixed[] =
    {
#define FIX(name)	{ ITEM_##name, REST_##name }
	FIX(ANTI_GOOD),
	FIX(ANTI_EVIL),
	FIX(ANTI_NEUTRAL),
	FIX(ANTI_CLERIC),
	FIX(ANTI_MAGE),
	FIX(ANTI_THIEF),
	{ ITEM_ANTI_FIGHTER, REST_ANTI_WARRIOR },
	FIX(ANTI_PALADIN),
	FIX(ANTI_DRUID),
	FIX(ANTI_PSI),
	FIX(ANTI_RANGER),
	FIX(GREATER10),
	FIX(GREATER20),
	FIX(GREATER30),
	FIX(GREATER40),
	FIX(GREATER50),
	{ 0, 0 }
    };
    
    fix_bits(&obj->extra_flags, &obj->rest_flags, bits_fixed);
}

dword kludge_rest_flags(dword r)
{
    if(!(r & CLASS_MASK))	// if no restrictions punt
	return r;

    // if item is restricted to old classes, but not to new classes,
    //	assume it needs kludging
    if(r & (CLASS_MAGIC_USER | CLASS_CLERIC | CLASS_WARRIOR | CLASS_THIEF) &&
       !(r & (CLASS_PALADIN | CLASS_DRUID | CLASS_PSI | CLASS_RANGER)))
    {
	if(r & CLASS_MAGIC_USER)
	    r |= CLASS_PSI;
	if(r & CLASS_CLERIC)
	    r |= CLASS_DRUID;
	if(r & CLASS_WARRIOR)
	    r |= CLASS_PALADIN | CLASS_RANGER;
    }

    // for now we always kludge shifter bits
    if(r & CLASS_WARRIOR)
	r |= CLASS_SHIFTER;

    return r;
}

struct obj_data* parse_object(FILE* obj_f, int nr)
{
    struct obj_data *obj;
    long bc;
    char buf[256];
    char* ptr;
    struct extra_descr_data *new_descr;
    int aff_cnt;
    int virt;

    obj = create_object();
    bc = sizeof(struct obj_data);
    
    virt = virt_object(nr);
    
    /* *** string data *** */
  
    obj->name = ss_fread(obj_f);
    if (*OBJ_NAME(obj)) {
	bc += strlen(OBJ_NAME(obj));
    }
    obj->short_description = ss_fread(obj_f);
    if (*OBJ_SHORT(obj))
	bc += strlen(OBJ_SHORT(obj));
    obj->description = ss_fread(obj_f);
    if (*OBJ_DESC(obj))
	bc += strlen(OBJ_DESC(obj));
    obj->action_description = ss_fread(obj_f);
    if (*OBJ_ACTION(obj))
	bc += strlen(OBJ_ACTION(obj));
  
    /* *** numeric data *** */
  
    ptr = fgets(buf, sizeof(buf), obj_f);
    GETN(obj->type_flag);
    GETN(obj->extra_flags);
    GETN(obj->wear_flags);
    if(obj->wear_flags & (ITEM_WEAR_SHIELD | ITEM_WEAR_LIGHT))
	obj->wear_flags |= ITEM_WEAR_OFFHAND;
    while(*ptr && isspace(*ptr))
	ptr++;
    if(isdigit(*ptr))		// if rest flags is already there, use 'em
    {
	GETN(obj->rest_flags);
    }
    else
    {
	obj->rest_flags = 0;
	split_object_flags(obj); // otherwise, concoct from old flags
    }

    obj->rest_flags = kludge_rest_flags(obj->rest_flags);
    
    ptr = fgets(buf, sizeof(buf), obj_f);
    GETN(obj->value[0]);
    GETN(obj->value[1]);
    GETN(obj->value[2]);
    GETN(obj->value[3]);
    
    ptr = fgets(buf, sizeof(buf), obj_f);
    GETN(obj->weight);
    GETN(obj->cost);
    GETN(obj->cost_per_day);
    
    /* *** extra descriptions *** */
    
    obj->ex_description = 0;
    
    aff_cnt = 0;
    while((ptr = fgets(buf, sizeof(buf), obj_f)) &&
	  (*ptr != '#') && (*ptr != '$'))
    {
	switch(*ptr)
	{
	case 'E':
	    CREATE(new_descr, struct extra_descr_data, 1);
	    bc += sizeof(struct extra_descr_data);
	    new_descr->keyword = ss_fread(obj_f);
	    bc += ss_length(new_descr->keyword);
	    new_descr->description = ss_fread(obj_f);
	    bc += ss_length(new_descr->description);
	    new_descr->next = obj->ex_description;
	    obj->ex_description = new_descr;
	    break;
	    
	case 'A':
	    ptr = fgets(buf, sizeof(buf), obj_f);
	    GETN(obj->affected[aff_cnt].location);
	    GETN(obj->affected[aff_cnt].modifier);
	    aff_cnt++;
	    break;
	    
	case 'P':		// assign special proc
	    fgets(buf, sizeof(buf), obj_f);
	    if((ptr = strrchr(buf, '\n')) != 0)
		*ptr = 0;
	    if(!AddObjProc(obj, buf))
		print_log("obj %d has unknown proc: %s", virt, buf);
	    break;

	case 'L':
	    ptr = fgets(buf, sizeof(buf), obj_f);
	    GETN(obj->level);
	    break;
	    
	default:
	    log_syntax("obj file", virt, "Expected 'E' or 'A'", ptr);
	    break;
	}
    }
    
    while(aff_cnt < MAX_OBJ_AFFECT)
    {
	obj->affected[aff_cnt].location = APPLY_NONE;
	obj->affected[aff_cnt++].modifier = 0;
    }
    
    obj->in_room = NOWHERE;
    obj->next_content = 0;
    obj->carried_by = 0;
    obj->equipped_by = 0;
    obj->eq_pos = -1;
    obj->in_obj = 0;
    obj->contains = 0;
    obj->item_number = nr;	
    obj->cont_weight = 0;

    if(obj->type_flag == ITEM_LIGHT && obj->value[3] == 0)
	obj->value[3] = 100;
    
#if BYTE_COUNT
    fprintf(stderr, "Object [%d] uses %d bytes\n", obj_index[nr].virt, bc);
#endif
    total_obc += bc;
    return (obj);  
}

/* make an exact duplicate of an object */
struct obj_data* clone_object(struct obj_data* obj)
{
    struct obj_data* clone;
    struct extra_descr_data* descr;
    int i;
    
    clone = create_object();

    /* copy important information */
    clone->item_number = obj->item_number;
    for(i = 0 ; i < 4 ; ++i)
	clone->value[i] = obj->value[i];
    clone->type_flag = obj->type_flag;
    clone->wear_flags = obj->wear_flags;
    clone->extra_flags = obj->extra_flags;
    clone->rest_flags = obj->rest_flags;
    clone->weight = obj->weight;
    clone->cont_weight = obj->cont_weight;
    clone->cost = obj->cost;
    clone->cost_per_day = obj->cost_per_day;
    clone->timer = obj->timer;
    clone->level = obj->level;
    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	clone->affected[i] = obj->affected[i];
    
    /* it's nowhere yet */
    clone->in_room = NOWHERE;
    clone->carried_by = 0;
    clone->eq_pos = -1;
    clone->in_obj = 0;
    clone->contains = 0;
    clone->next_content = 0;
    
    /* copy strings */
    clone->name = ss_share(obj->name);
    clone->description = ss_share(obj->description);
    clone->short_description = ss_share(obj->short_description);
    clone->action_description = ss_share(obj->action_description);

    /* null out res stuff */
    clone->char_vnum = 0;
    clone->char_name = 0;
    
    /* fix extra descriptions, if any */
    clone->ex_description = 0;
    for(descr = obj->ex_description ; descr ; descr = descr->next)
    {
	struct extra_descr_data* new_descr;
	
	CREATE(new_descr, struct extra_descr_data, 1);
	new_descr->keyword = ss_share(descr->keyword);
	new_descr->description = ss_share(descr->description);
	new_descr->next = clone->ex_description;
	clone->ex_description = new_descr;
    }

    /* copy the special procs */
    SpecialProc** dest = &clone->specials;
    for(SpecialProc* p = obj->specials ; p ; p = p->next)
    {
	SpecialProc* n;
	
	CREATE(n, SpecialProc, 1);
	*n = *p;
	
	*dest = n;
	dest = &n->next;
    }
    *dest = 0;
    
    return clone;
}

/* release memory allocated for an obj struct */
void free_obj(struct obj_data *obj)
{
    struct extra_descr_data *ptr, *next_one;

    obj_count--;
    
    ss_free(obj->name);
    ss_free(obj->description);
    ss_free(obj->short_description);
    ss_free(obj->action_description);

    for(ptr = obj->ex_description ; ptr ; ptr = next_one)
    {
	next_one = ptr->next;
	ss_free(ptr->keyword);
	ss_free(ptr->description);
	FREE(ptr);
    }

    ss_free(obj->char_name);

    /* make sure no dangling event pointers */
    event_cancel(obj->sound_timer, 1);
    event_cancel(obj->corpse_timer, 1);

    /* free the special proc structures */
    while(SpecialProc* proc = obj->specials)
    {
	obj->specials = proc->next;
	FREE(proc);
    }
    
    FREE(obj);
}

/* complete clear out an object */
void clear_object(struct obj_data *obj)
{
    memset(obj, '\0', sizeof(struct obj_data));

    obj->item_number = -1;
    obj->in_room = NOWHERE;
    obj->eq_pos = -1;
}


/* returns the real number of the object with given virtual number */
int real_object(int virt)
{
#if 0
    int bot, top, mid;

    bot = 0;
    top = top_of_objt;

    /* perform binary search on obj-table */
    for (;;)
    {
	mid = (bot + top) / 2;

	if ((obj_index + mid)->virt == virt)
	    return(mid);
	if (bot > top)
	    return(-1);
	if ((obj_index + mid)->virt > virt)
	    top = mid - 1;
	else
	    bot = mid + 1;
    }
#else
    return (virt >= 0 && virt < top_of_objt && obj_index[virt].name) ? virt : -1;
#endif
}

int virt_object(int real)
{
    return (real >= 0 && real < top_of_objt && obj_index[real].name) ? real : -1;
}
    
int UnderLimit(int rnum, int most, int init)
{
    if(most == ONCE_PER_REBOOT)
    {
      	if(obj_index[rnum].limit == ONCE_PER_REBOOT)
	    return (!number(0, 9));

	return obj_index[rnum].number < obj_index[rnum].limit;
    }
    else
	return obj_index[rnum].number < most;
}

int ObjVnum( struct obj_data *o)
{
  if (o->item_number >= 0)
      return(virt_object(o->item_number));
  return(-1);
}

/* Extract an object from the world */
void count_spirit(struct obj_data* obj)
{
    if(obj->type_flag == ITEM_CONTAINER &&
       obj->value[3] &&
       !strncmp(ss_data(obj->name), "corpse ", 7) &&
       obj->char_vnum)
    {
	int			rm = room_of_object(obj);
	struct room_data*	rp = real_roomp(rm);
	mob_death*		md;
	
	if(rp)
	{
	    for(md = rp->deaths ; md ; md = md->next)
		if(md->mob == obj->char_vnum)
		    break;
	    
	    if(!md)
	    {
		CREATE(md, mob_death, 1);
		md->next = rp->deaths;
		rp->deaths = md;
		md->mob = obj->char_vnum;
		md->count = 1;
	    }
	    else
		md->count++;
	}
    }
}

void extract_obj(struct obj_data *obj)
{
    struct obj_data *temp1, *temp2;

    count_spirit(obj);
    
    obj_from_world(obj);
    
    if(obj->in_room != NOWHERE)
	obj_from_room(obj);
    else if(obj->carried_by)
	obj_from_char(obj);
    else if (obj->equipped_by) {
	if (obj->eq_pos > -1) {
	    /*
	     **  set players equipment slot to 0; that will avoid the garbage items.
	     */
	    obj->equipped_by->equipment[(int) obj->eq_pos] = 0;
      
	} else {
	    log("Extract on equipped item in slot -1 on:");
	    log(GET_NAME(obj->equipped_by));
	    log(OBJ_NAME(obj));
	    return;
	}
    } else if(obj->in_obj)	{
	temp1 = obj->in_obj;
	if(temp1->contains == obj) /* head of list */
	    temp1->contains = obj->next_content;
	else		{
	    for( temp2 = temp1->contains ;
		temp2 && (temp2->next_content != obj);
		temp2 = temp2->next_content );
      
	    if(temp2) {
		temp2->next_content =
		    obj->next_content; 
	    }
	}
    }
  
    for( ; obj->contains; extract_obj(obj->contains)); 
    /* leaves nothing ! */
  
    free_obj(obj);
}

struct obj_data *create_money( int amount )
{
    struct obj_data *obj;
    struct extra_descr_data *new_descr;
    char buf[80];
  
    if(amount<=0) {
	log("ERROR: Try to create negative money.");
	exit(1);
    }
  
    obj = create_object();
    CREATE(new_descr, struct extra_descr_data, 1);
  
    if(amount==1){
	ss_free(obj->name);
	ss_free(obj->short_description);
	ss_free(obj->description);
	obj->name = ss_make("coin gold");
	obj->short_description = ss_make("a gold coin");
	obj->description = ss_make("One miserable gold coin.");
      
	new_descr->keyword = ss_make("coin gold");
	new_descr->description = ss_make("One miserable gold coin.");
    } else {
	ss_free(obj->name);
	ss_free(obj->short_description);
	ss_free(obj->description);
	obj->name = ss_make("coins gold");
	obj->short_description = ss_make("gold coins");
	obj->description = ss_make("A pile of gold coins.");
      
	new_descr->keyword = ss_make("coins gold");
	if(amount<10) {
	    sprintf(buf,"There is %d coins.",amount);
	    new_descr->description = ss_make(buf);
	} 
	else if (amount<100) {
	    sprintf(buf,"There is about %d coins",10*(amount/10));
	    new_descr->description = ss_make(buf);
	}
	else if (amount<1000) {
	    sprintf(buf,"It looks like something round %d coins",100*(amount/100));
	    new_descr->description = ss_make(buf);
	}
	else if (amount<100000) {
	    sprintf(buf,"You guess there is %d coins",1000*((amount/1000)+ number(0,(amount/1000))));
	    new_descr->description = ss_make(buf);
	}
	else 
	    new_descr->description = ss_make("There are A LOT of coins");
    }
  
    new_descr->next = 0;
    obj->ex_description = new_descr;
  
    obj->type_flag = ITEM_MONEY;
    obj->wear_flags = ITEM_TAKE;
    obj->value[0] = amount;
    obj->cost = amount;
    obj->item_number = -1;
  
    obj_to_world(obj);
  
    return(obj);
}

int obj_sound_timer(object_event* event, int)
{
    struct obj_data* j = event->object;
    int room;
    
    if(!number(0,5))
    {
	if (j->carried_by)
	    room = j->carried_by->in_room;
	else if (j->equipped_by)
	    room = j->equipped_by->in_room;
	else if (j->in_room != NOWHERE)
	    room = j->in_room;
	else
	    room = room_of_object(j);
	/*
	 *  broadcast to room
	 */
	  
	if (OBJ_ACTION(j))
	    MakeNoise(room, OBJ_ACTION(j), OBJ_ACTION(j));
    }

    event_queue_pulse((event_t*) event,
		      next_pulse(j->value[0]),
		      (event_func) obj_sound_timer,
		      NULL);
    
    return 1;
}

int getFreeAffSlot( struct obj_data *obj)
{
  int i;

  for (i=0; i < MAX_OBJ_AFFECT; i++)
    if (obj->affected[i].location == APPLY_NONE)
      return(i);

  slog("Error in getFreeAffSlot");
  return(-1); /* do a check for -1 when returning from the call */
  /* abort(); */
}

void purge_objects(void)
{
    int			i;
    struct obj_data*	obj;
    
    EACH_OBJECT(iter, obj)
    {
	fprintf(stderr, "Undeleted object: %s\n", OBJ_NAME(obj));
	extract_obj(obj);
    }
    END_AITER(iter);

    for(i = 0 ; i <= top_of_objt ; ++i)
    {
	if(obj_index[i].proto)
	    free_obj((struct obj_data*) obj_index[i].proto);
    }
    
    kill_index(obj_index, top_of_objt);

    array_kill(&object_list);
}

struct obj_data*	FindObject(OBJECT id)
{
    return id ? (struct obj_data*) hash_find(&obj_hash, id) : 0;
}


void obj_to_world(struct obj_data* obj)
{
    char		buf[256];

    array_insert(&object_list, obj);

    obj->myIdent = next_id++;
    hash_enter(&obj_hash, obj->myIdent, obj);
	
    if((ITEM_TYPE(obj) == ITEM_AUDIO) && obj->value[0])
    {
	object_event*	event;
	int			when = next_pulse(number(1, obj->value[0]));
	    
	CREATE(event, object_event, 1);
	event->object = obj;

	sprintf(buf, "object sound %s", OBJ_NAME(obj));
	obj->sound_timer = event_queue_pulse((event_t*) event,
					     when,
					     (event_func) obj_sound_timer,
					     buf);
    }

    if(ITEM_TYPE(obj) == ITEM_CONTAINER && obj->value[0] == 1)
    {
	object_event*	event;
	extern int corpse_timer(object_event* event, long now);
	    
	CREATE(event, object_event, 1);
	event->object = obj;

	if(strncmp(ss_data(obj->name), "corpse ", 7))
	    sprintf(buf, "head %s", OBJ_NAME(obj));
	else
	    sprintf(buf, "corpse %s", OBJ_NAME(obj));
	obj->corpse_timer = event_queue_pulse((event_t*) event,
					      next_pulse(PULSE_PER_MUD_HOUR),
					      (event_func) corpse_timer,
					      buf);
    }
	   
    if(obj->item_number > 0)
    {
	if(count_objects)
	    obj_index[obj->item_number].number++;
    }

    OccurToObj(obj, 0, occurCreate, 0, NULL);
}

void obj_from_world(struct obj_data* obj)
{
    OccurToObj(obj, 0, occurDelete, 0, NULL);
    
    array_delete(&object_list, obj);

    hash_remove(&obj_hash, obj->myIdent);
    
    if(obj->corpse_timer)
	event_cancel(obj->corpse_timer, 1);
    obj->corpse_timer = 0;
    
    if(obj->sound_timer)
	event_cancel(obj->sound_timer, 1);
    obj->sound_timer = 0;
    
    if(count_objects && (obj->item_number > 0))
	obj_index[obj->item_number].number--;
}
