#ifndef __RINGLOG__
#define __RINGLOG__

/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 */

#if USE_stdlib
#include <cstdlib>
#endif

class ring_log_t {
public:
    size_t        size;
    int		next;
    char*		lines;
};

void		ring_init(void);
ring_log_t*	ring_create(size_t size);
void		ring_log(ring_log_t* log, const char* fmt, ...);
void		rl_dump(ring_log_t* log);

#endif
