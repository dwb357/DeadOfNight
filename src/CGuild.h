#ifndef __CGuild_H
#define __CGuild_H

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/02/25 06:34:09 $
*  $Revision: 1.27 $
 */

#include "sstring.h"
#include "cmdtab.h"
#include <vector>

class char_data;

class CGuild
{
private:
    int		number;
    int		level;
    int		enlist;
    int		eject;
    int		entry;
    int		maxlevel;
    sstring_t	name;
    sstring_t	master;
    sstring_t	sponsor;
    sstring_t	abbrev;

    class Member
    {
    public:
	Member(const char_data* ch);
	Member(const Member& info);
	~Member(void);

	Member&		operator=(const Member& info);
	
	sstring_t	name;
	int		level;
	time_t		logon;
    };
    typedef std::vector<Member>	MemberList;
    MemberList		members;
    
public:
    // constructor/destructor
    CGuild(DOMElement* aNode);
    ~CGuild(void);

    // guild list management
    static void		Kill(void);
    static void		AddGuild(CGuild* iGuild);
    static void		RemoveGuild(CGuild* iGuild);
    static CGuild*	FindGuild(char_data* ch);
    static CGuild*	SponsoredBy(char_data* ch);
    static CGuild*	FindGuild(const char* name);
    static CGuild*	FindGuild(int num);
    static void		InitGuilds(void);
    static bool		IsClanMaster(char_data* ch);
    static void		AddMember(char_data* ch);
    static void		RemoveMember(char_data* ch);

    // accessors
    int			Number(void)		{
        return number;
    }
    const sstring_t&	Abbrev(void) const	{
        return abbrev;
    }
    const sstring_t&	Name(void) const	{
        return name;
    }
    const sstring_t&	Master(void) const	{
        return master;
    }
    const sstring_t&	Sponsor(void) const	{
        return sponsor;
    }

    // guild membership management
    bool		IsMember(char_data* ch);
    void		Join(char_data* ch);

    // what level is this person in this clan
    int			Level(char_data* ch);

    // add and/or remove from our member list
    void		AddToList(char_data* ch);
    void		RemoveFromList(char_data* ch);

    // execute the "clan" command
    void		DoCommand(COMMAND_ARGS);
    void		DoList(char_data* ch, const char* argument);
    void		DoEnlist(char_data* ch, const char* argument);
    void		DoEject(char_data* ch, const char* argument);
    void		DoResign(char_data* ch, const char* argument);
    void		DoLevel(char_data* ch, const char* argument);

    void		SetAttributes(const char* property, const char* value);
};

#endif
