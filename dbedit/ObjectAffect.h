#ifndef OBJECTAFFECT_H
#define OBJECTAFFECT_H

#ifndef EDIT_H
#include "edit.h"
#endif

#include <iostream.h>

class ObjectAffect
{
public:
    ObjectAffect(void)
    {
	location = 0;
	modifier = 0;
    }
    ObjectAffect(const ObjectAffect& src)
    {
	location = src.location;
	modifier = src.modifier;
    }
    
    ObjectAffect&	operator=(const ObjectAffect& src)
    {
	location = src.location;
	modifier = src.modifier;

	return *this;
    }
    
    int			Edit(const char* title);
    void		Describe(char* desc, int len) const;

    int			Available(void) const
    {
	return location == 0 && modifier == 0;
    }
    
private:
    dword		location;
    dword		modifier;

friend ostream&		operator<<(ostream&, ObjectAffect&);
friend istream&		operator>>(istream&, ObjectAffect&);

friend class		AffectEditor;
    
};

#endif
