/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/04/06 22:27:46 $
*  $Revision: 1.32 $
 */

#include "config.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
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
#include "sound.h"
#include "actor.h"
#include "util_mem.h"
#include "utils.h"
#include "mobact.h"
#include "ringlog.h"
#include "timers.h"
#include "util_str.h"

/* globals */
long mob_count=0;
long unique_mob = 0;
FILE *mob_f;			/* file containing mob prototypes  */
struct index_data *mob_index;	/* index table for mobile file     */
int top_of_mobt = 10000;	/* top of mobile index table       */
array_t character_list;		/* global l-list of chars          */

static CHARACTER	next_id = 1;

#define	CHAR_HASH	16383
hash_header		mob_hash;

typedef struct 
{
    event_t		event;
    struct char_data*	mob;
} mob_event_t;

/*
**  distributed monster stuff
*/
int mob_tick_count=0;

/* forward declarations */
struct char_data* read_mobile(int nr);
struct char_data* parse_mobile(FILE* fp, int nr);
struct char_data* clone_mobile(struct char_data* mob);
struct char_data* create_mobile(void);
void clone_opinion(Opinion* op);

int mob_proc(mob_event_t* event, long when);
void cancel_mobile_activity(struct char_data* mobile);
void queue_mobile_activity(struct char_data* mob);
int next_mobile_activity(struct char_data* mob);

void ComputeExp(struct char_data* mob);

