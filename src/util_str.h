#ifndef UTIL_STR
#define UTIL_STR

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:15:01 $
*  $Revision: 1.27 $
*/
#define str_dup(str)	__strdup(str, __FILE__, __LINE__)
char* __strdup(const char* str, const char* file, int line);
int scan_number(const char* text, int* rval);
int str_cmp(const char*, const char*);
int strn_cmp(const char*, const char*, int);
char *str_str(char *cs, char *ct);
void snprintbit(unsigned long vector, const char* names[], char* result, int bufsize);
FLAGS getbit(const char* string, const char* names[]);
void snprinttype(int type, const char* names[], char* result, int bufsize);
bool getnall(const char* name, char* newname, int bufsize);
int getabunch(const char* name, char* newname);
char* lower(const char* s);
char* capitalize(const char* s);
int file_to_string(const char* file, char* buf, int max);
void center(char* buf, char* str, int width);
const char* space(int cnt);
char* escape(const char* src);
int get_number(const char** name);
const char* get_quoted(const char* src, char* dst);
bool isname(const char *str, const char *namelist);
char *fname(const char *namelist);
int split_string(char *str, const char *sep, char **argv);
void split_last(const char* src, char* first, char* last);
char* one_argument(const char* src, char* buffer);
char *any_one_arg(const char *argument, char *first_arg);
char *any_one_name(const char *argument, char *first_arg);
void only_argument(const char *argument,char *first_arg);
bool fill_word(const char *argument);
void half_chop(const char *string, char *arg1, char *arg2);
bool is_abbrev(const char *arg1, const char *arg2);
bool is_number(const char* str);
int search_block(const char *arg, const char** list, bool exact);
int old_search_block(const char *argument,int begin,int length,
                     const char** list,int mode);
bool wildcmp(const char *s1, const char *s2);
bool wild_cmp(const char *s1, const char *s2);
int newstrlen(const char* str);
char* strn_cat(char* dest, const char* src, int max);
void strip_pad(char* buffer);
int matchlen(const char* a, const char* b);
const char* skip_spaces(const char* string);
void lcase(char* string);

#endif
