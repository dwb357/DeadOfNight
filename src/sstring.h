/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/12/15 22:11:24 $
*  $Revision: 1.6 $
 */

#ifndef __sstring_h
#define __sstring_h

#include <stdio.h>

struct sstring_t
{
    unsigned int	is_hashed : 1;
    unsigned int	ref_count : 15;
#define SS_MAX_COUNT	32000
    unsigned int	byte_count : 16;
    sstring_t*		next;
    char*		data;
};
#ifndef __cplusplus__
typedef struct sstring_t sstring_t;
#endif

#define ss_data(ss)	((ss) ? (ss)->data : NULL)
#define ss_length(ss)	((ss) ? (ss)->byte_count : 0)

#define ss_empty(len)	__ss_empty(len, __FILE__, __LINE__)
#define ss_make(str)	__ss_make(str, __FILE__, __LINE__)
sstring_t*		__ss_empty(int len, char* file, int line);
sstring_t*		__ss_make(const char* text, char* file, int line);
sstring_t*		ss_share(sstring_t* ss);
sstring_t*		ss_split(sstring_t* ss);
void			ss_free(sstring_t* ss);
sstring_t*		ss_fread(FILE* fp);

void			ss_insert_hash(sstring_t*);
int			ss_match(sstring_t* a, sstring_t* b, int ignore_case);
void			ss_audit(FILE* fp);

#endif
