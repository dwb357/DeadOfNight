/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.32 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cstdlib>
#include <cctype>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utils.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "util_mem.h"
#include "siteban.h"
#include "interp.h"
#include "act.h"

#include <list>
#include <fstream>
#ifdef HAVE_strstream
#include <strstream>
#else
#include <sstream>
#endif

class SiteBan {
public:
    SiteBan(bool allow, const char* site, const char* name, int trust, const char* comment) {
        mAllow = allow;
        mSite = site ? str_dup(site) : 0;
        mName = (name && *name) ? str_dup(name) : 0;
        mTrust = trust;
        mComment = comment ? str_dup(comment) : 0;

        lcase(mSite);
        lcase(mName);
    }
    SiteBan(void) {
        mAllow = false;
        mSite = NULL;
        mName = NULL;
        mTrust = 0;
        mComment = 0;

        lcase(mSite);
        lcase(mName);
    }
    SiteBan(const SiteBan& src) {
        mAllow = src.mAllow;
        mSite = src.mSite ? str_dup(src.mSite) : 0;
        mName = src.mName ? str_dup(src.mName) : 0;
        mTrust = src.mTrust;
        mComment = src.mComment ? str_dup(src.mComment) : 0;

        lcase(mSite);
        lcase(mName);
    }
    ~SiteBan(void) {
        if(mSite)
            FREE(mSite);
        if(mName)
            FREE(mName);
        if(mComment)
            FREE(mComment);
    }

    static void read(const char* file = BAN_FILE);
    static void write(const char* file = BAN_FILE);
    static void writeall(ostream& str, const char* term = "\n");
    static void kill(void);
    static bool	allow(CheckBans check,
                      const char* site,
                      const char_data* ch);

    static void add(SiteBan* ban);
    static void remove(const char* site);

    bool allow(void) const {
        return mAllow;
    }

private:
    bool	read(istream& str);
    bool	write(ostream& str) const;

    bool	applies(const char* site,
                 const char* name,
                 int trust) const;

    bool	mAllow;		// is this an "allow" as opposed to "deny"
    char*	mSite;		// site pattern this refers to
    int		mTrust;		// trust required for match (-1 for new)
    char*	mName;		// char name to apply
    char*	mComment;	// miscellaneous information

    typedef list<SiteBan*, collectable>	ban_list;
    typedef ban_list::iterator		iterator;
    typedef ban_list::const_iterator	const_iterator;

    static ban_list	gAllows;
    static ban_list	gDenies;
};

SiteBan::ban_list	SiteBan::gAllows;
SiteBan::ban_list	SiteBan::gDenies;



//
// static functions, these are the ones that really do the
//	majority of the work involved...
//
void SiteBan::read(const char* name) {
    ifstream	str(name);

    if(!str.is_open())
        return;

    while(!str.rdstate()) {
        SiteBan		ban;

        if(ban.read(str)) {
            if(ban.allow())
                gAllows.push_back(new SiteBan(ban));
            else
                gDenies.push_back(new SiteBan(ban));
        }
    }
}

void SiteBan::write(const char* name) {
    ofstream		str(name);

    if(!str.is_open())
        return;

    writeall(str);
}

void SiteBan::writeall(ostream& str, const char* term) {
    const_iterator	it;

    for(it = gAllows.begin() ; it != gAllows.end() ; ++it) {
        (**it).write(str);
        str << term;
    }

    for(it = gDenies.begin() ; it != gDenies.end() ; ++it) {
        (**it).write(str);
        str << term;
    }
}

void SiteBan::kill(void) {
    while(!gAllows.empty()) {
        delete gAllows.back();
        gAllows.pop_back();
    }

    while(!gDenies.empty()) {
        delete gDenies.back();
        gDenies.pop_back();
    }
}

