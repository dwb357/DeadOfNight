/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author$
*  $Date$
*  $Revision$
*/

#include "system.h"

#include <cstdarg>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <fcntl.h>
#include <cassert>

#include "structs.h"
#include "config.h"
#include "modify.h"
#include "util_mem.h"
#include "sblock.h"
#include "utils.h"
#include "utility.h"
#include "comm.h"
#include "util_str.h"

#define	SIZE_INCR	1024
#define SIZE_MASK	1023
#define PRINTF_INCR	128

string_block::string_block(const string_block& sb)
{
    size = sb.size;
    cur = sb.cur;
    data = new char[sb.size];
    strcpy(data, sb.data);
}

string_block::string_block(const sstring_t& str)
{
    data = 0;
    size = 0;
    cur = 0;

    append(str);
}

string_block::string_block(const char* str)
{
    data = 0;
    size = 0;
    cur = 0;

    if(str)
	append(str);
}

string_block::string_block(void) {
    data = 0;
    size = 0;
    cur = 0;
}

string_block::~string_block(void) {
    if(data)
        delete[] data;
}

string_block& string_block::operator=(const string_block& sb)
{
    if(data)
	delete[] data;

    size = sb.size;
    cur = sb.cur;
    data = new char[sb.size];
    if(sb.data)
	strcpy(data, sb.data);

    return *this;
}

void string_block::empty(void) {
    if(data)
        delete[] data;
    data = 0;
    size = 0;
    cur = 0;
}

void string_block::append(const char *str) {
    int	slen;

    assert(str);

    slen = strlen(str);

    require(cur + slen + 1);

    strncpy(data + cur, str, slen+1);
    cur += slen;
}

void string_block::append(char c) {
    require(cur + 2);

    data[cur++] = c;
    data[cur] = 0;
}

void string_block::center(const char* str, int width) {
    int len;

    len = strlen(str);
    if((len = (width - len) / 2) < 0)
        len = 0;

    append(space(len));
    append(str);
}

void string_block::page_string(char_data *ch) {
    if(data) {
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        ::page_string(tmp_desc, data, 1);
    }
}

void string_block::send(descriptor_data* d) {
    if(data)
        SEND_TO_Q(data, d);
}

int string_block::printf(const char* fmt, ...) {
    va_list	args;
    int		len;
    int		guess = PRINTF_INCR;

    va_start(args, fmt);

    do {
        require(cur + guess);
        len = vsnprintf(data + cur, available(), fmt, args);
        guess += PRINTF_INCR;
    } while(len == -1);

    va_end(args);

    cur += len;

    return len;
}

bool string_block::is_empty(void) {
    return !cur;
}

void string_block::require(int need) {
    if(!size) {
        size = (need + SIZE_MASK) & ~SIZE_MASK;
#ifdef USE_GC

        data = (char*) GC_debug_malloc_atomic(size, __FILE__, __LINE__);
#else

        data = new char[size];
#endif

    } else if (need > size) {
        size = (need + SIZE_MASK) & ~SIZE_MASK;
#ifdef USE_GC

        data = (char*) GC_debug_realloc(data, size, __FILE__, __LINE__);
#else

        RECREATE(data, char, size);
#endif

    }
}

void string_block::truncate(const char* chars) {
    while(!is_empty() && strchr(chars, data[cur - 1]))
        cur--;

    data[cur] = 0;
}

bool string_block::truncate(int newlength) {
    if (cur >newlength) {
        cur=newlength;
        data[cur] = 0;
        return true;
    }
    return false;
}

sstring_t string_block::make_string(void) {
    return sstring_t(data);
}

void string_block::load(const char* filename) {
    int fd;
    int length;

    empty();

    if((fd = open(filename, O_RDONLY)) < 0) {
        print_log("string_block: can't open %s", filename);
        printf("couldn't open %s\n", filename);
        return;
    }

    length = lseek(fd, 0, SEEK_END);

    lseek(fd, 0, SEEK_SET);

    size = length;
#ifdef USE_GC

    data = (char*) GC_debug_malloc_atomic(size + 1, __FILE__, __LINE__);
#else

    data = new char[size + 1];
#endif

    if((length = read(fd, data, size)) != size)
        print_log("string_block: error reading %s", filename);

    cur = length < 0 ? 0 : length;
    data[cur] = 0;
}
