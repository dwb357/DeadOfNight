/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/28 00:52:56 $
*  $Revision: 1.75 $
*/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "race.h"
#include "opinion.h"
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
#include "util_num.h"

#include "CTaggedFile.h"
#include "CTaggedFactory.h"

/* globals */
index_table<obj_data*> obj_index;
long obj_count = 0;
long unique_obj = 0;
FILE *obj_f;			/* file containing mob prototypes  */
int count_objects = TRUE;

/* forward declarations */
obj_data* read_object(int nr);
obj_data* parse_object(FILE* obj_f, int nr);

#define ITEM_WEAR_SHIELD     512
#define ITEM_WEAR_LIGHT	     65536

DEFINE_CLASS(obj_data);

obj_data*       FindObject(GAMEDATA id) {
    return dynamic_cast<obj_data*>(game_data::FindGame(id));
}

void boot_objects(const char* file) {
    if (!(obj_f = fopen(file, "r"))) {
        perror(file);
        exit(0);
    }

    unique_obj = obj_index.generate(obj_f, "object");
}


/* create a new instance of an object */
obj_data* make_object(int nr, int type) {
    int rl;
    obj_data* obj;

    if(type == VIRTUAL) {
        if((rl = real_object(nr)) == -1) {
            print_log("Object (V) %d does not exist in database.", nr);
            return 0;
        }
    } else
        rl = nr;

    if((rl < 0) || (rl >= (int) obj_index.size()))
        return NULL;

    if(!obj_index[rl].proto) {
        obj_index[rl].proto = read_object(rl);
        obj_count--;
    }

    if(obj_index[rl].proto)
        obj = new obj_data(obj_index[rl].proto);
    else
        obj = 0;

    if(obj)
        obj_to_world(obj);

    return obj;
}

