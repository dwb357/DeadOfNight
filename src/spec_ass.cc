/**************************************************************************
*  file: spec_assign.c , Special module.                  Part of DIKUMUD *
*  Usage: Procedures assigning function pointers.                         *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1998/10/16 00:35:42 $
*  $Revision: 1.59 $
**************************************************************************/

#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#include "structs.h"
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

MobOccurHandler		MobProcByName(const char* name);
RoomOccurHandler	RoomProcByName(const char* name);
ObjOccurHandler		ObjProcByName(const char* name);

#define MAKE_PROC(x, i)	{ #x, x, i }

struct proc_assoc
{
    const char*		name;
    void*		proc;
    unsigned long	interest;
};

enum
{
    interestSmart = (interestCreate | interestIdle |
		     interestCombat | interestFume),
    interestGM = (interestSmart | interestCommand),
};

struct mob_proc_assoc
{
    const char*		name;
    MobOccurHandler	proc;
    unsigned long	interest;
}
mob_proc_associations[] =
{
    MAKE_PROC(air_elemental, interestCombat),
    MAKE_PROC(astral_pool, interestCommand),
    MAKE_PROC(banana, interestCommand),
    MAKE_PROC(blink, interestCombat),
    MAKE_PROC(blocker, interestCommand | interestInit | interestEnter),
    MAKE_PROC(bounty_hunter, interestIdle),
    MAKE_PROC(BreathWeapon, interestCombat | interestFume),
    MAKE_PROC(CarrionCrawler, interestCombat | interestFume),
    MAKE_PROC(caster_for_hire, interestCommand),
    MAKE_PROC(citizen, interestCombat),
    MAKE_PROC(cityguard, interestCombat | interestIdle),
    MAKE_PROC(cleric_guildmasters, interestGM),
    MAKE_PROC(cocoon_proc, interestCommand | interestIdle),
    MAKE_PROC(coldcaster, interestCombat),
    MAKE_PROC(death_knell, interestInit | interestDeath | interestDelete),
    MAKE_PROC(delivery_beast, interestIdle),
    MAKE_PROC(delivery_elf, interestIdle),
    MAKE_PROC(druid_guildmasters, interestGM),
    MAKE_PROC(dungeon_master,
	      interestReceive | interestCommand | interestIdle),
    MAKE_PROC(earth_elemental, interestCombat),
    MAKE_PROC(eleccaster, interestCombat),
    MAKE_PROC(fido, interestIdle),
    MAKE_PROC(fire_elemental, interestCombat),
    MAKE_PROC(firecaster, interestCombat),
    MAKE_PROC(gate_proc, interestCommand),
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
    MAKE_PROC(herohunter, interestIdle | interestDelete),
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
    MAKE_PROC(receptionist, interestCommand | interestInit | interestEnter),
    MAKE_PROC(RepairGuy, interestReceive),
    MAKE_PROC(replicant, interestIdle),
    MAKE_PROC(Ringwraith, interestIdle | interestDelete),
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
    MAKE_PROC(wild_undead, interestIdle | interestCombat | interestFume)
};
const int	mob_proc_count = (sizeof(mob_proc_associations) /
				  sizeof(*mob_proc_associations));


struct obj_proc_assoc
{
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
    MAKE_PROC(soap, interestCommand)
    };
const int	obj_proc_count = (sizeof(obj_proc_associations) /
				  sizeof(*obj_proc_associations));

struct room_proc_assoc
{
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
    MAKE_PROC(password, interestInit | interestCommand | interestHuh | interestFree),
    MAKE_PROC(pawnshop, interestCommand),
    MAKE_PROC(pet_shops, interestCommand),
    MAKE_PROC(pray_for_items, interestCommand),
    MAKE_PROC(room_saver, interestDropped | interestPicked | interestDelete | interestCreate),
    MAKE_PROC(womb, interestCommand | interestHuh | interestEnter | interestCreate | interestLeft)
    };
const int	room_proc_count = (sizeof(room_proc_associations) /
				   sizeof(*room_proc_associations));

proc_assoc*	ProcByName(proc_assoc* table, int size, const char* name)
{
    while(--size >= 0)
    {
	if(!strcasecmp(table->name, name))
	    return table;
	table++;
    }

    return NULL;
}

MobOccurHandler	MobProcByName(const char* name)
{
    mob_proc_assoc*	assoc;

    assoc = (mob_proc_assoc*) ProcByName((proc_assoc*) mob_proc_associations,
					 mob_proc_count,
					 name);
    return assoc ? assoc->proc : 0;
}

ObjOccurHandler	ObjProcByName(const char* name)
{
    obj_proc_assoc*	assoc;

    assoc = (obj_proc_assoc*) ProcByName((proc_assoc*) obj_proc_associations,
					 obj_proc_count,
					 name);
    return assoc ? assoc->proc : 0;
}

RoomOccurHandler	RoomProcByName(const char* name)
{
    room_proc_assoc*	assoc;

    assoc = (room_proc_assoc*) ProcByName((proc_assoc*) room_proc_associations,
					  room_proc_count,
					  name);
    return assoc ? assoc->proc : 0;
}


int AddMobProc(struct char_data* mob, const char* name)
{
    SpecialProc*	it;
    proc_assoc*		assoc;
    char		proc[80];

    name = one_argument(name, proc);
    assoc = ProcByName((proc_assoc*) mob_proc_associations,
		       mob_proc_count, proc);
    if(assoc == 0)
	return 0;
    
    CREATE(it, SpecialProc, 1);

    it->next = mob->specials;
    it->name = assoc->name;
    it->proc = assoc->proc;
    it->interest = assoc->interest;
    
    mob->specials = it;

    if(it->interest & interestInit)
	((MobOccurHandler) it->proc)(mob, NULL, occurInit, 0, name, it);

    /* make sure the idle time bit is set correctly */
    REMOVE_BIT(mob->mob_act, ACT_IDLE);
    for(it = mob->specials ; it ; it = it->next)
	if(it->interest & interestIdle)
	{
	    SET_BIT(mob->mob_act, ACT_IDLE);
	    break;
	}

    return 1;
}

