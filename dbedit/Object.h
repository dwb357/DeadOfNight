#ifndef OBJECT_H
#define OBJECT_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef FLAGS_H
#include "Flags.h"
#endif
#ifndef SELECT_H
#include "Select.h"
#endif
#ifndef OBJECTAFFECT_H
#include "ObjectAffect.h"
#endif
#ifndef EXTRADESC_H
#include "ExtraDesc.h"
#endif

#include <stream.h>

class Editor;

class Object
{
public:
    Object(void);
    Object(const Object& src);
    ~Object(void);

    Object&		operator=(const Object& src);
    
    void		Edit(void);
    void		Describe(char* desc, int len) const;

    VNUM		VNum(void) const	{ return number; }

    const char*		Name(const char* src);
    const char*		View(const char* src);
    const char*		Action(const char* src);
    const char*		Use(const char* src);
    
    const char*		Name(void) const	{ return name; }
    
private:    
    VNUM		number;

    char*		name;
    char*		view;
    char*		action;
    char*		use;
    
    Select		type;
    Flags		wear;
    Flags		extra;
    Flags		rest;
    
    dword		weight;
    dword		cost;
    dword		rent;
    
    dword		value[4];

    dword		level;
    
    enum {
	MAX_OBJ_AFFECT = 5,
	MAX_OBJ_EXTRA = 5,
	MAX_OBJ_PROC = 5
	};
    ObjectAffect	affects[MAX_OBJ_AFFECT];
    ExtraDesc		extras[MAX_OBJ_EXTRA];
    char*		procs[MAX_OBJ_PROC];
    
public:
    void		EditString(int index);
    void		EditNumber(int index);
    void		EditFlags(int index);
    void		EditSelect(int index);
    void		EditAffects(int index);
    void		EditExtras(int index);
    
    void		DrawString(Editor* win, int index, int high);
    void		DrawNumber(Editor* win, int index, int high);
    void		DrawFlags(Editor* win, int index, int high);
    void		DrawSelect(Editor* win, int index, int high);
    void		DrawLabel(Editor* win, int index, int high);
    void		DrawAffects(Editor* win, int index, int high);
    void		DrawExtras(Editor* win, int index, int high);
    
friend ostream&		operator<<(ostream&, Object&);
friend istream&		operator>>(istream&, Object&);
    
};

#endif
