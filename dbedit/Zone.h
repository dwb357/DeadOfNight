#ifndef ZONE_H
#define ZONE_H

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

class ZoneCmd
{
public:
    ZoneCmd(void);
    ZoneCmd(const ZoneCmd& src);
    ~ZoneCmd(void);
    
    ZoneCmd& 		operator=(const ZoneCmd& src);
    
    void		Edit(void);
    void		Describe(char* desc, int len) const;
    VNUM		VNum(void) const;
    const char*		Name(void) const;
    
private:
    Zone*		zone;
    char		cmd;
    int			if_flag;
    int			argc;
    int			arg1;
    int			arg2;
    int			arg3;
    char*		comment;
};

class Zone
{
public:
    Zone(void);
    Zone(const Zone& src);
    ~Zone(void);
    
    Zone& operator=(const Zone& src);
    
    void		Edit(void);
    void		Describe(char* desc, int len) const;
    VNUM		VNum(void) const	{ return vnum; }
    const char*		Name(void) const	{ return name; }

    void		Name(const char* n);
    
private:
    VNUM		vnum;
    char*		name;
    VNUM		limit;
    int			time;
    Select		state;
};

#endif
