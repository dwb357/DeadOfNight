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
#include "db.events.h"
#include "spells.h"
#include "spelltab.h"

#define OBJ_HASH	16383
OBJECT			next_obj = 1;
hash_header		obj_hash;
array_t			object_list;

#define	CHAR_HASH	16383
hash_header		mob_hash;
static CHARACTER	next_mob = 1;
array_t			character_list;		/* global l-list of chars */

#define ZO_DEAD  999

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

    for(int i = 0 ; i < MAX_MISC_TIMER ; ++i)
	if(ch->timers[i])
	{
	    delete ch->timers[i];
	    ch->timers[i] = 0;
	}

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


class tele_event_t : public event_t
{
public:
    tele_event_t(int room) : event_t("teleport %d", room)
    {
	m_room = room;
    }
    
    void	process(int when)
    {
	struct room_data*	rp;
	struct room_data*	dest;
	struct obj_data* obj;
	struct char_data* ch;
    
	if(!(rp = real_roomp(m_room)))
	{
	    print_log("invalid teleport source (%d)",
		      rp->tele_targ);
	    goto kill_event;
	}
    
	if(!(dest = real_roomp(rp->tele_targ)))
	{
	    print_log("invalid teleport target (%d) from room %d",
		      rp->tele_targ, m_room);
	    goto kill_event;
	}

	if(m_room == rp->tele_targ)
	{
	    print_log("invalid teleport to self (%d)", rp->tele_targ);
	    goto kill_event;
	}
    
	while((obj = rp->contents) != 0)
	{
	    obj_from_room(obj);
	    obj_to_room(obj, rp->tele_targ);
	}
    
	while((ch = rp->people) != 0)
	{
	    char_from_room(ch);
	    char_to_room(ch, rp->tele_targ);

	    if(IS_SET(rp->tele_mask, TELE_LOOK))
		do_look(ch, "", 15);

	    if(IS_SET(dest->room_flags, DEATH) && !IS_IMMORTAL(ch))
		do_death_trap(ch);
	}

	if(IS_SET(rp->tele_mask, TELE_RANDOM))
	    queue(next_pulse(number(1, 10) * 100), TRUE);
	else
	{
	kill_event:
	    delete this;
	    rp->tele_event = 0;
	}
    }

private:
    int		m_room;
};

class river_event_t : public event_t
{
public:
    river_event_t(int room) : event_t("river %d", room)
    {
	m_room = room;
    }

    void	process(int when)
    {
	struct room_data*	rp;
	int			rd;
	char			buf[256];
	struct char_data*	ch;
	struct char_data*	c;
	struct char_data*	next_ch;
	struct obj_data*	obj;
	int			targ;
    
	if(!(rp = real_roomp(m_room)) ||
	   ((rp->sector_type != SECT_WATER_NOSWIM) &&
	    (rp->sector_type != SECT_UNDERWATER)) ||
	   rp->river_speed <= 0)
	    goto kill_event;

	if(((rd = rp->river_dir) > 5) || (rd < 0))
	{
	    print_log("ILLEGAL RIVER (%d): bad dir %d", 
		      m_room, rp->river_dir);

	clear_river:
	    rp->river_speed = 0;
	    goto kill_event;
	}
    
	if(!rp->dir_option[rd])
	{
	    print_log("ILLEGAL RIVER (%d): no exit %d",
		      m_room, rp->river_dir);
	    goto clear_river;
	}

	if(!real_roomp(targ = rp->dir_option[rd]->to_room))
	{
	    print_log("ILLEGAL RIVER (%d): no destination %d",
		      m_room, targ);
	    goto clear_river;
	}

	while((obj = rp->contents) != 0)
	{
	    obj_from_room(obj);
	    obj_to_room(obj, targ);
	}

	sprintf(buf, "You drift %s\n\r", dirs[rd]);
    
	for(ch = rp->people ; ch ; ch = next_ch)
	{
	    next_ch = ch->next_in_room;

	    if(MOUNTED(ch) ||	/* wait for mount */
	       IS_AFFECTED(ch, AFF_FLYING)) /* flyers don't drift */
		continue;

	    for(c = ch ; c ; c = RIDDEN(c))
	    {
		if(c->fighting) /* stop combat */
		    stop_fighting(c);
	    
		send_to_char(buf, c);

		if(c == next_ch)
		    next_ch = c->next_in_room;

		char_from_room(c);
		char_to_room(c, targ);
		do_look(c, "", 15);
	    }
	}

	if(rp->people)		/* if anybody still in room resched */
	    queue(next_pulse(rp->river_speed), TRUE);
	else
	{
	kill_event:
	    delete this;
	    rp->river_event = NULL;
	}
    }

private:
    int		m_room;
};

