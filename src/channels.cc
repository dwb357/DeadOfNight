/*
 * Copyright 1995-2001 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/11/09 06:55:40 $
*  $Revision: 1.60 $
*/

#include "system.h"

#include <cstdio>
#include <cstdlib>
#include <cctype>

#include "structs.h"
#include "config.h"
#include "channels.h"
#include "db.h"
#include "util_str.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "multiclass.h"
#include "utils.h"
#include "CGuild.h"
#include "act.h"
#include "find.h"
#include "util_mem.h"
#include "sblock.h"

#include <functional>
#include <map>

//
// generic base channel, really handles almost everything except for
//	complex filtering
//
class Channel {
public:
    // constructor/destructor
    Channel(const char* iName, int iKey, int iMana,
            const char* iMesgFormat, bool iNoisy, int iFlag, bool iNoTag=false);
    virtual ~Channel(void);

    int			Key(void) const		{
        return mKey;
    };
    const char*		Name(void) const	{
        return mName;
    };
    int			Flag(void) const	{
        return mFlag;
    };

public:
    // generic channel interface, handles parsing of channel arguments
    virtual void	Use(char_data* sender, const char* args, int key);

    // should receiver get a message on this channel from sender
    // special case sender == NULL asks should receiver get messages
    // any messages on this channel
    virtual bool	Filter(char_data* sender,
                        char_data* receiver,
                        const char* mesg) const;

    // is receiver blocking this channel?
    virtual bool	Blocking(char_data* ch) const {
        return IS_SET(ch->channels, mFlag);
    }

protected:
    // toggle channel status
    virtual void	Toggle(char_data* sender);

    // send a message to everybody on the channel
    virtual void	TellAll(char_data* sender, const char* mesg);
    virtual void	EmoteAll(char_data* sender, const char* mesg);
    virtual void	ActionAll(char_data* sender, const char* mesg);

    // toggle list everybody on the channel
    virtual void	Who(char_data* sender);

    // send a "tell/shout" style message to receiver on this channel
    virtual void	Tell(char_data* sen, char_data* rec, const char* mesg);
    virtual void	Emote(char_data* c, char_data* v, char* tokens[], game_data* otokens[], char type[]);
    virtual void	Action(char_data* s, char_data* v,
                        social_messg* action, char_data* target);
   
    // Choose an action/emote target viable for the channel.
    virtual char_data*	ActionTarget(char_data* s, char* mesg);
    virtual obj_data*	ActionTargetObj(char_data* s, char* mesg);

protected:
    sstring_t		mName;
    int			mKey;
    int			mMana;
    sstring_t		mMesgFormat;
    int			mNoisy;
    int			mFlag;
    bool		mNoTag;
};


//
// the list of accessible channels, indexed by cmdNo
//
class ChannelList : public map<int, Channel*, less<int>, collectable > {
public:
    ChannelList(void);
    ~ChannelList(void);

    // execute <channel> command
    void		DoChannel(char_data* ch, const char* arg, int cmd);

    // execute the channels command
    void		DoChannels(char_data* ch, const char* arg, int cmd);

    // insert and remove channels from our list
    void		AddChannel(Channel* channel);
    void		RemoveChannel(Channel* channel);

private:
    // locate a channel in our list
    Channel*		FindChannel(int Key);
};


//
// the list itself
//
static ChannelList	gChannelList;


//
// initialize a channel and make sure it's in the channel list
//
Channel::Channel(const char* iName, int iKey, int iMana,
                 const char* iMesgFormat, bool iNoisy, int iFlag, bool iNoTag) {
    mName = iName;
    mKey = iKey;
    mMana = iMana;
    mMesgFormat = iMesgFormat;
    mNoisy = iNoisy;
    mFlag = iFlag;
    mNoTag = iNoTag;

    gChannelList.AddChannel(this);
}

//
// destroy the channel and remove it from the channel list
//
Channel::~Channel(void) {
    gChannelList.RemoveChannel(this);
}

