/**************************************************************************
*  file: spec_assign.c , Special module.                  Part of DIKUMUD *
*  Usage: Procedures assigning function pointers.                         *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*  Copyright (C) 1998-1999 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 22:05:38 $
*  $Revision: 1.88 $
**************************************************************************/

#include "system.h"

#include <cstdio>
#include <cstdlib>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "spec.h"
#include "utility.h"
#include "shop.h"
#include "board.h"
#include "smart_mobs.h"
#include "util_mem.h"
#include "util_str.h"
#include "utils.h"
#include "comm.h"
#include "find.h"
#include "act.h"

#ifdef JAVA
#include "mudjava.h"
#endif

MobOccurHandler		MobProcByName(const char* name);
RoomOccurHandler	RoomProcByName(const char* name);
ObjOccurHandler		ObjProcByName(const char* name);

#define MAKE_PROC(x, i)	{ #x, x, i }

class proc_assoc {
public:
    const char*		name;
    void*		proc;
    unsigned long	interest;
};

enum
{
    interestSmart = (interestCreate | interestIdle |
                     interestCombat | interestFume),
    interestGM = (interestSmart | interestCommand),
    interestGlue = (interestInit | interestClone | interestFree)
};

class mob_proc_assoc {
public:
    const char*		name;
    MobOccurHandler	proc;
    unsigned long	interest;
}
mob_proc_associations[] =
    {
        MAKE_PROC(air_elemental, interestCombat),
        MAKE_PROC(astral_pool, interestCommand),
        MAKE_PROC(banana, interestCommand),
        MAKE_PROC(bard_guildmasters, interestGM),
        MAKE_PROC(blink, interestCombat),
        MAKE_PROC(blocker, interestCommand | interestGlue | interestEnter),
        MAKE_PROC(bounty_hunter, interestIdle),
        MAKE_PROC(BreathWeapon, interestCombat | interestFume),
        MAKE_PROC(CarrionCrawler, interestCombat | interestFume),
        MAKE_PROC(caster_for_hire, interestCommand),
        MAKE_PROC(citizen, interestCombat),
        MAKE_PROC(cityguard, interestCombat | interestIdle),
        MAKE_PROC(cleric_guildmasters, interestGM),
        MAKE_PROC(cocoon_proc, interestCommand | interestIdle),
        MAKE_PROC(coldcaster, interestCombat),
        MAKE_PROC(death_knell, interestGlue | interestDeath),
        MAKE_PROC(delivery_beast, interestIdle),
        MAKE_PROC(delivery_elf, interestIdle),
        MAKE_PROC(druid_guildmasters, interestGM),
        MAKE_PROC(earth_elemental, interestCombat),
        MAKE_PROC(eleccaster, interestCombat),
        MAKE_PROC(fido, interestIdle),
        MAKE_PROC(fire_elemental, interestCombat),
        MAKE_PROC(firecaster, interestCombat),
        MAKE_PROC(gate_proc, interestCommand),
        MAKE_PROC(generic_bard, interestSmart | interestTimeOut),
        MAKE_PROC(generic_cleric, interestSmart),
        MAKE_PROC(generic_druid, interestSmart),
        MAKE_PROC(generic_mage, interestSmart),
        MAKE_PROC(generic_paladin, interestSmart),
        MAKE_PROC(generic_psi, interestSmart),
        MAKE_PROC(generic_ranger, interestSmart),
        MAKE_PROC(generic_thief, interestSmart),
        MAKE_PROC(generic_warrior, interestSmart),
#ifdef TROG_SHAMAN
        MAKE_PROC(ghostsoldier, interestCombat | interestIdle),
#endif
        MAKE_PROC(ghoul, interestCombat | interestFume),
#ifdef TROG_SHAMAN
        MAKE_PROC(golgar, interestIdle),
#endif
        MAKE_PROC(herohunter, interestGlue | interestIdle),
        MAKE_PROC(janitor, interestIdle),
        MAKE_PROC(jugglernaut, interestIdle),
#ifdef TROG_SHAMAN
        MAKE_PROC(keystone, interestIdle | interestCombat),
#endif
        MAKE_PROC(lag_monster, interestCommand),
#ifdef LATTIMORE
        MAKE_PROC(lattimore, interestIdle | interestReceive | interestDelete),
#endif
        MAKE_PROC(liquid_proc, interestCommand),
        MAKE_PROC(lone_troll, interestIdle),
        MAKE_PROC(mage_guildmasters, interestGM),
        MAKE_PROC(mayor, interestIdle),
        MAKE_PROC(mob_hero_ring, interestCommand),
        MAKE_PROC(MordGuard, interestCombat | interestIdle),
        MAKE_PROC(NewThalosMayor, interestIdle),
        MAKE_PROC(NudgeNudge, interestIdle),
        MAKE_PROC(paladin_guildmasters, interestGM),
        MAKE_PROC(pawn_owner, interestCommand),
        MAKE_PROC(possession_mob, interestIdle | interestCombat),
        MAKE_PROC(psi_guildmasters, interestGM),
        MAKE_PROC(punching_bag, interestDamage),
        MAKE_PROC(ranger_guildmasters, interestGM),
        MAKE_PROC(receptionist, interestGlue | interestCommand |
                  interestEnter | interestDropped),
        MAKE_PROC(RepairGuy, interestReceive),
        MAKE_PROC(replicant, interestIdle),
        MAKE_PROC(Ringwraith, interestGlue | interestIdle),
        MAKE_PROC(rivendell_gandalf, interestSmart),
        MAKE_PROC(rivendell_guard, interestSmart),
        MAKE_PROC(RustMonster, interestIdle | interestCombat | interestFume),
        MAKE_PROC(shadow, interestCombat | interestFume),
#ifdef TROG_SHAMAN
        MAKE_PROC(shaman, interestCombat | interestIdle),
#endif
        MAKE_PROC(shifter_guildmasters, interestGM),
        MAKE_PROC(shop_keeper, interestCommand | interestDeath),
        MAKE_PROC(snake, interestCombat | interestFume),
        //constrictor snake
        MAKE_PROC(constrictor_snake, interestCombat | interestBindAction),
        MAKE_PROC(StatTeller, interestCombat | interestCommand),
        MAKE_PROC(StormGiant, interestCombat | interestFume),
        MAKE_PROC(sugar_plum, interestEnter | interestLeft | interestAbandon),
        MAKE_PROC(SultanGuard, interestCombat | interestIdle),
        MAKE_PROC(temple_labrynth_liar, interestIdle),
        MAKE_PROC(temple_labrynth_sentry, interestCombat),
        MAKE_PROC(thief, interestIdle),
        MAKE_PROC(thief_guildmasters, interestGM),
        MAKE_PROC(tormentor, interestCommand),
        MAKE_PROC(trapper, interestCombat | interestFume | interestIdle),
        MAKE_PROC(trogcook, interestIdle),
        MAKE_PROC(troguard, interestCombat | interestIdle),
        MAKE_PROC(tyrsis_magician, interestCombat),
        MAKE_PROC(warrior_guildmasters, interestGM),
        MAKE_PROC(water_elemental, interestCombat),
        MAKE_PROC(WeaponGuy, interestReceive),
        MAKE_PROC(web_slinger, interestCombat),
        MAKE_PROC(wild_undead, interestIdle | interestCombat | interestFume),
        MAKE_PROC(vampire_mist, interestCommand),
        MAKE_PROC(retarded_bard, interestSmart | interestTimeOut ),
#ifdef JAVA
        { "java", (MobOccurHandler) java, interestCreate | interestInit }
#endif
    };
