/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/03/02 09:12:23 $
*  $Revision: 1.76 $
 */

#include "system.h"

#include <cstdio>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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
#include "spells.h"
#include "vnum.h"

/* put an object in an object (quaint)  */
void obj_to_obj(obj_data *obj, obj_data *obj_to) {
    obj_to->contains.push_front(obj->Ident());
    obj->in_obj = obj_to->Ident();

    /*
       (jdb)  hopefully this will fix the object problem
       */
    obj->carried_by = 0;
    obj->equipped_by = 0;

    contweight_change_object(obj_to, GET_OBJ_WEIGHT(obj));

    if(obj->loader.length() == 0)
        obj->loader = obj_to->loader;

    obj->set_modified();
}


/* remove an object from an object */
void obj_from_obj(obj_data *obj) {
    obj_data *obj_from;

    assert(!obj->carried_by && !obj->equipped_by && obj->in_room == NOWHERE);

    obj->set_modified();

    obj_data* container;
    if ((container = FindObject(obj->in_obj))) {

        obj_from = container;
        obj_from->contains.erase(obj->Ident());

	contweight_change_object(obj_from, -GET_OBJ_WEIGHT(obj));

        obj->in_obj = 0;
    } else {
        perror("Trying to object from object when in no object.");
        abort();
    }
}



/* put an object in a room */
void obj_to_room(obj_data *object, int room) {
    room_data* roomp;

    if (room == -1)
        room = ROOM_COMBAT_STORAGE;

    assert(object && !object->equipped_by && object->eq_pos == -1);

    if(!(roomp = real_roomp(room))) {
        print_log("obj_to_room: room doesn't exist: %d", room);
        return;
    }

    if (object->in_room > NOWHERE)
        obj_from_room(object);

    roomp->contents.push_front(object->Ident());

    object->in_room = room;
    object->carried_by = 0;
    object->equipped_by = 0;	/* should be unnecessary */

    if(IS_SET(object->extra_flags, ITEM_GLOW))
        roomp->light += glow_brightness;
    if(GET_ITEM_TYPE(object) == ITEM_LIGHT)
        roomp->light += object->value[3];

    if(object->loader.length() == 0)
        object->loader = "system";

    // notify the room
    OccurToRoom(roomp, NULL, occurDropped, cmd_fake, reinterpret_cast<char*>(object));

    // notify the room occupants
    // start up any mobs in the room
    CHAR_IN_GDLIST(mob, roomp->people) {
        OccurToMob(mob, NULL, occurDropped, cmd_fake, reinterpret_cast<char*>(object));
    } END;

    // notify any objects in the room
    OBJ_IN_GDLIST(obj, roomp->contents) {
        OccurToObj(obj, NULL, occurDropped, cmd_fake, reinterpret_cast<char*>(object));
    } END;

    queue_teleports(roomp, object);

}


/* Take an object from a room */
void obj_from_room(obj_data *object) {
    room_data* rp;

    /* remove object from room */

    if (!(rp = real_roomp(object->in_room))) {
        if (object->carried_by || object->equipped_by) {
            log("Eek.. an object was just taken from a char, instead of a room");
            abort();
        }
        return;			/* its not in a room */
    }

    rp->contents.erase(object->Ident());

    object->in_room = NOWHERE;

    if(object) {
        if(IS_SET(object->extra_flags, ITEM_GLOW))
            rp->light -= glow_brightness;
        if(GET_ITEM_TYPE(object) == ITEM_LIGHT)
            rp->light -= object->value[3];
    }

    // notify the room
    OccurToRoom(rp, NULL, occurPicked, cmd_fake, reinterpret_cast<char*>(object));

    // notify the room occupants
    // start up any mobs in the room
    CHAR_IN_GDLIST(mob, rp->people) {
        OccurToMob(mob, NULL, occurPicked, cmd_fake, reinterpret_cast<char*>(object));
    } END;

    // notify any objects in the room
    OBJ_IN_GDLIST(obj, rp->contents) {
        OccurToObj(obj, NULL, occurPicked, cmd_fake, reinterpret_cast<char*>(object));
    } END;
}


void raw_equip(char_data* ch, obj_data* obj, int pos)
{
    room_data* rp;

    if (ch->equipment[pos])
        print_log("%s is wearing %s in a non empty spot! (%d)", 
                  GET_NAME(ch).c_str(), OBJ_NAME(obj).c_str(), pos);

    if (pos != LOADED && !can_wear_pos(obj,pos))
        print_log("%s is somehow wearing %s in illegal slot %d.",
		  GET_NAME(ch).c_str(),OBJ_NAME(obj).c_str(),pos);

    ch->equipment[pos] = obj->Ident();
    obj->equipped_by = ch->Ident();
    obj->eq_pos = pos;

    ch->armor -= apply_ac(obj);

    for(unsigned int j=0; j<obj->affected.size(); j++)
	ch->affect_modify(obj->affected[j].location,
			  obj->affected[j].modifier, 0, true);

    if (GET_ITEM_TYPE(obj) == ITEM_WEAPON &&
        IS_NPC(ch) &&
	!IS_SET(ch->mob_act, ACT_POLYSELF))
            GiveMinStrToWield(obj, ch);

    if((rp = real_roomp(ch->in_room))) {
        if(IS_SET(obj->extra_flags, ITEM_GLOW))
            rp->light += glow_brightness;
        if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
            rp->light += obj->value[3];
    }

    if(!obj->loader)
        obj->loader = real_character(ch)->name;

    obj->set_modified();
}

