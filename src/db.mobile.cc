/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/08/15 04:32:05 $
*  $Revision: 1.63 $
 */

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <assert.h>
    
#include "structs.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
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
#include "util_mem.h"
#include "utils.h"
#include "timers.h"
#include "util_str.h"
#include "spells.h"
#include "track.h"
#include "CAliases.h"

#include <string>
#include "CTaggedFile.h"
#include "CTaggedFactory.h"

#define PROMPT_DELAY		3

/* globals */
long mob_count=0;
long unique_mob = 0;
FILE *mob_f;			/* file containing mob prototypes  */
struct index_data *mob_index;	/* index table for mobile file     */
int top_of_mobt = 10000;	/* top of mobile index table       */

/*
**  distributed monster stuff
*/
int mob_tick_count=0;

/* forward declarations */
struct char_data* read_mobile(int nr);
struct char_data* parse_mobile(FILE* fp, int nr);
struct char_data* create_mobile(void);
void clone_opinion(Opinion* op);

void cancel_mobile_activity(struct char_data* mobile);
void queue_mobile_activity(struct char_data* mob);
int next_mobile_activity(struct char_data* mob);

void ComputeExp(struct char_data* mob);

DEFINE_CLASS(char_data);

void boot_mobiles(const char* file)
{
    if (!(mob_f = fopen(file, "r"))) {
	perror(file);
	exit(0);
    }
    
    mob_index = generate_indices(mob_f, &top_of_mobt, "mobile");

    for(int i = top_of_mobt - 1 ; i >= 0 ; --i)
	if(mob_index[i].name)
	    unique_mob++;
}

/* create a new mobile */
struct char_data* make_mobile(int nr, int type)
{
    int rl;
    struct char_data* mob;
    
    if (type == VIRTUAL)
    {
	if ((rl = real_mobile(nr)) < 0)	{
	    print_log("Mobile (V) %d does not exist in database.", nr);
	    return(0);
	}
    }
    else
	rl = nr;
    
    if((rl < 0) || (rl > top_of_mobt))
	return NULL;

    if(!mob_index[rl].proto)
	mob_index[rl].proto = read_mobile(rl);
    
    if(mob_index[rl].proto)
	mob = new char_data((struct char_data*) mob_index[rl].proto);
    else
	mob = 0;
    
    if(mob)
	char_to_world(mob);
	
    return mob;
}

/* read a mobile from MOB_FILE */
struct char_data *read_mobile(int nr)
{
    fseek(mob_f, mob_index[nr].pos, 0);
    return parse_mobile(mob_f, nr);
}
#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("mob file", #fld, virt, (const char**) &ptr, &tmp)) \
	return 0; \
    fld = tmp; \
}

#define GETDICE(cnt, size, mod) \
{ \
    long tmp, tmp2, tmp3; \
    if(!parse_dice("mob file", virt, (const char**) &ptr, \
		   &tmp, &tmp2, &tmp3)) \
        return 0; \
    cnt = tmp; \
    size = tmp2; \
    mod = tmp3; \
}

/* read a mobile from a file, starting where we're pointing right now */
struct char_data* parse_mobile(FILE* mob_f, int nr)
{
    int i;
    struct char_data *mob;
    char buf[256];
    char* ptr;
    char letter;
    int lev;
    int cnt, size, mod;
    int virt;
    int random;

    virt = virt_mobile(nr);
    
    fseek(mob_f, mob_index[nr].pos, 0);

    mob = new char_data;
    
    /***** String data *** */
  
    mob->name = ss_fread(mob_f);
    mob->short_descr = ss_fread(mob_f);
    mob->long_descr = ss_fread(mob_f);
    mob->description = ss_fread(mob_f);
    mob->title = 0;
  
    /* *** Numeric data *** */
  
    mob->mult_att = 1;

    ptr = fgets(buf, sizeof(buf), mob_f);
    GETN(mob->mob_act);

    REMOVE_BIT(mob->mob_act, ACT_IDLE);	// this will be set per special procs
    REMOVE_BIT(mob->mob_act, ACT_LURKER); // make sure this is only set if true
    
