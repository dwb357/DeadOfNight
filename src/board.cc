/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2003/04/17 12:39:23 $
*  $Revision: 1.58 $
*/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif
#include <cassert>
#include <vector>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "db.h"
#include "board.h"
#include "multiclass.h"
#include "utility.h"
#include "modify.h"
#include "handler.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "find.h"
#include "vnum.h"
#include "CGuild.h"
#include "sblock.h"
#include "ringlog.h"
#include "XMLUtils.h"
#include "XMLTranscode.h"
#include "XMLFile.h"

#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xercesc/dom/DOMNodeList.hpp>
#include <xercesc/dom/DOMText.hpp>

#define MAX_MSGS 30		// default Max number of messages
#define MAX_MESSAGE_LENGTH 2048 // that should be enough

#define BOARD_QUALNAME	"board"
#define BOARD_PUBID	"-//dead.greenwing.com//Board File 1.0//EN"
#define BOARD_SYSID	"board.dtd"

static XMLTranscode	gLF("\n");

bool board(SPEC_OBJ_ARGS) 
{
    return special_glue(targ, ch, type, cmd, arg, sp, static_cast<Board*>(0));
}

static vector<Board*, collectable> gBoardList;
typedef vector<Board*, collectable>::iterator board_iter;

base_special_procedure::option_list	Board::mOptions[] =  {
    BSP_INT("-max", Board::mMax, MAX_MSGS),
    BSP_SSTR("-file", Board::mFilename, 0),
    BSP_SSTR("-guild", Board::mGuildName, 0),
    BSP_INT("-read", Board::mRead, 0),
    BSP_INT("-write", Board::mWrite, 0),
    BSP_INT("-remove", Board::mRemove, 1),
    BSP_BOOL("-builder", Board::mBuilder, false),
    { 0 }
};

Board::Board(obj_data* obj, const char*& options)
        : special_procedure<obj_data>(obj) 
{
    // set up default values
    mFlags = 0;			// nothing special
    mBuilder = false;

    mWriter = 0;

    if(!parse_options(options, mOptions))
        usage(obj);

    if(mGuildName) {
        CGuild*	guild = CGuild::FindGuild(mGuildName.c_str());

        if(!guild)
            print_log("board(%d): invalid guild: %s",
                      ObjVnum(obj), mGuildName.c_str());
        else
            mGuild = guild->Number();
    } else
        mGuild = 0;

    gBoardList.push_back(this);
}

void Board::usage(obj_data* obj) 
{
    print_log(
        "board %d: usage: board [-max=<maxmsg>] [-guild=<guild>] [-read=#] [-write=#] [-remove=#]",
        ObjVnum(obj));
}

Board::~Board(void) 
{
    kill_options(mOptions);

    for(board_iter i = gBoardList.begin() ; i < gBoardList.end() ; ++i) 
    {
        if(*i == this)
            gBoardList.erase(i);
    }
}

bool Board::Command(SPEC_CLASS_OBJ_ARGS) 
{
    if(!IS_PC(ch)) 
    {
        send_to_char("Bah, you can't even read or write.\n\r", ch);
        return false;
    }

    if(!ch->desc)
        return false;

    switch(cmd) 
    {
    case cmdLook:
        return look(targ, ch, reinterpret_cast<const char*>(arg));
    case cmdRead:
        return read(targ, ch, reinterpret_cast<const char*>(arg));
    case cmdWrite:
        return write(targ, ch, reinterpret_cast<const char*>(arg));
    case cmdRemove:
        return remove(targ, ch, reinterpret_cast<const char*>(arg));
    default:
        break;
    }

    return false;
}

bool Board::read(obj_data* obj, char_data* ch, const char* arg)
{
    char buf[MAX_INPUT_LENGTH];
    size_t msg;

    assert(obj && ch);

    load();

    ring_log(NULL, "board %d read: %s\n", ObjVnum(obj), arg);

    one_argument(arg, buf);

    if (!*buf || !isdigit(*buf))
        return false;

    if (!(msg = static_cast<size_t>(atoi(buf))))
        return true;

    if(!check_limits(ch, mRead))
        return true;

    if (mWriter) 
    {
        send_to_char("Sorry, someone is writing on the board.\n\r"
                     "Please wait a few minutes.\n\r", ch);
        return true;
    }

    ring_log(NULL, "board %d: read %d of %d\n", 
	     ObjVnum(obj), 
	     static_cast<int>(msg),
	     static_cast<int>(mMessages.size()));

    if(msg > mMessages.size())
    {
        ring_log(NULL, "board %d: no such message\n", ObjVnum(obj));
        send_to_char("That message exists only in your imagination..\n\r",
                     ch);
        return true;
    }

    snprintf(buf, sizeof(buf), "$n reads message %d titled : %s.",
	     static_cast<int>(msg), mMessages[msg - 1].Subject().c_str());
    ring_log(NULL, "board %d: %s\n", ObjVnum(obj), buf);
    act(buf, true, ch, 0, 0, TO_ROOM);

    string_block	sb;

    ring_log(NULL, "board %d: header\n", ObjVnum(obj));
    sb.printf("Message %d : %s\n\r",
	      static_cast<int>(msg), mMessages[msg - 1].Index().c_str());

    ring_log(NULL, "board %d: body ptr = 0x%p\n",
             ObjVnum(obj), mMessages[msg - 1].Body().c_str());
    if(mMessages[msg - 1].Body())
    {
        ring_log(NULL, "board %d: body len = %d\n",
		 ObjVnum(obj),
		 static_cast<int>(mMessages[msg - 1].Body().size()));
        sb.append(mMessages[msg - 1].Body());
    }

    ring_log(NULL, "board %d: page\n", ObjVnum(obj));
    sb.page_string(ch);

    ring_log(NULL, "board %d: done\n", ObjVnum(obj));
    return true;
}

