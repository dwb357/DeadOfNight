/*
*  $Author: dwb $
*  $Date: 1997/06/28 06:24:58 $
*  $Revision: 1.38.2.1 $
*/

#include "config.h"

#include <stdio.h>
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
#include "actor.h"

#include "CTaggedFile.h"
#include "CTaggedFactory.h"

/* globals */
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

#define ITEM_WEAR_SHIELD     512
#define ITEM_WEAR_LIGHT	     65536

DEFINE_CLASS(obj_data);

void boot_objects(const char* file)
{
    if (!(obj_f = fopen(file, "r")))	{
	perror(file);
	exit(0);
    }

    obj_index = generate_indices(obj_f, &top_of_objt, "object");

    for(int i = top_of_objt - 1 ; i >= 0 ; --i)
	if(obj_index[i].name)
	    unique_obj++;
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
	obj = new obj_data((struct obj_data*) obj_index[rl].proto);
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

    obj = new obj_data;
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
    obj->loader = 0;

    if(obj->type_flag == ITEM_LIGHT && obj->value[3] == 0)
	obj->value[3] = 100;
    
#if BYTE_COUNT
    fprintf(stderr, "Object [%d] uses %d bytes\n", obj_index[nr].virt, bc);
#endif
    total_obc += bc;
    return (obj);  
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


void object_iterate(obj_iterate_func func, void *cdata)
{
    register int i;

    for (i = 0; i <= top_of_objt; i++)
    {
	obj_data *temp;
  
	if ((temp = (obj_data *) obj_index[i].proto) != 0)
	    (func)(i, temp, cdata);
    }
}


int UnderLimit(int rnum, int most, int init)
{
    if(most == ONCE_PER_REBOOT)
    {
      	if(obj_index[rnum].limit == ONCE_PER_REBOOT)
	    return (number(0, 100) >= RANDOM_LOAD_PERCENT) ? 0 : 1;

	return obj_index[rnum].number < obj_index[rnum].limit;
    }
    else if(obj_index[rnum].number >= most)
	return ((most > 1) && (number(0, 100) < OVERLOAD_PERCENT)) ? 1 : 0;
    else
	return 1;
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
  
    delete obj;

    actor_died(obj);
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
  
    obj = new obj_data;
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


void obj_data::clear(void)
{
    myIdent = 0;
    item_number = -1;
    char_vnum = 0;
    for(int i = 0; i < 4; i++)
	value[i] = 0;
    type_flag = 0;
    eq_pos = -1;
    level = 0;
    wear_flags = 0;
    extra_flags = 0;
    weight = 0;
    cont_weight = 0;
    cost = 0;
    cost_per_day = 0;
    timer = 0;
    rest_flags = 0;
    
    in_room = NOWHERE;
    memset(affected, 0, sizeof(struct obj_affected_type) * MAX_OBJ_AFFECT);
    
    name = NULL;
    description = NULL;
    short_description = NULL;
    action_description = NULL;
    ex_description = NULL;
    loader = NULL;
    carried_by = NULL;
    equipped_by = NULL;
    
    in_obj = NULL;
    contains = NULL;
    
    next_content = NULL;
    char_name = NULL;
    corpse_timer = NULL;
    sound_timer = NULL;

    specials = NULL;
}


obj_data::obj_data(void)
    : MTaggedObject("obj_data", this)
{
    clear();
    
    obj_count++;
}

obj_data::obj_data(CTaggedFile* iFile)
    : MTaggedObject("obj_data", this)
{
    int		vnum;
    obj_data*	proto;
    
    clear();
    
    vnum = iFile->ReadNumber();
    if(vnum && (proto = make_object(vnum, VIRTUAL)) != 0)
    {
	CopyFields(proto);
	
	extract_obj(proto);
    }
    
    obj_count++;
}


obj_data::obj_data(obj_data *obj)
    : MTaggedObject("obj_data", this)
{
    clear();
    
    CopyFields(obj);

    obj_count++;
}

void obj_data::CopyFields(obj_data* obj)
{
    /* copy important information */
    item_number = obj->item_number;
    for(int i = 0 ; i < 4 ; ++i)
	value[i] = obj->value[i];
    type_flag = obj->type_flag;
    wear_flags = obj->wear_flags;
    extra_flags = obj->extra_flags;
    rest_flags = obj->rest_flags;
    weight = obj->weight;
    cont_weight = obj->cont_weight;
    cost = obj->cost;
    cost_per_day = obj->cost_per_day;
    timer = obj->timer;
    level = obj->level;
    for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	affected[i] = obj->affected[i];

    /* copy strings */
    ss_free(name);
    name = ss_share(obj->name);
    ss_free(description);
    description = ss_share(obj->description);
    ss_free(short_description);
    short_description = ss_share(obj->short_description);
    ss_free(action_description);
    action_description = ss_share(obj->action_description);
    ss_free(loader);
    loader = ss_share(obj->loader);
    
    /* fix extra descriptions, if any */
    for(extra_descr_data* descr = obj->ex_description ; 
	descr ; descr = descr->next)
    {
	struct extra_descr_data* new_descr;
	
	CREATE(new_descr, struct extra_descr_data, 1);
	new_descr->keyword = ss_share(descr->keyword);
	new_descr->description = ss_share(descr->description);
	new_descr->next = ex_description;
	ex_description = new_descr;
    }

    /* copy the special procs */
    SpecialProc** dest = &specials;
    for(SpecialProc* p = obj->specials ; p ; p = p->next)
    {
	SpecialProc* n;
	
	CREATE(n, SpecialProc, 1);
	*n = *p;
	
	*dest = n;
	dest = &n->next;
    }
    *dest = 0;
}


obj_data::~obj_data(void)
{
    struct extra_descr_data *ptr, *next_one;

    obj_count--;
    
    ss_free(name);
    ss_free(description);
    ss_free(short_description);
    ss_free(action_description);
    ss_free(loader);
    
    for(ptr = ex_description ; ptr ; ptr = next_one)
    {
	next_one = ptr->next;
	free_extra_descr(ptr);
    }

    ss_free(char_name);

    /* make sure no dangling event pointers */
    if(sound_timer)
	delete sound_timer;
    if(corpse_timer)
	delete corpse_timer;

    /* free the special proc structures */
    while(SpecialProc* proc = specials)
    {
	specials = proc->next;
	FREE(proc);
    }
}

int obj_data::SetField(const string& iField, CTaggedFile* iFile)
{
    if(iField == "type")
    {
	int		type = iFile->ReadNumber();
	if(type != type_flag)
	{
	    print_log("Object %s changed type\n", ss_data(name));
	}
	type_flag = type;
    }
    else if(iField == "name")
    {
	ss_free(name);
	name = ss_make(iFile->ReadString().c_str());
    }
    else if(iField == "description")
    {
	ss_free(description);
	description = ss_make(iFile->ReadString().c_str());
    }
    else if(iField == "short")
    {
	ss_free(short_description);
	short_description = ss_make(iFile->ReadString().c_str());
    }
    else if(iField == "action")
    {
	ss_free(action_description);
	action_description = ss_make(iFile->ReadString().c_str());
    }
    else if(iField == "loader")
    {
	ss_free(loader);
	loader = ss_make(iFile->ReadString().c_str());
    }
    else if(iField == "level")	level = iFile->ReadNumber();
    else if(iField == "wear")	wear_flags = iFile->ReadNumber();
    else if(iField == "extra")	extra_flags = iFile->ReadNumber();
    else if(iField == "values")	
    {
	for(int i = 0 ; i < 4 ; ++i)
	    value[i] = iFile->ReadNumber();
    }
    else if(iField == "eq_pos")		eq_pos = iFile->ReadNumber();
    else if(iField == "weight")		weight = iFile->ReadNumber();
    else if(iField == "contained")	cont_weight = iFile->ReadNumber();
    else if(iField == "cost")		cost = iFile->ReadNumber();
    else if(iField == "rent")		cost_per_day = iFile->ReadNumber();
    else if(iField == "timer")		timer = iFile->ReadNumber();
    else if(iField == "restrictions")	rest_flags = iFile->ReadNumber();
    else if(iField == "affect")
    {
	int	i;
	dword location = iFile->ReadNumber();
	dword modifier = iFile->ReadNumber();

	for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	{
	    if(affected[i].location == APPLY_NONE)
		break;
	    if(affected[i].location == location)
		break;
	}
	
	if(i >= MAX_OBJ_AFFECT)
	    print_log("saved object has too many affects");
	else
	{
	    affected[i].location = location;
	    affected[i].modifier = modifier;
	}
    }
    else if(iField == "special")
    {
	AddObjProc(this, iFile->ReadString().c_str());
    }
    else
	return 0;
    
    return 1;
}

void obj_data::WriteExtra(CTaggedFile& oFile)
{
    oFile << ' ' << item_number;
}

void obj_data::WriteFields(CTaggedFile& oFile)
{
    oFile << "type " << int(type_flag);
    oFile << "\nname ";
    oFile.WriteString(ss_data(name));
    if(description && *ss_data(description))
    {
	oFile << "\ndescription ";
	oFile.WriteString(ss_data(description));
    }
    if(short_description && *ss_data(short_description))
    {
	oFile << "\nshort ";
	oFile.WriteString(ss_data(short_description));
    }
    if(action_description && *ss_data(action_description))
    {
	oFile << "\naction ";
	oFile.WriteString(ss_data(action_description));
    }
    if(loader && *ss_data(loader))
    {
	oFile << "\nloader ";
	oFile.WriteString(ss_data(loader));
    }
    oFile << "\nlevel " << int(level);
    oFile << "\nwear " << int(wear_flags);
    oFile << "\nextra " << int(extra_flags);
    oFile << "\nvalues";
    for(int i = 0 ; i < 4 ; ++i)
	oFile << ' ' << value[i];
    oFile << "\neq_pos " << int(eq_pos);
    oFile << "\nweight " << weight;
    oFile << "\ncontained " << cont_weight;
    oFile << "\ncost " << cost;
    oFile << "\nrent " << cost_per_day;
    oFile << "\ntimer " << timer;
    oFile << "\nrestrictions " << rest_flags;
    
    for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	if(affected[i].location != APPLY_NONE)
	    oFile << "\naffect " << int(affected[i].location) <<
		' ' << affected[i].modifier;
    
    for(SpecialProc* proc = specials ; proc ; proc = proc->next)
	oFile << "\nspecial " << proc->name;
    
    oFile << '\n';
}

corpse_timer::corpse_timer(obj_data* object)
    : object_event(object, "corpse")
{
    object->corpse_timer = this;
}

corpse_timer::~corpse_timer(void)
{
    obj_data* c = obj();

    if(c)
	c->corpse_timer = 0;
}

void corpse_timer::requeue(void)
{
    queue(next_pulse(PULSE_PER_MUD_HOUR), TRUE);
}

void corpse_timer::process(int)
{
    struct obj_data* j = obj();

    if(--j->timer <= 0)
    {
	if (j->carried_by)
	    act("$p dissolves.", 
		FALSE, j->carried_by, j, 0, TO_CHAR);
	else if ((j->in_room != NOWHERE) && 
		 (real_roomp(j->in_room)->people))
	{
	    act("$p dissolves.",
		TRUE, real_roomp(j->in_room)->people, j, 0, TO_ROOM);
	    act("$p dissolves.",
		TRUE, real_roomp(j->in_room)->people, j, 0, TO_CHAR);
	}
	delete this;
	ObjFromCorpse(j);
    }
    else
    {
	requeue();
    }
}