    mob->flags = PLR_ECHO;
    SET_BIT(mob->mob_act, ACT_ISNPC);
  
    GETN(mob->affected_by);
    GETN(mob->alignment);

    mob->clss = CLASS_WARRIOR;
  
    while(isspace(*ptr))
	ptr++;
    letter = *ptr++;
    
    if (letter == 'S') {
    
	ptr = fgets(buf, sizeof(buf), mob_f);
    
	/* The new easy monsters */
    
	GETN(lev);
	GET_LEVEL(mob, WARRIOR_LEVEL_IND) = lev;

	/* lets give these guys some random stats to make things interesting */
	if(lev<10) 
	{
	    mob->abilities.str  = number(9,13);
	    mob->abilities.intel  = number(9,13);
	    mob->abilities.wis  = number(9,13);
	    mob->abilities.dex  = number(9,13);
	    mob->abilities.con  = number(9,13);
	}
	else if(lev<20)
	{
	    mob->abilities.str  = number(11,15);
	    mob->abilities.intel  = number(11,15);
	    mob->abilities.wis  = number(11,15);
	    mob->abilities.dex  = number(11,15);
	    mob->abilities.con  = number(11,15);
	}
	else if(lev<30)
	{
	    mob->abilities.str  = number(11,21);
	    mob->abilities.intel  = number(11,21);
	    mob->abilities.wis  = number(11,21);
	    mob->abilities.dex  = number(11,21);
	    mob->abilities.con  = number(11,21);
	}
	else if(lev<40)
	{
	    mob->abilities.str  = number(11,23);
	    mob->abilities.intel  = number(11,23);
	    mob->abilities.wis  = number(11,23);
	    mob->abilities.dex  = number(11,23);
	    mob->abilities.con  = number(11,23);
	}
	else if(lev<100) 
	{
	    mob->abilities.str    = number(20,30);
	    mob->abilities.intel  = number(20,30);
	    mob->abilities.wis  = number(20,30);
	    mob->abilities.dex  = number(20,30);
	    mob->abilities.con  = number(20,30);
	}
	else
	{
	    mob->abilities.str    = 30;
	    mob->abilities.intel  = 30;
	    mob->abilities.wis  = 30;
	    mob->abilities.dex  = 30;
	    mob->abilities.con  = 30;
	}
 
	GETN(mob->hitroll);
	mob->hitroll = 20 - mob->hitroll;
	GETN(mob->armor);
	mob->armor = 10 * mob->armor;
    
	GETDICE(cnt, size, mod);
	mob->max_hit = dice(cnt, size) + mod;
	mob->hit = mob->max_hit;
    
	GETDICE(mob->damnodice,
		mob->damsizedice,
		mob->damroll);
    
	ptr = fgets(buf, sizeof(buf), mob_f);
	
	mob->max_mana = 0;
	GET_MANA(mob) = GET_MAX_MANA(mob);
    
	mob->max_move = 150;
	GET_MOVE(mob) = GET_MAX_MOVE(mob);
	
	GETN(mob->gold);
	if(mob->gold == -1)
	{
	    GETN(mob->gold);
	    GETN(GET_EXP(mob));
	    GETN(GET_RACE(mob));
	} else {
	    GETN(GET_EXP(mob));
	}

	ptr = fgets(buf, sizeof(buf), mob_f);
	GETN(mob->position);
	if(mob->position > POSITION_STANDING)
	    mob->position = POSITION_STANDING;
	GETN(mob->default_pos);
	if(mob->default_pos > POSITION_STANDING)
	    mob->default_pos = POSITION_STANDING;
	GETN(mob->sex);
	if (mob->sex < 3) {
	    mob->immune = 0;
	    mob->M_immune = 0;
	    mob->susc = 0;
	} else if (mob->sex < 6) {
	    mob->sex -= 3;
	    if(!*ptr || *ptr == '\n')
		ptr = fgets(buf, sizeof(buf), mob_f);
	    GETN(mob->immune);
	    GETN(mob->M_immune);
	    GETN(mob->susc);
	} else {
	    mob->sex = 0;
	    mob->immune = 0;
	    mob->M_immune = 0;
	    mob->susc = 0;
	}
    
	mob->clss = 0;
    
	mob->birth = time(0);
	mob->played	= 0;
	mob->logon  = time(0);
	mob->weight = 200;
	mob->height = 198;
   
        mob->binding=0;
        mob->binded_by=0;
 
	for (i = 0; i < 3; i++)
	    GET_COND(mob, i) = -1;
    
	for (i = 0; i < 5; i++)
	    mob->apply_saving_throw[i] = max(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);
    
    } else if ((letter == 'A') || (letter == 'N') || (letter == 'B') ||
	       (letter == 'L')) {
    
	if ((letter == 'A') || (letter == 'B') || (letter == 'L')) {
	    GETN(mob->mult_att);
	    mob->mult_att++;
	}
    
        SetRacialAttribs(mob);   /* This sets intrinsic attributes - Rob */

	ptr = fgets(buf, sizeof(buf), mob_f);
    
	/* The new easy monsters */
    
	GETN(lev);
	GET_LEVEL(mob, WARRIOR_LEVEL_IND) = lev;
	
	/* lets give these guys some random stats to make things interesting */
	if(lev<10) 
	{
	    mob->abilities.str  = number(9,13);
	    mob->abilities.intel  = number(9,13);
	    mob->abilities.wis  = number(9,13);
	    mob->abilities.dex  = number(9,13);
	    mob->abilities.con  = number(9,13);
	}
	else if(lev<20)
	{
	    mob->abilities.str  = number(11,15);
	    mob->abilities.intel  = number(11,15);
	    mob->abilities.wis  = number(11,15);
	    mob->abilities.dex  = number(11,15);
	    mob->abilities.con  = number(11,15);
	}
	else if(lev<30)
	{
	    mob->abilities.str  = number(11,21);
	    mob->abilities.intel  = number(11,21);
	    mob->abilities.wis  = number(11,21);
	    mob->abilities.dex  = number(11,21);
	    mob->abilities.con  = number(11,21);
	}
	else if(lev<40)
	{
	    mob->abilities.str  = number(11,23);
	    mob->abilities.intel  = number(11,23);
	    mob->abilities.wis  = number(11,23);
	    mob->abilities.dex  = number(11,23);
	    mob->abilities.con  = number(11,23);
	}
	else if(lev<100) 
	{
	    mob->abilities.str    = number(20,30);
	    mob->abilities.intel  = number(20,30);
	    mob->abilities.wis  = number(20,30);
	    mob->abilities.dex  = number(20,30);
	    mob->abilities.con  = number(20,30);
	}
	else
	{
	    mob->abilities.str    = 30;
	    mob->abilities.intel  = 30;
	    mob->abilities.wis  = 30;
	    mob->abilities.dex  = 30;
	    mob->abilities.con  = 30;
	}    

	GETN(mob->hitroll);
	mob->hitroll = 20 - mob->hitroll;
	
	GETN(mob->armor);
	mob->armor = 10 * mob->armor;
	
	GETN(cnt);

	/* allow for a variant that mulac's been using.  Normally we
	   don't allow a die specfier here, just a simple number... */
	if((*ptr == 'd') || (*ptr == 'D'))
	{
	    ptr++;
	    GETN(size);
	    if(*ptr != ' ')
	    {
		if((*ptr != '+') && (*ptr != '-'))
		{
		    log_expect("mob file", virt, "+/-", ptr);
		    return NULL;
		}
		GETN(mod);
	    }
	    else
		mod = 0;
	    mob->max_hit = dice(cnt, size) + mod;
	}
	else
	    mob->max_hit = cnt;

	mob->hit = mob->max_hit;
    
	GETDICE(mob->damnodice,
		mob->damsizedice,
		mob->damroll);
    
	
	mob->max_mana = 0;   
	GET_MANA(mob) = GET_MAX_MANA(mob);
	
	mob->max_move = 150;
	GET_MOVE(mob) = GET_MAX_MOVE(mob);
	
	ptr = fgets(buf, sizeof(buf), mob_f);
    
	GETN(mob->gold);
	
	if (mob->gold == -1) {
	    GETN(mob->gold);
	    GETN(mod);
	    GET_EXP(mob) = mod; /*DetermineExp(mob, mod)+mob->gold;*/
	    GETN(GET_RACE(mob));
	} else {
	    /*
	      this is where the new exp will come into play
	      */
	    GETN(mod);
	    GET_EXP(mob) = mod; /*DetermineExp(mob, mod)+mob->gold;*/
	}

	ptr = fgets(buf, sizeof(buf), mob_f);
	
	GETN(mob->position);
	if(mob->position > POSITION_STANDING)
	    mob->position = POSITION_STANDING;
	GETN(mob->default_pos);
	if(mob->default_pos > POSITION_STANDING)
	    mob->default_pos = POSITION_STANDING;
    
	GETN(mob->sex);
	if (mob->sex < 3) {
	    mob->immune = 0;
	    mob->M_immune = 0;
	    mob->susc = 0;
	} else if (mob->sex < 6) {
	    mob->sex -= 3;
	    if(!*ptr || *ptr == '\n')
		ptr = fgets(buf, sizeof(buf), mob_f);
	    GETN(mob->immune);
	    GETN(mob->M_immune);
	    GETN(mob->susc);
	} else {
	    mob->sex = 0;
	    mob->immune = 0;
	    mob->M_immune = 0;
	    mob->susc = 0;
	}

#if 0
        if (!IS_SET(mob->mob_act, ACT_HUGE) && IsGiantish(mob))
           SET_BIT(mob->mob_act, ACT_HUGE);
#endif
	
	/*
	 *   read in the sound string for a mobile
	 */
	if (letter == 'L') {
	    ss_free(mob->sounds);
	    mob->sounds = ss_fread(mob_f);
	    ss_free(mob->distant_snds);
	    mob->distant_snds = ss_fread(mob_f);
	} else {
	    mob->sounds = 0;
	    mob->distant_snds = 0;
	}

	mob->clss = 0;
    
	mob->birth = time(0);
	mob->played	= 0;
	mob->logon  = time(0);
	mob->weight = 200;
	mob->height = 198;
    
        SetRacialAttribs(mob);   /* This sets intrinsic attribs -Rob */	

        for (i = 0; i < 3; i++)
	    GET_COND(mob, i) = -1;
    
	for (i = 0; i < 5; i++)
	    mob->apply_saving_throw[i] = max(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);
    
    } else {			/* The old monsters are down below here */
    
	ptr = fgets(buf, sizeof(buf), mob_f);
    
	GETN(mob->abilities.str);
	GETN(mob->abilities.intel); 
	GETN(mob->abilities.wis);
	GETN(mob->abilities.dex);
	GETN(mob->abilities.con);

	ptr = fgets(buf, sizeof(buf), mob_f);
    
	GETN(cnt);
	GETN(size);
	mob->max_hit = dice(cnt, size);
	mob->hit = mob->max_hit;
    
	GETN(mob->armor);
	mob->armor *= 10;
    
	GETN(mob->max_mana);
	GET_MANA(mob) = GET_MAX_MANA(mob);
    
	GETN(mob->max_move);
	GET_MOVE(mob) = GET_MAX_MOVE(mob);
	
	GETN(mob->gold);
    
	GETN(GET_EXP(mob));
    
	ptr = fgets(buf, sizeof(buf), mob_f);
	
	GETN(mob->position);
	if(mob->position > POSITION_STANDING)
	    mob->position = POSITION_STANDING;
	GETN(mob->default_pos);
	if(mob->default_pos > POSITION_STANDING)
	    mob->default_pos = POSITION_STANDING;
    
	GETN(mob->sex);

	GETN(mob->clss);
	mob->clss = 0;
	
	GETN(GET_LEVEL(mob, WARRIOR_LEVEL_IND));

	GETN(cnt);
	mob->birth = time(0);
	mob->played	= 0;
	mob->logon  = time(0);
    
	GETN(mob->weight);
	GETN(mob->height);
    
	ptr = fgets(buf, sizeof(buf), mob_f);
	
	for (i = 0; i < 3; i++)
	{
	    GETN(GET_COND(mob, i));
	}
    
	ptr = fgets(buf, sizeof(buf), mob_f);

	for (i = 0; i < 5; i++)
	{
	    GETN(mob->apply_saving_throw[i]);
	}
    
	/* Set the damage as some standard 1d4 */
	mob->damroll = 0;
	mob->damnodice = 1;
	mob->damsizedice = 6;
    
	/* Calculate THAC0 as a formular of Level */
	mob->hitroll = max(1, GET_LEVEL(mob,WARRIOR_LEVEL_IND)-3);
    }
  
