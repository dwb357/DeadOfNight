/* ************************************************************************
 *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/26 09:55:04 $
*  $Revision: 1.10.8.1 $
************************************************************************* */

#include "config.h"
#include "structs.h"
#include "occur.h"
#include "utils.h"
#include "db.h"

bool char_data::OccurToPresent(OccurType type, 
		   int subType, const char* argument) {
    obj_data* obj;
    struct room_data* rp;
  
    if (in_room == NOWHERE)
	return 0;
  
    /* special in room? */
    if((rp = real_roomp(in_room)) && 
       OccurToRoom(rp, this, type, subType, argument))
	return 1;
 
    /* special in equipment list? */
    for(int j = (MAX_WEAR - 1) ; j > 0 ; --j)
    {
	if((obj = FindObject(equipment[j])) != 0)
	{
	    if(OccurToObj(obj, this, type, subType, argument))
		return 1;
	}
    }

    /* special in inventory? */
#if 0
    {
	game_list<obj_data*>	__list = carrying;
	game_list<obj_data*>::iterator __it;

	for(__it = __list.begin() ; __it != __list.end() ; __it++)
	{
	    obj = *__it;
	    if(OccurToObj(obj, this, type, subType, argument))
		return 1;
	}
    }
#else
    OBJ_IN_OBJLIST(obj, carrying)
	if(OccurToObj(obj, this, type, subType, argument))
	    return 1;
    END;
#endif

    /* special in mobile present? */
    if(rp)
    {
	CHAR_IN_CHARLIST(mob, rp->people)
	    if(IS_MOB(mob) && mob->OccurToMob(this, type, subType, argument))
		return 1;
	END;
    }
    
    /* special in object present? */
    if(rp)
    {
	OBJ_IN_OBJLIST(obj, rp->contents)
	    if(OccurToObj(obj, this, type, subType, argument))
		return 1;
	END;
    }
  
    return 0;
}

bool char_data::OccurToMob(char_data* sender,
		OccurType type,
		long subType,
		const char* argument) {
    SpecialProc*	special;
    MobOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);
    
    for(special = specials ; special ; special = special->next)
    {
	if((proc = (MobOccurHandler) special->proc) != NULL &&
	   (special->interest & interest) &&
	   (*proc)(this, sender, type, subType, argument, special))
	    return TRUE;
    }

    return FALSE;
}

bool OccurToObj(struct obj_data* targ, 
		struct char_data* sender,
		OccurType type,
		long subType,
		const char* argument)
{
    SpecialProc*	special;
    ObjOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);
    
    for(special = targ->specials ; special ; special = special->next)
    {
	if((proc = (ObjOccurHandler) special->proc) != NULL &&
	   (special->interest & interest) &&
	   (*proc)(targ, sender, type, subType, argument, special))
	    return TRUE;
    }

    return FALSE;
}

bool OccurToRoom(struct room_data* targ, 
		 struct char_data* sender,
		 OccurType type,
		 long subType,
		 const char* argument)
{
    SpecialProc*	special;
    RoomOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);
    
    for(special = targ->specials ; special ; special = special->next)
    {
	if((proc = (RoomOccurHandler) special->proc) != NULL &&
	   (special->interest & interest) &&
	   (*proc)(targ, sender, type, subType, argument, special))
	    return TRUE;
    }

    return FALSE;
}

