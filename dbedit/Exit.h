#ifndef EXIT_H
#define EXIT_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef FLAGS_H
#include "Flags.h"
#endif

#include <iostream.h>

class Editor;

class Exit
{
public:
    Exit(void);
    Exit(const Exit& src);
    ~Exit(void);
    
    Exit& operator=(const Exit& src);
    
    const char*		Name(const char* k);
    const char*		Name(void) const	{ return name; }

    const char*		Description(const char* d);
    const char*		Description(void) const	{ return description; }

    void		Describe(char* buf, int len);
    
    int			Available(void) const	{ return dest == 0; }

    int			Edit(const char* title);
    
    int			EditString(int index);
    int			EditNumber(int index);
    int			EditFlags(int index);
    
    void		DrawString(Editor* win, int index, int high);
    void		DrawNumber(Editor* win, int index, int high);
    void		DrawFlags(Editor* win, int index, int high);

private:
    char*		name;
    char*		description;
    
    Flags		flags;
    VNUM		key;
    VNUM		dest;

friend istream&	operator>>(istream&, Exit&);
friend ostream& operator<<(ostream&, Exit&);

friend class Simulator;

};

#endif
