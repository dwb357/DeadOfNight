#ifndef __PARSE__
#define __PARSE__

/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/14 05:04:02 $
*  $Revision: 1.9.4.1 $
 */

#include "sstring.h"

class parse_table;

class parse_entry {
public:
    int			same_len;
    const char*		key;
    void*		data;
    parse_table* 	next;
};

typedef int (*parse_hash_func)(char data);

class parse_table {
public:
    int			range;
    parse_entry*	entries;
    parse_hash_func	hash;
};

parse_table*		MakeParseTable(int range, parse_hash_func hash);
void			KillParseTable(parse_table* table);
void			AddParseEntry(parse_table* table,
                     const char* key,
                     void* data);
void*			FindParseEntry(parse_table* table,
                       const char* key,
                       int exact);

#endif
