/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:16 $
*  $Revision: 1.55 $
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

/* put an object in an object (quaint)  */
void obj_to_obj(obj_data *obj, obj_data *obj_to) {
    obj_data *tmp_obj;

    obj_to->contains.push_front(obj->Ident());
    obj->in_obj = obj_to->Ident();

    /*
       (jdb)  hopefully this will fix the object problem   
       */
    obj->carried_by = 0;
    obj->equipped_by = 0;

    for(tmp_obj = obj_to ; tmp_obj ; tmp_obj = FindObject(tmp_obj->in_obj)) {
        tmp_obj->cont_weight += GET_OBJ_WEIGHT(obj);

        char_data* carrier;
        if((carrier=FindChar(tmp_obj->carried_by)))
            IS_CARRYING_W(carrier) += GET_OBJ_WEIGHT(obj);
    }

    if(obj->loader.length() == 0)
        obj->loader = obj_to->loader;
}


/* remove an object from an object */
void obj_from_obj(obj_data *obj) {
    obj_data *tmp, *obj_from;

    assert(!obj->carried_by && !obj->equipped_by && obj->in_room == NOWHERE);

    obj_data* container;
    if ((container = FindObject(obj->in_obj))) {
        obj_from = container;
        obj_from->contains.erase(obj->Ident());

        for(tmp = obj_from ; tmp ; tmp = FindObject(tmp->in_obj)) {
            tmp->cont_weight -= GET_OBJ_WEIGHT(obj);

            char_data* carrier;
            if((carrier=FindChar(tmp->carried_by)))
                IS_CARRYING_W(carrier) -= GET_OBJ_WEIGHT(obj);
        }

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
        room = 4;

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
    OccurToRoom(roomp, NULL, occurDropped, 0, (char*) object);

    // notify the room occupants
    // start up any mobs in the room
    CHAR_IN_CHARLIST(mob, roomp->people)
    OccurToMob(mob, NULL, occurDropped, 0, (char*) object);
    END;

    // notify any objects in the room
    OBJ_IN_OBJLIST(obj, roomp->contents)
    OccurToObj(obj, NULL, occurDropped, 0, (char*) object);
    END;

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
    OccurToRoom(rp, NULL, occurPicked, 0, (char*) object);

    // notify the room occupants
    // start up any mobs in the room
    CHAR_IN_CHARLIST(mob, rp->people)
    OccurToMob(mob, NULL, occurPicked, 0, (char*) object);
    END;

    // notify any objects in the room
    OBJ_IN_OBJLIST(obj, rp->contents)
    OccurToObj(obj, NULL, occurPicked, 0, (char*) object);
    END;
}


void raw_equip(char_data* ch, obj_data* obj, int pos) {
    int j;
    room_data* rp;
    if (pos!=LOADED&&!can_wear_pos(obj,pos))
        print_log("%s is somehow wearing %s in illegal slot %d.",GET_NAME(ch),OBJ_NAME(obj),pos);
    ch->equipment[pos] = obj->Ident();
    obj->equipped_by = ch->Ident();
    obj->eq_pos = pos;

    ch->armor -= apply_ac(obj);

    for(j=0; j<MAX_OBJ_AFFECT; j++)
        affect_modify(ch, obj->affected[j].location,
                      obj->affected[j].modifier, 0, TRUE);

    if (GET_ITEM_TYPE(obj) == ITEM_WEAPON) {
        if (IsRacialWeapon(ch, obj) &&
                (pos == WEAR_ONHAND || pos == WEAR_OFFHAND)) {
            ch->damroll += 2;
            GET_HITROLL(ch) += 2;
        }
        /* some nifty manuevering for strength */
        if (IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_POLYSELF))
            GiveMinStrToWield(obj, ch);
    }

    if((rp = real_roomp(ch->in_room))) {
        if(IS_SET(obj->extra_flags, ITEM_GLOW))
            rp->light += glow_brightness;
        if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
            rp->light += obj->value[3];
    }

    if(obj->loader.length() == 0)
        obj->loader = real_character(ch)->name;
}