bool SiteBan::allow(CheckBans check,
                    const char* site,
                    const char_data* ch) {
    const_iterator	it;
    const char*		name;
    int			trust;

    if(check == checkConnect) {
        for(it = gAllows.begin() ; it != gAllows.end() ; ++it)
            if(wildcmp((**it).mSite, lower(site))) {
                print_log("connection(%s) allowed by %s",
                          site, (**it).mSite);
                return true;
            }

        for(it = gDenies.begin() ; it != gDenies.end() ; ++it) {
            if(wildcmp((**it).mSite, lower(site)) &&
                    (**it).mName == NULL &&
                    (**it).mTrust == -1) {
                print_log("connection(%s) denied by %s",
                          site, (**it).mSite);
                return false;
            }
        }

        return true;
    } else if(check == checkCreate) {
        trust = -1;
        name = NULL;
    } else {
        name = GET_IDENT(ch);
        trust = GET_TRUST(ch);
    }

    // first see if there's a rule to explicitly allow this
    for(it = gAllows.begin() ; it != gAllows.end() ; ++it)
        if((**it).applies(site, name, trust)) {
            print_log("%s(%s) allowed by %s",
                      check == checkCreate ? "create" : "login",
                      site, (**it).mSite);
            return true;
        }

    // now check to see if there's a rule to deny
    for(it = gDenies.begin() ; it != gDenies.end() ; ++it)
        if((**it).applies(site, name, trust)) {
            print_log("%s(%s) denied by %s",
                      check == checkCreate ? "create" : "login",
                      site, (**it).mSite);
            return false;
        }

    // if they're not mentioned anywhere it's kewl with us
    return true;
}

void SiteBan::add(SiteBan* ban) {
    if(ban->allow())
        gAllows.push_back(ban);
    else
        gDenies.push_back(ban);
}

void SiteBan::remove(const char* site) {
    iterator it;

    // this is rather clumsy because erase can move the list...
    for(it = gAllows.begin() ; it != gAllows.end() ; )
        if(!strcmp((**it).mSite, site)) {
            delete *it;
            gAllows.erase(it);
            it = gAllows.begin();
        } else
            it++;

    // this is rather clumsy because erase can move the list...
    for(it = gDenies.begin() ; it != gDenies.end() ; )
        if(!strcmp((**it).mSite, site)) {
            delete *it;
            gDenies.erase(it);
            it = gDenies.begin();
        } else
            it++;
}




//
// member functions
//
bool SiteBan::read(istream& str) {
    char	buf[MAX_STRING_LENGTH];
    bool	done = false;

    str >> buf;

    if(str.rdstate())
        return false;

    if(!strcmp(buf, "deny"))
        mAllow = false;
    else if(!strcmp(buf, "allow"))
        mAllow = true;
    else {
        print_log("SiteBan::read illegal key: %s", buf);
        goto gobble;
    }

    if(0 != mSite)
        FREE(mSite);
    str >> buf;
    mSite = str_dup(buf);

    str >> mTrust;

    str >> buf;
    if(0 != mName)
        FREE(mName);
    if(*buf != '*')
        mName = str_dup(buf);

    str.getline(buf, sizeof(buf));
    if(0 != mComment)
        FREE(mComment);
    if(*buf != 0)
        mComment = str_dup(buf);

    lcase(mSite);
    lcase(mName);

    return true;

gobble:
    str.getline(buf, sizeof(buf));

    return done;
}

bool SiteBan::write(ostream& str) const {
    str << (mAllow ? "allow " : "deny ") << mSite << ' ' << mTrust;
    str << ' ' << (mName ? mName : "*");
    if(mComment)
        str << ' ' << mComment;

    return true;
}

bool SiteBan::applies(const char* site, const char* name, int trust) const {
    if(!wildcmp(mSite, lower(site)))
        return false;

    if(mName && name && !strcasecmp(name, mName))
        return true;

    return trust >= mTrust;
}



//
// external interface functions, the outside world calls these
//	go get things done
//
void boot_bans(void) {
    SiteBan::read(BAN_FILE);
}