//
// Use a channel, basic commands are currently:
//	<channel>		- toggles enabled state
//	<channel> who		- lists who's listening
//	<channel> <mesg>	- sends the message to everybody
//	<channel> , <mesg>	- sends the message as an emote
//	<channel> @<social>	- sends the social on the channel
//
void Channel::Use(char_data *ch, const char *argument, int cmd) {
    room_data* rp;

    while(isspace(*argument))
        argument++;

    if (!*argument)
        Toggle(ch);
    else if(!strcmp(argument, "who"))
        Who(ch);
    else {
        if(IS_SET(ch->flags, PLR_NOSHOUT)) {
            send_to_char("You've been noshouted, remember?\n\r", ch);
        } else if(!IS_IMMORTAL(ch) &&
                  (!(rp = real_roomp(ch->in_room)) ||
                   IS_SET(rp->room_flags, SILENCE) ||
                   IS_AFFECTED(ch, AFF_SILENCE))) {
            send_to_char("You can't make a sound.\n\r", ch);
        } else if(!IS_GOD(ch) && (GET_MANA(ch) < mMana)) {
            send_to_char("You just aren't up to it now!\n\r", ch);
        } else {
            use_mana(ch, mMana);

            if(IS_SET(ch->channels, mFlag))
                Toggle(ch);
               
            if (*argument == '\\')
                TellAll(ch, argument + 1);
            else if(*argument == ':')
                EmoteAll(ch, argument + 1);
            else if(*argument == '@')
                ActionAll(ch, argument + 1);
            else
                TellAll(ch, argument);
        }
    }
}

//
// Toggle the enabled state of the channel
//
void Channel::Toggle(char_data* ch) {
    if(IS_SET(ch->channels, mFlag)) {
        REMOVE_BIT(ch->channels, mFlag);
        print_ch(ch, "You will now hear the %s channel.\n\r", (const char*) mName);
    } else {
        SET_BIT(ch->channels, mFlag);
        print_ch(ch, "You will not hear the %s channel anymore.\n\r", (const char*) mName);
    }
}

//
// List who's currently listening in on the channel
//
void Channel::Who(char_data* ch) {
    descriptor_data* i;
    char_data* vict;
    int	god_flag = IS_GOD(ch);

    EACH_DESCRIPTOR(i) {
        vict = FindChar(i->character);
        if (vict && i->connected == CON_PLAYING &&
                !Blocking(vict) &&
                Filter(ch, vict, "") &&
                CAN_SEE(ch, vict)) {
            if(IS_NPC(vict)) {
                if(god_flag)
                    print_ch(ch, "%s (%s)\n\r",
                             GET_NAME(vict).c_str(),
			     GET_REAL_NAME(vict).c_str());
                else
                    print_ch(ch, "%s\n\r", GET_NAME(vict).c_str());
            } else
                print_ch(ch, "%s %s\n\r", GET_NAME(vict).c_str(),
			 GET_TITLE(vict).c_str());
        }
    } END;
}

//
// send a message to everybody listening in on the channel
//
void Channel::TellAll(char_data* ch, const char* mesg) {
    descriptor_data* i;
    char_data* vict = 0;

    EACH_DESCRIPTOR(i) {
        if (i->connected == CON_PLAYING &&
                (vict = FindChar(i->character)) &&
                !Blocking(vict) &&
                Filter(ch, vict, mesg)) {
            Tell(ch, vict, mesg);
        }
    } END;
}

//
// send a message to everybody listening in on the channel
//
void Channel::EmoteAll(char_data* ch, const char* mesg) {
    char_data* vict = 0;
    char str[MAX_INPUT_LENGTH * 2];
    char type[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH];
    char *tokens[MAX_INPUT_LENGTH], *s;
    const char *p;
    game_data *otokens[MAX_INPUT_LENGTH];
    int i;

    tokens[0] = str;

    while(isspace(*mesg))
        mesg++;

    for (i = 0, p = (const char*) mesg, s = str; *p;) {
        switch (*p) {
        case '~':
        case '@':
        case '^':
        case '&':
        case '*':
            /* get char_data, move to next token */
            type[i] = *p;
            *s = '\0';
            p = any_one_name(++p, name);
            otokens[i] = ActionTarget(ch, name);
            tokens[++i] = ++s;
            break;

        case '`':
            /* get obj_data, move to next token */
            type[i] = *p;
            *s = '\0';
            p = any_one_name(++p, name);
            otokens[i] = ActionTargetObj(ch, name);
            tokens[++i] = ++s;
            break;

        case '\\':
            p++;
            *s++ = *p++;
            break;
        default:
            *s++ = *p++;
        }
    }

    *s = '\0';
    tokens[++i] = NULL;

    descriptor_data* id;

    EACH_DESCRIPTOR(id) {
        if (id->connected == CON_PLAYING &&
                (vict = FindChar(id->character)) &&
                !Blocking(vict) &&
                Filter(ch, vict, mesg)) {
            Emote(ch, vict, tokens, otokens, type);
        }
    } END;
}