    for (i = 0; i < MAX_WEAR; i++) /* Initialisering Ok */
	mob->equipment[i] = 0;
  
    mob->nr = nr;
  
    mob->desc = 0;
  
    if (!IS_SET(mob->mob_act, ACT_ISNPC))
	SET_BIT(mob->mob_act, ACT_ISNPC);
    
#if 0
    if (!IS_SET(mob->mob_act, ACT_HUGE) && IsGiantish(mob))
        SET_BIT(mob->mob_act, ACT_HUGE);  
#endif
    
    /* insert in list */
  
    if (mob->gold > GET_LEVEL(mob, WARRIOR_LEVEL_IND)*1500) {
	print_log("%s has gold > level * 1500 (%ld)", GET_NAME(mob),
		      mob->gold);
    }

    /* make sure max level is recorded correctly */
    SET_MAX_LEVEL(mob);

    /* set up distributed movement system */

    mob->tick = mob_tick_count++;

    if (mob_tick_count == TICK_WRAP_COUNT)
	mob_tick_count=0;
  
#if BYTE_COUNT
    fprintf(stderr,"Mobile [%d]: byte count: %d\n", mob_index[nr].virt, bc);
#endif

    /* let's randomize hp, gold, and exp by 20% so everything isn't the same */
    random = (int)((double)(mob->max_hit) * 0.2);
    mob->max_hit += number(0, 2 * random) - random;
    mob->hit = mob->max_hit;
    
