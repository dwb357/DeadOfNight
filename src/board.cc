/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/08/10 14:33:13 $
*  $Revision: 1.38 $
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

#include <vector>

#define MAX_MSGS 30		// default Max number of messages
#define MAX_MESSAGE_LENGTH 2048 // that should be enough

int board(obj_data *targ, char_data *ch,
          OccurType type, int cmd, const void* arg, SpecialProc* sp) {
    return special_glue(targ, ch, type, cmd, arg, sp, (Board*) 0);
}

static vector<Board*, collectable> gBoardList;
typedef vector<Board*, collectable>::iterator board_iter;

base_special_procedure::option_list	Board::mOptions[] = {
            BSP_INT("-max", Board::mMax, MAX_MSGS),
            BSP_STR("-file", Board::mFilename, 0),
            BSP_STR("-guild", Board::mGuildName, 0),
            BSP_INT("-read", Board::mRead, 0),
            BSP_INT("-write", Board::mWrite, 0),
            BSP_INT("-remove", Board::mRemove, 1),
            BSP_BOOL("-builder", Board::mBuilder, false),
            { 0 }
        };

Board::Board(obj_data* obj, const char*& options)
        : special_procedure<obj_data>(obj) {
    // set up default values
    mCount = 0;
    mMsgs = 0;			// don't allocate yet
    mHead = 0;			// ""

    mFlags = 0;			// nothing special
    mBuilder = false;

    mWriter = 0;

    if(!parse_options(options, mOptions))
        usage(obj);

    if(mGuildName) {
        CGuild*	guild = CGuild::FindGuild(mGuildName);

        if(!guild)
            print_log("board(%d): invalid guild: %s",
                      ObjVnum(obj), mGuildName);
        else
            mGuild = guild->Number();
    } else
        mGuild = 0;

    mMsgs = new sstring_t[mMax];
    CREATE(mHead, char*, mMax);

    gBoardList.push_back(this);
}

void Board::usage(obj_data* obj) {
    print_log(
        "board %d: usage: board [-max=<maxmsg>] [-guild=<guild>] [-read=#] [-write=#] [-remove=#]",
        ObjVnum(obj));
}

Board::~Board(void) {
    for(int i = 0 ; i < mCount ; ++i) {
        FREE(mHead[i]);
    }
    kill_options(mOptions);
    if(mMsgs)
        delete[] mMsgs;
    if(mHead)
        FREE(mHead);

    if(mFilename)
        FREE(mFilename);

    for(board_iter i = gBoardList.begin() ; i < gBoardList.end() ; ++i) {
        if(*i == this)
            gBoardList.erase(i);
    }
}

bool Board::Command(obj_data* obj, char_data* ch,
                    int cmd, const void* arg,
                    SpecialProc* sp) {
    if(!IS_PC(ch)) {
        send_to_char("Bah, you can't even read or write.\n\r", ch);
        return FALSE;
    }

    if(!ch->desc)
        return FALSE;

    switch(cmd) {
    case 15:
        return look(obj, ch, (const char*) arg, sp);
    case 63:
        return read(obj, ch, (const char*) arg, sp);
    case 149:
        return write(obj, ch, (const char*) arg, sp);
    case 66:
        return remove(obj, ch, (const char*) arg, sp);
    }

    return FALSE;
}