//
// send a message to everybody listening in on the channel
//
void Channel::ActionAll(char_data* ch, const char* mesg) {
    descriptor_data* i;
    char_data* vict = 0;
    char buf[MAX_INPUT_LENGTH];
    social_messg* action = NULL;
    char_data* targ = NULL;

    // get the social and find it in the table
    mesg = one_argument(mesg, buf);
    if((action = find_action(buf)) == NULL) {
        send_to_char("No such action.\n\r", ch);
        return;
    }

    if(action->char_found) {
        only_argument(mesg, buf);
        if((targ = ActionTarget(ch, buf)) == NULL && !action->others_no_arg) {
            print_ch(ch, "%s\n\r", (const char*) action->not_found);
            return;
        }
    } else
        buf[0] = '\0';

    EACH_DESCRIPTOR(i) {
        if (i->connected == CON_PLAYING &&
                (vict = FindChar(i->character)) &&
                !Blocking(vict) &&
                Filter(ch, vict, mesg)) {
            Action(ch, vict, action, targ);
        }
    } END;
}

// chose a valid target for actions/emotes
char_data* Channel::ActionTarget(char_data* ch, char* buf) {
    return get_player_vis(ch, buf);
}

// chose a valid object target for emotes
obj_data* Channel::ActionTargetObj(char_data* ch, char* name) {
    int tmp;
    obj_data* obj = ((obj = get_obj_in_list_vis(ch, name,
                                            real_roomp(ch->in_room)->contents)) ? obj :
                 (obj = get_object_in_equip_vis(ch, name,
                                                ch->equipment, &tmp)) ? obj :
                 (obj = get_obj_in_list_vis(ch, name, ch->carrying)));
    return obj;
}

//
// filter out inappropriate messages, by default messages will
// go to everybody unless the channels is "noisy".  Noisy channels
// obey the silence bit on sender AND receivers rooms.
//
bool Channel::Filter(char_data* ch, char_data* vict, const char* mesg) const {
    room_data* rp;

    // immortals hear all
    if(IS_IMMORTAL(vict))
        return true;

    // not noisy, silence don't matter
    if(!mNoisy)
        return true;

    // if in the void (not in a room) or a SILENCE room they can't hear
    if(!(rp = real_roomp(vict->in_room)) || IS_SET(rp->room_flags, SILENCE))
        return false;

    // if they're silenced they can't hear
    if(IS_AFFECTED(vict, AFF_SILENCE))
        return false;

    return true;
}

//
// send the channel message to a single target player
//
void Channel::Tell(char_data* ch, char_data* vict, const char* mesg) {
    sstring_t	name, poly;

    if(ch == vict)
        name = "You";
    else if(!CAN_SEE(vict, ch))
        name = "Someone";
    else if(!IS_IMMORTAL(vict) || !IS_SET(ch->mob_act, ACT_POLYSELF))
        name = GET_NAME(ch);
    else
    {
        name = GET_NAME(ch);
	poly = " (";
	poly += GET_REAL_NAME(ch);
	poly += ")";
    }
    name.make_capitalize();

    print_ch(vict, mMesgFormat, name.c_str(), poly.c_str(), mesg);
}

