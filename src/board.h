#ifndef BOARD_H
#define BOARD_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/10/12 09:32:49 $
*  $Revision: 1.15 $
*/

#ifndef OCCUR_H
#include "occur.h"
#endif
#ifndef SPEC_H
#include "spec.h"
#endif

class Board : public special_procedure<obj_data> {
private:
    vector<sstring_t> mMsgs;		// array of actual messages
    vector<sstring_t> mHead;		// array of message headers
    int mCount;			// count of messages
    int mMax;			// max # of messages
    sstring_t mFilename;		// file in which to store messages

    int mFlags;
    enum {			// bits of mFlags
        loaded = 1,		// board has been read or init'ed
    };

    int mGuild;			// guild this board belongs to, if non-zero
    // permission levels are based on clan
    // level instead of trust level
    sstring_t mGuildName;		// guild name
    bool mBuilder;		// board can be read with PLR_BUILDER

    GAMEDATA mWriter;	// person currently scribbling

    static base_special_procedure::option_list	mOptions[];

    int mRead, mWrite, mRemove;	// level required to access board

public:
    // standard constructor and destructor for special procedures
    Board(obj_data* obj, const char*& args);
    ~Board(void);

    // command interpretation
    bool Command(obj_data* obj, char_data* ch,
                 int cmd, const void* arg,
                 SpecialProc* sp);
    void usage(obj_data* obj);

    // the 3 commands we actually implement
    bool read(obj_data* obj, char_data* ch, const char* arg, SpecialProc* sp);
    bool write(obj_data* obj, char_data* ch, const char* arg, SpecialProc* sp);
    bool look(obj_data* obj, char_data* ch, const char* arg, SpecialProc* sp);
    bool remove(obj_data* obj, char_data* ch, const char* arg, SpecialProc* sp);

    // let command interpreter tell us when yo-yo's through writing
    void done();

protected:
    // load/save the board from/to file
    void load(void);
    void save(void);

    // fix long description
    void fix_long(void);

    // check to see if this person can use the board
    bool check_limits(char_data* ch, int min);

    // set up default file name
    void name_file(void);
};

void InitBoards(void);
void kill_boards(void);

bool board(obj_data* targ, char_data* ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);

#endif
