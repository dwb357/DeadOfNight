/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/10/12 09:32:50 $
*  $Revision: 1.39 $
*/

#include "system.h"

#include <cstdio>
#include <cstdlib>
#ifdef HAVE_FEATURES_H
#include <features.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <cerrno>
#include <cctype>

#include "structs.h"
#include "util_mem.h"
#include "ringlog.h"
#include "util_str.h"

#ifdef USE_GC

#include "gc.h"

void* __debug_calloc(size_t sz, int cnt, const char* file, int line) 
{
    return GC_debug_malloc(sz * cnt, (char*) file, line);
}

void* __debug_realloc(void* ptr, size_t sz, int cnt, const char* file, int line) 
{
    return GC_debug_realloc(ptr, sz * cnt, (char*) file, line);
}

void __debug_free(void* ptr, const char* file, int line) 
{
    GC_debug_free(ptr);
}

void check_allocs(void) 
{
}

void __debug_check(void* ptr, const char* file, int line)
{
}

#else

#ifdef HAVE_MALLOC_H
#include <malloc.h>
#endif

#ifndef USING_VG
#define DEBUG 4
#endif

static int		mem_debug_level = 0;

#ifdef DEBUG
static ring_log_t*	mem_log;
#endif

#define TAIL_MAGIC_CNT	3
#define HEAD_MAGIC_CNT	1

#define HEAD_MAGIC	0x4EAD4EAD
#define TAIL_MAGIC	0xEA11EA11
#define FREED_MAGIC	0xFEEDFEED

extern "C" 
{
#if !defined(__GLIBC__) || (__GLIBC__ < 2)
    extern int		end;
#endif
};

class mem_head;

class mem_tail {
public:
    unsigned long 	magic[TAIL_MAGIC_CNT];
    mem_head	*head;
};



class mem_head {
public:
    unsigned long 	magic[HEAD_MAGIC_CNT];

#if DEBUG >= 3
#define PAD_SIZE 7
    mem_head*	next;
    mem_head*	prev;
    char		perm;
    char                pad[PAD_SIZE];
#endif

#if DEBUG >= 2
    const char*		file;
    unsigned int 	line;
#endif

    mem_tail* 		tail;
    unsigned long 	checksum;
    unsigned long	size;
};

#if DEBUG >= 3
mem_head* alloc_head = 0;
static void alloc_insert(mem_head* head, const char* file, int line);
static void alloc_delete(mem_head* head);
#endif

#if defined(DEBUG) && DEBUG > 0
static void set_magic(unsigned long* addr, int count, unsigned long magic) 
{
    while(count-- > 0) 
    {
        *addr++ = magic;
    }
}

static int check_magic(unsigned long* addr, int count, unsigned long magic) 
{
    while(count-- > 0) 
    {
        if(*addr++ != magic)
            return 1;
    }

    return 0;
}

static unsigned long checksum(unsigned long* start, unsigned long* end) 
{
    unsigned long sum;

    for(sum = 0 ; start < end ; start++)
        sum = (sum << 7) ^ *start;
    return sum;
}

static void check_head(mem_head* head, const char* when,
                       const char* file, int line) 
{
    if(!check_magic(head->magic, HEAD_MAGIC_CNT, FREED_MAGIC)) 
    {
        if(mem_log)
            rl_dump(mem_log);

        fprintf(stderr, "File: \"%s\"  Line: %d: %s: freed block (0x%lx)\n",
                file, line, when, (long) (head + 1));
#if DEBUG >= 2

        fprintf(stderr, "Block freed at \"%s\": %d\n",
                head->file, head->line);
#endif

        abort();
    }
    else if(head->checksum != checksum(head->magic, &head->checksum)) 
    {
        if(mem_log)
            rl_dump(mem_log);

        fprintf(stderr, "File: \"%s\"  Line: %d: %s: bad header checksum (0x%lx)\n",
                file, line, when, (long) (head + 1));

#if DEBUG >= 3
        mem_head* block;

        for(block = alloc_head ; block ; block = block->next)
            if(block == head)
                break;
        if(block)
            fprintf(stderr, "Block allocated at \"%s\": %d\n",
                    head->file, head->line);
        else
            fprintf(stderr, "Block not currently allocated\n");
#endif

        abort();
    }
}

