/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/07/18 06:05:46 $
*  $Revision: 1.24 $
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

/* put an object in an object (quaint)  */
void obj_to_obj(struct obj_data *obj, struct obj_data *obj_to)
{
    struct obj_data *tmp_obj;
  
    obj->next_content = obj_to->contains;
    obj_to->contains = obj;
    obj->in_obj = obj_to;
    /*  
       (jdb)  hopefully this will fix the object problem   
       */
    obj->carried_by = 0;
    obj->equipped_by = 0;
  
    for(tmp_obj = obj_to ; tmp_obj ; tmp_obj = tmp_obj->in_obj)
    {
	tmp_obj->cont_weight += GET_OBJ_WEIGHT(obj);

	if(tmp_obj->carried_by)
	    IS_CARRYING_W(tmp_obj->carried_by) += GET_OBJ_WEIGHT(obj);
    }

    if(!obj->loader)
	obj->loader = ss_share(obj_to->loader);
}


/* remove an object from an object */
void obj_from_obj(struct obj_data *obj)
{
    struct obj_data *tmp, *obj_from;

    assert(!obj->carried_by && !obj->equipped_by && obj->in_room == NOWHERE);
  
    if (obj->in_obj) {
	obj_from = obj->in_obj;
	if (obj == obj_from->contains) /* head of list */
	    obj_from->contains = obj->next_content;
	else {
	    for (tmp = obj_from->contains; 
		 tmp && (tmp->next_content != obj);
		 tmp = tmp->next_content); /* locate previous */
      
	    if (!tmp) {
		perror("Fatal error in object structures.");
		abort();
	    }
      
	    tmp->next_content = obj->next_content;
	}
        
	for(tmp = obj->in_obj ; tmp ; tmp = tmp->in_obj)
	{
	    tmp->cont_weight -= GET_OBJ_WEIGHT(obj);

	    if(tmp->carried_by)
		IS_CARRYING_W(tmp->carried_by) -= GET_OBJ_WEIGHT(obj);
	}

	obj->in_obj = 0;
	obj->next_content = 0;
    } else {
	perror("Trying to object from object when in no object.");
	abort();
    }
}



/* put an object in a room */
void obj_to_room(struct obj_data *object, int room)
{
    struct room_data* roomp;

    if (room == -1)
	room = 4;

    assert(object && !object->equipped_by && object->eq_pos == -1);

    if(!(roomp = real_roomp(room)))
    {
	print_log("obj_to_room: room doesn't exist: %d", room);
	return;
    }
  
    if (object->in_room > NOWHERE) 
	obj_from_room(object);

    object->next_content = roomp->contents;
    roomp->contents = object;
    object->in_room = room;
    object->carried_by = 0;
    object->equipped_by = 0;	/* should be unnecessary */

    if(IS_SET(object->extra_flags, ITEM_GLOW))
	roomp->light += glow_brightness;
    if(GET_ITEM_TYPE(object) == ITEM_LIGHT)
	roomp->light += object->value[3];

    if(!object->loader)
	object->loader = ss_make("system");

    // notify the room
    OccurToRoom(roomp, NULL, occurDropped, 0, (char*) object);
}


/* Take an object from a room */
void obj_from_room(struct obj_data *object)
{
    struct obj_data *i;
    struct room_data* rp;
    
    /* remove object from room */

    if (!(rp = real_roomp(object->in_room)))
    {
	if (object->carried_by || object->equipped_by) {
	    log("Eek.. an object was just taken from a char, instead of a room");
	    abort();
	}
	return;			/* its not in a room */
    }
  
    if(object == rp->contents)
	rp->contents = object->next_content;
    else			/* locate previous element in list */
    {
	for(i = rp->contents ; i && i->next_content != object ; 
	    i = i->next_content)
	    ;
	
      
	if (i) {
	    i->next_content = object->next_content;
	} else {
	    log("Couldn't find object in room");
	    abort();
	}
    }
  
    object->in_room = NOWHERE;
    object->next_content = 0;

    if(object)
    {
	if(IS_SET(object->extra_flags, ITEM_GLOW))
	    rp->light -= glow_brightness;
	if(GET_ITEM_TYPE(object) == ITEM_LIGHT)
	    rp->light -= object->value[3];
    }

    // notify the room
    OccurToRoom(rp, NULL, occurPicked, 0, (char*) object);
}


