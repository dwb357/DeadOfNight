#ifndef OCCUR_H
#define OCCUR_H

/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.23 $
 */
#ifndef __EVENTS__
#include "events.h"
#endif

#include "structs.h"

enum OccurType
{
    /* valid for mob, obj, or room */
    occurCommand,		// interpret commands
    occurCreate,		// created
    occurDelete,		// deleted
    occurHuh,			// undefined command
    occurInit,			// one-time initialization
    occurFree,			// released from memory
    occurClone,			// copied
    occurEnter,			// somebody entered the room
    occurLeft,			// somebody left the room
    occurHaveLeft,		// somebody REALLY left the room
    occurDropped,		// something dropped
    occurPicked,		// something picked up

    /* room specific selectors */

    /* mob specific selectors */
    occurIdle,			// twiddle your thumbs dood
    occurCombat,		// hit him again sam
    occurDeath,			// killed by another
    occurKill,			// mob killed another
    occurReceive,		// somebody gave you something
    occurPay,			// somebody paid you gold
    occurFume,			// aggr mob about to attack
    occurAbandon,		// not following no more
    occurDamage,		// mob takes damage
    occurTimeOut,		// a mob's Timer Finishes
    occurBindAction,		// occurCombat when mob is binding someone

    /* object specific selectors */
    occurGive,			// about to be given away
    occurSteal,			// about to be stolen
    occurDrop			// about to be dropped

};

enum InterestType
{
    interestCommand = 1 << occurCommand,
    interestCreate = 1 << occurCreate,
    interestDelete = 1 << occurDelete,
    interestHuh = 1 << occurHuh,
    interestInit = 1 << occurInit,
    interestFree = 1 << occurFree,
    interestClone = 1 << occurClone,

    /* room specific selectors */
    interestEnter = 1 << occurEnter,
    interestLeft = 1 << occurLeft,
    interestHaveLeft = 1 << occurHaveLeft,
    interestDropped = 1 << occurDropped,
    interestPicked = 1 << occurPicked,

    /* mob specific selectors */
    interestIdle = 1 << occurIdle,
    interestCombat = 1 << occurCombat,
    interestDeath = 1 << occurDeath,
    interestKill = 1 << occurKill,
    interestReceive = 1 << occurReceive,
    interestPay = 1 << occurPay,
    interestFume = 1 << occurFume,
    interestAbandon = 1 << occurAbandon,
    interestDamage = 1 << occurDamage,
    interestTimeOut = 1 << occurTimeOut,
    interestBindAction = 1 << occurBindAction,

    /* object specific selectors */
    interestGive = 1 << occurGive,
    interestSteal = 1 << occurSteal,
    interestDrop = 1 << occurDrop,

    interestAll = -1
};

typedef bool (*MobOccurHandler)(char_data* target,
                               char_data* sender,
                               OccurType type,
                               int subType,
                               const void* argument,
                               SpecialProc *sp);

typedef bool (*ObjOccurHandler)(obj_data* target,
                               char_data* sender,
                               OccurType type,
                               int subType,
                               const void* argument,
                               SpecialProc *sp);

typedef bool (*RoomOccurHandler)(room_data* target,
                                char_data* sender,
                                OccurType type,
                                int subType,
                                const void* argument,
                                SpecialProc *sp);

bool OccurToPresent(char_data* ch, // check everything in same room
                    OccurType type,
                    int subType,
                    const char* argument);

bool OccurToMob(char_data* targ,
                char_data* sender,
                OccurType type,
                long subType,
                const char* argument);

bool OccurToObj(obj_data* targ,
                char_data* sender,
                OccurType type,
                long subType,
                const char* argument);

bool OccurToRoom(room_data* targ,
                 char_data* sender,
                 OccurType type,
                 long subType,
                 const char* argument);

bool	AddMobProc(char_data* mob, const char* name);
bool	AddObjProc(obj_data* obj, const char* name);
bool	AddRoomProc(room_data* room, const char* name);

bool	MobHasProc(char_data* mob, MobOccurHandler proc);
bool	ObjHasProc(obj_data* obj, ObjOccurHandler proc);
bool	RoomHasProc(room_data* room, RoomOccurHandler proc);

MobOccurHandler		MobProcByName(const char* name);
ObjOccurHandler		ObjProcByName(const char* name);
RoomOccurHandler	RoomProcByName(const char* name);

#endif
