#ifndef DB_EVENTS_H
#define DB_EVENTS_H

/*
 * Copr. 1995 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:57 $
*  $Revision: 1.6 $
 */

#include "db.h"
#include "events.h"
#include "structs.h"
#include "utils.h"

class object_event : public event_t {
public:
    object_event(obj_data* object, const char* type)
            : event_t("%s: %s", type, OBJ_NAME(object)) {
        m_object = object;
    }

    obj_data*	obj() const	{
        return m_object;
    }
    OBJECT	obj_id() const	{
        return m_object->Ident();
    }

private:
    obj_data* m_object;
};

class mobile_event : public event_t {
public:
    mobile_event(char_data* mob, const char* type)
            : event_t("%s: %s", type, GET_NAME(mob)) {
        m_mob = mob->Ident();
    }

    char_data*	mob() const	{
        return FindChar(m_mob);
    }
    CHARACTER	mob_id() const	{
        return m_mob;
    }

private:
    CHARACTER m_mob;
};

#endif
