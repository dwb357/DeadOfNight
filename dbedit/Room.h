#ifndef ROOM_H
#define ROOM_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef EXIT_H
#include "Exit.h"
#endif
#ifndef SELECT_H
#include "Select.h"
#endif
#ifndef EXTRADESC_H
#include "ExtraDesc.h"
#endif

#include <iostream.h>

class Editor;

class Room
{
public:
    Room(void);
    Room(const Room& src);
    ~Room(void);
    
    Room& operator=(const Room& src);

    int			Edit(void);
    void		Describe(char* desc, int len) const;

    const char*		Name(void) const	{ return name; }
    VNUM		VNum(void) const	{ return number; }
    
    const char*		Name(const char* n);
    const char*		Desc(const char* d);

public:
    int			EditString(int index);
    int			EditNumber(int index);
    int			EditFlags(int index);
    int			EditSelect(int index);
    int			EditExtras(int index);
    int			EditExits(int index);
    
    void		DrawString(Editor* win, int index, int high);
    void		DrawNumber(Editor* win, int index, int high);
    void		DrawFlags(Editor* win, int index, int high);
    void		DrawSelect(Editor* win, int index, int high);
    void		DrawLabel(Editor* win, int index, int high);
    void		DrawAffects(Editor* win, int index, int high);

    void		DrawExtras(Editor* win, int index, int high);
    void		DrawExits(Editor* win, int index, int high);
    
protected:
    VNUM		number;
    
    char*		name;
    char*		description;
    
    dword		zone;
    
    Flags		flags;
    
    Select		sector_type;

    Select		river_dir;
    dword		river_speed;
    
    dword		moblim;
    
    Flags		tele_mask;
    dword		tele_time;
    VNUM		tele_targ;
    dword		tele_cnt;

    enum 
    {
	MAX_ROOM_EXIT = 6,
	MAX_ROOM_EXTRA = 20,
	MAX_ROOM_PROC = 6
	};
	
    Exit		exits[MAX_ROOM_EXIT];
    ExtraDesc		extras[MAX_ROOM_EXTRA];
    char*		procs[MAX_ROOM_PROC];
    
friend istream&	operator>>(istream&, Room&);
friend ostream& operator<<(ostream&, Room&);

friend class Simulator;    
};

#endif
