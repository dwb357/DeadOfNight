/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "comm.h"
#include "CGuild.h"
#include <fstream>
#include "utils.h"
#include "utility.h"
#include "util_str.h"
#include "find.h"
#include "stdlib.h"
#include "act.h"
#include "sblock.h"

#include "util_mem.h"
#include <vector>

#include <xercesc/dom/DOM.hpp>
#include "XMLFile.h"
#include "XMLTranscode.h"
#include "XMLUtils.h"

static vector<CGuild*, collectable>		gGuilds;
typedef vector<CGuild*, collectable>::iterator	GuildListIterator;

static sstring_t				gClanMaster;

void CGuild::AddGuild(CGuild* iGuild) {
    if(!iGuild->abbrev)
    {
	if(string::npos == iGuild->Name().find(' '))
	{
	    iGuild->abbrev = iGuild->name;
	    if(iGuild->abbrev.size() > 3)
		iGuild->abbrev.replace(3, string::npos, "");
        }
	else
	{
	    const char*	src = iGuild->Name();

            do
	    {
                while(isspace(*src))
                    src++;
		if(*src)
		    iGuild->abbrev += *src;
            } while((src = strchr(src, ' ')) != NULL);

	    if(iGuild->abbrev.size() > 3)
		iGuild->abbrev.replace(3, string::npos, "");
        }
    }
    else if(iGuild->abbrev.size() > 4)
	iGuild->abbrev.replace(4, string::npos, "");

    gGuilds.push_back(iGuild);
}

void CGuild::RemoveGuild(CGuild* iGuild) {
    GuildListIterator	it = find(gGuilds.begin(), gGuilds.end(), iGuild);

    if(it != gGuilds.end())
        gGuilds.erase(it);
}

CGuild* CGuild::FindGuild(char_data* ch) {
    return FindGuild(ch->guild);
}

CGuild* CGuild::FindGuild(const char* name) {
    if(isdigit(*name))
        return FindGuild(atoi(name));

    for(GuildListIterator it = gGuilds.begin() ; it != gGuilds.end() ; it++)
        if(is_abbrev(name, (*it)->name))
            return *it;

    return NULL;
}

CGuild* CGuild::FindGuild(int num) {
    //Special negative Guild numbers
    if (num<0)
        num=-num;

    for(GuildListIterator it = gGuilds.begin() ; it != gGuilds.end() ; it++)
        if((*it)->number == num)
            return *it;

    return NULL;
}

CGuild* CGuild::SponsoredBy(char_data* ch) {
    if(!IS_IMMORTAL(ch))
        return NULL;

    for(GuildListIterator it = gGuilds.begin() ; it != gGuilds.end() ; it++)
        if((*it)->sponsor == ch->name)
            return *it;

    return NULL;
}

extern "C" void GC_print_static_roots();

#define GUILD_XML_FILE	"guilds.xml"

void CGuild::InitGuilds(void)
{
    Kill();

    XMLFile		parser;

    DOMDocument*	doc = parser.parse(GUILD_XML_FILE, "guildlist");
    if(NULL == doc)
    {
	print_log("%s", parser.GetError().c_str());
	return;
    }

    // get the root element (guildlist)
    DOMElement*		list = doc->getDocumentElement();

    // process root element attributes
    DOMNamedNodeMap*	attribs = list->getAttributes();
    for(unsigned int i = 0 ; i < attribs->getLength() ; ++i)
    {
	DOMNode*	attr = attribs->item(i);
	XMLTranscode	name(attr->getNodeName());

	if(0 == XMLString::compareString(name, "clanmaster"))
	{
	    XMLTranscode	value(attr->getNodeValue());
	    gClanMaster = value.c_str();
	}
	else
	{
	    print_log("%s: guildlist: illegal attribute: %s",
		      GUILD_XML_FILE,
		      name.c_str());
	}
    }

    // process each <guild> tag
    XMLTranscode	tag("guild");
    DOMNodeList*	guilds = list->getElementsByTagName(tag.xml_str());
    for(unsigned int i = 0 ; i < guilds->getLength() ; ++i)
    {
	DOMElement*	element = dynamic_cast<DOMElement*>(guilds->item(i));
	CGuild*		guild = new CGuild(element);

	CGuild::AddGuild(guild);
    }
}

bool CGuild::IsClanMaster(char_data* ch)
{
    return IS_IMMORTAL(ch) && ch->name == gClanMaster;
}

void CGuild::AddMember(char_data* ch)
{
    CGuild*	guild = FindGuild(ch);

    if(NULL != guild)
	guild->AddToList(ch);
}

