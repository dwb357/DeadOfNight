/*
 * Copyright 1998-2002 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2003/04/10 11:03:19 $
*  $Revision: 1.23 $
*/

#include "system.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "ringlog.h"
#include "util_mem.h"

#define RL_COUNT	4096

#ifndef HAVE_UNISTD_H
extern "C" {
    size_t write(int, const void*, size_t);
};
#endif

static ring_log_t	*RingLog;

void ring_init(void) {
#if defined(RL_COUNT) && RL_COUNT > 0
    RingLog = ring_create(RL_COUNT);
#endif
}

ring_log_t*	ring_create(size_t size) {
    ring_log_t*	log;

    log = new ring_log_t;
    log->size = size;
    log->next = 0;
    log->lines = new char[size];
    log->lines[log->size - 1] = 0;
    return log;
}

void ring_log(ring_log_t* log, const char* fmt, ...) {
    va_list	args;
    char 	buf[256];
    char*	ptr;
    char*	end;
    bool	formatted = false;

    if(!log)
        log = RingLog;
    if(!log)
        return;

    /* copy bytes until we run into a format character */
    ptr = log->lines + log->next;
    end = log->lines + log->size - 1;
    while(*fmt) {
        if(!formatted && *fmt == '%') {
            // if there's room, just printf into the ringlog directly
            if(static_cast<size_t>(end - ptr) >= sizeof(buf)) {
                va_start(args, fmt);
                vsnprintf(ptr, end - ptr, fmt, args);
                va_end(args);
                while(*ptr)	// skip over what we just put in
                    ptr++;
                break;
            }

            va_start(args, fmt);
            vsnprintf(buf, sizeof(buf), fmt, args);
            va_end(args);
            fmt = buf;
            formatted = true;
        }

        *ptr++ = *fmt++;

        if(ptr >= end)		// if ran out of room, wrap around
            ptr = log->lines;
    }

    *ptr = 0;
    log->next = ptr - log->lines;
}

void rl_dump(ring_log_t* log) {
    char* ptr;
    int fd = fileno(stderr);
    static const char kStartStr[] = ">>>>> Dumping Ring Log <<<<<\n";
    static const char kEndStr[] = ">>>>> End of Ring Log <<<<<\n";

    if(!log)
        log = RingLog;
    if(!log)
        return;

    write(fd, kStartStr, sizeof(kStartStr) - 1);

    /* dump the last half, (ie., oldest) portion of the buffer */
    ptr = log->lines + log->next + 1;
    write(fd, ptr, strlen(ptr));

    /* dump the first half, (ie., more recent) portion of the buffer */
    ptr = log->lines;
    write(fd, ptr, strlen(ptr));

    write(fd, kEndStr, sizeof(kEndStr) - 1);
}
