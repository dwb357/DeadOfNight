#ifndef __PARSE__
#define __PARSE__

/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.7.4.1 $
 */

struct parse_table;

typedef struct {
    int			same_len;
    char* 		key;
    void*		data;
    parse_table* 	next;
}
parse_entry;

typedef int (*parse_hash_func)(char data);

struct parse_table {
    int			range;
    parse_entry*	entries;
    parse_hash_func	hash;
};

parse_table*		MakeParseTable(int range, parse_hash_func hash);
void			KillParseTable(parse_table* table);
void			AddParseEntry(parse_table* table,
                     char* key,
                     void* data);
void*			FindParseEntry(parse_table* table,
                       const char* key,
                       int exact);

#endif