    random = (int)((double)(mob->gold) * 0.2);
    random = number(0, 2 * random) - random;
    mob->gold += random;

    ComputeExp(mob);
    
    random = (int)((double)(GET_EXP(mob)) * 0.2);
    GET_EXP(mob) += number(0, 2 * random) - random;

    while((ptr = fgets(buf, sizeof(buf), mob_f)) &&
	  (*ptr != '#') && (*ptr != '$'))
    {
	switch(*ptr)
	{
	case 'P':
	    fgets(buf, sizeof(buf), mob_f);
	    if((ptr = strrchr(buf, '\n')) != 0)
		*ptr = 0;
	    if(!AddMobProc(mob, buf))
		print_log("mob %d has unknown proc: %s", virt, buf);
	    break;

	case 'G':
	    GETN(mob->guild);
	    break;

	case 'S':
	    ss_free(mob->sounds);
	    mob->sounds = ss_fread(mob_f);
	    break;
	    
	case 'F':
	    ss_free(mob->distant_snds);
	    mob->distant_snds = ss_fread(mob_f);
	    break;
	    
	default:
	    log_syntax("mob file", virt, "Expected 'P'", ptr);
	    break;
	}
    }
    
    return(mob);
}

/* returns the real number of the monster with given virtual number */
int real_mobile(int virt)
{
#if 0
    int bot, top, mid;

    bot = 0;
    top = top_of_mobt;

    /* perform binary search on mob-table */
    for (;;)
    {
	mid = (bot + top) / 2;

	if ((mob_index + mid)->virt == virt)
	    return(mid);
	if (bot > top)
	    return(-1);
	if ((mob_index + mid)->virt > virt)
	    top = mid - 1;
	else
	    bot = mid + 1;
    }
#else
    return (virt >= 0 && virt < top_of_mobt && mob_index[virt].name) ? virt : -1;
#endif
}

