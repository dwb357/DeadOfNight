/*
 * Copr. 1996 David W. Berry -- All Rights Reserved
*
 */

#include "config.h"

#include <stdio.h>
#include <assert.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "constants.h"
#include "utility.h"
#include "handler.h"
#include "act.h"
#include "multiclass.h"
#include "trap.h"
#include "fight.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "timers.h"
#include "periodic.h"
#include "hash.h"
#include "actor.h"
#include "sound.h"
#include "mobact.h"
#include "ringlog.h"

#define OBJ_HASH	16383
OBJECT			next_obj = 1;
hash_header		obj_hash;
array_t			object_list;

#define	CHAR_HASH	16383
hash_header		mob_hash;
static CHARACTER	next_mob = 1;
array_t			character_list;		/* global l-list of chars */

class mob_sound_proc : public mobile_event
{
public:
    mob_sound_proc(char_data* mob)
	: mobile_event(mob, "sound")
    {
	mob->timers[SOUND_TIMER] = this;
    }
    ~mob_sound_proc(void)
    {
	struct char_data* ch = mob();
	if(ch)
	    ch->timers[SOUND_TIMER] = 0;
    }

    void process(int)
    {
	char buffer[256];
	struct char_data* ch = mob();
    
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
		    MakeNoise(ch->in_room, buffer, 
			      "You hear a loud snore nearby.\n\r");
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

	queue(next_pulse(PULSE_SOUND), TRUE);
    }
};

class mobact : public mobile_event
{
public:
    mobact(char_data* mob) :
	mobile_event(mob, "mobact")
    {
	mob->timers[ACTIVITY_TIMER] = this;
    }
    ~mobact(void)
    {
	char_data*	ch = mob();
	if(ch)
	    ch->timers[ACTIVITY_TIMER] = 0;
    }

    void process(int when)
    {
	struct char_data*	m = mob();
	char		died[256];
    
	strcpy(died, GET_NAME(m));
    
	BEGIN_ACTOR(m)
	    {
		mobile_activity(m);
	    }
	ACTOR_FAILED
	    {
		ring_log(0, "%s: died in mobact\n", died);
		m = NULL;
	    }
	END_ACTOR;

	if(m)
	    queue_mobile_activity(m);
	else
	    delete this;
    }
};

class obj_sound_event : public object_event
{
public:
    obj_sound_event(obj_data* obj)
	: object_event(obj, "obj_sound")
    {
	obj->sound_timer = this;
    }
    ~obj_sound_event(void)
    {
	obj_data*	o = obj();
	if(o)
	    o->sound_timer = 0;
    }

    void process(int)
    {
	struct obj_data* j = obj();
	int room;
    
	if(!j)
	{
	    delete this;
	    return;
	}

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

	requeue();
    }

    void requeue(void)
    {
	struct obj_data* j = obj();
	queue(next_pulse(j->value[0]), TRUE);
    }
};

void obj_to_world(struct obj_data* obj)
{
    char		buf[256];
    static int		initted = 0;
    
    if(!initted)
    {
	initted++;
	array_init(&object_list, 8196, 1024);
	init_hash_table(&obj_hash, 0, OBJ_HASH);
    }
    
    array_insert(&object_list, obj);

    obj->myIdent = next_obj++;
    hash_enter(&obj_hash, obj->myIdent, obj);
	
    if((ITEM_TYPE(obj) == ITEM_AUDIO) && obj->value[0])
	(new obj_sound_event(obj))->requeue();

    if(ITEM_TYPE(obj) == ITEM_CONTAINER && obj->value[0] == 1)
	(new corpse_timer(obj))->requeue();
	   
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
	delete obj->corpse_timer;
    
    if(obj->sound_timer)
	delete obj->sound_timer;
    
    if(count_objects && (obj->item_number > 0))
	obj_index[obj->item_number].number--;
}

struct char_data*	FindChar(CHARACTER id)
{
    return id ? (struct char_data*) hash_find(&mob_hash, id) : 0;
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

    for(i = 0 ; i <= top_of_mobt ; ++i)
    {
	if(mob_index[i].proto)
	    delete (mob_data*) mob_index[i].proto;
    }
    
    kill_index(mob_index, top_of_mobt);

    array_kill(&character_list);

    destroy_hash_table(&mob_hash, NULL);
}


void char_to_world(struct char_data* ch)
{
    static int	initted = 0;
    
    if(!initted)
    {
	initted++;
	array_init(&character_list, 8196, 1024);
	init_hash_table(&mob_hash, 0, CHAR_HASH);
    }
    
    if(ch->nr >= 0)
    {
	mob_index[ch->nr].number++;
	mob_count++;
    }

    array_insert(&character_list, ch);

    ch->myIdent = next_mob++;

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
	    delete (obj_data*) obj_index[i].proto;
    }
    
    kill_index(obj_index, top_of_objt);

    array_kill(&object_list);
}

/*search the entire world for an object number, and return a pointer  */
struct obj_data *get_obj_num(int nr)
{
    struct obj_data *i;

    EACH_OBJECT(iter, i)
    {
	if (i->item_number == nr) 
	    break;
    }
    END_AITER(iter);
    
    return i;
}

struct obj_data*	FindObject(OBJECT id)
{
    return id ? (struct obj_data*) hash_find(&obj_hash, id) : 0;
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




void queue_mobile_activity(struct char_data* mob)
{
    long       	when;
    char*	mesg = NULL;
    char	buf[256];
    
    /* if we're a pc, don't bother */
    if(IS_PC(mob)) 
    {
	cancel_mobile_activity(mob);
	return;
    }

    /* if time isn't needed, or is no longer needed, cancel
       any pending activity */
    if((when = next_mobile_activity(mob)) < 0)
    {
	cancel_mobile_activity(mob);
	return;
    }
    
    if(!mob->timers[ACTIVITY_TIMER])
    {
	new mobact(mob);
	when = number(1, when + 1);
    }	    

    /* if we're not queued, go ahead and queue it */
    if(!mob->timers[ACTIVITY_TIMER]->queued())
	mob->timers[ACTIVITY_TIMER]->queue(next_pulse(when), TRUE);
}

void cancel_mobile_activity(struct char_data* mobile)
{
    if(mobile->timers[ACTIVITY_TIMER])
	delete mobile->timers[ACTIVITY_TIMER];
}


