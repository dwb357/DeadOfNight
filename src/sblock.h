#ifndef __SBLOCK__
#define __SBLOCK__

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

#include "structs.h"

/* string blocks */
class string_block {
public:
    // creation/destruction
    string_block(const string_block& sb);
    string_block(const sstring_t& str);
    string_block(const char* str);
    string_block(void);
    ~string_block(void);

    string_block& operator=(const string_block& sb);

    // putting stuff in
    void load(const char* filename);
    void append(const char* str);
    void append(const sstring_t& str) {
        append(str.c_str());
    }
    void append(char c);

    void center(const char* str, int width);
    int printf(const char* fmt, ...) __attribute__((format(printf,2,3)));

    // getting rid of stuff
    void empty(void);
    void truncate(const char* str);
    bool truncate(int length);

    // getting stuff out
    void send(descriptor_data* d);
    void page_string(char_data *ch);
    sstring_t make_string(void);

    // status
    bool is_empty(void);

    const char*		get_data(void) const { return data; }
    int			get_size(void) const { return cur; }

protected:
    int available(void) const {
        return (size - cur);
    }
    void require(int need);

private:
    int			size;
    int			cur;
    //FIXME: change to sstring_t
    char*		data;
};

#endif