obj_data *unequip_char(char_data *ch, int pos) {
    int j;
    obj_data *obj;
    room_data* rp;

    assert(pos>0 && pos<MAX_WEAR);
    /* assert(ch->equipment[pos]); */
    if(!(obj=FindObject(ch->equipment[pos]))) {
        print_log("Trying to unequip something that does not exist from %s position: %d",GET_NAME(ch),pos);
        return NULL;
    }


    assert(!obj->in_obj && obj->in_room == NOWHERE && !obj->carried_by);

    ch->armor += apply_ac(obj);

    if (GET_ITEM_TYPE(obj) == ITEM_WEAPON && IsRacialWeapon(ch, obj)) {
        ch->damroll -= 2;
        GET_HITROLL(ch) -= 2;
    }

    ch->equipment[pos] = 0;
    obj->equipped_by = 0;
    obj->eq_pos = -1;

    for(j=0; j<MAX_OBJ_AFFECT; j++)
        affect_modify(ch, obj->affected[j].location,
                      obj->affected[j].modifier, 0, FALSE);


    if((rp = real_roomp(ch->in_room))) {
        if(IS_SET(obj->extra_flags, ITEM_GLOW))
            rp->light -= glow_brightness;
        if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
            rp->light -= obj->value[3];
    }

    return(obj);
}


/* move a player out of a room */
void char_from_room(char_data *ch) {
    CHARLIST* i;
    room_data *rp;
    obj_data*	obj;
    int	j;
    CHARLIST::iterator	it;

    if (ch->in_room == NOWHERE) {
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

    if((it = find(i->begin(), i->end(), ch->Ident())) == i->end()) {
        print_log("char_from_room: char (%s) not in room #%d",
                  GET_NAME(ch), ch->in_room);
        return;
    }

    stop_fighting(ch);
    stop_opponents(ch, ch->in_room);


    if(!IS_SET(ch->mob_act, ACT_LURKER)) {
        if(IS_PC(ch)) {
            if(rp->zone < (int) zone_table.size())
                zone_table[rp->zone].pcs_in_zone--;
            rp->pcs_in_room--;
        }

        OccurToRoom(rp, ch, occurLeft, 0, NULL);

        CHAR_IN_CHARLIST(tch, rp->people)
        if(tch != ch)
            OccurToMob(tch, ch, occurLeft, 0, NULL);
        END;

        OBJ_IN_OBJLIST(obj, rp->contents)
        OccurToObj(obj, ch, occurLeft, 0, NULL);
        END;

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

        OccurToMob(ch, NULL, occurLeft, 0, NULL);
    }

    /* remove from the list */
    i->erase(it);

    if(!IS_SET(ch->mob_act, ACT_LURKER)) {
        OccurToRoom(rp, ch, occurHaveLeft, 0, NULL);

        CHAR_IN_CHARLIST(tch, rp->people)
        if(tch != ch)
            OccurToMob(tch, ch, occurHaveLeft, 0, NULL);
        END;

        OBJ_IN_OBJLIST(obj, rp->contents)
        OccurToObj(obj, ch, occurHaveLeft, 0, NULL);
        END;

        OccurToMob(ch, NULL, occurHaveLeft, 0, NULL);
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
        print_log("moving %s from %d to %d (this is bad :)",
                  GET_NAME(ch), ch->in_room, room);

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
        if(rp->zone < (int) zone_table.size())
            zone_table[rp->zone].pcs_in_zone++;
        rp->pcs_in_room++;
    }
    rp->mob_count++;

    // notify the room
    OccurToRoom(rp, ch, occurEnter, 0, NULL);

    // start up any mobs in the room
    CHAR_IN_CHARLIST(mob, rp->people)
    if(mob != ch)
        OccurToMob(mob, ch, occurEnter, 0, NULL);

    if(!mob->timers[ACTIVITY_TIMER])
        queue_mobile_activity(mob);
    END;

    // notify any objects in the room
    OBJ_IN_OBJLIST(obj, rp->contents)
    OccurToObj(obj, ch, occurEnter, 0, NULL);
    END;

    for(int i = 1 ; i < MAX_WEAR ; ++i) {
        obj = FindObject(ch->equipment[i]);

        if(obj) {
            if(IS_SET(obj->extra_flags, ITEM_GLOW))
                rp->light += glow_brightness;
            if(GET_ITEM_TYPE(obj) == ITEM_LIGHT)
                rp->light += obj->value[3];
        }
    }

    OccurToMob(ch, NULL, occurEnter, 0, NULL);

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
}


/* take an object from a char */
void obj_from_char(obj_data *object) {
    if (!object) {
        log("No object to be take from char.");
        abort();
    }

    char_data* carrier = FindChar(object->carried_by);

    if (!carrier) {
        print_log("%s object is not carried by anyone",OBJ_NAME(object));
        abort();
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

int GiveMinStrToWield(obj_data *obj, char_data *ch) {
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

int room_of_object(obj_data *obj) {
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

/* Search a given list for an object number, and return a ptr to that obj */
obj_data *get_obj_in_list_num(int num, OBJLIST& list) {
    OBJ_IN_OBJLIST(i, list)
    if (i->item_number == num)
        return i;
    END;

    return 0;
}