const int	mob_proc_count = (sizeof(mob_proc_associations) /
                            sizeof(*mob_proc_associations));


class obj_proc_assoc {
public:
    const char*		name;
    ObjOccurHandler	proc;
    unsigned long	interest;
}
obj_proc_associations[] =
    {
        MAKE_PROC(Fountain, interestCommand),
        MAKE_PROC(astral_berry, interestCommand),
        MAKE_PROC(atm_machine, interestCommand),
        MAKE_PROC(board, interestCommand | interestInit),
        MAKE_PROC(book, interestCommand | interestCreate | interestDelete),
        MAKE_PROC(nodrop, interestCommand),
        MAKE_PROC(obj_hero_ring, interestCommand),
        MAKE_PROC(soap, interestCommand),
        MAKE_PROC(range_gate,
                  interestInit | interestCommand | interestFree | interestClone),
#ifdef JAVA
        { "java", (ObjOccurHandler) java, interestCreate | interestInit }
#endif
    };
const int	obj_proc_count = (sizeof(obj_proc_associations) /
                            sizeof(*obj_proc_associations));

class room_proc_assoc {
public:
    const char*		name;
    RoomOccurHandler	proc;
    unsigned long	interest;
}
room_proc_associations[] =
    {
        MAKE_PROC(Donation, interestCommand),
        MAKE_PROC(House, interestCommand | interestInit | interestFree),
        MAKE_PROC(bank, interestCommand),
        MAKE_PROC(dump, interestCommand | interestLeft),
        MAKE_PROC(forge, interestHuh),
        MAKE_PROC(god_protected, 0),
        MAKE_PROC(kill_shift, interestCommand),
        MAKE_PROC(password, interestInit | interestEnter | interestCommand | interestHuh | interestFree),
        MAKE_PROC(pawnshop, interestCommand),
        MAKE_PROC(pet_shops, interestCommand),
        MAKE_PROC(pray_for_items, interestCommand),
        MAKE_PROC(room_saver, interestDropped | interestPicked | interestDelete | interestCreate),
        MAKE_PROC(magic_path, interestCommand | interestEnter | interestInit | interestFree),
        MAKE_PROC(womb, interestCommand | interestHuh | interestEnter | interestLeft),
#ifdef JAVA
        { "java", (RoomOccurHandler) java, interestCreate | interestInit }
#endif
    };