void raw_equip(struct char_data* ch, struct obj_data* obj, int pos)
{
    int j;
    struct room_data* rp;
    
    ch->equipment[pos] = obj;
    obj->equipped_by = ch;
    obj->eq_pos = pos;
  
    if (GET_ITEM_TYPE(obj) == ITEM_ARMOR)
	GET_AC(ch) -= apply_ac(ch, pos);
  
    for(j=0; j<MAX_OBJ_AFFECT; j++)
	affect_modify(ch, obj->affected[j].location,
		      obj->affected[j].modifier, 0, TRUE);

    if (GET_ITEM_TYPE(obj) == ITEM_WEAPON) {
        if (IsRacialWeapon(ch, obj) &&
	    (pos == WEAR_ONHAND || pos == WEAR_OFFHAND)) {
          GET_DAMROLL(ch) += 2;
          GET_HITROLL(ch) += 2;
        }   
	/* some nifty manuevering for strength */
	if (IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_POLYSELF))
	    GiveMinStrToWield(obj, ch);
    }
	
    if((rp = real_roomp(ch->in_room)))
    {
	if(IS_SET(obj->extra_flags, ITEM_GLOW))
	    rp->light += glow_brightness;
	if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
	    rp->light += obj->value[3];
    }

    if(!obj->loader)
	obj->loader = ss_share(real_character(ch)->name);
}    

struct obj_data *unequip_char(struct char_data *ch, int pos)
{
    int j;
    struct obj_data *obj;
    struct room_data* rp;
    
    assert(pos>=0 && pos<MAX_WEAR);
    /* assert(ch->equipment[pos]); */
    if(!ch->equipment[pos]) {
	print_log("Trying to unequip something that is not there from %s position: %d",GET_NAME(ch),pos);
	return NULL;
    }
  
    obj = ch->equipment[pos];

    assert(!obj->in_obj && obj->in_room == NOWHERE && !obj->carried_by);

    if (GET_ITEM_TYPE(obj) == ITEM_ARMOR)
	GET_AC(ch) += apply_ac(ch, pos);
  
    if (GET_ITEM_TYPE(obj) == ITEM_WEAPON && IsRacialWeapon(ch, obj)) {
      GET_DAMROLL(ch) -= 2;
      GET_HITROLL(ch) -= 2;
    }

    ch->equipment[pos] = 0;
    obj->equipped_by = 0;
    obj->eq_pos = -1;
  
    for(j=0; j<MAX_OBJ_AFFECT; j++)
	affect_modify(ch, obj->affected[j].location,
		      obj->affected[j].modifier, 0, FALSE);

	
    if((rp = real_roomp(ch->in_room)))
    {
	if(IS_SET(obj->extra_flags, ITEM_GLOW))
	    rp->light -= glow_brightness;
	if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
	    rp->light -= obj->value[3];
    }

    return(obj);
}


/* move a player out of a room */
void char_from_room(struct char_data *ch)
{
    struct char_data **i;
    struct room_data *rp;
    int			j;
    
    if (ch->in_room == NOWHERE) 
    {
	log("NOWHERE extracting char from room (char_from_room)");
	return;
    }
  
    rp = real_roomp(ch->in_room);
    if (rp==NULL) {
	print_log("ERROR: char_from_room: %s was not in a valid room (%ld)",
		  GET_NAME(ch), ch->in_room);
	return;
    }
  
    if(!IS_SET(ch->mob_act, ACT_LURKER))
	i = &rp->people;
    else
	i = &rp->lurkers;
    
    while(*i && *i != ch)
	i = &(*i)->next_in_room;
    
    if(*i == NULL)
    {
	print_log("char_from_room: char (%s) not in room #%d\n",
		  GET_NAME(ch), ch->in_room);
	return;
    }
    
    stop_fighting(ch);
    stop_opponents(ch, ch->in_room);

    if(!IS_SET(ch->mob_act, ACT_LURKER))
    {
	if(IS_PC(ch))
	{
	    if(zone_table)
		zone_table[rp->zone].pcs_in_zone--;
	    rp->pcs_in_room--;
	}

	OccurToRoom(rp, ch, occurLeft, 0, NULL);
	
	for(struct char_data* tch = rp->people ; tch ; tch = tch->next_in_room)
	    if(tch != ch)
		OccurToMob(tch, ch, occurLeft, 0, NULL);

	for(struct obj_data* obj = rp->contents ; obj ; obj = obj->next_content)
	    OccurToObj(obj, ch, occurLeft, 0, NULL);
	    
	rp->mob_count--;
    
	for(j = 0 ; j < MAX_WEAR ; ++j)
	{
	    struct obj_data*	obj = ch->equipment[j];
	
	    if(obj)
	    {
		if(IS_SET(obj->extra_flags, ITEM_GLOW))
		    rp->light -= glow_brightness;
		if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
		    rp->light -= obj->value[3];
	    }
	}

	OccurToMob(ch, NULL, occurLeft, 0, NULL);
    }
    else
	REMOVE_BIT(ch->mob_act, ACT_LURKER);
    
    /* remove from the list */
    *i = ch->next_in_room;

    ch->in_room = NOWHERE;
    ch->next_in_room = 0;
}