static void check_tail(mem_tail* tail, const char* when,
                       const char* file, int line) 
{
    if(!check_magic(tail->magic, TAIL_MAGIC_CNT, FREED_MAGIC)) 
    {
        if(mem_log)
            rl_dump(mem_log);

        fprintf(stderr, "File: \"%s\"  Line: %d: %s: freed block (0x%lx)\n",
                file, line, when, (long) (tail->head + 1));

#if DEBUG >= 2
        fprintf(stderr, "Block freed at \"%s\": %d: %ld bytes\n",
                tail->head->file, tail->head->line, tail->head->size);
#endif

        abort();
    }
    else if(check_magic(tail->magic, TAIL_MAGIC_CNT, TAIL_MAGIC)) 
    {
        if(mem_log)
            rl_dump(mem_log);

        fprintf(stderr, "File: \"%s\"  Line: %d: %s: bad trailer magic (0x%lx)\n",
                file, line, when, (long) (tail->head + 1));

#if DEBUG >= 2
        fprintf(stderr, "Block allocated at \"%s\": %d %ld bytes\n",
                tail->head->file, tail->head->line, tail->head->size);
#endif

        abort();
    }
}
#endif

#if DEBUG >= 4
static bool mem_log_created=false;
#endif

void* __debug_calloc(size_t size, int count, const char* file, int line) 
{
#if !defined(DEBUG) || (DEBUG <= 0)
    return calloc(size, count);
#else
#if DEBUG >= 4
    if(!mem_log && !mem_log_created) {
        mem_log_created=true;
	mem_log = ring_create(32768);
        mem_log_created=false;
    }
#endif

    mem_head*	head;
    size_t	sz = (size * count + 7) & ~7;

    if(sizeof(mem_head) & 7) 
    {
	fprintf(stderr, "File \"%s\";Line %d\n", __FILE__, __LINE__);
	fprintf(stderr, "sizeof(mem_head) is not a multiple of 8\n");
	fprintf(stderr, "You'll not live to regret it\n");
	abort();
    }

    if(!(head = (mem_head*) malloc(sz + sizeof(mem_head) + sizeof(mem_tail))))
    {
	if(mem_log)
	    rl_dump(mem_log);

	fprintf(stderr, "File \"%s\";Line %d # malloc(%d) failed: %s\n",
		file, line, (int) sz, strerror(errno));
	abort();
    }

    if(mem_log)
	ring_log(mem_log, "%-20.20s %4d a %8d %8x\n",
		 file, line, size, head + 1);

    set_magic(head->magic, HEAD_MAGIC_CNT, HEAD_MAGIC);
    head->tail = (mem_tail*) ((char*) (head + 1) + sz);
    head->size = size * count;
    head->tail->head = head;

    set_magic(head->tail->magic, TAIL_MAGIC_CNT, TAIL_MAGIC);

#if DEBUG >= 3
    for (int i=0;i<PAD_SIZE;i++)
	head->pad[i]=0;
    alloc_insert(head, file, line);
    head->perm = 0;
#else 
#if DEBUG >= 2

    head->file=file;
    head->line=line;
#endif
#endif

    head->checksum = checksum(head->magic, &head->checksum);

    memset(head + 1, 0, sz);

    return (void*) (head + 1);
#endif
}

void* __debug_realloc(void* ptr, size_t size, int count,
                      const char* file, int line) 
{
#if !defined(DEBUG) || (DEBUG <= 0)
    return realloc(ptr, size * count);
#else

    mem_head*	head;
    void*	new_block;
    size_t	old_sz;

    __debug_check(ptr, file, line);

    head = ((mem_head*) ptr) - 1;

    check_head(head, "realloc", file, line);
    check_tail(head->tail, "realloc", file, line);

    if((new_block = __debug_calloc(size, count, file, line)) == NULL) 
    {
	if(mem_log)
	    rl_dump(mem_log);

	fprintf(stderr, "File \"%s\";Line %d # realloc(%d,%d) failed\n",
		file, line, (int) size, count);
	abort();
    }

    if(mem_log)
	ring_log(mem_log, "%-20.20s %4d r %8d %8x %8x\n",
		 file, line, size, head + 1,
		 (char*) new_block + sizeof(*head));

    old_sz = (char*) head->tail - (char*) (head + 1);
    size *= count;
    if(size < old_sz)
	old_sz = size;

    memcpy(new_block, ptr, old_sz);

    __debug_free(ptr, __FILE__, __LINE__);

    return new_block;
#endif
}

void __debug_free(void* ptr, const char* file, int line) 
{
#if !defined(DEBUG) || (DEBUG <= 0)
    free(ptr);
#else

    mem_head*		head;

    __debug_check(ptr, file, line);

    if(mem_log)
	ring_log(mem_log, "%-20.20s %4d f                  %8x\n",
		 file, line, ptr);

    if(!ptr)
	return;

    head = ((mem_head*) ptr) - 1;

    check_head(head, "free", file, line);
    check_tail(head->tail, "free", file, line);

#if DEBUG >= 3

    alloc_delete(head);
#endif

#if DEBUG >= 2

    head->file = file;
    head->line = line;
    set_magic((unsigned long*) (head + 1),
	      ((long) head->tail - (long) ptr) / sizeof(long),
	      FREED_MAGIC);
#endif

    set_magic(head->tail->magic, TAIL_MAGIC_CNT, FREED_MAGIC);
    set_magic(head->magic, HEAD_MAGIC_CNT + 2, FREED_MAGIC);

    free((void*) head);
#endif
}

