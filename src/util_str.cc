/*
*  Copyright (C) 1998 - David W. Berry - All Rights Reserved
*									  *
*  $Author: smith $							  *
*  $Date: 2002/11/09 16:38:43 $						  *
*  $Revision: 1.51 $							  *
*/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"

#ifdef USE_GC
#include "gc.h"
#endif

/* Create a duplicate of a string */
char *__strdup(const char* source, const char* file, int line) {
    char *ptr;

    if(!source)
        return NULL;

#ifdef USE_GC
    ptr = reinterpret_cast<char*>(GC_debug_malloc_atomic(strlen(source) + 1, file, line));
#else
    ptr = reinterpret_cast<char*>(__debug_calloc(strlen(source) + 1, 1, file, line));
#endif

    if(ptr)
        strncpy(ptr, source, strlen(source) + 1);

    return ptr;
}

int scan_number(const char *text, int *rval) {
    char* next;

    *rval = strtol(text, &next, 10);
    return next != text;
}

int get_number(const char **name) {
    int i;
    char* ptr;

    i = strtol(*name, &ptr, 10);
    if(*ptr == '.') {
        *name = ptr + 1;
        return i;
    }

    return 1;
}

/* returns: 0 if equal, 1 if arg1 > arg2, -1 if arg1 < arg2  */
/* scan 'till found different or end of both                 */
int str_cmp(const char *arg1, const char *arg2) {
    int chk;

    if ((!arg2) || (!arg1))
        return 1;

    for(; *arg1 || *arg2 ; arg1++, arg2++)
        if((chk = (LOWER(*arg1) - LOWER(*arg2))) != 0)
            if (chk < 0)
                return -1;
            else
                return 1;

    return 0;
}



/* returns: 0 if equal, 1 if arg1 > arg2, -1 if arg1 < arg2  */
/* scan 'till found different, end of both, or n reached     */
int strn_cmp(const char *arg1, const char *arg2, int n) {
    int chk;

    if ((!arg2) || (!arg1))
        return 1;

    for(; (n > 0) && (*arg1 || *arg2) ; arg1++, arg2++, n--)
        if((chk = (LOWER(*arg1) - LOWER(*arg2))) != 0)
            if (chk < 0)
                return -1;
            else
                return 1;

    return 0;
}


/* Return pointer to first occurrence in string ct in */
/* cs, or NULL if not present.  Case insensitive */
char *str_str(char *cs, char *ct) {
    char *s, *t;

    if (!cs || !ct)
        return NULL;

    while (*cs) {
        t = ct;

        while (*cs && (LOWER(*cs) != LOWER(*t)))
            cs++;

        s = cs;

        while (*t && *cs && (LOWER(*cs) == LOWER(*t))) {
            t++;
            cs++;
        }

        if (!*t)
            return s;
    }

    return NULL;
}


void snprintbit(FLAGS vektor, const char* names[], char *result, int bufsize)
{
    long nr;

    *result = '\0';

    for(nr=0; vektor; vektor>>=1) {
        if (IS_SET(1, vektor)) {
            if(*result)
                strncat(result, " ",bufsize);

            if (*names[nr] != '\n') {
                strncat(result,names[nr],bufsize);
            } else {
                strncat(result,"UNDEFINED",bufsize);
            }
        }

        if (*names[nr] != '\n')
            nr++;
    }

    if (!*result)
        strncat(result, "NONE", bufsize); /* used to be NOBITS */
}

FLAGS getbit(const char* string, const char* names[])
{
    FLAGS	bits = 0;
    char	buf[MAX_INPUT_LENGTH];

    while(*string)
    {
	int i;

	string = one_argument(string, buf);
	if(!buf[0])
	    break;

	for(i = 0 ; *names[i] != '\n' ; ++i)
	    if(!strcasecmp(buf, names[i]))
	    {
		bits |= 1 << i;
		break;
	    }

	// word not in list
	if(*names[i] == '\n')
	    return static_cast<FLAGS>(-1);
    }
   
    return bits;
}

void snprinttype(int type, const char** names, char *result, int bufsize) {
    int nr;

    for(nr=0;(*names[nr]!='\n');nr++)
        ;
    if(type < nr)
        strncpy(result,names[type],bufsize);
    else
        strncpy(result,"UNDEFINED",bufsize);
}

/*
   these two procedures give the player the ability to buy 2*bread
   or put all.bread in bag, or put 2*bread in bag...
*/
bool getnall(const char *name, char *newname, int bufsize) {
    if(strncmp(name, "all.", 4))
        return false;
    if(name[4] == 0)
        return false;

    strncpy(newname, name + 4, bufsize);

    return true;
}


int getabunch(const char *name, char  *newname) {
    int num=0;

    if(sscanf(name,"%d*%s",&num,newname) != 2)
        return 0;

    if(*newname == 0)
        return 0;

    if (num < 1)
        return 0;
    if (num>9)
        num = 9;

    return num;
}


static char lu_buffer[1024];

