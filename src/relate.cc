/*
 * Copr. 1996 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/20 22:20:26 $
*  $Revision: 1.45 $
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
#include "actor.h"
#include "sound.h"
#include "mobact.h"
#include "ringlog.h"
#include "db.events.h"
#include "spells.h"
#include "spelltab.h"
#include "util_num.h"

#include <map>

template <class T, class Comp = less<unsigned long>,
class Alloc = collectable>
class game_map : public map<unsigned long, T, Comp, Alloc> {
public:
    typedef typename map<unsigned long, T, Comp, Alloc>::iterator iterator;

    void erase(unsigned long id) {
        iterator it = map<unsigned long, T, Comp, Alloc>::find(id);
        if(it != end())
            map<unsigned long, T, Comp, Alloc>::erase(it);
    }

    T find(unsigned long id) {
        iterator it = map<unsigned long, T, Comp, Alloc>::find(id);
        return (it != end()) ? (*it).second : NULL;
    }
};

game_map<obj_data*>	obj_hash;
obj_list		object_list;

game_map<char_data*>	mob_hash;
char_list		character_list;

#define ZO_DEAD  999

class mob_sound_proc : public mobile_event {
public:
    mob_sound_proc(char_data* mob)
            : mobile_event(mob, "sound") {
        mob->timers[SOUND_TIMER] = this;
    }
    ~mob_sound_proc(void) {
        char_data* ch = mob();
        if(ch)
            ch->timers[SOUND_TIMER] = 0;
    }

    void process(int) {
        char buffer[256];
        char_data* ch = mob();

        if(!number(0, 5)) {
            if (ch->default_pos > POSITION_SLEEPING) {
                if (GET_POS(ch) > POSITION_SLEEPING) {
                    /*
                     *  Make the sound;
                     */
                    MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
                } else if (GET_POS(ch) == POSITION_SLEEPING) {
                    /*
                     * snore 
                     */
                    snprintf(buffer, sizeof(buffer),
                             "%s snores loudly.\n\r", GET_NAME(ch));
                    MakeNoise(ch->in_room, buffer,
                              "You hear a loud snore nearby.\n\r");
                }
            } else if (GET_POS(ch) == ch->default_pos) {
                /*
                 * Make the sound
                 */
                MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
            }
        }

        queue(next_pulse(PULSE_SOUND), TRUE);
    }
};

class mobact : public mobile_event {
public:
    mobact(char_data* mob) :
    mobile_event(mob, "mobact") {
        mob->timers[ACTIVITY_TIMER] = this;
    }
    ~mobact(void) {
        char_data*	ch = mob();
        if(ch)
            ch->timers[ACTIVITY_TIMER] = 0;
    }

