#ifndef BOARD_H
#define BOARD_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2003/04/10 10:59:36 $
*  $Revision: 1.19 $
*/

#ifndef OCCUR_H
#include "occur.h"
#endif
#ifndef SPEC_H
#include "spec.h"
#endif

class Board : public special_procedure<obj_data> 
{
public:
    // standard constructor and destructor for special procedures
    Board(obj_data* obj, const char*& args);
    ~Board(void);

    // command interpretation
    bool Command(SPEC_CLASS_OBJ_ARGS);
    void usage(obj_data* obj);

    // the 4 commands we actually implement
    bool read(obj_data* obj, char_data* ch, const char* arg);
    bool write(obj_data* obj, char_data* ch, const char* arg);
    bool look(obj_data* obj, char_data* ch, const char* arg);
    bool remove(obj_data* obj, char_data* ch, const char* arg);

    // let command interpreter tell us when yo-yo's through writing
    void done();

protected:
    // load/save the board from/to file
    void load(void);
    void save(void);

    // check to see if this person can use the board
    bool check_limits(char_data* ch, int min);

    // set up default file name
    void name_file(void);

private:
    class Message
    {
    public:
	Message(void);
	Message(const DOMElement*);
	Message(const Message& src);
	~Message(void);

	bool			IsOwner(const char_data* ch) const;
	const sstring_t&	Subject(void) const {
	    return mSubject;
	}
	sstring_t		Index(void) const;
	const sstring_t&	Body(void) const {
	    return mBody;
	}

	void			Edit(char_data* ch, const sstring_t& subj);

	DOMElement*		BuildDOM(DOMDocument* doc) const;

    private:
	sstring_t		mAuthor;
	sstring_t		mDate;
	sstring_t		mSubject;
	sstring_t		mBody;
    };
    vector<Message> mMessages;	// actual messages
    size_t mMax;		// max # of messages
    sstring_t mFilename;	// file in which to store messages

    int mFlags;
    enum {			// bits of mFlags
        loaded = 1		// board has been read or init'ed
    };

    int mGuild;			// guild this board belongs to, if non-zero
				// permission levels are based on clan
				// level instead of trust level
    sstring_t mGuildName;	// guild name
    bool mBuilder;		// board can be read with PLR_BUILDER

    GAMEDATA mWriter;		// person currently scribbling

    static base_special_procedure::option_list	mOptions[];

    int mRead, mWrite, mRemove;	// level required to access board
};

void InitBoards(void);
void kill_boards(void);

bool board(SPEC_OBJ_ARGS);

#endif
