#ifndef OCCUR_H
#define OCCUR_H

/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/12/12 13:30:45 $
*  $Revision: 1.25 $
 */
#ifndef __EVENTS__
#include "events.h"
#endif

#include "structs.h"

#include "cmdtab.h"

#ifndef OCCURTYPES_H
#include "occur_types.h"
#endif

#define SPEC_MOB_ARGS	char_data* targ, char_data *ch, OccurType type, \
			CmdType cmd, const void*arg, SpecialProc<char_data>* sp

typedef bool (*MobOccurHandler)(SPEC_MOB_ARGS);

#define SPEC_OBJ_ARGS	obj_data* targ, char_data *ch, OccurType type, \
			CmdType cmd, const void*arg, SpecialProc<obj_data>* sp

typedef bool (*ObjOccurHandler)(SPEC_OBJ_ARGS);

#define SPEC_ROOM_ARGS	room_data* targ, char_data *ch, OccurType type, \
			CmdType cmd, const void*arg, SpecialProc<room_data>* sp

typedef bool (*RoomOccurHandler)(SPEC_ROOM_ARGS);

bool OccurToPresent(char_data* ch, // check everything in same room
                    OccurType type,
                    CmdType subType,
                    const char* argument);

bool OccurToMob(char_data* targ,
                char_data* sender,
                OccurType type,
                CmdType subType,
                const char* argument);

bool OccurToObj(obj_data* targ,
                char_data* sender,
                OccurType type,
                CmdType subType,
                const char* argument);

bool OccurToRoom(room_data* targ,
                 char_data* sender,
                 OccurType type,
                 CmdType subType,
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

template <typename __type>
SpecialProc<__type>* ProcInList(vector<SpecialProc<__type> >& list,
				bool (*proc)(__type* targ,
					     char_data* ch,
					     OccurType type,
					     CmdType cmd,
					     const void* arg,
					     SpecialProc<__type>* sp))
{
    typename std::vector<SpecialProc<__type> >::iterator it;

    for(it = list.begin() ; it != list.end() ; ++it)
	if((*it).proc == proc)
	    return &(*it);

    return NULL;
}

#endif