bool Board::read(obj_data* obj, char_data* ch,
                 const char* arg, SpecialProc* sp) {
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

    if (mWriter) {
        send_to_char("Sorry, someone is writing on the board.\n\r"
                     "Please wait a few minutes.\n\r", ch);
        return 1;
    }

    ring_log(NULL, "board %d: read %d of %d\n", ObjVnum(obj), msg, mCount);

    if(msg < 1 || msg > mCount) {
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
             ObjVnum(obj), mMsgs[msg - 1].data());
    if(mMsgs[msg - 1]) {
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
                  const char* arg, SpecialProc* sp) {
    time_t ct;
    char *tmstr;

    load();

    if(!check_limits(ch, mWrite))
        return 1;

    if(mCount >= mMax) {
        send_to_char("The board is full already.\n\r", ch);
        return 1;
    }

    if (mWriter) {
        send_to_char("Sorry, but someone has stolen the pen.\n\r"
                     "Please wait a few minutes.\n\r", ch);
        return 1;
    }

    /* skip blanks */

    for(; isspace(*arg); arg++)
        ;

    if (!*arg) {
        send_to_char("We must have a headline!\n\r", ch);
        return 1;
    }

    mWriter = ch->Ident();
    ch->board = this;

    ct = time(0);
    tmstr = ctime(&ct);
    tmstr += 4;
    tmstr[12] = 0;

    /* +7 is for a space and '()' around the character name and the " > ". */
    int len = strlen(arg) + strlen(GET_REAL_NAME(ch)) + strlen(tmstr) + 8;
    CREATE(mHead[mCount], char, len);

    snprintf(mHead[mCount], len, "/%s - %s/  %s",tmstr,GET_REAL_NAME(ch),arg);

    mMsgs[mCount] = NULL;

    act("$n starts to write a message.", TRUE, ch, 0, 0, TO_ROOM);
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if (tmp_desc) {
        tmp_desc->sstr = &mMsgs[mCount];
        tmp_desc->max_str = MAX_MESSAGE_LENGTH;
    } else 
        print_log("bad stuff happenin in boards writing");

    mCount++;

    send_to_char("Please enter your message.\n\r"
                 "Terminate with an @ at the beginning of a line.\n\r", ch);

    return 1;
}

bool Board::look(obj_data* obj, char_data* ch,
                 const char* arg, SpecialProc* sp) {
    char tmp[MAX_INPUT_LENGTH];

    load();

    one_argument(arg, tmp);

    if (!*tmp || get_obj_vis_accessible(ch, tmp) != obj)
        return(0);

    if(!check_limits(ch, mRead))
        return 1;

    if(mWriter) {
        send_to_char("Sorry, but someone is writing a message\n\r",ch);
        return(1);
    }

    act("$n studies the board.", TRUE, ch, 0, 0, TO_ROOM);

    string_block	sb;

    sb.append("This is a bulletin board.\n\r"
              "Usage: READ/REMOVE <messg #>, WRITE <header>\n\r");

    if (mCount == 0) {
        sb.append("The board is empty.\n\r");
    } else {
        sb.printf("There are %d messages on the board.\n\r", mCount);
        for(int i = 0; i < mCount ; i++)
            sb.printf("%-2d : %s\n\r", i + 1, mHead[i]);
    }

    sb.page_string(ch);

    return 1;
}

bool Board::remove(obj_data* obj, char_data* ch,
                   const char* arg, SpecialProc* sp) {
    int ind, msg;
    char buf[MAX_INPUT_LENGTH];

    load();

    one_argument(arg, buf);

    if (!*buf || !isdigit(*buf))
        return 0;

    if (!(msg = atoi(buf)))
        return 0;

    if (!check_limits(ch, mRemove))
        return 1;

    if (msg < 1 || msg > mCount) {
        send_to_char("That message exists only in your imagination..\n\r",
                     ch);
        return(1);
    }

    ind = msg - 1;

    FREE(mHead[ind]);

    for ( ; ind < mCount - 1 ; ind++) {
        mHead[ind] = mHead[ind + 1];
        mMsgs[ind] = mMsgs[ind + 1];
    }

    mCount--;

    mHead[mCount] = 0;
    mMsgs[mCount] = 0;

    send_to_char("Message removed.\n\r", ch);

    snprintf(buf, sizeof(buf), "$n just removed message %d.", msg);
    act(buf, FALSE, ch, 0, 0, TO_ROOM);

    save();

    return(1);
}

void Board::done() {
    save();
    char_data* tmp_ch = FindChar(mWriter);
    if (tmp_ch)
        tmp_ch->board = 0;
    mWriter = 0;
}

void Board::load(void) {
    FILE* fp;
    int ind, len = 0;

    if(mFlags && loaded)
        return;

    name_file();

    ring_log(NULL, "board %d: loading %s\n", ObjVnum(mData), mFilename);

    if((fp = fopen(mFilename, "r")) != NULL) {
        ring_log(NULL, "board %d: opened\n", ObjVnum(mData));
        if(fread(&ind, sizeof(int), 1, fp) != 1 || ind < 0 || ind > mMax || feof(fp)) {
            ring_log(NULL, "board %d: corrupt\n", ObjVnum(mData));
            print_log("Board-message file %s corrupt or nonexistent",
                      mFilename);
        } else {
            mCount = ind;

            ring_log(NULL, "board %d: loading %d messages\n",
                     ObjVnum(mData), mCount);

            for(ind = 0 ; ind < mCount ; ++ind) {
                ring_log(NULL, "board %d: reading msg# %d\n",
                         ObjVnum(mData), mCount);

                fread(&len, sizeof(int), 1, fp);
                CREATE(mHead[ind], char, len);
                ring_log(NULL, "board %d: reading header: %d bytes\n",
                         ObjVnum(mData), len);
                fread(mHead[ind], sizeof(char), len, fp);

                fread(&len, sizeof(int), 1, fp);
                ring_log(NULL, "board %d: reading body: %d bytes\n",
                         ObjVnum(mData), len);
                char buf[len];
                fread(buf, sizeof(char), len, fp);
                mMsgs[ind] = buf;
            }
        }

        fclose(fp);
    } else {
        ring_log(NULL, "board %d: missing\n", ObjVnum(mData));
        print_log("Board: Can't load %s: %s", mFilename, strerror(errno));
    }

    mFlags |= loaded;

    fix_long();
}

void Board::save(void) {
    FILE*	fp;
    int ind, len;

    name_file();

    if((fp = fopen(mFilename, "w")) == NULL) {
        print_log("Board: Can't save %s: %s", mFilename, strerror(errno));
        return;
    }

    fwrite(&mCount, sizeof(mCount), 1, fp);

    for (ind = 0; ind < mCount; ind++) {
        len = strlen(mHead[ind]) + 1;
        fwrite(&len, sizeof(int), 1, fp);
        fwrite(mHead[ind], sizeof(char), len, fp);

        if(mMsgs[ind]) {
            len = strlen(mMsgs[ind]) + 1;
            fwrite(&len, sizeof(int), 1, fp);
            fwrite(mMsgs[ind], sizeof(char), len, fp);
        } else {
            len = 1;
            fwrite(&len, sizeof(int), 1, fp);
            fwrite("", sizeof(char), 1, fp);
        }
    }

    fclose(fp);
}

void Board::fix_long(void) {}

void Board::name_file(void) {
    if(!mFilename) {
        char	buf[256];
        snprintf(buf, sizeof(buf), "board/%d", ObjVnum(mData));
        mFilename = str_dup(buf);
    }
}

bool Board::check_limits(char_data* ch, int min) {
    int	level;

    // min = 0 means anybody can do it
    if(min == 0)
        return 1;

    if(mGuild) {
        if(GET_TRUST(ch))
            level = min;
        else
            level = (ch->guild == mGuild) ? ch->guild_level : 0;
    } else
        level = GET_TRUST(ch);

    // if the builder flag is set they must either be a builder or an
    // immortal.  In any case, check that their level is sufficient.
    if((mBuilder && !IS_SET(ch->flags, PLR_BUILDER) && !IS_GOD(ch))
            || (level < min)) {
        send_to_char("You don't have the authority to do that.\n\r", ch);
        return 0;
    }

    return 1;
}

void InitBoards(void) {}

void kill_boards(void) {
    board_iter i;

    while((i = gBoardList.begin()) != gBoardList.end())
        delete *i;
}