typedef struct 
{
    event_t	event;
    int		room;
} tele_event_t;

int tele_event_proc(tele_event_t* event, long)
{
    struct room_data*	rp;
    struct room_data*	dest;
    struct obj_data* obj;
    struct char_data* ch;
    
    if(!(rp = real_roomp(event->room)))
    {
	print_log("invalid teleport source (%d)",
		rp->tele_targ);
	goto kill_event;
    }
    
    if(!(dest = real_roomp(rp->tele_targ)))
    {
	print_log("invalid teleport target (%d) from room %d",
		  rp->tele_targ, event->room);
	goto kill_event;
    }

    if(event->room == rp->tele_targ)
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
    {
	event_queue_pulse((event_t*) event,
			  next_pulse(number(1, 10) * 100),
			  (event_func) tele_event_proc,
			  NULL);

	return 1;
    }
    else
    {
    kill_event:
      event_free(rp->tele_event);
      rp->tele_event = 0;
    }

    return 0;
}

int river_event_proc(tele_event_t* event, long)
{
    struct room_data*	rp;
    int			rd;
    char		buf[256];
    struct char_data*	ch;
    struct char_data*	c;
    struct char_data*	next_ch;
    struct obj_data*	obj;
    int			targ;
    
    if(!(rp = real_roomp(event->room)) ||
       ((rp->sector_type != SECT_WATER_NOSWIM) &&
	(rp->sector_type != SECT_UNDERWATER)) ||
       rp->river_speed <= 0)
      goto kill_event;

    if(((rd = rp->river_dir) > 5) || (rd < 0))
    {
	print_log("ILLEGAL RIVER (%d): bad dir %d", 
		  event->room, rp->river_dir);

    clear_river:
	rp->river_speed = 0;
	goto kill_event;
    }
    
    if(!rp->dir_option[rd])
    {
	print_log("ILLEGAL RIVER (%d): no exit %d",
		  event->room, rp->river_dir);
	goto clear_river;
    }

    if(!real_roomp(targ = rp->dir_option[rd]->to_room))
    {
	print_log("ILLEGAL RIVER (%d): no destination %d",
		event->room, targ);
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
    {
	event_queue_pulse((event_t*) event,
			  next_pulse(rp->river_speed),
			  (event_func) river_event_proc,
			  NULL);

	return 1;
    }
    else
    {
    kill_event:
      event_free(rp->river_event);
      rp->river_event = NULL;
    }

    return 0;
}

/* place a character in a room */
void char_lurk_room(struct char_data* ch, int room)
{
    struct room_data	*rp;
    
    rp = real_roomp(room);
    if (!rp) 
    {
	room = 0;
	rp = real_roomp(room);
	if (!rp) 
	{
	    slog("Unknown room number for char_to_room");
	    exit(0);
	}
    }

    ch->next_in_room = rp->lurkers;
    rp->lurkers = ch;
    ch->in_room = room;

    SET_BIT(ch->mob_act, ACT_LURKER);
    
    update_regens(ch, updateAll);
}

void char_to_room(struct char_data *ch, int room)
{
    struct room_data	*rp;
    struct char_data*	mob;
    struct obj_data*	obj;
    char		buf[256];
    
    if(ch->in_room != NOWHERE)
	print_log("moving %s from %d to %d (this is bad :)",
		  GET_NAME(ch), ch->in_room, room);
	
    rp = real_roomp(room);
    if (!rp) 
    {
	room = 0;
	rp = real_roomp(room);
	if (!rp) 
	{
	    slog("Unknown room number for char_to_room");
	    exit(0);
	}
    }

    ch->next_in_room = rp->people;
    rp->people = ch;
    ch->in_room = room;

    if(IS_PC(ch))
    {
	if(zone_table)
	    zone_table[rp->zone].pcs_in_zone++;
	rp->pcs_in_room++;
    }
    rp->mob_count++;
    
    // notify the room
    OccurToRoom(rp, ch, occurEnter, 0, NULL);
    
    // start up any mobs in the room
    for(mob = rp->people ; mob ; mob = mob->next_in_room)
	if(!IS_PC(ch) && !mob->timers[ACTIVITY_TIMER])
	{
	    OccurToMob(mob, ch, occurEnter, 0, NULL);
	    queue_mobile_activity(mob);
	}
    
    // notify any objects in the room
    for(obj = rp->contents ; obj ; obj = obj->next_content)
	OccurToObj(obj, ch, occurEnter, 0, NULL);
    
    for(int i = 0 ; i < MAX_WEAR ; ++i)
    {
	struct obj_data*	obj = ch->equipment[i];
	
	if(obj)
	{
	    if(IS_SET(obj->extra_flags, ITEM_GLOW))
		rp->light += glow_brightness;
	    if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
		rp->light += obj->value[3];
	}
    }

    OccurToMob(ch, NULL, occurEnter, 0, NULL);
    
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

	    CREATE(event, tele_event_t, 1);

	    event->room = room;

	    sprintf(buf, "teleport %d", room);
	    rp->tele_event = event_queue_pulse((event_t*) event, when,
					       (event_func) tele_event_proc,
					       buf);
	}
	
	if(!rp->river_event &&
	   ((rp->sector_type == SECT_WATER_NOSWIM) ||
	    (rp->sector_type == SECT_UNDERWATER)) &&
	   rp->river_speed)
	{
	  when = next_pulse(rp->river_speed);
	    
	    CREATE(event, tele_event_t, 1);
	    event->room = room;

	    sprintf(buf, "river %d", room);
	    rp->river_event = event_queue_pulse((event_t*) event,
						when,
						(event_func) river_event_proc,
						buf);
	}
    }

    update_regens(ch, updateAll);
}