obj_data *unequip_char(char_data *ch, int pos)
{
    obj_data *obj;
    room_data* rp;

    assert(pos>0 && pos<MAX_WEAR);

    if(!ch->equipment[pos])
	return NULL;

    if(NULL == (obj = FindObject(ch->equipment[pos])))
    {
        print_log("Trying to unequip non-existent obj from %s position: %d",
		  GET_NAME(ch).c_str(),pos);
        return NULL;
    }

    obj->set_modified();

    enable_affects(ch, false);

    assert(!obj->in_obj && obj->in_room == NOWHERE && !obj->carried_by);

    ch->equipment[pos] = 0;
    obj->equipped_by = 0;
    obj->eq_pos = -1;

    enable_affects(ch, true);

    if((rp = real_roomp(ch->in_room)))
    {
        if(IS_SET(obj->extra_flags, ITEM_GLOW))
            rp->light -= glow_brightness;
        if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
            rp->light -= obj->value[3];
    }

    return obj;
}


/* move a player out of a room */
void char_from_room(char_data *ch) {
    GDLIST* i;
    room_data *rp;
    obj_data*	obj;
    int	j;
    GDLIST::iterator	it;

    if (ch->in_room == NOWHERE) {
        log("NOWHERE extracting char from room (char_from_room)");
        return;
    }

    rp = real_roomp(ch->in_room);
    if (rp==NULL) {
        print_log("ERROR: char_from_room: %s was not in a valid room (%ld)",
                  GET_NAME(ch).c_str(), ch->in_room);
        return;
    }

    if(!IS_SET(ch->mob_act, ACT_LURKER))
        i = &rp->people;
    else
        i = &rp->lurkers;

    if((it = find(i->begin(), i->end(), ch->Ident())) == i->end()) {
        print_log("char_from_room: char (%s) not in room #%ld",
                  GET_NAME(ch).c_str(), ch->in_room);
        return;
    }

    stop_fighting(ch);
    stop_opponents(ch, ch->in_room);


    if(!IS_SET(ch->mob_act, ACT_LURKER)) {
        if(IS_PC(ch)) {
            if(rp->zone < static_cast<int>(zone_table.size()))
                zone_table[rp->zone].pcs_in_zone--;
            rp->pcs_in_room--;
        }

        OccurToRoom(rp, ch, occurLeft, cmd_fake, NULL);

        CHAR_IN_GDLIST(tch, rp->people) {
            if(tch != ch)
                OccurToMob(tch, ch, occurLeft, cmd_fake, NULL);
	} END;

        OBJ_IN_GDLIST(obj2, rp->contents) {
            OccurToObj(obj2, ch, occurLeft, cmd_fake, NULL);
        } END;

        rp->mob_count--;

        for(j = 1 ; j < MAX_WEAR ; ++j) {
            obj = FindObject(ch->equipment[j]);

            if(obj) {
                if(IS_SET(obj->extra_flags, ITEM_GLOW))
                    rp->light -= glow_brightness;
                if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
                    rp->light -= obj->value[3];
            }
        }

        OccurToMob(ch, NULL, occurLeft, cmd_fake, NULL);
    }

    /* remove from the list */
    i->erase(it);

    if(!IS_SET(ch->mob_act, ACT_LURKER)) {
        OccurToRoom(rp, ch, occurHaveLeft, cmd_fake, NULL);

        CHAR_IN_GDLIST(tch, rp->people) {
            if(tch != ch)
                OccurToMob(tch, ch, occurHaveLeft, cmd_fake, NULL);
	} END;

        OBJ_IN_GDLIST(obj2, rp->contents) {
            OccurToObj(obj2, ch, occurHaveLeft, cmd_fake, NULL);
        } END;

        OccurToMob(ch, NULL, occurHaveLeft, cmd_fake, NULL);
    } else
        REMOVE_BIT(ch->mob_act, ACT_LURKER);


    ch->in_room = NOWHERE;
}


/* place a character in a room */
void char_lurk_room(char_data* ch, int room) {
    room_data	*rp;

    rp = real_roomp(room);
    if (!rp) {
        room = 0;
        rp = real_roomp(room);
        if (!rp) {
            slog("Unknown room number for char_lurk_room");
            exit(0);
        }
    }

    rp->lurkers.push_front(ch->Ident());
    ch->in_room = room;

    SET_BIT(ch->mob_act, ACT_LURKER);

    update_regens(ch, updateAll);
}