void queue_teleports(room_data* rp, char_data* ch)
{
    if (MOBS_TRIGGER_TELEPORT || IS_PC(ch))
    {
	tele_event_t*	event;
	int		when;
	    
	/* if this is a teleport room and not already armed, arm it */
	if((rp->tele_cnt || rp->tele_time) && !rp->tele_event)
	{
	    if(IS_SET(rp->tele_mask, TELE_COUNT))
		when = next_pulse(rp->tele_cnt);
	    else
		when = next_pulse(rp->tele_time);

	    rp->tele_event = new tele_event_t(rp->number);
	    rp->tele_event->queue(when, TRUE);
	}
	
	if(!rp->river_event &&
	   ((rp->sector_type == SECT_WATER_NOSWIM) ||
	    (rp->sector_type == SECT_UNDERWATER)) &&
	   rp->river_speed)
	{
	    when = next_pulse(rp->river_speed);
	    
	    rp->river_event = new river_event_t(rp->number);
	    rp->river_event->queue(when, TRUE);
	}
    }
}

/* for queueing zones for update   */
class reset_q_element : public event_t
{
public:
    reset_q_element(int zone) : event_t("zone update %d", zone)
    {
	m_zone = zone;
    }

    void		process(int when)
    {
	if (zone_table[m_zone].reset_mode == 2 ||
	    is_empty(m_zone))
	{
	    reset_zone(m_zone, 0);

	    delete this;
	}
	else
	    queue(next_pulse(30), TRUE);
    }

private:
  int			m_zone;
};

/* update zone ages, queue for reset if necessary, and dequeue when possible */
void zone_update(void)
{
    int i;
    /* enqueue zones */
  
    for (i = 0; i <= top_of_zone_table; i++)
    {
	if(!zone_table[i].reset_mode)
	    continue;

	if((zone_table[i].age != ZO_DEAD) &&
	   (zone_table[i].age++ > zone_table[i].lifespan))
	{
#if QUEUE_RESETS
	    reset_q_element *update_u = new reset_q_element(i);

	    zone_table[i].age = ZO_DEAD;

	    update_u->queue(next_pulse(number(1, PULSE_PER_MUD_HOUR)));
#else
	    if(zone_table[i].reset_mode == 2 || is_empty(i))
		reset_zone(i, 0);
#endif
	}
    }
}

affected_type::affected_type(
    char_data* holder, char_data* caster, 
    int spell_type, word aff_type, 
    word duration, int mana_cost,
    ...	// byte location, dword modifier, FLAGS bitvector,
    ) : event_t("affect: ch(%s) skill(%s)",
		GET_NAME(holder), spell_name(aff_type))
{
    va_list	args;

    init(holder, caster, spell_type, aff_type, duration, mana_cost);

    va_start(args, mana_cost);
    set_affects(args);
    va_end(args);

    apply(holder);
}

affected_type::affected_type(
    char_data* holder, char_data* caster, 
    int spell_type, word aff_type, 
    word duration, int mana_cost,
    va_list args
    ) : event_t("affect: ch(%s) skill(%s)",
		GET_NAME(holder), spell_name(aff_type))
{
    init(holder, caster, spell_type, aff_type, duration, mana_cost);

    set_affects(args);

    apply(holder);
}

affected_type::affected_type(
    char_data* holder, char_data* caster, 
    int spell_type, word aff_type, 
    word duration, int mana_cost,
    int count, raw_affect* affs
    ) : event_t("affect: ch(%s) skill(%s)",
		GET_NAME(holder), spell_name(aff_type))
{
    init(holder, caster, spell_type, aff_type, duration, mana_cost);

    set_affects(count, affs);

    apply(holder);
}