    void process(int when) {
        char_data*	m = mob();
        char		died[256];

        strncpy(died, GET_NAME(m),sizeof(died));

        BEGIN_ACTOR(m) {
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

class obj_sound_event : public object_event {
public:
    obj_sound_event(obj_data* obj)
            : object_event(obj, "obj_sound") {
        obj->sound_timer = this;
    }
    ~obj_sound_event(void) {
        obj_data*	o = obj();
        if(o)
            o->sound_timer = 0;
    }

    void process(int) {
        obj_data* j = obj();
        int room;

        if(!j) {
            delete this;
            return;
        }

        if(!number(0,5)) {
            char_data* carrier;
            if ((carrier=FindChar(j->carried_by)))
                room = carrier->in_room;
            else if ((carrier=FindChar(j->equipped_by)))
                room = carrier->in_room;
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

    void requeue(void) {
        obj_data* j = obj();
        queue(next_pulse(j->value[0]), TRUE);
    }
};

void obj_to_world(obj_data* obj) {
    object_list.push_front(obj);

    obj_hash[obj->Ident()] = obj;

    if((ITEM_TYPE(obj) == ITEM_AUDIO) && obj->value[0])
        (new obj_sound_event(obj))->requeue();

    if(obj->item_number > 0) {
        if(count_objects)
            obj_index[obj->item_number].number++;
    }

    OccurToObj(obj, 0, occurCreate, 0, NULL);
}

void obj_from_world(obj_data* obj) {
    OccurToObj(obj, 0, occurDelete, 0, NULL);

    object_list.erase(obj);

    obj_hash.erase(obj->Ident());

    if(obj->corpse_timer)
        delete obj->corpse_timer;

    if(obj->sound_timer)
        delete obj->sound_timer;

    if(count_objects && (obj->item_number > 0))
        obj_index[obj->item_number].number--;
}

char_data*	FindChar(CHARACTER id) {
    return mob_hash.find(id);
}

void purge_mobiles(void) {
    char_data*	ch;

    EACH_CHARACTER(ch) {
        BEGIN_ACTOR(ch) {
            fprintf(stderr, "Undeleted character: %s\n", GET_IDENT(ch));
            extract_char(ch);
        }
        END_ACTOR;
    }
    END;

    mob_index.kill();
}


void char_to_world(char_data* ch) {
    if(ch->nr >= 0) {
        mob_index[ch->nr].number++;
        mob_count++;
    }

    // if we're adding a pc, stick it at the front of the list
    if(IS_PC(ch))
        character_list.push_front(ch);
    else {
        // adding a non pc, stick it before the first NPC
        char_list::iterator it;
        for(it = character_list.begin() ; it != character_list.end() ; it++)
            if(!IS_PC(*it))
                break;

        character_list.insert(it, ch);
    }

    mob_hash[ch->Ident()] = ch;

    queue_mobile_activity(ch);

    OccurToMob(ch, 0, occurCreate, 0, NULL);
}

void char_from_world(char_data* ch) {
    OccurToMob(ch, 0, occurDelete, 0, NULL);

    if(ch->nr >= 0) {
        mob_index[ch->nr].number--;
        mob_count--;
    }

    cancel_mobile_activity(ch);

    for(int i = 0 ; i < MAX_MISC_TIMER ; ++i)
        if(ch->timers[i]) {
            delete ch->timers[i];
            ch->timers[i] = 0;
        }

    mob_hash.erase(ch->Ident());

    character_list.erase(ch);
}


void purge_objects(void) {
    obj_data*	obj;

    EACH_OBJECT(obj) {
        fprintf(stderr, "Undeleted object: %s\n", OBJ_NAME(obj));
        extract_obj(obj);
    }
    END;

    obj_index.kill();
}

/*search the entire world for an object number, and return a pointer  */
obj_data *get_obj_num(int nr) {
    obj_data *i;

    EACH_OBJECT(i) {
        if (i->item_number == nr)
            return i;
    }
    END;

    return 0;
}

obj_data*	FindObject(OBJECT id) {
    return obj_hash.find(id);
}

#define MOBILE_TIME	(PULSE_MOBILE * TICK_WRAP_COUNT)

int next_mobile_activity(char_data* mob) {
    room_data*	rp;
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
                        ACT_META_AGG | ACT_AGGRESSIVE)))) {
        /* if we're just AGG then we gotta have a pc in the
           room, otherwise anybody will do, AFRAID, HATEFUL,
           and GUARDIAN should really check for an appropriate
           target, but... */
        flags = flags != ACT_AGGRESSIVE;

        CHAR_IN_CHARLIST(targ, rp->people)
        if((targ != mob) && (flags || IS_PC(targ)))
            return MOBILE_TIME;
        END;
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




void queue_mobile_activity(char_data* mob) {
    long       	when;

    /* if we're a pc, don't bother */
    if(IS_PC(mob)) {
        cancel_mobile_activity(mob);
        return;
    }

    /* if time isn't needed, or is no longer needed, cancel
       any pending activity */
    if((when = next_mobile_activity(mob)) < 0) {
        cancel_mobile_activity(mob);
        return;
    }

    if(!mob->timers[ACTIVITY_TIMER]) {
        new mobact(mob);
        when = number(1, when + 1);
    }

    /* if we're not queued, go ahead and queue it */
    if(!mob->timers[ACTIVITY_TIMER]->queued())
        mob->timers[ACTIVITY_TIMER]->queue(next_pulse(when), TRUE);
}

void cancel_mobile_activity(char_data* mobile) {
    if(mobile->timers[ACTIVITY_TIMER])
        delete mobile->timers[ACTIVITY_TIMER];
}


class tele_event_t : public event_t {
public:
    tele_event_t(int room) : event_t("teleport %d", room) {
        m_room = room;
    }

    void	process(int when) {
        room_data*	rp;
        room_data*	dest;
        obj_data* obj;
        char_data* ch;

        if(!(rp = real_roomp(m_room))) {
            print_log("invalid teleport source (%d)",
                      rp->tele_targ);
            goto kill_event;
        }

        if(!(dest = real_roomp(rp->tele_targ))) {
            print_log("invalid teleport target (%d) from room %d",
                      rp->tele_targ, m_room);
            goto kill_event;
        }

        if(m_room == rp->tele_targ) {
            print_log("invalid teleport to self (%d)", rp->tele_targ);
            goto kill_event;
        }

        while(!rp->contents.empty()) {
            obj = FindObject(rp->contents.back());
            if (obj) {
                obj_from_room(obj);
                obj_to_room(obj, rp->tele_targ);
            } else {
                print_log("Bad stuff happening with room contents in tele_event_t::process");
                rp->contents.pop_back();
            }
        }

        while(!rp->people.empty()) {
            ch = FindChar(rp->people.back());
            if (ch) {
                char_from_room(ch);
                char_to_room(ch, rp->tele_targ);

                if(IS_SET(rp->tele_mask, TELE_LOOK))
                    do_look(ch, "", 15);

                if(IS_SET(dest->room_flags, DEATH) && !IS_IMMORTAL(ch))
                    do_death_trap(ch);
            } else {
                print_log("Bad stuff happening with room people in tele_event_t::process");
                rp->people.pop_back();
            }
        }

        if(IS_SET(rp->tele_mask, TELE_RANDOM))
            queue(next_pulse(number(1, 10) * 100), TRUE);
        else {
kill_event:
            delete this;
            rp->tele_event = 0;
        }
    }

private:
    int		m_room;
};

class river_event_t : public event_t {
public:
    river_event_t(int room) : event_t("river %d", room) {
        m_room = room;
    }

    void	process(int when) {
        room_data*	rp;
        int			rd;
        char			buf[256];
        char_data*	c;
        obj_data*	obj;
        int			targ;
        room_direction_data*	exitp = 0;

        if(!(rp = real_roomp(m_room)) ||
                ((rp->sector_type != SECT_WATER_NOSWIM) &&
                 (rp->sector_type != SECT_UNDERWATER)) ||
                rp->river_speed <= 0)
            goto kill_event;

        if(((rd = rp->river_dir) > 5) || (rd < 0)) {
            print_log("ILLEGAL RIVER (%d): bad dir %d",
                      m_room, rp->river_dir);

clear_river:
            rp->river_speed = 0;
            goto kill_event;
        }

        if(0 == (exitp = rp->dir_option[rd])) {
            print_log("ILLEGAL RIVER (%d): no exit %d",
                      m_room, rp->river_dir);
            goto clear_river;
        }

        if(!real_roomp(targ = exitp->to_room)) {
            print_log("ILLEGAL RIVER (%d): no destination %d",
                      m_room, targ);
            goto clear_river;
        }

        if(!IS_SET(exitp->exit_info, CONT_CLOSED)) {
            while(!rp->contents.empty()) {
                obj = FindObject(rp->contents.back());
                if (obj) {
                    obj_from_room(obj);
                    obj_to_room(obj, targ);
                } else {
                    print_log("Bad stuff happening with room contents in river_event_t::process");
                    rp->contents.pop_back();
                }

            }

            snprintf(buf, sizeof(buf),  "You drift %s\n\r", dirs[rd]);

            CHAR_IN_CHARLIST(ch, rp->people)
            if(MOUNTED(ch) ||	/* wait for mount */
                    IS_AFFECTED(ch, AFF_FLYING)) /* flyers don't drift */
                continue;

            for(c = ch ; c ; c = FindChar(RIDDEN(c))) {
                if(c->fighting) /* stop combat */
                    stop_fighting(c);

                send_to_char(buf, c);

                char_from_room(c);
                char_to_room(c, targ);
                do_look(c, "", 15);
            }
            END;
        }

        if(!rp->people.empty()||!rp->contents.empty())	/* if anything still in room resched */
            queue(next_pulse(rp->river_speed), TRUE);
        else {
kill_event:
            delete this;
            rp->river_event = NULL;
        }
    }

private:
    int		m_room;
};

void queue_teleports(room_data* rp, char_data* ch) {
    if (MOBS_TRIGGER_TELEPORT || IS_PC(ch)) {
        int		when;

        /* if this is a teleport room and not already armed, arm it */
        if((rp->tele_cnt || rp->tele_time) && !rp->tele_event) {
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
                rp->river_speed) {
            when = next_pulse(rp->river_speed);

            rp->river_event = new river_event_t(rp->number);
            rp->river_event->queue(when, TRUE);
        }
    }
}

void queue_teleports(room_data* rp, obj_data* obj) {
    if (OBJS_TRIGGER_TELEPORT) {
        int		when;

        /* if this is a teleport room and not already armed, arm it */
        if((rp->tele_cnt || rp->tele_time) && !rp->tele_event) {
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
                rp->river_speed) {
            when = next_pulse(rp->river_speed);

            rp->river_event = new river_event_t(rp->number);
            rp->river_event->queue(when, TRUE);
        }
    }
}

/* for queueing zones for update   */
class reset_q_element : public event_t {
public:
    reset_q_element(int zone) : event_t("zone update %d", zone) {
        m_zone = zone;
    }

    void		process(int when) {
        if (zone_table[m_zone].reset_mode == 2 ||
                is_empty(m_zone)) {
            reset_zone(m_zone, 0);

            delete this;
        } else
            queue(next_pulse(30), TRUE);
    }

private:
    int			m_zone;
};

/* update zone ages, queue for reset if necessary, and dequeue when possible */
void zone_update(void) {
    int i = 0;
    vector<zone_data, collectable>::iterator	zone;

    /* enqueue zones */

    for(zone = zone_table.begin() ; zone != zone_table.end() ; ++zone, ++i) {
        if(!(*zone).reset_mode)
            continue;

        if(((*zone).age != ZO_DEAD) &&
                ((*zone).age++ > (*zone).lifespan)) {
#if QUEUE_RESETS
            reset_q_element *update_u = new reset_q_element(i);

            (*zone).age = ZO_DEAD;

            update_u->queue(next_pulse(number(1, PULSE_PER_MUD_HOUR)));
#else

            if((*zone).reset_mode == 2 || is_empty(i))
                reset_zone(i, 0);
#endif

        }
    }
}

affected_type::affected_type(
    char_data* holder, char_data* caster,
    int spell_type, word aff_type,
    dword duration, int mana_cost,
    ...	// byte location, dword modifier, FLAGS bitvector,
) : event_t("affect: ch(%s) skill(%s)",
            GET_NAME(holder), spell_name(aff_type)) {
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
    dword duration, int mana_cost,
    va_list args
) : event_t("affect: ch(%s) skill(%s)",
            GET_NAME(holder), spell_name(aff_type)) {
    init(holder, caster, spell_type, aff_type, duration, mana_cost);

    set_affects(args);

    apply(holder);
}

affected_type::affected_type(
    char_data* holder, char_data* caster,
    int spell_type, word aff_type,
    dword duration, int mana_cost,
    int count, raw_affect* affs
) : event_t("affect: ch(%s) skill(%s)",
            GET_NAME(holder), spell_name(aff_type)) {
    init(holder, caster, spell_type, aff_type, duration, mana_cost);

    set_affects(count, affs);

    apply(holder);
}

affected_type::~affected_type(void) {
    remove();
}

void affected_type::init(
    char_data* holder, char_data* caster,
    int spell_type, word aff_type,
    dword duration, int mana_cost
) {
    assert(holder);

    m_holder = 0;
    m_caster = caster ? caster->Ident() : 0;
    m_type = aff_type;
    m_next = 0;

    if(mana_cost &&
            (spell_type == SPELL_TYPE_SPELL) &&
            (IS_PC(caster) || (holder == caster))) {
        m_duration = 0;
        m_mana_cost = mana_cost;
    } else {
        m_duration = duration;
        m_mana_cost = 0;
    }
}

void affected_type::set_affects(va_list args) {
    va_list ptr;
    int count;
    raw_affect* aff;
    byte location;

    for(ptr = args, count = 0 ; va_arg(ptr, int) != APPLY_LAST ; count++) {
        (void) va_arg(ptr, dword);
        (void) va_arg(ptr, FLAGS);
    }

    m_count = count;
    m_affs = new raw_affect[count];

    for(ptr = args, aff = m_affs ;
            (location = va_arg(ptr, int)) != APPLY_LAST ;
            count++, aff++) {
        assert(location >= APPLY_NONE && location <= APPLY_DRUNK);
        aff->m_location = location;
        aff->m_modifier = va_arg(ptr, dword);
        aff->m_bitvector = va_arg(ptr, FLAGS);
    }
}

void affected_type::set_affects(int count, raw_affect* affs) {
    raw_affect* ptr;

    m_count = count;
    m_affs = new raw_affect[count];

    for(ptr = m_affs ; count > 0 ; count--, ptr++, affs++)
        *ptr = *affs;
}

void affected_type::apply(char_data* ch) {
    m_next = ch->affected;
    ch->affected = this;

    m_holder = ch;

    affect();
}

void affected_type::remove(void) {
    char_data*		ch = holder();
    affected_type**	ptr;

    if(!ch)
        return;

    assert(ch->affected);

    for(ptr = &ch->affected ; *ptr && *ptr != this ; ptr = &(*ptr)->m_next)
        ;

    if(*ptr == this) {
        unaffect();
        *ptr = (*ptr)->m_next;
    }

    m_holder = NULL;
}

void affected_type::transfer(char_data* to, char_data* from) {
    // move the caster if need be
    if(from && m_caster == from->Ident())
        m_caster = to->Ident();

    // unaffect the old char
    remove();

    // affect the new char
    apply(to);
}

void affected_type::affect(void) {
    for(int i = 0 ; i < m_count ; ++i)
        affect_modify(holder(), m_affs[i].m_location, m_affs[i].m_modifier,
                      m_affs[i].m_bitvector, TRUE);
}

void affected_type::unaffect(void) {
    for(int i = 0 ; i < m_count ; ++i)
        affect_modify(holder(), m_affs[i].m_location, m_affs[i].m_modifier,
                      m_affs[i].m_bitvector, FALSE);
}

void affected_type::modifier(int i, dword nval) {
    unaffect();
    m_affs[i].m_modifier = nval;
    affect();
}

void affected_type::abandon(void) {
    m_caster = 0;
}

void affected_type::process(int) {
    pay_costs();

    if(m_duration < 0)
        expire();
    else
        requeue();
}

void affected_type::expire(void) {
    show_expire();
    do_expire();
    delete this;
}

void affected_type::show_expire(void) {
    char_data* h = holder();

    if(h &&
            (m_type > 0) &&
            (m_type <= MAX_SKILLS) &&
            (!m_next || (m_next->m_type != m_type)) &&
            (*spell_wear_off_msg[m_type]))
        print_ch(h, "%s\n\r", spell_wear_off_msg[m_type]);
}

void affected_type::do_expire(void) {}

void affected_type::requeue(void) {
    queue(next_pulse(PULSE_PER_MUD_HOUR), TRUE);
}

void affected_type::pay_costs(void) {
    char_data*	c = caster();
    char_data*	h = holder();

    if(m_mana_cost) {
        if(m_duration > 0)
            m_duration--;

        if(!c || (GET_MANA(c) < m_mana_cost) || !same_zone(h, c))
            m_duration = -1;
        else {
            use_mana(c, m_mana_cost);

            spell_info* info = spell_by_number(m_type);

            // the numbers below are targeted at giving duals a 60%
            // chance of keeping spells/skills for 1 game day.  This
            // also assumes a reasonable race/class combo.  Combos
            // with a penalty will obviously fail more often.
            int max = (info && info->type() == SPELL_TYPE_SPELL) ? 87 : 82;

            if(number(1, max) > c->skills[m_type].learned)
                m_duration = -1;
        }
    } else
        m_duration--;
}

