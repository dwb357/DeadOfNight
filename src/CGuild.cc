/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 21:59:41 $
*  $Revision: 1.36 $
************************************************************************* */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "comm.h"
#include "CGuild.h"
#include "CTaggedFile.h"
#include "CTaggedFactory.h"
#include <fstream>
#include "utils.h"
#include "utility.h"
#include "util_str.h"
#include "find.h"
#include "stdlib.h"
#include "act.h"

#include "util_mem.h"
#include <vector>

static vector<CGuild*, collectable>		gGuilds;
typedef vector<CGuild*, collectable>::iterator	GuildListIterator;

DEFINE_CLASS(CGuild);

void CGuild::AddGuild(CGuild* iGuild) {
    if(!iGuild->abbrev) {
        char	buf[4];
        char*	dst = buf;
        const char*	src = iGuild->Name();

        *dst++ = *src++;

        if((src = strchr(src, ' ')) == NULL) {
            strncpy(buf, iGuild->Name(), sizeof(buf));
            buf[sizeof(buf) - 1] = 0;
        } else {
            do {
                while(isspace(*src))
                    src++;
                *dst++ = *src++;
                if(dst >= (buf + sizeof(buf) - 1))
                    break;
            } while((src = strchr(src, ' ')) != NULL);
            *dst++ = 0;
        }

        iGuild->abbrev = buf;
    }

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

void CGuild::InitGuilds(void) {
    Kill();

    CTaggedFile		file("guilds", ios::in, CTaggedFactory::gFactory);
    CGuild*		obj;

    while((obj = (CGuild*) file.ReadObject()) != NULL) {
        if(obj->GetClass() != "CGuild")
            print_log("Guild File: Bad object class: %s",
                      obj->GetClass().c_str());
        else
            CGuild::AddGuild(obj);
    }
}

void CGuild::Kill(void) {
    GuildListIterator i;

    while((i = gGuilds.begin()) != gGuilds.end())
        delete *i;
}



CGuild::CGuild(CTaggedFile*)
        : MTaggedObject("CGuild", this) {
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
}

CGuild::~CGuild(void) {
    RemoveGuild(this);
}

int CGuild::IsMember(char_data* ch) {
    return ((ch->guild == number) ||
            (IS_IMMORTAL(ch) && Sponsor() == ch->name) || ch->guild < 0);
}

int CGuild::Join(char_data* ch) {
    ch->guild = number;
    return 0;
}

int CGuild::Level(char_data* ch) {
    if(ch->guild == number)
        return ch->guild_level;

    if(IS_IMMORTAL(ch) && Sponsor() == ch->name)
        return maxlevel + 1;

    return 0;
}

int CGuild::SetField(const string& iName, CTaggedFile* iFile) {
    if(iName == "number")
        number = iFile->ReadNumber();
    else if(iName == "level")
        level = iFile->ReadNumber();
    else if(iName == "enlist")
        enlist = iFile->ReadNumber();
    else if(iName == "eject")
        eject = iFile->ReadNumber();
    else if(iName == "entry")
        entry = iFile->ReadNumber();
    else if(iName == "name")
        name = iFile->ReadString().c_str();
    else if(iName == "master")
        master = iFile->ReadString().c_str();
    else if(iName == "abbrev")
        abbrev = iFile->ReadString().c_str();
    else if(iName == "sponsor")
        sponsor = iFile->ReadString().c_str();
    else if(iName == "max")
        maxlevel = iFile->ReadNumber();
    else
        return 0;
    return 1;
}

void CGuild::WriteFields(CTaggedFile& oFile) {
    oFile << "number " << number << endl;
    oFile << "master \"" << master << "\"" << endl;
    oFile << "sponsor \"" << sponsor << "\"" << endl;
    oFile << "abbrev \"" << abbrev << "\"" << endl;
    oFile << "level " << level << endl;
    oFile << "enlist " << enlist << endl;
    oFile << "eject " << eject << endl;
    oFile << "name \"" << name << "\"" << endl;
    oFile << "max " << maxlevel << endl;
}

int CGuild::DoCommand(char_data* ch, const char* argument, int cmd) {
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
    else
        send_to_char("Invalid subcommand\n\r", ch);

    return 0;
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

void do_clan(COMMAND_ARGS) {
    CGuild*	guild = IS_IMMORTAL(ch) ? CGuild::SponsoredBy(ch)
                    : CGuild::FindGuild(ch);

    if(!guild) {
        send_to_char("You'll have to join one first.\n\r", ch);
        return;
    }

    guild->DoCommand(ch, argument, cmd);
}

void do_clans(COMMAND_ARGS) {
    for(GuildListIterator it = gGuilds.begin() ; it != gGuilds.end() ; it++) {
        print_ch(ch, "%4d %-4s %-20.20s %-20.20s %s\n\r",
                 (*it)->Number(),
                 (*it)->Abbrev().c_str(),
                 (*it)->Name().c_str(),
                 (*it)->Master().c_str(),
                 (*it)->Sponsor().c_str());
    }
}