affected_type::~affected_type(void)
{
    remove();
}

void affected_type::init(
    char_data* holder, char_data* caster, 
    int spell_type, word aff_type, 
    word duration, int mana_cost
)
{
    assert(holder);

    m_holder = 0;
    m_caster = caster ? caster->myIdent : 0;
    m_type = aff_type;
    m_next = 0;

    if((spell_type == SPELL_TYPE_SPELL ||
       spell_type == SPELL_TYPE_SONG) &&
       (IS_PC(caster) || (holder == caster)))
    {
	m_duration = 0;
	m_mana_cost = mana_cost;
    }
    else
    {
	m_duration = duration;
	m_mana_cost = 0;
    }
}

void affected_type::set_affects(va_list args)
{
    va_list ptr;
    int count;
    raw_affect* aff;
    byte location;

    for(ptr = args, count = 0 ; va_arg(ptr, byte) != APPLY_LAST ; count++)
    {
	va_arg(ptr, dword);
	va_arg(ptr, FLAGS);
    }

    m_count = count;
    m_affs = new raw_affect[count];

    for(ptr = args, aff = m_affs ; 
	(location = va_arg(ptr, byte)) != APPLY_LAST ; 
	count++, aff++)
    {
	assert(location >= APPLY_NONE && location <= APPLY_DRUNK);
	aff->m_location = location;
	aff->m_modifier = va_arg(ptr, dword);
	aff->m_bitvector = va_arg(ptr, FLAGS);
    }
}

void affected_type::set_affects(int count, raw_affect* affs)
{
    raw_affect* ptr;

    m_count = count;
    m_affs = new raw_affect[count];

    for(ptr = m_affs ; count > 0 ; count--, ptr++, affs++)
	*ptr = *affs;
}

void affected_type::apply(char_data* ch)
{
    m_next = ch->affected;
    ch->affected = this;

    m_holder = ch;

    affect();
}

void affected_type::remove(void)
{
    char_data*		ch = holder();
    affected_type**	ptr;

    if(!ch)
	return;

    assert(ch->affected);
  
    for(ptr = &ch->affected ; *ptr && *ptr != this ; ptr = &(*ptr)->m_next)
	;

    if(*ptr == this)
    {
	unaffect();
	*ptr = (*ptr)->m_next;
    }
}

void affected_type::affect(void)
{
    for(int i = 0 ; i < m_count ; ++i)
	affect_modify(holder(), m_affs[i].m_location, m_affs[i].m_modifier, 
		      m_affs[i].m_bitvector, TRUE);
}

void affected_type::unaffect(void)
{
    for(int i = 0 ; i < m_count ; ++i)
	affect_modify(holder(), m_affs[i].m_location, m_affs[i].m_modifier, 
		      m_affs[i].m_bitvector, FALSE);
}

void affected_type::modifier(int i, dword nval)
{
    unaffect();
    m_affs[i].m_modifier = nval;
    affect();
}

void affected_type::abandon(void)
{
    m_caster = 0;
}

void affected_type::process(int)
{
    pay_costs();

    if(m_duration < 0)
	expire();
    else
	requeue();
}

void affected_type::expire(void)
{
    show_expire();
    do_expire();
    delete this;
}

void affected_type::show_expire(void)
{
    char_data* h = holder();

    if(h &&
       (m_type > 0) && 
       (m_type <= MAX_SKILLS) &&
       (!m_next || (m_next->m_type != m_type)) &&
       (*spell_wear_off_msg[m_type]))
	print_ch(h, "%s\n\r", spell_wear_off_msg[m_type]);
}

void affected_type::do_expire(void)
{
}

void affected_type::requeue(void)
{
    queue(next_pulse(PULSE_PER_MUD_HOUR), TRUE);
}

void affected_type::pay_costs(void)
{
    char_data*	c = caster();
    char_data*	h = holder();

    if(m_mana_cost)
    {
	if(m_duration > 0)
	    m_duration--;

	if(c && 
	   GET_MANA(c) > m_mana_cost &&
	   same_zone(h, c))
	    use_mana(c, m_mana_cost);
	else
	    m_duration = -1;
    }
    else
	m_duration--;
}