int virt_mobile(int real)
{
    return (real >= 0 && real < top_of_mobt && mob_index[real].name) ? real : -1;
}

int MobVnum( struct char_data *c)
{
  if (IS_NPC(c)) {
      return(virt_mobile(c->nr));
  }
  return(0);
}


void clone_opinion(Opinion* op)
{
    struct char_list*	head = NULL;
    struct char_list**	ptr;
    struct char_list*	src;
    
    for(src = op->clist, ptr = &head ; src ; src = src->next)
    {
	struct char_list*	cl;
	CREATE(cl, struct char_list, 1);

	cl->next = NULL;
	cl->who = src->who;
	
	*ptr = cl->next;

	ptr = &cl->next;
    }

    op->clist = head;
}

int CountBitsSet(unsigned long val)
{
    int		set;
    long	bit;

    for(set = 0, bit = 1 ; val ; bit <<= 1)
	if(val & bit)
	{
	    val ^= bit;
	    set++;
	}

    return set;
}

void ComputeExp(struct char_data* mob)
{
    double		base = (double) EXP_TO_LEVEL(NULL, GET_MAX_LEVEL(mob));
    int			bonus;
    
    // base exp is 5% of exp for level
    if(GET_MAX_LEVEL(mob) <= 10)
	base /= 5.;
    else
	base /= 10.;
    
    // give a 2% bonus for each resist, 4% per immune
    // deduct 2% for each susc
    bonus = (CountBitsSet(mob->immune) + 
	     2 * CountBitsSet(mob->M_immune) -
	     CountBitsSet(mob->susc));
    base *= (1.0 + (double) bonus * .02);

    // set mob exp to appropriate value
    GET_EXP(mob) = (long) base;
}

