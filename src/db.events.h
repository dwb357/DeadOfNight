#ifndef DB_EVENTS_H
#define DB_EVENTS_H

#include "events.h"

class object_event : public event_t
{
public:
    object_event(obj_data* object, const char* type)
	: event_t("%s: %s", type, OBJ_NAME(object))
    {
	m_object = object;
    }

    obj_data*	obj() const	{ return m_object;}
    OBJECT	obj_id() const	{ return m_object->myIdent; }

private:
    obj_data* m_object;
};

class mobile_event : public event_t
{
public:
    mobile_event(char_data* mob, const char* type)
	: event_t("%s: %s", type, GET_NAME(mob))
    {
	m_mob = mob->myIdent;
    }

    char_data*	mob() const	{ return FindChar(m_mob); }
    CHARACTER	mob_id() const	{ return m_mob; }

private:
    CHARACTER m_mob;
};

#endif