const int	room_proc_count = (sizeof(room_proc_associations) /
                             sizeof(*room_proc_associations));

proc_assoc*	ProcByName(proc_assoc* table, int size, const char* name) {
    while(--size >= 0) {
        if(!strcasecmp(table->name, name))
            return table;
        table++;
    }

    return NULL;
}

MobOccurHandler	MobProcByName(const char* name) {
    mob_proc_assoc*	assoc;

    assoc = (mob_proc_assoc*) ProcByName((proc_assoc*) mob_proc_associations,
                                         mob_proc_count,
                                         name);
    return assoc ? assoc->proc : 0;
}

ObjOccurHandler	ObjProcByName(const char* name) {
    obj_proc_assoc*	assoc;

    assoc = (obj_proc_assoc*) ProcByName((proc_assoc*) obj_proc_associations,
                                         obj_proc_count,
                                         name);
    return assoc ? assoc->proc : 0;
}

RoomOccurHandler	RoomProcByName(const char* name) {
    room_proc_assoc*	assoc;

    assoc = (room_proc_assoc*) ProcByName((proc_assoc*) room_proc_associations,
                                          room_proc_count,
                                          name);
    return assoc ? assoc->proc : 0;
}


bool AddMobProc(char_data* mob, const char* full) {
    proc_assoc*		assoc;
    char		proc[80];
    const char*		name;

    name = one_argument(full, proc);
    assoc = ProcByName((proc_assoc*) mob_proc_associations,
                       mob_proc_count, proc);
    if(assoc == 0)
        return false;

    mob->specials.push_back(SpecialProc(full, assoc->interest, 0, assoc->proc));

    SpecialProc* it = &mob->specials.back();

    if(it->interest & interestInit)
        ((MobOccurHandler) it->proc)(mob, NULL, occurInit, 0, name, it);

    /* make sure the idle time bit is set correctly */
    REMOVE_BIT(mob->mob_act, ACT_IDLE);
    for(unsigned int i=0;i<mob->specials.size() ; ++i)
        if(mob->specials[i].interest & interestIdle) {
            SET_BIT(mob->mob_act, ACT_IDLE);
            break;
        }

    return true;
}

bool AddObjProc(obj_data* obj, const char* full) {
    proc_assoc*		assoc;
    char		proc[80];
    const char*		name;

    name = one_argument(full, proc);

    assoc = ProcByName((proc_assoc*) obj_proc_associations,
                       obj_proc_count, proc);
    if(assoc == 0)
        return false;

    obj->specials.push_back(SpecialProc(full, assoc->interest, 0, assoc->proc));

    SpecialProc* it = &obj->specials.back();

    if(it->interest & interestInit)
        ((ObjOccurHandler) it->proc)(obj, NULL, occurInit, 0, name, it);

    return true;
}