//
// send the channel message to a single target player
//
void Channel::Emote(char_data* ch, char_data* vict, char* tokens[], game_data* otokens[], char type[]) {
    sstring_t name, poly;
    string_block sb;
    int i;

    if(ch == vict)
        name = "You";
    else if(!CAN_SEE(vict, ch))
        name = "Someone";
    else if(!IS_IMMORTAL(vict) || !IS_SET(ch->mob_act, ACT_POLYSELF))
        name = GET_NAME(ch);
    else {
        name = GET_NAME(ch);
	poly = " (";
	poly += GET_REAL_NAME(ch);
	poly += ")";
    }
    if (!mNoTag)
        sb.printf("[%s] ", mName.c_str());
    name.make_capitalize();
    sb.append(name);
    sb.append(poly);
    sb.append(' ');

    for (i = 0; tokens[i + 1]; i++) {
        sb.append(tokens[i]);

        switch (type[i]) {
        case '~':
            if (!otokens[i])
                sb.append("someone");
            else if (otokens[i] == vict)
                sb.append("you");
            else
                sb.append(PERS((char_data *) otokens[i], vict));
            break;

        case '@':
            if (!otokens[i])
                sb.append("someone's");
            else if (otokens[i] == vict)
                sb.append("your");
            else {
                sb.append(PERS((char_data *) otokens[i], vict));
                sb.append("'s");
            }
            break;

        case '^':
            if (!otokens[i] || !CAN_SEE(vict, (char_data *) otokens[i]))
                sb.append("its");
            else if (otokens[i] == vict)
                sb.append("your");
            else
                sb.append(HSHR((char_data *) otokens[i]));
            break;

        case '&':
            if (!otokens[i] || !CAN_SEE(vict, (char_data *) otokens[i]))
                sb.append("it");
            else if (otokens[i] == vict)
                sb.append("you");
            else
                sb.append(HSSH((char_data *) otokens[i]));
            break;

        case '*':
            if (!otokens[i] || !CAN_SEE(vict, (char_data *) otokens[i]))
                sb.append("it");
            else if (otokens[i] == vict)
                sb.append("you");
            else
                sb.append(HMHR((char_data *) otokens[i]));
            break;

        case '`':
            if (!otokens[i])
                sb.append("something");
            else
                sb.append(OBJS(((obj_data *) otokens[i]), vict));
            break;
        }
    }

    sb.append(tokens[i]);
    if (sb.truncate(180) && ch==vict)
        send_to_char("Emote expansion caused truncation.\n\r", ch);
    sb.append("\n\r");
    sb.page_string(vict);
}

//
// send an action (social) to a single player
//
void Channel::Action(char_data* ch, char_data* vict,
                     social_messg* action, char_data* target) {
    const char* format;
    char buf[MAX_STRING_LENGTH];

    if(action->hide && !CAN_SEE(vict, ch))
        return;

    if(!target)
        format = (ch == vict) ? action->char_no_arg : action->others_no_arg;
    else if(target == ch)
        format = (ch == vict) ? action->char_auto : action->others_auto;
    else if(target == vict)
        format = action->vict_found;
    else
        format = (ch == vict) ? action->char_found : action->others_found;

    if(!format)
        return;

    expand_act(vict, format, buf, sizeof(buf), ch, NULL, target);

    if (!mNoTag)
        print_ch(vict, "[%s] %s\n\r", (const char*) mName, buf);
    else
        print_ch(vict, "%s\n\r", buf);
}

//
// Sub-classes of channel to define specific messages and alternate
//	filtering.  This is what makes channels really useful...
//

//
// Think - goes to all the gods
// special case:
//	think #<trust> mesg
// will only send the message to those of <trust> or better
//
class Think : public Channel {
public:
    Think(void) :
    Channel("think", 195, 0, "%s%s thinks '%s'\n\r", false, COM_THINK) {}

    bool Filter(char_data* ch, char_data* vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        if(!IS_GOD(vict))
            return false;

        return (*mess != '#') || (GET_TRUST(vict) >= atoi(mess + 1));
    }
   
    char_data* ActionTarget(char_data* ch, char* buf) {
        return get_char_vis_world(ch, buf, NULL);
    }
};


