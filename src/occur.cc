/* ************************************************************************
 *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:39 $
*  $Revision: 1.18 $
************************************************************************* */

#include "system.h"
#include "structs.h"
#include "occur.h"
#include "utils.h"
#include "db.h"

bool OccurToPresent(char_data* ch, OccurType type,
                    CmdType subType, const char* argument) {
    obj_data* obj;
    room_data* rp;

    if (ch->in_room == NOWHERE)
        return false;

    /* special in room? */
    if((rp = real_roomp(ch->in_room)) &&
            OccurToRoom(rp, ch, type, subType, argument))
        return true;

    /* special in equipment list? */
    for(int j = (MAX_WEAR - 1) ; j > 0 ; --j) {
        if((obj = FindObject(ch->equipment[j])) != 0) {
            if(OccurToObj(obj, ch, type, subType, argument))
                return true;
        }
    }

    /* special in inventory? */
#if 0
    {
        game_list<obj_data*>	__list = ch->carrying;
        game_list<obj_data*>::iterator __it;

        for(__it = __list.begin() ; __it != __list.end() ; __it++) {
            obj = *__it;
            if(OccurToObj(obj, ch, type, subType, argument))
                return true;
        }
    }
#else
    OBJ_IN_GDLIST(obj2, ch->carrying) {
        if(OccurToObj(obj2, ch, type, subType, argument))
            return true;
    } END;
#endif

    /* special in mobile present? */
    if(rp) {
        CHAR_IN_GDLIST(mob, rp->people) {
            if(IS_MOB(mob) && OccurToMob(mob, ch, type, subType, argument))
                return true;
	} END;
    }

    /* special in object present? */
    if(rp) {
        OBJ_IN_GDLIST(obj2, rp->contents) {
            if(OccurToObj(obj2, ch, type, subType, argument))
                return true;
	} END;
    }

    return false;
}

bool OccurToMob(char_data* targ,
                char_data* sender,
                OccurType type,
                CmdType subType,
                const char* argument) {
    MobOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);

    for(unsigned int i=0;i< targ->specials.size() ;++i) {
        if((proc = (MobOccurHandler) targ->specials[i].proc) != NULL &&
                (targ->specials[i].interest & interest) &&
                (*proc)(targ, sender, type, subType, argument, &targ->specials[i]))
            return true;
    }

    return false;
}

bool OccurToObj(obj_data* targ,
                char_data* sender,
                OccurType type,
                CmdType subType,
                const char* argument) {
    ObjOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);

    for(unsigned int i=0;i< targ->specials.size() ;++i) {
        if((proc = (ObjOccurHandler) targ->specials[i].proc) != NULL &&
                (targ->specials[i].interest & interest) &&
                (*proc)(targ, sender, type, subType, argument, &targ->specials[i]))
            return true;
    }

    return false;
}

bool OccurToRoom(room_data* targ,
                 char_data* sender,
                 OccurType type,
                 CmdType subType,
                 const char* argument) {
    RoomOccurHandler	proc;
    InterestType	interest = (InterestType) (1 << type);

    for(unsigned int i=0;i< targ->specials.size() ;++i) {
        if((proc = (RoomOccurHandler) targ->specials[i].proc) != NULL &&
                (targ->specials[i].interest & interest) &&
                (*proc)(targ, sender, type, subType, argument, &targ->specials[i]))
            return true;
    }

    return false;
}

