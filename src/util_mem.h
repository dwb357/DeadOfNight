#ifndef __UTIL_MEM
#define __UTIL_MEM

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:19 $
*  $Revision: 1.14 $
*/

#include <cstdio>

void* __debug_calloc(size_t, int, const char*, int);
void* __debug_realloc(void*, size_t, int, const char*, int);
void __debug_free(void*, const char* file, int);
void check_allocs(void);
void __debug_check(void* ptr, const char* file, int line);

const char* __mm_file(void* ptr);
int __mm_line(void* ptr);

void __mm_perm(void* ptr, char perm, const char* file, int line);
void __malloc_debug(int level, const char*, int);
void dump_allocs(FILE* fp);

#define debug_calloc(size, count) \
    __debug_calloc(size, count, __FILE__, __LINE__)

#define debug_realloc(ptr, size, count) \
    __debug_realloc(ptr, size, count, __FILE__, __LINE__)

#define debug_free(ptr) \
    __debug_free(ptr, __FILE__, __LINE__)

#define debug_check(ptr) \
    __debug_check(ptr, __FILE__, __LINE__)

#define mm_perm(ptr, flag) \
    __mm_perm(ptr, flag, __FILE__, __LINE__)

#define malloc_debug(flag) \
    __malloc_debug(flag, __FILE__, __LINE__)

#define CREATE(result, type, number) \
do { \
    (result) = reinterpret_cast<type*>(debug_calloc(sizeof(type), (number))); \
} while(0)

#define RECREATE(result, type, number) \
do { \
    (result) = reinterpret_cast<type*>(debug_realloc((result), sizeof(type), (number))); \
} while(0)

#define FREE(obj) \
do { \
    debug_free(obj); \
    (obj) = 0; \
} while(0) \

#ifdef USE_GC
#include "gc.h"
#include "gc_alloc.h"

#define collectable	single_client_gc_alloc
#define uncollectable	single_client_alloc
#define ptrfree		single_client_gc_alloc

#else

#if defined(__GNUC__) && (__GNUC__ < 3)
#define collectable	alloc
#define uncollectable	alloc
#define ptrfree		alloc
#elif defined(__GNUC__) && (__GNUC__ == 3) && (__GNUC_MINOR__ < 1)
#define collectable	alloc
#define uncollectable	alloc
#define ptrfree		alloc
#else
#define collectable	__alloc
#define uncollectable	__alloc
#define ptrfree		__alloc
#endif

#endif

#include <climits>

#endif
