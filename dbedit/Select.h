#ifndef SELECT_H
#define SELECT_H

#ifndef EDIT_H
#include "edit.h"
#endif

#include <stream.h>

class CursesWindow;

class Select
{
public:
    Select(void);
    Select(const char** strs, int max);
    Select(const Select& src);
    
    Select&		operator=(const Select& src);
    Select&		operator=(long src);

    operator long(void) const			{ return value; }

    int			Edit(const char* title);
    void		Describe(char* ptr, int len) const;

    long		Value(void) const	{ return value; }
    long&		Value(void)		{ return value; }
    long		Value(long v)		{ return value = v; }
    
    const char*		ItemName(int item) const;

    void	       	Names(const char** strs, int max);
    
private:
    long		value;
    const char**	names;
    long		max;

friend ostream&	operator<<(ostream& str, Select& sel);
friend istream& operator>>(istream& str, Select& sel);
    
};

inline Select::Select(const char** strs, int m)
{
    value = 0;
    names = strs;
    max = m;
}

inline Select::Select(const Select& src)
{
    value = src.value;
    names = src.names;
    max = src.max;
}

inline Select::Select(void)
{
    value = 0;
    names = 0;
    max = 0;
}

inline Select& Select::operator=(const Select& src)
{
    value = src.value;
    names = src.names;
    max = src.max;
    
    return *this;
}

inline Select& Select::operator=(long v)
{
    value = v;
    
    return *this;
}

inline void Select::Names(const char** s, int m)
{
    names = s;
    max = m;
}

#endif
