#ifndef __SBLOCK__
#define __SBLOCK__

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/06/23 02:41:42 $
*  $Revision: 1.14 $
*/

#include "structs.h"

/* string blocks */
class string_block {
public:
    // creation/destruction
    string_block(void);
    ~string_block(void);

    // putting stuff in
    void load(const char* filename);
    void append(const char* str);
    void append(const sstring_t& str) {
        append(str.data());
    }
    void center(const char* str, int width);
    int printf(const char* fmt, ...);

    // getting rid of stuff
    void empty(void);
    void truncate(const char* str);
    bool truncate(int length);

    // getting stuff out
    void send(descriptor_data* d);
    void page_string(char_data *ch);
    sstring_t make_string(void);

    // status
    int is_empty(void);

protected:
    int available(void) const {
        return (size - cur);
    }
    void require(int need);

private:
    int			size;
    int			cur;
    char*		data;
};

#endif
