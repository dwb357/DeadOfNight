/*
*  $Author: dwb $
*  $Date: 1998/04/07 04:37:42 $
*  $Revision: 1.15 $
*/

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_errno
#include <errno.h>
#endif

#include "structs.h"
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

#include <vector>

#define MAX_MSGS 30		// default Max number of messages
#define MAX_MESSAGE_LENGTH 2048 // that should be enough
  
int board(obj_data *targ, char_data *ch,
	  OccurType type, int cmd, const void* arg, SpecialProc* sp)
{
    return special_glue(targ, ch, type, cmd, arg, sp, (Board*) 0);
}

static vector<Board*> gBoardList;
typedef vector<Board*>::iterator board_iter;

Board::Board(obj_data* obj, char*& options)
    : special_procedure<obj_data>(obj)
{
    // set up default values
    mCount = 0;
    mMax = MAX_MSGS;		// default board size
    mMsgs = 0;			// don't allocate yet
    mHead = 0;			// ""

    mFilename = 0;
   
    mFlags = 0;			// nothing special
    mGuild = 0;			// default to not-guild board

    mRead = mWrite = 0;		// default permissions
    mRemove = 1;		// gotta be a god to delete

    mWriter = 0;

    char arg[80];

    while(*options)
    {
	options = one_argument(options, arg);
	if(!strcmp(arg, "-max"))
	    mMax = strtol(options, &options, 10);
	else if(!strcmp(arg, "-file"))
	{
	    options = one_argument(options, arg);
	    mFilename = str_dup(arg);
	}
	else if(!strcmp(arg, "-guild"))
	{
	    options = one_argument(options, arg);
	    CGuild*	guild = CGuild::FindGuild(arg);
	    if(!guild)
		print_log("Board: no such guild: %s", arg);
	    else
		mGuild = guild->Number();
	}
	else if(!strcmp(arg, "-read"))
	    mRead = strtol(options, &options, 10);
	else if(!strcmp(arg, "-write"))
	    mWrite = strtol(options, &options, 10);
	else if(!strcmp(arg, "-remove"))
	    mRemove = strtol(options, &options, 10);
	else
	    print_log("Board: unknown options: %s", arg);
    }
    
    CREATE(mMsgs, char*, mMax);
    CREATE(mHead, char*, mMax);

    gBoardList.push_back(this);
}

Board::~Board(void)
{
    for(int i = 0 ; i < mCount ; ++i)
    {
	FREE(mMsgs[i]);
	FREE(mHead[i]);
    }

    if(mMsgs)		FREE(mMsgs);
    if(mHead)		FREE(mHead);

    if(mFilename)	FREE(mFilename);

    for(board_iter i = gBoardList.begin() ; i < gBoardList.end() ; ++i)
    {
	if(*i == this)
	    gBoardList.erase(i);
    }
}

bool Board::command(obj_data* obj, char_data* ch,
		    int cmd, const void* arg,
		    SpecialProc* sp)
{
    switch(cmd)
    {
    case 15:	return look(obj, ch, (const char*) arg, sp);
    case 63:	return read(obj, ch, (const char*) arg, sp);
    case 149:	return write(obj, ch, (const char*) arg, sp);
    case 66:	return remove(obj, ch, (const char*) arg, sp);
    }

    return FALSE;
}

bool Board::read(obj_data* obj, char_data* ch, 
		 const char* arg, SpecialProc* sp)
{
    char buf[MAX_INPUT_LENGTH];
    int msg;
  
    assert(obj && ch);

    load();

    ring_log(NULL, "board %d read: %s\n", ObjVnum(obj), arg);

    one_argument(arg, buf);

    if (!*buf || !isdigit(*buf))
	return 0;

    if (!(msg = atoi(buf)))
	return 1;

    if(!check_limits(ch, mRead))
	return 1;

    if (mWriter)
    {
	send_to_char("Sorry, someone is writing on the board.\n\r"
		     "Please wait a few minutes.\n\r", ch);
	return 1;
    }

    ring_log(NULL, "board %d: read %d of %d\n", ObjVnum(obj), msg, mCount);

    if(msg < 1 || msg > mCount)
    {
	ring_log(NULL, "board %d: no such message\n");
	send_to_char("That message exists only in your imagination..\n\r",
		     ch);
	return(1);
    }
  
    snprintf(buf, sizeof(buf), "$n reads message %d titled : %s.",
	     msg, mHead[msg - 1]);
    ring_log(NULL, "board %d: %s\n", ObjVnum(obj), buf);
    act(buf, TRUE, ch, 0, 0, TO_ROOM); 
  
    string_block	sb;

    ring_log(NULL, "board %d: header\n", ObjVnum(obj));
    sb.printf("Message %d : %s\n\r\n\r", msg, mHead[msg - 1]);

    ring_log(NULL, "board %d: body ptr = 0x%x\n",
	     ObjVnum(obj), mMsgs[msg - 1]);
    if(mMsgs[msg - 1])
    {
	ring_log(NULL, "board %d: body len = %d\n",
		 ObjVnum(obj), strlen(mMsgs[msg- 1]));
	sb.append(mMsgs[msg - 1]);
    }

    ring_log(NULL, "board %d: page\n", ObjVnum(obj));
    sb.page_string(ch);

    ring_log(NULL, "board %d: done\n", ObjVnum(obj));
    return(1);
}

