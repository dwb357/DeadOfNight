#ifndef DB_EVENTS_H
#define DB_EVENTS_H

/*
 * Copr. 1995 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 22:02:20 $
*  $Revision: 1.9 $
 */

#include "db.h"
#include "events.h"
#include "structs.h"
#include "utils.h"

class object_event : public event_t {
public:
    object_event(obj_data* object, const char* type)
            : event_t("%s: %s", type, OBJ_NAME(object).c_str()) {
        m_object = object->Ident();
    }

    obj_data*	obj() const	{
        return FindObject(m_object);
    }
    GAMEDATA	obj_id() const	{
        return m_object;
    }

private:
    GAMEDATA m_object;
};

class mobile_event : public event_t {
public:
    mobile_event(char_data* mob_in, const char* type)
            : event_t("%s: %s", type, GET_NAME(mob_in).c_str()) {
        m_mob = mob_in->Ident();
    }

    char_data*	mob() const	{
        return FindChar(m_mob);
    }
    GAMEDATA	mob_id() const	{
        return m_mob;
    }

private:
    GAMEDATA m_mob;
};

#endif