void CGuild::RemoveMember(char_data* ch)
{
    CGuild*	guild = FindGuild(ch);

    if(NULL != guild)
	guild->RemoveFromList(ch);
}

void CGuild::Kill(void)
{
    GuildListIterator i;

    while((i = gGuilds.begin()) != gGuilds.end())
        delete *i;
}


CGuild::CGuild(DOMElement* node)
{
    number = 0;
    name = "unnamed guild";
    abbrev = "";
    master = "";
    sponsor = "";
    level = 5;
    enlist = 5;
    eject = 5;
    maxlevel = 7;
    entry = 15;

    setFromAttribute(number, node, "number");
    setFromAttribute(level, node, "level");
    setFromAttribute(enlist, node, "enlist");
    setFromAttribute(eject, node, "eject");
    setFromAttribute(entry, node, "entry");
    setFromAttribute(maxlevel, node, "max");
    setFromAttribute(name, node, "name");
    setFromAttribute(master, node, "master");
    setFromAttribute(abbrev, node, "abbrev");
    setFromAttribute(sponsor, node, "sponsor");
}

CGuild::~CGuild(void) {
    RemoveGuild(this);
}

bool CGuild::IsMember(char_data* ch) {
    return ((ch->guild == number) ||
            (IS_IMMORTAL(ch) && Sponsor() == ch->name) || ch->guild < 0);
}

void CGuild::Join(char_data* ch) {
    ch->guild = number;
}

int CGuild::Level(char_data* ch) {
    if(ch->guild == number)
        return ch->guild_level;

    if(IS_IMMORTAL(ch) && Sponsor() == ch->name)
        return maxlevel + 1;

    return 0;
}

void CGuild::AddToList(char_data* ch)
{
    assert(abs(ch->guild) == number);

    RemoveFromList(ch);

    if(IS_IMMORTAL(ch))
	return;

    MemberList::iterator it;

    for(it = members.begin() ; it != members.end() ; ++it)
	if(ch->guild_level >= (*it).level)
	    break;

    members.insert(it, Member(ch));
}

void CGuild::RemoveFromList(char_data* ch)
{
    assert(abs(ch->guild) == number);

    MemberList::iterator it;

    for(it = members.begin() ; it != members.end() ; ++it)
	if((*it).name == ch->name)
	{
	    members.erase(it);
	    break;
	}
}

void CGuild::DoList(char_data* ch, const char* argument)
{
    if( ( ch->guild_level < maxlevel ) && !IS_IMMORTAL(ch) ) {
	send_to_char("Only immortals and guild leaders get to see this information.\n\r", ch);
	return;
    }

    string_block	clanMemberList;
    MemberList::const_iterator it;

    clanMemberList.center("*** Guild Members ***\n\r",43);
    clanMemberList.printf("Last Login   Guild Level   Name\n\r");
    for(it = members.begin() ; it != members.end() ; ++it) 
    {
        int days_off=(time(0) - (*it).logon) / (60*60*24);
 
        clanMemberList.printf("[%3d days]     %3d     %s\n\r",
             days_off, (*it).level, (*it).name.c_str());
    }
    clanMemberList.center("*** *** *** *** *** ***",41);
    clanMemberList.page_string(ch);
}

void CGuild::DoCommand(COMMAND_ARGS) {
    char		buf[MAX_STRING_LENGTH];

    argument = one_argument(argument, buf);

    if(is_abbrev(buf, "enlist"))
        DoEnlist(ch, argument);
    else if(is_abbrev(buf, "eject"))
        DoEject(ch, argument);
    else if(is_abbrev(buf, "resign"))
        DoResign(ch, argument);
    else if(is_abbrev(buf, "level"))
        DoLevel(ch, argument);
    else if(is_abbrev(buf, "list"))
	DoList(ch,argument);
    else
        send_to_char("Invalid subcommand\n\r", ch);
}

void CGuild::DoEnlist(char_data* ch, const char* argument) {
    char_data*	vict = get_char_room(argument, ch->in_room);

    if(Level(ch) < enlist)
        send_to_char("You can't do that\n\r", ch);
    else if(!vict)
        send_to_char("You can't find them\n\r", ch);
    else if(vict->guild)
        send_to_char("They're already in one\n\r", ch);
    else if(GET_MAX_LEVEL(vict) < entry)
        send_to_char("They're aren't experienced enough\n\r", ch);
    else if(IS_NPC(vict))
        send_to_char("You don't want a monster in your guild.\n\r", ch);
    else {
        print_log("%s enlists %s in %s",
                  GET_REAL_NAME(ch).c_str(),
                  GET_REAL_NAME(vict).c_str(),
                  Name().c_str());
        print_ch(ch, "You enlist %s\n\r", GET_NAME(vict).c_str());
        print_ch(vict, "%s enlists you in %s\n\r",
                 GET_NAME(ch).c_str(), Name().c_str());

        vict->guild = Number();
        vict->guild_level = 1;
    }
}