static CHARACTER	next_mob = 1;

CHARACTER char_data::Ident(void)
{
    if(!myIdent)
	myIdent = next_mob++;

    return myIdent;
}

void char_data::clear(void)
{
    int i;
    
    myIdent = 0;
    
    in_room = NOWHERE;
    board = NULL;
    
    immune = 0;
    M_immune = 0;
    susc = 0;
    
    nr = -1;
    mult_att = 0;
    
    race = 0;
    
    hatefield = 0;
    fearfield = 0;
    
    memset(&hates, 0, sizeof(Opinion));
    memset(&fears, 0, sizeof(Opinion));
    
    persist = 0;
    old_room = NOWHERE;
    
    name = NULL;
    short_descr = NULL;
    long_descr = NULL;
    description = NULL;
    title = NULL;
    sounds = NULL;
    distant_snds = NULL;
    password = NULL;
    hostname = NULL;
    
    for(i = 0; i < MAX_CLASS; i++)
	level[i] = 0;
    for(i = 0; i < MAX_CLASS; i++)
	high_level[i] = 0;
    max_level = 0;
    trust = 0;

    for(i = 0; i < MAX_TONGUE; i++)
	talks[i] = 0;
    file_version = 0;
    sex = 0;
    attackers = 0;
    invis_level = 0;
    
    delete_flag = 0;
    clss = 0;
    weight = 0;
    height = 0;
    
    hometown = 0;
    birth = 0;
    logon = 0;
    played = 0;
    motd = 0;
    
    memset(&abilities, 0, sizeof(struct char_ability_data));
    
    flee = 0;
    
    mana = 0;
    max_mana = 0;
    regen_mana = 0;
    
    hit = 0;
    max_hit = 0;
    regen_hit = 0;
    
    move = 0;
    max_move = 0;
    regen_move = 0;
    
    armor = default_ac(this);
    hitroll = 0;
    damroll = 0;
    
    parry = 0;
    
    gold = 0;
    bankgold = 0;
    exp = 0;
    
    tick = 0;
    position = POSITION_STANDING;
    default_pos = POSITION_STANDING;
    spells_to_learn = 0;
    carry_items = 0;
    damnodice = 0;
    damsizedice = 0;
    last_direction = 0;

    for(i = 0; i < 3; i++)
	conditions[i] = 0;
    
    carry_weight = 0;
    timer = 0;
    was_in_room = NOWHERE;
    attack_type = TYPE_HIT;
    alignment = 0;
    c_alignment = 0;
    
    fighting = 0;
    was_fighting = 0;
    hunting = 0;
    
    binding = NULL;
    binded_by = NULL;
    ridden_by = NULL;
    mounted_on = NULL;

    god_cmds = 0;
    
    affected_by = 0;
    
    mob_act = 0;
    flags = 0;

    for(i = 0; i < 5; i++)
	apply_saving_throw[i] = 0;
    
    prompt_delay = PROMPT_DELAY;
    prompt = NULL;
    
    hostname = NULL;

    skills = NULL;
    
    affected = NULL;
    for(i = 0; i < MAX_WEAR; i++)
	equipment[i] = 0;
    
    carrying = NULL;
    desc = NULL;
    orig = NULL;
    curr = NULL;
    
    next_in_room = NULL;
    
    followers = NULL;
    master = NULL;
    
    rent_cost = 0;
    
    aliases = NULL;
    freeze = 0;
    
    channels = 0;

    memset(&res_info, 0, sizeof(res_info));

    for(i = 0; i < MAX_CHAR_TIMERS; i++)
	timers[i] = NULL;
    
    hunt_info = NULL;
    
    other_gate = 0;
    
    reply_to = 0;

    specials = NULL;
}


