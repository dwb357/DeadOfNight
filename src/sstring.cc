/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1996/12/16 05:55:58 $
*  $Revision: 1.5 $
 */

#include "config.h"

#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "util_str.h"
#include "util_mem.h"

#undef	SS_MAX_INLINE	(32 - sizeof(sstring_t) + sizeof(char*))
#define SS_HASH		8197

sstring_t*	ss_hash_table[SS_HASH];

void ss_insert_hash(sstring_t* string);
void ss_delete_hash(sstring_t* string);
int ss_hash(const char* string);
sstring_t* ss_find_hash(const char* string);

sstring_t* __ss_make(const char* text, char* file, int line)
{
    int 	len = text ? (strlen(text) + 1) : 0;
    sstring_t*	ss;

    if((ss = ss_find_hash(text)) != 0)
	return ss_share(ss);

    ss = __ss_empty(len, file, line);
    
    if(text && ss && len)
    {
	strcpy(ss_data(ss), text);
	ss_insert_hash(ss);
    }
    
    return ss;
}

sstring_t* __ss_empty(int len, char* file, int line)
{
    sstring_t*	ss;
    
#ifdef SS_MAX_INLINE
    if(len < SS_MAX_INLINE)
#endif
    {
	int size;

	size = sizeof(sstring_t) + len - sizeof(ss->data);
	
	ss = (sstring_t*) __debug_calloc(1, size, file, line);
	ss->is_inline = 1;
    }
#ifdef SS_MAX_INLINE
    else
    {
	CREATE(ss, sstring_t, 1);
	CREATE(ss->data.as_string, char, len);
	ss->is_inline = 0;
    }
#endif
    
    ss->byte_count = len;
    ss->ref_count = 1;
    ss->is_hashed = 0;
    
    return ss;
}

sstring_t* ss_share(sstring_t* ss)
{
    if(!ss)
	return NULL;
    
    if(++ss->ref_count > SS_MAX_COUNT)
	return ss_split(ss);

    return ss;
}

sstring_t* ss_split(sstring_t* ss)
{
    sstring_t* new_ss;
    int		len;
    
    if(ss->ref_count <= 1)
	return ss;

    len = ss_length(ss);
    
    new_ss = ss_empty(len);
    strcpy(ss_data(new_ss), ss_data(ss));

    ss_insert_hash(new_ss);
    
    ss_free(ss);

    return new_ss;
}

void ss_free(sstring_t* ss)
{
    if(ss && (--ss->ref_count <= 0))
    {
	if(ss->is_hashed)
	    ss_delete_hash(ss);

	if(!ss->is_inline)
	    FREE(ss->data.as_string);
	FREE(ss);
    }
}

sstring_t* ss_fread(FILE* fp)
{
    char	buf[16384];
    int		off;
    char*	ptr;
    int		len;
    
    for(off = 0 ; (ptr = fgets(buf + off, 16384 - off, fp)) != 0 ; off += len)
    {
	len = strlen(ptr);
	while((len > 0) && (ptr[--len] == '\n'))
	    ;

	if(ptr[len] == '~')
	{
	    ptr[len] = 0;
	    break;
	}

	ptr[++len] = '\n';
	ptr[++len] = '\r';
	ptr[++len] = 0;
    }

    return ss_make(buf);
}

void ss_insert_hash(sstring_t* string)
{
    sstring_t**		ptr;
    char*		data = ss_data(string);
    int			hash;

    hash = ss_hash(data);
    
    for(ptr = &ss_hash_table[hash] ; *ptr ; ptr = &(*ptr)->next)
	if(strcmp(ss_data(*ptr), data) > 0)
	    break;

    string->next = *ptr;
    *ptr = string;

    string->is_hashed = 1;
}

    
void ss_delete_hash(sstring_t* ss)
{
    sstring_t**		ptr;
    int			hash;
    
    hash = ss_hash(ss_data(ss));

    for(ptr = &ss_hash_table[hash] ; *ptr ; ptr = &(*ptr)->next)
	if(ss == *ptr)
	{
	    *ptr = ss->next;
	    break;
	}
}

int ss_hash(const char* string)
{
    int hash;
    
    if(!string)
	return 0;
    
    for(hash = 0 ; *string ; string++)
	hash = (hash << 1) ^ *string;

    return (hash & 0x7fffffff) % SS_HASH;
}

sstring_t* ss_find_hash(const char* string)
{
    sstring_t*		ptr;
    int			hash, comp;

    hash = ss_hash(string);
    for(ptr = ss_hash_table[hash] ; ptr ; ptr = ptr->next)
    {
	if((comp = strcmp(ss_data(ptr), string)) == 0)
	    return ptr;
	else if(comp > 0)
	    break;
    }

    return NULL;
}

void hash_check(void)
{
  int		i;

  for(i = 0 ; i < SS_HASH ; ++i)
  {
    sstring_t*	ptr = ss_hash_table[i];

    while(ptr)
    {
      debug_check(ptr);

      if(ss_hash(ss_data(ptr)) != i)
	fprintf(stderr, "string has bad hash value for list\n");
	
      ptr = ptr->next;
    }
  }
}

void ss_audit(FILE* fp)
{
    int		i;
    sstring_t*	str;
    
    for(i = 0 ; i < SS_HASH ; ++i)
    {
	for(str = ss_hash_table[i] ; str ; str = str->next)
	{
	    fprintf(fp, "S: %2d \"%s\" %s:%d\n",
		    str->ref_count, ss_data(str),
		    __mm_file(str), __mm_line(str));
	}
    }
}

int ss_match(sstring_t* a, sstring_t* b, int ignore_case)
{
    if(a == b)
	return 1;

    if(!a || !b)
	return 0;
    
    if(ignore_case)
	return str_cmp(ss_data(a), ss_data(b)) == 0;
    else
	return strcmp(ss_data(a), ss_data(b)) == 0;
}

	    