void CGuild::DoEject(char_data* ch, const char* argument) {
    char_data*	vict = get_char_room(argument, ch->in_room);

    if(Level(ch) < eject)
        send_to_char("You can't do that\n\r", ch);
    else if(!vict)
        send_to_char("You can't find them\n\r", ch);
    else if(!IsMember(vict))
        send_to_char("They're not in it\n\r", ch);
    else if(Level(ch) <= Level(vict))
        send_to_char("They're more important than you are.\n\r", ch);
    else {
        print_log("%s ejects %s from %s",
                  GET_REAL_NAME(ch).c_str(),
                  GET_REAL_NAME(vict).c_str(),
                  Name().c_str());
        print_ch(ch, "You ejects %s\n\r", GET_NAME(vict).c_str());
        print_ch(vict, "%s ejects you from %s\n\r",
                 GET_NAME(ch).c_str(), Name().c_str());

        vict->guild = 0;
        vict->guild_level = 0;
    }
}

void CGuild::DoLevel(char_data* ch, const char* argument) {
    char	buf[256];
    char_data*	vict;
    int		lev;

    argument = one_argument(argument, buf);
    while(isspace(*argument))
        argument++;

    if(!buf[0])
        print_ch(ch, "Your guild level is %d\n\r", ch->guild_level);
    else if(Level(ch) < level)
        send_to_char("You can't do that\n\r", ch);
    else if(level > maxlevel)
        send_to_char("Illegal Level\n\r", ch);
    else if(!(vict = get_char_room(buf, ch->in_room)))
        send_to_char("You can't find them\n\r", ch);
    else if(!IsMember(vict))
        send_to_char("They're not in it\n\r", ch);
    else if(!*argument)
        print_ch(ch, "%s is level %d\n\r", GET_NAME(vict).c_str(), vict->guild_level);
    else if((lev = atoi(argument)) < 1 || lev > maxlevel)
        send_to_char("Illegal level\n\r", ch);
    else if(Level(vict) >= Level(ch))
        send_to_char("They're more important than you are!\n\r", ch);
    else if(lev >= Level(ch))
        send_to_char("Stick to your limits buddy!\n\r", ch);
    else {
        print_log("%s levels %s to %d",
                  GET_REAL_NAME(ch).c_str(),
                  GET_REAL_NAME(vict).c_str(),
                  lev);
        print_ch(ch, "You level %s to %d\n\r", GET_NAME(vict).c_str(), lev);
        print_ch(vict, "%s sets your level to %d\n\r",
                 GET_NAME(ch).c_str(), lev);

        vict->guild_level = lev;
    }
}

void CGuild::DoResign(char_data* ch, const char* argument) {
    print_log("%s has resigned from %s",
	      GET_REAL_NAME(ch).c_str(), Name().c_str());

    print_ch(ch, "You resign from %s\n\r", Name().c_str());

    ch->guild = 0;
    ch->guild_level = 0;
}

CGuild::Member::Member(const char_data* ch)
    : name(ch->name)
{
    level = ch->guild_level;
    logon = ch->logon;
}

CGuild::Member::Member(const Member& info)
    : name(info.name)
{
    level = info.level;
    logon = info.logon;
}

CGuild::Member::~Member(void)
{
}

CGuild::Member& CGuild::Member::operator=(const CGuild::Member& info)
{
    name = info.name;
    level = info.level;
    logon = info.logon;

    return *this;
}

void do_clan(COMMAND_ARGS) 
{
    CGuild*	guild = CGuild::FindGuild(ch);

    if(NULL != guild && IS_IMMORTAL(ch) && !IS_GOD(ch))
	guild = CGuild::SponsoredBy(ch);

    if(!guild) 
    {
        send_to_char("You'll have to join one first.\n\r", ch);
        return;
    }

    guild->DoCommand(ch, argument, cmd);
}

void do_clans(COMMAND_ARGS) {
    print_ch(ch, "Clan Master: %s\n", gClanMaster.c_str());
    for(GuildListIterator it = gGuilds.begin() ; it != gGuilds.end() ; it++) {
        print_ch(ch, "%4d %-4s %-20.20s %-20.20s %s\n\r",
                 (*it)->Number(),
                 (*it)->Abbrev().c_str(),
                 (*it)->Name().c_str(),
                 (*it)->Master().c_str(),
                 (*it)->Sponsor().c_str());
    }
}

