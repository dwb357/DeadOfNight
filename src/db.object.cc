/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/28 01:28:10 $
*  $Revision: 1.76 $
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

#include <xercesc/dom/DOM.hpp>
#include <xercesc/util/XMLUniDefs.hpp>
#include "XMLTranscode.h"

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

    // variable mob info -- extra descriptions, affects, special procs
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
	    {
		ptr = fgets(buf, sizeof(buf), obj_f);
		obj_affected_type aff;
		GETN(aff.location);
		GETN(aff.modifier);
		obj->affected.push_back(aff);
	    }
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
    affected.erase(affected.begin(), affected.end());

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


obj_data::obj_data(bool stack) : game_data(stack)
{
    clear();

    obj_count++;
}

obj_data::obj_data(obj_data *obj, bool stack) : game_data(stack)
{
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

    affected = obj->affected;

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

static XMLCh	gLF[] = { chLF, chNull };

static XMLCh	objEltName[] = {
    chLatin_o,
    chLatin_b,
    chLatin_j,
    chLatin_e,
    chLatin_c,
    chLatin_t,
    chNull
};

static XMLCh	extraEltName[] = {
    chLatin_e,
    chLatin_x,
    chLatin_t,
    chLatin_r,
    chLatin_a,
    chUnderscore,
    chLatin_d,
    chLatin_e,
    chLatin_s,
    chLatin_c,
    chNull
};

static XMLCh	affectEltName[] = {
    chLatin_o,
    chLatin_b,
    chLatin_j,
    chUnderscore,
    chLatin_a,
    chLatin_f,
    chLatin_f,
    chLatin_e,
    chLatin_c,
    chLatin_t,
    chNull
};

void setAttribute(DOMDocument* document,
			 DOMElement* element,
			 const char* name,
			 const sstring_t& value)
{
    XMLTranscode	xName(name);
    XMLTranscode	xValue(value.c_str());
    DOMAttr*		attr;

    attr = document->createAttribute(xName);
    attr->setValue(xValue);

    element->setAttributeNode(attr);
}

void setAttribute(DOMDocument* document,
			 DOMElement* element,
			 const char* name,
			 int value)
{
    XMLTranscode	xName(name);
    char		valStr[32];

    snprintf(valStr, sizeof(valStr), "%d", value);

    XMLTranscode	xValue(valStr);
    DOMAttr*		attr;

    attr = document->createAttribute(xName);
    attr->setValue(xValue);

    element->setAttributeNode(attr);
}

void addTextElement(DOMDocument* document,
			   DOMElement* element,
			   const char* name,
			   sstring_t& value)
{
    sstring_t		str(value);
    string::size_type	index;

    while(string::npos != (index = str.find('\r')))
	str.replace(index, 1, "");

    DOMElement*	node = document->createElement(XMLTranscode(name));
    DOMText*	text = document->createTextNode(XMLTranscode(str.c_str()));

    node->appendChild(text);
    element->appendChild(node);
}

template <typename T> inline
bool setFromAttribute(T& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}

bool setFromAttribute(sstring_t& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = node->getAttribute(attrX);

    return true;
}

int getIntAttribute(DOMElement* node, const char* attr, int defValue)
{
    const XMLCh*	val = node->getAttribute(XMLTranscode(attr));
    if(NULL == val)
	return defValue;

    return XMLString::parseInt(val);
}

obj_data::obj_data(DOMElement* node)
{
    clear();

    int			vnum = getIntAttribute(node, "vnum", -1);
    bool		setall = true;

    if(-1 != vnum)
    {
	obj_data*	obj = make_object(vnum, VIRTUAL);
	if(0 != obj)
	{
	    CopyFields(obj);
	    extract_obj(obj);
	    setall = false;
	}
    }
    
    int			extra = getIntAttribute(node, "extra", extra_flags); 

    if(IS_SET(extra, ITEM_PLAYER_MADE))
    {
	extra_flags |= ITEM_PLAYER_MADE;
	setall = true;
    }

    setFromAttribute(name, node, "name");
    setFromAttribute(loader, node, "loader");

    vector<obj_affected_type>	affs;

    ex_descriptions.erase(ex_descriptions.begin(), ex_descriptions.end());

    for(DOMNode* child = node->getFirstChild() ; 
	NULL != child ; 
	child = child->getNextSibling())
    {
	if(child->getNodeType() != DOMNode::ELEMENT_NODE)
	    continue;

	XMLTranscode	type(child->getNodeName());

	if(!strcmp(type, "obj_affect"))
	    affs.push_back(obj_affected_type((DOMElement*) child));
	else if(!strcmp(type, "extra_desc"))
	    ex_descriptions.push_back(extra_descr_data((DOMElement*) child));
    }

    if(setall)
    {
	setFromAttribute(item_number, node, "vnum");
	setFromAttribute(type_flag, node, "type");
	setFromAttribute(wear_flags, node, "wearable");
	setFromAttribute(extra_flags, node, "extra");
	setFromAttribute(rest_flags, node, "rest");
	setFromAttribute(weight, node, "weight");
	setFromAttribute(cost, node, "value");
	setFromAttribute(value[0], node, "value0");
	setFromAttribute(value[1], node, "value1");
	setFromAttribute(value[2], node, "value2");
	setFromAttribute(value[3], node, "value3");
	setFromAttribute(level, node, "level");
	affected = affs;
    }
    else if(getIntAttribute(node, "type", type_flag) != type_flag)
    {
        print_slog("%s: Object changed type: #o%d",
		   OBJ_NAME(this).c_str(), Ident());
    }
    else
    {
	switch(type_flag)
	{
	case ITEM_WEAPON:
	    setFromAttribute(value[0], node, "value0");

	    if(IS_SET(extra_flags, ITEM_PLAYER_MADE)) 
	    {
		/* maintain damage and type */
		setFromAttribute(value[1], node, "value1");
		setFromAttribute(value[2], node, "value2");
		setFromAttribute(value[3], node, "value3");

		/* maintain damage bonus */
		if(affs[0].location == APPLY_HITNDAM)
		    affected.push_back(affs[0]);
	    }
	    else
	    {
		// maintain weapon damage - Smith
		value[2] = min(value[2],
			       getIntAttribute(node, "value2", value[2]));
	    }

	    /* if the weapon has been enchanted, find the last
	       HND apply and copy it over */
	    if(!IS_SET(extra_flags, ITEM_MAGIC) &&
	       IS_SET(extra, ITEM_MAGIC))
	    {
		for(int i = affs.size() - 1 ; i >= 0 ; --i)
		    if(affs[i].location == APPLY_HITNDAM)
		    {
			affected.push_back(affs[i]);

			/* also copy over the magic, and any gained
			   alignment flags */
			extra_flags |= ITEM_MAGIC;
			rest_flags |=
			    (getIntAttribute(node, "rest", 0) &
			     (REST_ANTI_GOOD | REST_ANTI_EVIL));
			break;
		    }
	    }

	    break;

	case ITEM_ARMOR:
	    /* maintain armor damage on BOTH fields (for repairs) */
	    if(IS_SET(extra_flags, ITEM_PLAYER_MADE)) 
	    {
		setFromAttribute(value[0], node, "value0");
		setFromAttribute(value[1], node, "value1");
	    }
	    else 
	    {
		value[1] = min(getIntAttribute(node, "value1", value[1]),
			       value[1]);
		value[0] = min(getIntAttribute(node, "value0", value[0]),
			       value[0]);
	    }
	    break;

	case ITEM_STAFF:
	case ITEM_WAND:
	    /* wand and staff charges */
	    value[1] = min(getIntAttribute(node, "value1", value[1]),
			   value[2]);
	    break;

	case ITEM_LIGHT:
	    /* remaining light duration */
	    value[2] = min(getIntAttribute(node, "value2", value[2]),
			   value[2]);
	    break;

	case ITEM_DRINKCON:
	case ITEM_FOOD:
	    /* contents and quantity */
	    setFromAttribute(value[0], node, "value0");
	    setFromAttribute(value[1], node, "value1");
	    setFromAttribute(value[2], node, "value2");
	    setFromAttribute(value[3], node, "value3");
	    break;

	case ITEM_CONTAINER:
	    /* save locked state */
	    setFromAttribute(value[1], node, "value1");
	    break;

	case ITEM_MONEY:
	    // make sure it has the correct weight, really shouldn't have
	    // to bother with this because there shouldn't be any way for
	    // a player to be carrying an ITEM_MONEY, but...
	    weight = (value[0] + 99) / 100;
	    break;

	case ITEM_INSTRUMENT:
	    // restore damage status of instrument
	    value[2] = getIntAttribute(node, "value2", value[2]);
	    value[1] = min(getIntAttribute(node, "value1", value[1]),
			   value[2]);
	    break;
	}
    }
}

DOMElement* obj_data::buildDOM(DOMDocument* doc)
{
    DOMElement*	obj = doc->createElement(objEltName);

    setAttribute(doc, obj, "vnum", item_number);
    setAttribute(doc, obj, "name", name);
    setAttribute(doc, obj, "type", type_flag);
    setAttribute(doc, obj, "wearable", wear_flags);
    setAttribute(doc, obj, "extra", extra_flags);
    setAttribute(doc, obj, "rest", rest_flags);
    setAttribute(doc, obj, "weight", weight);
    setAttribute(doc, obj, "rent", cost_per_day);
    setAttribute(doc, obj, "value", cost);
    setAttribute(doc, obj, "value0", value[0]);
    setAttribute(doc, obj, "value1", value[1]);
    setAttribute(doc, obj, "value2", value[2]);
    setAttribute(doc, obj, "value3", value[3]);
    setAttribute(doc, obj, "level", level);
    setAttribute(doc, obj, "loader", loader);

    obj->appendChild(doc->createTextNode(gLF));
    addTextElement(doc, obj, "short", short_description);
    obj->appendChild(doc->createTextNode(gLF));
    addTextElement(doc, obj, "long", description);
    if(action_description)
    {
	obj->appendChild(doc->createTextNode(gLF));
	addTextElement(doc, obj, "action", action_description);
    }

    for(unsigned int i = 0 ; i < affected.size() ; ++i)
	if(affected[i].location)
	{
	    obj->appendChild(doc->createTextNode(gLF));
	    obj->appendChild(affected[i].buildDOM(doc));
	}

    for(vector<extra_descr_data>::iterator it = ex_descriptions.begin() ;
	it != ex_descriptions.end() ;
	++it)
    {
	obj->appendChild(doc->createTextNode(gLF));
	obj->appendChild((*it).buildDOM(doc));
    }

    OBJ_IN_GDLIST(sub, contains)
	obj->appendChild(doc->createTextNode(gLF));
	obj->appendChild(sub->buildDOM(doc));
    END;

    obj->appendChild(doc->createTextNode(gLF));

    return obj;
}

extra_descr_data::extra_descr_data(DOMElement* element)
{
    setFromAttribute(keyword, element, "keywords");

    description = "";
    for(DOMNode* node = element->getFirstChild() ;
	node ;
	node = node->getNextSibling())
    {
	if(node->getNodeType() == DOMNode::TEXT_NODE)
	{
	    DOMText*	text = (DOMText*) node;
	    description += XMLTranscode(text->getNodeValue());
	}
    }

    string::size_type	index;
    for(index = 0 ;
	string::npos != (index = description.find('\n', index)) ;
	++index)
	description.replace(index, 1, "\n\r");
}

DOMElement* extra_descr_data::buildDOM(DOMDocument* doc)
{
    DOMElement*	obj = doc->createElement(extraEltName);

    setAttribute(doc, obj, "keywords", keyword);

    sstring_t		str(description);
    string::size_type	index;

    while(string::npos != (index = str.find('\r')))
	str.replace(index, 1, "");

    DOMText*	text = doc->createTextNode(XMLTranscode(str.c_str()));
    obj->appendChild(text);

    return obj;
}

obj_affected_type::obj_affected_type(DOMElement* elt)
{
    setFromAttribute(location, elt, "location");
    setFromAttribute(modifier, elt, "modifier");
}

DOMElement* obj_affected_type::buildDOM(DOMDocument* doc)
{
    DOMElement*	obj = doc->createElement(affectEltName);
    
    setAttribute(doc, obj, "location", location);
    setAttribute(doc, obj, "modifier", modifier);
    
    return obj;
}