bool Board::write(obj_data* obj, char_data* ch, const char* arg)
{
    load();

    if(!check_limits(ch, mWrite))
        return true;

    if(mMessages.size() >= mMax)
    {
        send_to_char("The board is full already.\n\r", ch);
        return true;
    }

    if (mWriter) 
    {
        send_to_char("Sorry, but someone has stolen the pen.\n\r"
                     "Please wait a few minutes.\n\r", ch);
        return true;
    }

    /* skip blanks */
    for(; isspace(*arg); arg++)
        ;

    if (!*arg)
    {
        send_to_char("We must have a headline!\n\r", ch);
        return true;
    }

    mMessages.resize(mMessages.size() + 1);

    act("$n starts to write a message.", true, ch, 0, 0, TO_ROOM);

    mWriter = ch->Ident();
    ch->board = this;
    mMessages.back().Edit(ch, arg);

    send_to_char("Please enter your message.\n\r"
                 "Terminate with an @ at the beginning of a line.\n\r", ch);

    return true;
}

bool Board::look(obj_data* obj, char_data* ch, const char* arg)
{
    char tmp[MAX_INPUT_LENGTH];

    load();

    one_argument(arg, tmp);

    if (!*tmp || get_obj_vis_accessible(ch, tmp) != obj)
        return false;

    if(!check_limits(ch, mRead))
        return true;

    if(mWriter)
    {
        send_to_char("Sorry, but someone is writing a message\n\r",ch);
        return true;
    }

    act("$n studies the board.", true, ch, 0, 0, TO_ROOM);

    string_block	sb;

    sb.append("This is a bulletin board.\n\r"
              "Usage: READ/REMOVE <messg #>, WRITE <header>\n\r");

    if(!mMessages.size())
        sb.append("The board is empty.\n\r");
    else
    {
        sb.printf("There are %d messages on the board.\n\r",
		  static_cast<int>(mMessages.size()));
	for(size_t i = 0 ; i < mMessages.size() ; ++i)
            sb.printf("%-2d : %s\n\r",
		      static_cast<int>(i + 1), mMessages[i].Index().c_str());
    }

    sb.page_string(ch);

    return true;
}

bool Board::remove(obj_data* obj, char_data* ch, const char* arg)
{
    size_t msg;
    char buf[MAX_INPUT_LENGTH];

    load();

    one_argument(arg, buf);

    if (!*buf || !isdigit(*buf))
        return false;

    if (!(msg = atoi(buf)))
        return false;

    if(msg > mMessages.size())
    {
        send_to_char("That message exists only in your imagination..\n\r",
                     ch);
        return true;
    }

    if(!mMessages[msg - 1].IsOwner(ch) && !check_limits(ch, mRemove))
        return true;

    vector<Message>::iterator	it = mMessages.begin();

    for(size_t i = 1 ; i < msg ; ++i)
	it++;

    mMessages.erase(it);

    send_to_char("Message removed.\n\r", ch);

    snprintf(buf, sizeof(buf), "$n just removed message %d.", 
	     static_cast<int>(msg));
    act(buf, false, ch, 0, 0, TO_ROOM);

    save();

    return true;
}

void Board::done()
{
    save();

    char_data* tmp_ch = FindChar(mWriter);
    if (tmp_ch)
        tmp_ch->board = 0;

    mWriter = 0;
}