bool Board::write(obj_data* obj, char_data* ch, 
		 const char* arg, SpecialProc* sp)
{
    long ct;
    char *tmstr;

    load();

    if(!check_limits(ch, mWrite))
	return 1;

    if(mCount >= mMax)
    {
	send_to_char("The board is full already.\n\r", ch);
	return 1;
    }
  
    if (mWriter)
    {
	send_to_char("Sorry, but someone has stolen the pen.\n\r"
		     "Please wait a few minutes.\n\r", ch);
	return 1;
    }
  
    /* skip blanks */
  
    for(; isspace(*arg); arg++);
  
    if (!*arg) 
    {
	send_to_char("We must have a headline!\n\r", ch);
	return 1;
    }
  
    mWriter = ch;
    ch->board = this;
  
    ct = time(0);
    tmstr = ctime(&ct);
    tmstr += 4;
    tmstr[12] = 0;

    /* +7 is for a space and '()' around the character name and the " > ". */
    CREATE(mHead[mCount], char,
	   strlen(arg) + strlen(GET_REAL_NAME(ch)) + strlen(tmstr) + 8);
  
  
    sprintf(mHead[mCount], "/%s - %s/  %s",tmstr,GET_REAL_NAME(ch),arg);

    mMsgs[mCount] = NULL;
  
    act("$n starts to write a message.", TRUE, ch, 0, 0, TO_ROOM);
  
    ch->desc->str = &mMsgs[mCount];
    ch->desc->max_str = MAX_MESSAGE_LENGTH;
  
    mCount++;

    send_to_char("Please enter your message.\n\r"
		 "Terminate with an @ at the beginning of a line.\n\r", ch);

    return 1;
}

bool Board::look(obj_data* obj, char_data* ch, 
		 const char* arg, SpecialProc* sp)
{
    char tmp[MAX_INPUT_LENGTH];

    load();

    one_argument(arg, tmp);
  
    if (!*tmp || get_obj_vis_accessible(ch, tmp) != obj)
	return(0);
  
    if(!check_limits(ch, mRead))
	return 1;

    if(mWriter)
    {
	send_to_char("Sorry, but someone is writing a message\n\r",ch);
	return(1);
    }
  
    act("$n studies the board.", TRUE, ch, 0, 0, TO_ROOM);
  
    string_block	sb;

    sb.append("This is a bulletin board.\n\r"
	      "Usage: READ/REMOVE <messg #>, WRITE <header>\n\r");

    if (mCount == 0) 
    {
	sb.append("The board is empty.\n\r");
    }
    else 
    {
	sb.printf("There are %d messages on the board.\n\r", mCount);
	for(int i = 0; i < mCount ; i++)
	    sb.printf("%-2d : %s\n\r", i + 1, mHead[i]);
    }

    sb.page_string(ch);
  
    return 1;
}

bool Board::remove(obj_data* obj, char_data* ch, 
		   const char* arg, SpecialProc* sp)
{
    int ind, msg;
    char buf[MAX_INPUT_LENGTH];
  
    load();

    one_argument(arg, buf);
    
    if (!check_limits(ch, mRemove))
       return(0);

    if (!*buf || !isdigit(*buf))
	return(0);

    if (!(msg = atoi(buf)))
	return(0);

    if (msg < 1 || msg > mCount) 
    {
	send_to_char("That message exists only in your imagination..\n\r",
		     ch);
	return(1);
    }
  
    ind = msg - 1;

    FREE(mHead[ind]);
    if (mMsgs[ind] && *mMsgs[ind])
	FREE(mMsgs[ind]);

    for ( ; ind < mCount - 1 ; ind++) 
    {
	mHead[ind] = mHead[ind + 1];
	mMsgs[ind] = mMsgs[ind + 1];
    }

    mCount--;

    mHead[mCount] = 0;
    mMsgs[mCount] = 0;

    send_to_char("Message removed.\n\r", ch);

    sprintf(buf, "$n just removed message %d.", msg);
    act(buf, FALSE, ch, 0, 0, TO_ROOM);

    save();
  
    return(1);
}