char_data::char_data(void)
    : MTaggedObject("char_data", this)
{
    clear();
}


char_data::char_data(char_data *ch)
    : MTaggedObject("char_data", this)
{
    clear();
    CopyFields(ch);
}

char_data::char_data(CTaggedFile* iFile)
    : MTaggedObject("char_data", this)
{
    int		vnum;
    char_data*	proto;
    
    vnum = iFile->ReadNumber();
    if(vnum && (proto = make_mobile(vnum, VIRTUAL)) != 0)
    {
	CopyFields(proto);
	
	extract_char(proto);
    }
}


void char_data::CopyFields(char_data* ch)
{
    int i;
    obj_data* char_eq[MAX_WEAR];

    // undo the affects of any spells the holder has
    enable_affects(ch, false);
    disable_equipment(ch, char_eq);

    immune = ch->immune;
    M_immune = ch->M_immune;
    susc = ch->susc;
    
    nr = ch->nr;
    mult_att = ch->mult_att;
    
    race = ch->race;
    
    hatefield = ch->hatefield;
    fearfield = ch->fearfield;

    hates = ch->hates;
    clone_opinion(&ch->hates);
    fears = ch->fears;
    clone_opinion(&ch->fears);
    
    name = ss_share(ch->name);
    short_descr = ss_share(ch->short_descr);
    long_descr = ss_share(ch->long_descr);
    description = ss_share(ch->description);
    title = ss_share(ch->title);
    sounds = ss_share(ch->sounds);
    distant_snds = ss_share(ch->distant_snds);

    hostname = ss_share(ch->hostname);
    password = ss_share(ch->password);
    
    for(i = 0; i < MAX_CLASS; i++)
	level[i] = ch->level[i];
    for(i = 0; i < MAX_CLASS; i++)
	high_level[i] = ch->high_level[i];
    SET_MAX_LEVEL(this);
    SET_MOB_LEVEL(this);

    trust = ch->trust;

    for(i = 0; i < MAX_TONGUE; i++)
	talks[i] = ch->talks[i];
    file_version = ch->file_version;
    sex = ch->sex;
    invis_level = ch->invis_level;
    
    delete_flag = ch->delete_flag;
    clss = ch->clss;
    weight = ch->weight;
    height = ch->height;
    
    hometown = ch->hometown;
    birth = ch->birth;
    logon = ch->logon;
    played = ch->played;
    motd = ch->motd;

    abilities = ch->abilities;
    
    flee = ch->flee;
    
    mana = ch->mana;
    max_mana = ch->max_mana;
    regen_mana = ch->regen_mana;
    
    hit = ch->hit;
    max_hit = ch->max_hit;
    regen_hit = ch->regen_hit;
    
    move = ch->move;
    max_move = ch->max_move;
    regen_move = ch->regen_move;
    
    armor = ch->armor;
    hitroll = ch->hitroll;
    damroll = ch->damroll;
    
    parry = ch->parry;
    
    gold = ch->gold;
    bankgold = ch->bankgold;
    exp = ch->exp;
    
    position = POSITION_STANDING;
    default_pos = POSITION_STANDING;
    spells_to_learn = ch->spells_to_learn;

    damnodice = ch->damnodice;
    damsizedice = ch->damsizedice;

    for(i = 0; i < 3; i++)
	conditions[i] = ch->conditions[i];
    
    attack_type = ch->attack_type;
    alignment = ch->alignment;
    c_alignment = ch->c_alignment;
    
    god_cmds = ch->god_cmds;
    
    affected_by = ch->affected_by;
    
    mob_act = ch->mob_act;
    flags = ch->flags;

    for(i = 0; i < 5; i++)
	apply_saving_throw[i] = ch->apply_saving_throw[i];
    
    prompt_delay = ch->prompt_delay;
    if(ch->prompt)
	prompt = ss_share(ch->prompt);
    
    if(ch->skills)
    {
	CREATE(skills, struct char_skill_data, MAX_SKILLS);
	memcpy(skills, ch->skills, 
	       MAX_SKILLS * sizeof(struct char_skill_data));
    }
    
    freeze = ch->freeze;
    
    channels = ch->channels;

    res_info = ch->res_info;

    SpecialProc** dest = &specials;
    for(SpecialProc* p = ch->specials ; p ; p = p->next)
    {
	SpecialProc* n;
	
	CREATE(n, SpecialProc, 1);
	*n = *p;
	
	*dest = n;
	dest = &n->next;

	if(n->interest & interestClone)
	    ((MobOccurHandler) n->proc)(this, NULL, occurClone, 0, 0, n);
    }
    *dest = 0;

    enable_equipment(ch, char_eq);
    enable_affects(ch, true);
}