/* give an object to a char   */
void obj_to_char(struct obj_data *object, struct char_data *ch)
{
    assert(!object->in_obj && !object->carried_by && !object->equipped_by &&
	   object->in_room == NOWHERE);
  
    object->next_content = ch->carrying;
  
    ch->carrying = object;
    object->carried_by = ch;
    object->in_room = NOWHERE;
    object->equipped_by = 0;
    object->in_obj = 0;
    IS_CARRYING_W(ch) += GET_OBJ_WEIGHT(object);
    IS_CARRYING_N(ch)++;

    if(!object->loader)
	object->loader = ss_share(real_character(ch)->name);
}


/* take an object from a char */
void obj_from_char(struct obj_data *object)
{
    struct obj_data *tmp;
  
    if (!object) {
	log("No object to be take from char.");
	abort();
    }
  
    if (!object->carried_by) {
	log("this object is not carried by anyone");
	abort();
    }
  
    if (!object->carried_by->carrying) {
	log("No one is carrying this object");
	abort();
    }

    if (object->in_obj) {
	log("Obj in more than one place.");
	abort();
    }

    if (object->equipped_by) {
	log("Obj in more than one place.");
	abort();
    }
  
    if (object->carried_by->carrying == object)	/* head of list */
	object->carried_by->carrying = object->next_content;
  
    else
    {
	for (tmp = object->carried_by->carrying; 
	     tmp && (tmp->next_content != object); 
	     tmp = tmp->next_content); /* locate previous */
      
	if (!tmp) {
	    log("Couldn't find object on character");
	    abort();
	}
      
	tmp->next_content = object->next_content;
    }
  
    IS_CARRYING_W(object->carried_by) -= GET_OBJ_WEIGHT(object);
    if(IS_CARRYING_W(object->carried_by) < 0)
	IS_CARRYING_W(object->carried_by) = 0;
    if(--IS_CARRYING_N(object->carried_by) < 0)
	IS_CARRYING_N(object->carried_by) = 0;
  
    object->carried_by = 0;
    object->equipped_by = 0;	/* should be unnecessary, but, why risk it */
    object->next_content = 0;
    object->in_obj = 0;
}

int GiveMinStrToWield(struct obj_data *obj, struct char_data *ch)
{
    int str=0;

    ch->abilities.str = 16;	/* nice, semi-reasonable start */

    /* 
      will have a problem with except. str, that i do not care to solve
      */

    while ((ch->abilities.str <= 25) &&
	   (GET_OBJ_WEIGHT(obj) > str_app[GET_STR(ch)].wield_w))
	ch->abilities.str++;

    return(str);
}

int room_of_object(struct obj_data *obj)
{
    if (obj->in_room != NOWHERE)
	return obj->in_room;
    else if (obj->carried_by)
	return obj->carried_by->in_room;
    else if (obj->equipped_by)
	return obj->equipped_by->in_room;
    else if (obj->in_obj)
	return room_of_object(obj->in_obj);
    else
	return NOWHERE;
}

/* Search a given list for an object number, and return a ptr to that obj */
struct obj_data *get_obj_in_list_num(int num, struct obj_data *list)
{
    struct obj_data *i;
  
    for (i = list; i; i = i->next_content)
	if (i->item_number == num) 
	    return(i);
  
    return(0);
}

