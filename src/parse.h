#ifndef __PARSE__
#define __PARSE__

/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.6 $
 */

typedef struct parse_table parse_table;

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