/* read an object from OBJ_FILE */
obj_data *read_object(int nr) {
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

class bit_fix {
public:
    FLAGS	oldbit;
    FLAGS	newbit;
};

void fix_bits(FLAGS* oP, FLAGS* nP, bit_fix* fix) {
    FLAGS	o = *oP;
    FLAGS	n = *nP;

    while (o && fix->oldbit) {
        if(o & fix->oldbit) {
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

void split_object_flags(obj_data* obj) {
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

dword kludge_rest_flags(dword r) {
    if(!(r & CLASS_MASK))	// if no restrictions punt
        return r;

    // if item is restricted to old classes, but not to new classes,
    //	assume it needs kludging
    if(r & (CLASS_MAGIC_USER | CLASS_CLERIC | CLASS_WARRIOR | CLASS_THIEF) &&
            !(r & (CLASS_PALADIN | CLASS_DRUID | CLASS_PSI | CLASS_RANGER))) {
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

obj_data* parse_object(FILE* obj_f, int nr) {
    obj_data *obj;
    char buf[256];
    char* ptr;
    extra_descr_data new_descr;
    int aff_cnt;
    int virt;

    obj = new obj_data();

    virt = virt_object(nr);

    /* *** string data *** */

    obj->name.fread(obj_f);
    obj->short_description.fread(obj_f);
    obj->description.fread(obj_f);
    obj->action_description.fread(obj_f);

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
    } else {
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

    aff_cnt = 0;
    while((ptr = fgets(buf, sizeof(buf), obj_f)) &&
            (*ptr != '#') && (*ptr != '$')) {
        switch(*ptr) {
        case 'E': {
                new_descr.keyword.fread(obj_f);
                new_descr.description.fread(obj_f);
                obj->ex_descriptions.push_back(new_descr);
                break;
            }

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
	    obj->auto_level = false;
            break;

        default:
            log_syntax("obj file", virt, "Expected 'E' or 'A'", ptr);
            break;
        }
    }

    while(aff_cnt < MAX_OBJ_AFFECT) {
        obj->affected[aff_cnt].location = APPLY_NONE;
        obj->affected[aff_cnt++].modifier = 0;
    }

    obj->in_room = NOWHERE;
    obj->carried_by = 0;
    obj->equipped_by = 0;
    obj->eq_pos = -1;
    obj->in_obj = 0;
    obj->item_number = nr;
    obj->cont_weight = 0;
    obj->loader = "";

    if(obj->type_flag == ITEM_LIGHT && obj->value[3] == 0)
        obj->value[3] = 100;

#if BYTE_COUNT

    fprintf(stderr, "Object [%d] uses %d bytes\n", obj_index[nr].virt, bc);
#endif

    return (obj);
}


/* returns the real number of the object with given virtual number */
int real_object(int virt) {
    return obj_index.vtor(virt);
}

int virt_object(int real) {
    return obj_index.rtov(real);
}


bool ObjectIterator::iterate(void)
{
    index_table<obj_data*>::iterator it;
    register int i;

    for(it = obj_index.begin(), i = 0  ; it != obj_index.end() ; ++it, ++i) 
    {
        obj_data *temp;
        if((temp = (*it).proto) != 0 && operator()(temp))
	    return true;
    }

    return false;
}


int UnderLimit(int rnum, int most, int init) {
    if(most == ONCE_PER_REBOOT) {
        if(obj_index[rnum].limit == ONCE_PER_REBOOT)
            return (number(0, 100) >= RANDOM_LOAD_PERCENT) ? 0 : 1;

        return obj_index[rnum].number < obj_index[rnum].limit;
    } else if(obj_index[rnum].number >= most)
        return ((most > 1) && (number(0, 100) < OVERLOAD_PERCENT)) ? 1 : 0;
    else
        return 1;
}

int ObjVnum(obj_data *o) {
    if (o->item_number >= 0)
        return(virt_object(o->item_number));
    return(-1);
}

/* Extract an object from the world */
void extract_obj(obj_data *obj) {
    if(obj!=FindObject(obj->Ident())) {
        print_log("%s is not in world, but is being extracted, bringing into world temporarily",OBJ_NAME(obj).c_str());
        obj_to_world(obj);
    }
    count_spirit(obj);

    char_data* carrier;
    obj_data* container;
    if(obj->in_room != NOWHERE)
        obj_from_room(obj);
    else if(obj->carried_by)
        obj_from_char(obj);
    else if ((carrier=FindChar(obj->equipped_by))) {
        if (obj->eq_pos > -1) {
            /*
             **  set players equipment slot to 0; that will avoid the garbage items.
             */
            carrier->equipment[(int) obj->eq_pos] = 0;

        } else {
            log("Extract on equipped item in slot -1 on:");
            log(GET_NAME(carrier).c_str());
            log(OBJ_NAME(obj).c_str());
            return;
        }
    } else if((container = FindObject(obj->in_obj)))	{
        container->contains.erase(obj->Ident());
    }
    obj_data* item;
    while(!obj->contains.empty())
        if ((item=FindObject(obj->contains.back())))
            extract_obj(item);
        else {
            print_log("Bad stuff happening with object contents in extratct_obj");
            obj->contains.pop_back();
        }
    affect_remove_all(obj);
    // put on the list to be deleted
    obj->kill();
    // do this last - bad karma otherwise.
    obj_from_world(obj);

    actor_died(obj);
}

obj_data *create_money(int amount ) {
    obj_data *obj;
    extra_descr_data new_descr;
    char buf[80];

    if(amount<=0) {
        log("ERROR: Try to create negative money.");
        exit(1);
    }

    obj = new obj_data;

    if(amount==1) {
        obj->name = "coin gold";
        obj->short_description = "a gold coin";
        obj->description = "One miserable gold coin.";

        new_descr.keyword = "coin gold";
        new_descr.description = "One miserable gold coin.";
    } else {
        obj->name = "coins gold";
        obj->short_description = "gold coins";
        obj->description = "A pile of gold coins.";

        new_descr.keyword = "coins gold";
        if(amount<10) {
            snprintf(buf,sizeof(buf),"There is %d coins.",amount);
            new_descr.description = buf;
        } else if (amount<100) {
            snprintf(buf,sizeof(buf),"There is about %d coins",10*(amount/10));
            new_descr.description = buf;
        } else if (amount<1000) {
            snprintf(buf,sizeof(buf),
                     "It looks like something round %d coins",100*(amount/100));
            new_descr.description = buf;
        } else if (amount<100000) {
            snprintf(buf,sizeof(buf),"You guess there is %d coins",1000*((amount/1000)+ number(0,(amount/1000))));
            new_descr.description = buf;
        } else
            new_descr.description = "There are A LOT of coins";
    }

    obj->ex_descriptions.push_back(new_descr);

    obj->type_flag = ITEM_MONEY;
    obj->wear_flags = ITEM_TAKE;
    obj->value[0] = amount;
    obj->cost = amount;
    obj->item_number = -1;
    obj->cost_per_day = amount;
    obj->weight = (amount + 99) / 100;

    obj_to_world(obj);

    return(obj);
}

int getFreeAffSlot(obj_data *obj) {
    int i;

    for (i=0; i < MAX_OBJ_AFFECT; i++)
        if (obj->affected[i].location == APPLY_NONE)
            return(i);

    slog("Error in getFreeAffSlot");
    return(-1); /* do a check for -1 when returning from the call */
    /* abort(); */
}



GAMEDATA obj_data::Ident(void) {
    return GlobalIdent();
}


void obj_data::clear(void) {

    item_number = -1;
    char_vnum = 0;
    for(int i = 0; i < 4; i++)
        value[i] = 0;
    type_flag = 0;
    eq_pos = -1;
    level = 0;
    auto_level = true;
    wear_flags = 0;
    extra_flags = 0;
    weight = 0;
    cont_weight = 0;
    cost = 0;
    cost_per_day = 0;
    timer = 0;
    rest_flags = 0;

    in_room = NOWHERE;
    memset(affected, 0, sizeof(obj_affected_type) * MAX_OBJ_AFFECT);

    name = "";
    description = "";
    short_description = "";
    action_description = "";
    loader = "";
    carried_by = 0;
    equipped_by = 0;

    in_obj = 0;

    char_name = "";
    corpse_timer = 0;
    sound_timer = 0;

}


obj_data::obj_data(bool stack)
        : game_data(stack),
	  MTaggedObject("obj_data", this) 
{
    clear();

    obj_count++;
}

obj_data::obj_data(CTaggedFile* iFile, bool stack)
        : game_data(stack),
MTaggedObject("obj_data", this) {
    int		vnum;
    obj_data*	proto;

    clear();

    vnum = iFile->ReadNumber();
    if(vnum && (proto = make_object(vnum, VIRTUAL)) != 0) {
        CopyFields(proto);

        extract_obj(proto);
    }

    obj_count++;
}


obj_data::obj_data(obj_data *obj, bool stack)
        : game_data(stack),
MTaggedObject("obj_data", this) {
    clear();

    CopyFields(obj);

    obj_count++;
}

void obj_data::CopyFields(obj_data* obj) {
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
    auto_level = obj->auto_level;

    for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
        affected[i] = obj->affected[i];

    /* copy strings */
    name = obj->name;
    description = obj->description;
    short_description = obj->short_description;
    action_description = obj->action_description;
    loader = obj->loader;

    // copy extra descriptions
    ex_descriptions = obj->ex_descriptions;

    for(unsigned int i=0;i< obj->specials.size();++i) {
        specials.push_back(SpecialProc(obj->specials[i]));

        SpecialProc* n=&specials.back();

        if(n->interest & interestClone)
            ((ObjOccurHandler) n->proc)(this, NULL, occurClone, 0, 0, n);
    }
}


obj_data::~obj_data(void) {
    obj_count--;


    if(sound_timer) {
        event_t* temp = FindTypedEvent(sound_timer, temp);
        if (temp)
            delete temp;
    }
    if(corpse_timer) {
        event_t* temp = FindTypedEvent(corpse_timer, temp);
        if (temp)
            delete temp;
    }

    /* free up memory */
    if(!specials.empty())
        OccurToObj(this, NULL, occurFree, 0, NULL);

    specials.erase(specials.begin(),specials.end());
}

int obj_data::SetField(const string& iField, CTaggedFile* iFile) {
    if(iField == "type") {
        int		type = iFile->ReadNumber();
        if(type != type_flag) {
            print_log("Object %s changed type", name.c_str());
        }
        type_flag = type;
    } else if(iField == "name")
        name = iFile->ReadString().c_str();
    else if(iField == "description")
        description = iFile->ReadString().c_str();
    else if(iField == "short")
        short_description = iFile->ReadString().c_str();
    else if(iField == "action")
        action_description = iFile->ReadString().c_str();
    else if(iField == "loader")
        loader = iFile->ReadString().c_str();
    else if(iField == "level")
        level = iFile->ReadNumber();
    else if(iField == "wear")
        wear_flags = iFile->ReadUnsigned();
    else if(iField == "extra")
        extra_flags = iFile->ReadUnsigned();
    else if(iField == "values") {
        for(int i = 0 ; i < 4 ; ++i)
            value[i] = iFile->ReadNumber();
    } else if(iField == "eq_pos")
        eq_pos = iFile->ReadNumber();
    else if(iField == "weight")
        weight = iFile->ReadNumber();
    else if(iField == "contained")
        cont_weight = iFile->ReadNumber();
    else if(iField == "cost")
        cost = iFile->ReadNumber();
    else if(iField == "rent")
        cost_per_day = iFile->ReadNumber();
    else if(iField == "timer")
        timer = iFile->ReadNumber();
    else if(iField == "restrictions")
        rest_flags = iFile->ReadUnsigned();
    else if(iField == "affect") {
        int	i;
        dword location = iFile->ReadNumber();
        dword modifier = iFile->ReadNumber();

        for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i) {
            if(affected[i].location == APPLY_NONE)
                break;
            if(affected[i].location == location)
                break;
        }

        if(i >= MAX_OBJ_AFFECT)
            print_log("saved object has too many affects");
        else {
            affected[i].location = location;
            affected[i].modifier = modifier;
        }
    } else if(iField == "special") {
        AddObjProc(this, iFile->ReadString().c_str());
    } else
        return 0;

    return 1;
}

void obj_data::WriteExtra(CTaggedFile& oFile) {
    oFile << ' ' << item_number;
}

void obj_data::WriteFields(CTaggedFile& oFile) {
    oFile << "type " << int(type_flag);
    oFile << "\nname ";
    oFile.WriteString(name);
    if(description.length()) {
        oFile << "\ndescription ";
        oFile.WriteString(description);
    }
    if(short_description.length()) {
        oFile << "\nshort ";
        oFile.WriteString(short_description);
    }
    if(action_description.length()) {
        oFile << "\naction ";
        oFile.WriteString(action_description);
    }
    if(loader.length()) {
        oFile << "\nloader ";
        oFile.WriteString(loader);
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

    for(unsigned int i=0;i< specials.size();++i) {
        oFile << "\nspecial ";
        oFile.WriteString(specials[i].name);
    }

    oFile << '\n';
}

void weight_change_object(obj_data *obj, int weight) 
{
    obj_data *tmp_obj;
    char_data *tmp_ch;

    obj->weight += weight;
    if(obj->weight < 1)
    {
	obj->weight = 1;
        print_log("Bad weight change on an object %s #%d #o%d",
		  obj->GetName(), ObjVnum(obj), obj->GlobalIdent());
    }

    if(NULL != (tmp_obj = FindObject(obj->in_obj)))
	contweight_change_object(tmp_obj, weight);
    else if(NULL != (tmp_ch = FindChar(obj->carried_by)))
    {
        IS_CARRYING_W(tmp_ch) += weight;
	if(IS_CARRYING_W(tmp_ch) < 0)
	{
	    print_log("Bad weight change on character %s.", 
		       GET_REAL_NAME(tmp_ch).c_str());
	    IS_CARRYING_W(tmp_ch) = 0;
	}
    }
}

void contweight_change_object(obj_data *obj, int weight) 
{
    obj_data *tmp_obj;
    char_data *tmp_ch;

    obj->cont_weight += weight;
    if(obj->cont_weight < 0)
    {
	obj->cont_weight = 0;
        print_log("Bad cont_weight change on an object %s #%d #o%d",
		  obj->GetName(), ObjVnum(obj), obj->GlobalIdent());
    }

    if(NULL != (tmp_obj = FindObject(obj->in_obj)))
	contweight_change_object(tmp_obj, weight);
    else if(NULL != (tmp_ch = FindChar(obj->carried_by)))
    {
        IS_CARRYING_W(tmp_ch) += weight;
	if(IS_CARRYING_W(tmp_ch) < 0)
	{
	    print_log("Bad contweight change on character %s.", 
		       GET_REAL_NAME(tmp_ch).c_str());
	    IS_CARRYING_W(tmp_ch) = 0;
	}
    }
}

obj_data* GetPrototypeObject(const obj_data* obj)
{
    if(obj->item_number >= 0 && obj->item_number < (int) obj_index.size())
	return dynamic_cast<obj_data*>(obj_index[obj->item_number].proto);
    else
	return NULL;
}

void SetObjectLevel(obj_data* obj, int level) 
{
    obj_data*	proto = GetPrototypeObject(obj);

    if(IS_SET(obj->rest_flags, REST_GREATER50))
	level = max(level, 50);
    else if(IS_SET(obj->rest_flags, REST_GREATER40))
        level = max(level, 40);
    else if(IS_SET(obj->rest_flags, REST_GREATER30))
        level = max(level, 30);
    else if(IS_SET(obj->rest_flags, REST_GREATER20))
        level = max(level, 20);
    else if(IS_SET(obj->rest_flags, REST_GREATER10))
        level = max(level, 10);
    else
	level = max(level, 1);

    // player made objects always have an explicit level
    if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
    {
	obj->level = level;
	obj->auto_level = false;
	return;
    }

    if(NULL != proto)
    {
	// prototype set level is never ignored
	if(!proto->auto_level)
	{
	    obj->level = proto->level;
	    return;
	}

	if(0 == proto->level)
	    proto->level = level;
	else if(0 == level)
	    level = proto->level;
	else
	    level = proto->level = min(level, proto->level);
    }

    obj->level = level;
}

int GetObjectLevel(obj_data* obj)
{
    // player made objects always have an explicit level
    if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
	return obj->level;

    // look up the proto-type object
    obj_data*	proto = GetPrototypeObject(obj);

    // there is a prototype object, use it's level and update whatever
    // we think we're using for a level
    if(NULL != proto)
    {
	obj->level = proto->level;
	obj->auto_level = proto->auto_level;
    }

    return obj->level;
}