//
// Imp - goes to all the imps
//
class Imp : public Channel {
public:
    Imp(void) :
    Channel("imp", 399, 0, "%s%s: %s\n\r", false, COM_IMP) {}

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        return (GET_TRUST(vict) > TRUST_LORD);
    }

    char_data* ActionTarget(char_data* ch, char* buf) {
        return get_char_vis_world(ch, buf, NULL);
    }
};

//
// Builder - goes to all the builders
//
class Builders : public Channel {
public:
    Builders(void) :
            Channel("builders", 456, 0, "%s%s (builder): %s\n\r",
            false, COM_BUILDERS) {}

    virtual void	Use(char_data* sender, const char* args, int key) {
        if(!IS_SET(sender->flags, PLR_BUILDER))
            send_to_char("But you aren't a builder!\n\r", sender);
        else
            Channel::Use(sender, args, key);
    }

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        return IS_SET(vict->flags, PLR_BUILDER);
    }
};


//
// Shout - goes to everybody, costs mana, only channel available
// to newbies.  Gotta be concious to hear it.
//
class Shout : public Channel {
public:
    Shout(void) :
    Channel("shout", 18, 10, "%s%s shouts '%s'\n\r", true, COM_SHOUT) {}
}
;


//
// Auction - a place to sell crap, gotta be concious to hear it.
//
class Auction : public Channel {
public:
    Auction(void) :
    Channel("auction", 415, 0, "%s%s auctions '%s'\n\r", true, COM_AUCTION) {}

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        return GET_POS(vict) >= POSITION_RESTING;
    }
};


//
// Rumor - a place for random babbling.  Also gotta be concious to
// hear this one
//
class Rumor : public Channel {
public:
    Rumor(void) :
    Channel("rumor", 416, 0, "%s%s rumors '%s'\n\r", true, COM_RUMOR) {}

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        return GET_POS(vict) >= POSITION_RESTING;
    }
};


//
// Gossip - a place for random out of character babbling
//
class Gossip : public Channel {
public:
    Gossip(void) :
    Channel("ooc", 186, 0, "%s%s gossips (ooc) '%s'\n\r", false, COM_OOC) {}
};

//
// local rumor - ic messages for a single room.
//
class LRumor : public Channel {
public:
    LRumor(void) :
    Channel("isay", 462, 0, "%s%s says (ic) '%s'\n\r", false, COM_ISAY) {}

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;
        if (ch==NULL)
            return (GET_POS(vict) >= POSITION_RESTING);
        return (GET_POS(vict) >= POSITION_RESTING) && (vict->in_room == ch->in_room);
    }
   
    char_data* ActionTarget(char_data* ch, char* buf) {
        return get_char_room_vis(ch, buf);
    }
};

//
// osay - ooc/ic messages for a single room.
//
class OSay : public Channel {
public:
    OSay(void) :
    Channel("osay", 463, 0, "%s%s says '%s'\n\r", false, COM_OSAY, true) {}

    bool Filter(char_data *ch, char_data *vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;
        if (ch==NULL)
            return (GET_POS(vict) >= POSITION_RESTING);
        return (GET_POS(vict) >= POSITION_RESTING) && (vict->in_room == ch->in_room);
    }
   
    char_data* ActionTarget(char_data* ch, char* buf) {
        return get_char_room_vis(ch, buf);
    }
};


//
// Log - the log messages.
//
class Log : public Channel {
public:
    Log(void) :
    Channel("log", 346, 0, "%s: %s", true, COM_LOG) {}

    bool Filter(char_data* ch, char_data* vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        return IS_GOD(vict);
    }

    // override TellAll to use the actual logging functions
    void	TellAll(char_data* sender, const char* mesg) {
        print_see_log(sender, mMesgFormat, GET_REAL_NAME(sender).c_str(), mesg);
    }
};


//
//
//Clan - a channel for everybody in the same clan as the user
//
class Clan : public Channel {
public:
    Clan(void) :
    Channel("clan", 440, 0, "%s%s tells the clan '%s'\n\r", true, COM_CLAN) {}