void boot_mobiles(const char* file)
{
    array_init(&character_list, 8196, 1024);

    init_hash_table(&mob_hash, 0, CHAR_HASH);
    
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
    
#if 0
    if(!mob_index[rl].proto)
	mob_index[rl].proto = read_mobile(rl);
    
    if(mob_index[rl].proto)
	mob = clone_mobile((struct char_data*) mob_index[rl].proto);
    else
	mob = 0;
#else
    mob = read_mobile(rl);
#endif
    
    if(mob)
    {
	char_to_world(mob);
    }
    
	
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
  
    CREATE(mob, struct char_data, 1);
    clear_char(mob);
    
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
	
	mob->max_mana = 10;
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
	    mob->apply_saving_throw[i] = MAX(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);
    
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
	mob->max_level = lev;
	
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
    
	
	mob->max_mana = 10;   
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
	    mob->sounds = ss_fread(mob_f);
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
	    mob->apply_saving_throw[i] = MAX(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);
    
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
	mob->max_hit = number(cnt, size);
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
	mob->hitroll = MAX(1, GET_LEVEL(mob,WARRIOR_LEVEL_IND)-3);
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

	case 'S':
	    mob->sounds = ss_fread(mob_f);
	    break;
	    
	case 'F':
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

int mob_sound_proc(mob_event_t* event, long)
{
    char buffer[256];
    struct char_data* ch = event->mob;
    
    if(!number(0, 5))
    {
	if (ch->default_pos > POSITION_SLEEPING)
	{
	    if (GET_POS(ch) > POSITION_SLEEPING)
	    {
		/*
		 *  Make the sound;
		 */
		MakeNoise(ch->in_room,
			  ss_data(ch->sounds),
			  ss_data(ch->distant_snds));
	    }
	    else if (GET_POS(ch) == POSITION_SLEEPING)
	    {
		/*
		 * snore 
		 */	 
		sprintf(buffer, "%s snores loudly.\n\r", GET_NAME(ch));
		MakeNoise(ch->in_room, buffer, "You hear a loud snore nearby.\n\r");
	    }
	}
	else if (GET_POS(ch) == ch->default_pos)
	{
	    /*
	     * Make the sound
	     */       
	    MakeNoise(ch->in_room,
		      ss_data(ch->sounds),
		      ss_data(ch->distant_snds));
	}
    }

    event_queue_pulse((event_t*) event,
		      next_pulse(PULSE_SOUND),
		      (event_func) mob_sound_proc,
		      NULL);

    return 1;
}

void purge_mobiles(void)
{
    struct char_data*	ch;
    
    EACH_CHARACTER(iter, ch)
    {
	BEGIN_ACTOR(ch)
	{
	    fprintf(stderr, "Undeleted character: %s\n", GET_IDENT(ch));
	    extract_char(ch);
	}
	END_ACTOR;
    }
    END_AITER(iter);

    kill_index(mob_index, top_of_mobt);

    array_kill(&character_list);

    destroy_hash_table(&mob_hash, NULL);
}

void char_to_world(struct char_data* ch)
{
    if(ch->nr >= 0)
    {
	mob_index[ch->nr].number++;
	mob_count++;
    }

    array_insert(&character_list, ch);

    ch->myIdent = next_id++;

    hash_enter(&mob_hash, ch->myIdent, ch);

    queue_mobile_activity(ch);

    OccurToMob(ch, 0, occurCreate, 0, NULL);
}

void char_from_world(struct char_data* ch)
{
    OccurToMob(ch, 0, occurDelete, 0, NULL);
    
    if(ch->nr >= 0)
    {
	mob_index[ch->nr].number--;
	mob_count--;
    }
    
    cancel_mobile_activity(ch);

    hash_remove(&mob_hash, ch->myIdent);

    array_delete(&character_list, ch);
}

struct char_data*	FindChar(CHARACTER id)
{
    return id ? (struct char_data*) hash_find(&mob_hash, id) : 0;
}

void queue_mobile_activity(struct char_data* mob)
{
    long       	when;
    char*	mesg = NULL;
    char	buf[256];
    
    /* if time isn't needed, or is no longer needed, cancel
       any pending activity */
    if((when = next_mobile_activity(mob)) < 0)
    {
	if(mob->timers[ACTIVITY_TIMER])
	{
	    ring_log(0, "discard mobact(%lx) for %s\n",
		     mob->timers[ACTIVITY_TIMER], GET_NAME(mob));
	    cancel_mobile_activity(mob);
	}
	return;
    }
    
    if(!mob->timers[ACTIVITY_TIMER])
    {
	mob_event_t*	event;

	CREATE(event, mob_event_t, 1);
	event->mob = mob;
	mob->timers[ACTIVITY_TIMER] = (event_t*) event;

	sprintf(buf, "mobact %s", GET_NAME(mob));
	mesg = buf;

	when = number(1, when + 1);
	
	ring_log(0, "create mobact(%lx) for %s\n",
		 mob->timers[ACTIVITY_TIMER], GET_NAME(mob));
    }	    

    /* if we're not queued, go ahead and queue it */
    if(!mob->timers[ACTIVITY_TIMER]->list.list)
    {
	ring_log(0, "queue mobact(%lx) for %s\n",
		 mob->timers[ACTIVITY_TIMER], GET_NAME(mob));
	event_queue_pulse(mob->timers[ACTIVITY_TIMER], next_pulse(when),
			  (event_func) mob_proc, mesg);
    }
}

void cancel_mobile_activity(struct char_data* mobile)
{
    if(mobile->timers[ACTIVITY_TIMER])
    {
	ring_log(0, "cancel mobact(%lx) for %s\n",
		 mobile->timers[ACTIVITY_TIMER], GET_NAME(mobile));
	event_cancel(mobile->timers[ACTIVITY_TIMER], 1);
	mobile->timers[ACTIVITY_TIMER] = 0;
    }
}

int mob_proc(mob_event_t* event, long)
{
    struct char_data*	mob = event->mob;
    char		died[256];
    
    strcpy(died, GET_NAME(mob));
    
    BEGIN_ACTOR(mob)
    {
	mobile_activity(mob);
    }
    ACTOR_FAILED
    {
	ring_log(0, "%s: died in mobact\n", died);
	mob = NULL;
    }
    END_ACTOR;

    if(mob)
	queue_mobile_activity(mob);

    return 1;
}

#define MOBILE_TIME	(PULSE_MOBILE * TICK_WRAP_COUNT)

int next_mobile_activity(struct char_data* mob)
{
    struct room_data*	rp;
    long		flags = 0;
    
    /* if we're hunting, make it quicker... */
    if(mob->hunt_info)
	return PULSE_MOBILE;
    
    if(IS_PC(mob))
	return -1;

    /* if there's a special proc and it gets idles */
    if(IS_SET(mob->mob_act, ACT_IDLE) && mob->specials)
	return MOBILE_TIME;
    
    /* stuff that always get's time */
    if(IS_SET(mob->mob_act, ACT_SCAVENGER))
	return MOBILE_TIME;

    /* find out where we are */
    rp = real_roomp(mob->in_room);

    /* these require somebody in the room */
    if(rp && (flags = (mob->mob_act & 
		       (ACT_AFRAID | ACT_HATEFUL | ACT_GUARDIAN |
			ACT_META_AGG | ACT_AGGRESSIVE))))
    {
	struct char_data*	targ;
	
	/* if we're just AGG then we gotta have a pc in the
	   room, otherwise anybody will do, AFRAID, HATEFUL,
	   and GUARDIAN should really check for an appropriate
	   target, but... */
	flags = flags != ACT_AGGRESSIVE;

	for(targ = rp->people ; targ ; targ = targ->next_in_room)
	{
	    if((targ != mob) && (flags || IS_PC(targ)))
		return MOBILE_TIME;
	}
    }
    
    /* wandering mobs always get pulses, this should probably
       be optimized later so that STAY_ZONE wanders only wander
       when the zone is occupied, but that would require us to
       reactivate all mobs in a zone whenever a player changes
       zones */
    if(!IS_SET(mob->mob_act, ACT_SENTINEL))
       return MOBILE_TIME;
    
    if(mob->fighting && mob->specials)
	return MOBILE_TIME;
    
    return -1;
}


struct char_data* clone_mobile(struct char_data* mob)
{
    struct char_data*	clone;
    int			i;
    
    clone = create_mobile();
    
    /* copy the majority of the fields */
    *clone = *mob;
    
    /* fix up opinion fields */
    clone_opinion(&clone->hates);
    clone_opinion(&clone->fears);
    
    /* fix up strings */
    clone->name = ss_share(clone->name);
    clone->short_descr = ss_share(clone->short_descr);
    clone->long_descr = ss_share(clone->long_descr);
    if(clone->title)
	clone->title = ss_share(clone->title);
    if(clone->sounds)
	clone->sounds = ss_share(clone->sounds);
    if(clone->distant_snds)
	clone->distant_snds = ss_share(clone->distant_snds);
    if(clone->prompt)
	clone->prompt = str_dup(clone->prompt);
    clone->hostname = 0;
    
    /* just to make sure... */
    clone->binding = 0;
    clone->binded_by = 0;
    clone->ridden_by = 0;
    clone->mounted_on = 0;
    clone->followers = 0;
    clone->master = 0;
    clone->fighting = 0;
    clone->hunting = 0;
    
    /* clone all the skills */
    if(clone->skills)
    {
	CREATE(clone->skills, struct char_skill_data, MAX_SKILLS);
	memcpy(clone->skills, mob->skills, 
	       MAX_SKILLS * sizeof(struct char_skill_data));
    }
    
    /* no affects yet */
    clone->affected = 0;
    
    /* no equipment */
    for(i = 0 ; i < MAX_WEAR ; ++i)
	clone->equipment[i] = 0;
    clone->carrying = 0;
    
    /* not connected */
    clone->desc = 0;
    clone->orig = 0;
    clone->curr = 0;
    clone->next_in_room = 0;

    /* no timers */
    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
	clone->timers[i] = 0;
    
    /* copy the special procs */
    SpecialProc** dest = &clone->specials;
    for(SpecialProc* p = mob->specials ; p ; p = p->next)
    {
	SpecialProc* n;
	
	CREATE(n, SpecialProc, 1);
	*n = *p;
	
	*dest = n;
	dest = &n->next;

	n->extra = 0;
    }
    *dest = 0;
    
    return clone;
}

struct char_data* create_mobile(void)
{
    struct char_data*	mob;
    
    CREATE(mob, struct char_data, 1);
    clear_char(mob);
    
    return mob;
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