#if DEBUG >= 3
static void alloc_insert(mem_head* head, const char* file, int line) 
{
    if(alloc_head) 
    {
        check_head(alloc_head, "alloc_insert", file, line);
        alloc_head->prev = head;
        alloc_head->checksum = checksum(alloc_head->magic,
                                        &alloc_head->checksum);
    }

    head->next = alloc_head;
    head->prev = 0;
    head->file = file;
    head->line = line;
    alloc_head = head;
}

static void alloc_delete(mem_head* head) 
{
    mem_head* link;

    if((link = head->next)) 
    {
        check_head(link, "alloc_delete", link->file, link->line);
        link->prev = head->prev;
        link->checksum = checksum(link->magic, &link->checksum);
    }
    if((link = head->prev)) 
    {
        check_head(link, "alloc_delete", link->file, link->line);
        link->next = head->next;
        link->checksum = checksum(link->magic, &link->checksum);
    }
    else
        alloc_head = head->next;
}
#endif

void __debug_check(void* ptr, const char* file, int line) 
{
#if defined(DEBUG) && DEBUG > 0
    mem_head*		head;

    if(!ptr) 
    {
        fprintf(stderr, "File \"%s\";Line %d # NIL pointer\n",
                file, line);
        return;
    }

#if defined(HAVE_sbrk) && defined(HAVE_end)
    {
	extern void* end;
	unsigned long addr = (unsigned long) ptr;
	if((addr & 7) || (ptr < end) || (ptr > sbrk(0))) 
	{
	    fprintf(stderr, "File \"%s\";Line %d # invalid pointer (0x%lx)\n",
		    file, line, addr);
	}
    }
#endif

    head = ((mem_head*) ptr) - 1;

    check_head(head, "check", file, line);
    check_tail(head->tail, "check", file, line);
#endif
}

void check_allocs(void) 
{
#if defined(DEBUG) && (DEBUG >= 3)
    mem_head*	head;

    for(head = alloc_head ; head ; head = head->next) 
    {
        check_head(head, "check", head->file, head->line);
        check_tail(head->tail, "check", head->file, head->line);
    }
#endif
}

void dump_allocs(FILE* fp) 
{
#if defined(DEBUG) && (DEBUG >= 3)
    mem_head*	head;

    for(head = alloc_head ; head ; head = head->next) 
    {
        check_head(head, "check", head->file, head->line);
        check_tail(head->tail, "check", head->file, head->line);
        if(!head->perm) 
	{
            char*	addr = (char*) (head + 1);
            long	size = (long) head->tail - (long) (addr);

            fprintf(fp, "M: %08lx %08lx %08lx%08lx \"",
                    (long) addr, size, * (long*) addr, * (long*) (addr + 4));

#define DUMP_LIMIT	24

            if(size > DUMP_LIMIT)
                size = DUMP_LIMIT;

            for(int i = 0 ; i < size ; ++i) 
	    {
                fputc(isprint(*addr) ? *addr : '.', fp);
                addr++;
            }

            fprintf(fp, "\"%s %s:%d\n",
                    space(DUMP_LIMIT - size), head->file, head->line);
        }
    }
#endif
}

void __mm_perm(void* ptr, char perm, const char* file, int line) 
{
#if defined(DEBUG) && DEBUG >= 3
    mem_head*	head;

    __debug_check(ptr, file, line);

    head = ((mem_head*) ptr) - 1;
    head->perm = perm;
    head->checksum = checksum(head->magic, &head->checksum);
#endif
}

void __malloc_debug(int level, const char* file, int line) 
{
    mem_debug_level = level;
    check_allocs();
}


const char* __mm_file(void* ptr) 
{
#if defined(DEBUG) && DEBUG >= 2
    mem_head* head = ((mem_head*) ptr) - 1;
    return head->file;
#else
    return NULL;
#endif
}

int __mm_line(void* ptr) 
{
#if defined(DEBUG) && DEBUG >= 2
    mem_head* head = ((mem_head*) ptr) - 1;
    return head->line;
#else
    return -1;
#endif
}

#endif

void* operator new(size_t size) 
{
    return __debug_calloc(size, 1, __FILE__, __LINE__);
}

void* operator new[](size_t size) 
{
    return __debug_calloc(size, 1, __FILE__, __LINE__);
}

void operator delete(void *p) 
{
    if(0 != p)
        __debug_free(p, __FILE__, __LINE__);
}

void operator delete(void *p, size_t size) 
{
    if(0 != p)
        __debug_free(p, __FILE__, __LINE__);
}

void operator delete[](void* obj) 
{
    if(0 != obj)
        __debug_free(obj, __FILE__, __LINE__);
}