char *lower(const char *s) {
    char* p;

    for(p = lu_buffer ; *s && p!=lu_buffer+sizeof(lu_buffer); p++, s++)
        *p = tolower(*s);
    *p = 0;

    return lu_buffer;
}

char *capitalize(const char *s) {
    strncpy(lu_buffer, s,sizeof(lu_buffer));
    lu_buffer[0] = toupper(lu_buffer[0]);

    return lu_buffer;
}

void centern(char* buf, char* str, int width, int bufsize) {
    int len;

    len = strlen(str);
    if((len = (width - len) / 2) < 0)
        len = 0;

    strncpy(buf, space(len),bufsize);
    strncat(buf, str,bufsize);
}

const char* space(int len) {
    static char buf[80];
    size_t i;

    for(i = 0 ; i < static_cast<size_t>(len) && i < sizeof(buf); ++i)
        buf[i] = ' ';
    buf[i] = 0;

    return buf;
}

/* read contents of a text file, and place in buf */
int file_to_string(const char *name, char *buf, int max) {
    FILE *fl;
    char tmp[100];
    int offset = 0;
    int len;

    *buf = 0;

    if (!(fl = fopen(name, "r"))) {
        perror(name);
        return -1;
    }

    while(fgets(tmp, 99, fl)) {
        len = strlen(tmp);

        if((len + 2 + offset) > max) {
            print_log("file_to_string: \"%s\" to big", name);
            fclose(fl);
            return -1;
        }

        strcpy(buf + offset, tmp);
        offset += strlen(tmp);
        buf[offset++] = '\r';
        buf[offset] = 0;
    }

    fclose(fl);

    return 0;
}

bool isname(const char *str, const char *namelist) {
    char	*argv[100], *xargv[100];
    int	argc, xargc, i,j, exact;
    char	buf[MAX_INPUT_LENGTH], names[MAX_INPUT_LENGTH], *s;

    strncpy(buf, str,sizeof(buf));
    argc = split_string(buf, "- \t\n\r,", argv);

    strncpy(names, namelist,sizeof(names));
    xargc = split_string(names, "- \t\n\r,", xargv);

    s = argv[argc-1];
    s += strlen(s);
    if (*(--s) == '.') {
        exact = 1;
        *s = 0;
    } else {
        exact = 0;
    }
    /* the string has now been split into separate words with the '-'
       replaced by string terminators.  pointers to the beginning of
       each word are in argv */

    if (exact && argc != xargc)
        return false;

    for (i=0; i<argc; i++) {
        for (j=0; j<xargc; j++) {
            if (0==str_cmp(argv[i],xargv[j])) {
                xargv[j] = NULL;
                break;
            }
        }
        if (j>=xargc)
            return false;
    }

    return true;
}

char *fname(const char *namelist) {
    static char holder[30];
    register char *point;
    register const char* ptr = namelist;

    if(!namelist)
        return NULL;

    for (point = holder ; isalpha(*ptr); ptr++, point++) {
        if(point >= (holder + sizeof(holder) - 1)) {
            print_log("fname -- argument too long: \"%s\"", namelist);
            break;
        }

        *point = *ptr;
    }

    *point = '\0';

    return holder;
}


int split_string(char *str, const char *sep, char **argv) {
    char	*s;
    int	argc=0;

    s = strtok(str, sep);
    if (s)
        argv[argc++] = s;
    else {
        *argv = str;
        return 1;
    }

    while((s = strtok(NULL, sep)) != 0)
        argv[argc++] = s;

    return argc;
}

void split_last(const char* src, char* first, char* last) {
    const char*	ptr;

    if(!(ptr = strrchr(src, ' '))) {
        strcpy(first, src);
        last[0] = 0;
    } else {
        strcpy(first, src);
        first[ptr - src] = 0;
        strcpy(last, ptr + 1);
    }
}
/* find the first sub-argument of a string, return pointer to first char in
   primary argument, following the sub-arg                                    */
char *one_argument(const char *argument, char *first_arg ) {
    char* arg;

    do {
        /* Find first non blank */
        while(isspace(*argument))
            argument++;

        /* Find length of first word */
        for(arg = first_arg ; *argument && !isspace(*argument) ; arg++, argument++)
            *arg = LOWER(*argument);
        *arg = '\0';
    } while( fill_word(first_arg));

    return const_cast<char*>(argument);
}


/* same as one_argument except that it doesn't ignore fill words */
char *any_one_arg(const char *argument, char *first_arg) {
    /* Find first non blank */
    while(isspace(*argument))
        argument++;

    /* Find length of first word */
    for( ; *argument && !isspace(*argument) ; first_arg++, argument++)
        *first_arg = LOWER(*argument);
    *first_arg = '\0';

    return const_cast<char*>(argument);
}


/* same as any_one_arg except that it stops at punctuation */
char *any_one_name(const char *argument, char *first_arg) {
    /* Find first non blank */
    while(isspace(*argument))
        argument++;

    /* Find length of first word */
    for( ; *argument && !isspace(*argument) &&
            (!ispunct(*argument) || *argument == '#' || *argument == '-') ;
            first_arg++, argument++)
        *first_arg = *argument;
    *first_arg = '\0';

    return const_cast<char*>(argument);
}