char_data::~char_data(void)
{
    struct obj_data* obj;
    struct affected_type* aff;
    int i;

    assert(!RIDDEN(this) &&
	   !MOUNTED(this) &&
	   !master);
    
    ss_free(title);
    ss_free(long_descr);
    ss_free(description);
    ss_free(sounds);
    ss_free(distant_snds);

    FreeHates(this);
    FreeFears(this);

    if(aliases)
    {
	delete aliases;
	aliases = 0;
    }

    if(followers)
    {
	array_kill(followers);
	followers = 0;
    }

    if(skills)
	FREE(skills);

    ss_free(hostname);
    ss_free(password);
    ss_free(prompt);
    
    while((obj = carrying) != 0)
	extract_obj(obj);

    for(i = 0 ; i < MAX_WEAR ; ++i)
	if((obj = equipment[i]) != 0)
	    extract_obj(obj);

    while((aff = affected) != 0)
	delete aff;

    /* kill the tracking information */
    if(hunt_info)	path_kill(hunt_info);
    
    /* leave this for last for error messages */
    ss_free(name);
    ss_free(short_descr);

    /* make sure we don't leave events dangling around */
    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	if(timers[i])
	{
	    delete timers[i];
	    timers[i] = 0;
	}
    
    /* free up memory */
    if(specials)
	OccurToMob(this, NULL, occurFree, 0, NULL);

    /* free the special proc structures */
    while(SpecialProc* proc = specials)
    {
	specials = proc->next;
	FREE(proc);
    }
}

int char_data::SetField(const string& iField, CTaggedFile* iFile)
{
    return 0;
}

void char_data::WriteExtra(CTaggedFile& oFile)
{
    oFile << ' ' << nr;
}

void char_data::WriteFields(CTaggedFile& oFile)
{
}

/*
 * explicit template instantiations for the string class
 */
#include <std/bastring.cc>

template class basic_string<char>;
template class string_char_traits<char>;
template istream& operator>>(istream&, basic_string<char>);

