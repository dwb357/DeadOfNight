#ifndef FLAGS_H
#define FLAGS_H

#ifndef EDIT_H
#include "edit.h"
#endif

#include <stream.h>

class CursesWindow;

class Flags
{
public:
    Flags(const char** n, int max);
    Flags(const Flags& s);
    
    Flags&		operator=(const Flags& src);
    Flags&		operator=(unsigned long src);

    operator long(void) const			{ return bits; }

    int			Edit(const char* title);
    void		Describe(char* ptr, int len) const;

    const char*		BitName(int i) const;

    unsigned long	Bits(void) const	{ return bits; }
    unsigned long	Bits(unsigned long b)	{ return bits = b; }
    unsigned long&	Bits(void)		{ return bits; }

    int			Max(void)		{ return max; }
    
private:
    unsigned long	bits;
    const char**	names;
    int			max;

friend ostream&	operator<<(ostream& str, Flags& sel);
friend istream& operator>>(istream& str, Flags& sel);
    
};

inline Flags::Flags(const Flags& src)
{
    names = src.names;
    bits = src.bits;
    max = src.max;
}

inline Flags& Flags::operator=(const Flags& src)
{
    names = src.names;
    bits = src.bits;
    max = src.max;
    
    return *this;
}

inline Flags& Flags::operator=(unsigned long src)
{
    bits = src;
    
    return *this;
}

#endif
