/*
*  $Author: dwb $
*  $Date: 1996/03/31 03:39:09 $
*  $Revision: 1.9 $
*/

#include "config.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "db.h"
#include "utility.h"
#include "comm.h"
#include "multiclass.h"
#include "util_mem.h"
#include "utils.h"

/* generate index table for object or monster file */
struct index_data *generate_indices(FILE *fl, int *top, const char* type)
{
    long virt;
    long bc = *top;
    struct index_data *index = 0;
    char buf[MAX_INPUT_LENGTH];
  
    rewind(fl);
  
    while (fgets(buf, sizeof(buf), fl))
    {
	if (*buf == '#')
	{
	    virt = atoi(buf + 1);
	    
	    if (!index)		/* first cell */
		CREATE(index, struct index_data, bc + 1);
	    else if (virt >= bc)
	    {
		bc = virt + 1000;
		bc -= bc % 1000;
		RECREATE(index, struct index_data, bc + 1);
	    }

	    if(index[virt].pos)
	    {
		print_log("Duplicate %s #%d defined", type, virt);
	    }
	    else
	    {
		index[virt].pos = ftell(fl);
		index[virt].limit = -1;
		index[virt].name = ss_fread(fl);
	    }
	}
    }

    *top = bc;
    
    return(index);
}

void kill_index(struct index_data* index, int top)
{
    struct index_data*	idx;
    int			i;
    
    for(i = 0, idx = index ; i <= top ; ++i, ++idx)
    {
	if(idx->name)
	    ss_free(idx->name);
    }

    FREE(index);
}

/* read and allocate space for a '~'-terminated string from a given file */
char *__fread_string(FILE *fl, char* file, int line)
{
    char buf[MAX_STRING_LENGTH], tmp[MAX_STRING_LENGTH];
    char *rslt;
    register char *point;
    int flag;

    bzero(buf, sizeof(buf));
    
    do	{
	if (!fgets(tmp, MAX_STRING_LENGTH, fl))		{
	    perror("fread_str");
	    log("File read error.");
	    return("Empty");
	}
    
	if (strlen(tmp) + strlen(buf) + 1 > MAX_STRING_LENGTH) {
	    log("fread_string: string too large (db.c)");
	    exit(0);
	} else
	    strcat(buf, tmp);
    
	for (point = buf + strlen(buf) - 2; point >= buf && isspace(*point);
	     point--);		
	if ((flag = (*point == '~')) != 0)
	    if (*(buf + strlen(buf) - 3) == '\n')
	    {
		*(buf + strlen(buf) - 2) = '\r';
		*(buf + strlen(buf) - 1) = '\0';
	    }
	    else
		*(buf + strlen(buf) -2) = '\0';
	else
	{
	    *(buf + strlen(buf) + 1) = '\0';
	    *(buf + strlen(buf)) = '\r';
	}
    } while (!flag);
  
    /* do the allocate boogie  */
  
    if (strlen(buf) > 0)    {
	rslt = (char*) __debug_calloc(1, strlen(buf) + 1, file, line);
	strcpy(rslt, buf);
    }  else
	rslt = 0;
    return(rslt);
}


/* log a syntax error while reading a mob/object */
void log_syntax(const char* file, int ident,
		const char* message, const char* found)
{
    char* ptr;
    
    print_log("Syntax Error at Identifier: %d in File: %s", ident, file);
    if((ptr = strchr(found, '\n')) != 0)
	*ptr = 0;
    print_log("%s: at text \"%s\"", message, found);
}

/* log a syntax error cause we didn't see what we expected */
void log_expect(const char* file, int ident,
		const char* expect, const char* found)
{
    char buf[512];
    
    sprintf(buf, "Expected %s", expect);
    log_syntax(file, ident, buf, found);
}

/* read a number from a buffer and complain if we don't get one */
int parse_number(const char* file, const char* field, int ident,
		 const char** ptr, long* num)
{
    char*	next;
    
    while(isspace(**ptr))
	(*ptr)++;
    if(**ptr == '-')
	*num = strtol(*ptr, &next, 10);
    else
	*num = strtoul(*ptr, &next, 10);
    if(*ptr == next)
    {
	log_expect(file, ident, field, *ptr);
	return 0;
    }

    *ptr = next;
    
    return 1;
}

/* parse a die specifier (of the form %dD%d+%d) */
int parse_dice(const char* file, int ident,
	       const char** ptr,
	       long* cnt, long* size, long* mod)
{
    if(!parse_number(file, "die count", ident, ptr, cnt))
	return 0;
    if((**ptr != 'D') && (**ptr != 'd'))
    {
	log_expect(file, ident, "d", *ptr);
	return 0;
    }
    (*ptr)++;

    if(!parse_number(file, "die size", ident, ptr, size))
	return 0;
    if(isspace(**ptr) || (**ptr == '\n') || !**ptr)
	*mod = 0;
    else if((**ptr != '+') && (**ptr != '-'))
    {
	log_expect(file, ident, "+/-", (*ptr) - 1);
	return 0;
    }
    else if(!parse_number(file, "die mod", ident, ptr, mod))
	return 0;

    return 1;
}

/*search the entire world for an object number, and return a pointer  */
struct obj_data *get_obj_num(int nr)
{
    struct obj_data *i;

    EACH_OBJECT(iter, i)
    {
	if (i->item_number == nr) 
	    break;
    }
    END_AITER(iter);
    
    return i;
}

int IsLevelOk(struct char_data* ch, struct obj_data* obj)
{
    int		minlev;
  
    if(IS_SET(obj->rest_flags, REST_GREATER50))
      minlev = 50;
    else if(IS_SET(obj->rest_flags, REST_GREATER40))
      minlev = 40;
    else if(IS_SET(obj->rest_flags, REST_GREATER30))
      minlev = 30;
    else if(IS_SET(obj->rest_flags, REST_GREATER20))
      minlev = 20;
    else if(IS_SET(obj->rest_flags, REST_GREATER20))
      minlev = 10;
    else
      minlev = 0;
    
    if(minlev < (obj->level - OBJ_LEVEL_SLOP))
	minlev = obj->level - OBJ_LEVEL_SLOP;
    
    if(GET_MAX_LEVEL(ch) < minlev)
    {
      act("You feel far to puny to use $p.", FALSE, ch, obj, 0, TO_CHAR);
      return 0;
    }

    return 1;
}  