void char_to_room(char_data *ch, int room) {
    room_data	*rp;
    obj_data*	obj;

    if(ch->in_room != NOWHERE)
        print_log("moving %s from %ld to %d (this is bad :)",
                  GET_NAME(ch).c_str(), ch->in_room, room);

    rp = real_roomp(room);
    if (!rp) {
        room = 0;
        rp = real_roomp(room);
        if (!rp) {
            slog("Unknown room number for char_to_room");
            exit(0);
        }
    }

    rp->people.push_front(ch->Ident());
    ch->in_room = room;

    if(IS_PC(ch)) {
        if(rp->zone < static_cast<int>(zone_table.size()))
            zone_table[rp->zone].pcs_in_zone++;
        rp->pcs_in_room++;
    }
    rp->mob_count++;

    // notify the room
    OccurToRoom(rp, ch, occurEnter, cmd_fake, NULL);

    // start up any mobs in the room
    CHAR_IN_GDLIST(mob, rp->people) {
        if(mob != ch)
            OccurToMob(mob, ch, occurEnter, cmd_fake, NULL);

        if(!mob->timers[ACTIVITY_TIMER])
            queue_mobile_activity(mob);
    } END;

    // notify any objects in the room
    OBJ_IN_GDLIST(obj2, rp->contents) {
        OccurToObj(obj2, ch, occurEnter, cmd_fake, NULL);
    } END;

    for(int i = 1 ; i < MAX_WEAR ; ++i) {
        obj = FindObject(ch->equipment[i]);

        if(obj) {
            if(IS_SET(obj->extra_flags, ITEM_GLOW))
                rp->light += glow_brightness;
            if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
                rp->light += obj->value[3];
        }
    }

    OccurToMob(ch, NULL, occurEnter, cmd_fake, NULL);

    queue_teleports(rp, ch);

    update_regens(ch, updateAll);

    StartVampire(ch);

    //moved from rawmove so that camo is lost properly - Smith
    if(affected_by_spell(ch, SKILL_CAMOUFLAGE) && !wilderness(ch)) {
        send_to_char("As you leave the wilds, your camouflage is lost.\n\r",ch);
        affect_from_char(ch, SKILL_CAMOUFLAGE);
    }

}


/* give an object to a char   */
void obj_to_char(obj_data *object, char_data *ch) {
    assert(!object->in_obj && !object->carried_by && !object->equipped_by &&
           object->in_room == NOWHERE);

    ch->carrying.push_front(object->Ident());
    object->carried_by = ch->Ident();

    object->in_room = NOWHERE;
    object->equipped_by = 0;
    object->in_obj = 0;
    IS_CARRYING_W(ch) += GET_OBJ_WEIGHT(object);
    IS_CARRYING_N(ch)++;

    if(object->loader.length() == 0)
        object->loader = real_character(ch)->name;

    object->set_modified();
}


/* take an object from a char */
void obj_from_char(obj_data *object) {
    if (!object) {
        log("No object to be take from char.");
        abort();
    }

    char_data* carrier = FindChar(object->carried_by);

    object->set_modified();

    if (!carrier) {
        print_log("%s object is not carried by anyone",OBJ_NAME(object).c_str());
        object->carried_by = 0;
        object->equipped_by = 0;	/* should be unnecessary, but, why risk it */
        object->in_obj = 0;
        object->in_room = NOWHERE;
        // Aborting is pretty evil - lets be nicer.
        print_log("Attempting to continue.");
        return;
    }

    carrier->carrying.erase(object->Ident());

    IS_CARRYING_W(carrier) -= GET_OBJ_WEIGHT(object);
    if(IS_CARRYING_W(carrier) < 0)
        IS_CARRYING_W(carrier) = 0;
    if(--IS_CARRYING_N(carrier) < 0)
        IS_CARRYING_N(carrier) = 0;

    object->carried_by = 0;
    object->equipped_by = 0;	/* should be unnecessary, but, why risk it */
    object->in_obj = 0;
}

void GiveMinStrToWield(obj_data *obj, char_data *ch) {

    ch->abilities.str = 16;	/* nice, semi-reasonable start */

    /*
      will have a problem with except. str, that i do not care to solve
      */

    while ((ch->abilities.str <= 25) &&
            (GET_OBJ_WEIGHT(obj) > str_app[GET_STR(ch)].wield_w))
        ch->abilities.str++;

}

int room_of_object(const obj_data *obj) {
    char_data* carrier;
    obj_data* container;
    if (obj->in_room != NOWHERE)
        return obj->in_room;
    else if ((carrier=FindChar(obj->carried_by)))
        return carrier->in_room;
    else if ((carrier=FindChar(obj->equipped_by)))
        return carrier->in_room;
    else if ((container=FindObject(obj->in_obj)))
        return room_of_object(container);
    else
        return NOWHERE;
}

char_data* get_obj_owner(const obj_data* obj)
{
    while(obj->in_obj)
	obj = FindObject(obj->in_obj);

    if(obj->carried_by)
	return FindChar(obj->carried_by);
    else if(obj->equipped_by)
	return FindChar(obj->equipped_by);
    else
	return NULL;
}

/* Search a given list for an object number, and return a ptr to that obj */
obj_data *get_obj_in_list_num(int num, const GDLIST& list) {
    OBJ_IN_GDLIST(i, list) {
        if (i->item_number == num)
            return i;
    } END;

    return NULL;
}

