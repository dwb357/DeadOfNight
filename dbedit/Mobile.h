#ifndef MOBILE_H
#define MOBILE_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef SELECT_H
#include "Select.h"
#endif
#ifndef FLAGS_H
#include "Flags.h"
#endif

#include <iostream.h>

class Editor;

class Mobile
{
public:
    Mobile(void);
    Mobile(const Mobile& src);
    ~Mobile(void);
    
    Mobile&		operator=(const Mobile& mob);
    
    int			Edit(void);
    int			Standardize(void);
    void		Evaluate(void);
    
    VNUM		VNum(void) const	{ return number; }
    const char*		Name(void) const	{ return name; }

    void		Name(const char*);
    void		Action(const char*);
    void		View(const char*);
    void		Description(const char*);
    void		MaxHit(const char*);
    void		Damage(const char*);
    
private:
    VNUM		number;
    
    char*		name;
    char*		action;
    char*		view;
    char*		description;
    
    char		type;
    
    Flags		mob_act;
    Flags		affects;
    dword		alignment;
    
    dword		speed;
    
    dword		level;
    dword		hitroll;
    dword		armor;
    
    char*		damage;

    char*		max_hit;
    dword		max_mana;
    dword		max_move;

    dword		gold;
    dword		exp;
    Select		race;

    Select		position;
    Select		def_position;
    Select		sex;

    Flags		immune;
    Flags		resist;
    Flags		susc;
    
    char*		sound;
    char*		distant;

    enum
    {
	MAX_MOB_PROC = 5
	};
    
    char*		procs[MAX_MOB_PROC];
				  
public:

    int			EditString(int index);
    int			EditNumber(int index);
    int			EditFlags(int index);
    int			EditSelect(int index);
    
    void		DrawString(Editor* win, int index, int high);
    void		DrawNumber(Editor* win, int index, int high);
    void		DrawFlags(Editor* win, int index, int high);
    void		DrawSelect(Editor* win, int index, int high);
    void		DrawLabel(Editor* win, int index, int high);

friend istream&	operator>>(istream&, Mobile&);
friend ostream& operator<<(ostream&, Mobile&);
    
};

#endif