int AddObjProc(struct obj_data* obj, const char* name)
{
    SpecialProc*	it;
    proc_assoc*		assoc;
    char		proc[80];

    name = one_argument(name, proc);

    assoc = ProcByName((proc_assoc*) obj_proc_associations, 
		       obj_proc_count, proc);
    if(assoc == 0)
	return 0;
    
    CREATE(it, SpecialProc, 1);

    it->next = obj->specials;
    it->name = assoc->name;
    it->proc = assoc->proc;
    it->interest = assoc->interest;
	    
    obj->specials = it;

    if(it->interest & interestInit)
	((ObjOccurHandler) it->proc)(obj, NULL, occurInit, 0, name, it);

    return 1;
}


int AddRoomProc(struct room_data* room, const char* name)
{
    SpecialProc*	it;
    proc_assoc*		assoc;
    char		proc[80];

    name = one_argument(name, proc);

    assoc = ProcByName((proc_assoc*) room_proc_associations,
		       room_proc_count, proc);
    if(assoc == 0)
	return 0;
    
    CREATE(it, SpecialProc, 1);

    it->next = room->specials;
    it->name = assoc->name;
    it->proc = assoc->proc;
    it->interest = assoc->interest;
	    
    room->specials = it;

    if(it->interest & interestInit)
	((RoomOccurHandler) it->proc)(room, NULL, occurInit, 0, name, it);

    return 1;
}

int MobHasProc(struct char_data* mob, void* proc)
{
    SpecialProc*	spec;
    
    for(spec = mob->specials ; spec ; spec = spec->next)
	if(spec->proc == proc)
	    return 1;
    return 0;
}

int ObjHasProc(struct obj_data* obj, void* proc)
{
    SpecialProc*	spec;
    
    for(spec = obj->specials ; spec ; spec = spec->next)
	if(spec->proc == proc)
	    return 1;
    return 0;
}

int RoomHasProc(struct room_data* room, void* proc)
{
    SpecialProc*	spec;
    
    for(spec = room->specials ; spec ; spec = spec->next)
	if(spec->proc == proc)
	    return 1;
    return 0;
}

SpecialProc* ProcInList(SpecialProc* list, void* proc)
{
    while(list && (list->proc != proc))
	list = list->next;
    
    return list;
}

void do_proc(struct char_data *ch, char *argument, int cmd)
{
    char	type[MAX_INPUT_LENGTH];
    char	name[MAX_INPUT_LENGTH];
    char	pname[MAX_INPUT_LENGTH];
    
    argument = one_argument(argument, type);
    if(!*type)
    {
    usage:
	send_to_char("usage: proc <obj|mob|room> <which> <proc>\n\r", ch);
	return;
    }
    
    if(is_abbrev(type, "object"))
    {
	argument = one_argument(argument, name);
	if(!*name)
	    goto usage;
    
	argument = one_argument(argument, pname);
	if(!*pname)
	    goto usage;
    
	struct obj_data*	obj = get_obj_vis_world(ch, name, NULL);
	ObjOccurHandler		hnd = ObjProcByName(pname);
	
	if(!obj)
	    send_to_char("Can't find it\n\r", ch);
	else if(!hnd)
	    send_to_char("No such obj proc\n\r", ch);
	else if(ObjHasProc(obj, hnd))
	    send_to_char("Object already has that proc\n\r", ch);
	else
	{
	    AddObjProc(obj, pname);
	    
	    (hnd)(obj, NULL, occurCreate, 0, NULL,
		  ProcInList(obj->specials, hnd));
	}
    }
    else if(is_abbrev(type, "mobile"))
    {
	argument = one_argument(argument, name);
	if(!*name)
	    goto usage;
    
	argument = one_argument(argument, pname);
	if(!*pname)
	    goto usage;
    
	struct char_data*	mob = get_char_vis_world(ch, name, NULL);
	MobOccurHandler		hnd = MobProcByName(pname);
	
	if(!mob)
	    send_to_char("Can't find it\n\r", ch);
	else if(!hnd)
	    send_to_char("No such mob proc\n\r", ch);
	else if(MobHasProc(mob, hnd))
	    send_to_char("Mobile already has that proc\n\r", ch);
	else
	{
	    AddMobProc(mob, pname);
	    
	    (hnd)(mob, NULL, occurCreate, 0, NULL,
		  ProcInList(mob->specials, hnd));
	}
    }
    else if(is_abbrev(type, "room"))
    {
	argument = one_argument(argument, pname);
	if(!*pname)
	    goto usage;
    
	struct room_data*	room = real_roomp(ch->in_room);
	RoomOccurHandler	hnd = RoomProcByName(pname);
	
	if(!room)
	    send_to_char("Where the hell are you anyway?\n\r", ch);
	else if(!hnd)
	    send_to_char("No such room proc\n\r", ch);
	else if(RoomHasProc(room, hnd))
	    send_to_char("Room already has that proc\n\r", ch);
	else
	{
	    AddRoomProc(room, pname);
	    
	    (hnd)(room, NULL, occurCreate, 0, NULL,
		  ProcInList(room->specials, hnd));
	}
    }
    else
	goto usage;
}