    bool Filter(char_data* ch, char_data* vict, const char* mess) const {
        if(!Channel::Filter(ch, vict, mess))
            return false;

        if(!ch)
            return CGuild::FindGuild(vict) != 0;
        if(mess && !*mess && vict->guild<0 && ch->guild>0) {
             return vict->guild==-ch->guild;
        }

        CGuild* guild = CGuild::FindGuild(ch);

        return guild && guild->IsMember(vict);
    }

    // over-ride the following so as to allow prepending of chan number for
    // those with special negative guild numbers.

    //
    // send the channel message to a single target player
    //
    void Tell(char_data* ch, char_data* vict, const char* mesg) {
        if (vict->guild<0)
            print_ch(vict, "#%d-",ch->guild);
        Channel::Tell(ch, vict, mesg);
    }

    //
    // send the channel message to a single target player
    //
    void Emote(char_data* ch, char_data* vict, char* tokens[], game_data* otokens[], char type[]) {
        if (vict->guild<0)
            print_ch(vict, "#%d-",ch->guild);
        Channel::Emote(ch, vict, tokens, otokens, type);
    }

    //
    // send an action (social) to a single player
    //
    void Action(char_data* ch, char_data* vict,
                social_messg* action, char_data* target) {
        if (vict->guild<0)
            print_ch(vict, "#%d-",ch->guild);
        Channel::Action(ch, vict, action, target);
    }

};


//
// Initialize the channel list by creating an instance of each of the
//	different types of channels.
ChannelList::ChannelList(void) {
    new Think;
    new Imp;
    new Shout;
    new Auction;
    new Rumor;
    new Log;
    new Clan;
    new Gossip;
    new Builders;
    new LRumor;
    new OSay;
};

//
// Destroy the ChannelList and all the channels it contains
//
ChannelList::~ChannelList(void) {
    iterator it;

    while((it = begin()) != end())
        // the channel will remove itself from our list
        delete (*it).second;
}


//
// execute a channel command by finding the appropriate channel
//	and using it.
//
void ChannelList::DoChannel(char_data* ch, const char* argument, int cmd) {
    Channel*	channel;

    if (ch->master && IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("You are charmed!\n\r", ch);
        return;
    }

    if(!(channel = FindChannel(cmd))) {
        print_log("illegal cmd (%d) calling comm function", cmd);
        send_to_char("Channels are experiencing technical difficulty.\n\r", ch);
        return;
    }

    channel->Use(ch, argument, cmd);
}


//
// display all the channels available to the user and their current status
//
void ChannelList::DoChannels(char_data* ch, const char* argument, int cmd) {
    for(iterator it = begin() ; it != end() ; ++it) {
        Channel*	channel = (*it).second;

        if(channel->Filter(NULL, ch, "")) {
            print_ch(ch, "%-15s %s\n\r",
                     channel->Name(),
                     channel->Blocking(ch) ? "blocked" : "heard");
        }
    }
}


//
// put a channel in the channel list at the appropriate spot
//
void ChannelList::AddChannel(Channel* channel) {
    operator[](channel->Key()) = channel;
}


//
// remove a channel from the channel list, presumably because it's
// been deleted
//
void ChannelList::RemoveChannel(Channel* channel) {
    iterator it = find(channel->Key());

    if(it != end())
        erase(it);
}


//
// give a cmdNo, find the appropriate channel
//
Channel* ChannelList::FindChannel(int key) {
    iterator it = find(key);

    if(it != end())
        return (*it).second;
    else
        return NULL;
}



//
// actual diku command procs, most are really just wrappers for
// calling more useful functions in the ChannelList
//
void do_channels(COMMAND_ARGS) {
    gChannelList.DoChannels(ch, argument, cmd);
}

void do_deafen(COMMAND_ARGS) {
    if(ch->channels & COM_DEAF_MASK) {
        ch->channels &= ~COM_DEAF_MASK;
        send_to_char("You will hear mortal channels now\n\r", ch);
    } else {
        ch->channels |= COM_DEAF_MASK;
        send_to_char("You will not hear mortal channels now\n\r", ch);
    }
}

void do_shout(COMMAND_ARGS) {
    do_comm(ch, argument, 18);
}

void do_comm(COMMAND_ARGS) {
    gChannelList.DoChannel(ch, argument, cmd);
}