bool AddRoomProc(room_data* room, const char* full) {
    proc_assoc*		assoc;
    char		proc[80];
    const char*		name;

    name = one_argument(full, proc);

    assoc = ProcByName((proc_assoc*) room_proc_associations,
                       room_proc_count, proc);
    if(assoc == 0)
        return false;

    room->specials.push_back(SpecialProc(full, assoc->interest, 0, assoc->proc));

    SpecialProc* it = &room->specials.back();

    if(it->interest & interestInit)
        ((RoomOccurHandler) it->proc)(room, NULL, occurInit, 0, name, it);

    return true;
}

bool MobHasProc(char_data* mob, MobOccurHandler proc) {
    for(unsigned int i=0;i<mob->specials.size() ;++i)
        if(mob->specials[i].proc == (void*) proc)
            return true;
    return false;
}

bool ObjHasProc(obj_data* obj, ObjOccurHandler proc) {
    for(unsigned int i=0;i<obj->specials.size() ;++i)
        if(obj->specials[i].proc == (void*) proc)
            return true;
    return false;
}

bool RoomHasProc(room_data* room, RoomOccurHandler proc) {
    for(unsigned int i=0;i<room->specials.size() ;++i)
        if(room->specials[i].proc == (void*) proc)
            return true;
    return false;
}

SpecialProc* ProcInList(vector<SpecialProc>& list, void* proc) {
    unsigned int i=0;
    while(i<list.size() && (list[i].proc != proc))
        ++i;
    if (i<list.size())
        return &list[i];
    return NULL;
}

void do_proc(COMMAND_ARGS) {
    char	type[MAX_INPUT_LENGTH];
    char	name[MAX_INPUT_LENGTH];
    char	pname[MAX_INPUT_LENGTH];

    argument = one_argument(argument, type);
    if(!*type) {
usage:
        send_to_char("usage: proc <obj|mob|room> <which> <proc>\n\r", ch);
        return;
    }

    if(is_abbrev(type, "object")) {
        argument = one_argument(argument, name);
        if(!*name)
            goto usage;

        one_argument(argument, pname);

        obj_data*	obj = get_obj_vis_world(ch, name, NULL);
        ObjOccurHandler		hnd = ObjProcByName(pname);

        if(!obj)
            send_to_char("Can't find it\n\r", ch);
        else if(!hnd)
            send_to_char("No such obj proc\n\r", ch);
        else if(ObjHasProc(obj, hnd))
            send_to_char("Object already has that proc\n\r", ch);
        else {
            AddObjProc(obj, argument);

            (hnd)(obj, NULL, occurCreate, 0, NULL,
                  ProcInList(obj->specials, (void*) hnd));
        }
    } else if(is_abbrev(type, "mobile")) {
        argument = one_argument(argument, name);
        if(!*name)
            goto usage;

        one_argument(argument, pname);

        char_data*	mob = get_char_vis_world(ch, name, NULL);
        MobOccurHandler		hnd = MobProcByName(pname);

        if(!mob)
            send_to_char("Can't find it\n\r", ch);
        else if(!hnd)
            send_to_char("No such mob proc\n\r", ch);
        else if(MobHasProc(mob, hnd))
            send_to_char("Mobile already has that proc\n\r", ch);
        else {
            AddMobProc(mob, argument);

            (hnd)(mob, NULL, occurCreate, 0, NULL,
                  ProcInList(mob->specials, (void*) hnd));
        }
    } else if(is_abbrev(type, "room")) {
        one_argument(argument, pname);

        room_data*	room = real_roomp(ch->in_room);
        RoomOccurHandler	hnd = RoomProcByName(pname);

        if(!room)
            send_to_char("Where the hell are you anyway?\n\r", ch);
        else if(!hnd)
            send_to_char("No such room proc\n\r", ch);
        else if(RoomHasProc(room, hnd))
            send_to_char("Room already has that proc\n\r", ch);
        else {
            AddRoomProc(room, argument);

            (hnd)(room, NULL, occurCreate, 0, NULL,
                  ProcInList(room->specials, (void*) hnd));
        }
    } else
        goto usage;
}
