#ifndef __CGuild_H
#define __CGuild_H

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/14 05:01:19 $
*  $Revision: 1.20.6.1 $
 */

#include "MTaggedObject.h"
#include "sstring.h"

class char_data;
class CTaggedFile;

class CGuild : public MTaggedObject {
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

public:
    // constructor/destructor
    CGuild(CTaggedFile* iFile);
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
    int			IsMember(char_data* ch);
    int			Join(char_data* ch);

    // what level is this person in this clan
    int			Level(char_data* ch);

    // execute the "clan" command
    int			DoCommand(char_data* ch, const char* argument, int cmd);
    void		DoEnlist(char_data* ch, const char* argument);
    void		DoEject(char_data* ch, const char* argument);
    void		DoResign(char_data* ch, const char* argument);
    void		DoLevel(char_data* ch, const char* argument);

    // MTaggedObject methods
    int			SetField(const string& iName, CTaggedFile* iFile);
    void		WriteFields(CTaggedFile& oFile);
};

#endif