void Board::load(void) 
{
    if(mFlags & loaded)
	return;

    name_file();

    ring_log(NULL, "board %d: loading %s\n", 
	     ObjVnum(mData), mFilename.c_str());

    XMLFile	parser;
    
    mFlags |= loaded;

    DOMDocument*	doc = parser.parse(mFilename);
    sstring_t		err = parser.GetError();

    if(err)
	print_log("%s: %s", mFilename.c_str(), err.c_str());

    if(NULL == doc)
    {
	print_log("%s: %s", mFilename.c_str(), parser.GetError().c_str());
	return;
    }

    DOMElement*		elt = doc->getDocumentElement();
    if(NULL == elt)
    {
	print_log("%s: %s", mFilename.c_str(), "No document element");
	return;
    }

    DOMNodeList*	msgs = elt->getElementsByTagName(XMLTranscode("message"));
    for(XMLSize_t index = 0 ; index < msgs->getLength() ; index++)
    {
	DOMElement*	elt = dynamic_cast<DOMElement*>(msgs->item(index));
	Message		message(elt);

	mMessages.push_back(message);
    }
}

void Board::save(void) 
{
    name_file();

    XMLFile		writer;
    DOMDocument*	doc = writer.createDocument(BOARD_QUALNAME,
						    BOARD_PUBID,
						    BOARD_SYSID);
    DOMElement*		elt = doc->getDocumentElement();

    elt->appendChild(doc->createTextNode(gLF));

    vector<Message>::const_iterator it;
    for(it = mMessages.begin() ; it != mMessages.end() ; ++it)
    {
	elt->appendChild((*it).BuildDOM(doc));
	elt->appendChild(doc->createTextNode(gLF));
    }

    if(!writer.write(mFilename))
	print_log("%s: %s", mFilename.c_str(), writer.GetError().c_str());
}

void Board::name_file(void)
{
    if(!mFilename)
    {
        char	buf[256];
        snprintf(buf, sizeof(buf), "board/%d.xml", ObjVnum(mData));
        mFilename = buf;
    }
}

bool Board::check_limits(char_data* ch, int min)
{
    int	level;

    // min = 0 means anybody can do it
    if(min == 0)
        return true;

    if(mGuild)
    {
        if(GET_TRUST(ch))
            level = min;
        else
            level = (ch->guild == mGuild) ? ch->guild_level : 0;
    }
    else
        level = GET_TRUST(ch);

    // if the builder flag is set they must either be a builder or an
    // immortal.  In any case, check that their level is sufficient.
    if((mBuilder && !IS_SET(ch->flags, PLR_BUILDER) && !IS_GOD(ch))
       || (level < min))
    {
        send_to_char("You don't have the authority to do that.\n\r", ch);
        return false;
    }

    return true;
}

void InitBoards(void)
{
}

void kill_boards(void)
{
    board_iter i;

    while((i = gBoardList.begin()) != gBoardList.end())
        delete *i;
}

Board::Message::Message(void)
{
}

Board::Message::Message(const DOMElement* element)
{
    setFromAttribute(mAuthor, element, "author");
    setFromAttribute(mDate, element, "date");
    setFromAttribute(mSubject, element, "subject");
    setFromElement(mBody, element);

    // remove leading \n\r
    size_t it = mBody.find_first_not_of("\n\r");
    mBody.erase(0, it);

    for(size_t pos = 0 ; string::npos != (pos = mBody.find('\n', pos)) ; pos++)
	mBody.replace(pos, 1, "\n\r");
}

Board::Message::Message(const Message& src)
    : mAuthor(src.mAuthor),
      mDate(src.mDate),
      mSubject(src.mSubject),
      mBody(src.mBody)
{
}

Board::Message::~Message(void)
{
}

DOMElement*	Board::Message::BuildDOM(DOMDocument* doc) const
{
    DOMElement*		element = doc->createElement(XMLTranscode("message"));

    setAttribute(doc, element, "author", mAuthor);
    setAttribute(doc, element, "date", mDate);
    setAttribute(doc, element, "subject", mSubject);

    string		body(mBody);
    size_t		pos;

    while(string::npos != (pos = body.find('\r', 0)))
	body.replace(pos, 1, "");

    body.replace(0, 0, "\n");

    element->appendChild(doc->createTextNode(XMLTranscode(body)));
    
    return element;
}

bool		Board::Message::IsOwner(const char_data* ch) const
{
    return mAuthor.lower() == ch->name.lower();
}

sstring_t	Board::Message::Index(void) const
{
    sstring_t	index;
    
    index += mAuthor;
    index += " ";
    for(size_t i = mAuthor.size() ; i <= MAX_NAME_LEN ; ++i)
	index += " ";
    index += mDate;
    index += "  ";
    index += mSubject;

    return index;
}

void Board::Message::Edit(char_data* ch, const sstring_t& subject)
{
    mAuthor = real_character(ch)->name.capitalize();
    mSubject = subject;

    {
	char	buf[32];
	time_t	now = time(0);

	strftime(buf, sizeof(buf), "%d %b %H:%M", localtime(&now));
	mDate = buf;
    }

    descriptor_data* desc = FindDescriptor(ch->desc);
    if(NULL != desc)
	begin_editing(desc, &mBody, MAX_MESSAGE_LENGTH);
}
