#ifndef OCCURTYPES_H
#define OCCURTYPES_H

/*
 * Copr. 1994-2003 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/12/12 13:30:45 $
*  $Revision: 1.25 $
 */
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

#endif
