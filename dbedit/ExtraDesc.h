#ifndef EXTRADESC_H
#define EXTRADESC_H

#ifndef EDIT_H
#include "edit.h"
#endif

#include <iostream.h>
#include <string.h>
#include <stdlib.h>

class ExtraDesc
{
public:
    ExtraDesc(void)
    {
	key = 0;
	desc = 0;
    }
    ExtraDesc(const ExtraDesc& src)
    {
	key = desc = 0;

	Key(src.key);
	Desc(src.desc);
    }
    ~ExtraDesc(void)
    {
	if(key)		free((char*) key);
	if(desc)	free((char*) desc);
    }
    
    ExtraDesc&		operator=(const ExtraDesc& src)
    {
	Key(src.key);
	Desc(src.desc);

	return *this;
    }
	
    int			Edit(const char* title);
    void		Describe(char* desc, int len) const;

    int			Available(void) const
    {
	return key == 0;
    }

    const char*		Key(const char* src);
    const char*		Key(void)		{ return key; }

    const char*		Desc(const char* src);
    const char*		Desc(void)		{ return desc; }
    
private:
    char*		key;
    char*		desc;

friend ostream&		operator<<(ostream& str, ExtraDesc& ex);
friend istream&		operator>>(istream& str, ExtraDesc& ex);
    
friend class	ExtraDescEditor;
    
};

#endif