void kill_bans(void) {
    // this is really redundant since the destructor will do it
    //	but this makes the memory leak detection happy.
    SiteBan::kill();
}

void do_siteban(COMMAND_ARGS) {
    char	com[MAX_STRING_LENGTH];
    char	site[MAX_STRING_LENGTH];

    argument = one_argument(argument, com);
    argument = one_argument(argument, site);

    if(is_abbrev(com, "list") || com[0] == 0) {
#ifdef HAVE_strstream
	ostrstream	s;
	SiteBan::writeall(s, "\n\r");

	if(0 < s.pcount())
	{
	    char*	str = s.str() + s.pcount();
	    *str = 0;
	    send_to_char(s.str(), ch);
	}
	else
	    send_to_char("No Bans\n\r", ch);
#else
        ostringstream	s;

        SiteBan::writeall(s, "\n\r");

	string		str = s.str();

        if(str.size())
	    send_to_char(str.c_str(), ch);
        else
            send_to_char("No Bans\n\r", ch);
#endif
    } else if(GET_TRUST(ch) < 5) {
        send_to_char("Not yet shorty.\n\r", ch);
    } else if(is_abbrev(com, "new")) {
        char	comment[100];

        comment[sizeof(comment)] = 0;
        strncpy(comment, GET_REAL_NAME(ch), sizeof(comment));

        if(0 != *argument) {
            char buf[256];

            strncat(comment, ": ", sizeof(comment));
            argument = get_quoted(argument, buf);
            strncat(comment, buf, sizeof(comment));
        }

        SiteBan::add(new SiteBan(true, site, NULL, 0, comment));
        SiteBan::add(new SiteBan(false, site, NULL, -1, comment));
        SiteBan::write();
    } else if(is_abbrev(com, "remove")) {
        SiteBan::remove(site);
        SiteBan::write();
    } else {
        char	name[MAX_STRING_LENGTH];
        bool	allow;
        int	trust;
        char	comment[100];

        comment[sizeof(comment)] = 0;
        strncpy(comment, GET_REAL_NAME(ch), sizeof(comment));

        name[0] = 0;
        trust = -1;

        if(is_abbrev(com, "allow"))
            allow = true;
        else if(is_abbrev(com, "deny"))
            allow = false;
        else {
            send_to_char(
                "Usage: siteban list\n\r"
                "       siteban remove <site>\n\r"
                "       siteban new <site>\n\r"
                "       siteban deny <site> [<trust>|<cname>]\n\r"
                "       siteban allow <site> [<trust>|<cname>]\n\r",
                ch);
            return;
        }

        do {
            while(isspace(*argument))
                argument++;

            if(isdigit(*argument)) {
                argument = one_argument(argument, com);
                trust = strtol(com, NULL, 0);
            } else if(*argument == '"') {
                argument = get_quoted(argument, com);
                strncat(comment, ": ", sizeof(comment));
                strncat(comment, com, sizeof(comment));
            } else if(isalpha(*argument)) {
                argument = one_argument( argument, com );
                strncpy(name, com, sizeof(name));
            } else
                break;
        } while(1);

        SiteBan::add(new SiteBan(allow, site, name, trust, comment));
        SiteBan::write();
    }
}

bool BanCheck(descriptor_data* desc, CheckBans check) {
    const char* site = index(desc->hostname, '@');

    if(!site)
        site = desc->hostname;
    else
        site++;			// skip the '@'
    char_data* tmp_char = FindChar(desc->character);
    return !SiteBan::allow(check, site, tmp_char);
}

void add_ban(bool allow, const char* site, const char* name, int trust, const char* comment) {
    // skip over the name portion if specified
    const char* ptr = strchr(site, '@');
    if(0 != ptr)
        site = ptr + 1;

    SiteBan::add(new SiteBan(allow, site, name, trust, comment));
    SiteBan::write();
}