void only_argument(const char *argument, char *dest) {
    if(!argument)
        return;
    while (*argument && isspace(*argument))
        argument++;
    strcpy(dest, argument);
}


bool is_number (const char *str) {
    if (*str == '\0')
        return false;
    else if (newstrlen (str) > 8)
        return false;
    else if ((atoi (str) == 0) && (str[0] != '0'))
        return false;
    else
        return true;
}


int newstrlen (const char *p) {
    int i;

    for (i = 0; i < 10 && *p; i++, p++)
        ;
    return i;
}


bool fill_word(const char *argument) {
    static const char* fillers[]= { "in",
					"from",
					"with",
					"the",
					"on",
					"at",
					"to",
					"\n"
    };

    return ( search_block(argument,fillers,true) >= 0);
}





/* determine if a given string is an abbreviation of another */
bool is_abbrev(const char *arg1, const char *arg2) {
    if (!*arg1)
        return false;

    for (; *arg1; arg1++, arg2++)
        if (LOWER(*arg1) != LOWER(*arg2))
            return false;

    return true;
}




/* return first 'word' plus trailing substring of input string */
void half_chop(const char *string, char *arg1, char *arg2) {
    while(isspace(*string))
        string++;

    while(*string && !isspace(*string))
        *arg1++ = *string++;
    *arg1 = '\0';

    while(isspace(*string))
        string++;

    strcpy(arg2, string);
}

int search_block(const char *arg, const char** list, bool exact) {
    register int i,l;
    register char* ptr;

    /* Make into lower case, and get length of string */
    ptr = lower(arg);

    if (exact) {
        for(i=0; **list != '\n'; i++, ++list)
            if (!strcmp(ptr, *list))
                return i;
    } else if ((l = strlen(ptr)) != 0) {
        for(i=0; **list != '\n'; i++, ++list)
            if (!strncmp(ptr, *list, l))
                return i;
    }

    return -1;
}


int old_search_block(const char *argument,
                     int begin, int length,
                     const char** list, int mode) {
    int guess, search;
    const char* ptr, *arg;

    /* If the word contain 0 letters, then a match is already found */
    if(length < 1)
        return 0;

    /* Search for a match */
    argument += begin;

    for(guess = 1 ; **list != '\n' ; ++list, ++guess) {
        for(ptr = *list, arg = argument, search = length ;
                (search > 0) && (*ptr == *arg) ; ++ptr, ++arg, --search)
            ;

        if((search == 0) && (!mode || (*ptr == 0)))
            return guess;
    }

    return -1;
}

bool wildcmp(const char *s1, const char *s2) {
    while(0 != *s1)		/* while we have both strings */
    {
        if(*s1 == '*')		/* wildcard? */
        {
            if(s1[1] == 0)	/* end of string matches everything else */
                return true;

            s1++;		/* skip the * */
            while(*s2 && (*s2 != *s1)) /* skip the source chars */
                s2++;
        } else if(*s1 != *s2)
            return false;
        else
            s1++, s2++;
    }

    return !*s2;		// match if we're at the end of string
} /* end wildcmp */

bool wild_cmp(const char *s1, const char *s2) {
    while(0 != *s1)		/* while we have both strings */
    {
        if(*s1 == '*')		/* wildcard? */
        {
            if(s1[1] == 0)	/* end of string matches everything else */
                return true;

            s1++;		/* skip the * */
            while(*s2 && (LOWER(*s2) != LOWER(*s1))) /* skip the source chars */
                s2++;
        } else if(LOWER(*s1) != LOWER(*s2))
            return false;
        else
            s1++, s2++;
    }

    return !*s2;		// match if we're at the end of string
} /* end wild_cmp */

const char* get_quoted(const char* src, char* dst) {
    char	quote = 0;

    while(isspace(*src))
        src++;

    if(*src == '\'' || *src == '"') {
        quote = *src++;

        while(*src && *src != quote)
            *dst++ = *src++;

        if(*src)
            src++;
    } else {
        while(*src && !isspace(*src))
            *dst++ = *src++;
    }

    *dst = 0;

    return src;
}

char* strn_cat(char* dest, const char* src, int max) {
    int len = strlen(dest);

    return strncat(dest + len, src, max - len);
}

void strip_pad(char* buf) {
    char* ptr;

    for(ptr = buf ; isspace(*ptr) ; ptr++)
        ;

    if(ptr != buf)
        strcpy(buf, ptr);

    for(ptr = buf + strlen(buf) - 1 ; ptr >= buf && isspace(*ptr) ; --ptr)
        *ptr = 0;
}

size_t matchlen(const char* a, const char* b) {
    size_t	len = 0;

    while(*a && *a++ == *b++)
        len++;

    return len;
}

const char *skip_spaces(const char *string) {
    for(;*string && (*string)==' ';string++)
        ;

    return string;
}

void lcase(char* string) {
    if(0 != string) {
        while(0 != *string) {
            if(isupper(*string))
                *string = tolower(*string);
            string++;
        }
    }
}
