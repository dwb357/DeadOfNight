/*
*  $Author: dwb $
*  $Date: 1998/01/09 03:23:46 $
*  $Revision: 1.3 $
*/

#ifndef __UTIL_MEM
#define __UTIL_MEM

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
    (result) = (type*) debug_calloc(sizeof(type), (number)); \
} while(0)

#define RECREATE(result, type, number) \
do { \
    (result) = (type*) debug_realloc((result), sizeof(type), (number)); \
} while(0)

#define FREE(obj) \
do { \
    debug_free(obj); \
    (obj) = 0; \
} while(0) \

#include <limits.h>
#include <defalloc.h>

template <class T> 
class debug_allocator
{
public:
    // required typedefs
    typedef T		value_type;
    typedef T*		pointer;
    typedef const T*	const_pointer;
    typedef T&		reference;
    typedef const T&	const_reference;
    typedef size_t	size_type;
    typedef ptrdiff_t	difference_type;

    // basic allocation
    static pointer allocate(size_type n) {
	return (pointer) debug_calloc(sizeof(T), n);
    }

    static void deallocate(pointer p) {
	debug_free(p);
    }

    static pointer address(reference x) {
	return (pointer) &x;
    }

    static const_pointer const_address(const_reference x) {
	return (const_pointer) &x;
    }

    static size_type init_page_size(void) {
	return size_type(4096 / sizeof(T));
    }

    static size_type max_size(void) {
	return size_type(UINT_MAX / sizeof(T));
    }
};

class debug_allocator<void> {
public:
    typedef void* pointer;
};

#endif