void Board::done()
{
    save();

    mWriter->board = 0;
    mWriter = 0;
}

void Board::load(void)
{
    FILE* fp;
    int ind, len = 0;
  
    if(mFlags && loaded)
	return;
    
    name_file();

    ring_log(NULL, "board %d: loading %s\n", ObjVnum(mData), mFilename);

    if((fp = fopen(mFilename, "r")) != NULL)
    {
	ring_log(NULL, "board %d: opened\n", ObjVnum(mData));
	if(fread(&ind, sizeof(int), 1, fp) != 1 || ind < 0 || ind > mMax || feof(fp))
	{
	    ring_log(NULL, "board %d: corrupt\n", ObjVnum(mData));
	    print_log("Board-message file %s corrupt or nonexistent",
		      mFilename);
	}
	else
	{
	    mCount = ind;

	    ring_log(NULL, "board %d: loading %d messages\n", 
		     ObjVnum(mData), mCount);

	    for(ind = 0 ; ind < mCount ; ++ind)
	    {
		ring_log(NULL, "board %d: reading msg# %d\n", 
			 ObjVnum(mData), mCount);

		fread(&len, sizeof(int), 1, fp);
		CREATE(mHead[ind], char, len);
		ring_log(NULL, "board %d: reading header: %d bytes\n",
			 ObjVnum(mData), len);
		fread(mHead[ind], sizeof(char), len, fp);

		fread(&len, sizeof(int), 1, fp);
		CREATE(mMsgs[ind], char, len);
		ring_log(NULL, "board %d: reading body: %d bytes\n",
			 ObjVnum(mData), len);
		fread(mMsgs[ind], sizeof(char), len, fp);
	    }
	}

	fclose(fp);
    }
    else
    {
	ring_log(NULL, "board %d: missing\n", ObjVnum(mData));
	print_log("Board: Can't load %s: %s", mFilename, strerror(errno));
    }

    mFlags |= loaded;

    fix_long();
}

void Board::save(void)
{
    FILE*	fp;
    int ind, len;
  
    name_file();

    if((fp = fopen(mFilename, "w")) == NULL)
    {
	print_log("Board: Can't save %s: %s", mFilename, strerror(errno));
	return;
    }

    fwrite(&mCount, sizeof(mCount), 1, fp);

    for (ind = 0; ind < mCount; ind++) 
    {
	len = strlen(mHead[ind]) + 1;
	fwrite(&len, sizeof(int), 1, fp);
	fwrite(mHead[ind], sizeof(char), len, fp);

	if(mMsgs[ind])
	{
	    len = strlen(mMsgs[ind]) + 1;
	    fwrite(&len, sizeof(int), 1, fp);
	    fwrite(mMsgs[ind], sizeof(char), len, fp);
	}
	else
	{
	    len = 1;
	    fwrite(&len, sizeof(int), 1, fp);
	    fwrite("", sizeof(char), 1, fp);
	}
    }

    fclose(fp);
}

void Board::fix_long(void)
{
}

void Board::name_file(void)
{
    if(!mFilename)
    {
	char	buf[256];
	sprintf(buf, "%d.messages", ObjVnum(mData));
	mFilename = str_dup(buf);
    }
}

bool Board::check_limits(char_data* ch, int min)
{
    int level = GET_TRUST(ch);

    // min = 0 means anybody can do it
    if(min == 0)
	return 1;

    if(mGuild 
       // if it's a guild board any IMM has permission, but others must
       // be in clan and of the right guild level
       ? (level == 0 && (ch->guild != mGuild || ch->guild_level < min))
       // non-guild board just check the level
       : (level < min))
    {
	send_to_char("You don't have the authority to do that\n\r", ch);
	return 0;
    }

    return 1;
}

const struct board_limit
{
    int		board;
    int		read;
    int		write;
    int		remove;
}
board_limits[] =
{ 
    /* -1 means read/write/removable by mortals */
    /* #		read        write       remove  */
    { BOARD_IMP,	TRUST_LORD, TRUST_LORD, TRUST_LORD}, /* imp board    */
    { BOARD_PC,		-1,		-1,	    0},	     /* pc board     */
    { BOARD_QUEST,	-1,		-1,	    0},	     /* quest board  */
    { BOARD_WIZ,	 0,        	 0,         0},	     /* wiz board    */
    { BOARD_MORTAL,	-1,         	-1,         0},	     /* mortal board */
    { -1 }
};

void InitBoards(void)
{
}

void kill_boards(void)
{
    board_iter i;

    while((i = gBoardList.begin()) != gBoardList.end())
	delete *i;
}
